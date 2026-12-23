/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/linevisibilitystyle.h"
#include "../widgets/iconnormalizationstyle.h"
#include "../widgets/iconnormalizer.h"
#include "../widgets/stylechain.h"

#include <QApplication>
#include <QFrame>
#include <QHeaderView>
#include <QImage>
#include <QMenu>
#include <QPainter>
#include <QPlainTextEdit>
#include <QStandardItemModel>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTableView>
#include <QTest>
#include <QTextEdit>

using namespace Qt::Literals::StringLiterals;
using KMail::IconNormalizationStyle;
using KMail::LineVisibilityStyle;
namespace StyleChain = KMail::StyleChain;

namespace
{
/** Forwards to Fusion and records what reaches it, so a test can see what the line style let through. */
class RecordingStyle final : public QProxyStyle
{
public:
    RecordingStyle()
        : QProxyStyle(QStyleFactory::create(u"Fusion"_s))
    {
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override
    {
        primitives.append(element);
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override
    {
        controls.append(element);
        QProxyStyle::drawControl(element, option, painter, widget);
    }

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const override
    {
        if (control == CC_GroupBox) {
            groupBoxSubControls = option->subControls;
        }
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }

    void clear() const
    {
        primitives.clear();
        controls.clear();
        groupBoxSubControls = {};
    }

    mutable QList<PrimitiveElement> primitives;
    mutable QList<ControlElement> controls;
    mutable SubControls groupBoxSubControls;
};

/** Draws @p element through @p style and returns whether it reached the recorder. */
bool drawsPrimitive(const LineVisibilityStyle &style, const RecordingStyle *recorder, QStyle::PrimitiveElement element, const QWidget *widget = nullptr)
{
    QImage image(40, 40, QImage::Format_ARGB32_Premultiplied);
    QPainter painter(&image);
    QStyleOptionFrame option;
    option.rect = image.rect();
    recorder->clear();
    style.drawPrimitive(element, &option, &painter, widget);
    return recorder->primitives.contains(element);
}

bool drawsControl(const LineVisibilityStyle &style, const RecordingStyle *recorder, QStyle::ControlElement element, const QWidget *widget = nullptr)
{
    QImage image(40, 40, QImage::Format_ARGB32_Premultiplied);
    QPainter painter(&image);
    QStyleOptionFrame option;
    option.rect = image.rect();
    option.frameShape = QFrame::StyledPanel;
    recorder->clear();
    style.drawControl(element, &option, &painter, widget);
    return recorder->controls.contains(element);
}

/** A frameless, headerless three-by-three table, rendered to an image. */
QImage renderTable(bool showGrid)
{
    QStandardItemModel model(3, 3);
    QTableView table;
    table.setModel(&model);
    table.setFrameShape(QFrame::NoFrame);
    table.horizontalHeader()->hide();
    table.verticalHeader()->hide();
    table.setShowGrid(showGrid);
    table.resize(120, 90);
    return table.grab().toImage();
}
}

class LineVisibilityStyleTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QApplication::setStyle(QStyleFactory::create(u"Fusion"_s));
    }

    void showsLinesByDefaultWithoutWrapping()
    {
        QVERIFY(LineVisibilityStyle::showLines());
        LineVisibilityStyle::apply(true);
        QVERIFY(!StyleChain::find<LineVisibilityStyle>(QApplication::style()));
        QVERIFY(!LineVisibilityStyle::hidesLinesOf(nullptr));
    }

    void hidesFramesSeparatorsAndSplitters()
    {
        auto recorder = new RecordingStyle;
        LineVisibilityStyle style(recorder);
        const QFrame frame;

        LineVisibilityStyle::apply(false);
        for (const auto element : {QStyle::PE_Frame,
                                   QStyle::PE_FrameGroupBox,
                                   QStyle::PE_FrameTabWidget,
                                   QStyle::PE_FrameTabBarBase,
                                   QStyle::PE_FrameDockWidget,
                                   QStyle::PE_FrameStatusBarItem,
                                   QStyle::PE_IndicatorToolBarSeparator}) {
            QVERIFY2(!drawsPrimitive(style, recorder, element, &frame), qPrintable(QString::number(element)));
        }
        QVERIFY(!drawsControl(style, recorder, QStyle::CE_ShapedFrame, &frame));
        QVERIFY(!drawsControl(style, recorder, QStyle::CE_Splitter, &frame));

        // Borders that show where to type or click are kept.
        for (const auto element : {QStyle::PE_FrameLineEdit, QStyle::PE_FrameFocusRect, QStyle::PE_PanelButtonCommand, QStyle::PE_FrameMenu}) {
            QVERIFY2(drawsPrimitive(style, recorder, element, &frame), qPrintable(QString::number(element)));
        }

        LineVisibilityStyle::apply(true);
        QVERIFY(drawsPrimitive(style, recorder, QStyle::PE_Frame, &frame));
        QVERIFY(drawsControl(style, recorder, QStyle::CE_ShapedFrame, &frame));
        QVERIFY(drawsControl(style, recorder, QStyle::CE_Splitter, &frame));
    }

