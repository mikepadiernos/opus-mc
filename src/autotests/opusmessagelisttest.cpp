/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/opusmessagelist.h"
#include "../widgets/messagelistsearch.h"
#include "../widgets/messageliststate.h"
#include "../widgets/opusmessagelistsettings.h"
#include "../widgets/opusmessagemodel.h"
#include "../widgets/opusmessagetree.h"
#include "../widgets/searchfieldactions.h"
#include "messagelisttestdata.h"

#include <Akonadi/MessageStatus>
#include <KConfigGroup>
#include <KSharedConfig>
#include <MessageList/QuickSearchLine>
#include <MessageList/SearchMessageByButtons>

#include <QAbstractButton>
#include <QAbstractProxyModel>
#include <QApplication>
#include <QButtonGroup>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QMimeData>
#include <QSignalSpy>
#include <QSortFilterProxyModel>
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
using Term = MessageListView::SearchTerm;
using Kind = MessageListView::SearchTerm::Kind;
using SearchButtons = MessageList::Core::SearchMessageByButtons;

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

/** The status button of the list's search row for @p status, as StatusFilterActions finds it. */
QAbstractButton *statusButton(const KMail::OpusMessageList &list, const Akonadi::MessageStatus &status)
{
    const auto buttons = list.searchRow() ? list.searchRow()->findChild<QWidget *>(u"mSearchStatusButtons"_s) : nullptr;
    const auto group = buttons ? buttons->findChild<QButtonGroup *>(u"mButtonGroup"_s, Qt::FindDirectChildrenOnly) : nullptr;
    return group ? group->button(status.toQInt32()) : nullptr;
}

/** Leaves out some messages unless told to show them, as the snooze filter does outside the Snoozed folder. */
class HideMessages : public QSortFilterProxyModel
{
public:
    explicit HideMessages(const Ids &hidden)
        : mHidden(hidden)
    {
    }

