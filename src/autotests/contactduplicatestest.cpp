/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../contacts/contactduplicates.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace KMail::ContactDuplicates;

namespace
{
KContacts::Addressee contact(const QString &name, const QStringList &emails = {}, const QStringList &phones = {})
{
    KContacts::Addressee result;
    result.setFormattedName(name);
    for (const QString &email : emails) {
        result.addEmail(KContacts::Email(email));
    }
    for (const QString &phone : phones) {
        result.insertPhoneNumber(KContacts::PhoneNumber(phone));
    }
    return result;
}
}

class ContactDuplicatesTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void findsBySharedDetails()
    {
        const KContacts::Addressee::List contacts{
            contact(u"Ada Lovelace"_s, {u"ada@example.org"_s}),
            contact(u"A. Lovelace"_s, {u"ADA@example.org "_s}),
            contact(u"Charles Babbage"_s, {}, {u"+44 20 7946 0958"_s}),
            contact(u"Babbage"_s, {}, {u"020 7946 0958"_s}),
            contact(u"Lovelace, Ada"_s),
            contact(u"Mary Somerville"_s, {}, {u"1234"_s}),
            contact(u"Somerville"_s, {}, {u"1234"_s}),
            contact(u"Grace Hopper"_s),
        };
        const QList<Group> groups = find(contacts);
        QCOMPARE(groups.size(), 2);
        // The same email, then the same name with the words in another order.
        QCOMPARE(groups.at(0).members, (QList<int>{0, 1, 4}));
        QCOMPARE(groups.at(0).reasons, SameEmail | SameName);
        // The same number written two ways; short numbers alone never match.
        QCOMPARE(groups.at(1).members, (QList<int>{2, 3}));
        QCOMPARE(groups.at(1).reasons, int(SamePhone));
        QVERIFY(find({}).isEmpty());
    }

    void joinsSetsThroughAThirdContact()
    {
        const KContacts::Addressee::List contacts{
            contact(u"Ada"_s, {u"ada@example.org"_s}),
            contact(u"Countess"_s, {u"countess@example.org"_s}, {u"555 123 4567"_s}),
            contact(u"Ada L"_s, {u"ada@example.org"_s}, {u"(555) 123-4567"_s}),
        };
        const QList<Group> groups = find(contacts);
        QCOMPARE(groups.size(), 1);
        QCOMPARE(groups.at(0).members, (QList<int>{0, 1, 2}));
        QCOMPARE(groups.at(0).reasons, SameEmail | SamePhone);
    }

    void choosesTheMostComplete()
    {
        KContacts::Addressee full = contact(u"Ada Lovelace"_s, {u"ada@example.org"_s, u"countess@example.org"_s}, {u"555 123 4567"_s});
        full.setOrganization(u"Analytical Engines"_s);
        const KContacts::Addressee::List contacts{contact(u"Ada"_s, {u"ada@example.org"_s}), full, contact(u"Ada L"_s, {u"ada@example.org"_s})};
        QCOMPARE(mostComplete(contacts, {0, 1, 2}), 1);
        QCOMPARE(mostComplete(contacts, {0, 2}), 0);
    }

    void mergesDetails()
    {
        KContacts::Addressee kept = contact(u"Ada Lovelace"_s, {u"ada@example.org"_s}, {u"+44 20 7946 0958"_s});
        kept.setNote(u"Met at the Royal Society."_s);
        kept.setCategories({u"Friends"_s});
        kept.setTitle(u"Countess"_s);

        KContacts::Addressee other = contact(u"A. Lovelace"_s, {u"ADA@example.org"_s, u"countess@example.org"_s}, {u"020 7946 0958"_s, u"555 123 4567"_s});
        other.setNote(u"Prefers letters."_s);
        other.setCategories({u"friends"_s, u"Mathematics"_s});
        other.setOrganization(u"Analytical Engines"_s);
        other.setTitle(u"Analyst"_s);
        other.setBirthday(QDate(1815, 12, 10));
        KContacts::Address address(KContacts::Address::Home);
        address.setStreet(u"12 St James's Square"_s);
        address.setLocality(u"London"_s);
        other.insertAddress(address);

        KContacts::Addressee third = contact(u"Ada"_s);
        third.setNote(u"Prefers letters."_s);
        third.insertAddress(address);

        const KContacts::Addressee result = merged(kept, {other, third});
        QCOMPARE(result.uid(), kept.uid());
        QCOMPARE(result.formattedName(), u"Ada Lovelace"_s);
        QCOMPARE(result.emails(), (QStringList{u"ada@example.org"_s, u"countess@example.org"_s}));
        QCOMPARE(result.phoneNumbers().size(), 2);
        QCOMPARE(result.addresses().size(), 1);
        QCOMPARE(result.categories(), (QStringList{u"Friends"_s, u"Mathematics"_s}));
        // Empty fields are filled; fields with a value keep it.
        QCOMPARE(result.organization(), u"Analytical Engines"_s);
        QCOMPARE(result.title(), u"Countess"_s);
        QCOMPARE(result.birthday().date(), QDate(1815, 12, 10));
        QVERIFY(!result.birthdayHasTime());
        QCOMPARE(result.note(), u"Met at the Royal Society.\n\nPrefers letters."_s);
    }

    void redirectsGroups()
    {
        KContacts::ContactGroup group(u"Society"_s);
        KContacts::ContactGroup::ContactReference byId(u"12"_s);
        KContacts::ContactGroup::ContactReference byUid;
        byUid.setGid(u"uid-13"_s);
        byUid.setPreferredEmail(u"countess@example.org"_s);
        KContacts::ContactGroup::ContactReference keptOne(u"10"_s);
        KContacts::ContactGroup::ContactReference unrelated(u"40"_s);
        group.append(byId);
        group.append(unrelated);
        group.append(byUid);
        group.append(KContacts::ContactGroup::Data(u"Guest"_s, u"guest@example.org"_s));

        QVERIFY(!redirect(group, {{u"99"_s, u"uid-99"_s}}, {u"10"_s, u"uid-10"_s}));
        QVERIFY(redirect(group, {{u"12"_s, u"uid-12"_s}, {u"13"_s, u"uid-13"_s}}, {u"10"_s, u"uid-10"_s}));
        // The first reference now names the kept contact; the second one to it is dropped.
        QCOMPARE(group.contactReferenceCount(), 2);
        QCOMPARE(group.contactReference(0).uid(), u"10"_s);
        QCOMPARE(group.contactReference(0).gid(), u"uid-10"_s);
        QCOMPARE(group.contactReference(1).uid(), u"40"_s);
        QCOMPARE(group.dataCount(), 1);

        KContacts::ContactGroup already(u"Already"_s);
        already.append(keptOne);
        already.append(byId);
        QVERIFY(redirect(already, {{u"12"_s, QString()}}, {u"10"_s, u"uid-10"_s}));
        QCOMPARE(already.contactReferenceCount(), 1);
    }
};

QTEST_GUILESS_MAIN(ContactDuplicatesTest)
#include "contactduplicatestest.moc"
