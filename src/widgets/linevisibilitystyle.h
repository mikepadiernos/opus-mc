/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QProxyStyle>

namespace KMail
{
/**
 * Wraps the application's widget style so that, while lines are turned off,
 * the lines that separate and frame areas are not painted: view and panel
 * frames, separator lines, splitter handles, group box, tab widget, toolbar
 * separator, dock, and status bar frames, and table grid lines such as the
 * calendar's month grid.
 *
 * Only painting is skipped. Every size stays as the wrapped style reports it,
 * so turning lines off or on never moves anything. Controls whose border shows
 * where to type or click keep it: line edits, editable text areas, buttons,
 * combo and spin boxes, focus rectangles, and popups such as menus and
 * tooltips.
 */
class LineVisibilityStyle final : public QProxyStyle
{
    Q_OBJECT
public:
    /** Wraps @p base, which the new style takes ownership of. */
    explicit LineVisibilityStyle(QStyle *base);

    /**
     * Shows or hides lines across the application and repaints every widget.
     * Hiding wraps the application style once, also again after the widget
     * style changes; showing keeps any wrapper and paints through it.
     */
    static void apply(bool showLines);

    /** Returns the value last passed to apply(); true before that. */
    [[nodiscard]] static bool showLines();

    /** Returns whether lines are hidden for @p widget: they are turned off and @p widget does not keep its border. */
    [[nodiscard]] static bool hidesLinesOf(const QWidget *widget);

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override;
    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override;
    int styleHint(StyleHint hint, const QStyleOption *option = nullptr, const QWidget *widget = nullptr, QStyleHintReturn *returnData = nullptr) const override;
};
}
