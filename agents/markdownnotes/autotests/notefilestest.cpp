/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notefiles.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::Notes;

class NoteFilesTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void notesAndFolders()
    {
        QVERIFY(isNoteFile(u"Idea.md"_s));
        QVERIFY(isNoteFile(u"Idea.MD"_s));
        QVERIFY(!isNoteFile(u".hidden.md"_s));
        QVERIFY(!isNoteFile(u".md"_s));
        QVERIFY(!isNoteFile(u"Idea.txt"_s));
        QVERIFY(isNoteFolder(u"Projects"_s));
        QVERIFY(!isNoteFolder(u".obsidian"_s));
        QVERIFY(!isNoteFolder(u".trash"_s));
    }

    void titlesComeFromTheFirstHeading()
    {
        QCOMPARE(titleOf("# Shopping\nMilk", u"list.md"_s), u"Shopping"_s);
        QCOMPARE(titleOf("Intro\n\n# Later heading\n", u"x.md"_s), u"Later heading"_s);
        QCOMPARE(titleOf("---\ntitle: front\n---\n# After front matter\r\n", u"x.md"_s), u"After front matter"_s);
        // A level-two heading is not the title.
        QCOMPARE(titleOf("## Sub\ntext", u"Projects/Plan.md"_s), u"Plan"_s);
        QCOMPARE(titleOf(QByteArray(), u"Empty.md"_s), u"Empty"_s);
    }

    void newFilesAreNamedAfterTheirHeading()
    {
        QCOMPARE(fileNameFor("# Shopping\nMilk", {}), u"Shopping.md"_s);
        QCOMPARE(fileNameFor("\n\nFirst line here\nmore", {}), u"First line here.md"_s);
        QCOMPARE(fileNameFor("### a/b: c?", {}), u"a b c.md"_s);
        QCOMPARE(fileNameFor("# ...hidden", {}), u"hidden.md"_s);
        QCOMPARE(fileNameFor(QByteArray(), {}), u"Untitled.md"_s);
        QCOMPARE(fileNameFor("# Shopping", {u"shopping.md"_s, u"Shopping 2.md"_s}), u"Shopping 3.md"_s);
        QCOMPARE(fileNameFor("# " + QByteArray(300, 'x'), {}).size(), 103);
        QCOMPARE(folderNameFor(u"Work/Home"_s, {u"Work Home"_s}), u"Work Home 2"_s);
        QCOMPARE(conflictCopyName(u"Plan.md"_s, {u"Plan.md"_s}), u"Plan (conflict copy).md"_s);
        QCOMPARE(conflictCopyName(u"Plan.md"_s, {u"Plan (conflict copy).md"_s}), u"Plan (conflict copy) 2.md"_s);
    }

    void revisionsFollowTheFile()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"note.md"_s);
        QCOMPARE(revisionOf(QFileInfo(path)), QString());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("one");
        file.close();
        const QString first = revisionOf(QFileInfo(path));
        QVERIFY(!first.isEmpty());
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("longer");
        file.close();
        QVERIFY(revisionOf(QFileInfo(path)) != first);
    }

    void removedNotesAreKept()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"gone.md"_s);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("keep me");
        file.close();
        QVERIFY(moveToTrash(path, dir.path()));
        QVERIFY(!QFileInfo::exists(path));
        QVERIFY(moveToTrash(dir.filePath(u"missing.md"_s), dir.path()));
    }
};

QTEST_GUILESS_MAIN(NoteFilesTest)

#include "notefilestest.moc"
