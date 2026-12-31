/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../contacts/contactmenuactions.h"

#include <QTest>

using namespace KMail::ContactMenuActions;
using Rights = std::optional<Akonadi::Collection::Rights>;
using Actions = QList<Action>;

Q_DECLARE_METATYPE(Rights)

class ContactMenuActionsTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void offersActionsForMatchesAndRights_data()
    {
        QTest::addColumn<int>("matches");
        QTest::addColumn<Rights>("rights");
        QTest::addColumn<Actions>("expected");

        const Actions add{Action::AddToAddressBook, Action::AddToExistingContact};
        const Rights all = Akonadi::Collection::AllRights;
        const Rights readOnly = Akonadi::Collection::ReadOnly;
        const Rights change = Akonadi::Collection::CanChangeItem;
        const Rights createOnly = Akonadi::Collection::Rights(Akonadi::Collection::CanCreateItem | Akonadi::Collection::CanDeleteItem);

        QTest::newRow("none") << 0 << Rights() << add;
        QTest::newRow("none, rights ignored") << 0 << all << add;
        QTest::newRow("one, writable") << 1 << all << Actions{Action::EditContact};
        QTest::newRow("one, change only") << 1 << change << Actions{Action::EditContact};
        QTest::newRow("one, read-only") << 1 << readOnly << Actions{Action::ShowContact};
        QTest::newRow("one, create but not change") << 1 << createOnly << Actions{Action::ShowContact};
        QTest::newRow("one, rights unknown") << 1 << Rights() << Actions{Action::ShowContact};
        QTest::newRow("several, writable") << 2 << all << Actions{Action::OpenInAddressBook};
        QTest::newRow("several, read-only") << 3 << readOnly << Actions{Action::OpenInAddressBook};
    }

    void offersActionsForMatchesAndRights()
    {
        QFETCH(int, matches);
        QFETCH(Rights, rights);
        QFETCH(Actions, expected);
        QCOMPARE(addressActions(matches, rights), expected);
    }

    void editsOnlyWhereChangesAreAllowed()
    {
        QCOMPARE(contactAction(Akonadi::Collection::AllRights), Action::EditContact);
        QCOMPARE(contactAction(Akonadi::Collection::ReadOnly), Action::ShowContact);
        QCOMPARE(contactAction(std::nullopt), Action::ShowContact);
    }
};

QTEST_GUILESS_MAIN(ContactMenuActionsTest)
#include "contactmenuactionstest.moc"
