/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QString>

namespace KMime
{
class Message;
}

/**
 * Builds the message the /MailTransportService D-Bus sendMessage() calls
 * send. The caller sets up the identity headers first.
 */
namespace KMail::MailServiceMessage
{
/** Sets the addresses, subject, and body that are not empty on @p message. */
void setFields(KMime::Message &message,
               const QString &from,
               const QString &to,
               const QString &cc,
               const QString &bcc,
               const QString &subject,
               const QString &body);

/**
 * Adds @p data to @p message as an application/octet-stream attachment named
 * @p fileName, when one is given. The message becomes multipart/mixed, with
 * its text body as the first part. Does nothing when @p data is empty.
 */
void addAttachment(KMime::Message &message, const QByteArray &data, const QString &fileName = {});
}
