/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../../accounts/accountnames.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>
#include <Akonadi/ServerManager>
#include <akonadi/qtest_akonadi.h>

#include <QApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using Akonadi::AgentManager;
using KMail::AccountNames;

class AccountNamesTest : public QObject
{
    Q_OBJECT

    static QString service(const QString &identifier)
    {
        return Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier);
    }

    /** Restarts the resource @p identifier and returns once the new process took over. */
    static bool restart(const QString &identifier)
    {
        const auto owner = [&identifier]() {
            return QDBusConnection::sessionBus().interface()->serviceOwner(service(identifier)).value();
        };
        const QString before = owner();
        AgentManager::self()->instance(identifier).restart();
        return QTest::qWaitFor(
            [&owner, &before]() {
                const QString now = owner();
                return !now.isEmpty() && now != before;
            },
            20000);
    }

private Q_SLOTS:
    void initTestCase()
    {
        AkonadiTest::checkTestIsIsolated();
    }

    void keepsTheNewName_data()
    {
        QTest::addColumn<QString>("type");
        QTest::newRow("name in its settings") << u"akonadi_imap_resource"_s;
        QTest::newRow("names itself") << u"akonadi_google_resource"_s;
    }

    void keepsTheNewName()
    {
        QFETCH(QString, type);
        if (!AgentManager::self()->type(type).isValid()) {
            QSKIP("The resource is not installed.");
        }
        auto create = new Akonadi::AgentInstanceCreateJob(type);
        AKVERIFYEXEC(create);
        const QString identifier = create->instance().identifier();
        QTRY_VERIFY(!AccountNames::name(identifier).isEmpty() && AccountNames::name(identifier) != identifier);
        // A new resource may name itself a second time.
        QTest::qWait(500);
        const QString original = AccountNames::name(identifier);

        QSignalSpy changed(AccountNames::self(), &AccountNames::nameChanged);
        AccountNames::self()->rename(identifier, u"  "_s);
        AccountNames::self()->rename(identifier, original);
        QTest::qWait(200);
        QVERIFY(changed.isEmpty());

        AccountNames::self()->rename(identifier, u" ana@gmail.com "_s);
        QTRY_COMPARE(AccountNames::name(identifier), u"ana@gmail.com"_s);
        QVERIFY(!changed.isEmpty());

        // It survives a new start and new settings, when resources name themselves.
        QVERIFY(restart(identifier));
        QTest::qWait(1000);
        QTRY_COMPARE(AccountNames::name(identifier), u"ana@gmail.com"_s);
        AgentManager::self()->instance(identifier).reconfigure();
        QTest::qWait(500);
        QTRY_COMPARE(AccountNames::name(identifier), u"ana@gmail.com"_s);
    }
};

QTEST_AKONADIMAIN(AccountNamesTest)

#include "accountnamestest.moc"
