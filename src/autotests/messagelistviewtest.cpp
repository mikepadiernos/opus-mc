/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/classicmessagelist.h"
#include "../widgets/messagelistfactory.h"
#include "../widgets/messageliststate.h"
#include "../widgets/opusmessagelist.h"
#include "../widgets/searchfieldaction.h"
#include "messagelisttestdata.h"

#include <Akonadi/MessageStatus>
#include <KMime/Message>
#include <KSharedConfig>
#include <MessageList/Pane>
#include <MessageList/QuickSearchLine>

#include <QApplication>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTest>

#include <functional>
#include <memory>

using namespace Qt::Literals::StringLiterals;
using KMail::MessageListView;

namespace
{
/** One message list implementation on an empty folder model, as the contract tests use it. */
struct Fixture {
    MessageListTestData::EntityModel folders;
    QItemSelectionModel folderSelection{&folders};
    std::unique_ptr<QWidget> widget;
    std::unique_ptr<MessageListView> list;
};

using Factory = std::function<void(Fixture &)>;

void classic(Fixture &fixture)
{
    auto pane = new MessageList::Pane(false, &fixture.folders, &fixture.folderSelection);
    fixture.widget.reset(pane);
    fixture.list = std::make_unique<KMail::ClassicMessageList>(pane);
}

void opus(Fixture &fixture)
{
    auto list = std::make_unique<KMail::OpusMessageList>(&fixture.folders, KSharedConfig::openConfig(u"messagelistviewtest-opusrc"_s, KConfig::SimpleConfig));
    // Created without a parent widget, the list's widget belongs to the caller.
    fixture.widget.reset(list->widget());
    fixture.list = std::move(list);
}
}

Q_DECLARE_METATYPE(Factory)

/**
 * The contract every message list implementation meets (#401). Each test runs
 * once per implementation: the Classic list and the Opus MC list.
 */
