/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "filtertabbar.h"
#include "statusfilteractions.h"

#include <KConfigGroup>
#include <KLocalizedString>

#include <QActionGroup>
#include <QContextMenuEvent>
#include <QIcon>
#include <QMenu>
#include <QSet>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto onKey = "Visible";
constexpr auto placementKey = "Placement";
constexpr auto showLabelsKey = "ShowLabels";
}

QList<FilterTabBar::Tab> FilterTabBar::defaultTabs()
{
    return {
        {i18nc("@title:tab filter tab showing every message", "All"), u"mail-message-symbolic"_s, {}},
        {i18nc("@title:tab filter tab", "Unread"), u"mail-unread-symbolic"_s, {u"messagelist_status_unread"_s}},
        {i18nc("@title:tab filter tab for important messages", "Flagged"), u"mail-mark-important-symbolic"_s, {u"messagelist_status_important"_s}},
        {i18nc("@title:tab filter tab", "With Attachments"), u"mail-attachment-symbolic"_s, {u"messagelist_status_has_attachment"_s}},
    };
}

FilterTabBar::FilterTabBar(StatusFilterActions *filters, QWidget *parent)
    : QTabBar(parent)
    , mFilters(filters)
    , mTabs(defaultTabs())
{
    setObjectName(u"filterTabs"_s);
    setAccessibleName(i18nc("@info:whatsthis", "Filter tabs"));
    setDocumentMode(true);
    setExpanding(false);
    setUsesScrollButtons(true);
    setDrawBase(false);
    for (const Tab &tab : std::as_const(mTabs)) {
        addTab(QIcon::fromTheme(tab.iconName), tab.name);
    }
    applyLabels();
    setPlacement(mPlacement);
    connect(this, &QTabBar::currentChanged, this, &FilterTabBar::applyTab);
    if (mFilters) {
        connect(mFilters, &StatusFilterActions::changed, this, &FilterTabBar::followFilters);
    }
    followFilters();
    setVisible(mOn);
}

FilterTabBar::~FilterTabBar() = default;

bool FilterTabBar::isOn() const
{
    return mOn;
}

void FilterTabBar::setOn(bool on)
{
    mOn = on;
    setVisible(on);
    if (on) {
        followFilters();
    }
}

FilterTabBar::Placement FilterTabBar::placement() const
{
    return mPlacement;
}

void FilterTabBar::setPlacement(Placement placement)
{
    mPlacement = placement;
    setShape(placement == Placement::Below ? QTabBar::RoundedSouth : QTabBar::RoundedNorth);
}

bool FilterTabBar::showLabels() const
{
    return mShowLabels;
}

void FilterTabBar::setShowLabels(bool show)
{
    mShowLabels = show;
    applyLabels();
}

void FilterTabBar::applyLabels()
{
    for (int i = 0; i < mTabs.size(); ++i) {
        setTabText(i, mShowLabels ? mTabs.at(i).name : QString());
        // Without labels, the name stays available to read and to hover.
        setTabToolTip(i, mTabs.at(i).name);
#if QT_CONFIG(accessibility)
        setAccessibleTabName(i, mTabs.at(i).name);
#endif
    }
}

void FilterTabBar::load(const KConfigGroup &group)
{
    setPlacement(group.readEntry(placementKey, QString()) == "Above"_L1 ? Placement::Above : Placement::Below);
    setShowLabels(group.readEntry(showLabelsKey, true));
    setOn(group.readEntry(onKey, false));
}

void FilterTabBar::save(KConfigGroup &group) const
{
    group.writeEntry(onKey, mOn);
    group.writeEntry(placementKey, mPlacement == Placement::Above ? u"Above"_s : u"Below"_s);
    group.writeEntry(showLabelsKey, mShowLabels);
}

void FilterTabBar::applyTab(int index)
{
    if (mFollowing || !mFilters || index < 0 || index >= mTabs.size()) {
        return;
    }
    mFilters->setCheckedNames(mTabs.at(index).statuses);
}

void FilterTabBar::followFilters()
{
    if (!mFilters) {
        return;
    }
    const QStringList checked = mFilters->checkedNames();
    const QSet<QString> active(checked.cbegin(), checked.cend());
    for (int i = 0; i < mTabs.size(); ++i) {
        const QSet<QString> wanted(mTabs.at(i).statuses.cbegin(), mTabs.at(i).statuses.cend());
        if (wanted == active) {
            mFollowing = true;
            setCurrentIndex(i);
            mFollowing = false;
            return;
        }
    }
    // Filters no tab has, such as two at once, leave the current tab chosen.
}

void FilterTabBar::fillMenu(QMenu *menu)
{
    auto group = new QActionGroup(menu);
    const auto addPlacement = [this, menu, group](const QString &text, Placement value) {
        QAction *action = menu->addAction(text);
        action->setCheckable(true);
        action->setChecked(mPlacement == value);
        group->addAction(action);
        connect(action, &QAction::triggered, this, [this, value]() {
            setPlacement(value);
            Q_EMIT settingsChanged();
        });
    };
    addPlacement(i18nc("@action:inmenu filter tabs position", "Above the Message List"), Placement::Above);
    addPlacement(i18nc("@action:inmenu filter tabs position", "Below the Message List"), Placement::Below);
    menu->addSeparator();
    QAction *labels = menu->addAction(i18nc("@action:inmenu", "Show Labels"));
    labels->setCheckable(true);
    labels->setChecked(mShowLabels);
    connect(labels, &QAction::toggled, this, [this](bool checked) {
        setShowLabels(checked);
        Q_EMIT settingsChanged();
    });
    menu->addSeparator();
    menu->addAction(QIcon::fromTheme(u"view-hidden-symbolic"_s), i18nc("@action:inmenu", "Hide Filter Tabs"), this, [this]() {
        setOn(false);
        Q_EMIT settingsChanged();
    });
}

void FilterTabBar::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    fillMenu(&menu);
    menu.exec(event->globalPos());
}
} // namespace KMail

#include "moc_filtertabbar.cpp"
