/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QPointer>
#include <QStringList>
#include <QTabBar>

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
 * **All** stays first and cannot be renamed or closed. Other tabs can be
 * renamed, closed, and dragged into another order; **Restore Default Tabs**
 * brings back the default set.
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
    void restoreDefaultTabs();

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

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void rebuild(int current);
    void applyLabels();
    void applyTab(int index);
    void followFilters();
    [[nodiscard]] QString currentSearch() const;

    QPointer<StatusFilterActions> mFilters;
    QPointer<QLineEdit> mSearchField;
    QMetaObject::Connection mSearchConnection;
    QList<Tab> mTabs;
    bool mOn = false;
    Placement mPlacement = defaultPlacement;
    bool mShowLabels = defaultShowLabels;
    /** Set while the bar changes the current tab or applies one, so neither reacts to the other. */
    bool mBusy = false;
};
} // namespace KMail
