/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../../accounts/localsources.h"

#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/ServerManager>
#include <akonadi/qtest_akonadi.h>

#include <KConfigGroup>
#include <KSharedConfig>

#include <QApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::LocalSources;

class LocalSourcesTest : public QObject
{
    Q_OBJECT

    static int instancesOf(const QString &type)
    {
        int count = 0;
        const Akonadi::AgentInstance::List instances = Akonadi::AgentManager::self()->instances();
        for (const Akonadi::AgentInstance &instance : instances) {
            count += instance.type().identifier() == type ? 1 : 0;
        }
        return count;
    }

    /** Asks @p kind's source for its settings value @p name over D-Bus. */
    static QString setting(LocalSources::Kind kind, const QString &identifier, const QString &name)
    {
        const QString interface = kind == LocalSources::Kind::Calendar ? u"org.kde.Akonadi.ICal.Settings"_s : u"org.kde.Akonadi.Contacts.Settings"_s;
        QDBusMessage message = QDBusMessage::createMethodCall(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier),
                                                              u"/Settings"_s,
                                                              interface,
                                                              name);
        const QDBusReply<QString> reply = QDBusConnection::sessionBus().call(message);
        return reply.isValid() ? reply.value() : QString();
    }

    static QString waitForReady(QSignalSpy &ready, int count)
    {
        if (!QTest::qWaitFor(
                [&ready, count] {
                    return ready.count() >= count;
                },
                60000)) {
            return {};
        }
        return ready.at(count - 1).at(1).toString();
    }

private Q_SLOTS:
    void initTestCase()
    {
        AkonadiTest::checkTestIsIsolated();
        for (const LocalSources::Kind kind : {LocalSources::Kind::Calendar, LocalSources::Kind::AddressBook}) {
            if (!Akonadi::AgentManager::self()->type(LocalSources::resourceType(kind)).isValid()) {
                QSKIP("KDE's iCalendar and contacts resources are not installed.");
            }
        }
    }

    void makesTheLocalCalendarOnce()
    {
        QSignalSpy ready(LocalSources::self(), &LocalSources::ready);
        QSignalSpy failed(LocalSources::self(), &LocalSources::failed);
        LocalSources::self()->ensure(LocalSources::Kind::Calendar);
        // Asking again while it is being made does not make a second one.
        LocalSources::self()->ensure(LocalSources::Kind::Calendar);
        const QString identifier = waitForReady(ready, 1);
        QVERIFY2(!identifier.isEmpty(), failed.isEmpty() ? "no answer" : qPrintable(failed.constFirst().at(1).toString()));
        QCOMPARE(ready.constFirst().at(0).value<LocalSources::Kind>(), LocalSources::Kind::Calendar);
        const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(identifier);
        QCOMPARE(instance.name(), u"Local Calendar"_s);
        QCOMPARE(LocalSources::identifier(LocalSources::Kind::Calendar), identifier);
        QVERIFY(LocalSources::isLocalSource(identifier));
        QTRY_COMPARE_WITH_TIMEOUT(setting(LocalSources::Kind::Calendar, identifier, u"path"_s), LocalSources::defaultPath(LocalSources::Kind::Calendar), 30000);

        // Later, the one remembered.
        LocalSources::self()->ensure(LocalSources::Kind::Calendar);
        QCOMPARE(waitForReady(ready, 2), identifier);
        QCOMPARE(instancesOf(LocalSources::resourceType(LocalSources::Kind::Calendar)), 1);
        QCOMPARE(ready.size(), 2);
    }

    void adoptsAnExistingAddressBook()
    {
        // As KDE's Personal Contacts would be, with the name it was made with.
        auto create = new Akonadi::AgentInstanceCreateJob(LocalSources::resourceType(LocalSources::Kind::AddressBook), this);
        QVERIFY(create->exec());
        const QString existing = create->instance().identifier();

        QSignalSpy ready(LocalSources::self(), &LocalSources::ready);
        LocalSources::self()->ensure(LocalSources::Kind::AddressBook);
        QCOMPARE(waitForReady(ready, 1), existing);
        QCOMPARE(instancesOf(LocalSources::resourceType(LocalSources::Kind::AddressBook)), 1);
        QTRY_COMPARE_WITH_TIMEOUT(Akonadi::AgentManager::self()->instance(existing).name(), u"Local Address Book"_s, 10000);
        QVERIFY(LocalSources::isLocalSource(existing));
    }

    void keepsANameTheUserChose()
    {
        const QString calendar = LocalSources::identifier(LocalSources::Kind::Calendar);
        Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(calendar);
        instance.setName(u"Family"_s);
        QTRY_COMPARE_WITH_TIMEOUT(Akonadi::AgentManager::self()->instance(calendar).name(), u"Family"_s, 10000);
        // Forgotten, as in a profile from before local sources: the existing calendar is adopted as it is.
        KConfigGroup group = KSharedConfig::openConfig()->group(u"LocalSources"_s);
        group.deleteEntry("Calendar");
        group.sync();
        QVERIFY(!LocalSources::isLocalSource(calendar));

        QSignalSpy ready(LocalSources::self(), &LocalSources::ready);
        LocalSources::self()->ensure(LocalSources::Kind::Calendar);
        QCOMPARE(waitForReady(ready, 1), calendar);
        QCOMPARE(Akonadi::AgentManager::self()->instance(calendar).name(), u"Family"_s);
        QCOMPARE(instancesOf(LocalSources::resourceType(LocalSources::Kind::Calendar)), 1);
    }
};

QTEST_AKONADIMAIN(LocalSourcesTest)

#include "localsourcestest.moc"
