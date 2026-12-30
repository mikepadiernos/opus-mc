/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/filtertabmemory.h"
#include "../widgets/filtertabbar.h"
#include "../widgets/statusfilteractions.h"

#include <KConfig>
#include <KConfigGroup>
#include <KSharedConfig>
#include <MessageList/QuickSearchLine>

#include <QLineEdit>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::Literals::StringLiterals;
using KMail::FilterTabBar;
using KMail::FilterTabMemory;
using KMail::StatusFilterActions;
using MessageList::Core::QuickSearchLine;

namespace
{
const QString unread = u"messagelist_status_unread"_s;
const QString attachment = u"messagelist_status_has_attachment"_s;

/** A search row, its filters, and the tabs over them, on, with a Bills tab that searches. */
struct Fixture {
    Fixture()
    {
        row.show();
        field = row.findChild<QLineEdit *>(u"quicksearch"_s);
        field->setEnabled(true);
        filters.setSearchRow(&row);
        tabs = std::make_unique<FilterTabBar>(&filters);
        tabs->setSearchRow(&row);
        tabs->setTabs(FilterTabBar::defaultTabs() + QList<FilterTabBar::Tab>{{u"Bills"_s, u"view-filter-symbolic"_s, {}, u"bill"_s, {}}});
        tabs->setOn(true);
        config = KSharedConfig::openConfig(dir.filePath(u"opusrc"_s), KConfig::SimpleConfig);
        memory = std::make_unique<FilterTabMemory>(tabs.get(), config);
    }

    /** Leaves the folder shown, and resets the filters as the pane does for the next one. */
    void changeFolder()
    {
        memory->leaveFolder();
        field->clear();
        row.resetFilter();
    }

    QTemporaryDir dir;
    QuickSearchLine row;
    QLineEdit *field = nullptr;
    StatusFilterActions filters{nullptr};
    std::unique_ptr<FilterTabBar> tabs;
    KSharedConfig::Ptr config;
    std::unique_ptr<FilterTabMemory> memory;
};
}

class FilterTabMemoryTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void remembersEachFoldersTab()
    {
        Fixture f;
        // Nothing is remembered before a folder is shown.
        f.tabs->chooseTab(1);
        QVERIFY(f.memory->tabFor(10).isEmpty());
        f.changeFolder();

        // A folder without a tab shows All; choosing a tab remembers it.
        QVERIFY(f.memory->restoreFolder(10).isEmpty());
        QCOMPARE(f.tabs->currentIndex(), 0);
        f.tabs->chooseTab(1);
        QCOMPARE(f.memory->tabFor(10), u"Unread"_s);

        // The pane's reset between folders is not remembered.
        f.changeFolder();
        QCOMPARE(f.tabs->currentIndex(), 0);
        QCOMPARE(f.memory->tabFor(10), u"Unread"_s);
        QVERIFY(f.memory->restoreFolder(20).isEmpty());
        QCOMPARE(f.tabs->currentIndex(), 0);
        // Filters set another way choose a tab, which is remembered too.
        f.filters.setCheckedNames({attachment});
        QCOMPARE(f.tabs->currentIndex(), 3);
        QCOMPARE(f.memory->tabFor(20), u"With Attachments"_s);

        // Back in the first folder, its tab and filter.
        f.changeFolder();
        QVERIFY(f.memory->restoreFolder(10).isEmpty());
        QCOMPARE(f.tabs->currentIndex(), 1);
        QCOMPARE(f.filters.checkedNames(), QStringList{unread});
        // A saved tab puts its search back.
        f.tabs->chooseTab(4);
        f.changeFolder();
        QVERIFY(f.field->text().isEmpty());
        QVERIFY(f.memory->restoreFolder(10).isEmpty());
        QCOMPARE(f.field->text(), u"bill"_s);

        // All is the default and is not kept.
        f.tabs->chooseTab(0);
        QVERIFY(f.memory->tabFor(10).isEmpty());
        QVERIFY(!f.config->group(QLatin1StringView(FilterTabMemory::configGroupName)).hasKey(u"10"_s));

        // Kept in the app's configuration, by collection id.
        f.tabs->chooseTab(2);
        KConfig reread(f.dir.filePath(u"opusrc"_s), KConfig::SimpleConfig);
        QCOMPARE(reread.group(QLatin1StringView(FilterTabMemory::configGroupName)).readEntry(u"10"_s, QString()), u"Flagged"_s);
        QCOMPARE(reread.group(QLatin1StringView(FilterTabMemory::configGroupName)).readEntry(u"20"_s, QString()), u"With Attachments"_s);
    }

    void followsRenamedClosedAndRemovedTabs()
    {
        Fixture f;
        f.memory->restoreFolder(10);
        f.tabs->chooseTab(4);
        QCOMPARE(f.memory->tabFor(10), u"Bills"_s);
        QVERIFY(f.tabs->renameTab(4, u"Invoices"_s));
        QCOMPARE(f.memory->tabFor(10), u"Invoices"_s);

        // A closed tab leaves All, quietly, and is forgotten.
        f.changeFolder();
        f.memory->restoreFolder(20);
        QVERIFY(f.tabs->closeTab(4));
        f.changeFolder();
        QVERIFY(f.memory->restoreFolder(10).isEmpty());
        QCOMPARE(f.tabs->currentIndex(), 0);
        QVERIFY(f.memory->tabFor(10).isEmpty());

        // A removed folder is forgotten.
        f.tabs->chooseTab(1);
        QCOMPARE(f.memory->tabFor(10), u"Unread"_s);
        f.memory->forgetFolder(10);
        QVERIFY(f.memory->tabFor(10).isEmpty());
    }

    void saysWhyATabCannotFilterAFolder()
    {
        Fixture f;
        f.memory->restoreFolder(10);
        f.tabs->chooseTab(4);

        // Without a search field, Bills cannot search: All, and why.
        f.changeFolder();
        f.field->setEnabled(false);
        const QString message = f.memory->restoreFolder(10);
        QVERIFY(message.contains(u"All"_s));
        QVERIFY(message.contains(u"Bills"_s));
        QVERIFY(message.contains(u"search field"_s));
        QCOMPARE(f.tabs->currentIndex(), 0);
        // The folder keeps its tab for when it can filter again.
        QCOMPARE(f.memory->tabFor(10), u"Bills"_s);
        f.changeFolder();
        f.field->setEnabled(true);
        QVERIFY(f.memory->restoreFolder(10).isEmpty());
        QCOMPARE(f.tabs->currentIndex(), 4);

        // A folder that cannot be filtered at all says so.
        f.changeFolder();
        const QString folderMessage = f.memory->restoreFolder(10, u"this folder holds only other folders"_s);
        QVERIFY(folderMessage.contains(u"this folder holds only other folders"_s));
        QCOMPARE(f.tabs->currentIndex(), 0);
        // All needs nothing, so a folder without a tab says nothing.
        f.changeFolder();
        QVERIFY(f.memory->restoreFolder(30, u"this folder holds only other folders"_s).isEmpty());
    }

    void quietWhileTheTabsAreOffOrHidden()
    {
        Fixture f;
        f.tabs->setOn(false);
        f.memory->restoreFolder(10);
        f.filters.setCheckedNames({unread});
        QVERIFY(f.memory->tabFor(10).isEmpty());

        // Hidden by the Classic search row.
        f.tabs->setOn(true);
        f.tabs->hide();
        f.tabs->chooseTab(3);
        QVERIFY(f.memory->tabFor(10).isEmpty());
        f.tabs->show();
        f.tabs->chooseTab(2);
        QCOMPARE(f.memory->tabFor(10), u"Flagged"_s);

        // While the search is locked, the folder is followed without choosing its tab.
        f.memory->leaveFolder();
        f.tabs->chooseTab(1);
        f.memory->followFolder(10);
        QCOMPARE(f.tabs->currentIndex(), 1);
        QCOMPARE(f.memory->tabFor(10), u"Flagged"_s);
        f.tabs->chooseTab(3);
        QCOMPARE(f.memory->tabFor(10), u"With Attachments"_s);
    }
};

QTEST_MAIN(FilterTabMemoryTest)

#include "filtertabmemorytest.moc"