class MessageListViewTest : public QObject
{
    Q_OBJECT

private:
    static void implementations()
    {
        QTest::addColumn<Factory>("factory");
        QTest::newRow("classic") << Factory(classic);
        QTest::newRow("opus") << Factory(opus);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void showsAWidget_data()
    {
        implementations();
    }
    void showsAWidget()
    {
        QFETCH(Factory, factory);
        Fixture fixture;
        factory(fixture);
        QCOMPARE(fixture.list->widget(), fixture.widget.get());
    }

    void emptyListHasNothingSelected_data()
    {
        implementations();
    }
    void emptyListHasNothingSelected()
    {
        QFETCH(Factory, factory);
        Fixture fixture;
        factory(fixture);
        MessageListView &list = *fixture.list;

        QVERIFY(!list.currentFolder().isValid());
        QVERIFY(!list.currentItem().isValid());
        QVERIFY(!list.currentMessage());
        QVERIFY(list.selectedItems().isEmpty());
        QVERIFY(list.selectedItemIds().isEmpty());
        QVERIFY(list.currentThreadItems().isEmpty());
        const auto stats = list.selectionStats();
        QVERIFY(!stats || (stats->selected.isEmpty() && stats->selectedVisible.isEmpty()));
        QVERIFY(!list.searchHasFocus());
    }

    void emptyListHasNoMessageSets_data()
    {
        implementations();
    }
    void emptyListHasNoMessageSets()
    {
        QFETCH(Factory, factory);
        Fixture fixture;
        factory(fixture);
        MessageListView &list = *fixture.list;

        QCOMPARE(list.selectionAsMessageSet(), MessageListView::noMessageSet);
        QCOMPARE(list.currentThreadAsMessageSet(), MessageListView::noMessageSet);
        QVERIFY(list.itemsOf(MessageListView::noMessageSet).isEmpty());
        // Marking or deleting no set is allowed and does nothing.
        list.markAboutToBeRemoved(MessageListView::noMessageSet, true);
        list.deleteMessageSet(MessageListView::noMessageSet);
    }

    void emptyListHasNowhereToGo_data()
    {
        implementations();
    }
    void emptyListHasNowhereToGo()
    {
        QFETCH(Factory, factory);
        Fixture fixture;
        factory(fixture);
        MessageListView &list = *fixture.list;
        using Messages = MessageListView::Messages;
        using Existing = MessageListView::ExistingSelection;

        for (const Messages messages : {Messages::Any, Messages::UnreadOnly}) {
            QVERIFY(!list.selectNext(messages, Existing::Clear, true, false));
            QVERIFY(!list.selectPrevious(messages, Existing::GrowOrShrink, true, true));
            QVERIFY(!list.focusNext(messages, false, false));
            QVERIFY(!list.focusPrevious(messages, false, true));
            QVERIFY(!list.selectFirst(messages, true));
            QVERIFY(!list.selectLast(messages, true));
        }
        // These have nothing to act on and must not fail.
        list.selectFocused(true);
        list.selectAll();
        list.setCurrentThreadExpanded(true);
        list.setAllThreadsExpanded(false);
        list.focusView();
        list.saveCurrentSelection();
        list.reloadGlobalConfiguration();
        list.selectCurrentThread();
        list.selectAdjacentThread(true);
        list.selectAdjacentThread(false);
        list.selectSimilar();
        list.invertSelection();
        QVERIFY(list.selectedItems().isEmpty());
        QVERIFY(list.selectedItemIds().isEmpty());
        // Nothing to select yet, as while a folder loads.
        QVERIFY(!list.selectItems({1, 2}, 1, true));
        QVERIFY(!list.selectItems({1, 2}, 1, false));
        QVERIFY(!list.selectItems({1, 2}, -1, false));
        QVERIFY(!list.selectItems({}, -1, false));
        QVERIFY(list.selectedItemIds().isEmpty());
    }

    void emptyListSearchesNothing_data()
    {
        implementations();
    }
    void emptyListSearchesNothing()
    {
        QFETCH(Factory, factory);
        Fixture fixture;
        factory(fixture);
        MessageListView &list = *fixture.list;

        QVERIFY(list.searchTerms().isEmpty());
        // The current row, if any, is one of the list's rows.
        const QList<QWidget *> rows = list.searchRows();
        QVERIFY(!rows.contains(nullptr));
        if (QWidget *row = list.searchRow()) {
            QVERIFY(rows.contains(row));
        }
        // These have nothing to show and must not fail.
        list.setSearchPlaceholder(u"Search… <Alt+Q>"_s);
        list.reloadStatusFilters();
        list.reloadTags();
        QVERIFY(list.searchTerms().isEmpty());
    }

    void searchRowHasMessagelibsField_data()
    {
        implementations();
    }
    void searchRowHasMessagelibsField()
    {
        QFETCH(Factory, factory);
        Fixture fixture;
        factory(fixture);
        MessageListView &list = *fixture.list;

        // The toolbars, the status filters, and the filter tabs find the field and buttons by messagelib's names.
        QWidget *row = list.searchRow();
        QVERIFY(qobject_cast<MessageList::Core::QuickSearchLine *>(row));
        QLineEdit *field = KMail::searchFieldOf(row);
        QVERIFY(field);
        QVERIFY(row->isAncestorOf(field));
        QVERIFY(row->findChild<QWidget *>(u"mSearchStatusButtons"_s));
        QVERIFY(!list.searchHasFocus());
    }

    void restoresAnUnselectedCurrentMessage_data()
    {
        implementations();
    }

    // A populated folder: restoring a current message that was not selected announces it, reads it without
    // selecting it, and announces it again when the same restore repeats, so a cleared preview shows it.
    void restoresAnUnselectedCurrentMessage()
    {
        QFETCH(Factory, factory);
        Fixture fixture;
        const Akonadi::Collection inbox = MessageListTestData::folder(42);
        QStandardItem *inboxRow = MessageListTestData::appendFolder(&fixture.folders, inbox);
        const QList<MessageListTestData::Message> messages = MessageListTestData::standardMessages();
        for (const MessageListTestData::Message &message : messages) {
            MessageListTestData::appendItem(inboxRow, MessageListTestData::item(message, inbox.id()));
        }
        factory(fixture);
        MessageListView &list = *fixture.list;
        fixture.widget->show();
        const QModelIndexList found =
            fixture.folders.match(fixture.folders.index(0, 0), Akonadi::EntityTreeModel::CollectionIdRole, inbox.id(), 1, Qt::MatchExactly);
        QVERIFY(!found.isEmpty());
        fixture.folderSelection.setCurrentIndex(found.constFirst(), QItemSelectionModel::ClearAndSelect);
        list.setCurrentFolder(inbox, found.constFirst(), MessageListView::PreSelection::None);

        QSignalSpy selected(&list, &MessageListView::messageSelected);
        QTRY_VERIFY(list.selectItems({3}, 4, true));
        QCOMPARE(list.currentItem().id(), 4);
        QVERIFY(list.currentMessage());
        QCOMPARE(list.currentMessage()->subject()->asUnicodeString(), u"Report"_s);
        // Reading the current message does not select it.
        QCOMPARE(list.selectedItemIds(false), QList<Akonadi::Item::Id>{3});
        QVERIFY(!selected.isEmpty());
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 4);

        selected.clear();
        QVERIFY(list.selectItems({3}, 4, true));
        QVERIFY(!selected.isEmpty());
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 4);
        QCOMPARE(list.selectedItemIds(false), QList<Akonadi::Item::Id>{3});
    }

    void factoryMakesEachKind()
    {
        Fixture fixture;
        auto pane = new MessageList::Pane(false, &fixture.folders, &fixture.folderSelection);
        fixture.widget.reset(pane);
        QObject owner;

        MessageListView *classicList = KMail::createMessageList(KMail::MessageListKind::Classic, {.pane = pane}, &owner);
        QVERIFY(qobject_cast<KMail::ClassicMessageList *>(classicList));
        QCOMPARE(classicList->parent(), &owner);
        QCOMPARE(classicList->widget(), static_cast<QWidget *>(pane));

        QWidget holder;
        MessageListView *opusList = KMail::createMessageList(KMail::MessageListKind::OpusMC,
                                                             {.entityTreeModel = &fixture.folders,
                                                              .config = KSharedConfig::openConfig(u"messagelistviewtest-opusrc"_s, KConfig::SimpleConfig),
                                                              .parentWidget = &holder},
                                                             &owner);
        QVERIFY(qobject_cast<KMail::OpusMessageList *>(opusList));
        QCOMPARE(opusList->parent(), &owner);
        QVERIFY(opusList->widget());
        QCOMPARE(opusList->widget()->parentWidget(), &holder);
        delete opusList;
    }
};

