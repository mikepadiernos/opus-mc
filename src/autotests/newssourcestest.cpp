/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../news/newssources.h"

#include "feedattribute.h"

#include <Akonadi/EntityTreeModel>

#include <QStandardItemModel>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace KMail::NewsSources;
using Rights = Akonadi::Collection::Rights;

namespace
{
constexpr Rights containerRights = Akonadi::Collection::CanCreateCollection;
constexpr Rights folderRights = Akonadi::Collection::CanCreateCollection | Akonadi::Collection::CanChangeCollection | Akonadi::Collection::CanDeleteCollection;
constexpr Rights feedRights = Akonadi::Collection::CanChangeCollection | Akonadi::Collection::CanDeleteCollection;

QStandardItem *row(Akonadi::Collection::Id id, const QString &name, Rights rights, const QUrl &feedAddress = {})
{
    Akonadi::Collection collection(id);
    collection.setName(name);
    collection.setRights(rights);
    if (feedAddress.isValid()) {
        collection.addAttribute(new OpusMC::Feeds::FeedAttribute(feedAddress));
    }
    auto item = new QStandardItem(name);
    item->setData(QVariant::fromValue(collection), Akonadi::EntityTreeModel::CollectionRole);
    item->setData(id, Akonadi::EntityTreeModel::CollectionIdRole);
    return item;
}

QStringList labels(const QList<Destination> &destinations)
{
    QStringList result;
    for (const Destination &destination : destinations) {
        result.append(destination.label);
    }
    return result;
}
} // namespace

class NewsSourcesTest : public QObject
{
    Q_OBJECT
private:
    QStandardItemModel mModel;

    void buildLocalOnly()
    {
        mModel.clear();
        auto local = row(1, u"Local Feeds"_s, containerRights);
        auto tech = row(2, u"Tech"_s, folderRights);
        tech->appendRow(row(3, u"Planet KDE"_s, feedRights, QUrl(u"https://planet.kde.org/atom.xml"_s)));
        local->appendRow(tech);
        local->appendRow(row(4, u"LWN"_s, feedRights, QUrl(u"https://lwn.net/headlines/rss"_s)));
        local->appendRow(row(5, u"Empty"_s, folderRights));
        mModel.appendRow(local);
    }

    void addNextcloud(Rights rootRights = containerRights)
    {
        auto cloud = row(10, u"cloud.example.org"_s, rootRights);
        auto news = row(11, u"News"_s, folderRights);
        news->appendRow(row(12, u"Nextcloud blog"_s, feedRights, QUrl(u"https://nextcloud.com/blog/feed/"_s)));
        cloud->appendRow(news);
        // A folder the server does not let this account change.
        cloud->appendRow(row(13, u"Shared"_s, Akonadi::Collection::ReadOnly));
        mModel.appendRow(cloud);
    }

private Q_SLOTS:
    void init()
    {
        buildLocalOnly();
    }

    void findsSourcesFoldersAndFeeds()
    {
        addNextcloud();
        const auto roots = sources(&mModel);
        QCOMPARE(roots.size(), 2);
        QCOMPARE(roots.at(0).id(), 1);
        QCOMPARE(roots.at(1).id(), 10);

        const QModelIndex local = indexOf(&mModel, 1);
        QVERIFY(local.isValid());
        Akonadi::Collection::List localFolders = folders(local);
        QCOMPARE(localFolders.size(), 2);
        QCOMPARE(localFolders.at(0).name(), u"Tech"_s);
        QCOMPARE(localFolders.at(1).name(), u"Empty"_s);

        const QModelIndex kde = indexOf(&mModel, 3);
        QVERIFY(isFeed(collectionAt(kde)));
        QVERIFY(!isFeed(collectionAt(local)));
        QCOMPARE(collectionAt(sourceOf(kde)).id(), 1);
        QCOMPARE(collectionAt(sourceOf(indexOf(&mModel, 12))).id(), 10);
        QCOMPARE(sourceOf(local), local);
        QVERIFY(!indexOf(&mModel, 99).isValid());
    }

    void rightsDecideActions()
    {
        addNextcloud();
        const auto root = collectionAt(indexOf(&mModel, 1));
        QVERIFY(canCreateIn(root));
        QVERIFY(!canRename(root));
        QVERIFY(!canDelete(root));
        const auto feed = collectionAt(indexOf(&mModel, 3));
        QVERIFY(!canCreateIn(feed));
        QVERIFY(canRename(feed));
        QVERIFY(canDelete(feed));
        const auto shared = collectionAt(indexOf(&mModel, 13));
        QVERIFY(!canCreateIn(shared));
        QVERIFY(!canRename(shared));
        QVERIFY(!canDelete(shared));
    }

