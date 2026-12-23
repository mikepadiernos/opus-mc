/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "linevisibilitystyle.h"

#include "stylechain.h"

#include <QApplication>
#include <QPlainTextEdit>
#include <QStyleOption>
#include <QTextEdit>

using namespace KMail;

namespace
{
bool &currentShowLines()
{
    static bool showLines = true;
    return showLines;
}

/** Whether @p widget keeps its border with lines off: popups, and text the user can type in. */
bool keepsBorder(const QWidget *widget)
{
    if (!widget) {
        return false;
    }
    const auto type = widget->window()->windowType();
    if (type == Qt::Popup || type == Qt::ToolTip) {
        return true;
    }
    if (auto text = qobject_cast<const QTextEdit *>(widget)) {
        return !text->isReadOnly();
    }
    if (auto text = qobject_cast<const QPlainTextEdit *>(widget)) {
        return !text->isReadOnly();
    }
    return false;
}
}

LineVisibilityStyle::LineVisibilityStyle(QStyle *base)
    : QProxyStyle(base)
{
}

void LineVisibilityStyle::apply(bool showLines)
{
    currentShowLines() = showLines;
    if (!showLines && !StyleChain::find<LineVisibilityStyle>(QApplication::style())) {
        // QProxyStyle takes the application style over, so QApplication does not delete it.
        QApplication::setStyle(new LineVisibilityStyle(QApplication::style()));
    }
    const auto widgets = QApplication::allWidgets();
    for (QWidget *widget : widgets) {
        widget->update();
    }
}

bool LineVisibilityStyle::showLines()
{
    return currentShowLines();
}

bool LineVisibilityStyle::hidesLinesOf(const QWidget *widget)
{
    return !currentShowLines() && !keepsBorder(widget);
}

void LineVisibilityStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    switch (element) {
    case PE_Frame:
    case PE_FrameGroupBox:
    case PE_FrameTabWidget:
    case PE_FrameTabBarBase:
    case PE_FrameDockWidget:
    case PE_FrameStatusBarItem:
    case PE_FrameWindow:
    case PE_IndicatorToolBarSeparator:
        if (hidesLinesOf(widget)) {
            return;
        }
        break;
    default:
        break;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void LineVisibilityStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // A QFrame draws its frame, and its separator line, as a shaped frame.
    if ((element == CE_ShapedFrame || element == CE_Splitter) && hidesLinesOf(widget)) {
        return;
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

void LineVisibilityStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    if (control == CC_GroupBox && hidesLinesOf(widget)) {
        if (const auto groupBox = qstyleoption_cast<const QStyleOptionGroupBox *>(option)) {
            QStyleOptionGroupBox copy(*groupBox);
            copy.subControls &= ~SC_GroupBoxFrame;
            QProxyStyle::drawComplexControl(control, &copy, painter, widget);
            return;
        }
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

int LineVisibilityStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *returnData) const
{
    // Tables paint their grid in this color; a transparent one leaves the cells without lines.
    if (hint == SH_Table_GridLineColor && hidesLinesOf(widget)) {
        return static_cast<int>(qRgba(0, 0, 0, 0));
    }
    return QProxyStyle::styleHint(hint, option, widget, returnData);
}
