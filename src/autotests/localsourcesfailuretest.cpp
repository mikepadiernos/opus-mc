/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../accounts/localsources.h"

#include <KLocalizedString>

#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::LocalSources;

/** The message Calendar, Tasks, and Contacts show when a local source can't be made (#612). */
class LocalSourcesFailureTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        KLocalizedString::setLanguages({u"en_US"_s});
    }

    void namesTheMissingBackend_data()
    {
        QTest::addColumn<LocalSources::Kind>("kind");
        QTest::addColumn<QString>("expected");
        QTest::newRow("calendar")
            << LocalSources::Kind::Calendar
            << u"Local Calendar can't be created: the calendar backend (akonadi_ical_resource) is not installed. It is part of KDE PIM Runtime (kdepim-runtime)."_s;
        QTest::newRow("address book")
            << LocalSources::Kind::AddressBook
            << u"Local Address Book can't be created: the contacts backend (akonadi_contacts_resource) is not installed. It is part of KDE PIM Runtime (kdepim-runtime)."_s;
    }

    void namesTheMissingBackend()
    {
        QFETCH(LocalSources::Kind, kind);
        QFETCH(QString, expected);
        QCOMPARE(LocalSources::describeFailure(kind, false), expected);
        // A missing backend is what matters, whatever error came with it.
        QCOMPARE(LocalSources::describeFailure(kind, false, u"Unknown agent type"_s), expected);
        QVERIFY(expected.contains(LocalSources::resourceType(kind)));
        QVERIFY(expected.startsWith(LocalSources::defaultName(kind)));
    }

    void reportsOtherErrors_data()
    {
        QTest::addColumn<LocalSources::Kind>("kind");
        QTest::addColumn<QString>("error");
        QTest::addColumn<QString>("expected");
        QTest::newRow("calendar") << LocalSources::Kind::Calendar << u"No reply from the resource."_s
                                  << u"Local Calendar can't be set up: No reply from the resource."_s;
        QTest::newRow("address book") << LocalSources::Kind::AddressBook << u"No reply from the resource."_s
                                      << u"Local Address Book can't be set up: No reply from the resource."_s;
        QTest::newRow("calendar, no error text") << LocalSources::Kind::Calendar << QString() << u"Local Calendar can't be set up."_s;
        QTest::newRow("address book, no error text") << LocalSources::Kind::AddressBook << QString() << u"Local Address Book can't be set up."_s;
    }

    void reportsOtherErrors()
    {
        QFETCH(LocalSources::Kind, kind);
        QFETCH(QString, error);
        QFETCH(QString, expected);
        const QString message = LocalSources::describeFailure(kind, true, error);
        QCOMPARE(message, expected);
        QVERIFY(!message.contains(LocalSources::resourceType(kind)));
    }
};

QTEST_GUILESS_MAIN(LocalSourcesFailureTest)

#include "localsourcesfailuretest.moc"
