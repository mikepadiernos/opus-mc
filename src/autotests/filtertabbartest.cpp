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
        menuAction(menu, u"Hide Filter Tabs"_s)->trigger();
        QCOMPARE(changed.count(), 1);
        QVERIFY(!tabs.isOn());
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
};

QTEST_MAIN(FilterTabBarTest)

#include "filtertabbartest.moc"