/**
 * The Classic list passes the inherited list's signals on unchanged, and
 * survives the list being destroyed first.
 */
class ClassicMessageListTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        qRegisterMetaType<Akonadi::MessageStatus>();
    }

    void passesSignalsOn()
    {
        Fixture fixture;
        classic(fixture);
        auto pane = static_cast<KMail::ClassicMessageList *>(fixture.list.get())->pane();
        MessageListView &list = *fixture.list;
        Akonadi::Item item(42);

        QSignalSpy selected(&list, &MessageListView::messageSelected);
        QSignalSpy activated(&list, &MessageListView::messageActivated);
        QSignalSpy selection(&list, &MessageListView::selectionChanged);
        QSignalSpy expanded(&list, &MessageListView::messageExpanded);
        QSignalSpy collapsed(&list, &MessageListView::messageCollapsed);
        QSignalSpy status(&list, &MessageListView::messageStatusChangeRequest);
        QSignalSpy statusMessage(&list, &MessageListView::statusMessage);
        QSignalSpy folder(&list, &MessageListView::currentFolderChanged);
        QSignalSpy focusLeft(&list, &MessageListView::focusLeft);

        Q_EMIT pane->messageSelected(item);
        Q_EMIT pane->messageActivated(item);
        Q_EMIT pane->selectionChanged();
        Q_EMIT pane->messageExpanded(item);
        Q_EMIT pane->messageCollapsed(item);
        Q_EMIT pane->messageStatusChangeRequest(item, Akonadi::MessageStatus::statusRead(), Akonadi::MessageStatus::statusUnread());
        Q_EMIT pane->statusMessage(u"Loading"_s);
        Q_EMIT pane->currentTabChanged();
        Q_EMIT pane->forceLostFocus();

        QCOMPARE(selected.count(), 1);
        QCOMPARE(selected.first().first().value<Akonadi::Item>().id(), 42);
        QCOMPARE(activated.count(), 1);
        QCOMPARE(selection.count(), 1);
        QCOMPARE(expanded.count(), 1);
        QCOMPARE(collapsed.count(), 1);
        QCOMPARE(status.count(), 1);
        QVERIFY(status.first().at(1).value<Akonadi::MessageStatus>().isRead());
        QCOMPARE(statusMessage.first().first().toString(), u"Loading"_s);
        QCOMPARE(folder.count(), 1);
        QCOMPARE(focusLeft.count(), 1);
    }

    void passesSearchRowChangesOn()
    {
        Fixture fixture;
        classic(fixture);
        auto pane = static_cast<KMail::ClassicMessageList *>(fixture.list.get())->pane();
        QSignalSpy rowChanged(fixture.list.get(), &MessageListView::searchRowChanged);

        // As while a new tab opens, so the pane itself does not act on the change.
        pane->setPreferEmptyTab(true);
        Q_EMIT pane->currentChanged(0);

        QCOMPARE(rowChanged.count(), 1);
    }

    void searchRowIsTheShownTabs()
    {
        Fixture fixture;
        classic(fixture);
        auto pane = static_cast<KMail::ClassicMessageList *>(fixture.list.get())->pane();
        MessageListView &list = *fixture.list;

        QVERIFY(pane->currentWidget());
        auto row = pane->currentWidget()->findChild<MessageList::Core::QuickSearchLine *>();
        QVERIFY(row);
        QCOMPARE(list.searchRow(), row);
        const QList<MessageList::Core::QuickSearchLine *> all = pane->findChildren<MessageList::Core::QuickSearchLine *>();
        QCOMPARE(list.searchRows().count(), all.count());
        for (MessageList::Core::QuickSearchLine *each : all) {
            QVERIFY(list.searchRows().contains(each));
        }
    }

    void searchRowOutOfItsTabStaysTheTabs()
    {
        Fixture fixture;
        classic(fixture);
        auto pane = static_cast<KMail::ClassicMessageList *>(fixture.list.get())->pane();
        MessageListView &list = *fixture.list;
        QWidget *row = list.searchRow();
        QVERIFY(row);
        QCOMPARE(row->parentWidget(), pane->currentWidget());
        const qsizetype rowCount = list.searchRows().count();

        // As when the search field shows the row in a toolbar.
        QWidget elsewhere;
        KMail::SearchFieldAction searchField;
        searchField.setSearchRow(row);
        row->setParent(&elsewhere);
        QVERIFY(!pane->isAncestorOf(row));

        QCOMPARE(list.searchRow(), row);
        QCOMPARE(list.searchRows().count(), rowCount);
        QVERIFY(list.searchRows().contains(row));
    }

    void outlivesItsPane()
    {
        Fixture fixture;
        classic(fixture);
        fixture.widget.reset();
        MessageListView &list = *fixture.list;

        QVERIFY(!list.widget());
        QVERIFY(!list.itemSelectionModel());
        QVERIFY(!list.currentItem().isValid());
        QCOMPARE(list.selectionAsMessageSet(), MessageListView::noMessageSet);
        QVERIFY(!list.selectNext(MessageListView::Messages::Any, MessageListView::ExistingSelection::Clear, true, true));
        QVERIFY(!list.isThreaded());
        QVERIFY(list.selectedItemIds().isEmpty());
        list.setCurrentFolder(Akonadi::Collection(), QModelIndex(), MessageListView::PreSelection::LastSelected);
        list.focusSearch(u"text"_s);
        list.selectCurrentThread();
        list.selectAdjacentThread(true);
        list.selectSimilar();
        list.invertSelection();
        QVERIFY(!list.selectItems({42}, 42, false));
        QVERIFY(!list.searchRow());
        QVERIFY(list.searchRows().isEmpty());
        QVERIFY(list.searchTerms().isEmpty());
        list.setSearchPlaceholder(u"Search"_s);
        list.reloadStatusFilters();
        list.reloadTags();
    }
};

int main(int argc, char *argv[])
{
    // The inherited list starts an Akonadi tag fetch that a global object owns.
    // Without an Akonadi server it never finishes, and the global is destroyed
    // after main() returns; the application must still exist then, so it is
    // deliberately never deleted.
    new QApplication(argc, argv);
    int status = 0;
    {
        MessageListViewTest contract;
        status |= QTest::qExec(&contract, argc, argv);
    }
    {
        ClassicMessageListTest classicTest;
        status |= QTest::qExec(&classicTest, argc, argv);
    }
    return status;
}

#include "messagelistviewtest.moc"
