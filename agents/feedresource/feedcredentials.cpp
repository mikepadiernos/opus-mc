/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "feedcredentials.h"

#include <KLocalizedString>

#include <QObject>
#include <QPointer>

#include <qt6keychain/keychain.h>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::Feeds::FeedCredentials
{
namespace
{
QString keyFor(const QUrl &address)
{
    return address.toString(QUrl::FullyEncoded);
}
} // namespace

QString keychainService()
{
    return u"opus-mc-feeds"_s;
}

void readPassword(const QUrl &address, QObject *context, std::function<void(const std::optional<QString> &password, const QString &error)> done)
{
    auto job = new QKeychain::ReadPasswordJob(keychainService());
    job->setKey(keyFor(address));
    QObject::connect(job, &QKeychain::Job::finished, context, [guard = QPointer<QObject>(context), done = std::move(done)](QKeychain::Job *finished) {
        if (!guard) {
            return;
        }
        if (finished->error() == QKeychain::NoError) {
            done(static_cast<QKeychain::ReadPasswordJob *>(finished)->textData(), QString());
        } else if (finished->error() == QKeychain::EntryNotFound) {
            done(std::nullopt,
                 i18nc("@info feed password", "The password for this feed is not in the keychain. Set it again with Credentials… in the feed's menu."));
        } else {
            done(std::nullopt,
                 i18nc("@info feed password, %1 is the keychain's reason", "The keychain cannot give the password for this feed: %1", finished->errorString()));
        }
    });
    job->start();
}

void writePassword(const QUrl &address, const QString &password, QObject *context, std::function<void(bool stored, const QString &error)> done)
{
    auto job = new QKeychain::WritePasswordJob(keychainService());
    job->setKey(keyFor(address));
    job->setTextData(password);
    QObject::connect(job, &QKeychain::Job::finished, context, [guard = QPointer<QObject>(context), done = std::move(done)](QKeychain::Job *finished) {
        if (guard) {
            done(finished->error() == QKeychain::NoError, finished->errorString());
        }
    });
    job->start();
}

void removePassword(const QUrl &address)
{
    auto job = new QKeychain::DeletePasswordJob(keychainService());
    job->setKey(keyFor(address));
    job->start();
}
}
