/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;

namespace KMail
{
/**
 * Settings controls for the main toolbar sidebar: icon size, Show labels, and
 * Restore Default.
 *
 * The widget only holds the chosen values; the settings page applies them
 * with SidebarPresentation::apply() when the user saves.
 */
class SidebarSettingsWidget final : public QWidget
{
    Q_OBJECT
public:
    explicit SidebarSettingsWidget(QWidget *parent = nullptr);
    ~SidebarSettingsWidget() override;

    /**
     * Shows @p size and @p showLabels without emitting changed(). A size the
     * offered list lacks, such as one chosen from the toolbar context menu, is
     * added to the list.
     */
    void setValues(int size, bool showLabels);

    /** Returns the selected icon size, in pixels. */
    [[nodiscard]] int iconSize() const;

    /** Returns whether labels should show beside the icons. */
    [[nodiscard]] bool showLabels() const;

    /**
     * Selects the default size and turns labels off. Emits changed() when this
     * differs from the current selection.
     */
    void restoreDefaults();

    /**
     * Enables the controls, or disables them and explains that there is no
     * main window sidebar to configure.
     */
    void setSidebarAvailable(bool available);

Q_SIGNALS:
    /** Emitted when the user changes a value. */
    void changed();

private:
    void selectIconSize(int size);
    void updateRestoreDefault();

    QComboBox *const mIconSize;
    QCheckBox *const mShowLabels;
    QPushButton *const mRestoreDefault;
    QLabel *const mUnavailable;
};
} // namespace KMail
