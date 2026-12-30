/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accountsync.h"

#include <KConfigGroup>
#include <KLocalizedString>

#include <QCollator>
#include <QLocale>
#include <QRegularExpression>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
AccountSyncTracker::AccountSyncTracker(KSharedConfig::Ptr config, QObject *parent)
    : QObject(parent)
    , mConfig(std::move(config))
{
}

AccountSyncTracker::~AccountSyncTracker() = default;

AccountSyncTracker::Account &AccountSyncTracker::entry(const QString &identifier, const QString &name)
{
    auto it = mAccounts.find(identifier);
    if (it == mAccounts.end()) {
        Account account;
        account.identifier = identifier;
        account.lastSynced = lastSynced(identifier);
        it = mAccounts.insert(identifier, account);
    }
    if (!name.isEmpty()) {
        it->name = name;
    }
    return *it;
}

void AccountSyncTracker::update(const QString &identifier,
                                const QString &name,
                                Status status,
                                const QString &message,
                                int progress,
                                bool online,
                                const QDateTime &now)
{
    Account &account = entry(identifier, name);
    const Status previous = account.status;
    account.status = status;
    account.message = message;
    account.progress = status == Status::Running ? progress : -1;
    if (status == Status::Running && previous != Status::Running) {
        mFailedSinceStart.insert(identifier, false);
    }
    if (status == Status::Broken) {
        mFailedSinceStart.insert(identifier, true);
        if (isSignInFailure(message)) {
            account.signInNeeded = true;
            account.signInMessage = message;
        }
    } else if (previous == Status::Running && status == Status::Idle && online && !mFailedSinceStart.value(identifier)) {
        account.lastSynced = now.toUTC();
        account.signInNeeded = false;
        account.signInMessage.clear();
        saveLastSynced(identifier, account.lastSynced);
    }
    Q_EMIT changed(identifier);
}

void AccountSyncTracker::reportError(const QString &identifier, const QString &name, const QString &message)
{
    Account &account = entry(identifier, name);
    mFailedSinceStart.insert(identifier, true);
    if (isSignInFailure(message)) {
        account.signInNeeded = true;
        account.signInMessage = message;
    }
    Q_EMIT changed(identifier);
}

void AccountSyncTracker::remove(const QString &identifier)
{
    mAccounts.remove(identifier);
    mFailedSinceStart.remove(identifier);
    if (mConfig) {
        KConfigGroup group(mConfig, QLatin1StringView(configGroupName));
        if (group.hasKey(identifier)) {
            group.deleteEntry(identifier);
            group.sync();
        }
    }
    Q_EMIT changed(identifier);
}

bool AccountSyncTracker::contains(const QString &identifier) const
{
    return mAccounts.contains(identifier);
}

AccountSyncTracker::Account AccountSyncTracker::account(const QString &identifier) const
{
    if (const auto it = mAccounts.constFind(identifier); it != mAccounts.cend()) {
        return *it;
    }
    Account account;
    account.identifier = identifier;
    account.lastSynced = lastSynced(identifier);
    return account;
}

QList<AccountSyncTracker::Account> AccountSyncTracker::accounts() const
{
    QList<Account> list = mAccounts.values();
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(list.begin(), list.end(), [&collator](const Account &a, const Account &b) {
        const int order = collator.compare(a.name, b.name);
        return order != 0 ? order < 0 : a.identifier < b.identifier;
    });
    return list;
}

QList<AccountSyncTracker::Account> AccountSyncTracker::syncingAccounts() const
{
    QList<Account> list = accounts();
    list.removeIf([](const Account &account) {
        return !account.syncing();
    });
    return list;
}

QList<AccountSyncTracker::Account> AccountSyncTracker::signInAccounts() const
{
    QList<Account> list = accounts();
    list.removeIf([](const Account &account) {
        return !account.signInNeeded;
    });
    return list;
}

