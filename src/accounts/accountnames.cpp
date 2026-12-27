/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accountnames.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>
#include <Akonadi/ServerManager>

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QHash>
#include <QInputDialog>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
/** Where a resource type keeps its name in its own settings. */
struct NameSetting {
    QString interface;
    QString setter;
};

NameSetting nameSetting(const QString &resourceType)
{
    static const QHash<QString, NameSetting> settings{
        {u"akonadi_imap_resource"_s, {u"org.kde.Akonadi.Imap.Settings"_s, u"setName"_s}},
        {u"akonadi_pop3_resource"_s, {u"org.kde.Akonadi.POP3.Settings"_s, u"setName"_s}},
        {u"akonadi_davgroupware_resource"_s, {u"org.kde.Akonadi.davGroupware.Settings"_s, u"setDisplayName"_s}},
        {u"akonadi_ical_resource"_s, {u"org.kde.Akonadi.ICal.Settings"_s, u"setDisplayName"_s}},
    };
    return settings.value(resourceType);
}

/** Returns whether @p instance names itself after its account each time it starts. */
bool namesItself(const Akonadi::AgentInstance &instance)
{
    return instance.type().identifier() == "akonadi_google_resource"_L1;
}

KConfigGroup keptNames()
{
    return KSharedConfig::openConfig()->group(u"AccountNames"_s);
}
} // namespace

AccountNames *AccountNames::self()
{
    static auto instance = new AccountNames(qApp);
    return instance;
}

AccountNames::AccountNames(QObject *parent)
    : QObject(parent)
{
    auto manager = Akonadi::AgentManager::self();
    connect(manager, &Akonadi::AgentManager::instanceNameChanged, this, [this](const Akonadi::AgentInstance &instance) {
        restoreName(instance);
        Q_EMIT nameChanged(instance.identifier());
    });
    connect(manager, &Akonadi::AgentManager::instanceAdded, this, [this](const Akonadi::AgentInstance &instance) {
        restoreName(instance);
        Q_EMIT nameChanged(instance.identifier());
    });
    connect(manager, &Akonadi::AgentManager::instanceRemoved, this, [](const Akonadi::AgentInstance &instance) {
        KConfigGroup names = keptNames();
        if (names.hasKey(instance.identifier())) {
            names.deleteEntry(instance.identifier());
            names.syncNow();
        }
    });
    const Akonadi::AgentInstance::List instances = manager->instances();
    for (const Akonadi::AgentInstance &instance : instances) {
        restoreName(instance);
    }
}

QString AccountNames::name(const QString &identifier)
{
    return Akonadi::AgentManager::self()->instance(identifier).name();
}

void AccountNames::rename(const QString &identifier, const QString &name)
{
    Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(identifier);
    const QString newName = name.trimmed();
    if (!instance.isValid() || newName.isEmpty() || newName == instance.name()) {
        return;
    }
    if (namesItself(instance)) {
        KConfigGroup names = keptNames();
        names.writeEntry(identifier, newName);
        names.syncNow();
    }
    if (const NameSetting setting = nameSetting(instance.type().identifier()); !setting.interface.isEmpty()) {
        const auto call = [&identifier, &setting](const QString &method, const QVariantList &arguments) {
            QDBusMessage message = QDBusMessage::createMethodCall(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier),
                                                                  u"/Settings"_s,
                                                                  setting.interface,
                                                                  method);
            message.setArguments(arguments);
            QDBusConnection::sessionBus().asyncCall(message);
        };
        call(setting.setter, {newName});
        call(u"save"_s, {});
    }
    instance.setName(newName);
    // Mail resources name their top folder after the account the next time they list folders.
    instance.synchronizeCollectionTree();
}

void AccountNames::askAndRename(const QString &identifier, QWidget *parent)
{
    const QString current = name(identifier);
    if (current.isEmpty()) {
        return;
    }
    bool accepted = false;
    const QString newName = QInputDialog::getText(parent,
                                                  i18nc("@title:window", "Rename Account"),
                                                  i18nc("@label:textbox", "New name, used only on this computer:"),
                                                  QLineEdit::Normal,
                                                  current,
                                                  &accepted);
    if (accepted) {
        rename(identifier, newName);
    }
}

void AccountNames::restoreName(const Akonadi::AgentInstance &instance)
{
    const QString kept = keptNames().readEntry(instance.identifier(), QString());
    if (!kept.isEmpty() && kept != instance.name()) {
        Akonadi::AgentInstance(instance).setName(kept);
    }
}
} // namespace KMail

#include "moc_accountnames.cpp"
