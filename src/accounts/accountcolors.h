/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KSharedConfig>

#include <QColor>
#include <QList>
#include <QObject>
#include <QString>

#include <optional>

class QIcon;
class QMenu;
class QWidget;

namespace KMail
{
/**
 * Account colors (docs/philosophy/design.md, "Account colors"): an optional
 * color per account, keyed by its Akonadi resource identifier and saved in the
 * app's configuration. No color, the default, follows the theme.
 *
 * A colored account header is filled with the color, and its text is black or
 * white, whichever contrasts more. One of the two always reaches the 4.5:1
 * contrast ratio, so no color needs adjusting. When the system asks for high
 * contrast, the color becomes a stripe at the header's leading edge and the
 * header keeps the theme's colors.
 */
class AccountColors final : public QObject
{
    Q_OBJECT
public:
    static constexpr const char *configGroupName = "AccountColors";

    struct NamedColor {
        QString name;
        QColor color;
    };

    /** The palette offered in color menus, with translated names. */
    [[nodiscard]] static QList<NamedColor> palette();

    /** Returns the WCAG contrast ratio of @p first and @p second, from 1 to 21. */
    [[nodiscard]] static double contrastRatio(const QColor &first, const QColor &second);

    /** Returns black or white, whichever contrasts more with @p fill. */
    [[nodiscard]] static QColor readableTextColor(const QColor &fill);

    explicit AccountColors(KSharedConfig::Ptr config, QObject *parent = nullptr);
    ~AccountColors() override;

    /** Returns the color of the account @p resource, or an invalid color for none. */
    [[nodiscard]] QColor color(const QString &resource) const;

    /** Saves @p color for the account @p resource; an invalid color removes it. */
    void setColor(const QString &resource, const QColor &color);

    /** Whether the system asks for high contrast; false without a GUI application or before Qt 6.10. */
    [[nodiscard]] static bool systemHighContrast();

    /** Whether colors show as stripes: the system asks for high contrast, unless overridden. */
    [[nodiscard]] bool highContrast() const;

    /** Replaces the system's contrast preference, for tests; nothing follows it again. */
    void setHighContrastOverride(std::optional<bool> highContrast);

    /**
     * Adds an "Account Color" submenu for @p resource to @p menu: the palette,
     * Custom…, which asks with a color dialog parented to @p dialogParent, and
     * None. The current choice is checked.
     */
    void addMenu(QMenu *menu, const QString &resource, QWidget *dialogParent);

    /** Adds the same choices as addMenu() directly to @p menu. */
    void addChoices(QMenu *menu, const QString &resource, QWidget *dialogParent);

    /** Returns a small rounded swatch of @p color, for menus and lists. */
    [[nodiscard]] static QIcon swatch(const QColor &color);

Q_SIGNALS:
    void colorChanged(const QString &resource);
    /** Emitted when highContrast() changes. */
    void highContrastChanged();

private:
    KSharedConfig::Ptr mConfig;
    std::optional<bool> mHighContrastOverride;
};
} // namespace KMail
