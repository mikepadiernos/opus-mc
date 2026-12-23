/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../notes/notepreview.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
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
};

QTEST_MAIN(NotePreviewTest)

#include "notepreviewtest.moc"
