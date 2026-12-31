/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "localsources.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/ServerManager>

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTimer>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto groupName = "LocalSources"_L1;

QString keyFor(LocalSources::Kind kind)
{
    return kind == LocalSources::Kind::Calendar ? u"Calendar"_s : u"AddressBook"_s;
}

QString settingsInterface(LocalSources::Kind kind)
{
    return kind == LocalSources::Kind::Calendar ? u"org.kde.Akonadi.ICal.Settings"_s : u"org.kde.Akonadi.Contacts.Settings"_s;
}

QDBusMessage settingsCall(LocalSources::Kind kind, const QString &identifier, const QString &method, const QVariantList &arguments = {})
{
    QDBusMessage message = QDBusMessage::createMethodCall(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier),
                                                          u"/Settings"_s,
                                                          settingsInterface(kind),
                                                          method);
    message.setArguments(arguments);
    return message;
}

/** Whether a resource still has the name it was made with, so renaming it loses nothing the user chose. */
bool hasDefaultName(const Akonadi::AgentInstance &instance)
{
    return instance.name().isEmpty() || instance.name() == instance.type().name() || instance.name() == instance.identifier();
}
} // namespace

LocalSources *LocalSources::self()
{
    static LocalSources *instance = new LocalSources(qApp);
    return instance;
}

LocalSources::LocalSources(QObject *parent)
    : QObject(parent)
{
}

QString LocalSources::resourceType(Kind kind)
{
    return kind == Kind::Calendar ? u"akonadi_ical_resource"_s : u"akonadi_contacts_resource"_s;
}

QString LocalSources::defaultName(Kind kind)
{
    return kind == Kind::Calendar ? i18nc("@item account name", "Local Calendar") : i18nc("@item account name", "Local Address Book");
}

QString LocalSources::defaultPath(Kind kind)
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return kind == Kind::Calendar ? base + u"/local-calendar.ics"_s : base + u"/local-address-book"_s;
}

QString LocalSources::identifier(Kind kind)
{
    return KSharedConfig::openConfig()->group(groupName).readEntry(keyFor(kind), QString());
}

bool LocalSources::isLocalSource(const QString &identifier)
{
    return !identifier.isEmpty() && (identifier == LocalSources::identifier(Kind::Calendar) || identifier == LocalSources::identifier(Kind::AddressBook));
}

QString LocalSources::describeFailure(Kind kind, bool backendInstalled, const QString &error)
{
    const bool calendar = kind == Kind::Calendar;
    if (!backendInstalled) {
        return calendar ? i18nc("@info %1 is an Akonadi resource type",
                                "Local Calendar can't be created: the calendar backend (%1) is not installed. It is part of KDE PIM Runtime "
                                "(kdepim-runtime).",
                                resourceType(kind))
                        : i18nc("@info %1 is an Akonadi resource type",
                                "Local Address Book can't be created: the contacts backend (%1) is not installed. It is part of KDE PIM Runtime "
                                "(kdepim-runtime).",
                                resourceType(kind));
    }
    if (error.isEmpty()) {
        return calendar ? i18nc("@info", "Local Calendar can't be set up.") : i18nc("@info", "Local Address Book can't be set up.");
    }
    return calendar ? i18nc("@info %1 is the error message", "Local Calendar can't be set up: %1", error)
                    : i18nc("@info %1 is the error message", "Local Address Book can't be set up: %1", error);
}

void LocalSources::remember(Kind kind, const Akonadi::AgentInstance &instance)
{
    KConfigGroup group = KSharedConfig::openConfig()->group(groupName);
    group.writeEntry(keyFor(kind), instance.identifier());
    group.sync();
}

void LocalSources::ensure(Kind kind)
{
    if (mPending.contains(static_cast<int>(kind))) {
        return;
    }
    Akonadi::AgentManager *manager = Akonadi::AgentManager::self();
    // The one remembered, while it exists.
    const QString known = identifier(kind);
    if (!known.isEmpty()) {
        const Akonadi::AgentInstance instance = manager->instance(known);
        if (instance.isValid()) {
            Q_EMIT ready(kind, known);
            return;
        }
    }
    // An existing resource of the same kind, such as KDE's Personal Contacts.
    const Akonadi::AgentInstance::List instances = manager->instances();
    for (Akonadi::AgentInstance instance : instances) {
        if (instance.type().identifier() == resourceType(kind)) {
            if (hasDefaultName(instance)) {
                instance.setName(defaultName(kind));
            }
            remember(kind, instance);
            Q_EMIT ready(kind, instance.identifier());
            return;
        }
    }
    if (!manager->type(resourceType(kind)).isValid()) {
        Q_EMIT failed(kind, describeFailure(kind, false));
        return;
    }
    mPending.insert(static_cast<int>(kind));
    auto create = new Akonadi::AgentInstanceCreateJob(resourceType(kind), this);
    connect(create, &KJob::result, this, [this, create, kind]() {
        if (create->error()) {
            mPending.remove(static_cast<int>(kind));
            Q_EMIT failed(kind, describeFailure(kind, true, create->errorString()));
            return;
        }
        Akonadi::AgentInstance instance = create->instance();
        instance.setName(defaultName(kind));
        remember(kind, instance);
        configure(kind, instance.identifier(), 0);
    });
    create->start();
}

void LocalSources::configure(Kind kind, const QString &identifier, int attempt)
{
    const QString path = defaultPath(kind);
    QDir().mkpath(kind == Kind::Calendar ? QFileInfo(path).absolutePath() : path);
    const QDBusMessage first = kind == Kind::Calendar ? settingsCall(kind, identifier, u"setDisplayName"_s, {defaultName(kind)})
                                                      : settingsCall(kind, identifier, u"setIsConfigured"_s, {true});
    auto watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(first), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, kind, identifier, path, attempt](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        if (call->isError()) {
            // A new resource may still be starting.
            if (attempt < 20) {
                QTimer::singleShot(500, this, [this, kind, identifier, attempt]() {
                    configure(kind, identifier, attempt + 1);
                });
                return;
            }
            mPending.remove(static_cast<int>(kind));
            Q_EMIT failed(kind, describeFailure(kind, true, call->error().message()));
            return;
        }
        // Calls arrive in order; save comes after the path.
        QDBusConnection::sessionBus().asyncCall(settingsCall(kind, identifier, u"setPath"_s, {path}));
        auto saved = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(settingsCall(kind, identifier, u"save"_s)), this);
        connect(saved, &QDBusPendingCallWatcher::finished, this, [this, kind, identifier](QDBusPendingCallWatcher *saveCall) {
            saveCall->deleteLater();
            mPending.remove(static_cast<int>(kind));
            if (saveCall->isError()) {
                Q_EMIT failed(kind, describeFailure(kind, true, saveCall->error().message()));
                return;
            }
            Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(identifier);
            instance.reconfigure();
            instance.synchronize();
            Q_EMIT ready(kind, identifier);
        });
    });
}
} // namespace KMail

#include "moc_localsources.cpp"
