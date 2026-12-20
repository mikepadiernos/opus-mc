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
 * Settings controls for a sidebar's presentation: icon size, Show labels, and
 * Restore Default.
 *
 * The widget only holds the chosen values; the settings page applies them
 * when the user saves, for example with SidebarPresentation::apply().
 */
class SidebarSettingsWidget final : public QWidget
{
    Q_OBJECT
public:
    /** Creates the controls for the main window sidebar. */
    explicit SidebarSettingsWidget(QWidget *parent = nullptr);

    /**
     * Creates the controls with @p sizes offered, in ascending order, and
     * @p defaultSize and @p defaultShowLabels restored by Restore Default.
     */
    SidebarSettingsWidget(const QList<int> &sizes, int defaultSize, bool defaultShowLabels, QWidget *parent = nullptr);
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
    [[nodiscard]] QString iconSizeText(int size) const;
    void selectIconSize(int size);
    void updateRestoreDefault();

    QComboBox *const mIconSize;
    QCheckBox *const mShowLabels;
    QPushButton *const mRestoreDefault;
    QLabel *const mUnavailable;
    const int mDefaultIconSize;
    const bool mDefaultShowLabels;
};
} // namespace KMail
