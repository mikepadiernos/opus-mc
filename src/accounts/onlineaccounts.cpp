/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "onlineaccounts.h"

#include <KLocalizedString>

#include <QObject>

#ifdef OPUS_MC_WITH_ONLINE_ACCOUNTS
#include <Accounts/Account>
#include <Accounts/Manager>
#include <KAccounts/Core>
#include <KAccounts/GetCredentialsJob>
#endif

using namespace Qt::Literals::StringLiterals;

namespace KMail::OnlineAccounts
{
QString Entry::displayName() const
{
    const QString product = provider == "owncloud"_L1 ? u"ownCloud"_s : u"Nextcloud"_s;
    return user.isEmpty()
        ? i18nc("@item an Online Accounts entry, %1 is the server and %2 Nextcloud or ownCloud", "%1 (%2)", server.host(), product)
        : i18nc("@item an Online Accounts entry, %1 is the user, %2 the server, and %3 Nextcloud or ownCloud", "%1 on %2 (%3)", user, server.host(), product);
}

bool isAvailable()
{
#ifdef OPUS_MC_WITH_ONLINE_ACCOUNTS
    return true;
#else
    return false;
#endif
}

std::optional<Entry> entryFrom(quint32 id, const QString &provider, const QString &displayName, const QString &server)
{
    const QString name = provider.toLower();
    if (name != "nextcloud"_L1 && name != "owncloud"_L1) {
        return std::nullopt;
    }
    const QUrl address = NextcloudSignIn::normalizedServer(server);
    // The password is only ever sent over https, or to this computer.
    if (!address.isValid() || !NextcloudSignIn::isSecure(address)) {
        return std::nullopt;
    }
    return Entry{id, name, address, displayName.trimmed()};
}

QList<Entry> nextcloudEntries()
{
    QList<Entry> entries;
#ifdef OPUS_MC_WITH_ONLINE_ACCOUNTS
    Accounts::Manager *manager = KAccounts::accountsManager();
    if (!manager) {
        return entries;
    }
    const Accounts::AccountIdList ids = manager->accountList();
    for (const Accounts::AccountId id : ids) {
        Accounts::Account *account = manager->account(id);
        if (!account || !account->enabled()) {
            continue;
        }
        if (const auto entry = entryFrom(id, account->providerName(), account->displayName(), account->valueAsString(u"server"_s))) {
            entries.append(*entry);
        }
    }
#endif
    return entries;
}

void credentials(const Entry &entry, QObject *context, std::function<void(const QString &error, const NextcloudSignIn::Credentials &credentials)> done)
{
#ifdef OPUS_MC_WITH_ONLINE_ACCOUNTS
    auto job = new KAccounts::GetCredentialsJob(entry.id, context);
    QObject::connect(job, &KJob::result, context, [job, entry, done = std::move(done)]() {
        if (job->error()) {
            done(i18nc("@info %1 is the error message", "Online Accounts did not give the account's sign-in: %1", job->errorString()), {});
            return;
        }
        const QVariantMap data = job->credentialsData();
        NextcloudSignIn::Credentials credentials{entry.server, data.value(u"UserName"_s).toString(), data.value(u"Secret"_s).toString()};
        if (credentials.user.isEmpty()) {
            credentials.user = entry.user;
        }
        if (credentials.user.isEmpty() || credentials.appPassword.isEmpty()) {
            done(i18nc("@info", "Online Accounts has no password for this account. Sign in to it again in System Settings, Online Accounts."), {});
            return;
        }
        done(QString(), credentials);
    });
    job->start();
#else
    Q_UNUSED(entry)
    Q_UNUSED(context)
    done(i18nc("@info", "This version of Opus MC was built without KDE Online Accounts."), {});
#endif
}
} // namespace KMail::OnlineAccounts
