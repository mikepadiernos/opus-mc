/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "widgets/filtertabbar.h"
#include "widgets/messagelisttoolbar.h"

#include <QPointer>
#include <QWidget>

class QAction;
class QCheckBox;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;

namespace KMail
{
/**
 * The Search and Filters settings (#408), the primary place for what View >
 * Search and Filters and the toolbars' and tabs' context menus also offer.
 *
 * The check boxes mirror the View menu's checkable actions, with their wording:
 * Classic Search Row, Show Search Toolbar, Show Status Filters Toolbar, and
 * Show Filter Tabs. The position, icon size, and labels of each toolbar, and of
 * the filter tabs, mirror their context menus. The widget only holds the chosen
 * values; apply() sets the actions and the bars, so everything is saved and
 * shown as if chosen from those menus.
 */
class SearchFiltersSettingsWidget final : public QWidget
{
    Q_OBJECT
public:
    /** The main window's actions and bars this widget changes; any may be null. */
    struct Targets {
        QPointer<QAction> classicSearch;
        QPointer<QAction> showSearchToolBar;
        QPointer<QAction> showStatusFiltersToolBar;
        QPointer<QAction> showFilterTabs;
        QPointer<MessageListToolBar> searchToolBar;
        QPointer<MessageListToolBar> statusFiltersToolBar;
        QPointer<FilterTabBar> filterTabs;
    };

    explicit SearchFiltersSettingsWidget(QWidget *parent = nullptr);
    ~SearchFiltersSettingsWidget() override;

    /**
     * Shows the current state of @p targets without emitting changed(). With
     * no actions, explains that there is no main window to configure.
     */
    void setTargets(const Targets &targets);

    /** Applies the chosen values to the targets that still exist; returns whether any changed. */
    bool apply();

    /** Chooses the defaults, without applying them; emits changed() if any value changed. */
    void restoreDefaults();

Q_SIGNALS:
    /** Emitted when the user changes a value. */
    void changed();

private:
    struct ToolBarControls {
        QCheckBox *shown = nullptr;
        QComboBox *placement = nullptr;
        QComboBox *iconSize = nullptr;
        QCheckBox *labels = nullptr;
        QPushButton *configure = nullptr;
    };
    ToolBarControls addToolBarRows(QFormLayout *layout, const QString &label, const QString &name, const QString &shownText);
    void loadToolBar(const ToolBarControls &controls, const QAction *toggle, const QPointer<MessageListToolBar> &toolBar);
    static bool applyToolBar(const ToolBarControls &controls, MessageListToolBar *toolBar);
    void emitChanged();
    void updateEnabled();

    QCheckBox *const mClassic;
    ToolBarControls mSearch;
    ToolBarControls mStatusFilters;
    QCheckBox *mTabsShown = nullptr;
    QComboBox *mTabsPlacement = nullptr;
    QCheckBox *mTabsLabels = nullptr;
    QLabel *const mUnavailable;
    QWidget *const mControls;
    Targets mTargets;
    bool mLoading = false;
};
} // namespace KMail
