/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

/*
 * Opt-in check against a real Nextcloud News server. It is skipped unless
 * OPUS_MC_NEXTCLOUD_URL, OPUS_MC_NEXTCLOUD_USER, and OPUS_MC_NEXTCLOUD_PASSWORD
 * (an app password) are set, so CI never runs it. Reading is all it does
 * unless OPUS_MC_NEXTCLOUD_ALLOW_WRITES=1; then it works only inside a new
 * "Opus MC test" folder, with a feed it subscribes to there, and removes both
 * afterwards, also when a check fails. OPUS_MC_NEXTCLOUD_TEST_FEED chooses
 * that feed's address. Credentials are never printed.
 */

#include "../nextcloudnewsclient.h"

#include <QDateTime>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::NextcloudNews;

namespace
{
constexpr int waitMs = 240000;

template<typename Call>
bool run(Call call)
{
    bool called = false;
    call([&called]() {
        called = true;
    });
    return QTest::qWaitFor(
        [&called]() {
            return called;
        },
        waitMs);
}
} // namespace

class NextcloudNewsLiveTest : public QObject
{
    Q_OBJECT
private:
    std::unique_ptr<Client> mClient;
    bool mWrites = false;
    FeedList mFeeds;
    qint64 mTestFolder = 0;
    qint64 mTestFeed = 0;

    Error simple(const std::function<void(Client::Done)> &call)
    {
        Error result{Error::Kind::Unreachable, 0, u"no answer"_s};
        run([&](auto finished) {
            call([&result, finished](const Error &error) {
                result = error;
                finished();
            });
        });
        return result;
    }

    QList<Item> feedItems(qint64 feedId)
    {
        ItemQuery query;
        query.type = ItemQuery::Type::Feed;
        query.id = feedId;
        query.batchSize = 5;
        QList<Item> items;
        run([&](auto finished) {
            mClient->items(query, [&items, finished](const Error &error, const QList<Item> &value) {
                if (!error) {
                    items = value;
                }
                finished();
            });
        });
        return items;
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
        mWrites = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_ALLOW_WRITES") == "1"_L1;
        mClient = std::make_unique<Client>(Account{QUrl(url), user, password});
        mClient->setTimeoutSeconds(waitMs / 1000);
    }

    void serverHasNews()
    {
        QString version;
        Error result;
        QVERIFY(run([&](auto finished) {
            mClient->version([&, finished](const Error &error, const QString &value) {
                result = error;
                version = value;
                finished();
            });
        }));
        QVERIFY2(!result, qPrintable(result.message));
        QVERIFY(!version.isEmpty());
        qInfo() << "News app version" << version;
    }

    void foldersAndFeedsAreConsistent()
    {
        QList<Folder> folders;
        Error result;
        QVERIFY(run([&](auto finished) {
            mClient->folders([&, finished](const Error &error, const QList<Folder> &value) {
                result = error;
                folders = value;
                finished();
            });
        }));
        QVERIFY2(!result, qPrintable(result.message));
        QVERIFY(run([&](auto finished) {
            mClient->feeds([&, finished](const Error &error, const FeedList &value) {
                result = error;
                mFeeds = value;
                finished();
            });
        }));
        QVERIFY2(!result, qPrintable(result.message));
        QSet<qint64> folderIds;
        for (const Folder &folder : std::as_const(folders)) {
            QVERIFY(folder.id > 0);
            folderIds.insert(folder.id);
        }
        for (const Feed &feed : std::as_const(mFeeds.feeds)) {
            QVERIFY(feed.id > 0);
            QVERIFY(feed.url.isValid());
            QVERIFY(feed.folderId == 0 || folderIds.contains(feed.folderId));
        }
        qInfo() << folders.size() << "folders," << mFeeds.feeds.size() << "feeds";
    }

    void recentItemsAndUpdates()
    {
        ItemQuery query;
        query.batchSize = 3;
        QList<Item> items;
        Error result;
        QVERIFY(run([&](auto finished) {
            mClient->items(query, [&, finished](const Error &error, const QList<Item> &value) {
                result = error;
                items = value;
                finished();
            });
        }));
        QVERIFY2(!result, qPrintable(result.message));
        QVERIFY(items.size() <= 3);
        qint64 newest = 0;
        for (const Item &item : std::as_const(items)) {
            QVERIFY(item.id > 0);
            QVERIFY(item.feedId > 0);
            QVERIFY(!toArticle(item).id.isEmpty());
            newest = std::max(newest, item.lastModified);
        }
        if (newest == 0) {
            QSKIP("The account has no items to check updates against.");
        }
        QVERIFY(run([&](auto finished) {
            mClient->updatedItems(newest, ItemQuery::Type::All, 0, [&, finished](const Error &error, const QList<Item> &) {
                result = error;
                finished();
            });
        }));
        QVERIFY2(!result, qPrintable(result.message));
    }

