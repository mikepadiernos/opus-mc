/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../deckmapping.h"

#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::NextcloudDeck;

namespace
{
Card milk()
{
    Card card;
    card.id = 11;
    card.stackId = 8;
    card.title = u"Buy milk"_s;
    card.description = u"From the **market**"_s;
    card.owner = u"alice"_s;
    card.order = 1;
    card.due = QDateTime(QDate(2026, 12, 24), QTime(18, 0), QTimeZone::UTC);
    card.hasDone = true;
    card.labels = {{5, u"Errand"_s, u"31CC7C"_s}, {6, u"Home"_s, u"0082c9"_s}};
    card.created = QDateTime::fromSecsSinceEpoch(1766300000, QTimeZone::UTC);
    card.lastModified = 1766400100;
    card.etag = u"c11"_s;
    return card;
}

Stack stack(qint64 id, const QString &title)
{
    Stack result;
    result.id = id;
    result.boardId = 3;
    result.title = title;
    return result;
}
} // namespace

class NextcloudDeckMappingTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void cardsBecomeTodos()
    {
        const auto todo = todoFromCard(milk(), stack(8, u"To do"_s), cardUid(u"cloud.example.org"_s, 11));
        QCOMPARE(todo->uid(), u"nextcloud-deck-card-11@cloud.example.org"_s);
        QCOMPARE(todo->summary(), u"Buy milk"_s);
        QCOMPARE(todo->description(), u"From the **market**"_s);
        QVERIFY(todo->hasDueDate());
        QCOMPARE(todo->dtDue().toUTC(), QDateTime(QDate(2026, 12, 24), QTime(18, 0), QTimeZone::UTC));
        QVERIFY(!todo->allDay());
        QVERIFY(!todo->isCompleted());
        QCOMPARE(todo->categories(), (QStringList{u"Errand"_s, u"Home"_s}));
        QCOMPARE(stackIdOf(todo), 8);
        QCOMPARE(todo->customProperty(propertyApp, stackTitleKey), u"To do"_s);
        QCOMPARE(todo->created(), QDateTime::fromSecsSinceEpoch(1766300000, QTimeZone::UTC));

        // Deck 1.12 and later mark a card done.
        Card done = milk();
        done.done = QDateTime(QDate(2026, 12, 25), QTime(9, 30), QTimeZone::UTC);
        const auto finished = todoFromCard(done, stack(8, u"To do"_s), u"uid"_s);
        QVERIFY(finished->isCompleted());
        QCOMPARE(finished->completed().toUTC(), done.done);
    }

    void olderServersUseADoneStack()
    {
        Card card = milk();
        card.hasDone = false;
        QVERIFY(todoFromCard(card, stack(9, u"Done"_s), u"uid"_s)->isCompleted());
        QVERIFY(todoFromCard(card, stack(9, u" done "_s), u"uid"_s)->isCompleted());
        QVERIFY(!todoFromCard(card, stack(8, u"Doing"_s), u"uid"_s)->isCompleted());
        // With the done field, the stack's name does not matter.
        card.hasDone = true;
        QVERIFY(!todoFromCard(card, stack(9, u"Done"_s), u"uid"_s)->isCompleted());
    }

    void todosBecomeCards()
    {
        const Card base = milk();
        auto todo = todoFromCard(base, stack(8, u"To do"_s), u"uid"_s);
        todo->setSummary(u"Buy oat milk"_s);
        todo->setDescription(u"Two cartons"_s);
        todo->setDtDue(QDateTime(QDate(2026, 12, 27), QTime(10, 0), QTimeZone::UTC));
        todo->setCompleted(QDateTime(QDate(2026, 12, 26), QTime(8, 0), QTimeZone::UTC));
        const Card card = cardFromTodo(todo, base);
        QCOMPARE(card.id, 11);
        QCOMPARE(card.title, u"Buy oat milk"_s);
        QCOMPARE(card.description, u"Two cartons"_s);
        QCOMPARE(card.due, QDateTime(QDate(2026, 12, 27), QTime(10, 0), QTimeZone::UTC));
        QCOMPARE(card.done, QDateTime(QDate(2026, 12, 26), QTime(8, 0), QTimeZone::UTC));
        // What Deck keeps and the task does not have stays as it was.
        QCOMPARE(card.owner, u"alice"_s);
        QCOMPARE(card.order, 1);
        QCOMPARE(card.stackId, 8);

        todo->setCompleted(false);
        todo->setDtDue({});
        const Card reopened = cardFromTodo(todo, base);
        QVERIFY(!reopened.done.isValid());
        QVERIFY(!reopened.due.isValid());

        // Deck needs a title: the first line of the description, or a placeholder.
        todo->setSummary(QString());
        todo->setDescription(u"\n  Call the plumber  \nabout the sink"_s);
        QCOMPARE(cardFromTodo(todo, base).title, u"Call the plumber"_s);
        todo->setDescription(QString());
        QVERIFY(!cardFromTodo(todo, base).title.isEmpty());
        todo->setSummary(QString(300, u'x'));
        QCOMPARE(cardFromTodo(todo, base).title.size(), 255);
    }

    void choosesTheStack()
    {
        const QList<Stack> stacks{stack(8, u"To do"_s), stack(10, u"Doing"_s), stack(9, u"Done"_s)};
        QCOMPARE(targetStack(false, stacks, 10, true), 10);
        QCOMPARE(targetStack(true, stacks, 10, true), 10);
        QCOMPARE(targetStack(false, stacks, 404, true), 8);
        QCOMPARE(targetStack(false, {}, 8, true), 0);
        // Without the done field, finishing moves the card to Done, and reopening out of it.
        QCOMPARE(targetStack(true, stacks, 10, false), 9);
        QCOMPARE(targetStack(false, stacks, 9, false), 8);
        QCOMPARE(targetStack(true, stacks, 9, false), 9);
        QCOMPARE(targetStack(true, {stack(8, u"To do"_s)}, 8, false), 8);
    }

    void serverChangesKeepWhatDeckHasNot()
    {
        auto todo = todoFromCard(milk(), stack(8, u"To do"_s), u"uid-11"_s);
        todo->setPriority(1);
        todo->setDtStart(QDateTime(QDate(2026, 12, 20), QTime(9, 0), QTimeZone::UTC));
        todo->setCompleted(QDateTime(QDate(2026, 12, 21), QTime(9, 0), QTimeZone::UTC));

        Card changed = milk();
        changed.title = u"Buy milk and bread"_s;
        changed.due = {};
        changed.labels.clear();
        applyCard(todo, changed, stack(10, u"Doing"_s));
        QCOMPARE(todo->uid(), u"uid-11"_s);
        QCOMPARE(todo->summary(), u"Buy milk and bread"_s);
        QVERIFY(!todo->hasDueDate());
        QVERIFY(todo->categories().isEmpty());
        // Reopened in Deck.
        QVERIFY(!todo->isCompleted());
        QCOMPARE(stackIdOf(todo), 10);
        QCOMPARE(todo->priority(), 1);
        QCOMPARE(todo->dtStart().toUTC(), QDateTime(QDate(2026, 12, 20), QTime(9, 0), QTimeZone::UTC));
    }

    void revisionsRoundTrip()
    {
        const CardRevision revision = CardRevision::of(3, milk());
        QCOMPARE(revision.toString(), u"3:8:1766400100:c11"_s);
        const CardRevision parsed = CardRevision::fromString(revision.toString());
        QCOMPARE(parsed.boardId, 3);
        QCOMPARE(parsed.stackId, 8);
        QCOMPARE(parsed.lastModified, 1766400100);
        QCOMPARE(parsed.etag, u"c11"_s);
        QCOMPARE(CardRevision::fromString(QString()).boardId, 0);
    }

    void payloadsRoundTrip()
    {
        const auto todo = todoFromCard(milk(), stack(8, u"To do"_s), u"uid-11"_s);
        const auto back = todoFromICal(toICal(todo));
        QVERIFY(back);
        QCOMPARE(back->uid(), u"uid-11"_s);
        QCOMPARE(back->summary(), u"Buy milk"_s);
        QCOMPARE(back->categories(), todo->categories());
        QCOMPARE(stackIdOf(back), 8);
        QVERIFY(!todoFromICal("not a calendar"));
    }
};

QTEST_GUILESS_MAIN(NextcloudDeckMappingTest)
#include "nextclouddeckmappingtest.moc"
