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

namespace KMail
{
class StatusFilterActions;

/**
 * Filter tabs below or above the message list (#237), in the style of The
 * Bat!: **All**, **Unread**, **Flagged**, and **With Attachments**. Each tab
 * is a view of the current folder: choosing it sets the status filters to its
 * own, through the same actions as the menu and the Status filters toolbar,
 * so it never moves mail, changes flags, or runs rules. The tab follows when
 * the filters change another way. Off by default.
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
    };

    enum class Placement {
        Above,
        Below,
    };

    /** Returns the default tabs, All first. */
    [[nodiscard]] static QList<Tab> defaultTabs();

    explicit FilterTabBar(StatusFilterActions *filters, QWidget *parent = nullptr);
    ~FilterTabBar() override;

    [[nodiscard]] bool isOn() const;
    /** Turns the tabs on or off; off keeps the active filter. */
    void setOn(bool on);
    [[nodiscard]] Placement placement() const;
    void setPlacement(Placement placement);
    [[nodiscard]] bool showLabels() const;
    /** Shows labels beside the icons, or icons only, with the label as tooltip and accessible name. */
    void setShowLabels(bool show);

    /** Reads whether the tabs are on, where they are, and whether they show labels; missing keys keep the defaults. */
    void load(const KConfigGroup &group);
    void save(KConfigGroup &group) const;

    /** Builds the context menu's entries into @p menu. */
    void fillMenu(QMenu *menu);

Q_SIGNALS:
    /** Being on, the placement, or the labels changed from the tabs; save and place them again. */
    void settingsChanged();

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void applyLabels();
    void applyTab(int index);
    void followFilters();

    QPointer<StatusFilterActions> mFilters;
    QList<Tab> mTabs;
    bool mOn = false;
    Placement mPlacement = Placement::Below;
    bool mShowLabels = true;
    bool mFollowing = false;
};
} // namespace KMail
