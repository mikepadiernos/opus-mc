/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../contacts/contacthandoffs.h"

#include <KContacts/PhoneNumber>

#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace ContactHandoffs = KMail::ContactHandoffs;

class ContactHandoffsTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void choosesThePreferredAddress()
    {
        KContacts::Addressee ada;
        ada.setGivenName(u"Ada"_s);
        ada.setFamilyName(u"Lovelace"_s);
        QVERIFY(ContactHandoffs::emailRecipient(ada).isEmpty());
        ada.addEmail(KContacts::Email(u"ada@work.example"_s));
        KContacts::Email home(u"ada@home.example"_s);
        home.setPreferred(true);
        ada.addEmail(home);
        QCOMPARE(ContactHandoffs::emailRecipient(ada), u"Ada Lovelace <ada@home.example>"_s);

        // A name that needs quoting in an address is quoted.
        KContacts::Addressee team;
        team.setFormattedName(u"Team, Opus"_s);
        team.setOrganization(u"Opus"_s);
        team.addEmail(KContacts::Email(u"team@example.org"_s));
        QVERIFY(ContactHandoffs::emailRecipient(team).endsWith(u"<team@example.org>"_s));
        QVERIFY(ContactHandoffs::emailRecipient(team).startsWith(u'"'));
    }

    void choosesThePreferredPhoneNumber()
    {
        KContacts::Addressee contact;
        QVERIFY(ContactHandoffs::phoneNumber(contact).isEmpty());
        contact.insertPhoneNumber(KContacts::PhoneNumber(u" +1 555 0100 "_s, KContacts::PhoneNumber::Work));
        QCOMPARE(ContactHandoffs::phoneNumber(contact), u"+1 555 0100"_s);
        contact.insertPhoneNumber(KContacts::PhoneNumber(u"+1 555 0199"_s, KContacts::PhoneNumber::Cell | KContacts::PhoneNumber::Pref));
        QCOMPARE(ContactHandoffs::phoneNumber(contact), u"+1 555 0199"_s);
    }
};

QTEST_GUILESS_MAIN(ContactHandoffsTest)

#include "contacthandoffstest.moc"
