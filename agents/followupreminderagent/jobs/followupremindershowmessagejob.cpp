/*
   SPDX-FileCopyrightText: 2014-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "followupremindershowmessagejob.h"
#include "followupreminderagent_debug.h"
#include "src/opusmcdbus.h"
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
using namespace Qt::Literals::StringLiterals;

FollowUpReminderShowMessageJob::FollowUpReminderShowMessageJob(Akonadi::Item::Id id, QObject *parent)
    : QObject(parent)
    , mId(id)
{
}

FollowUpReminderShowMessageJob::~FollowUpReminderShowMessageJob() = default;

void FollowUpReminderShowMessageJob::start()
{
    if (mId < 0) {
        qCWarning(FOLLOWUPREMINDERAGENT_LOG) << " value < 0";
        deleteLater();
        return;
    }
    QDBusInterface application(OpusMC::dbusServiceName(qEnvironmentVariable("AKONADI_INSTANCE")),
                               u"/KMail"_s,
                               u"org.kde.kmail.kmail"_s,
                               QDBusConnection::sessionBus());
    const QDBusReply<bool> reply = application.call(u"showMail"_s, mId);
    if (!reply.isValid() || !reply.value()) {
        qCWarning(FOLLOWUPREMINDERAGENT_LOG) << "Cannot show the message in the Opus MC profile:" << reply.error().message();
    }
    deleteLater();
}

#include "moc_followupremindershowmessagejob.cpp"
