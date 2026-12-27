/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../notes/notefilter.h"

#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using KMail::NoteFilter;

namespace
{
const QDate today(2026, 12, 26);

QDateTime at(QDate day)
{
    return QDateTime(day, QTime(12, 0), QTimeZone::systemTimeZone());
}
}

class NoteFilterTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void emptyLetsEverythingThrough()
    {
        const NoteFilter filter;
        QVERIFY(filter.isEmpty());
        QCOMPARE(filter.activeCount(), 0);
        QVERIFY(filter.accepts(QString(), QDateTime(), today));
    }

    void matchesAllOrAnyTags()
    {
        const QString both = u"# Plan\n#project/opus and #idea"_s;
        const QString one = u"---\ntags: [idea]\n---\nText"_s;
        NoteFilter filter;
        filter.tags = {u"project"_s, u"Idea"_s};
        QCOMPARE(filter.activeCount(), 1);
        // A nested tag counts for the tag above it.
        QVERIFY(filter.accepts(both, at(today), today));
        QVERIFY(!filter.accepts(one, at(today), today));
        filter.matchAll = false;
        QVERIFY(filter.accepts(one, at(today), today));
        QVERIFY(!filter.accepts(u"#other"_s, at(today), today));
    }

    void findsOpenChecklistItems()
    {
        QVERIFY(NoteFilter::hasOpenTask(u"Intro\n- [ ] Call Ada\n- [x] Done"_s));
        QVERIFY(NoteFilter::hasOpenTask(u"  * [ ]\n"_s));
        QVERIFY(NoteFilter::hasOpenTask(u"1. [ ] First"_s));
        QVERIFY(!NoteFilter::hasOpenTask(u"- [x] Done\n- [X] Also done"_s));
        QVERIFY(!NoteFilter::hasOpenTask(u"Text with [ ] in it"_s));
        QVERIFY(!NoteFilter::hasOpenTask(u"```\n- [ ] in code\n```"_s));
        NoteFilter filter;
        filter.openTasks = true;
        QVERIFY(filter.accepts(u"- [ ] Call Ada"_s, at(today), today));
        QVERIFY(!filter.accepts(u"- [x] Call Ada"_s, at(today), today));
    }

    void findsLinks()
    {
        NoteFilter filter;
        filter.links = true;
        QVERIFY(filter.accepts(u"See [[Plan]]."_s, at(today), today));
        QVERIFY(!filter.accepts(u"No links, only [a site](https://example.org)."_s, at(today), today));
    }

    void filtersByWhenChanged()
    {
        NoteFilter filter;
        filter.changed = NoteFilter::Changed::Today;
        QVERIFY(filter.accepts(u"x"_s, at(today), today));
        QVERIFY(!filter.accepts(u"x"_s, at(today.addDays(-1)), today));
        QVERIFY(!filter.accepts(u"x"_s, QDateTime(), today));
        filter.changed = NoteFilter::Changed::PastWeek;
        QVERIFY(filter.accepts(u"x"_s, at(today.addDays(-6)), today));
        QVERIFY(!filter.accepts(u"x"_s, at(today.addDays(-7)), today));
        filter.changed = NoteFilter::Changed::PastMonth;
        QVERIFY(filter.accepts(u"x"_s, at(today.addDays(-29)), today));
        QVERIFY(!filter.accepts(u"x"_s, at(today.addDays(-30)), today));
    }

    void combinesFilters()
    {
        NoteFilter filter;
        filter.tags = {u"idea"_s};
        filter.openTasks = true;
        filter.changed = NoteFilter::Changed::PastWeek;
        QCOMPARE(filter.activeCount(), 3);
        QVERIFY(filter.accepts(u"#idea\n- [ ] Try it"_s, at(today.addDays(-2)), today));
        QVERIFY(!filter.accepts(u"#idea\n- [x] Tried it"_s, at(today.addDays(-2)), today));
        QVERIFY(!filter.accepts(u"#idea\n- [ ] Try it"_s, at(today.addDays(-20)), today));
        QVERIFY(!filter.accepts(u"- [ ] Try it"_s, at(today), today));
    }
};

QTEST_GUILESS_MAIN(NoteFilterTest)
#include "notefiltertest.moc"
