/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mailservicemessage.h"

#include <KMime/Message>
#include <KMime/Util>

#include <memory>

using namespace Qt::Literals::StringLiterals;

void KMail::MailServiceMessage::setFields(KMime::Message &message,
                                          const QString &from,
                                          const QString &to,
                                          const QString &cc,
                                          const QString &bcc,
                                          const QString &subject,
                                          const QString &body)
{
    if (!from.isEmpty()) {
        message.from()->fromUnicodeString(from);
    }
    if (!to.isEmpty()) {
        message.to()->fromUnicodeString(to);
    }
    if (!cc.isEmpty()) {
        message.cc()->fromUnicodeString(cc);
    }
    if (!bcc.isEmpty()) {
        message.bcc()->fromUnicodeString(bcc);
    }
    if (!subject.isEmpty()) {
        message.subject()->fromUnicodeString(subject);
    }
    if (!body.isEmpty()) {
        message.setBody(body.toUtf8());
    }
}

void KMail::MailServiceMessage::addAttachment(KMime::Message &message, const QByteArray &data, const QString &fileName)
{
    if (data.isEmpty()) {
        return;
    }

    // A part appended to a single-part message is not an attachment of it, so
    // move the text body into its own part under a multipart/mixed message.
    auto text = std::make_unique<KMime::Content>();
    auto textType = text->contentType();
    textType->setMimeType("text/plain"_ba);
    textType->setCharset("utf-8"_ba);
    text->contentTransferEncoding()->setEncoding(KMime::Headers::CEquPr);
    text->setBody(message.body());

    auto attachment = std::make_unique<KMime::Content>();
    auto attachmentType = attachment->contentType();
    attachmentType->setMimeType("application/octet-stream"_ba);
    auto disposition = attachment->contentDisposition();
    disposition->setDisposition(KMime::Headers::CDattachment);
    if (!fileName.isEmpty()) {
        attachmentType->setName(fileName);
        disposition->setFilename(fileName);
    }
    attachment->contentTransferEncoding()->setEncoding(KMime::Headers::CEbase64);
    attachment->setBody(data);

    message.setBody({});
    message.removeHeader<KMime::Headers::ContentTransferEncoding>();
    message.removeHeader<KMime::Headers::ContentType>();
    auto messageType = message.contentType();
    messageType->setMimeType("multipart/mixed"_ba);
    messageType->setBoundary(KMime::multiPartBoundary());
    message.appendContent(std::move(text));
    message.appendContent(std::move(attachment));
}
