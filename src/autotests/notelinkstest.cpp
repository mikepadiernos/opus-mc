/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../notes/notelinks.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace NoteLinks = KMail::NoteLinks;

class NoteLinksTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void extractsLinks()
    {
        const QList<NoteLinks::Link> links = NoteLinks::extract(
            u"See [[Plan]], [[Projects/Opus#Goals|the goals]], and ![[diagram.png]].\n"
            u"`[[in code]]`\n```\n[[fenced]]\n```\n[[]] and [[Last]]"_s);
        QCOMPARE(links.size(), 4);
        QCOMPARE(links.at(0).target, u"Plan"_s);
        QVERIFY(links.at(0).heading.isEmpty());
        QVERIFY(!links.at(0).embed);
        QCOMPARE(links.at(1).target, u"Projects/Opus"_s);
        QCOMPARE(links.at(1).heading, u"Goals"_s);
        QCOMPARE(links.at(1).label, u"the goals"_s);
        QCOMPARE(links.at(2).target, u"diagram.png"_s);
        QVERIFY(links.at(2).embed);
        QCOMPARE(links.at(3).target, u"Last"_s);
    }

    void turnsLinksIntoMarkdown()
    {
        QCOMPARE(NoteLinks::toMarkdown(u"Go to [[Plan]]."_s), u"Go to [Plan](note:Plan)."_s);
        QCOMPARE(NoteLinks::toMarkdown(u"[[My Note#Next steps|next]]"_s), u"[next](note:My%20Note#Next%20steps)"_s);
        QCOMPARE(NoteLinks::toMarkdown(u"[[Plan#Goals]]"_s), u"[Plan › Goals](note:Plan#Goals)"_s);
        QCOMPARE(NoteLinks::toMarkdown(u"[[Draft (old)]]"_s), u"[Draft (old)](note:Draft%20%28old%29)"_s);
        QCOMPARE(NoteLinks::toMarkdown(u"[[snake_case]]"_s), u"[snake\\_case](note:snake_case)"_s);
        QCOMPARE(NoteLinks::toMarkdown(u"![[images/My Dot.png]]"_s), u"![images/My Dot.png](images/My%20Dot.png)"_s);
        QCOMPARE(NoteLinks::toMarkdown(u"![[Plan]]"_s), u"[Plan](note:Plan)"_s);
        // Code stays as written.
        QCOMPARE(NoteLinks::toMarkdown(u"`[[Plan]]` and [[Plan]]"_s), u"`[[Plan]]` and [Plan](note:Plan)"_s);
        QCOMPARE(NoteLinks::toMarkdown(u"```\n[[Plan]]\n```"_s), u"```\n[[Plan]]\n```"_s);
    }

    void embedsNotesInPlace()
    {
        const NoteLinks::EmbedText notes = [](const NoteLinks::Link &link) -> std::optional<QString> {
            if (link.target == "Plan"_L1) {
                return NoteLinks::section(u"# Plan\n\nIntro\n\n## Goals\n\n- Ship\n- ![[Plan]]\n\n## Later\n\nMore"_s, link.heading);
            }
            return std::nullopt;
        };
        const QString shown = NoteLinks::toMarkdown(u"Before\n![[Plan#Goals]]\nAfter"_s, notes);
        QVERIFY(shown.contains(u"> [Plan › Goals](note:Plan#Goals)"_s));
        QVERIFY(shown.contains(u"> ## Goals"_s));
        QVERIFY(shown.contains(u"> - Ship"_s));
        QVERIFY(!shown.contains(u"More"_s));
        // An embed inside an embedded note stays a link.
        QVERIFY(shown.contains(u"> - [Plan](note:Plan)"_s));
        // Unknown notes, and links without "!", stay links.
        QCOMPARE(NoteLinks::toMarkdown(u"![[Nowhere]]"_s, notes), u"[Nowhere](note:Nowhere)"_s);
        QCOMPARE(NoteLinks::toMarkdown(u"[[Plan]]"_s, notes), u"[Plan](note:Plan)"_s);
    }

    void findsHeadingsAndSections()
    {
        const QString note = u"# Plan\n\n```\n# not a heading\n```\n\n## Goals ##\n\nShip it\n\n### Detail\n\nSmall\n\n## Later\n\nMore"_s;
        QCOMPARE(NoteLinks::headingLine(note, u"goals"_s), 6);
        QCOMPARE(NoteLinks::headingLine(note, u"not a heading"_s), -1);
        QCOMPARE(NoteLinks::headingLine(note, u"Missing"_s), -1);
        QCOMPARE(NoteLinks::section(note, u"Goals"_s).value_or(QString()), u"## Goals ##\n\nShip it\n\n### Detail\n\nSmall"_s);
        QCOMPARE(NoteLinks::section(note, u"Later"_s).value_or(QString()), u"## Later\n\nMore"_s);
        QCOMPARE(NoteLinks::section(note, QString()).value_or(QString()), note);
        QVERIFY(!NoteLinks::section(note, u"Missing"_s));
    }

    void readsLinksBackFromUrls()
    {
        NoteLinks::Link link;
        link.target = u"Projects/My Note"_s;
        link.heading = u"Next steps"_s;
        const NoteLinks::Link back = NoteLinks::fromUrl(QUrl(QString::fromUtf8(NoteLinks::url(link).toEncoded())));
        QCOMPARE(back.target, link.target);
        QCOMPARE(back.heading, link.heading);
        QVERIFY(NoteLinks::fromUrl(QUrl(u"https://example.org/Plan"_s)).target.isEmpty());
    }

    void matchesNotesByFileNameOrTitle()
    {
        const auto link = [](const QString &target) {
            NoteLinks::Link result;
            result.target = target;
            return result;
        };
        QVERIFY(NoteLinks::refersTo(link(u"plan"_s), u"Projects/Plan.md"_s, u"Quarterly plan"_s));
        QVERIFY(NoteLinks::refersTo(link(u"Plan.md"_s), u"Plan.md"_s, QString()));
        QVERIFY(NoteLinks::refersTo(link(u"projects/plan"_s), u"Projects/Plan.md"_s, QString()));
        QVERIFY(NoteLinks::refersTo(link(u"Quarterly Plan"_s), u"Projects/Plan.md"_s, u"Quarterly plan"_s));
        QVERIFY(!NoteLinks::refersTo(link(u"Other/Plan"_s), u"Projects/Plan.md"_s, QString()));
        QVERIFY(!NoteLinks::refersTo(link(u"Pla"_s), u"Plan.md"_s, QString()));
        QVERIFY(!NoteLinks::refersTo(link(QString()), u"Plan.md"_s, QString()));
    }
};

QTEST_GUILESS_MAIN(NoteLinksTest)

#include "notelinkstest.moc"
