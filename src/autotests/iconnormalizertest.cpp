/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/iconnormalizer.h"
#include "../configuredialog/iconnormalizationsettingswidget.h"
#include "../widgets/iconnormalizationstyle.h"

#include <QApplication>
#include <QCheckBox>
#include <QIconEngine>
#include <QImage>
#include <QMenu>
#include <QPainter>
#include <QSignalSpy>
#include <QStatusBar>
#include <QStyleFactory>
#include <QTest>
#include <QToolBar>
#include <QToolButton>

#include <cmath>

using namespace Qt::Literals::StringLiterals;
using KMail::IconNormalizationSettingsWidget;
using KMail::IconNormalizationStyle;
namespace Normalizer = KMail::IconNormalizer;
using Area = KMail::IconNormalizer::Area;

namespace
{
const QColor Ink(0xd0, 0x10, 0x20);

/** A themed-icon stand-in: a centred @p Ink box covering @p width and @p height of the canvas. */
class BoxIconEngine final : public QIconEngine
{
public:
    BoxIconEngine(qreal width, qreal height, const QString &name)
        : mWidth(width)
        , mHeight(height)
        , mName(name)
    {
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override
    {
        painter->drawPixmap(rect, scaledPixmap(rect.size(), mode, state, painter->device()->devicePixelRatio()));
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize &size, QIcon::Mode, QIcon::State, qreal scale) override
    {
        QPixmap pixmap(size * scale);
        pixmap.fill(Qt::transparent);
        const int width = std::lround(pixmap.width() * mWidth);
        const int height = std::lround(pixmap.height() * mHeight);
        QPainter painter(&pixmap);
        painter.fillRect(QRect((pixmap.width() - width) / 2, (pixmap.height() - height) / 2, width, height), Ink);
        painter.end();
        pixmap.setDevicePixelRatio(scale);
        return pixmap;
    }

    QString iconName() override
    {
        return mName;
    }

    QIconEngine *clone() const override
    {
        return new BoxIconEngine(mWidth, mHeight, mName);
    }

private:
    const qreal mWidth;
    const qreal mHeight;
    const QString mName;
};

QIcon box(qreal fraction, const QString &name = u"box"_s)
{
    return QIcon(new BoxIconEngine(fraction, fraction, name));
}

QIcon box(qreal width, qreal height)
{
    return QIcon(new BoxIconEngine(width, height, u"box"_s));
}

int extentOf(const QImage &image)
{
    const QRect bounds = Normalizer::visibleBounds(image);
    return std::max(bounds.width(), bounds.height());
}

/** The bounds of @p Ink pixels, ignoring whatever the widget style draws around them. */
QRect inkBounds(const QImage &image)
{
    QRect bounds;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor colour = image.pixelColor(x, y);
            if (colour.red() > 150 && colour.green() < 80 && colour.blue() < 80) {
                bounds |= QRect(x, y, 1, 1);
            }
        }
    }
    return bounds;
}

/** Reference icons whose median extent at 32 px is 20 px. */
QList<QIcon> references()
{
    return {box(0.5), box(0.6), box(0.625), box(0.7), box(0.9), QIcon()};
}

IconNormalizationStyle::Options only(QSet<Area> areas)
{
    IconNormalizationStyle::Options options;
    options.areas = areas;
    return options;
}
}

class IconNormalizerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QApplication::setStyle(QStyleFactory::create(u"Fusion"_s));
    }

    void init()
    {
        Normalizer::setReferenceIconsForTesting(references());
    }

    void cleanup()
    {
        IconNormalizationStyle::apply(IconNormalizationStyle::Options::defaults());
        Normalizer::setReferenceIconsForTesting({});
    }

    void visibleBoundsIgnoresTransparentAndFaintPixels()
    {
        QImage image(32, 32, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QCOMPARE(Normalizer::visibleBounds(image), QRect());
        image.setPixelColor(0, 0, QColor(0, 0, 0, 5));
        QPainter(&image).fillRect(QRect(4, 6, 20, 10), Ink);
        QCOMPARE(Normalizer::visibleBounds(image), QRect(4, 6, 20, 10));
    }

    void normalizedPixmapScalesAndCentresContent_data()
    {
        QTest::addColumn<qreal>("scale");
        QTest::newRow("1x") << 1.0;
        QTest::newRow("2x") << 2.0;
    }

    void normalizedPixmapScalesAndCentresContent()
    {
        QFETCH(qreal, scale);
        const QPixmap source = box(0.875).pixmap(QSize(32, 32), scale);
        const int extent = std::lround(20 * scale);
        const QPixmap result = Normalizer::normalizedPixmap(source, extent);
        QCOMPARE(result.size(), source.size());
        QCOMPARE(result.devicePixelRatio(), scale);
        const QRect bounds = Normalizer::visibleBounds(result.toImage());
        QVERIFY2(std::abs(std::max(bounds.width(), bounds.height()) - extent) <= 1, qPrintable(u"extent %1"_s.arg(bounds.width())));
        QVERIFY(std::abs(bounds.center().x() - result.width() / 2) <= 1);
        QVERIFY(std::abs(bounds.center().y() - result.height() / 2) <= 1);
    }

    void normalizedPixmapEnlargesSmallContentAndKeepsItsAspectRatio()
    {
        QCOMPARE(extentOf(Normalizer::normalizedPixmap(box(0.375).pixmap(32), 20).toImage()), 20);
        const QRect bounds = Normalizer::visibleBounds(Normalizer::normalizedPixmap(box(0.875, 0.4375).pixmap(32), 20).toImage());
        QVERIFY(std::abs(bounds.width() - 20) <= 1);
        QVERIFY(std::abs(bounds.height() - 10) <= 1);
    }

    void normalizedPixmapKeepsNearMatchesAndEmptyPixmaps()
    {
        const QPixmap near = box(0.65625).pixmap(32);
        QCOMPARE(extentOf(near.toImage()), 21);
        QCOMPARE(Normalizer::normalizedPixmap(near, 20).toImage(), near.toImage());
        QPixmap empty(32, 32);
        empty.fill(Qt::transparent);
        QCOMPARE(Normalizer::normalizedPixmap(empty, 20).toImage(), empty.toImage());
        QCOMPARE(Normalizer::normalizedPixmap(box(0.875).pixmap(32), 0).toImage(), box(0.875).pixmap(32).toImage());
    }

    void referenceExtentIsTheMedianOfTheReferenceIcons()
    {
        QCOMPARE(Normalizer::referenceExtent(QSize(32, 32), 1.0), 20);
        QCOMPARE(Normalizer::referenceExtent(QSize(32, 32), 2.0), 40);
        QCOMPARE(Normalizer::referenceExtent(QSize(16, 16), 1.0), 10);
        Normalizer::setReferenceIconsForTesting({QIcon()});
        QCOMPARE(Normalizer::referenceExtent(QSize(32, 32), 1.0), 0);
    }

    void normalizedIconsDrawAtTheReferenceExtent()
    {
        const QIcon source = box(0.9, u"mail-message-symbolic"_s);
        const QIcon icon = Normalizer::normalized(source);
        QVERIFY(Normalizer::isNormalized(icon));
        QVERIFY(!Normalizer::isNormalized(source));
        QCOMPARE(icon.name(), u"mail-message-symbolic"_s);
        QCOMPARE(extentOf(icon.pixmap(QSize(32, 32)).toImage()), 20);
        QCOMPARE(extentOf(icon.pixmap(QSize(32, 32), 2.0).toImage()), 40);
        QCOMPARE(extentOf(icon.pixmap(QSize(32, 32), 1.0, QIcon::Disabled).toImage()), 20);
        QCOMPARE(Normalizer::normalized(icon).cacheKey(), icon.cacheKey());
        QVERIFY(Normalizer::normalized(QIcon()).isNull());
        QVERIFY(!Normalizer::isNormalized(Normalizer::normalized(QIcon())));

        Normalizer::setReferenceIconsForTesting({QIcon()});
        QCOMPARE(extentOf(icon.pixmap(QSize(32, 32)).toImage()), 29);
    }

    void areasFollowTheNearestKnownAncestor()
    {
        QCOMPARE(Normalizer::areaOf(nullptr), Area::Other);
        QWidget window;
        QCOMPARE(Normalizer::areaOf(&window), Area::Other);
        auto mainToolBar = new QToolBar(&window);
        mainToolBar->setObjectName(u"mainToolBar"_s);
        QCOMPARE(Normalizer::areaOf(new QToolButton(mainToolBar)), Area::MainToolBar);
        auto composerToolBar = new QToolBar(&window);
        composerToolBar->setObjectName(u"htmlToolBar"_s);
        QCOMPARE(Normalizer::areaOf(new QToolButton(composerToolBar)), Area::ToolBars);
        auto statusBar = new QStatusBar(&window);
        QCOMPARE(Normalizer::areaOf(new QToolButton(statusBar)), Area::StatusBar);
        QMenu menu(&window);
        QCOMPARE(Normalizer::areaOf(&menu), Area::Menus);
        auto folders = new QWidget(&window);
        Normalizer::setArea(folders, Area::FolderList);
        auto header = new QToolButton(new QWidget(folders));
        QCOMPARE(Normalizer::areaOf(header), Area::FolderList);
        QCOMPARE(Normalizer::areaOf(new QToolButton(new QToolBar(folders))), Area::ToolBars);
        QCOMPARE(Normalizer::areas().size(), 7);
    }

    void optionsChooseTheNormalizedAreas()
    {
        const auto defaults = IconNormalizationStyle::Options::defaults();
        QVERIFY(defaults.enabled);
        for (const Area area : Normalizer::areas()) {
            QVERIFY(IconNormalizationStyle::normalizes(defaults, area));
        }
        auto menusOnly = only({Area::Menus});
        QVERIFY(IconNormalizationStyle::normalizes(menusOnly, Area::Menus));
        QVERIFY(!IconNormalizationStyle::normalizes(menusOnly, Area::StatusBar));
        menusOnly.enabled = false;
        QVERIFY(!IconNormalizationStyle::normalizes(menusOnly, Area::Menus));
    }

    void iconForFollowsTheAppliedOptions()
    {
        QWidget window;
        QMenu menu(&window);
        auto toolBar = new QToolBar(&window);
        auto button = new QToolButton(toolBar);
        const QIcon icon = box(0.9);

        IconNormalizationStyle::apply(only({Area::Menus}));
        QVERIFY(qobject_cast<IconNormalizationStyle *>(QApplication::style()));
        QCOMPARE(IconNormalizationStyle::options(), only({Area::Menus}));
        QVERIFY(Normalizer::isNormalized(IconNormalizationStyle::iconFor(icon, &menu)));
        QVERIFY(!Normalizer::isNormalized(IconNormalizationStyle::iconFor(icon, button)));

        auto disabled = IconNormalizationStyle::Options::defaults();
        disabled.enabled = false;
        IconNormalizationStyle::apply(disabled);
        QVERIFY(!Normalizer::isNormalized(IconNormalizationStyle::iconFor(icon, &menu)));
    }

    void toolButtonsDrawNormalizedIcons()
    {
        QWidget window;
        auto toolBar = new QToolBar(&window);
        toolBar->setObjectName(u"mainToolBar"_s);
        toolBar->setIconSize(QSize(32, 32));
        auto action = toolBar->addAction(box(0.9), u"Mail"_s);
        window.resize(200, 80);
        toolBar->resize(200, 60);

        IconNormalizationStyle::apply(IconNormalizationStyle::Options::defaults());
        QWidget *button = toolBar->widgetForAction(action);
        QVERIFY(button);
        QRect bounds = inkBounds(button->grab().toImage());
        QVERIFY2(std::abs(std::max(bounds.width(), bounds.height()) - 20) <= 1, qPrintable(u"normalized extent %1"_s.arg(bounds.width())));

        IconNormalizationStyle::apply(only({Area::Menus}));
        bounds = inkBounds(button->grab().toImage());
        QVERIFY2(std::abs(std::max(bounds.width(), bounds.height()) - 29) <= 1, qPrintable(u"native extent %1"_s.arg(bounds.width())));
    }

    void settingsWidgetEditsTheOptions()
    {
        IconNormalizationSettingsWidget widget;
        QSignalSpy changed(&widget, &IconNormalizationSettingsWidget::changed);
        QCOMPARE(widget.options(), IconNormalizationStyle::Options::defaults());

        auto chosen = only({Area::MainToolBar, Area::Menus});
        widget.setOptions(chosen);
        QCOMPARE(widget.options(), chosen);
        QCOMPARE(changed.count(), 0);

        const auto boxes = widget.findChildren<QCheckBox *>();
        QCOMPARE(boxes.size(), Normalizer::areas().size() + 1);
        auto master = boxes.first();
        QVERIFY(master->isChecked());
        master->click();
        QCOMPARE(changed.count(), 1);
        QVERIFY(!widget.options().enabled);
        for (const auto checkBox : boxes.mid(1)) {
            QVERIFY(!checkBox->isEnabled());
        }
        QCOMPARE(widget.options().areas, chosen.areas);

        widget.restoreDefaults();
        QCOMPARE(widget.options(), IconNormalizationStyle::Options::defaults());
        QCOMPARE(changed.count(), 2);
        widget.restoreDefaults();
        QCOMPARE(changed.count(), 2);
        QVERIFY(!IconNormalizationSettingsWidget::areaName(Area::StatusBar).isEmpty());
    }
};

QTEST_MAIN(IconNormalizerTest)
#include "iconnormalizertest.moc"
