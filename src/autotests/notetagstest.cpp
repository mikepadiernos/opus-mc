/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../notes/notetags.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace NoteTags = KMail::NoteTags;

class NoteTagsTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void extract_data()
    {
        QTest::addColumn<QString>("markdown");
        QTest::addColumn<QStringList>("tags");

        QTest::newRow("none") << u"# Title\n\nJust text."_s << QStringList();
        QTest::newRow("inline") << u"# Plan\n\nWork on #opus and #notes today.\n#opus again"_s << QStringList{u"opus"_s, u"notes"_s};
        QTest::newRow("nested") << u"#project/opus and #project/fm/"_s << QStringList{u"project/opus"_s, u"project/fm"_s};
        QTest::newRow("case") << u"#Work then #work"_s << QStringList{u"Work"_s};
        QTest::newRow("unicode") << u"Café #réunion"_s << QStringList{u"réunion"_s};
        QTest::newRow("headings") << u"# Heading\n## Sub\n###Also not"_s << QStringList();
        QTest::newRow("numbers") << u"Issue #1984 and #2026/12, but #y1984"_s << QStringList{u"y1984"_s};
        QTest::newRow("links") << u"See https://example.org/#anchor and [x](#heading) or a#b"_s << QStringList();
        QTest::newRow("code") << u"`#inline` is code\n```\n#fenced\n```\n~~~\n#tilde\n~~~\n#after"_s << QStringList{u"after"_s};
        QTest::newRow("punctuation") << u"Done #today."_s << QStringList{u"today"_s};
        QTest::newRow("front matter list") << u"---\ntitle: Plan\ntags:\n  - opus\n  - \"project/fm\"\n---\n#inline"_s
                                           << QStringList{u"opus"_s, u"project/fm"_s, u"inline"_s};
        QTest::newRow("front matter brackets") << u"---\ntags: [a, 'b', #c]\n---\n"_s << QStringList{u"a"_s, u"b"_s, u"c"_s};
        QTest::newRow("front matter words") << u"---\ntag: one two\n---\n"_s << QStringList{u"one"_s, u"two"_s};
        QTest::newRow("front matter commas") << u"---\nTags: one, two words\n---\n"_s << QStringList{u"one"_s};
        QTest::newRow("unclosed front matter") << u"---\ntags: [a]\n#b"_s << QStringList{u"b"_s};
        QTest::newRow("front matter only at the top") << u"Text\n---\ntags: [a]\n---\n"_s << QStringList();
    }

    void extract()
    {
        QFETCH(QString, markdown);
        QFETCH(QStringList, tags);
        QCOMPARE(NoteTags::extract(markdown), tags);
    }

    void matchesNestedTags()
    {
        const QStringList tags{u"Project/Opus"_s, u"home"_s};
        QVERIFY(NoteTags::matches(tags, u"project"_s));
        QVERIFY(NoteTags::matches(tags, u"project/opus"_s));
        QVERIFY(NoteTags::matches(tags, u"#Home"_s));
        QVERIFY(!NoteTags::matches(tags, u"project/fm"_s));
        QVERIFY(!NoteTags::matches(tags, u"proj"_s));
        QVERIFY(!NoteTags::matches(tags, u"homework"_s));
        QVERIFY(!NoteTags::matches(tags, QString()));
    }

    void countsNotesPerTag()
    {
        const QList<NoteTags::Count> counts = NoteTags::count({
            {u"project/opus"_s, u"home"_s},
            {u"Project/fm"_s, u"project/opus"_s},
            {u"home"_s},
            {},
        });
        QCOMPARE(counts.size(), 4);
        QCOMPARE(counts.at(0).tag, u"home"_s);
        QCOMPARE(counts.at(0).notes, 2);
        // A note with two tags under "project" counts once for it.
        QCOMPARE(counts.at(1).tag, u"project"_s);
        QCOMPARE(counts.at(1).notes, 2);
        QCOMPARE(counts.at(2).tag, u"Project/fm"_s);
        QCOMPARE(counts.at(2).notes, 1);
        QCOMPARE(counts.at(3).tag, u"project/opus"_s);
        QCOMPARE(counts.at(3).notes, 2);
    }

    void renamed_data()
    {
        QTest::addColumn<QString>("markdown");
        QTest::addColumn<QString>("expected");
        QTest::newRow("inline") << u"Plan #work and #Work."_s << u"Plan #job and #job."_s;
        QTest::newRow("nested") << u"#work/opus and #work/fm/docs"_s << u"#job/opus and #job/fm/docs"_s;
        QTest::newRow("look-alike") << u"#workshop #homework #work-life #work"_s << u"#workshop #homework #work-life #job"_s;
        QTest::newRow("code") << u"`#work` stays\n```\n#work\n```\n#work goes"_s << u"`#work` stays\n```\n#work\n```\n#job goes"_s;
        QTest::newRow("headings and links") << u"# work\nhttps://example.org/#work"_s << u"# work\nhttps://example.org/#work"_s;
        QTest::newRow("front matter") << u"---\ntitle: work\ntags: [work, 'work/opus', home]\n---\n#work"_s
                                      << u"---\ntitle: work\ntags: [job, 'job/opus', home]\n---\n#job"_s;
        QTest::newRow("front matter list") << u"---\ntags:\n  - Work\n  - homework\n---\n"_s << u"---\ntags:\n  - job\n  - homework\n---\n"_s;
        QTest::newRow("untouched") << u"Nothing here"_s << u"Nothing here"_s;
    }

    void renamed()
    {
        QFETCH(QString, markdown);
        QFETCH(QString, expected);
        QCOMPARE(NoteTags::renamed(markdown, u"#work"_s, u"job"_s), expected);
    }

    void renamingNeedsTwoTags()
    {
        QCOMPARE(NoteTags::renamed(u"#work"_s, u"work"_s, u"two words"_s), u"#work"_s);
        QCOMPARE(NoteTags::renamed(u"#work"_s, u""_s, u"job"_s), u"#work"_s);
        QCOMPARE(NoteTags::cleaned(u"#project/opus/"_s), u"project/opus"_s);
        QVERIFY(NoteTags::cleaned(u"1984"_s).isEmpty());
    }
};

QTEST_GUILESS_MAIN(NoteTagsTest)

#include "notetagstest.moc"