    void changesStayInsideATestFolder()
    {
        if (!mWrites) {
            QSKIP("Set OPUS_MC_NEXTCLOUD_ALLOW_WRITES=1 to check changes inside a temporary test folder.");
        }
        const QString name = u"Opus MC test %1"_s.arg(QDateTime::currentDateTimeUtc().toString(u"yyyyMMdd-HHmmss"_s));
        Error result;
        Folder folder;
        QVERIFY(run([&](auto finished) {
            mClient->createFolder(name, [&, finished](const Error &error, const Folder &value) {
                result = error;
                folder = value;
                finished();
            });
        }));
        QVERIFY2(!result, qPrintable(result.message));
        mTestFolder = folder.id;
        QCOMPARE(folder.name, name);

        const Error rename = simple([&](Client::Done done) {
            mClient->renameFolder(mTestFolder, name + u" renamed"_s, done);
        });
        QVERIFY2(!rename, qPrintable(rename.message));

        const QUrl feedUrl(qEnvironmentVariable("OPUS_MC_NEXTCLOUD_TEST_FEED", u"https://kde.org/index.xml"_s));
        for (const Feed &existing : std::as_const(mFeeds.feeds)) {
            if (existing.url == feedUrl) {
                QSKIP("The account already follows the test feed; set OPUS_MC_NEXTCLOUD_TEST_FEED to another address.");
            }
        }
        Feed feed;
        QVERIFY(run([&](auto finished) {
            mClient->addFeed(feedUrl, mTestFolder, [&, finished](const Error &error, const Feed &value) {
                result = error;
                feed = value;
                finished();
            });
        }));
        QVERIFY2(!result, qPrintable(result.message));
        mTestFeed = feed.id;
        QCOMPARE(feed.folderId, mTestFolder);

        Error step = simple([&](Client::Done done) {
            mClient->renameFeed(mTestFeed, u"Opus MC test feed"_s, done);
        });
        QVERIFY2(!step, qPrintable(step.message));
        step = simple([&](Client::Done done) {
            mClient->moveFeed(mTestFeed, 0, done);
        });
        QVERIFY2(!step, qPrintable(step.message));
        step = simple([&](Client::Done done) {
            mClient->moveFeed(mTestFeed, mTestFolder, done);
        });
        QVERIFY2(!step, qPrintable(step.message));

        const QList<Item> items = feedItems(mTestFeed);
        if (items.isEmpty()) {
            QSKIP("The test feed has no items yet; read and star changes were not checked.");
        }
        const Item item = items.constFirst();
        for (const ItemChange change : {ItemChange::Star, ItemChange::Unread}) {
            step = simple([&](Client::Done done) {
                mClient->changeItems(change, {item.id}, done);
            });
            QVERIFY2(!step, qPrintable(step.message));
        }
        Item changed;
        for (const Item &candidate : feedItems(mTestFeed)) {
            if (candidate.id == item.id) {
                changed = candidate;
            }
        }
        QVERIFY(changed.starred);
        QVERIFY(changed.unread);
        for (const ItemChange change : {ItemChange::Unstar, ItemChange::Read}) {
            step = simple([&](Client::Done done) {
                mClient->changeItems(change, {item.id}, done);
            });
            QVERIFY2(!step, qPrintable(step.message));
        }
        for (const Item &candidate : feedItems(mTestFeed)) {
            if (candidate.id == item.id) {
                QVERIFY(!candidate.starred);
                QVERIFY(!candidate.unread);
            }
        }
    }

    void cleanupTestCase()
    {
        // Remove what the write check created, also when it failed half-way.
        if (mTestFeed > 0) {
            const Error error = simple([&](Client::Done done) {
                mClient->deleteFeed(mTestFeed, done);
            });
            QVERIFY2(!error, qPrintable(error.message));
        }
        if (mTestFolder > 0) {
            const Error error = simple([&](Client::Done done) {
                mClient->deleteFolder(mTestFolder, done);
            });
            QVERIFY2(!error, qPrintable(error.message));
        }
    }
};

QTEST_GUILESS_MAIN(NextcloudNewsLiveTest)
#include "nextcloudnewslivetest.moc"
