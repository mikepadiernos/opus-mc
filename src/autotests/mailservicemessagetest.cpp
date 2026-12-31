/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../mailservicemessage.h"

#include <KMime/Message>

#include <QTest>

using namespace Qt::Literals::StringLiterals;

namespace
{
// What MessageHelper::initHeader() and MailServiceImpl leave before the fields are set.
std::unique_ptr<KMime::Message> newMessage()
{
    auto message = std::make_unique<KMime::Message>();
    message->contentType()->setMimeType("text/plain"_ba);
    message->contentType()->setCharset("utf-8"_ba);
    KMail::MailServiceMessage::setFields(*message, u"Ann <ann@example.com>"_s, u"bob@example.com"_s, {}, {}, u"Report"_s, u"See the report. Grüße"_s);
    return message;
}

// The message as the composer receives it: serialized and parsed again.
std::unique_ptr<KMime::Message> reparsed(KMime::Message &message)
{
    message.assemble();
    auto copy = std::make_unique<KMime::Message>();
    copy->setContent(message.encodedContent());
    copy->parse();
    return copy;
}
} // namespace

class MailServiceMessageTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void setsFields()
    {
        auto message = newMessage();
        QCOMPARE(message->from()->asUnicodeString(), u"Ann <ann@example.com>"_s);
        QCOMPARE(message->to()->asUnicodeString(), u"bob@example.com"_s);
        QVERIFY(!message->cc(KMime::CreatePolicy::DontCreate));
        QVERIFY(!message->bcc(KMime::CreatePolicy::DontCreate));
        QCOMPARE(message->subject()->asUnicodeString(), u"Report"_s);
        QCOMPARE(QString::fromUtf8(message->body()), u"See the report. Grüße"_s);
    }

    void emptyAttachmentAddsNoPart()
    {
        auto message = newMessage();
        KMail::MailServiceMessage::addAttachment(*message, QByteArray());

        QCOMPARE(message->contentType()->mimeType(), "text/plain"_ba);
        QVERIFY(message->contents().isEmpty());
        QCOMPARE(QString::fromUtf8(message->body()), u"See the report. Grüße"_s);

        const auto copy = reparsed(*message);
        QVERIFY(copy->attachments().isEmpty());
        QCOMPARE(copy->decodedText(), u"See the report. Grüße"_s);
    }

    void attachmentIsAnOctetStreamPart()
    {
        const QByteArray data("\x00\x01\x02 binary \xff", 12);
        auto message = newMessage();
        KMail::MailServiceMessage::addAttachment(*message, data);
        // The composer reads the message as built, before it is serialized.
        QCOMPARE(message->attachments().size(), 1);
        QVERIFY(message->body().isEmpty());

        const auto copy = reparsed(*message);
        QCOMPARE(copy->contentType()->mimeType(), "multipart/mixed"_ba);
        QVERIFY(!copy->contentType()->boundary().isEmpty());
        QCOMPARE(copy->contents().size(), 2);

        const KMime::Content *text = copy->textContent();
        QVERIFY(text);
        QCOMPARE(text->contentType()->mimeType(), "text/plain"_ba);
        QCOMPARE(text->decodedText(), u"See the report. Grüße"_s);

        const QList<KMime::Content *> attachments = copy->attachments();
        QCOMPARE(attachments.size(), 1);
        KMime::Content *attachment = attachments.constFirst();
        QCOMPARE(attachment->contentType()->mimeType(), "application/octet-stream"_ba);
        QCOMPARE(attachment->contentDisposition()->disposition(), KMime::Headers::CDattachment);
        QCOMPARE(attachment->contentTransferEncoding()->encoding(), KMime::Headers::CEbase64);
        QVERIFY(attachment->contentDisposition()->filename().isEmpty());
        QCOMPARE(attachment->decodedBody(), data);
    }

    void attachmentKeepsItsFileName()
    {
        auto message = newMessage();
        KMail::MailServiceMessage::addAttachment(*message, "a,b\n1,2\n"_ba, u"report.csv"_s);

        const auto copy = reparsed(*message);
        const QList<KMime::Content *> attachments = copy->attachments();
        QCOMPARE(attachments.size(), 1);
        KMime::Content *attachment = attachments.constFirst();
        QCOMPARE(attachment->contentDisposition()->filename(), u"report.csv"_s);
        QCOMPARE(attachment->contentType()->name(), u"report.csv"_s);
        QCOMPARE(attachment->decodedBody(), "a,b\n1,2\n"_ba);
    }

    void attachmentWithoutBodyStillHasATextPart()
    {
        auto message = std::make_unique<KMime::Message>();
        message->contentType()->setMimeType("text/plain"_ba);
        KMail::MailServiceMessage::setFields(*message, {}, u"bob@example.com"_s, {}, {}, {}, {});
        KMail::MailServiceMessage::addAttachment(*message, "data"_ba);

        const auto copy = reparsed(*message);
        QVERIFY(copy->textContent());
        QVERIFY(copy->textContent()->decodedText().isEmpty());
        QCOMPARE(copy->attachments().size(), 1);
    }
};

QTEST_GUILESS_MAIN(MailServiceMessageTest)

#include "mailservicemessagetest.moc"
