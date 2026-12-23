/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "iconnormalizer.h"

#include <QProxyStyle>
#include <QSet>

namespace KMail
{
/**
 * Wraps the application's widget style so that icons in the chosen areas are
 * drawn with IconNormalizer.
 *
 * The style replaces the icon in the options of the controls it draws, before
 * the wrapped style sees them, so it works with any widget style, including
 * styles such as Breeze that draw their own icon labels. Icons painted directly
 * by a widget, such as the message list's row icons, are not affected.
 */
class IconNormalizationStyle final : public QProxyStyle
{
    Q_OBJECT
public:
    struct Options {
        /** Whether icons are normalized at all; false draws every icon at its native size. */
        bool enabled = true;
        /** The areas whose icons are normalized while enabled. */
        QSet<IconNormalizer::Area> areas;

        /** The defaults: enabled in every area. */
        [[nodiscard]] static Options defaults();
        [[nodiscard]] bool operator==(const Options &other) const = default;
    };

    /** Wraps @p base, which the new style takes ownership of. */
    explicit IconNormalizationStyle(QStyle *base);

    /**
     * Applies @p options to the application. While any area is normalized, the
     * application style is wrapped, also again after the widget style changes;
     * every widget is repainted so the change shows at once.
     */
    static void apply(const Options &options);

    /** Returns the options last passed to apply(); the defaults before that. */
    [[nodiscard]] static Options options();

    /**
     * Returns @p icon normalized when the application style is or wraps an
     * IconNormalizationStyle that normalizes the area of @p widget, otherwise
     * @p icon itself. Widgets that paint icons themselves call this.
     */
    [[nodiscard]] static QIcon iconFor(const QIcon &icon, const QWidget *widget);

    /** Returns whether icons in @p area are normalized with @p options. */
    [[nodiscard]] static bool normalizes(const Options &options, IconNormalizer::Area area);

    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override;
};
}
