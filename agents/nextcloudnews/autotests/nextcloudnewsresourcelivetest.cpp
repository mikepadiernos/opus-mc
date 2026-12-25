/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

/*
 * Opt-in, read-only check of the Nextcloud News resource against a real
 * server, in an isolated Akonadi environment. It is skipped unless
 * OPUS_MC_NEXTCLOUD_URL, OPUS_MC_NEXTCLOUD_USER, and OPUS_MC_NEXTCLOUD_PASSWORD
 * are set, so CI never runs it. It changes nothing on the server: it mirrors the
 * folders and feeds, downloads the articles of one feed, and compares them with
 * what the API reports. Credentials are never printed.
 */

#include "../nextcloudnewsclient.h"
#include "articlesync.h"
#include "feedattribute.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/AttributeFactory>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ServerManager>
#include <akonadi/qtest_akonadi.h>

#include <QDBusInterface>
#include <QDBusReply>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::NextcloudNews;

namespace
{
constexpr int timeoutMs = 600000;
}

class NextcloudNewsResourceLiveTest : public QObject
{
    Q_OBJECT
private:
    Akonadi::AgentInstance mInstance;
    FeedList mFeeds;

    Akonadi::Collection::List collections()
    {
        auto job = new Akonadi::CollectionFetchJob(Akonadi::Collection::root(), Akonadi::CollectionFetchJob::Recursive, this);
        job->fetchScope().setResource(mInstance.identifier());
        return job->exec() ? job->collections() : Akonadi::Collection::List{};
    }

    Akonadi::Item::List articles(const Akonadi::Collection &feed)
    {
        auto job = new Akonadi::ItemFetchJob(feed, this);
        job->fetchScope().fetchFullPayload(true);
        return job->exec() ? job->items() : Akonadi::Item::List{};
    }

private Q_SLOTS:
    void initTestCase()
    {
        const QString url = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_URL");
        const QString user = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_USER");
        const QString password = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_PASSWORD");
        if (url.isEmpty() || user.isEmpty() || password.isEmpty()) {
            QSKIP("Set OPUS_MC_NEXTCLOUD_URL, OPUS_MC_NEXTCLOUD_USER, and OPUS_MC_NEXTCLOUD_PASSWORD to check a real server.");
        }
        AkonadiTest::checkTestIsIsolated();
        Akonadi::AttributeFactory::registerAttribute<OpusMC::Feeds::FeedAttribute>();

        Client client({QUrl(url), user, password});
        bool listed = false;
        Error error;
        client.feeds([&](const Error &result, const FeedList &feeds) {
            error = result;
            mFeeds = feeds;
            listed = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(listed, timeoutMs);
        QVERIFY2(!error, qPrintable(error.message));

        auto create = new Akonadi::AgentInstanceCreateJob(u"akonadi_opusmc_nextcloud_news_resource"_s, this);
        AKVERIFYEXEC(create);
        mInstance = create->instance();
        QDBusInterface account(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, mInstance.identifier()),
                               u"/NextcloudNews"_s,
                               u"org.kde.opusmc.NextcloudNews"_s);
        QTRY_VERIFY_WITH_TIMEOUT(account.isValid(), 30000);
        const QDBusReply<void> reply = account.call(u"configureAccount"_s, url, user, password);
        QVERIFY2(reply.isValid(), qPrintable(reply.error().message()));
    }

    void mirrorsEveryFeed()
    {
        QTRY_VERIFY_WITH_TIMEOUT(
            [this]() {
                int feeds = 0;
                for (const Akonadi::Collection &collection : collections()) {
                    feeds += collection.hasAttribute<OpusMC::Feeds::FeedAttribute>() ? 1 : 0;
                }
                return feeds == mFeeds.feeds.size();
            }(),
            timeoutMs);
        QSet<QUrl> addresses;
        for (const Akonadi::Collection &collection : collections()) {
            if (const auto *feed = collection.attribute<OpusMC::Feeds::FeedAttribute>()) {
                addresses.insert(feed->address());
            }
        }
        for (const Feed &feed : std::as_const(mFeeds.feeds)) {
            QVERIFY(addresses.contains(feed.url));
        }
        qInfo() << mFeeds.feeds.size() << "feeds mirrored";
    }

    void downloadsAFeedWithItsReadState()
    {
        // The smallest feed with unread articles keeps the download short.
        const Feed *chosen = nullptr;
        for (const Feed &feed : std::as_const(mFeeds.feeds)) {
            if (feed.unreadCount > 0 && (!chosen || feed.unreadCount < chosen->unreadCount)) {
                chosen = &feed;
            }
        }
        if (!chosen) {
            QSKIP("No feed has unread articles to compare.");
        }
        Akonadi::Collection target;
        for (const Akonadi::Collection &collection : collections()) {
            if (collection.remoteId() == u"feed:%1"_s.arg(chosen->id)) {
                target = collection;
            }
        }
        QVERIFY(target.isValid());
        Akonadi::AgentManager::self()->synchronizeCollection(target);
        QTRY_VERIFY_WITH_TIMEOUT(!articles(target).isEmpty(), timeoutMs);
        QTest::qWait(2000);
        const Akonadi::Item::List items = articles(target);
        int unread = 0;
        for (const Akonadi::Item &item : items) {
            QVERIFY(OpusMC::Feeds::decodeArticle(item.payload<QByteArray>()).has_value());
            unread += item.hasFlag("\\SEEN") ? 0 : 1;
        }
        qInfo() << items.size() << "articles downloaded," << unread << "unread; the server reports" << chosen->unreadCount;
        QCOMPARE(unread, chosen->unreadCount);
    }
};

QTEST_AKONADIMAIN(NextcloudNewsResourceLiveTest)

#include "nextcloudnewsresourcelivetest.moc"
