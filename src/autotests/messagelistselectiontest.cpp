/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/messagelistselection.h"

#include <QStandardItemModel>
#include <QTest>
#include <QTreeView>

using namespace Qt::Literals::StringLiterals;
using namespace KMail::MessageListSelection;

namespace
{
constexpr int subjectRole = Qt::UserRole + 50;

QStandardItem *message(qint64 id, const QString &subject)
{
    auto item = new QStandardItem(subject);
    item->setData(id, itemIdRole);
    item->setData(subject, subjectRole);
    return item;
}

QStandardItem *group(const QString &label)
{
    return new QStandardItem(label);
}

QList<qint64> ids(const QModelIndexList &indexes)
{
    QList<qint64> result;
    for (const QModelIndex &index : indexes) {
        result.append(index.data(itemIdRole).toLongLong());
    }
    return result;
}

QString subjectOf(const QModelIndex &index)
{
    return index.data(subjectRole).toString();
}
} // namespace

class MessageListSelectionTest : public QObject
{
    Q_OBJECT
private:
    QStandardItemModel mModel;
    QTreeView mView;

    QModelIndex find(qint64 id)
    {
        const QModelIndexList matches = mModel.match(mModel.index(0, 0), itemIdRole, id, 1, Qt::MatchExactly | Qt::MatchRecursive);
        return matches.value(0);
    }

private Q_SLOTS:
    void init()
    {
        // Today: thread 1 (2, 3 below it), thread 4. Yesterday: thread 5 (6 below, collapsed).
        mModel.clear();
        auto today = group(u"Today"_s);
        auto first = message(1, u"Hello"_s);
        auto reply = message(2, u"Re: Hello"_s);
        reply->appendRow(message(3, u"RE: Re: hello"_s));
        first->appendRow(reply);
        today->appendRow(first);
        today->appendRow(message(4, u"Other"_s));
        auto yesterday = group(u"Yesterday"_s);
        auto older = message(5, u"Fwd: [2] Hello  "_s);
        older->appendRow(message(6, u"AW: Unrelated"_s));
        yesterday->appendRow(older);
        mModel.appendRow(today);
        mModel.appendRow(yesterday);
        mView.setModel(&mModel);
        mView.setSelectionMode(QAbstractItemView::ExtendedSelection);
        mView.expandAll();
        mView.collapse(find(5));
    }

    void groupsAreNotMessages()
    {
        QVERIFY(!isMessage(mModel.index(0, 0)));
        QVERIFY(isMessage(find(1)));
    }

    void threadsAreFoundFromAnyMessage()
    {
        QCOMPARE(threadRoot(find(3)), find(1));
        QCOMPARE(threadRoot(find(1)), find(1));
        QCOMPARE(ids(threadMessages(find(1))), (QList<qint64>{1, 2, 3}));
        QCOMPARE(ids(threadMessages(find(4))), (QList<qint64>{4}));
        QCOMPARE(ids(threadMessages(threadRoot(find(6)))), (QList<qint64>{5, 6}));
    }

    void threadsStepAcrossGroups()
    {
        QCOMPARE(adjacentThread(find(2), true), find(4));
        QCOMPARE(adjacentThread(find(4), true), find(5));
        QVERIFY(!adjacentThread(find(6), true).isValid());
        QCOMPARE(adjacentThread(find(5), false), find(4));
        QCOMPARE(adjacentThread(find(3), false).isValid(), false);
    }

    void flatListsStepByMessage()
    {
        QStandardItemModel flat;
        flat.appendRow(message(10, u"A"_s));
        flat.appendRow(message(11, u"B"_s));
        QCOMPARE(adjacentThread(flat.index(0, 0), true), flat.index(1, 0));
        QVERIFY(!adjacentThread(flat.index(1, 0), true).isValid());
    }

    void subjectsIgnoreReplyAndForwardPrefixes()
    {
        QCOMPARE(normalizedSubject(u"Re: Hello"_s), u"hello"_s);
        QCOMPARE(normalizedSubject(u"RE: re:  Hello   world"_s), u"hello world"_s);
        QCOMPARE(normalizedSubject(u"Fwd: [3] Fw: SV: VS: WG: AW: Hello"_s), u"hello"_s);
        QCOMPARE(normalizedSubject(u"Re[2]: Hello"_s), u"hello"_s);
        QCOMPARE(normalizedSubject(u"Hello: World"_s), u"hello: world"_s);
        QVERIFY(normalizedSubject(u"  "_s).isEmpty());
    }

    void similarMessagesShareTheSubject()
    {
        QCOMPARE(ids(similarMessages(find(1), subjectOf)), (QList<qint64>{1, 2, 3, 5}));
        QCOMPARE(ids(similarMessages(find(4), subjectOf)), (QList<qint64>{4}));
    }

    void selectingReplacesTheSelection()
    {
        select(&mView, {find(4)}, find(4));
        select(&mView, threadMessages(find(1)), find(1));
        QList<qint64> selectedIds = ids(mView.selectionModel()->selectedRows());
        std::sort(selectedIds.begin(), selectedIds.end());
        QCOMPARE(selectedIds, (QList<qint64>{1, 2, 3}));
        QCOMPARE(mView.currentIndex(), find(1));
    }

    void invertingFlipsOnlyVisibleMessages()
    {
        QCOMPARE(ids(visibleMessages(&mView)), (QList<qint64>{1, 2, 3, 4, 5}));
        select(&mView, {find(1)}, find(1));
        invertSelection(&mView);
        QModelIndexList selected = mView.selectionModel()->selectedRows();
        QList<qint64> selectedIds = ids(selected);
        std::sort(selectedIds.begin(), selectedIds.end());
        // The group headers and the collapsed 6 stay unselected.
        QCOMPARE(selectedIds, (QList<qint64>{2, 3, 4, 5}));
    }
};

QTEST_MAIN(MessageListSelectionTest)
#include "messagelistselectiontest.moc"