    void setShown(bool shown)
    {
        beginFilterChange();
        mShown = shown;
        endFilterChange(QSortFilterProxyModel::Direction::Rows);
    }

protected:
    [[nodiscard]] bool filterAcceptsRow(int row, const QModelIndex &parent) const override
    {
        const auto item = sourceModel()->index(row, 0, parent).data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
        return mShown || !mHidden.contains(item.id());
    }

private:
    Ids mHidden;
    bool mShown = false;
};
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
        QWidget *tree = list.tree();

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
        QVERIFY(!list.searchRow());
        QVERIFY(!list.searchField());
        QVERIFY(list.searchTerms().isEmpty());
        QVERIFY(!list.selectItems({5}, 5, false));
    }

    void readsTheSearchLine()
    {
        const SearchButtons::SearchOptions everywhere(SearchButtons::SearchEveryWhere);
        QVERIFY(KMail::searchTermsFromText(QString(), everywhere).isEmpty());
        // Shorter than messagelib searches.
        QVERIFY(KMail::searchTermsFromText(u"ab"_s, everywhere).isEmpty());
        QCOMPARE(KMail::searchTermsFromText(u"plans"_s, everywhere), (QList<Term>{{Kind::Text, u"plans"_s}}));
        QCOMPARE(KMail::searchTermsFromText(u"from:anna"_s, everywhere), (QList<Term>{{Kind::From, u"anna"_s}}));
        QCOMPARE(KMail::searchTermsFromText(u"is:unread"_s, everywhere), (QList<Term>{{Kind::IsUnread, QString()}}));
        // A lone plain text goes where the "Search in" buttons say.
        QCOMPARE(KMail::searchTermsFromText(u"plans"_s, SearchButtons::SearchOptions(SearchButtons::SearchAgainstSubject)),
                 (QList<Term>{{Kind::Subject, u"plans"_s}}));
        QCOMPARE(KMail::searchTermsFromText(u"anna"_s, SearchButtons::SearchOptions(SearchButtons::SearchAgainstFrom)), (QList<Term>{{Kind::From, u"anna"_s}}));
    }

    void filtersMessages()
    {
        const QList<MessageListTestData::Message> messages = MessageListTestData::standardMessages();
        Akonadi::Item::List items;
        for (const MessageListTestData::Message &message : messages) {
            items.append(MessageListTestData::item(message, 42));
        }
        const auto matching = [&items](const KMail::MessageSearchFilter &filter) {
            Ids ids;
            for (const Akonadi::Item &item : std::as_const(items)) {
                if (filter.matches(item)) {
                    ids.append(item.id());
                }
            }
            return ids;
        };
        const Akonadi::MessageStatus important = Akonadi::MessageStatus::statusImportant();

        QVERIFY(KMail::MessageSearchFilter().isEmpty());
        QCOMPARE(matching({}), (Ids{1, 2, 3, 4}));
        // Plain words: in the subject, the sender, or the recipients, ignoring case.
        QCOMPARE(matching({{{Kind::Text, u"PLANS"_s}}, {}}), (Ids{1, 2}));
        QCOMPARE(matching({{{Kind::Text, u"anna"_s}}, {}}), Ids{1});
        QCOMPARE(matching({{{Kind::Text, u"example.org"_s}}, {}}), (Ids{1, 2, 3, 4}));
        // Every word, in one of them.
        QCOMPARE(matching({{{Kind::Text, u"plans ben"_s}}, {}}), Ids{});
        QCOMPARE(matching({{{Kind::Text, u"plans re:"_s}}, {}}), Ids{2});
        // Words shorter than three characters are left out, as messagelib does.
        QCOMPARE(matching({{{Kind::Text, u"re"_s}}, {}}), (Ids{1, 2, 3, 4}));
        // One header.
        QCOMPARE(matching({{{Kind::From, u"ben"_s}}, {}}), Ids{2});
        QCOMPARE(matching({{{Kind::Subject, u"lunch"_s}}, {}}), Ids{3});
        QCOMPARE(matching({{{Kind::To, u"me@example.org"_s}}, {}}), (Ids{1, 2, 3, 4}));
        QCOMPARE(matching({{{Kind::Cc, u"anna"_s}}, {}}), Ids{});
        // Statuses, from the search line or the status filters; every one must match.
        QCOMPARE(matching({{{Kind::IsUnread, {}}}, {}}), (Ids{2, 3}));
        QCOMPARE(matching({{{Kind::IsRead, {}}}, {}}), (Ids{1, 4}));
        QCOMPARE(matching({{}, {important}}), Ids{4});
        QCOMPARE(matching({{}, {important, Akonadi::MessageStatus::statusUnread()}}), Ids{});
        QCOMPARE(matching({{{Kind::Text, u"plans"_s}}, {Akonadi::MessageStatus::statusUnread()}}), Ids{2});
        // Terms the list cannot check without more than the headers leave it as it is.
        QCOMPARE(matching({{{Kind::Body, u"hello"_s}, {Kind::Larger, u"2M"_s}}, {}}), (Ids{1, 2, 3, 4}));
    }

    void keepsTheShownMessageWhileItIsCurrent()
    {
        QStandardItemModel source;
        fillThreadAndMessage(source, QDate(2026, 12, 16));
        OpusMessageModel model;
        model.setSourceModel(&source);
        const KMail::MessageSearchFilter unread({{Kind::IsUnread, {}}}, {});
        QStandardItem *lunch = source.item(1);
        const auto setRead = [lunch](bool read) {
            auto item = lunch->data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
            if (read) {
                item.setFlag(Akonadi::MessageFlags::Seen);
            } else {
                item.clearFlag(Akonadi::MessageFlags::Seen);
            }
            // QStandardItem ignores a value equal to the old one, and items compare by id.
            lunch->setData(QVariant(), Akonadi::EntityTreeModel::ItemRole);
            lunch->setData(QVariant::fromValue(item), Akonadi::EntityTreeModel::ItemRole);
        };

        // The read thread stays for its unread reply.
        model.setSearchFilter(unread);
        QCOMPARE(model.searchFilter(), unread);
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.rowCount(model.index(0, 0)), 1);

        // A change to a message's flags filters it again.
        setRead(true);
        QCOMPARE(model.rowCount(), 1);
        setRead(false);
        QCOMPARE(model.rowCount(), 2);

        // Read while kept, it stays, also under a new filter.
        model.setKeptVisible(20);
        setRead(true);
        QCOMPARE(model.rowCount(), 2);
        model.setSearchFilter({});
        model.setSearchFilter(unread);
        QCOMPARE(model.rowCount(), 2);

        // Once another message is kept, it goes.
        model.setKeptVisible(11);
        QTRY_COMPARE(model.rowCount(), 1);
    }

    void searchesItsRow()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        QLineEdit *field = list.searchField();
        QVERIFY(field);
        QCOMPARE(KMail::searchFieldOf(list.searchRow()), field);
        QCOMPARE(list.searchRows(), QList<QWidget *>{list.searchRow()});
        // As messagelib: nothing to search before a folder is shown.
        QVERIFY(!field->isEnabled());
        list.setSearchPlaceholder(u"Search… <Alt+Q>"_s);
        QCOMPARE(field->placeholderText(), u"Search… <Alt+Q>"_s);

        mailbox.show(list, mailbox.inbox);
        QVERIFY(field->isEnabled());
        QTRY_COMPARE(list.model()->rowCount(), 3);

        // Typing filters once it pauses.
        field->setText(u"Lunch"_s);
        QCOMPARE(list.searchTerms(), (QList<Term>{{Kind::Text, u"Lunch"_s}}));
        QTRY_COMPARE(shownIds(list.model()), Ids{3});
        // A reply that matches keeps its thread, whose row shows it.
        field->setText(u"from:ben"_s);
        list.applySearch();
        QCOMPARE(shownIds(list.model()), Ids{2});
        QCOMPARE(list.model()->ownItem(list.model()->index(0, 0)).id(), 1);
        field->clear();
        list.applySearch();
        QCOMPARE(shownIds(list.model()), (Ids{3, 2, 4}));

        // The status filters, through the row's own buttons as the Status filters toolbar clicks them.
        QAbstractButton *unread = statusButton(list, Akonadi::MessageStatus::statusUnread());
        QVERIFY(unread);
        unread->click();
        QCOMPARE(shownIds(list.model()), (Ids{3, 2}));
        QAbstractButton *important = statusButton(list, Akonadi::MessageStatus::statusImportant());
        QVERIFY(important);
        unread->click();
        important->click();
        QCOMPARE(shownIds(list.model()), Ids{4});

        // Another folder starts without the search and filters, unless the search is locked.
        field->setText(u"Report"_s);
        list.applySearch();
        mailbox.show(list, mailbox.other);
        QVERIFY(field->text().isEmpty());
        QVERIFY(!important->isChecked());
        QTRY_COMPARE(shownIds(list.model()), Ids{5});
    }

    void selectsMessagesById()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);
        QSignalSpy selected(&list, &MessageListView::messageSelected);

        // Not in the folder: nothing changes.
        QVERIFY(!list.selectItems({99}, 99, true));
        QVERIFY(!list.selectItems({99}, 99, false));
        // All or nothing, while a folder loads.
        QVERIFY(!list.selectItems({3, 99}, 3, true));
        QVERIFY(list.selectedItemIds().isEmpty());

        QVERIFY(list.selectItems({3, 4}, 4, true));
        QCOMPARE(list.currentItem().id(), 4);
        QCOMPARE(sorted(list.selectedItemIds(false)), (Ids{3, 4}));
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 4);
        // Another current message in the same selection, which changes no selection, is announced too.
        QVERIFY(list.selectItems({3, 4}, 3, true));
        QCOMPARE(list.currentItem().id(), 3);
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 3);

        // Those there, once the folder is in; the first is current when the current one is missing.
        QVERIFY(list.selectItems({3, 99}, 99, false));
        QCOMPARE(list.currentItem().id(), 3);
        QCOMPARE(list.selectedItemIds(false), Ids{3});

        // A current message that was not selected stays unselected, so commands leave it alone. It is another
        // message than the one announced last, so its announcement is a fresh one.
        selected.clear();
        QVERIFY(list.selectItems({3}, 4, true));
        QCOMPARE(list.currentItem().id(), 4);
        QCOMPARE(selected.count(), 1);
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 4);
        QCOMPARE(list.selectedItemIds(false), Ids{3});
        QCOMPARE(list.selectedItemIds(true), Ids{3});
        // The same restore again still announces it once, so a cleared or new preview shows it.
        selected.clear();
        QVERIFY(list.selectItems({3}, 4, true));
        QCOMPARE(selected.count(), 1);
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 4);
        // And so does a repeated restore of a selected current message.
        QVERIFY(list.selectItems({3}, 3, true));
        selected.clear();
        QVERIFY(list.selectItems({3}, 3, true));
        QCOMPARE(selected.count(), 1);
        QCOMPARE(selected.last().first().value<Akonadi::Item>().id(), 3);

        // The first message and the reply of a closed thread, whose row shows the reply: the thread opens first, and
        // both stay selected.
        const QModelIndex thread = list.model()->index(1, 0);
        QVERIFY(!list.tree()->isExpanded(thread));
        QVERIFY(list.selectItems({1, 2}, 2, true));
        QVERIFY(list.tree()->isExpanded(thread));
        QCOMPARE(list.currentItem().id(), 2);
        QVERIFY(list.tree()->currentIndex().parent().isValid());
        QCOMPARE(sorted(list.selectedItemIds(false)), (Ids{1, 2}));
    }

    void keepsTheCurrentMessageWhenFiltering()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);

        // A read current message that is not selected, as after a switch: Unread keeps it, still unselected.
        QVERIFY(list.selectItems({3}, 4, true));
        QAbstractButton *unread = statusButton(list, Akonadi::MessageStatus::statusUnread());
        QVERIFY(unread);
        unread->click();
        QCOMPARE(shownIds(list.model()), (Ids{3, 2, 4}));
        QCOMPARE(list.currentItem().id(), 4);
        QCOMPARE(list.selectedItemIds(false), Ids{3});

        // Once another message is current, it goes.
        QVERIFY(list.selectFirst(Messages::Any, false));
        QTRY_COMPARE(shownIds(list.model()), (Ids{3, 2}));
    }

    void forgetsTheKeptMessageWithAnotherFolder()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);
        QVERIFY(list.selectItems({4}, 4, true));
        QCOMPARE(list.model()->keptVisible(), 4);

        // A locked Unread filter, with the read message current.
        QTest::keyClick(list.searchField(), Qt::Key_Q, Qt::AltModifier | Qt::ShiftModifier);
        QVERIFY(KMail::SearchFieldActions::isSearchLocked(list.searchRow()));
        QAbstractButton *unread = statusButton(list, Akonadi::MessageStatus::statusUnread());
        QVERIFY(unread);
        unread->click();
        QCOMPARE(shownIds(list.model()), (Ids{3, 2, 4}));

        // In the folder shown next, as a search folder holding it, it is filtered like any other message.
        mailbox.show(list, mailbox.inbox);
        QCOMPARE(list.model()->keptVisible(), -1);
        QVERIFY(unread->isChecked());
        QTRY_COMPARE(shownIds(list.model()), (Ids{3, 2}));
        QVERIFY(!list.currentItem().isValid());
    }

    void leavesOutMessagesBeforeThreading()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        QList<Akonadi::Collection::Id> prepared;
        const Akonadi::Collection::Id other = mailbox.other.id();
        list.setItemFilter(new HideMessages({2, 5}), [&prepared, other](QAbstractProxyModel *filter, const Akonadi::Collection &folder) {
            prepared.append(folder.id());
            static_cast<HideMessages *>(filter)->setShown(folder.id() == other);
        });

        // The reply is left out before threading, so the first message is a thread of its own.
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(shownIds(list.model()), (Ids{3, 4, 1}));
        QCOMPARE(list.model()->rowCount(list.model()->index(2, 0)), 0);

        // Prepared for each folder, as the snooze filter shows snoozed messages in the Snoozed folder.
        mailbox.show(list, mailbox.other);
        QTRY_COMPARE(shownIds(list.model()), Ids{5});
        QCOMPARE(prepared, (QList<Akonadi::Collection::Id>{42, 43}));
    }

    void carriesItsStateOver()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList first(&mailbox.entities, mailbox.config, &window);
        mailbox.show(first, mailbox.inbox);
        QTRY_COMPARE(first.model()->rowCount(), 3);
        first.searchField()->setText(u"is:unread"_s);
        first.applySearch();
        QVERIFY(first.selectFirst(Messages::Any, false));
        QVERIFY(first.selectNext(Messages::Any, Existing::Expand, false, false));

        const KMail::MessageListState state = KMail::MessageListState::capture(first, first.tree());
        QCOMPARE(state.folder.id(), 42);
        QCOMPARE(sorted(state.selected), (Ids{2, 3}));
        QCOMPARE(state.current, 2);
        QCOMPARE(state.search, u"is:unread"_s);
        QCOMPARE(state.focus, KMail::MessageListState::Focus::List);
        QCOMPARE(KMail::MessageListState::capture(first, first.searchField()).focus, KMail::MessageListState::Focus::Search);
        QCOMPARE(KMail::MessageListState::capture(first, &window).focus, KMail::MessageListState::Focus::Elsewhere);
        QCOMPARE(KMail::MessageListState::capture(first, nullptr).focus, KMail::MessageListState::Focus::Elsewhere);

        // The other list: the same folder, then the search, then the selection once the messages are in.
        KMail::OpusMessageList second(&mailbox.entities, mailbox.config, &window);
        mailbox.show(second, mailbox.inbox);
        state.restoreSearch(second);
        QCOMPARE(second.searchField()->text(), u"is:unread"_s);
        auto restorer = new KMail::MessageListSelectionRestorer(&second, state.selected, state.current, std::chrono::seconds(10));
        QSignalSpy finished(restorer, &KMail::MessageListSelectionRestorer::finished);
        QTRY_COMPARE(finished.count(), 1);
        QVERIFY(finished.first().first().toBool());
        QCOMPARE(second.currentItem().id(), 2);
        QCOMPARE(sorted(second.selectedItemIds(false)), (Ids{2, 3}));
        QTRY_COMPARE(shownIds(second.model()), (Ids{3, 2}));
        QCOMPARE(KMail::MessageListState::capture(second, second.tree()).search, state.search);
    }

    void carriesTheSearchInChoice()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList first(&mailbox.entities, mailbox.config, &window);
        mailbox.show(first, mailbox.inbox);
        auto firstRow = qobject_cast<MessageList::Core::QuickSearchLine *>(first.searchRow());
        QVERIFY(firstRow);
        firstRow->setSearchOptions(SearchButtons::SearchOptions(SearchButtons::SearchAgainstSubject));
        first.searchField()->setText(u"lunch"_s);
        QCOMPARE(first.searchTerms(), (QList<Term>{{Kind::Subject, u"lunch"_s}}));

        const KMail::MessageListState state = KMail::MessageListState::capture(first, nullptr);
        QCOMPARE(state.searchOptions, int(SearchButtons::SearchAgainstSubject));

        // The choice before the text, so the other list reads the word the same way.
        KMail::OpusMessageList second(&mailbox.entities, mailbox.config, &window);
        mailbox.show(second, mailbox.inbox);
        state.restoreSearch(second);
        QCOMPARE(second.searchTerms(), (QList<Term>{{Kind::Subject, u"lunch"_s}}));
    }

    void carriesAPendingStateOver()
    {
        using State = KMail::MessageListState;
        State pending;
        pending.folder = Akonadi::Collection(42);
        pending.selected = {2, 3};
        pending.current = 2;
        pending.search = u"lunch"_s;
        pending.searchOptions = int(SearchButtons::SearchAgainstSubject);
        pending.statusFilters = {u"messagelist_status_unread"_s};
        pending.searchLocked = true;
        pending.focus = State::Focus::List;
        // The list switched to, still loading: nothing selected or searched yet.
        State live;
        live.folder = Akonadi::Collection(42);
        live.focus = State::Focus::Search;

        State carried = State::stillPending(pending, live, {});
        QCOMPARE(carried.selected, pending.selected);
        QCOMPARE(carried.current, 2);
        QCOMPARE(carried.search, u"lunch"_s);
        QCOMPARE(carried.searchOptions, pending.searchOptions);
        QCOMPARE(carried.statusFilters, pending.statusFilters);
        QVERIFY(carried.searchLocked);
        QCOMPARE(carried.focus, State::Focus::Search);

        // What was changed meanwhile, even cleared, is the user's choice, part by part.
        carried = State::stillPending(pending, live, {.search = true});
        QVERIFY(carried.search.isEmpty());
        QCOMPARE(carried.searchOptions, 0);
        QCOMPARE(carried.statusFilters, pending.statusFilters);
        QVERIFY(carried.searchLocked);
        carried = State::stillPending(pending, live, {.statusFilters = true});
        QCOMPARE(carried.search, u"lunch"_s);
        QVERIFY(carried.statusFilters.isEmpty());
        QVERIFY(carried.searchLocked);
        carried = State::stillPending(pending, live, {.lock = true});
        QCOMPARE(carried.search, u"lunch"_s);
        QCOMPARE(carried.statusFilters, pending.statusFilters);
        QVERIFY(!carried.searchLocked);
        carried = State::stillPending(pending, live, {.search = true, .statusFilters = true, .lock = true});
        QVERIFY(carried.search.isEmpty());
        QVERIFY(carried.statusFilters.isEmpty());
        QVERIFY(!carried.searchLocked);
        QCOMPARE(carried.selected, pending.selected);

        // A selection made meanwhile wins too.
        live.selected = {4};
        live.current = 4;
        carried = State::stillPending(pending, live, {});
        QCOMPARE(carried.selected, Ids{4});
        QCOMPARE(carried.current, 4);
        QCOMPARE(carried.search, u"lunch"_s);
    }

    void restoringWaitsForEveryMessage()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);

        // One message never comes: once the rows stop arriving, those there are selected.
        auto restorer = new KMail::MessageListSelectionRestorer(&list, {3, 99}, 3, std::chrono::seconds(10));
        QSignalSpy finished(restorer, &KMail::MessageListSelectionRestorer::finished);
        QTRY_COMPARE(list.model()->rowCount(), 3);
        QTest::qWait(100);
        // Not yet: it waits for the missing one while the folder may still be loading.
        QVERIFY(finished.isEmpty());
        QVERIFY(list.selectedItemIds().isEmpty());
        QTRY_COMPARE(finished.count(), 1);
        QVERIFY(finished.first().first().toBool());
        QCOMPARE(list.selectedItemIds(false), Ids{3});
    }

    void restoringStopsWithAnotherFolder()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);

        // The Opus MC list does not announce a folder it is asked to show; the restorer notices on the next rows.
        auto restorer = new KMail::MessageListSelectionRestorer(&list, {3, 99}, 99, std::chrono::seconds(10));
        QSignalSpy finished(restorer, &KMail::MessageListSelectionRestorer::finished);
        mailbox.show(list, mailbox.other);
        QTRY_COMPARE(finished.count(), 1);
        QVERIFY(!finished.first().first().toBool());
        QVERIFY(list.selectedItemIds().isEmpty());
    }

    void restoringGivesWayToAnotherSelection()
    {
        Mailbox mailbox;
        QWidget window;
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        mailbox.show(list, mailbox.inbox);
        QTRY_COMPARE(list.model()->rowCount(), 3);

        // A message that never comes: the user's choice ends the wait.
        auto restorer = new KMail::MessageListSelectionRestorer(&list, {99}, 99, std::chrono::seconds(10));
        QSignalSpy finished(restorer, &KMail::MessageListSelectionRestorer::finished);
        QVERIFY(list.selectFirst(Messages::Any, false));
        QTRY_COMPARE(finished.count(), 1);
        QVERIFY(!finished.first().first().toBool());
        QCOMPARE(list.currentItem().id(), 3);

        // And the time limit.
        auto late = new KMail::MessageListSelectionRestorer(&list, {99}, 99, std::chrono::milliseconds(200));
        QSignalSpy timedOut(late, &KMail::MessageListSelectionRestorer::finished);
        QTRY_COMPARE(timedOut.count(), 1);
        QVERIFY(!timedOut.first().first().toBool());

        // Nothing to select ends it at once.
        auto nothing = new KMail::MessageListSelectionRestorer(&list, {}, -1, std::chrono::seconds(10));
        QSignalSpy none(nothing, &KMail::MessageListSelectionRestorer::finished);
        QTRY_COMPARE(none.count(), 1);
    }

    void givesTheFocusBack()
    {
        Mailbox mailbox;
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        KMail::OpusMessageList list(&mailbox.entities, mailbox.config, &window);
        layout->addWidget(list.widget());
        window.show();
        window.activateWindow();
        if (!QTest::qWaitForWindowActive(&window)) {
            QSKIP("The window cannot be made active on this platform.");
        }
        mailbox.show(list, mailbox.inbox);

        KMail::MessageListState state;
        state.focus = KMail::MessageListState::Focus::Search;
        state.restoreFocus(list);
        QTRY_VERIFY(list.searchHasFocus());
        state.focus = KMail::MessageListState::Focus::List;
        state.restoreFocus(list);
        QTRY_VERIFY(list.tree()->hasFocus());
        QVERIFY(!list.searchHasFocus());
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
