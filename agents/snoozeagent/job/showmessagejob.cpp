/*
   SPDX-FileCopyrightText: 2014-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "showmessagejob.h"
#include "snoozeagent_debug.h"
#include "src/opusmcdbus.h"
#include <KLocalizedString>

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>

ShowMessageJob::ShowMessageJob(Akonadi::Item::Id id, QObject *parent)
    : KJob(parent)
    , mId(id)
{
}

ShowMessageJob::~ShowMessageJob() = default;

void ShowMessageJob::start()
{
    if (mId < 0) {
        emitResult();
        return;
    }

    QDBusInterface application(OpusMC::dbusServiceName(qEnvironmentVariable("AKONADI_INSTANCE")),
                               QStringLiteral("/KMail"),
                               QStringLiteral("org.kde.kmail.kmail"),
                               QDBusConnection::sessionBus());
    const QDBusReply<bool> reply = application.call(QStringLiteral("showMail"), mId);
    if (!reply.isValid() || !reply.value()) {
        qCWarning(SNOOZEAGENT_LOG) << "Cannot show the message in the Opus MC profile:" << reply.error().message();
        setError(UserDefinedError);
        setErrorText(i18n("Unable to show the message in Plasma Opus Mail Client."));
    }

    emitResult();
}

#include "moc_showmessagejob.cpp"
