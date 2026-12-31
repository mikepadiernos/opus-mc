/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../searchdialog/quicksearchtofullsearch.h"

#include <MailCommon/SearchRule>

#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::MessageListView;
using Kind = MessageListView::SearchTerm::Kind;
using MailCommon::SearchRule;

Q_DECLARE_METATYPE(Kind)
Q_DECLARE_METATYPE(SearchRule::Function)

namespace
{
const QDate today(2026, 12, 30);

QList<MessageListView::SearchTerm> one(Kind kind, const QString &argument)
{
    return {MessageListView::SearchTerm{kind, argument}};
}
}

/**
 * Search Messages from a quick search (#401): every kind of term becomes the
 * full search's condition, or is named as left out.
 */
class QuickSearchToFullSearchTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void mapsEachTerm_data()
    {
        QTest::addColumn<Kind>("kind");
        QTest::addColumn<QString>("argument");
        QTest::addColumn<QByteArray>("field");
        QTest::addColumn<SearchRule::Function>("function");
        QTest::addColumn<QString>("contents");

        const auto row =
            [](const char *name, Kind kind, const QString &argument, const QByteArray &field, SearchRule::Function function, const QString &contents) {
                QTest::newRow(name) << kind << argument << field << function << contents;
            };
        row("text", Kind::Text, u"invoice"_s, "<message>", SearchRule::FuncContains, u"invoice"_s);
        row("to", Kind::To, u"anna"_s, "to", SearchRule::FuncContains, u"anna"_s);
        row("cc", Kind::Cc, u"ben"_s, "cc", SearchRule::FuncContains, u"ben"_s);
        row("bcc", Kind::Bcc, u"cleo"_s, "bcc", SearchRule::FuncContains, u"cleo"_s);
        row("from", Kind::From, u"dana"_s, "from", SearchRule::FuncContains, u"dana"_s);
        row("subject", Kind::Subject, u"report"_s, "subject", SearchRule::FuncContains, u"report"_s);
        row("body", Kind::Body, u"agenda"_s, "<body>", SearchRule::FuncContains, u"agenda"_s);
        row("date", Kind::Date, u"2026-12-01"_s, "<date>", SearchRule::FuncEquals, u"2026-12-01"_s);
        row("size in bytes", Kind::Size, u"500"_s, "<size>", SearchRule::FuncEquals, u"500"_s);
        row("size in K", Kind::Size, u"2K"_s, "<size>", SearchRule::FuncEquals, u"2048"_s);
        row("larger", Kind::Larger, u"10M"_s, "<size>", SearchRule::FuncIsGreater, u"10485760"_s);
        row("smaller", Kind::Smaller, u"1gb"_s, "<size>", SearchRule::FuncIsLess, u"1073741824"_s);
        row("older than days", Kind::OlderThan, u"3"_s, "<date>", SearchRule::FuncIsLess, u"2026-12-27"_s);
        row("older than weeks", Kind::OlderThan, u"2w"_s, "<date>", SearchRule::FuncIsLess, u"2026-12-16"_s);
        row("newer than months", Kind::NewerThan, u"6m"_s, "<date>", SearchRule::FuncIsGreaterOrEqual, u"2026-06-30"_s);
        row("newer than years", Kind::NewerThan, u"1y"_s, "<date>", SearchRule::FuncIsGreaterOrEqual, u"2025-12-30"_s);
        row("has attachment", Kind::HasAttachment, QString(), "<attachment>", SearchRule::FuncHasAttachment, QString());
        row("has invitation", Kind::HasInvitation, QString(), "<invitation>", SearchRule::FuncHasInvitation, QString());
        row("is important", Kind::IsImportant, QString(), "<status>", SearchRule::FuncContains, u"Important"_s);
        row("is read", Kind::IsRead, QString(), "<status>", SearchRule::FuncContains, u"Read"_s);
        row("is unread", Kind::IsUnread, QString(), "<status>", SearchRule::FuncContains, u"Unread"_s);
        row("is ignored", Kind::IsIgnored, QString(), "<status>", SearchRule::FuncContains, u"Ignored"_s);
        row("is ham", Kind::IsHam, QString(), "<status>", SearchRule::FuncContains, u"Ham"_s);
        row("is spam", Kind::IsSpam, QString(), "<status>", SearchRule::FuncContains, u"Spam"_s);
        row("is watched", Kind::IsWatched, QString(), "<status>", SearchRule::FuncContains, u"Watched"_s);
        row("is replied", Kind::IsReplied, QString(), "<status>", SearchRule::FuncContains, u"Replied"_s);
        row("is forwarded", Kind::IsForwarded, QString(), "<status>", SearchRule::FuncContains, u"Forwarded"_s);
        row("is queued", Kind::IsQueued, QString(), "<status>", SearchRule::FuncContains, u"Queued"_s);
        row("is sent", Kind::IsSent, QString(), "<status>", SearchRule::FuncContains, u"Sent"_s);
        row("is deleted", Kind::IsDeleted, QString(), "<status>", SearchRule::FuncContains, u"Deleted"_s);
        row("is action item", Kind::IsToAct, QString(), "<status>", SearchRule::FuncContains, u"Action Item"_s);
    }
    void mapsEachTerm()
    {
        QFETCH(Kind, kind);
        QFETCH(QString, argument);
        QFETCH(QByteArray, field);
        QFETCH(SearchRule::Function, function);
        QFETCH(QString, contents);

        const KMail::FullSearchFromQuickSearch result = KMail::fullSearchFromQuickSearch(one(kind, argument), today);

        QVERIFY(result.leftOut.isEmpty());
        QCOMPARE(result.pattern.count(), 1);
        const SearchRule::Ptr rule = result.pattern.constFirst();
        QCOMPARE(rule->field(), field);
        QCOMPARE(rule->function(), function);
        QCOMPARE(rule->contents(), contents);
        QVERIFY(!rule->isEmpty() || field == "<attachment>" || field == "<invitation>");
    }

    void namesWhatItLeavesOut_data()
    {
        QTest::addColumn<Kind>("kind");
        QTest::addColumn<QString>("argument");
        QTest::addColumn<QString>("typed");

        QTest::newRow("category") << Kind::Category << u"work"_s << u"category:work"_s;
        QTest::newRow("is encrypted") << Kind::IsEncrypted << QString() << u"is:encrypted"_s;
        QTest::newRow("unreadable date") << Kind::Date << u"soon"_s << u"date:soon"_s;
        QTest::newRow("unreadable size") << Kind::Size << u"big"_s << u"size:big"_s;
        QTest::newRow("size past 2G") << Kind::Larger << u"3G"_s << u"larger:3G"_s;
        QTest::newRow("unreadable smaller") << Kind::Smaller << u"-1"_s << u"smaller:-1"_s;
        QTest::newRow("unreadable older than") << Kind::OlderThan << u"ages"_s << u"older_than:ages"_s;
        QTest::newRow("unreadable newer than") << Kind::NewerThan << u"2h"_s << u"newer_than:2h"_s;
    }
    void namesWhatItLeavesOut()
    {
        QFETCH(Kind, kind);
        QFETCH(QString, argument);
        QFETCH(QString, typed);

        const KMail::FullSearchFromQuickSearch result = KMail::fullSearchFromQuickSearch(one(kind, argument), today);

        QVERIFY(result.pattern.isEmpty());
        QCOMPARE(result.leftOut.count(), 1);
        // The term as typed, then why.
        QVERIFY2(result.leftOut.constFirst().startsWith(typed + u" ("_s), qPrintable(result.leftOut.constFirst()));
    }

    void keepsTheOrderAndTheRest()
    {
        const QList<MessageListView::SearchTerm> terms{
            {Kind::From, u"anna"_s},
            {Kind::Category, u"work"_s},
            {Kind::Larger, u"1M"_s},
            {Kind::IsUnread, QString()},
        };

        const KMail::FullSearchFromQuickSearch result = KMail::fullSearchFromQuickSearch(terms, today);

        QCOMPARE(result.pattern.count(), 3);
        QCOMPARE(result.pattern.at(0)->field(), QByteArray("from"));
        QCOMPARE(result.pattern.at(1)->field(), QByteArray("<size>"));
        QCOMPARE(result.pattern.at(2)->field(), QByteArray("<status>"));
        QCOMPARE(result.leftOut.count(), 1);
        QVERIFY(result.leftOut.constFirst().startsWith(u"category:work"_s));
    }

    void noticeListsTheTerms()
    {
        QVERIFY(KMail::leftOutTermsNotice({}).isEmpty());

        const QString one = KMail::leftOutTermsNotice({u"category:<b>work</b> (why)"_s});
        QVERIFY(one.contains(u"<li>category:&lt;b&gt;work&lt;/b&gt; (why)</li>"_s));

        const QString two = KMail::leftOutTermsNotice({u"category:work (why)"_s, u"size:big (why)"_s});
        QVERIFY(two.contains(u"<li>category:work (why)</li><li>size:big (why)</li>"_s));
        QVERIFY(two != one);
    }
};

QTEST_GUILESS_MAIN(QuickSearchToFullSearchTest)

#include "quicksearchtofullsearchtest.moc"
