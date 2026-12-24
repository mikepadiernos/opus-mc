/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/filtertabbar.h"
#include "../widgets/statusfilteractions.h"

#include <Akonadi/MessageStatus>
#include <KConfig>
#include <KConfigGroup>
#include <MessageList/QuickSearchLine>

#include <QAction>
#include <QLineEdit>
#include <QMenu>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::FilterTabBar;
using KMail::StatusFilterActions;
using MessageList::Core::QuickSearchLine;

class FilterTabBarTest : public QObject
{
    Q_OBJECT

    static QAction *menuAction(QMenu &menu, const QString &text)
    {
        const QList<QAction *> actions = menu.actions();
        for (QAction *action : actions) {
            if (action->text() == text) {
                return action;
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    void offByDefaultWithTheDefaultTabs()
    {
        StatusFilterActions filters(nullptr);
        FilterTabBar tabs(&filters);
        QVERIFY(!tabs.isOn());
        QVERIFY(tabs.isHidden());
        QCOMPARE(tabs.count(), 4);
        QCOMPARE(tabs.tabText(0), u"All"_s);
        QCOMPARE(tabs.currentIndex(), 0);
        QCOMPARE(tabs.placement(), FilterTabBar::Placement::Below);
        QCOMPARE(FilterTabBar::defaultTabs().constFirst().statuses, QStringList());
    }

    void tabsSetTheFiltersAndFollowThem()
    {
        QuickSearchLine row;
        row.show();
        StatusFilterActions filters(nullptr);
        filters.setSearchRow(&row);
        FilterTabBar tabs(&filters);
        tabs.setOn(true);

        tabs.setCurrentIndex(1);
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_unread"_s});
        QCOMPARE(row.status().size(), 1);
        tabs.setCurrentIndex(3);
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_has_attachment"_s});
        QCOMPARE(row.status().size(), 1);
        tabs.setCurrentIndex(0);
        QVERIFY(filters.checkedNames().isEmpty());
        QVERIFY(row.status().isEmpty());

        // Filters set another way choose their tab, or leave the current one.
        row.setFilterMessageStatus({Akonadi::MessageStatus::statusImportant()});
        QCOMPARE(tabs.currentIndex(), 2);
        filters.setCheckedNames({u"messagelist_status_important"_s, u"messagelist_status_unread"_s});
        QCOMPARE(tabs.currentIndex(), 2);
        QCOMPARE(filters.checkedNames().size(), 2);
        row.resetFilter();
        QCOMPARE(tabs.currentIndex(), 0);

        // Hiding the tabs keeps the active filter.
        tabs.setCurrentIndex(1);
        QSignalSpy changed(&tabs, &FilterTabBar::settingsChanged);
        QMenu menu;
        tabs.fillMenu(&menu);
        // Showing and hiding is only in the View menu and Settings.
        QVERIFY(!menuAction(menu, u"Hide Filter Tabs"_s));
        tabs.setOn(false);
        QVERIFY(!tabs.isOn());

        // Settings changes the placement and labels as the menu does, reported so they are saved.
        tabs.changeAppearance(FilterTabBar::defaultPlacement, FilterTabBar::defaultShowLabels);
        QCOMPARE(changed.count(), 0);
        tabs.changeAppearance(FilterTabBar::Placement::Above, false);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(tabs.placement(), FilterTabBar::Placement::Above);
        QVERIFY(!tabs.showLabels());
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_unread"_s});
    }

    void labelsAndSettings()
    {
        StatusFilterActions filters(nullptr);
        FilterTabBar tabs(&filters);
        tabs.setShowLabels(false);
        QVERIFY(tabs.tabText(1).isEmpty());
        QCOMPARE(tabs.tabToolTip(1), u"Unread"_s);
        QCOMPARE(tabs.accessibleTabName(1), u"Unread"_s);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        KConfig config(dir.filePath(u"tabs.rc"_s), KConfig::SimpleConfig);
        KConfigGroup group(&config, u"FilterTabs"_s);
        tabs.setOn(true);
        tabs.setPlacement(FilterTabBar::Placement::Above);
        tabs.save(group);
        FilterTabBar loaded(&filters);
        loaded.load(group);
        QVERIFY(loaded.isOn());
        QCOMPARE(loaded.placement(), FilterTabBar::Placement::Above);
        QCOMPARE(loaded.shape(), QTabBar::RoundedNorth);
        QVERIFY(!loaded.showLabels());
        QVERIFY(loaded.tabText(0).isEmpty());
    }
    void savesTheSearchAndFiltersAsATab()
    {
        QuickSearchLine row;
        row.show();
        auto field = row.findChild<QLineEdit *>(u"quicksearch"_s);
        field->setEnabled(true);
        StatusFilterActions filters(nullptr);
        filters.setSearchRow(&row);
        FilterTabBar tabs(&filters);
        tabs.setSearchRow(&row);
        tabs.setOn(true);
        QSignalSpy changed(&tabs, &FilterTabBar::settingsChanged);

        field->setText(u"invoice"_s);
        filters.setCheckedNames({u"messagelist_status_unread"_s});
        QCOMPARE(tabs.saveCurrentAsTab(u"  Unread invoices "_s), 4);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(tabs.count(), 5);
        QCOMPARE(tabs.currentIndex(), 4);
        const FilterTabBar::Tab saved = tabs.tabs().at(4);
        QCOMPARE(saved.name, u"Unread invoices"_s);
        QCOMPARE(saved.search, u"invoice"_s);
        QCOMPARE(saved.statuses, QStringList{u"messagelist_status_unread"_s});
        QCOMPARE(tabs.saveCurrentAsTab(u"   "_s), -1);

        // All clears the search and the filters; the saved tab puts both back.
        tabs.setCurrentIndex(0);
        QVERIFY(field->text().isEmpty());
        QVERIFY(filters.checkedNames().isEmpty());
        tabs.setCurrentIndex(4);
        QCOMPARE(field->text(), u"invoice"_s);
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_unread"_s});
        QCOMPARE(row.status().size(), 1);
        // Typing the search of no tab leaves the tab chosen; clearing it chooses Unread.
        field->setText(u"receipt"_s);
        QCOMPARE(tabs.currentIndex(), 4);
        field->clear();
        filters.setCheckedNames({u"messagelist_status_unread"_s});
        QCOMPARE(tabs.currentIndex(), 1);
    }

    void editsTheTabs()
    {
        StatusFilterActions filters(nullptr);
        FilterTabBar tabs(&filters);
        tabs.setTabs(FilterTabBar::defaultTabs() + QList<FilterTabBar::Tab>{{u"Bills"_s, u"view-filter-symbolic"_s, {}, u"bill"_s}});
        QSignalSpy changed(&tabs, &FilterTabBar::settingsChanged);

        // All cannot be renamed or closed.
        QVERIFY(!tabs.renameTab(0, u"Everything"_s));
        QVERIFY(!tabs.closeTab(0));
        QVERIFY(tabs.renameTab(4, u"Invoices"_s));
        QCOMPARE(tabs.tabText(4), u"Invoices"_s);
        QVERIFY(!tabs.renameTab(4, u" "_s));
        QVERIFY(tabs.closeTab(4));
        QCOMPARE(tabs.count(), 4);
        QCOMPARE(changed.count(), 2);

        // Dragging a tab before All puts All back first.
        tabs.moveTab(2, 0);
        QCOMPARE(tabs.tabText(0), u"All"_s);
        QCOMPARE(tabs.tabText(1), u"Flagged"_s);
        QCOMPARE(tabs.tabs().at(1).statuses, QStringList{u"messagelist_status_important"_s});
        tabs.moveTab(3, 1);
        QCOMPARE(tabs.tabText(1), u"With Attachments"_s);
        QCOMPARE(tabs.tabs().constFirst().name, u"All"_s);

        tabs.restoreDefaultTabs();
        QVERIFY(tabs.tabs() == FilterTabBar::defaultTabs());

        // The menu offers editing only on a tab other than All.
        QMenu onAll;
        tabs.fillMenu(&onAll, 0);
        QVERIFY(!menuAction(onAll, u"Close Tab"_s));
        QVERIFY(menuAction(onAll, u"Save Current Filter as Tab…"_s));
        QMenu onUnread;
        tabs.fillMenu(&onUnread, 1);
        QVERIFY(menuAction(onUnread, u"Close Tab"_s));
        QVERIFY(menuAction(onUnread, u"Rename Tab…"_s));
    }

    void keepsSavedTabs()
    {
        StatusFilterActions filters(nullptr);
        FilterTabBar tabs(&filters);
        const FilterTabBar::Tab bills{u"Bills"_s, u"view-filter-symbolic"_s, {u"messagelist_status_unread"_s, u"messagelist_status_important"_s}, u"bill"_s};
        tabs.setTabs({FilterTabBar::defaultTabs().at(2), bills});
        // All is put back first.
        QCOMPARE(tabs.tabs().size(), 3);
        QCOMPARE(tabs.tabs().constFirst().name, u"All"_s);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        KConfig config(dir.filePath(u"tabs.rc"_s), KConfig::SimpleConfig);
        KConfigGroup group(&config, u"FilterTabs"_s);
        tabs.save(group);
        FilterTabBar loaded(&filters);
        loaded.load(group);
        QVERIFY(loaded.tabs() == tabs.tabs());
        QCOMPARE(loaded.tabs().at(2), bills);

        // Without saved tabs, the defaults.
        KConfigGroup empty(&config, u"Empty"_s);
        FilterTabBar fresh(&filters);
        fresh.load(empty);
        QVERIFY(fresh.tabs() == FilterTabBar::defaultTabs());
    }
};

QTEST_MAIN(FilterTabBarTest)

#include "filtertabbartest.moc"
