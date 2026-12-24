/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QColor>
#include <QProxyStyle>

class KConfigBase;
class QAbstractItemView;
class QPalette;

namespace KMail
{
/**
 * Selected rows in the accent color (#434).
 *
 * Marked lists, such as the message list, get the accent as their selection
 * color and black or white selected text, whichever reads better on it. The
 * style wrapper fills their selected rows solid from edge to edge, over any
 * alternate-row stripe, tag color, or hover, and across the indentation of
 * threaded rows, where the branch arrows take the selected text color. Other
 * lists, and rows a list draws as selected in a color of its own, such as
 * messagelib's group headers, keep the wrapped style's look.
 *
 * The accent is the one the app shows: the focus color of a color scheme
 * chosen for the app, which carries the Plasma accent when that is on
 * (#430); otherwise the Plasma accent from kdeglobals, or the platform's.
 */
class AccentSelectionStyle final : public QProxyStyle
{
    Q_OBJECT
public:
    /** The choices in Settings, in this order. */
    enum class Choice {
        /** The widget style's selection. */
        Classic,
        /** The accent, filling the whole row. */
        Accent,
    };

    /** Wraps @p base, which the new style takes ownership of. */
    explicit AccentSelectionStyle(QStyle *base);

    /**
     * Turns accent selection on or off for every marked list. Turning it on
     * wraps the application style once, also again after the widget style
     * changes; turning it off keeps any wrapper and paints through it.
     */
    static void apply(bool enabled);
    /** Returns the value last passed to apply(); false before that. */
    [[nodiscard]] static bool isEnabled();

    /** Marks @p view, so its selected rows are in the accent while turned on; its colors follow later changes. */
    static void mark(QAbstractItemView *view);
    /** Returns whether @p widget is a marked list showing the accent now. */
    [[nodiscard]] static bool showsAccent(const QWidget *widget);

    /**
     * Returns the accent: the focus color of the scheme shown at
     * @p schemePath, else the AccentColor in @p globals (kdeglobals), else
     * the accent of @p palette.
     */
    [[nodiscard]] static QColor accentColor(const QString &schemePath, const KConfigBase &globals, const QPalette &palette);
    /** Returns the accent the application shows now. */
    [[nodiscard]] static QColor currentAccent();
    /** Returns black or white, whichever contrasts more with @p background. */
    [[nodiscard]] static QColor textOn(const QColor &background);

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override;
};
}
