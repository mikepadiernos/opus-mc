/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/eventrights.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::EventRights::Action;
using KMail::EventRights::refusal;

class EventRightsTest : public QObject
{
    Q_OBJECT
private:
    static Akonadi::Collection calendar(Akonadi::Collection::Rights rights)
    {
        Akonadi::Collection collection(7);
        collection.setName(u"Holidays"_s);
        collection.setRights(rights);
        return collection;
    }

private Q_SLOTS:
    void writableCalendarsTakeChangesAndDeletions()
    {
        const auto writable = calendar(Akonadi::Collection::CanChangeItem | Akonadi::Collection::CanDeleteItem | Akonadi::Collection::CanCreateItem);
        QVERIFY(refusal(writable, u"Nextcloud"_s, Action::Change).isEmpty());
        QVERIFY(refusal(writable, u"Nextcloud"_s, Action::Delete).isEmpty());
    }

    void readOnlyCalendarsSayWhy()
    {
        const auto readOnly = calendar(Akonadi::Collection::ReadOnly);
        const QString change = refusal(readOnly, u"Google"_s, Action::Change);
        QVERIFY(change.contains(u"Holidays"_s));
        QVERIFY(change.contains(u"Google"_s));
        QVERIFY(change.contains(u"read-only"_s));
        QVERIFY(change.contains(u"changed"_s));
        const QString remove = refusal(readOnly, u"Google"_s, Action::Delete);
        QVERIFY(remove.contains(u"read-only"_s));
        QVERIFY(remove.contains(u"deleted"_s));
        // An account named as its calendar is not named twice.
        QVERIFY(!refusal(readOnly, u"Holidays"_s, Action::Change).contains(u" in "_s));
    }

    void eachRightIsCheckedOnItsOwn()
    {
        const auto noDeleting = calendar(Akonadi::Collection::CanChangeItem);
        QVERIFY(refusal(noDeleting, {}, Action::Change).isEmpty());
        const QString remove = refusal(noDeleting, {}, Action::Delete);
        QVERIFY(!remove.isEmpty());
        QVERIFY(!remove.contains(u"read-only"_s));

        const auto noChanging = calendar(Akonadi::Collection::CanDeleteItem);
        QVERIFY(refusal(noChanging, {}, Action::Delete).isEmpty());
        QVERIFY(!refusal(noChanging, {}, Action::Change).isEmpty());
    }

    void anUnknownCalendarTakesNothing()
    {
        QVERIFY(!refusal(Akonadi::Collection(), {}, Action::Change).isEmpty());
        QVERIFY(!refusal(Akonadi::Collection(), {}, Action::Delete).isEmpty());
    }
};

QTEST_GUILESS_MAIN(EventRightsTest)
#include "eventrightstest.moc"
