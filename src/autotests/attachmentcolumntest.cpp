/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/attachmentcolumn.h"

#include <QBuffer>
#include <QImage>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::AttachmentColumn;

namespace
{
QByteArray png()
{
    QImage image(40, 20, QImage::Format_RGB32);
    image.fill(Qt::red);
    QByteArray data;
    QBuffer buffer(&data);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return data;
}
}

class AttachmentColumnTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void sortsKinds()
    {
        QCOMPARE(AttachmentColumn::kindOf(u"image/png"_s), AttachmentColumn::Kind::Image);
        QCOMPARE(AttachmentColumn::kindOf(u"text/plain"_s), AttachmentColumn::Kind::Text);
        QCOMPARE(AttachmentColumn::kindOf(u"text/html"_s), AttachmentColumn::Kind::Text);
        QCOMPARE(AttachmentColumn::kindOf(u"application/pdf"_s), AttachmentColumn::Kind::Other);
    }

    void neverOpensWhatCouldRun()
    {
        QVERIFY(AttachmentColumn::mayOpen(u"report.pdf"_s, u"application/pdf"_s));
        QVERIFY(AttachmentColumn::mayOpen(u"photo.jpg"_s, u"image/jpeg"_s));
        // By type, and by name when the type says nothing.
        QVERIFY(!AttachmentColumn::mayOpen(u"setup"_s, u"application/x-executable"_s));
        QVERIFY(!AttachmentColumn::mayOpen(u"install.sh"_s, u"application/octet-stream"_s));
        QVERIFY(!AttachmentColumn::mayOpen(u"invoice.desktop"_s, u"application/octet-stream"_s));
        QVERIFY(!AttachmentColumn::mayOpen(u"invoice.pdf.exe"_s, u"application/pdf"_s));
    }

    void previewsTheChosenAttachment()
    {
        AttachmentColumn column;
        column.resize(600, 400);
        column.show();
        QVERIFY(QTest::qWaitForWindowExposed(&column));
        const QByteArray longText = QByteArray(AttachmentColumn::textLimit + 10, 'a');
        column.setAttachments(7,
                              u"Holiday"_s,
                              {{u"photo.png"_s, u"image/png"_s, png()},
                               {u"../../notes.txt"_s, u"text/plain"_s, "Bring sunscreen."},
                               {u"page.html"_s, u"text/html"_s, "<b>bold</b><script>alert(1)</script>"},
                               {u"report.pdf"_s, u"application/pdf"_s, "%PDF-1.4"},
                               {u"long.txt"_s, u"text/plain"_s, longText},
                               {u"run.sh"_s, u"application/octet-stream"_s, "rm -rf ~"}});
        QCOMPARE(column.message(), 7);
        QCOMPARE(column.count(), 6);
        auto list = column.findChild<QListWidget *>(u"attachmentList"_s);
        auto stack = column.findChild<QStackedWidget *>();
        auto open = column.findChild<QPushButton *>(u"attachmentOpen"_s);
        auto save = column.findChild<QPushButton *>(u"attachmentSave"_s);
        QCOMPARE(column.findChild<QLabel *>(u"attachmentTitle"_s)->text(), u"6 attachments of “Holiday”"_s);
        // Names without folders.
        QCOMPARE(list->item(1)->text(), u"notes.txt"_s);

        // The first is chosen and drawn from its data.
        QCOMPARE(list->currentRow(), 0);
        QVERIFY(stack->currentWidget()->inherits("QScrollArea"));
        QVERIFY(!column.findChild<QLabel *>(u"attachmentImage"_s)->pixmap().isNull());
        QVERIFY(open->isEnabled());
        QVERIFY(save->isEnabled());

        list->setCurrentRow(1);
        auto text = column.findChild<QPlainTextEdit *>(u"attachmentText"_s);
        QCOMPARE(stack->currentWidget(), text);
        QCOMPARE(text->toPlainText(), u"Bring sunscreen."_s);
        // Markup is shown as text, never rendered.
        list->setCurrentRow(2);
        QCOMPARE(text->toPlainText(), u"<b>bold</b><script>alert(1)</script>"_s);
        list->setCurrentRow(3);
        auto info = column.findChild<QLabel *>(u"attachmentInfo"_s);
        QCOMPARE(stack->currentWidget(), info);
        QVERIFY(info->text().contains(u"no preview"_s));
        list->setCurrentRow(4);
        QVERIFY(text->toPlainText().size() < longText.size() + 200);
        QVERIFY(text->toPlainText().endsWith(u"Save the file to see all of it.)"_s));
        // What could run is only saved.
        list->setCurrentRow(5);
        QVERIFY(!open->isEnabled());
        QVERIFY(save->isEnabled());
    }

    void saysWhyAttachmentsAreMissing()
    {
        AttachmentColumn column;
        column.setUnavailable(9, u"Still loading."_s);
        QCOMPARE(column.message(), 9);
        QCOMPARE(column.count(), 0);
        QCOMPARE(column.findChild<QLabel *>(u"attachmentInfo"_s)->text(), u"Still loading."_s);
        column.clear();
        QCOMPARE(column.message(), -1);
        QVERIFY(!column.findChild<QPushButton *>(u"attachmentSave"_s)->isEnabled());
    }
};

QTEST_MAIN(AttachmentColumnTest)
#include "attachmentcolumntest.moc"