QDateTime AccountSyncTracker::lastSynced(const QString &identifier) const
{
    if (const auto it = mAccounts.constFind(identifier); it != mAccounts.cend()) {
        return it->lastSynced;
    }
    if (!mConfig) {
        return {};
    }
    const KConfigGroup group(mConfig, QLatin1StringView(configGroupName));
    return QDateTime::fromString(group.readEntry(identifier, QString()), Qt::ISODateWithMs);
}

void AccountSyncTracker::saveLastSynced(const QString &identifier, const QDateTime &when)
{
    if (!mConfig) {
        return;
    }
    KConfigGroup group(mConfig, QLatin1StringView(configGroupName));
    group.writeEntry(identifier, when.toUTC().toString(Qt::ISODateWithMs));
    group.sync();
}

QString AccountSyncTracker::lastSyncedDetails(const QDateTime &now) const
{
    QStringList lines;
    const QList<Account> list = accounts();
    for (const Account &account : list) {
        if (account.lastSynced.isValid()) {
            lines.append(i18nc("@info:tooltip %1 is an account name, %2 when it last synced, such as: Last synced 10:42",
                               "%1: %2",
                               account.name,
                               lastSyncedText(account.lastSynced, now)));
        }
    }
    return lines.join(u'\n');
}

bool AccountSyncTracker::isSignInFailure(const QString &message)
{
    // The words IMAP, POP3, SMTP, DAV, EWS, Google, and Nextcloud resources and
    // their servers use when a password or authorization is refused.
    static const QRegularExpression pattern(
        uR"(authenticat|password|credential|unauthori[sz]ed|authori[sz]ation\s*failed|)"
        uR"(log(?:ged)?[\s-]?in\s+(?:failed|refused|rejected|incorrect)|sign(?:ed)?[\s-]?in\b|logged\s+out|)"
        uR"(access\s+token|refresh\s+token|invalid_grant|token\s+(?:has\s+)?expired|\b401\b)"_s,
        QRegularExpression::CaseInsensitiveOption);
    return !message.isEmpty() && pattern.match(message).hasMatch();
}

QString AccountSyncTracker::syncedWhenText(const QDateTime &when, const QDateTime &now)
{
    if (!when.isValid()) {
        return {};
    }
    const QDateTime local = when.toLocalTime();
    const QDate today = now.toLocalTime().date();
    const QLocale locale;
    const QString time = locale.toString(local.time(), QLocale::ShortFormat);
    if (local.date() == today) {
        return time;
    }
    if (local.date() == today.addDays(-1)) {
        return i18nc("@item when an account last synced, %1 is a time", "Yesterday at %1", time);
    }
    return locale.toString(local.date(), QLocale::ShortFormat);
}

QString AccountSyncTracker::lastSyncedText(const QDateTime &when, const QDateTime &now)
{
    if (!when.isValid()) {
        return {};
    }
    const QDateTime local = when.toLocalTime();
    const QDate today = now.toLocalTime().date();
    const QLocale locale;
    const QString time = locale.toString(local.time(), QLocale::ShortFormat);
    if (local.date() == today) {
        return i18nc("@info %1 is a time", "Last synced %1", time);
    }
    if (local.date() == today.addDays(-1)) {
        return i18nc("@info %1 is a time", "Last synced yesterday at %1", time);
    }
    return i18nc("@info %1 is a date", "Last synced %1", locale.toString(local.date(), QLocale::ShortFormat));
}

QString AccountSyncTracker::progressText(const Account &account)
{
    if (account.progress < 0) {
        return account.message;
    }
    const QString percent = i18nc("@info how far a sync is, %1 is a percentage", "%1%", account.progress);
    if (account.message.isEmpty()) {
        return percent;
    }
    return i18nc("@info %1 is how far a sync is, such as 45%, %2 what the account is doing", "%1, %2", percent, account.message);
}
} // namespace KMail

#include "moc_accountsync.cpp"
