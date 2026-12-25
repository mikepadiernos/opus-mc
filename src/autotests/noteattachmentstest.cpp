/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../notes/noteattachments.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace KMail::NoteAttachments;

class NoteAttachmentsTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void recognizesImages()
    {
        QVERIFY(isImage(u"photo.PNG"_s));
        QVERIFY(isImage(u"diagram.svg"_s));
        QVERIFY(!isImage(u"report.pdf"_s));
        QVERIFY(!isImage(u"png"_s));
    }

    void namesAreMadeUnique()
    {
        QCOMPARE(uniqueName(u"photo.png"_s, {}), u"photo.png"_s);
        QCOMPARE(uniqueName(u"photo.png"_s, {u"Photo.png"_s}), u"photo (2).png"_s);
        QCOMPARE(uniqueName(u"photo.png"_s, {u"photo.png"_s, u"photo (2).png"_s}), u"photo (3).png"_s);
        QCOMPARE(uniqueName(u"README"_s, {u"README"_s}), u"README (2)"_s);
        QCOMPARE(uniqueName(u"archive.tar.gz"_s, {u"archive.tar.gz"_s}), u"archive.tar (2).gz"_s);
    }

    void markdownLinksTheFile()
    {
        QCOMPARE(markdownFor(u"photo (2).png"_s), u"![photo (2).png](photo%20%282%29.png)"_s);
        QCOMPARE(markdownFor(u"report [final].pdf"_s), u"[report (final).pdf](report%20%5Bfinal%5D.pdf)"_s);
        QCOMPARE(markdownFor(u"café.png"_s), u"![café.png](caf%C3%A9.png)"_s);
    }

    void copiesIntoTheFolder()
    {
        QTemporaryDir source;
        QTemporaryDir vault;
        QFile file(source.filePath(u"photo.png"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("png");
        file.close();
        QString error;
        QCOMPARE(attach(file.fileName(), vault.path(), &error), u"photo.png"_s);
        QCOMPARE(attach(file.fileName(), vault.path(), &error), u"photo (2).png"_s);
        QVERIFY(QFile::exists(vault.filePath(u"photo (2).png"_s)));
        QVERIFY(error.isEmpty());

        QVERIFY(attach(source.filePath(u"missing.png"_s), vault.path(), &error).isEmpty());
        QVERIFY(!error.isEmpty());
        error.clear();
        QVERIFY(attach(file.fileName(), vault.filePath(u"nowhere"_s), &error).isEmpty());
        QVERIFY(!error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(NoteAttachmentsTest)
#include "noteattachmentstest.moc"
