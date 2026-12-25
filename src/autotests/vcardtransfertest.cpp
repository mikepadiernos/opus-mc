/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../contacts/vcardtransfer.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace VCardTransfer = KMail::VCardTransfer;

class VCardTransferTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void readsSeveralContacts()
    {
        const QByteArray file =
            "BEGIN:VCARD\r\nVERSION:3.0\r\nFN:Ada Lovelace\r\nN:Lovelace;Ada;;;\r\nEMAIL;TYPE=PREF:ada@example.org\r\nTEL;TYPE=CELL:+1 555 "
            "0100\r\nEND:VCARD\r\n"
            "BEGIN:VCARD\r\nVERSION:4.0\r\nFN:Charles Babbage\r\nEMAIL:charles@example.org\r\nEND:VCARD\r\n"
            "BEGIN:VCARD\r\nVERSION:3.0\r\nNOTE:nothing to go by\r\nEND:VCARD\r\n"
            "BEGIN:VCARD\r\nVERSION:2.1\r\nORG:Analytical Engines\r\nEND:VCARD\r\n";
        const VCardTransfer::Parsed parsed = VCardTransfer::parse(file);
        QCOMPARE(parsed.contacts.size(), 3);
        QCOMPARE(parsed.skipped, 1);
        QCOMPARE(parsed.contacts.at(0).formattedName(), u"Ada Lovelace"_s);
        QCOMPARE(parsed.contacts.at(0).preferredEmail(), u"ada@example.org"_s);
        QCOMPARE(parsed.contacts.at(1).preferredEmail(), u"charles@example.org"_s);
        QCOMPARE(parsed.contacts.at(2).organization(), u"Analytical Engines"_s);

        QVERIFY(VCardTransfer::parse(QByteArray()).contacts.isEmpty());
        QVERIFY(VCardTransfer::parse("not a vcard").contacts.isEmpty());
    }

    void writesWhatItReads()
    {
        KContacts::Addressee ada;
        ada.setGivenName(u"Ada"_s);
        ada.setFamilyName(u"Lovelace"_s);
        ada.setFormattedName(u"Ada Lovelace"_s);
        ada.addEmail(KContacts::Email(u"ada@example.org"_s));
        ada.insertPhoneNumber(KContacts::PhoneNumber(u"+1 555 0100"_s, KContacts::PhoneNumber::Cell));
        KContacts::Addressee charles;
        charles.setFormattedName(u"Charles Babbage"_s);
        charles.addEmail(KContacts::Email(u"charles@example.org"_s));

        const QByteArray file = VCardTransfer::write({ada, charles});
        QVERIFY(file.contains("VERSION:3.0"));
        const VCardTransfer::Parsed back = VCardTransfer::parse(file);
        QCOMPARE(back.contacts.size(), 2);
        QCOMPARE(back.skipped, 0);
        QCOMPARE(back.contacts.at(0).familyName(), u"Lovelace"_s);
        QCOMPARE(back.contacts.at(0).phoneNumbers().size(), 1);
        QCOMPARE(back.contacts.at(1).preferredEmail(), u"charles@example.org"_s);
    }
};

QTEST_GUILESS_MAIN(VCardTransferTest)

#include "vcardtransfertest.moc"
