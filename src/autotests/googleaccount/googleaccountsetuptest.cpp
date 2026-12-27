/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../../accounts/googleaccountsetup.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentManager>
#include <Akonadi/ServerManager>
#include <akonadi/qtest_akonadi.h>

#include <KIdentityManagementCore/Identity>
#include <KIdentityManagementCore/IdentityManager>

#include <MailTransport/Transport>
#include <MailTransport/TransportManager>

#include <QApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KIdentityManagementCore::IdentityManager;
using KMail::GoogleAccountSetup;
using MailTransport::Transport;
using MailTransport::TransportManager;
using Service = KMail::GoogleAccountSetup::Service;

class GoogleAccountSetupTest : public QObject
{
    Q_OBJECT

    const QString mAddress = u"ana@gmail.com"_s;

    /** Asks the IMAP resource @p identifier for its setting @p name over D-Bus. */
    static QVariant setting(const QString &identifier, const QString &name)
    {
        const QDBusMessage reply = QDBusConnection::sessionBus().call(
            QDBusMessage::createMethodCall(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier),
                                           u"/Settings"_s,
                                           u"org.kde.Akonadi.Imap.Settings"_s,
                                           name));
        return reply.arguments().value(0);
    }

    /** Adds Gmail for @p address and returns the new resource's identifier. */
    QString addMail(const QString &address)
    {
        GoogleAccountSetup setup(IdentityManager::self());
        QSignalSpy ready(&setup, &GoogleAccountSetup::mailReady);
        QSignalSpy failed(&setup, &GoogleAccountSetup::failed);
        setup.addMail(address);
        const bool finished = QTest::qWaitFor(
            [&ready, &failed]() {
                return !ready.isEmpty() || !failed.isEmpty();
            },
            60000);
        return finished && !ready.isEmpty() ? ready.constFirst().constFirst().toString() : QString();
    }

private Q_SLOTS:
    void initTestCase()
    {
        AkonadiTest::checkTestIsIsolated();
        if (!GoogleAccountSetup::isInstalled(Service::Mail)) {
            QSKIP("KDE's IMAP resource is not installed.");
        }
    }

    void setsUpGmail()
    {
        QVERIFY(GoogleAccountSetup::existingServices(mAddress).isEmpty());
        const QString identifier = addMail(mAddress);
        QVERIFY(!identifier.isEmpty());

        QCOMPARE(setting(identifier, u"imapServer"_s).toString(), u"imap.gmail.com"_s);
        QCOMPARE(setting(identifier, u"imapPort"_s).toInt(), 993);
        QCOMPARE(setting(identifier, u"safety"_s).toString(), u"SSL"_s);
        QCOMPARE(setting(identifier, u"userName"_s).toString(), mAddress);
        QCOMPARE(setting(identifier, u"authentication"_s).toInt(), static_cast<int>(Transport::EnumAuthenticationType::XOAUTH2));
        QCOMPARE(setting(identifier, u"disconnectedModeEnabled"_s).toBool(), true);
        QCOMPARE(setting(identifier, u"useDefaultIdentity"_s).toBool(), false);

        // The resource writes its own name over one given any other way than through its settings.
        const QString name = u"Gmail (%1)"_s.arg(mAddress);
        QCOMPARE(setting(identifier, u"name"_s).toString(), name);
        QTRY_COMPARE(Akonadi::AgentManager::self()->instance(identifier).name(), name);

        const auto &identity = IdentityManager::self()->identityForUoid(static_cast<uint>(setting(identifier, u"accountIdentity"_s).toInt()));
        QCOMPARE(identity.primaryEmailAddress(), mAddress);
        const Transport *transport = TransportManager::self()->transportById(identity.transport().toInt(), false);
        QVERIFY(transport);
        QCOMPARE(transport->host(), u"smtp.gmail.com"_s);
        QCOMPARE(transport->userName(), mAddress);
        QCOMPARE(transport->authenticationType(), Transport::EnumAuthenticationType::XOAUTH2);

        QCOMPARE(GoogleAccountSetup::mailAddress(Akonadi::AgentManager::self()->instance(identifier)), mAddress);

        // Saved, not only set: the address now counts as added, however it is typed.
        QCOMPARE(GoogleAccountSetup::existingServices(u"Ana@Gmail.com"_s), QSet<Service>{Service::Mail});
        QVERIFY(GoogleAccountSetup::existingServices(u"bo@gmail.com"_s).isEmpty());
    }

    void keepsTheTransportAndIdentity()
    {
        const auto transports = TransportManager::self()->transports().size();
        const auto identities = IdentityManager::self()->identities().size();
        QVERIFY(!addMail(mAddress).isEmpty());
        QCOMPARE(TransportManager::self()->transports().size(), transports);
        QCOMPARE(IdentityManager::self()->identities().size(), identities);
    }
};

QTEST_AKONADIMAIN(GoogleAccountSetupTest)

#include "googleaccountsetuptest.moc"
