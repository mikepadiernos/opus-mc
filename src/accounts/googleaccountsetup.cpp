/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "googleaccountsetup.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>
#include <Akonadi/ServerManager>

#include <KConfig>
#include <KConfigGroup>
#include <KIdentityManagementCore/Identity>
#include <KIdentityManagementCore/IdentityManager>
#include <KLocalizedString>

#include <MailTransport/Transport>
#include <MailTransport/TransportManager>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QRegularExpression>
#include <QTimer>

#include <initializer_list>
#include <utility>

using namespace Qt::Literals::StringLiterals;
using MailTransport::Transport;
using MailTransport::TransportManager;

namespace KMail
{
namespace
{
constexpr auto imapServer = "imap.gmail.com"_L1;
constexpr auto smtpServer = "smtp.gmail.com"_L1;
constexpr int imapPort = 993;
constexpr int smtpPort = 465;
/** How often, every half second, settings are sent to a resource that may still be starting. */
constexpr int configureAttempts = 20;

/** Returns a call to the settings of the IMAP resource @p identifier. */
QDBusMessage imapSettingsCall(const QString &identifier, const QString &method, const QVariantList &arguments = {})
{
    QDBusMessage message = QDBusMessage::createMethodCall(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier),
                                                          u"/Settings"_s,
                                                          u"org.kde.Akonadi.Imap.Settings"_s,
                                                          method);
    message.setArguments(arguments);
    return message;
}

bool sameAddress(const QString &left, const QString &right)
{
    return left.compare(right, Qt::CaseInsensitive) == 0;
}
}

GoogleAccountSetup::GoogleAccountSetup(KIdentityManagementCore::IdentityManager *identities, QObject *parent)
    : QObject(parent)
    , mIdentities(identities)
{
}

QString GoogleAccountSetup::normalizedAddress(const QString &text)
{
    QString address = text.trimmed();
    if (!address.isEmpty() && !address.contains(u'@')) {
        // The IMAP resource finds its saved sign-in by the full address Google reports.
        address += "@gmail.com"_L1;
    }
    static const QRegularExpression pattern(u"^[^\\s@<>\",;]+@[^\\s@<>\",;.]+(\\.[^\\s@<>\",;.]+)+$"_s);
    return pattern.match(address).hasMatch() ? address : QString();
}

QString GoogleAccountSetup::resourceType(Service service)
{
    return service == Service::Mail ? u"akonadi_imap_resource"_s : u"akonadi_google_resource"_s;
}

bool GoogleAccountSetup::isInstalled(Service service)
{
    return Akonadi::AgentManager::self()->type(resourceType(service)).isValid();
}

QString GoogleAccountSetup::mailAddress(const Akonadi::AgentInstance &instance)
{
    if (instance.type().identifier() != resourceType(Service::Mail)) {
        return {};
    }
    const KConfig settings(Akonadi::ServerManager::addNamespace(instance.identifier()) + u"rc"_s, KConfig::SimpleConfig);
    const KConfigGroup network(&settings, u"network"_s);
    return network.readEntry("ImapServer", QString()) == imapServer ? network.readEntry("UserName", QString()) : QString();
}

QSet<GoogleAccountSetup::Service> GoogleAccountSetup::existingServices(const QString &address)
{
    QSet<Service> existing;
    const Akonadi::AgentInstance::List instances = Akonadi::AgentManager::self()->instances();
    for (const Akonadi::AgentInstance &instance : instances) {
        if (sameAddress(mailAddress(instance), address)) {
            existing.insert(Service::Mail);
        } else if (instance.type().identifier() == resourceType(Service::Groupware)) {
            const KConfig settings(Akonadi::ServerManager::addNamespace(instance.identifier()) + u"rc"_s, KConfig::SimpleConfig);
            if (sameAddress(KConfigGroup(&settings, u"General"_s).readEntry("Account", QString()), address)) {
                existing.insert(Service::Groupware);
            }
        }
    }
    return existing;
}

void GoogleAccountSetup::addMail(const QString &address)
{
    auto create = new Akonadi::AgentInstanceCreateJob(resourceType(Service::Mail), this);
    connect(create, &KJob::result, this, [this, create, address]() {
        if (create->error()) {
            Q_EMIT failed(Service::Mail, create->errorString());
            return;
        }
        configureMail(create->instance().identifier(), address, ensureIdentity(address, ensureTransport(address)), 0);
    });
    create->start();
}