    void oneSourceNeedsNoSourceNames()
    {
        QCOMPARE(labels(subscribeDestinations(&mModel)), (QStringList{u"Local Feeds"_s, u"Tech"_s, u"Empty"_s}));
    }

    void severalSourcesAreNamed()
    {
        addNextcloud();
        const auto destinations = subscribeDestinations(&mModel);
        QCOMPARE(labels(destinations),
                 (QStringList{u"Local Feeds"_s, u"Local Feeds › Tech"_s, u"Local Feeds › Empty"_s, u"cloud.example.org"_s, u"cloud.example.org › News"_s}));
        QCOMPARE(destinations.at(4).collection.id(), 11);
    }

    void sourcesThatRefuseNewFeedsAreLeftOut()
    {
        addNextcloud(Akonadi::Collection::ReadOnly);
        // The read-only root is left out; its folder that accepts feeds stays.
        QCOMPARE(labels(subscribeDestinations(&mModel)),
                 (QStringList{u"Local Feeds"_s, u"Local Feeds › Tech"_s, u"Local Feeds › Empty"_s, u"cloud.example.org › News"_s}));
    }

    void feedsMoveOnlyWithinTheirSource()
    {
        addNextcloud();
        QCOMPARE(labels(moveDestinations(indexOf(&mModel, 3))), (QStringList{u"Top Level"_s, u"Empty"_s}));
        QCOMPARE(labels(moveDestinations(indexOf(&mModel, 4))), (QStringList{u"Tech"_s, u"Empty"_s}));
        QCOMPARE(labels(moveDestinations(indexOf(&mModel, 12))), (QStringList{u"Top Level"_s}));
        QVERIFY(moveDestinations(indexOf(&mModel, 2)).isEmpty());
    }

    void feedsTransferToTheOtherSources()
    {
        // With one source there is nowhere else to go.
        QVERIFY(transferDestinations(indexOf(&mModel, 3)).isEmpty());

        addNextcloud();
        const auto toCloud = transferDestinations(indexOf(&mModel, 3));
        // The read-only Shared folder is left out.
        QCOMPARE(labels(toCloud), (QStringList{u"cloud.example.org"_s, u"cloud.example.org › News"_s}));
        QCOMPARE(toCloud.at(1).collection.id(), 11);
        QCOMPARE(labels(transferDestinations(indexOf(&mModel, 12))), (QStringList{u"Local Feeds"_s, u"Local Feeds › Tech"_s, u"Local Feeds › Empty"_s}));
        // Folders and sources are not transferred.
        QVERIFY(transferDestinations(indexOf(&mModel, 2)).isEmpty());
        QVERIFY(transferDestinations(indexOf(&mModel, 10)).isEmpty());
    }

    void sourcesWithTheFeedAreLeftOut()
    {
        addNextcloud();
        QVERIFY(hasFeed(indexOf(&mModel, 10), QUrl(u"https://nextcloud.com/blog/feed/"_s)));
        QVERIFY(!hasFeed(indexOf(&mModel, 10), QUrl(u"https://lwn.net/headlines/rss"_s)));
        // Found in a folder, too.
        QVERIFY(hasFeed(indexOf(&mModel, 1), QUrl(u"https://planet.kde.org/atom.xml"_s)));

        mModel.itemFromIndex(indexOf(&mModel, 11))->appendRow(row(14, u"LWN"_s, feedRights, QUrl(u"https://lwn.net/headlines/rss"_s)));
        QVERIFY(transferDestinations(indexOf(&mModel, 4)).isEmpty());
        QCOMPARE(transferDestinations(indexOf(&mModel, 3)).size(), 2);
    }

    void sourceStatesAreExplained()
    {
        QCOMPARE(sourceState(true, 0), SourceState::Online);
        QCOMPARE(sourceState(true, 1), SourceState::Online);
        QCOMPARE(sourceState(false, 0), SourceState::Offline);
        QCOMPARE(sourceState(false, 2), SourceState::NeedsAttention);
        QCOMPARE(sourceState(true, 3), SourceState::NeedsAttention);
        QVERIFY(sourceStateText(SourceState::Online).isEmpty());
        QVERIFY(sourceStateText(SourceState::Offline).contains(u"kept"_s));
        QVERIFY(sourceStateText(SourceState::NeedsAttention, u"Sign in again."_s).startsWith(u"Sign in again."_s));
        QVERIFY(!sourceStateText(SourceState::NeedsAttention).isEmpty());
    }
};

QTEST_MAIN(NewsSourcesTest)
#include "newssourcestest.moc"
