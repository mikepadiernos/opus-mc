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
        value.fullText = u"<p>The page</p>"_s;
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
        QCOMPARE(decoded->fullText, value.fullText);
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

    void downloadedFullTextIsKept()
    {
        Article withText = article(u"a"_s, u"A"_s);
        withText.fullText = u"<p>The whole page</p>"_s;
        const Akonadi::Item::List existing = {storedItem(1, withText, {})};
        Feed feed;
        // The feed never carries full text, so an unchanged article stays unchanged.
        feed.articles = {article(u"a"_s, u"A"_s)};
        QVERIFY(articleChanges(existing, feed).isEmpty());
        // A changed article keeps the text downloaded before.
        feed.articles = {article(u"a"_s, u"A, corrected"_s)};
        const Akonadi::Item::List changes = articleChanges(existing, feed);
        QCOMPARE(changes.size(), 1);
        QCOMPARE(decodeArticle(changes.constFirst().payload<QByteArray>())->fullText, withText.fullText);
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

    void filtersMarkNewArticlesReadAndFiltered()
    {
        Feed feed;
        Article sponsored = article(u"ad"_s, u"Sponsored: buy now"_s);
        Article tracked = article(u"tracked"_s, u"Plain title"_s);
        tracked.link = QUrl(u"https://ads.example.test/tracked"_s);
        feed.articles = {article(u"news"_s, u"Release notes"_s), sponsored, tracked};
        FeedSettings settings;
        settings.filters = {u"sponsored"_s, u"ADS.example"_s};
        const Akonadi::Item::List changes = articleChanges({}, feed, settings, QDateTime(QDate(2026, 12, 20), QTime(), QTimeZone::UTC));
        QCOMPARE(changes.size(), 3);
        QVERIFY(changes.at(0).flags().isEmpty());
        for (const int filtered : {1, 2}) {
            QVERIFY(changes.at(filtered).hasFlag(seenFlag));
            QVERIFY(changes.at(filtered).hasFlag(QByteArrayLiteral("$FILTERED")));
        }
        QVERIFY(matchesFilters(sponsored, {u"BUY"_s}));
        QVERIFY(!matchesFilters(sponsored, {u""_s, u"other"_s}));
    }

    void oldNewArticlesArriveRead()
    {
        Feed feed;
        Article old = article(u"old"_s, u"Old"_s);
        old.published = QDateTime(QDate(2026, 11, 1), QTime(), QTimeZone::UTC);
        Article recent = article(u"recent"_s, u"Recent"_s);
        recent.published = QDateTime(QDate(2026, 12, 19), QTime(), QTimeZone::UTC);
        Article undated = article(u"undated"_s, u"Undated"_s);
        undated.published = QDateTime();
        feed.articles = {old, recent, undated};
        FeedSettings settings;
        settings.markReadAfterDays = 14;
        const Akonadi::Item::List changes = articleChanges({}, feed, settings, QDateTime(QDate(2026, 12, 20), QTime(), QTimeZone::UTC));
        QVERIFY(changes.at(0).hasFlag(seenFlag));
        QVERIFY(!changes.at(1).hasFlag(seenFlag));
        // Without a date there is nothing to compare, so it stays unread.
        QVERIFY(!changes.at(2).hasFlag(seenFlag));
        QVERIFY(!changes.at(0).hasFlag(QByteArrayLiteral("$FILTERED")));
    }

    void changedArticlesCanBecomeUnreadAgain()
    {
        const Article before = article(u"a"_s, u"Before"_s);
        const Akonadi::Item stored = storedItem(7, before, {seenFlag, starredFlag});
        Feed feed;
        feed.articles = {article(u"a"_s, u"After"_s)};
        const QDateTime now = QDateTime::currentDateTimeUtc();
        QVERIFY(articleChanges({stored}, feed, FeedSettings(), now).constFirst().hasFlag(seenFlag));
        FeedSettings settings;
        settings.updatedBecomesUnread = true;
        const Akonadi::Item changed = articleChanges({stored}, feed, settings, now).constFirst();
        QVERIFY(!changed.hasFlag(seenFlag));
        QVERIFY(changed.hasFlag(starredFlag));
        QCOMPARE(changed.id(), 7);
    }

    void settingsRoundTripAndLeaveDefaultsOut()
    {
        QVERIFY(FeedSettings().toJson().isEmpty());
        FeedSettings settings;
        settings.updates = false;
        settings.updatedBecomesUnread = true;
        settings.markReadAfterDays = 30;
        settings.filters = {u"one"_s, u"two"_s};
        settings.order = OpusMC::Feeds::FeedOrder::OldestFirst;
        settings.fullText = true;
        QCOMPARE(FeedSettings::fromJson(settings.toJson()), settings);
        settings.order = OpusMC::Feeds::FeedOrder::NewestFirst;
        QCOMPARE(FeedSettings::fromJson(settings.toJson()), settings);
        QCOMPARE(FeedSettings::fromJson(QJsonObject{{u"order"_s, u"sideways"_s}}).order, OpusMC::Feeds::FeedOrder::Default);
        QCOMPARE(FeedSettings::fromJson({}), FeedSettings());
    }

    void purgeKeepsTheNewestReadArticles()
    {
        Akonadi::Item::List stored;
        for (int day = 1; day <= 5; ++day) {
            Article old = article(u"read-%1"_s.arg(day), u"Read %1"_s.arg(day));
            old.published = QDateTime(QDate(2026, 11, day), QTime(12, 0), QTimeZone::UTC);
            stored.append(storedItem(day, old, {seenFlag}));
        }
        Feed feed;
        feed.articles = {article(u"fresh"_s, u"Fresh"_s)};
        const auto purged = articlesToPurge(stored, feed, 2);
        QStringList ids;
        for (const Akonadi::Item &item : purged) {
            ids.append(item.remoteId());
        }
        ids.sort();
        QCOMPARE(ids, (QStringList{u"read-1"_s, u"read-2"_s, u"read-3"_s}));
    }

    void purgeNeverTouchesUnreadStarredOrListedArticles()
    {
        Article unread = article(u"unread"_s, u"Unread"_s);
        unread.published = QDateTime(QDate(2020, 1, 1), QTime(0, 0), QTimeZone::UTC);
        Article starred = article(u"starred"_s, u"Starred"_s);
        starred.published = unread.published;
        Article listed = article(u"listed"_s, u"Listed"_s);
        listed.published = unread.published;
        Article undated = article(u"undated"_s, u"Undated"_s);
        undated.published = {};
        Article recent = article(u"recent"_s, u"Recent"_s);
        const Akonadi::Item::List stored{
            storedItem(1, unread, {}),
            storedItem(2, starred, {seenFlag, starredFlag}),
            storedItem(3, listed, {seenFlag}),
            storedItem(4, undated, {seenFlag}),
            storedItem(5, recent, {seenFlag}),
        };
        Feed feed;
        feed.articles = {listed};
        const auto purged = articlesToPurge(stored, feed, 1);
        // "recent" is the newest read article and stays; "listed" is still in the feed.
        QCOMPARE(purged.size(), 1);
        QCOMPARE(purged.constFirst().remoteId(), u"undated"_s);

        QVERIFY(articlesToPurge(stored, feed, 0).isEmpty());
        QVERIFY(articlesToPurge(stored, feed, -1).isEmpty());
        QVERIFY(articlesToPurge(stored, feed, 10).isEmpty());
    }
};

QTEST_GUILESS_MAIN(ArticleSyncTest)
#include "articlesynctest.moc"