void GoogleAccountSetup::addGroupware(const QString &address)
{
    auto create = new Akonadi::AgentInstanceCreateJob(resourceType(Service::Groupware), this);
    connect(create, &KJob::result, this, [this, create, address]() {
        if (create->error()) {
            Q_EMIT failed(Service::Groupware, create->errorString());
            return;
        }
        Akonadi::AgentInstance instance = create->instance();
        instance.setName(i18nc("@item account name, %1 is the address", "Google (%1)", address));
        Q_EMIT groupwareCreated(instance.identifier());
    });
    create->start();
}

int GoogleAccountSetup::ensureTransport(const QString &address)
{
    TransportManager *manager = TransportManager::self();
    const QList<Transport *> transports = manager->transports();
    for (const Transport *transport : transports) {
        if (transport->host() == smtpServer && sameAddress(transport->userName(), address)) {
            return transport->id();
        }
    }
    Transport *transport = manager->createTransport();
    transport->setName(i18nc("@item outgoing account name, %1 is the address", "Gmail (%1)", address));
    transport->setHost(smtpServer);
    transport->setPort(smtpPort);
    transport->setEncryption(Transport::EnumEncryption::SSL);
    transport->setRequiresAuthentication(true);
    transport->setAuthenticationType(Transport::EnumAuthenticationType::XOAUTH2);
    transport->setUserName(address);
    transport->setStorePassword(true);
    transport->save();
    manager->addTransport(transport);
    return transport->id();
}

uint GoogleAccountSetup::ensureIdentity(const QString &address, int transport)
{
    // Changed on the manager's working copy, then committed.
    for (auto identity = mIdentities->modifyBegin(); identity != mIdentities->modifyEnd(); ++identity) {
        if (sameAddress(identity->primaryEmailAddress(), address)) {
            if (identity->transport().isEmpty()) {
                identity->setTransport(QString::number(transport));
                mIdentities->commit();
            }
            return identity->uoid();
        }
    }
    const QString fullName = mIdentities->defaultIdentity().fullName();
    KIdentityManagementCore::Identity &identity = mIdentities->newFromScratch(mIdentities->makeUnique(address));
    identity.setFullName(fullName);
    identity.setPrimaryEmailAddress(address);
    identity.setTransport(QString::number(transport));
    const uint uoid = identity.uoid();
    mIdentities->commit();
    return uoid;
}

void GoogleAccountSetup::configureMail(const QString &identifier, const QString &address, uint identity, int attempt)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    auto started = new QDBusPendingCallWatcher(bus.asyncCall(imapSettingsCall(identifier, u"setImapServer"_s, {QString(imapServer)})), this);
    connect(started, &QDBusPendingCallWatcher::finished, this, [this, bus, identifier, address, identity, attempt](QDBusPendingCallWatcher *call) mutable {
        call->deleteLater();
        if (call->isError()) {
            if (attempt < configureAttempts) {
                QTimer::singleShot(500, this, [this, identifier, address, identity, attempt]() {
                    configureMail(identifier, address, identity, attempt + 1);
                });
                return;
            }
            Q_EMIT failed(Service::Mail, call->error().message());
            return;
        }
        // Calls arrive in order; save comes after every setting.
        const std::initializer_list<std::pair<QString, QVariant>> settings{
            // The resource takes its name from its settings, over any other it was given.
            {u"setName"_s, i18nc("@item account name, %1 is the address", "Gmail (%1)", address)},
            {u"setImapPort"_s, imapPort},
            {u"setSafety"_s, u"SSL"_s},
            {u"setUserName"_s, address},
            {u"setAuthentication"_s, static_cast<int>(Transport::EnumAuthenticationType::XOAUTH2)},
            // Every message is downloaded in full, for reading offline.
            {u"setDisconnectedModeEnabled"_s, true},
            {u"setUseDefaultIdentity"_s, false},
            {u"setAccountIdentity"_s, static_cast<int>(identity)},
        };
        for (const auto &[method, value] : settings) {
            bus.asyncCall(imapSettingsCall(identifier, method, {value}));
        }
        auto saved = new QDBusPendingCallWatcher(bus.asyncCall(imapSettingsCall(identifier, u"save"_s)), this);
        connect(saved, &QDBusPendingCallWatcher::finished, this, [this, identifier](QDBusPendingCallWatcher *saveCall) {
            saveCall->deleteLater();
            if (saveCall->isError()) {
                Q_EMIT failed(Service::Mail, saveCall->error().message());
                return;
            }
            // Connects with the saved sign-in.
            Akonadi::AgentManager::self()->instance(identifier).reconfigure();
            Q_EMIT mailReady(identifier);
        });
    });
}
} // namespace KMail

#include "moc_googleaccountsetup.cpp"
