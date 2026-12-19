/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accentfoldericon.h"

#include <QGuiApplication>
#include <QHash>
#include <QIconEngine>
#include <QPainter>
#include <QPalette>
#include <QPixmapCache>

#include <algorithm>
#include <array>
#include <cmath>

using namespace Qt::Literals::StringLiterals;

namespace
{
// Pixels below this HSL saturation are greys, outlines, or highlights and keep their colour.
constexpr float MinimumSaturation = 0.2f;
constexpr int HueBins = 36;
// Hues within this distance of the dominant hue, in turns, are recoloured.
constexpr float HueTolerance = 30.0f / 360.0f;
// Differences below this are treated as the dominant colour itself.
constexpr float ColourEpsilon = 1.0f / 512.0f;
// KIconColors blends this share of the highlighted-text colour into the accent of selected icons.
constexpr float SelectedTextShare = 0.15f;

struct DominantColour {
    float hue = -1.0f;
    float saturation = 0.0f;
    float lightness = 0.0f;
};

bool isFolderIconName(const QString &name)
{
    return name.startsWith("folder"_L1) || name.startsWith("mail-folder"_L1) || name.startsWith("inode-directory"_L1);
}

bool isChromatic(const QColor &colour)
{
    return colour.alpha() > 0 && colour.hslSaturationF() >= MinimumSaturation;
}

bool isNearHue(const QColor &colour, float hue)
{
    const float distance = std::abs(colour.hslHueF() - hue);
    return std::min(distance, 1.0f - distance) <= HueTolerance;
}

DominantColour dominantColour(const QImage &image)
{
    std::array<float, HueBins> weights{};
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor colour = image.pixelColor(x, y);
            if (isChromatic(colour)) {
                weights[std::min(int(colour.hslHueF() * HueBins), HueBins - 1)] += colour.alphaF() * colour.hslSaturationF();
            }
        }
    }
    const auto strongest = std::max_element(weights.cbegin(), weights.cend());
    if (*strongest <= 0.0f) {
        return {};
    }
    DominantColour dominant;
    dominant.hue = (float(std::distance(weights.cbegin(), strongest)) + 0.5f) / HueBins;
    // The most common colour of that hue is the icon's body colour; it maps exactly to the target.
    QHash<QRgb, float> coverage;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor colour = image.pixelColor(x, y);
            if (isChromatic(colour) && isNearHue(colour, dominant.hue)) {
                coverage[colour.rgb()] += colour.alphaF();
            }
        }
    }
    const QColor body(std::max_element(coverage.cbegin(), coverage.cend()).key());
    dominant.saturation = body.hslSaturationF();
    dominant.lightness = body.lightnessF();
    return dominant;
}

// Maps 0 to 0, @p reference to @p target, and 1 to 1, linearly on each side.
float remap(float value, float reference, float target)
{
    if (value <= reference) {
        return target * value / reference;
    }
    return target + (1.0f - target) * (value - reference) / (1.0f - reference);
}

QColor replacementFor(const QColor &colour, const DominantColour &dominant, const QColor &target)
{
    const float saturation = colour.hslSaturationF();
    const float lightness = colour.lightnessF();
    QColor replacement = std::abs(saturation - dominant.saturation) < ColourEpsilon && std::abs(lightness - dominant.lightness) < ColourEpsilon
        ? target
        : QColor::fromHslF(target.hslHueF(),
                           remap(saturation, dominant.saturation, target.hslSaturationF()),
                           remap(lightness, dominant.lightness, target.lightnessF()));
    replacement.setAlpha(colour.alpha());
    return replacement;
}

QImage recoloured(const QImage &source, const QColor &target)
{
    QImage image = source.convertToFormat(QImage::Format_ARGB32);
    const DominantColour dominant = dominantColour(image);
    if (dominant.hue < 0.0f) {
        return source;
    }
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor colour = image.pixelColor(x, y);
            if (isChromatic(colour) && isNearHue(colour, dominant.hue)) {
                image.setPixelColor(x, y, replacementFor(colour, dominant, target));
            }
        }
    }
    return image;
}

QColor accentColour(QIcon::Mode mode)
{
    const QPalette palette = QGuiApplication::palette();
    const QColor accent = palette.color(QPalette::Accent);
    if (mode != QIcon::Selected) {
        return accent;
    }
    const QColor text = palette.color(QPalette::HighlightedText);
    const auto blend = [](float accentPart, float textPart) {
        return accentPart * (1.0f - SelectedTextShare) + textPart * SelectedTextShare;
    };
    QColor selected;
    selected.setRgbF(blend(accent.redF(), text.redF()), blend(accent.greenF(), text.greenF()), blend(accent.blueF(), text.blueF()), accent.alphaF());
    return selected;
}

class AccentFolderEngine final : public QIconEngine
{
public:
    explicit AccentFolderEngine(const QIcon &source)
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
        if (mode == QIcon::Disabled || source.isNull()) {
            return source;
        }
        const QColor colour = accentColour(mode);
        const QString cacheKey = u"opus-mc-accent-folder-%1-%2"_s.arg(source.cacheKey()).arg(colour.rgba());
        QPixmap tinted;
        if (!QPixmapCache::find(cacheKey, &tinted)) {
            tinted = QPixmap::fromImage(recoloured(source.toImage(), colour));
            tinted.setDevicePixelRatio(source.devicePixelRatio());
            QPixmapCache::insert(cacheKey, tinted);
        }
        return tinted;
    }

    QSize actualSize(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        return mSource.actualSize(size, mode, state);
    }

    QList<QSize> availableSizes(QIcon::Mode mode, QIcon::State state) override
    {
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
        return u"AccentFolderIcon"_s;
    }

    QIconEngine *clone() const override
    {
        return new AccentFolderEngine(mSource);
    }

private:
    const QIcon mSource;
};
}

QIcon KMail::AccentFolderIcon::followAccent(const QIcon &icon)
{
    if (icon.isNull() || !isFolderIconName(icon.name())) {
        return icon;
    }
    return QIcon(new AccentFolderEngine(icon));
}
