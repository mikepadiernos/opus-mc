/*
 *
 *  This file is part of KMail, the KDE mail client.
 *  SPDX-FileCopyrightText: 2003 Zack Rusin <zack@kde.org>
 *
 *  SPDX-License-Identifier: GPL-2.0-only
 */

#include "mailserviceimpl.h"
#include "editor/composer.h"
#include "kmkernel.h"
#include "mailservicemessage.h"
#include <serviceadaptor.h>

// kdepim includes
#include <MessageComposer/MessageHelper>

#include <QUrl>

#include <QDBusConnection>

using namespace KMail;

using namespace Qt::Literals::StringLiterals;

MailServiceImpl::MailServiceImpl(QObject *parent)
    : QObject(parent)
{
    new ServiceAdaptor(this);
    QDBusConnection::sessionBus().registerObject(u"/MailTransportService"_s, this);
}

bool MailServiceImpl::sendMessage(const QString &from,
                                  const QString &to,
                                  const QString &cc,
                                  const QString &bcc,
                                  const QString &subject,
                                  const QString &body,
                                  const QStringList &attachments)
{
    if (to.isEmpty() && cc.isEmpty() && bcc.isEmpty()) {
        return false;
    }

    std::shared_ptr<KMime::Message> msg(new KMime::Message);
    MessageHelper::initHeader(msg, KMKernel::self()->identityManager());

    // Already defined in MessageHelper::initHeader
    msg->contentType(KMime::CreatePolicy::DontCreate)->setCharset("utf-8"_ba);

    MailServiceMessage::setFields(*msg, from, to, cc, bcc, subject, body);

    KMail::Composer *cWin = KMail::makeComposer(msg);

    QList<QUrl> attachUrls;
    const int nbAttachments = attachments.count();
    attachUrls.reserve(nbAttachments);
    for (int i = 0; i < nbAttachments; ++i) {
        attachUrls += QUrl::fromLocalFile(attachments[i]);
    }

    cWin->addAttachmentsAndSend(attachUrls, QString(), 1); // send now
    return true;
}

bool MailServiceImpl::sendMessage(const QString &from,
                                  const QString &to,
                                  const QString &cc,
                                  const QString &bcc,
                                  const QString &subject,
                                  const QString &body,
                                  const QByteArray &attachment)
{
    if (to.isEmpty() && cc.isEmpty() && bcc.isEmpty()) {
        return false;
    }

    std::shared_ptr<KMime::Message> msg(new KMime::Message);
    MessageHelper::initHeader(msg, KMKernel::self()->identityManager());
    // Already defined in MessageHelper::initHeader
    msg->contentType(KMime::CreatePolicy::DontCreate)->setCharset("utf-8"_ba);

    MailServiceMessage::setFields(*msg, from, to, cc, bcc, subject, body);
    // The D-Bus method passes no file name for the attachment.
    MailServiceMessage::addAttachment(*msg, attachment);

    KMail::Composer *cWin = KMail::makeComposer(msg, false, false);
    cWin->slotSendNow();
    return true;
}

#include "moc_mailserviceimpl.cpp"
