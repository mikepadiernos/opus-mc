/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../feedstore.h"
#include "../feedattribute.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using OpusMC::Feeds::FeedStatus;
using OpusMC::Feeds::FeedStore;

namespace
{
const QUrl blog(u"https://blog.example.test/feed.xml"_s);
const QUrl news(u"https://news.example.test/atom"_s);
} // namespace

class FeedStoreTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void missingFileIsAnEmptyList()
    {
        QTemporaryDir dir;
        FeedStore store(dir.filePath(u"feeds.json"_s));
        QVERIFY(store.load());
        QVERIFY(store.subscriptions().isEmpty());
        QVERIFY(store.folders().isEmpty());
    }

    void subscriptionsAndFoldersAreValidated()
    {
        QTemporaryDir dir;
        FeedStore store(dir.filePath(u"feeds.json"_s));
        QVERIFY(store.addFolder(u"Tech"_s));
        QVERIFY(!store.addFolder(u"Tech"_s));
        QVERIFY(!store.addFolder(u"  "_s));

        QVERIFY(store.addSubscription(blog, u"Blog"_s, u"Tech"_s));
        QVERIFY(store.addSubscription(news, u"News"_s, QString()));
        QVERIFY(!store.addSubscription(blog, u"Again"_s, QString()));
        QVERIFY(!store.addSubscription(QUrl(u"https://x.example.test/"_s), u"X"_s, u"Missing"_s));
        QVERIFY(!store.addSubscription(QUrl(u"file:///etc/passwd"_s), u"File"_s, QString()));
        QVERIFY(!store.addSubscription(QUrl(), u"Empty"_s, QString()));
        QCOMPARE(store.subscriptions().size(), 2);
        QCOMPARE(store.find(blog)->folder, u"Tech"_s);
    }

    void folderChangesCarryTheirFeeds()
    {
        QTemporaryDir dir;
        FeedStore store(dir.filePath(u"feeds.json"_s));
        store.addFolder(u"Tech"_s);
        store.addFolder(u"Other"_s);
        store.addSubscription(blog, u"Blog"_s, u"Tech"_s);
        store.addSubscription(news, u"News"_s, QString());

        QVERIFY(!store.renameFolder(u"Tech"_s, u"Other"_s));
        QVERIFY(store.renameFolder(u"Tech"_s, u"Technology"_s));
        QCOMPARE(store.find(blog)->folder, u"Technology"_s);

        QVERIFY(store.moveSubscription(news, u"Technology"_s));
        QVERIFY(!store.moveSubscription(news, u"Missing"_s));
        QCOMPARE(store.find(news)->folder, u"Technology"_s);

        QVERIFY(store.removeFolder(u"Technology"_s));
        QVERIFY(store.subscriptions().isEmpty());
        QCOMPARE(store.folders(), QStringList{u"Other"_s});
    }

    void renamesRemovesAndRecordsStatus()
    {
        QTemporaryDir dir;
        FeedStore store(dir.filePath(u"feeds.json"_s));
        store.addSubscription(blog, u"Blog"_s, QString());
        QVERIFY(store.renameSubscription(blog, u"My Blog"_s));
        QCOMPARE(store.find(blog)->title, u"My Blog"_s);

        const FeedStatus status{QDateTime(QDate(2026, 12, 20), QTime(10, 0), QTimeZone::UTC), 2, u"HTTP 500"_s, "\"v1\"", "Sun, 20 Dec 2026 10:00:00 GMT", {}};
        QVERIFY(store.setStatus(blog, status));
        QCOMPARE(store.find(blog)->status, status);
        QVERIFY(!store.setStatus(news, status));
        QVERIFY(!store.renameSubscription(news, u"X"_s));

        QVERIFY(store.removeSubscription(blog));
        QVERIFY(!store.removeSubscription(blog));
        QVERIFY(store.subscriptions().isEmpty());
    }

    void savedListLoadsBack()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"sub/dir/feeds.json"_s);
        const FeedStatus status{QDateTime(QDate(2026, 12, 20), QTime(10, 0), QTimeZone::UTC),
                                1,
                                u"Timeout"_s,
                                "\"v2\"",
                                "Sun, 20 Dec 2026 10:00:00 GMT",
                                QUrl(u"https://example.org/"_s)};
        {
            FeedStore store(path);
            store.addFolder(u"Tech"_s);
            store.addSubscription(blog, u"Blog"_s, u"Tech"_s);
            store.setStatus(blog, status);
            QVERIFY(store.setUser(blog, u"alice"_s));
            QVERIFY(!store.setUser(QUrl(u"https://example.org/unknown.xml"_s), u"bob"_s));
            QVERIFY(store.save());
        }
        FeedStore reloaded(path);
        QVERIFY(reloaded.load());
        QCOMPARE(reloaded.folders(), QStringList{u"Tech"_s});
        QCOMPARE(reloaded.subscriptions().size(), 1);
        QCOMPARE(reloaded.find(blog)->title, u"Blog"_s);
        QCOMPARE(reloaded.find(blog)->folder, u"Tech"_s);
        QCOMPARE(reloaded.find(blog)->status, status);
        QCOMPARE(reloaded.find(blog)->user, u"alice"_s);

        // Only the user name is saved; there is no password to leak.
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray saved = file.readAll();
        QVERIFY(saved.contains("alice"));
        QVERIFY(!saved.contains("password"));
    }

    void feedAttributeCarriesTheUserName()
    {
        const FeedStatus status{QDateTime(QDate(2026, 12, 20), QTime(10, 0), QTimeZone::UTC), 0, QString(), {}, {}, QUrl(u"https://example.org/"_s)};
        const OpusMC::Feeds::FeedAttribute original(blog, status, u"alice"_s);
        OpusMC::Feeds::FeedAttribute copy;
        copy.deserialize(original.serialized());
        QCOMPARE(copy.address(), blog);
        QCOMPARE(copy.user(), u"alice"_s);
        QCOMPARE(copy.status().site, QUrl(u"https://example.org/"_s));
        std::unique_ptr<Akonadi::Attribute> cloned(original.clone());
        QCOMPARE(static_cast<OpusMC::Feeds::FeedAttribute *>(cloned.get())->user(), u"alice"_s);
        QVERIFY(OpusMC::Feeds::FeedAttribute(blog).user().isEmpty());
    }

    void unreadableFileIsReported()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"feeds.json"_s);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("not json");
        file.close();
        FeedStore store(path);
        QVERIFY(!store.load());
        QVERIFY(store.subscriptions().isEmpty());
    }
};

QTEST_GUILESS_MAIN(FeedStoreTest)
#include "feedstoretest.moc"
