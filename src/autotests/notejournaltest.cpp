/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../notes/notejournal.h"
#include "notefiles.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace NoteJournal = KMail::NoteJournal;

class NoteJournalTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void namesTheNoteForItsDay()
    {
        QCOMPARE(NoteJournal::name(QDate(2026, 12, 3)), u"2026-12-03"_s);
        const QByteArray text = NoteJournal::text(QDate(2026, 12, 23));
        QCOMPARE(text, QByteArray("# 2026-12-23\n\n"));
        // The notes folder names the file after the heading.
        QCOMPARE(OpusMC::Notes::titleOf(text, QString()), u"2026-12-23"_s);
        QCOMPARE(OpusMC::Notes::fileNameFor(text, {}), u"2026-12-23.md"_s);
    }

    void readsTheDayOfADailyNote()
    {
        QCOMPARE(NoteJournal::dayOf(u"2026-12-23"_s), QDate(2026, 12, 23));
        QCOMPARE(NoteJournal::dayOf(u" 2026-12-23 "_s), QDate(2026, 12, 23));
        QCOMPARE(NoteJournal::dayOf(NoteJournal::name(QDate(2027, 1, 2))), QDate(2027, 1, 2));
        QVERIFY(!NoteJournal::dayOf(u"2026-12-23 meeting"_s).isValid());
        QVERIFY(!NoteJournal::dayOf(u"2026-13-01"_s).isValid());
        QVERIFY(!NoteJournal::dayOf(u"Plan"_s).isValid());
        QVERIFY(!NoteJournal::dayOf(QString()).isValid());
    }

    void findsTheJournalFolder()
    {
        QVERIFY(NoteJournal::isJournalFolder(u"Journal"_s));
        QVERIFY(NoteJournal::isJournalFolder(u" journal "_s));
        QVERIFY(!NoteJournal::isJournalFolder(u"Journals"_s));
        QVERIFY(!NoteJournal::isJournalFolder(u"Projects"_s));
    }
};

QTEST_GUILESS_MAIN(NoteJournalTest)

#include "notejournaltest.moc"
