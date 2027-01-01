/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QColor>
#include <QList>
#include <QPointer>
#include <QStringList>
#include <QTabBar>

#include <optional>

class KConfigGroup;
class QLineEdit;

namespace KMail
{
class StatusFilterActions;

/**
 * Filter tabs below or above the message list (#237), in the style of The
 * Bat!: **All**, **Unread**, **Flagged**, and **With Attachments** by default,
 * and any search and status filters saved as a tab. Each tab is a view of the
 * current folder: choosing it sets the search field and the status filters to
 * its own, through the same field and actions as the toolbars, so it never
 * moves mail, changes flags, or runs rules. The tab follows when the search
 * or filters change another way. Off by default.
 *
 * **All** stays first and cannot be renamed, recolored, or closed. Other tabs
 * can be renamed, given a color, closed, and dragged into another order;
 * **Restore Default Tabs** brings back the default set.
 *
 * A tab's color is a stripe at its leading edge, beside its icon and label, so
 * the color is never the only way to tell tabs apart. A color that contrasts
 * less than 3:1 with the bar, or any color while the system asks for high
 * contrast, is outlined in the text color; in high contrast the stripe is also
 * wider.
 *
 * Left and Right step between the tabs, as in any tab bar, and Home and End
 * choose the first and the last. The scroll buttons show when the tabs do not
 * fit.
 */
class FilterTabBar : public QTabBar
{
    Q_OBJECT
public:
    struct Tab {
        QString name;
        QString iconName;
        /** The status filters' object names the tab checks; none for All. */
        QStringList statuses;
        /** The text the tab puts in the search field; empty for none. */
        QString search;
        /** The tab's color, or an invalid color for none. */
        QColor color;

        friend bool operator==(const Tab &, const Tab &) = default;
    };

    enum class Placement {
        Above,
        Below,
    };

    /** Returns the default tabs, All first. */
    [[nodiscard]] static QList<Tab> defaultTabs();

    explicit FilterTabBar(StatusFilterActions *filters, QWidget *parent = nullptr);
    ~FilterTabBar() override;

    /** Follows the search field of @p searchRow, the current tab's messagelib search row, or none. */
    void setSearchRow(QWidget *searchRow);

    [[nodiscard]] QList<Tab> tabs() const;
    /** Shows @p tabs; All is put back first when it is missing or moved. */
    void setTabs(const QList<Tab> &tabs);

    /** Adds a tab named @p name with the current search and status filters, chooses it, and returns its index. */
    int saveCurrentAsTab(const QString &name);
    /** Renames the tab at @p index, except All. Returns whether it changed. */
    bool renameTab(int index, const QString &name);
    /** Closes the tab at @p index, except All; the filter stays as it is. Returns whether it closed. */
    bool closeTab(int index);
    /** Sets the color of the tab at @p index, except All; an invalid color removes it. Returns whether it changed. */
    bool setTabColor(int index, const QColor &color);
    void restoreDefaultTabs();

    /** Returns the index of the tab named @p name, or -1. */
    [[nodiscard]] int indexOfTab(const QString &name) const;
    /** Chooses the tab at @p index and applies its filter, also when it is already chosen. */
    void chooseTab(int index);
    /**
     * Chooses the tab @p index for a folder, as its remembered tab does,
     * without counting it as the user's choice: tabApplied() is not emitted.
     */
    void restoreTab(int index);
    /** Chooses the next tab, or the first after the last. */
    void chooseNextTab();
    /** Chooses the previous tab, or the last before the first. */
    void choosePreviousTab();
    /**
     * Returns why the tab at @p index cannot filter the current list, such as
     * a search without a search field, or an empty string when it can.
     */
    [[nodiscard]] QString unavailableReason(int index) const;

    /** Whether colors are outlined and wider: the system asks for high contrast, unless overridden. */
    [[nodiscard]] bool highContrast() const;
    /** Replaces the system's contrast preference, for tests. */
    void setHighContrastOverride(std::optional<bool> highContrast);
    /** Returns where the color stripe of the tab at @p index is drawn, or an empty rectangle without a color. */
    [[nodiscard]] QRect colorStripeRect(int index) const;
    /** Whether the stripe of @p color is outlined: in high contrast, or below 3:1 against the bar. */
    [[nodiscard]] bool outlinesColor(const QColor &color) const;

    [[nodiscard]] bool isOn() const;
    /** Turns the tabs on or off; off keeps the active filter. */
    void setOn(bool on);
    [[nodiscard]] Placement placement() const;
    void setPlacement(Placement placement);
    [[nodiscard]] bool showLabels() const;
    /** Shows labels beside the icons, or icons only, with the label as tooltip and accessible name. */
    void setShowLabels(bool show);
    /** Sets the placement and labels, and emits settingsChanged() if either changed, as the context menu does. */
    void changeAppearance(Placement placement, bool showLabels);

    static constexpr Placement defaultPlacement = Placement::Below;
    static constexpr bool defaultShowLabels = true;

    /** Reads the tabs, whether they are on, where they are, and whether they show labels; missing keys keep the defaults. */
    void load(const KConfigGroup &group);
    void save(KConfigGroup &group) const;

    /** Builds the context menu for the tab at @p index, or for the bar when it is -1, into @p menu. */
    void fillMenu(QMenu *menu, int index = -1);
    /** Asks for a name, then saves the current search and filters as a tab. */
    void askSaveAsTab();

Q_SIGNALS:
    /** The tabs, being on, the placement, or the labels changed from the tabs; save and place them again. */
    void settingsChanged();
    /** The chosen tab changed, by choosing it or by following the filters. */
    void activeTabChanged(int index);
    /**
     * The user chose the tab @p index, by clicking it, from the keyboard, or
     * with a shortcut, even the tab already chosen; not by following the
     * filters or by a folder's remembered tab.
     */
    void tabApplied(int index);
    /** The tab named @p from is now named @p to. */
    void tabRenamed(const QString &from, const QString &to);

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    [[nodiscard]] QSize tabSizeHint(int index) const override;

private:
    void rebuild(int current);
    void applyLabels();
    void applyTab(int index);
    void followFilters();
    void fillColorMenu(QMenu *menu, int index);
    [[nodiscard]] QString currentSearch() const;

    QPointer<StatusFilterActions> mFilters;
    QPointer<QLineEdit> mSearchField;
    QMetaObject::Connection mSearchConnection;
    QList<Tab> mTabs;
    bool mOn = false;
    Placement mPlacement = defaultPlacement;
    bool mShowLabels = defaultShowLabels;
    std::optional<bool> mHighContrastOverride;
    /** Set while the bar changes the current tab or applies one, so neither reacts to the other. */
    bool mBusy = false;
    /** While restoreTab() chooses a tab, which is not the user's choice. */
    bool mRestoring = false;
    /** The chosen tab a left button press is on, applied again if the click completes on it; -1 otherwise. */
    int mPressedChosenTab = -1;
    /** While tabs move, so the current index that follows a tab is not taken as a choice. */
    bool mMoving = false;
};
} // namespace KMail