    void keepsBordersOfEditableTextAndPopups()
    {
        auto recorder = new RecordingStyle;
        LineVisibilityStyle style(recorder);
        LineVisibilityStyle::apply(false);

        QTextEdit text;
        QVERIFY(drawsControl(style, recorder, QStyle::CE_ShapedFrame, &text));
        text.setReadOnly(true);
        QVERIFY(!drawsControl(style, recorder, QStyle::CE_ShapedFrame, &text));

        QPlainTextEdit plain;
        QVERIFY(drawsControl(style, recorder, QStyle::CE_ShapedFrame, &plain));
        plain.setReadOnly(true);
        QVERIFY(!drawsControl(style, recorder, QStyle::CE_ShapedFrame, &plain));

        QWidget popup(nullptr, Qt::Popup);
        auto inPopup = new QFrame(&popup);
        QVERIFY(drawsControl(style, recorder, QStyle::CE_ShapedFrame, inPopup));

        LineVisibilityStyle::apply(true);
    }

    void groupBoxesKeepTheirTitle()
    {
        auto recorder = new RecordingStyle;
        LineVisibilityStyle style(recorder);
        QImage image(80, 60, QImage::Format_ARGB32_Premultiplied);
        QPainter painter(&image);
        QStyleOptionGroupBox option;
        option.rect = image.rect();
        option.text = u"Title"_s;
        option.subControls = QStyle::SC_GroupBoxFrame | QStyle::SC_GroupBoxLabel;

        LineVisibilityStyle::apply(false);
        style.drawComplexControl(QStyle::CC_GroupBox, &option, &painter, nullptr);
        QCOMPARE(recorder->groupBoxSubControls, QStyle::SubControls(QStyle::SC_GroupBoxLabel));

        LineVisibilityStyle::apply(true);
        style.drawComplexControl(QStyle::CC_GroupBox, &option, &painter, nullptr);
        QCOMPARE(recorder->groupBoxSubControls, QStyle::SC_GroupBoxFrame | QStyle::SC_GroupBoxLabel);
    }

    void tableGridLinesDisappear()
    {
        auto recorder = new RecordingStyle;
        LineVisibilityStyle style(recorder);
        const QTableView table;
        const int shown = recorder->styleHint(QStyle::SH_Table_GridLineColor, nullptr, &table);

        LineVisibilityStyle::apply(false);
        QCOMPARE(style.styleHint(QStyle::SH_Table_GridLineColor, nullptr, &table), 0);
        LineVisibilityStyle::apply(true);
        QCOMPARE(style.styleHint(QStyle::SH_Table_GridLineColor, nullptr, &table), shown);
    }

    void tablesPaintAsIfTheyHadNoGrid()
    {
        // The calendar's month grid is a table: with lines off it looks like a table without a grid.
        LineVisibilityStyle::apply(true);
        const QImage withoutGrid = renderTable(false);
        const QImage withGrid = renderTable(true);
        QVERIFY(withGrid != withoutGrid);

        LineVisibilityStyle::apply(false);
        QVERIFY(StyleChain::find<LineVisibilityStyle>(QApplication::style()));
        QCOMPARE(renderTable(true), withoutGrid);

        LineVisibilityStyle::apply(true);
        QCOMPARE(renderTable(true), withGrid);
    }

    void wrapsOnceAndWorksWithIconNormalization()
    {
        LineVisibilityStyle::apply(false);
        QStyle *wrapped = QApplication::style();
        LineVisibilityStyle::apply(false);
        QCOMPARE(QApplication::style(), wrapped);

        // Icon normalization wraps the line style, and finds itself through it.
        IconNormalizationStyle::apply(IconNormalizationStyle::Options::defaults());
        QVERIFY(StyleChain::find<IconNormalizationStyle>(QApplication::style()));
        QVERIFY(StyleChain::find<LineVisibilityStyle>(QApplication::style()));
        QStyle *both = QApplication::style();
        IconNormalizationStyle::apply(IconNormalizationStyle::Options::defaults());
        LineVisibilityStyle::apply(false);
        QCOMPARE(QApplication::style(), both);

        QWidget window;
        QMenu menu(&window);
        QPixmap pixmap(32, 32);
        pixmap.fill(Qt::red);
        QVERIFY(KMail::IconNormalizer::isNormalized(IconNormalizationStyle::iconFor(QIcon(pixmap), &menu)));

        LineVisibilityStyle::apply(true);
        QVERIFY(!LineVisibilityStyle::hidesLinesOf(&menu));
    }
};

QTEST_MAIN(LineVisibilityStyleTest)
#include "linevisibilitystyletest.moc"
