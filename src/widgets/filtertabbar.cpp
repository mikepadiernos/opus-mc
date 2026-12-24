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
#include <QInputDialog>
#include <QLineEdit>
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
// The tabs as parallel lists; each tab's statuses are joined with commas.
constexpr auto namesKey = "TabNames";
constexpr auto iconsKey = "TabIcons";
constexpr auto statusesKey = "TabStatuses";
constexpr auto searchesKey = "TabSearches";
// messagelib's name for the search field in its row.
constexpr auto searchFieldName = "quicksearch"_L1;
constexpr auto savedTabIcon = "view-filter-symbolic"_L1;

QSet<QString> setOf(const QStringList &list)
{
    return {list.cbegin(), list.cend()};
}
}

QList<FilterTabBar::Tab> FilterTabBar::defaultTabs()
{
    return {
        {i18nc("@title:tab filter tab showing every message", "All"), u"mail-message-symbolic"_s, {}, {}},
        {i18nc("@title:tab filter tab", "Unread"), u"mail-unread-symbolic"_s, {u"messagelist_status_unread"_s}, {}},
        {i18nc("@title:tab filter tab for important messages", "Flagged"), u"mail-mark-important-symbolic"_s, {u"messagelist_status_important"_s}, {}},
        {i18nc("@title:tab filter tab", "With Attachments"), u"mail-attachment-symbolic"_s, {u"messagelist_status_has_attachment"_s}, {}},
    };
}

FilterTabBar::FilterTabBar(StatusFilterActions *filters, QWidget *parent)
    : QTabBar(parent)
    , mFilters(filters)
{
    setObjectName(u"filterTabs"_s);
    setAccessibleName(i18nc("@info:whatsthis", "Filter tabs"));
    setDocumentMode(true);
    setExpanding(false);
    setUsesScrollButtons(true);
    setDrawBase(false);
    setMovable(true);
    setTabs(defaultTabs());
    setPlacement(mPlacement);
    connect(this, &QTabBar::currentChanged, this, &FilterTabBar::applyTab);
    connect(this, &QTabBar::tabMoved, this, [this](int from, int to) {
        if (mBusy) {
            return;
        }
        mTabs.move(from, to);
        // All stays first.
        const int all = static_cast<int>(mTabs.indexOf(defaultTabs().constFirst()));
        if (all > 0) {
            mBusy = true;
            moveTab(all, 0);
            mBusy = false;
            mTabs.move(all, 0);
        }
        Q_EMIT settingsChanged();
    });
    if (mFilters) {
        connect(mFilters, &StatusFilterActions::changed, this, &FilterTabBar::followFilters);
    }
    followFilters();
    setVisible(mOn);
}

FilterTabBar::~FilterTabBar() = default;

void FilterTabBar::setSearchRow(QWidget *searchRow)
{
    disconnect(mSearchConnection);
    mSearchField = searchRow ? searchRow->findChild<QLineEdit *>(searchFieldName) : nullptr;
    if (mSearchField) {
        mSearchConnection = connect(mSearchField, &QLineEdit::textChanged, this, &FilterTabBar::followFilters);
    }
    followFilters();
}

QString FilterTabBar::currentSearch() const
{
    return mSearchField ? mSearchField->text().trimmed() : QString();
}

QList<FilterTabBar::Tab> FilterTabBar::tabs() const
{
    return mTabs;
}

void FilterTabBar::setTabs(const QList<Tab> &tabs)
{
    const Tab all = defaultTabs().constFirst();
    QList<Tab> ordered{all};
    for (const Tab &tab : tabs) {
        if (!(tab == all) && !tab.name.isEmpty()) {
            ordered.append(tab);
        }
    }
    mTabs = ordered;
    rebuild(0);
}

void FilterTabBar::rebuild(int current)
{
    mBusy = true;
    while (count() > 0) {
        removeTab(0);
    }
    for (const Tab &tab : std::as_const(mTabs)) {
        addTab(QIcon::fromTheme(tab.iconName), tab.name);
    }
    applyLabels();
    setCurrentIndex(std::clamp(current, 0, static_cast<int>(mTabs.size()) - 1));
    mBusy = false;
    followFilters();
}

int FilterTabBar::saveCurrentAsTab(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        return -1;
    }
    mTabs.append({trimmed, QString(savedTabIcon), mFilters ? mFilters->checkedNames() : QStringList(), currentSearch()});
    rebuild(static_cast<int>(mTabs.size()) - 1);
    Q_EMIT settingsChanged();
    return static_cast<int>(mTabs.size()) - 1;
}

bool FilterTabBar::renameTab(int index, const QString &name)
{
    const QString trimmed = name.trimmed();
    if (index <= 0 || index >= mTabs.size() || trimmed.isEmpty() || mTabs.at(index).name == trimmed) {
        return false;
    }
    mTabs[index].name = trimmed;
    applyLabels();
    Q_EMIT settingsChanged();
    return true;
}

bool FilterTabBar::closeTab(int index)
{
    if (index <= 0 || index >= mTabs.size()) {
        return false;
    }
    mTabs.removeAt(index);
    // Closing removes the tab, not its filter: the list stays as it is.
    rebuild(std::min(currentIndex(), static_cast<int>(mTabs.size()) - 1));
    Q_EMIT settingsChanged();
    return true;
}

