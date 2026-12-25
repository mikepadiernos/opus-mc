/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../notes/notepreview.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextDocument>

using namespace Qt::Literals::StringLiterals;
using KMail::NotePreview;

class NotePreviewTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void rendersMarkdown()
    {
        NotePreview preview;
        preview.setNote(u"# Title\n\nSome **bold** text.\n"_s, QString());
        QVERIFY(preview.toPlainText().contains(u"Title"_s));
        QVERIFY(!preview.toPlainText().contains(u"**"_s));
    }

    void loadsOnlyFilesInTheNotesFolder()
    {
        QTemporaryDir vault;
        QVERIFY(QDir(vault.path()).mkpath(u"images"_s));
        QFile image(vault.filePath(u"images/dot.png"_s));
        QVERIFY(image.open(QIODevice::WriteOnly));
        image.write("not really a png");
        image.close();
        QTemporaryDir outside;
        QFile secret(outside.filePath(u"secret.txt"_s));
        QVERIFY(secret.open(QIODevice::WriteOnly));
        secret.write("private");
        secret.close();

        NotePreview preview;
        preview.setNote(u"![dot](images/dot.png)"_s, vault.path());
        QCOMPARE(preview.loadResource(QTextDocument::ImageResource, QUrl(u"images/dot.png"_s)).toByteArray(), QByteArray("not really a png"));
        QVERIFY(preview.loadResource(QTextDocument::ImageResource, QUrl::fromLocalFile(vault.filePath(u"images/dot.png"_s))).isValid());
        // Not from the network, and not from elsewhere on the disk.
        QVERIFY(!preview.loadResource(QTextDocument::ImageResource, QUrl(u"https://example.com/tracker.png"_s)).isValid());
        QVERIFY(!preview.loadResource(QTextDocument::ImageResource, QUrl::fromLocalFile(outside.filePath(u"secret.txt"_s))).isValid());
        QVERIFY(!preview.loadResource(QTextDocument::ImageResource, QUrl(u"../"_s + QFileInfo(outside.path()).fileName() + u"/secret.txt"_s)).isValid());
    }

    void noteLinksAskForTheNote()
    {
        KMail::NotePreview preview;
        QSignalSpy links(&preview, &KMail::NotePreview::noteLinkActivated);
        preview.setNote(u"See [[Plan#Goals|the plan]] and `[[code]]`."_s, QString());
        QVERIFY(preview.document()->toHtml().contains(u"note:Plan#Goals"_s));
        QVERIFY(preview.toPlainText().contains(u"See the plan and [[code]]."_s));

        Q_EMIT preview.anchorClicked(QUrl(u"note:Plan#Goals"_s));
        QCOMPARE(links.count(), 1);
        QCOMPARE(links.at(0).at(0).toString(), u"Plan"_s);
        QCOMPARE(links.at(0).at(1).toString(), u"Goals"_s);
    }

    void scrollsToHeadingsAndEmbedsNotes()
    {
        KMail::NotePreview preview;
        preview.setEmbedText([](const KMail::NoteLinks::Link &link) -> std::optional<QString> {
            return link.target == "Plan"_L1 ? std::optional<QString>(u"Embedded plan text"_s) : std::nullopt;
        });
        preview.setNote(u"# Top\n\n![[Plan]]\n\n## Goals\n\nShip"_s, QString());
        QVERIFY(preview.toPlainText().contains(u"Embedded plan text"_s));
        QVERIFY(preview.scrollToHeading(u"goals"_s));
        QCOMPARE(preview.textCursor().block().text(), u"Goals"_s);
        QVERIFY(!preview.scrollToHeading(u"Missing"_s));
    }

    void attachmentLinksOpenOnlyFilesInTheNotesFolder()
    {
        QTemporaryDir vault;
        QFile report(vault.filePath(u"Work/report (2).pdf"_s));
        QVERIFY(QDir(vault.path()).mkpath(u"Work"_s));
        QVERIFY(report.open(QIODevice::WriteOnly));
        report.write("%PDF");
        report.close();

        KMail::NotePreview preview;
        QSignalSpy files(&preview, &KMail::NotePreview::fileLinkActivated);
        preview.setNote(u"[report](report%20(2).pdf)"_s, vault.filePath(u"Work"_s));
        Q_EMIT preview.anchorClicked(QUrl(u"report%20(2).pdf"_s));
        QCOMPARE(files.count(), 1);
        QCOMPARE(files.at(0).at(0).toString(), report.fileName());
        // Attached files are linked percent-encoded, and still found.
        QCOMPARE(preview.loadResource(QTextDocument::ImageResource, QUrl(u"report%20%282%29.pdf"_s)).toByteArray(), QByteArray("%PDF"));
        // Outside the folder, or missing: nothing.
        Q_EMIT preview.anchorClicked(QUrl(u"../../etc/passwd"_s));
        Q_EMIT preview.anchorClicked(QUrl(u"missing.pdf"_s));
        Q_EMIT preview.anchorClicked(QUrl::fromLocalFile(u"/etc/hosts"_s));
        QCOMPARE(files.count(), 1);
    }
};

QTEST_MAIN(NotePreviewTest)

#include "notepreviewtest.moc"
