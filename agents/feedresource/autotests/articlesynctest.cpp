/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../articlesync.h"

#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::Feeds;

namespace
{
// Akonadi's standard seen and flagged (starred) item flags.
const QByteArray seenFlag("\\SEEN");
const QByteArray starredFlag("\\FLAGGED");

Article article(const QString &id, const QString &title)
{
    Article value;
    value.id = id;
    value.title = title;
    value.link = QUrl(u"https://blog.example.test/"_s + id);
    value.published = QDateTime(QDate(2026, 12, 18), QTime(9, 30), QTimeZone::UTC);
    value.content = u"<p>"_s + title + u"</p>"_s;
    return value;
}

Akonadi::Item storedItem(Akonadi::Item::Id id, const Article &value, const QSet<QByteArray> &flags)
{
    Akonadi::Item item(id);
    item.setMimeType(articleMimeType);
    item.setRemoteId(value.id);
    item.setPayload(encodeArticle(value));
    item.setFlags(flags);
    return item;
}
} // namespace

class ArticleSyncTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void payloadRoundTrips()
    {
        Article value = article(u"a"_s, u"Title"_s);
        value.author = u"Alice"_s;
        value.updated = QDateTime(QDate(2026, 12, 19), QTime(8, 0), QTimeZone::UTC);
        value.summary = u"Summary"_s;
        const auto decoded = decodeArticle(encodeArticle(value));
        QVERIFY(decoded);
        QCOMPARE(decoded->id, value.id);
        QCOMPARE(decoded->title, value.title);
        QCOMPARE(decoded->link, value.link);
        QCOMPARE(decoded->author, value.author);
        QCOMPARE(decoded->published, value.published);
        QCOMPARE(decoded->updated, value.updated);
        QCOMPARE(decoded->content, value.content);
        QCOMPARE(decoded->summary, value.summary);
        QCOMPARE(encodeArticle(value), encodeArticle(*decoded));
        QVERIFY(!decodeArticle("not json"));
        QVERIFY(!decodeArticle("{\"title\":\"no id\"}"));
    }

    void newArticlesBecomeUnreadItems()
    {
        Feed feed;
        feed.articles = {article(u"a"_s, u"A"_s), article(u"b"_s, u"B"_s), article(u"a"_s, u"Duplicate"_s)};
        const Akonadi::Item::List changes = articleChanges({}, feed);
        QCOMPARE(changes.size(), 2);
        QCOMPARE(changes.at(0).remoteId(), u"a"_s);
        QCOMPARE(changes.at(0).mimeType(), QString(articleMimeType));
        QVERIFY(changes.at(0).flags().isEmpty());
        QCOMPARE(decodeArticle(changes.at(0).payload<QByteArray>())->title, u"A"_s);
    }

    void unchangedAndVanishedArticlesAreLeftAlone()
    {
        const Akonadi::Item::List existing = {
            storedItem(1, article(u"a"_s, u"A"_s), {seenFlag}),
            storedItem(2, article(u"gone"_s, u"Gone"_s), {}),
        };
        Feed feed;
        feed.articles = {article(u"a"_s, u"A"_s)};
        QVERIFY(articleChanges(existing, feed).isEmpty());
    }

    void changedArticlesKeepTheirItemAndFlags()
    {
        const QSet<QByteArray> flags{seenFlag, starredFlag};
        const Akonadi::Item::List existing = {storedItem(7, article(u"a"_s, u"A"_s), flags)};
        Feed feed;
        feed.articles = {article(u"a"_s, u"A, corrected"_s), article(u"new"_s, u"New"_s)};
        const Akonadi::Item::List changes = articleChanges(existing, feed);
        QCOMPARE(changes.size(), 2);
        QCOMPARE(changes.at(0).id(), 7);
        QCOMPARE(changes.at(0).flags(), flags);
        QCOMPARE(decodeArticle(changes.at(0).payload<QByteArray>())->title, u"A, corrected"_s);
        QCOMPARE(changes.at(1).remoteId(), u"new"_s);
        QVERIFY(changes.at(1).flags().isEmpty());
    }
};

QTEST_GUILESS_MAIN(ArticleSyncTest)
#include "articlesynctest.moc"