void FilterTabBar::restoreDefaultTabs()
{
    setTabs(defaultTabs());
    Q_EMIT settingsChanged();
}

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
    for (int i = 0; i < mTabs.size() && i < count(); ++i) {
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
    if (group.hasKey(namesKey)) {
        const QStringList names = group.readEntry(namesKey, QStringList());
        const QStringList icons = group.readEntry(iconsKey, QStringList());
        const QStringList statuses = group.readEntry(statusesKey, QStringList());
        const QStringList searches = group.readEntry(searchesKey, QStringList());
        QList<Tab> tabs;
        for (int i = 0; i < names.size(); ++i) {
            tabs.append({names.at(i), icons.value(i, QString(savedTabIcon)), statuses.value(i).split(u',', Qt::SkipEmptyParts), searches.value(i)});
        }
        setTabs(tabs);
    }
    setShowLabels(group.readEntry(showLabelsKey, true));
    setOn(group.readEntry(onKey, false));
}

void FilterTabBar::save(KConfigGroup &group) const
{
    group.writeEntry(onKey, mOn);
    group.writeEntry(placementKey, mPlacement == Placement::Above ? u"Above"_s : u"Below"_s);
    group.writeEntry(showLabelsKey, mShowLabels);
    QStringList names;
    QStringList icons;
    QStringList statuses;
    QStringList searches;
    for (const Tab &tab : mTabs) {
        names.append(tab.name);
        icons.append(tab.iconName);
        statuses.append(tab.statuses.join(u','));
        searches.append(tab.search);
    }
    group.writeEntry(namesKey, names);
    group.writeEntry(iconsKey, icons);
    group.writeEntry(statusesKey, statuses);
    group.writeEntry(searchesKey, searches);
}

void FilterTabBar::applyTab(int index)
{
    if (mBusy || index < 0 || index >= mTabs.size()) {
        return;
    }
    const Tab &tab = mTabs.at(index);
    mBusy = true;
    // The search first: messagelib clears the status filters with an emptied search.
    if (mSearchField && mSearchField->text().trimmed() != tab.search) {
        mSearchField->setText(tab.search);
    }
    if (mFilters) {
        mFilters->setCheckedNames(tab.statuses);
    }
    mBusy = false;
}

void FilterTabBar::followFilters()
{
    if (mBusy || !mFilters) {
        return;
    }
    const QSet<QString> active = setOf(mFilters->checkedNames());
    const QString search = currentSearch();
    const auto matches = [this, &active, &search](int i) {
        return setOf(mTabs.at(i).statuses) == active && mTabs.at(i).search == search;
    };
    // The chosen tab stays chosen while it matches, also when an earlier tab has the same filter.
    if (currentIndex() >= 0 && currentIndex() < mTabs.size() && matches(currentIndex())) {
        return;
    }
    for (int i = 0; i < mTabs.size(); ++i) {
        if (matches(i)) {
            mBusy = true;
            setCurrentIndex(i);
            mBusy = false;
            return;
        }
    }
    // A search or filters no tab has leave the current tab chosen.
}

void FilterTabBar::askSaveAsTab()
{
    bool ok = false;
    const QString suggested = currentSearch().isEmpty() ? i18nc("@item default name of a saved filter tab", "Filter") : currentSearch();
    const QString name = QInputDialog::getText(this,
                                               i18nc("@title:window", "Save as Tab"),
                                               i18nc("@label:textbox", "Name of the tab for the current search and filters:"),
                                               QLineEdit::Normal,
                                               suggested,
                                               &ok);
    if (ok) {
        saveCurrentAsTab(name);
    }
}

void FilterTabBar::fillMenu(QMenu *menu, int index)
{
    menu->addAction(QIcon::fromTheme(u"tab-new-symbolic"_s), i18nc("@action:inmenu", "Save Current Filter as Tab…"), this, &FilterTabBar::askSaveAsTab);
    if (index > 0 && index < mTabs.size()) {
        menu->addAction(QIcon::fromTheme(u"edit-rename-symbolic"_s), i18nc("@action:inmenu", "Rename Tab…"), this, [this, index]() {
            bool ok = false;
            const QString name = QInputDialog::getText(this,
                                                       i18nc("@title:window", "Rename Tab"),
                                                       i18nc("@label:textbox", "Name:"),
                                                       QLineEdit::Normal,
                                                       mTabs.at(index).name,
                                                       &ok);
            if (ok) {
                renameTab(index, name);
            }
        });
        menu->addAction(QIcon::fromTheme(u"tab-close-symbolic"_s), i18nc("@action:inmenu", "Close Tab"), this, [this, index]() {
            closeTab(index);
        });
    }
    menu->addAction(QIcon::fromTheme(u"edit-reset-symbolic"_s), i18nc("@action:inmenu", "Restore Default Tabs"), this, &FilterTabBar::restoreDefaultTabs);
    menu->addSeparator();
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
    // Showing and hiding is in the View menu and Settings only, the setting's two places.
}

void FilterTabBar::changeAppearance(Placement placement, bool showLabels)
{
    if (placement == mPlacement && showLabels == mShowLabels) {
        return;
    }
    setPlacement(placement);
    setShowLabels(showLabels);
    Q_EMIT settingsChanged();
}

void FilterTabBar::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    fillMenu(&menu, tabAt(event->pos()));
    menu.exec(event->globalPos());
}
} // namespace KMail

#include "moc_filtertabbar.cpp"
