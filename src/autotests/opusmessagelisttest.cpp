/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/opusmessagelist.h"
#include "../widgets/opusmessagelistsettings.h"
#include "../widgets/opusmessagemodel.h"
#include "../widgets/opusmessagetree.h"
#include "messagelisttestdata.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QApplication>
#include <QItemSelectionModel>
#include <QMimeData>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrlQuery>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>

using namespace Qt::Literals::StringLiterals;
using KMail::MessageListView;
using KMail::OpusMessageModel;
using Messages = MessageListView::Messages;
using Existing = MessageListView::ExistingSelection;
using PreSelection = MessageListView::PreSelection;
using Group = OpusMessageModel::DateGroup;
using Ids = QList<Akonadi::Item::Id>;

namespace
{
/** Two folders of real messages in an in-memory entity tree, with a configuration of their own. */
struct Mailbox {
    Mailbox()
        : config(KSharedConfig::openConfig(dir.filePath(u"opusmessagelistrc"_s), KConfig::SimpleConfig))
        , inbox(MessageListTestData::folder(42))
        , other(MessageListTestData::folder(43))
    {
        QStandardItem *inboxRow = MessageListTestData::appendFolder(&entities, inbox);
        const QList<MessageListTestData::Message> messages = MessageListTestData::standardMessages();
        for (const MessageListTestData::Message &message : messages) {
            MessageListTestData::appendItem(inboxRow, MessageListTestData::item(message, inbox.id()));
        }
        QStandardItem *otherRow = MessageListTestData::appendFolder(&entities, other);
        const MessageListTestData::Message hello{5, u"Eve"_s, u"Hello"_s, QDateTime(QDate::currentDate().addDays(-3), QTime(8, 0)), "hello@example.org"};
        MessageListTestData::appendItem(otherRow, MessageListTestData::item(hello, other.id()));
    }

    void show(KMail::OpusMessageList &list, const Akonadi::Collection &folder, PreSelection preSelection = PreSelection::None)
    {
        // Akonadi's own lookup accepts only its entity tree model; the main window passes the folder's index too.
        const QModelIndexList found = entities.match(entities.index(0, 0), Akonadi::EntityTreeModel::CollectionIdRole, folder.id(), 1, Qt::MatchExactly);
        QVERIFY(!found.isEmpty());
        list.setCurrentFolder(folder, found.constFirst(), preSelection);
    }

    QTemporaryDir dir;
    KSharedConfig::Ptr config;
    MessageListTestData::EntityModel entities;
    Akonadi::Collection inbox;
    Akonadi::Collection other;
};

/** The messages the top-level rows show, in order. */
Ids shownIds(const OpusMessageModel *model)
{
    Ids ids;
    for (int row = 0; row < model->rowCount(); ++row) {
        ids.append(model->shownItem(model->index(row, 0)).id());
    }
    return ids;
}

Ids sorted(Ids ids)
{
    std::sort(ids.begin(), ids.end());
    return ids;
}

Ids idsOf(const Akonadi::Item::List &items)
{
    Ids ids;
    for (const Akonadi::Item &item : items) {
        ids.append(item.id());
    }
    return sorted(ids);
}

/**
 * A thread started last month with a reply today, and a message from
 * yesterday, as a plain tree whose rows answer Akonadi's item role.
 */
void fillThreadAndMessage(QStandardItemModel &source, const QDate &today)
{
    using MessageListTestData::appendItem;
    using MessageListTestData::item;
    QStandardItem *thread =
        appendItem(source.invisibleRootItem(), item({10, u"Anna"_s, u"Plans"_s, QDateTime(today.addDays(-44), QTime(9, 0)), "p@example.org", {}, true}, 42));
    appendItem(thread, item({11, u"Ben"_s, u"Re: Plans"_s, QDateTime(today, QTime(8, 0)), "r@example.org", "p@example.org"}, 42));
    appendItem(source.invisibleRootItem(), item({20, u"Cleo"_s, u"Lunch"_s, QDateTime(today.addDays(-1), QTime(12, 0)), "l@example.org"}, 42));
}
}

/**
 * The Opus MC message list (#401) with real messages: its rows and date
 * groups on their own, then the whole list over messagelib's threaded
 * MessageList::MessageModel.
 */
class OpusMessageListTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        qRegisterMetaType<Akonadi::Item>();
    }

    void dateGroups_data()
    {
        QTest::addColumn<QDate>("date");
        QTest::addColumn<int>("group");
        // Wednesday 16 December 2026, in a week starting on Monday the 14th.
        QTest::newRow("today") << QDate(2026, 12, 16) << int(Group::Today);
        QTest::newRow("a clock ahead") << QDate(2026, 12, 17) << int(Group::Today);
        QTest::newRow("yesterday") << QDate(2026, 12, 15) << int(Group::Yesterday);
        QTest::newRow("Monday") << QDate(2026, 12, 14) << int(Group::ThisWeek);
        QTest::newRow("last Sunday") << QDate(2026, 12, 13) << int(Group::LastWeek);
        QTest::newRow("last Monday") << QDate(2026, 12, 7) << int(Group::LastWeek);
        QTest::newRow("earlier this month") << QDate(2026, 12, 6) << int(Group::ThisMonth);
        QTest::newRow("first of the month") << QDate(2026, 12, 1) << int(Group::ThisMonth);
        QTest::newRow("last month") << QDate(2026, 11, 30) << int(Group::Older);
        QTest::newRow("no date") << QDate() << int(Group::Older);
    }
    void dateGroups()
    {
        QFETCH(QDate, date);
        QFETCH(int, group);
        QCOMPARE(int(OpusMessageModel::dateGroup(date, QDate(2026, 12, 16), Qt::Monday)), group);
        QVERIFY(!OpusMessageModel::dateGroupName(Group(group)).isEmpty());
    }

    void dateGroupsRunInOrder()
    {
        // Going back in time never returns to a newer group, so a list sorted by date has each group once.
        for (const QDate &today : {QDate(2026, 12, 16), QDate(2026, 3, 1), QDate(2026, 6, 8), QDate(2027, 1, 2)}) {
            for (const Qt::DayOfWeek firstDay : {Qt::Monday, Qt::Sunday, Qt::Saturday}) {
                int previous = int(Group::Today);
                for (int days = -2; days <= 120; ++days) {
                    const int group = int(OpusMessageModel::dateGroup(today.addDays(-days), today, firstDay));
                    QVERIFY2(group >= previous, qPrintable(today.addDays(-days).toString(Qt::ISODate)));
                    previous = group;
                }
            }
        }
    }

    void threadRowShowsItsLatestMessage()
    {
        const QDate today(2026, 12, 16);
        QStandardItemModel source;
        fillThreadAndMessage(source, today);
        OpusMessageModel model;
        model.setToday(today);
        model.setSourceModel(&source);

        QCOMPARE(model.rowCount(), 2);
        const QModelIndex thread = model.index(0, 0);
        QCOMPARE(model.ownItem(thread).id(), 10);
        QCOMPARE(model.shownItem(thread).id(), 11);
        QCOMPARE(thread.data(Akonadi::EntityTreeModel::ItemIdRole).toLongLong(), 11);
        QCOMPARE(thread.data(OpusMessageModel::MessageItemRole).value<Akonadi::Item>().id(), 10);
        QCOMPARE(thread.data(OpusMessageModel::CorrespondentRole).toString(), u"Ben"_s);
        QCOMPARE(thread.data(OpusMessageModel::SubjectRole).toString(), u"Re: Plans"_s);
        QCOMPARE(thread.data(OpusMessageModel::ThreadSizeRole).toInt(), 2);
        QCOMPARE(thread.data(OpusMessageModel::ThreadUnreadRole).toInt(), 1);
        QVERIFY(thread.data(OpusMessageModel::UnreadRole).toBool());
        QCOMPARE(KMail::OpusMessageDelegate::badgeText(thread), u"1/2"_s);
        const QString accessible = thread.data(Qt::AccessibleTextRole).toString();
        QVERIFY2(accessible.contains(u"thread, 2 messages"_s) && accessible.contains(u"1 unread"_s), qPrintable(accessible));
        QVERIFY(KMail::OpusMessageDelegate::badgeText(model.index(1, 0)).isEmpty());

        // A closed thread's row stands for all its messages, or for the one it shows.
        QCOMPARE(idsOf(model.rowItems(thread, true)), (Ids{10, 11}));
        QCOMPARE(idsOf(model.rowItems(thread, false)), Ids{11});

        // Open, the thread's row is its own first message.
        model.setThreadOpen(thread, true);
        QVERIFY(thread.data(OpusMessageModel::ThreadOpenRole).toBool());
        QCOMPARE(model.shownItem(thread).id(), 10);
        QCOMPARE(idsOf(model.rowItems(thread, true)), Ids{10});
        QVERIFY(!thread.data(OpusMessageModel::UnreadRole).toBool());
        QVERIFY(thread.data(Qt::AccessibleTextRole).toString().contains(u"expanded"_s));
        model.setThreadOpen(thread, false);
        QCOMPARE(model.shownItem(thread).id(), 11);
    }

    void sortsAndGroupsByDate()
    {
        const QDate today(2026, 12, 16);
        QStandardItemModel source;
        fillThreadAndMessage(source, today);
        OpusMessageModel model;
        model.setToday(today);
        model.setSourceModel(&source);

        // The thread sorts by its reply from today, not by its first message.
        QCOMPARE(shownIds(&model), (Ids{11, 20}));
        QCOMPARE(model.index(0, 0).data(OpusMessageModel::DateGroupRole).toInt(), int(Group::Today));
        QCOMPARE(model.index(1, 0).data(OpusMessageModel::DateGroupRole).toInt(), int(Group::Yesterday));
        QCOMPARE(model.index(1, 0).data(OpusMessageModel::DateGroupNameRole).toString(), OpusMessageModel::dateGroupName(Group::Yesterday));
        QVERIFY(model.index(0, 0).data(OpusMessageModel::StartsDateGroupRole).toBool());
        QVERIFY(model.index(1, 0).data(OpusMessageModel::StartsDateGroupRole).toBool());
        QVERIFY(!model.index(0, 0, model.index(0, 0)).data(OpusMessageModel::StartsDateGroupRole).toBool());
        QCOMPARE(model.index(0, 0).data(OpusMessageModel::DateTextRole).toString(), QLocale().toString(QTime(8, 0), QLocale::ShortFormat));

        model.sort(0, Qt::AscendingOrder);
        QCOMPARE(shownIds(&model), (Ids{20, 11}));

        model.setDateGroupsShown(false);
        QVERIFY(!model.index(0, 0).data(OpusMessageModel::StartsDateGroupRole).toBool());
        QVERIFY(!model.index(1, 0).data(OpusMessageModel::StartsDateGroupRole).toBool());

        // Two messages from the same day share one group.
        model.setDateGroupsShown(true);
        model.sort(0, Qt::DescendingOrder);
        MessageListTestData::appendItem(source.invisibleRootItem(),
                                        MessageListTestData::item({30, u"Dan"_s, u"Notes"_s, QDateTime(today, QTime(7, 0)), "n@example.org"}, 42));
        QCOMPARE(shownIds(&model), (Ids{11, 30, 20}));
        QVERIFY(!model.index(1, 0).data(OpusMessageModel::StartsDateGroupRole).toBool());
        QVERIFY(model.index(2, 0).data(OpusMessageModel::StartsDateGroupRole).toBool());
    }

    void movesAThreadWhenAReplyArrives()
    {
        const QDate today(2026, 12, 16);
        QStandardItemModel source;
        fillThreadAndMessage(source, today);
        OpusMessageModel model;
        model.setToday(today);
        model.setSourceModel(&source);
        QCOMPARE(shownIds(&model), (Ids{11, 20}));

        QStandardItem *message = source.item(1);
        MessageListTestData::appendItem(
            message,
            MessageListTestData::item({21, u"Dan"_s, u"Re: Lunch"_s, QDateTime(today, QTime(9, 0)), "rl@example.org", "l@example.org"}, 42));

        QTRY_COMPARE(shownIds(&model), (Ids{21, 11}));
        QCOMPARE(model.ownItem(model.index(0, 0)).id(), 20);
    }

    void dragsMessagesWithTheirFolder()
    {
        const QDate today(2026, 12, 16);
        QStandardItemModel source;
        fillThreadAndMessage(source, today);
        OpusMessageModel model;
        model.setSourceModel(&source);
        const QModelIndex thread = model.index(0, 0);

        QVERIFY(model.flags(thread) & Qt::ItemIsDragEnabled);
        QVERIFY(!(model.flags(thread) & Qt::ItemIsEditable));
        QCOMPARE(model.mimeTypes(), QStringList{u"text/uri-list"_s});
        QCOMPARE(model.supportedDragActions(), Qt::CopyAction | Qt::MoveAction);

        // A closed thread brings all its messages, each naming its folder.
        std::unique_ptr<QMimeData> data(model.mimeData({thread}));
        QVERIFY(data && data->hasUrls());
        QSet<QString> items;
        const QList<QUrl> urls = data->urls();
        for (const QUrl &url : urls) {
            QCOMPARE(url.scheme(), u"akonadi"_s);
            const QUrlQuery query(url);
            QCOMPARE(query.queryItemValue(u"parent"_s), u"42"_s);
            QCOMPARE(query.queryItemValue(u"type"_s), u"message/rfc822"_s);
            items.insert(query.queryItemValue(u"item"_s));
        }
        QCOMPARE(items, (QSet<QString>{u"10"_s, u"11"_s}));

        model.setThreadOpen(thread, true);
        data.reset(model.mimeData({thread, model.index(1, 0)}));
        QCOMPARE(data->urls().size(), 2);
        QVERIFY(!model.mimeData({}));
    }

    void rowsAboutToBeRemovedCannotBeSelected()
    {
        QStandardItemModel source;
        fillThreadAndMessage(source, QDate(2026, 12, 16));
        OpusMessageModel model;
        model.setSourceModel(&source);
        const QModelIndex message = model.index(1, 0);
        QVERIFY(model.flags(message) & Qt::ItemIsSelectable);

        model.setAboutToBeRemoved({20}, true);
        QCOMPARE(model.flags(message), Qt::ItemFlags());
        QVERIFY(message.data(OpusMessageModel::AboutToBeRemovedRole).toBool());

        model.setAboutToBeRemoved({20}, false);
        QVERIFY(model.flags(message) & Qt::ItemIsSelectable);
        QVERIFY(!message.data(OpusMessageModel::AboutToBeRemovedRole).toBool());
    }

    void threadsRealMessages()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        QSignalSpy status(&list, &MessageListView::statusMessage);
        mailbox.show(list, mailbox.inbox);
        OpusMessageModel *model = list.model();

        QTRY_COMPARE(model->rowCount(), 3);
        QCOMPARE(list.currentFolder().id(), 42);
        QVERIFY(list.isThreaded());
        // Newest first; the reply joined its thread, whose row shows it.
        QCOMPARE(shownIds(model), (Ids{3, 2, 4}));
        const QModelIndex thread = model->index(1, 0);
        QCOMPARE(model->ownItem(thread).id(), 1);
        QCOMPARE(model->rowCount(thread), 1);
        QCOMPARE(model->ownItem(model->index(0, 0, thread)).id(), 2);
        QCOMPARE(KMail::OpusMessageDelegate::badgeText(thread), u"1/2"_s);
        QCOMPARE(thread.data(OpusMessageModel::CorrespondentRole).toString(), u"Ben"_s);
        QVERIFY(model->index(2, 0).data(OpusMessageModel::ImportantRole).toBool());
        QVERIFY(!model->index(2, 0).data(OpusMessageModel::UnreadRole).toBool());

        // Today, yesterday, and ten days ago are three groups.
        QCOMPARE(model->index(0, 0).data(OpusMessageModel::DateGroupRole).toInt(), int(Group::Today));
        QCOMPARE(thread.data(OpusMessageModel::DateGroupRole).toInt(), int(Group::Yesterday));
        for (int row = 0; row < 3; ++row) {
            QVERIFY(model->index(row, 0).data(OpusMessageModel::StartsDateGroupRole).toBool());
        }
        // messagelib's loading progress reaches the main window.
        QTRY_VERIFY(!status.isEmpty());

        // Another folder replaces the rows.
        mailbox.show(list, mailbox.other);
        QTRY_COMPARE(shownIds(model), Ids{5});
        QCOMPARE(list.currentFolder().id(), 43);
    }

    void dragsCopiesFromFoldersThatKeepTheirMessages()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QCOMPARE(list.tree()->dragActions(), Qt::CopyAction | Qt::MoveAction);
        QVERIFY(list.tree()->dragEnabled());

        Akonadi::Collection readOnly = mailbox.inbox;
        readOnly.setRights(Akonadi::Collection::ReadOnly);
        mailbox.show(list, readOnly);
        QCOMPARE(list.tree()->dragActions(), Qt::DropActions(Qt::CopyAction));
    }

    void movesWithTheKeyboard()
    {
        Mailbox mailbox;
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        layout->addWidget(list.widget());
        window.resize(400, 600);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);
        QSignalSpy selected(&list, &MessageListView::messageSelected);
        QSignalSpy activated(&list, &MessageListView::messageActivated);
        QWidget *tree = list.widget();

        QVERIFY(list.selectFirst(Messages::Any, false));
        QCOMPARE(list.currentItem().id(), 3);
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 3);

        // Down reaches the thread, which stands for its latest message.
        QTest::keyClick(tree, Qt::Key_Down);
        QCOMPARE(list.currentItem().id(), 2);
        QCOMPARE(list.selectedItemIds(false), Ids{2});
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 2);

        QTest::keyClick(tree, Qt::Key_End);
        QCOMPARE(list.currentItem().id(), 4);
        QCOMPARE(list.selectedItemIds(), Ids{4});
        QTest::keyClick(tree, Qt::Key_Home);
        QCOMPARE(list.currentItem().id(), 3);
        QTest::keyClick(tree, Qt::Key_Up);
        QCOMPARE(list.currentItem().id(), 3);

        // Space adds the focused row to the selection.
        QVERIFY(list.focusNext(Messages::Any, false, false));
        QCOMPARE(list.selectedItemIds(), Ids{3});
        QTest::keyClick(tree, Qt::Key_Space);
        QCOMPARE(sorted(list.selectedItemIds(false)), (Ids{2, 3}));
        QCOMPARE(sorted(list.selectedItemIds(true)), (Ids{1, 2, 3}));
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 2);

        // Enter activates the current row's message.
        QTest::keyClick(tree, Qt::Key_Return);
        QCOMPARE(activated.count(), 1);
        QCOMPARE(activated.first().first().value<Akonadi::Item>().id(), 2);
    }

    void navigatesThroughTheInterface()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);
        QSignalSpy selectionChanged(&list, &MessageListView::selectionChanged);

        QVERIFY(list.selectFirst(Messages::Any, true));
        QCOMPARE(list.currentItem().id(), 3);
        QVERIFY(!selectionChanged.isEmpty());
        QVERIFY(list.selectNext(Messages::Any, Existing::Clear, false, false));
        QCOMPARE(list.currentItem().id(), 2);

        // After the thread's row only read messages follow; looping finds the first unread one.
        QVERIFY(!list.selectNext(Messages::UnreadOnly, Existing::Clear, false, false));
        QCOMPARE(list.currentItem().id(), 2);
        QVERIFY(list.selectNext(Messages::UnreadOnly, Existing::Clear, false, true));
        QCOMPARE(list.currentItem().id(), 3);
        // The next unread message is the one the closed thread shows: its row, still closed.
        QVERIFY(list.selectNext(Messages::UnreadOnly, Existing::Clear, false, false));
        QCOMPARE(list.currentItem().id(), 2);
        QVERIFY(!list.tree()->isExpanded(list.model()->index(1, 0)));

        QVERIFY(list.selectPrevious(Messages::Any, Existing::Clear, false, false));
        QCOMPARE(list.currentItem().id(), 3);
        QVERIFY(!list.selectPrevious(Messages::Any, Existing::Clear, false, false));
        QVERIFY(list.selectPrevious(Messages::Any, Existing::Clear, false, true));
        QCOMPARE(list.currentItem().id(), 4);
        QVERIFY(list.selectLast(Messages::Any, false));
        QCOMPARE(list.currentItem().id(), 4);
        QVERIFY(list.selectFirst(Messages::UnreadOnly, false));
        QCOMPARE(list.currentItem().id(), 3);
        QVERIFY(list.selectLast(Messages::UnreadOnly, false));
        QCOMPARE(list.currentItem().id(), 2);

        // Focus moves without selecting; then the focused row is selected.
        QVERIFY(list.selectFirst(Messages::Any, false));
        QVERIFY(list.focusNext(Messages::Any, false, false));
        QCOMPARE(list.currentItem().id(), 2);
        QCOMPARE(list.selectedItemIds(false), Ids{3});
        list.selectFocused(false);
        QCOMPARE(sorted(list.selectedItemIds(false)), (Ids{2, 3}));
        QVERIFY(list.focusPrevious(Messages::Any, false, false));
        QCOMPARE(list.currentItem().id(), 3);

        // Extending, then growing and shrinking, the selection.
        QVERIFY(list.selectFirst(Messages::Any, false));
        QVERIFY(list.selectNext(Messages::Any, Existing::Expand, false, false));
        QVERIFY(list.selectNext(Messages::Any, Existing::Expand, false, false));
        QCOMPARE(sorted(list.selectedItemIds(false)), (Ids{2, 3, 4}));
        const auto stats = list.selectionStats(true);
        QVERIFY(stats);
        QCOMPARE(idsOf(stats->selected), (Ids{1, 2, 3, 4}));
        QCOMPARE(idsOf(stats->selectedVisible), (Ids{2, 3, 4}));
        QVERIFY(!stats->allInOneThread);
        QVERIFY(list.selectPrevious(Messages::Any, Existing::GrowOrShrink, false, false));
        QCOMPARE(sorted(list.selectedItemIds(false)), (Ids{2, 3}));
        QCOMPARE(list.currentItem().id(), 2);

        // Thread and selection commands.
        list.selectAdjacentThread(true);
        QCOMPARE(list.selectedItemIds(), Ids{4});
        list.selectAdjacentThread(false);
        QCOMPARE(list.currentItem().id(), 2);
        list.selectCurrentThread();
        QCOMPARE(sorted(list.selectedItemIds()), (Ids{1, 2}));
        QCOMPARE(idsOf(list.currentThreadItems()), (Ids{1, 2}));
        list.invertSelection();
        QCOMPARE(sorted(list.selectedItemIds(false)), (Ids{3, 4}));
        list.selectAll();
        QCOMPARE(sorted(list.selectedItemIds()), (Ids{1, 2, 3, 4}));
        QVERIFY(list.selectFirst(Messages::Any, false));
        list.selectSimilar();
        QCOMPARE(list.selectedItemIds(), Ids{3});
    }

    void opensAndClosesThreads()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);
        OpusMessageModel *model = list.model();
        const QModelIndex thread = model->index(1, 0);
        QSignalSpy expanded(&list, &MessageListView::messageExpanded);
        QSignalSpy collapsed(&list, &MessageListView::messageCollapsed);
        QSignalSpy selected(&list, &MessageListView::messageSelected);

        QVERIFY(list.selectFirst(Messages::Any, false));
        QVERIFY(list.selectNext(Messages::Any, Existing::Clear, false, false));
        QCOMPARE(list.currentItem().id(), 2);
        const qsizetype announced = selected.count();

        // Opening keeps the message shown: the reply's own row becomes current.
        list.setCurrentThreadExpanded(true);
        QVERIFY(list.tree()->isExpanded(thread));
        QVERIFY(thread.data(OpusMessageModel::ThreadOpenRole).toBool());
        QCOMPARE(expanded.count(), 1);
        QCOMPARE(expanded.first().first().value<Akonadi::Item>().id(), 1);
        QCOMPARE(model->shownItem(thread).id(), 1);
        QCOMPARE(list.currentItem().id(), 2);
        QVERIFY(list.tree()->currentIndex().parent().isValid());
        QCOMPARE(list.selectedItemIds(), Ids{2});
        QCOMPARE(selected.count(), announced);
        QVERIFY(!list.selectionStats()->selectedVisible.isEmpty());

        // Closing makes the thread's row current again.
        list.setCurrentThreadExpanded(false);
        QVERIFY(!list.tree()->isExpanded(thread));
        QCOMPARE(collapsed.count(), 1);
        QCOMPARE(list.tree()->currentIndex(), thread);
        QCOMPARE(list.currentItem().id(), 2);

        list.setAllThreadsExpanded(true);
        QVERIFY(list.tree()->isExpanded(thread));
        list.setAllThreadsExpanded(false);
        QVERIFY(!list.tree()->isExpanded(thread));

        // In an open thread, its messages are rows of their own to step through.
        mailbox.show(list, mailbox.inbox, PreSelection::None);
        QTRY_COMPARE(list.model()->rowCount(), 3);
        QVERIFY(list.selectFirst(Messages::Any, false));
        QVERIFY(list.selectNext(Messages::Any, Existing::Clear, false, false));
        list.setCurrentThreadExpanded(true);
        QVERIFY(list.selectPrevious(Messages::Any, Existing::Clear, false, false));
        QCOMPARE(list.currentItem().id(), 1);
        QVERIFY(list.selectNext(Messages::Any, Existing::Clear, false, false));
        QCOMPARE(list.currentItem().id(), 2);
        QVERIFY(list.selectNext(Messages::Any, Existing::Clear, false, false));
        QCOMPARE(list.currentItem().id(), 4);
    }

    void keepsFolderSettings()
    {
        Mailbox mailbox;
        QWidget window;
        {
            KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
            mailbox.show(list, mailbox.inbox);
            QTRY_COMPARE(list.model()->rowCount(), 3);

            KMail::OpusMessageListFolderSettings flat;
            flat.threaded = false;
            flat.sortOrder = Qt::AscendingOrder;
            flat.dateGroups = false;
            list.setFolderSettings(flat);
            QCOMPARE(list.folderSettings(), flat);
            QVERIFY(!list.isThreaded());
            QTRY_COMPARE(list.model()->rowCount(), 4);
            QCOMPARE(shownIds(list.model()), (Ids{1, 4, 2, 3}));
            for (int row = 0; row < 4; ++row) {
                QVERIFY(!list.model()->index(row, 0).data(OpusMessageModel::StartsDateGroupRole).toBool());
            }

            // Kept with the folder's other view settings.
            const KConfigGroup group(mailbox.config, u"Folder-42"_s);
            QCOMPARE(group.readEntry(KMail::OpusMessageListFolderSettings::threadedKey, true), false);
            QCOMPARE(group.readEntry(KMail::OpusMessageListFolderSettings::sortOrderKey, QString()), u"Ascending"_s);
            QCOMPARE(group.readEntry(KMail::OpusMessageListFolderSettings::dateGroupsKey, true), false);

            // Another folder keeps its own.
            mailbox.show(list, mailbox.other);
            QCOMPARE(list.folderSettings(), KMail::OpusMessageListFolderSettings());
            QVERIFY(list.isThreaded());
            QTRY_COMPARE(shownIds(list.model()), Ids{5});
        }

        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QVERIFY(!list.isThreaded());
        QCOMPARE(list.folderSettings().sortOrder, Qt::AscendingOrder);
        QTRY_COMPARE(list.model()->rowCount(), 4);
        QCOMPARE(shownIds(list.model()), (Ids{1, 4, 2, 3}));

        // The defaults leave no entries.
        list.setFolderSettings({});
        QTRY_COMPARE(list.model()->rowCount(), 3);
        const KConfigGroup group(mailbox.config, u"Folder-42"_s);
        QVERIFY(!group.hasKey(KMail::OpusMessageListFolderSettings::threadedKey));
        QVERIFY(!group.hasKey(KMail::OpusMessageListFolderSettings::sortOrderKey));
        QVERIFY(!group.hasKey(KMail::OpusMessageListFolderSettings::dateGroupsKey));
    }

    void selectsTheMessageLastSelected()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);
        QVERIFY(list.selectLast(Messages::Any, false));
        QCOMPARE(list.currentItem().id(), 4);

        // Leaving the folder remembers its message.
        mailbox.show(list, mailbox.other);
        QCOMPARE(KMail::OpusMessageListFolderSettings::lastSelected(mailbox.config, mailbox.inbox), 4);
        QTRY_COMPARE(shownIds(list.model()), Ids{5});
        QVERIFY(!list.currentItem().isValid());

        QSignalSpy selected(&list, &MessageListView::messageSelected);
        mailbox.show(list, mailbox.inbox, PreSelection::LastSelected);
        QTRY_COMPARE(list.currentItem().id(), 4);
        QCOMPARE(list.selectedItemIds(), Ids{4});
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 4);
    }

    void preselects_data()
    {
        QTest::addColumn<int>("preSelection");
        QTest::addColumn<qint64>("expected");
        QTest::newRow("none") << int(PreSelection::None) << qint64(-1);
        QTest::newRow("last selected, never") << int(PreSelection::LastSelected) << qint64(-1);
        QTest::newRow("first unread") << int(PreSelection::FirstUnreadCentered) << qint64(3);
        QTest::newRow("newest") << int(PreSelection::NewestCentered) << qint64(3);
        // The oldest message leads a closed thread that shows its reply, so the thread opens.
        QTest::newRow("oldest") << int(PreSelection::OldestCentered) << qint64(1);
    }
    void preselects()
    {
        QFETCH(int, preSelection);
        QFETCH(qint64, expected);
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox, PreSelection(preSelection));
        QTRY_COMPARE(list.model()->rowCount(), 3);
        if (expected < 0) {
            QTest::qWait(100);
            QVERIFY(!list.currentItem().isValid());
            QVERIFY(list.selectedItemIds().isEmpty());
        } else {
            QTRY_COMPARE(list.currentItem().id(), expected);
            QCOMPARE(list.selectedItemIds(false), Ids{expected});
        }
    }

    void keepsMessageSets()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);

        list.selectAll();
        const MessageListView::MessageSet whole = list.selectionAsMessageSet(true);
        QVERIFY(whole != MessageListView::noMessageSet);
        QCOMPARE(idsOf(list.itemsOf(whole)), (Ids{1, 2, 3, 4}));
        const MessageListView::MessageSet shown = list.selectionAsMessageSet(false);
        QVERIFY(shown != whole);
        QCOMPARE(idsOf(list.itemsOf(shown)), (Ids{2, 3, 4}));

        // Messages about to be removed are dimmed and skipped.
        list.markAboutToBeRemoved(whole, true);
        const QModelIndexList rows = list.model()->rowsInOrder();
        for (const QModelIndex &row : rows) {
            QCOMPARE(list.model()->flags(row), Qt::ItemFlags());
        }
        QVERIFY(!list.selectFirst(Messages::Any, false));
        list.markAboutToBeRemoved(whole, false);
        QVERIFY(list.selectFirst(Messages::Any, false));

        QVERIFY(list.selectNext(Messages::Any, Existing::Clear, false, false));
        const MessageListView::MessageSet thread = list.currentThreadAsMessageSet();
        QCOMPARE(idsOf(list.itemsOf(thread)), (Ids{1, 2}));
        const auto stats = list.selectionStats();
        QVERIFY(stats);
        QVERIFY(stats->allInOneThread);
        QCOMPARE(idsOf(stats->selected), (Ids{1, 2}));
        QCOMPARE(idsOf(stats->selectedVisible), Ids{2});

        // The sets outlive changes to the list until they are deleted.
        mailbox.show(list, mailbox.other);
        QCOMPARE(idsOf(list.itemsOf(whole)), (Ids{1, 2, 3, 4}));
        list.deleteMessageSet(whole);
        QVERIFY(list.itemsOf(whole).isEmpty());
        QCOMPARE(idsOf(list.itemsOf(thread)), (Ids{1, 2}));
    }

    void outlivesItsWidget()
    {
        Mailbox mailbox;
        auto window = std::make_unique<QWidget>();
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, window.get());
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);
        window.reset();

        QVERIFY(!list.widget());
        QVERIFY(!list.tree());
        QVERIFY(!list.itemSelectionModel());
        QVERIFY(!list.currentItem().isValid());
        QVERIFY(list.selectedItemIds().isEmpty());
        QCOMPARE(list.selectionAsMessageSet(), MessageListView::noMessageSet);
        QVERIFY(!list.selectNext(Messages::Any, Existing::Clear, true, true));
        QVERIFY(!list.selectFirst(Messages::UnreadOnly, true));
        QVERIFY(!list.focusPrevious(Messages::Any, true, true));
        list.selectFocused(true);
        list.selectAll();
        list.invertSelection();
        list.selectSimilar();
        list.selectCurrentThread();
        list.selectAdjacentThread(true);
        list.setCurrentThreadExpanded(true);
        list.setAllThreadsExpanded(true);
        list.focusView();
        list.focusSearch(u"text"_s);
        list.saveCurrentSelection();
        list.reloadGlobalConfiguration();
        list.resetModelStorage();
        mailbox.show(list, mailbox.other, PreSelection::NewestCentered);
        QTRY_COMPARE(shownIds(list.model()), Ids{5});
    }
};

int main(int argc, char *argv[])
{
    // As in messagelistviewtest: objects messagelib keeps globally may outlive main(), so the application is never
    // deleted.
    new QApplication(argc, argv);
    OpusMessageListTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "opusmessagelisttest.moc"
