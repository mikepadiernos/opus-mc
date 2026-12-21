/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "iconnormalizer.h"

#include <QGuiApplication>
#include <QHash>
#include <QIconEngine>
#include <QImage>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPixmapCache>
#include <QStatusBar>
#include <QToolBar>
#include <QVariant>

#include <algorithm>
#include <cmath>
#include <optional>

using namespace Qt::Literals::StringLiterals;

namespace
{
using KMail::IconNormalizer::Area;

// Pixels at or below this alpha are antialiasing fringes, not content.
constexpr int AlphaThreshold = 24;
// Content this close to the target, in device pixels or tenths of the target, stays unchanged.
constexpr int MinimumTolerance = 1;
constexpr int ToleranceDivisor = 10;
constexpr auto EngineKey = "KMailNormalizedIconEngine";
// QIcon has no public engine query, so normalized icons answer this otherwise unused mode with ProbeSize.
constexpr auto ProbeMode = static_cast<QIcon::Mode>(0x4b4d);
constexpr QSize ProbeSize(0x4b4d, 0x4b4d);
constexpr auto AreaProperty = "_kmail_icon_area";

// The icons whose shared size the user picked as the reference look.
const QStringList &referenceNames()
{
    static const QStringList names{
        u"network-wired-symbolic"_s,
        u"view-process-system-symbolic"_s,
        u"view-history-symbolic"_s,
        u"view-list-text-symbolic"_s,
        u"view-calendar-symbolic"_s,
    };
    return names;
}

std::optional<QList<QIcon>> &testReferences()
{
    static std::optional<QList<QIcon>> icons;
    return icons;
}

QHash<QString, int> &extentCache()
{
    static QHash<QString, int> cache;
    return cache;
}

int extentOf(const QPixmap &pixmap)
{
    const QRect bounds = KMail::IconNormalizer::visibleBounds(pixmap.toImage());
    return std::max(bounds.width(), bounds.height());
}

class NormalizedIconEngine final : public QIconEngine
{
public:
    explicit NormalizedIconEngine(const QIcon &source)
        : mSource(source)
    {
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override
    {
        const qreal scale = painter->device() ? painter->device()->devicePixelRatio() : qGuiApp->devicePixelRatio();
        painter->drawPixmap(rect, scaledPixmap(rect.size(), mode, state, scale));
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal scale) override
    {
        const QPixmap source = mSource.pixmap(size, scale, mode, state);
        const int extent = KMail::IconNormalizer::referenceExtent(size, scale);
        if (source.isNull() || extent <= 0) {
            return source;
        }
        // The canvas is the requested size, so a smaller pixmap from the source is centred too.
        const QSize canvas = size * scale;
        const QString cacheKey = u"kmail-normalized-icon-%1-%2-%3x%4"_s.arg(source.cacheKey()).arg(extent).arg(canvas.width()).arg(canvas.height());
        QPixmap result;
        if (QPixmapCache::find(cacheKey, &result)) {
            return result;
        }
        QPixmap padded = source;
        if (source.size() != canvas) {
            // Draw in device pixels; a pixmap with a device pixel ratio would be drawn at its logical size.
            QPixmap devicePixels = source;
            devicePixels.setDevicePixelRatio(1.0);
            padded = QPixmap(canvas);
            padded.fill(Qt::transparent);
            QPainter painter(&padded);
            painter.drawPixmap((canvas.width() - source.width()) / 2, (canvas.height() - source.height()) / 2, devicePixels);
        }
        padded.setDevicePixelRatio(scale);
        result = KMail::IconNormalizer::normalizedPixmap(padded, extent);
        QPixmapCache::insert(cacheKey, result);
        return result;
    }

    QSize actualSize(const QSize &size, QIcon::Mode, QIcon::State) override
    {
        return size;
    }

    QList<QSize> availableSizes(QIcon::Mode mode, QIcon::State state) override
    {
        if (mode == ProbeMode) {
            return {ProbeSize};
        }
        return mSource.availableSizes(mode, state);
    }

    QString iconName() override
    {
        return mSource.name();
    }

    bool isNull() override
    {
        return mSource.isNull();
    }

    QString key() const override
    {
        return QLatin1StringView(EngineKey);
    }

    QIconEngine *clone() const override
    {
        return new NormalizedIconEngine(mSource);
    }

private:
    const QIcon mSource;
};
}

namespace KMail::IconNormalizer
{
QList<Area> areas()
{
    return {Area::MainToolBar, Area::ToolBars, Area::StatusBar, Area::Menus, Area::FolderList, Area::SettingsList, Area::Other};
}

QRect visibleBounds(const QImage &image)
{
    const QImage argb = image.convertToFormat(QImage::Format_ARGB32);
    int left = argb.width();
    int top = argb.height();
    int right = -1;
    int bottom = -1;
    for (int y = 0; y < argb.height(); ++y) {
        const auto line = reinterpret_cast<const QRgb *>(argb.constScanLine(y));
        for (int x = 0; x < argb.width(); ++x) {
            if (qAlpha(line[x]) > AlphaThreshold) {
                left = std::min(left, x);
                right = std::max(right, x);
                top = std::min(top, y);
                bottom = std::max(bottom, y);
            }
        }
    }
    if (right < 0) {
        return {};
    }
    return QRect(QPoint(left, top), QPoint(right, bottom));
}

int referenceExtent(const QSize &size, qreal scale)
{
    const bool testing = testReferences().has_value();
    const QString key = u"%1|%2x%3@%4"_s.arg(testing ? u"test"_s : QIcon::themeName()).arg(size.width()).arg(size.height()).arg(scale);
    if (const auto cached = extentCache().constFind(key); cached != extentCache().cend()) {
        return cached.value();
    }
    QList<QIcon> icons;
    if (testing) {
        icons = *testReferences();
    } else {
        for (const QString &name : referenceNames()) {
            icons.append(QIcon::fromTheme(name));
        }
    }
    QList<int> extents;
    for (const QIcon &icon : std::as_const(icons)) {
        if (!icon.isNull()) {
            if (const int extent = extentOf(icon.pixmap(size, scale)); extent > 0) {
                extents.append(extent);
            }
        }
    }
    int extent = 0;
    if (!extents.isEmpty()) {
        std::sort(extents.begin(), extents.end());
        const auto middle = extents.size() / 2;
        extent = extents.size() % 2 ? extents.at(middle) : (extents.at(middle - 1) + extents.at(middle) + 1) / 2;
    }
    extentCache().insert(key, extent);
    return extent;
}

void setReferenceIconsForTesting(const QList<QIcon> &icons)
{
    if (icons.isEmpty()) {
        testReferences().reset();
    } else {
        testReferences() = icons;
    }
    extentCache().clear();
    QPixmapCache::clear();
}

QPixmap normalizedPixmap(const QPixmap &pixmap, int extent)
{
    if (pixmap.isNull() || extent <= 0) {
        return pixmap;
    }
    const QRect bounds = visibleBounds(pixmap.toImage());
    const int current = std::max(bounds.width(), bounds.height());
    const int tolerance = std::max(MinimumTolerance, (extent + ToleranceDivisor / 2) / ToleranceDivisor);
    if (current <= 0 || std::abs(current - extent) <= tolerance) {
        return pixmap;
    }
    const qreal factor = qreal(extent) / current;
    const QSize target(std::max(1, int(std::lround(bounds.width() * factor))), std::max(1, int(std::lround(bounds.height() * factor))));
    QPixmap content = pixmap.copy(bounds).scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    // Bounds and target are device pixels, so draw the content at a ratio of 1.
    content.setDevicePixelRatio(1.0);
    QPixmap result(pixmap.size());
    result.fill(Qt::transparent);
    {
        QPainter painter(&result);
        painter.drawPixmap((result.width() - target.width()) / 2, (result.height() - target.height()) / 2, content);
    }
    result.setDevicePixelRatio(pixmap.devicePixelRatio());
    return result;
}

QIcon normalized(const QIcon &icon)
{
    if (icon.isNull() || isNormalized(icon)) {
        return icon;
    }
    return QIcon(new NormalizedIconEngine(icon));
}

bool isNormalized(const QIcon &icon)
{
    return !icon.isNull() && icon.availableSizes(ProbeMode).contains(ProbeSize);
}

void setArea(QWidget *widget, Area area)
{
    if (widget) {
        widget->setProperty(AreaProperty, static_cast<int>(area));
    }
}

Area areaOf(const QWidget *widget)
{
    for (auto current = widget; current; current = current->parentWidget()) {
        if (const QVariant marked = current->property(AreaProperty); marked.isValid()) {
            return static_cast<Area>(marked.toInt());
        }
        if (qobject_cast<const QMenu *>(current) || qobject_cast<const QMenuBar *>(current)) {
            return Area::Menus;
        }
        if (qobject_cast<const QStatusBar *>(current)) {
            return Area::StatusBar;
        }
        if (qobject_cast<const QToolBar *>(current)) {
            return current->objectName() == QLatin1StringView("mainToolBar") ? Area::MainToolBar : Area::ToolBars;
        }
    }
    return Area::Other;
}
}
