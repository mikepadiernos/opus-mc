/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../news/newsarticlefiltermodel.h"

#include "articlesync.h"

#include <QStandardItemModel>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::NewsArticleFilterModel;
using OpusMC::Feeds::Article;

namespace
{
Akonadi::Collection feed(Akonadi::Collection::Id id, const QString &name)
{
    Akonadi::Collection collection(id);
    collection.setName(name);
    return collection;
}

Akonadi::Item
article(Akonadi::Item::Id id, const Akonadi::Collection &collection, const QString &title, const QDateTime &published, bool read = false, bool starred = false)
{
    Article value;
    value.id = u"guid-%1"_s.arg(id);
    value.title = title;
    value.link = QUrl(u"https://example.org/%1"_s.arg(id));
    value.published = published;
    Akonadi::Item item(id);
    item.setMimeType(OpusMC::Feeds::articleMimeType);
    item.setPayload<QByteArray>(OpusMC::Feeds::encodeArticle(value));
    item.setParentCollection(collection);
    if (read) {
        item.setFlag(NewsArticleFilterModel::readFlag.toByteArray());
    }
    if (starred) {
        item.setFlag(NewsArticleFilterModel::starredFlag.toByteArray());
    }
    return item;
}

QStandardItem *row(const Akonadi::Item &item)
{
    auto entry = new QStandardItem(u"raw"_s);
    entry->setData(QVariant::fromValue(item), Akonadi::EntityTreeModel::ItemRole);
    entry->setData(QVariant::fromValue(item.parentCollection()), Akonadi::EntityTreeModel::ParentCollectionRole);
    return entry;
}

/** Replaces the item in @p entry; Akonadi items compare by id, so QStandardItem would skip an equal one. */
void replaceItem(QStandardItem *entry, const Akonadi::Item &item)
{
    entry->setData(QVariant(), Akonadi::EntityTreeModel::ItemRole);
    entry->setData(QVariant::fromValue(item), Akonadi::EntityTreeModel::ItemRole);
}

QStringList titles(const QAbstractItemModel &model)
{
    QStringList result;
    for (int i = 0; i < model.rowCount(); ++i) {
        result.append(model.index(i, 0).data(NewsArticleFilterModel::TitleRole).toString());
    }
    return result;
}

QDateTime day(int d)
{
    return QDateTime(QDate(2026, 12, d), QTime(12, 0), QTimeZone::UTC);
}
} // namespace

class NewsArticleFilterModelTest : public QObject
{
    Q_OBJECT
private:
    QStandardItemModel mSource;
    const Akonadi::Collection mKde = feed(10, u"KDE"_s);
    const Akonadi::Collection mLwn = feed(11, u"LWN"_s);

private Q_SLOTS:
    void init()
    {
        mSource.clear();
        auto collectionRow = new QStandardItem(u"KDE"_s);
        collectionRow->setData(QVariant::fromValue(mKde), Akonadi::EntityTreeModel::CollectionRole);
        mSource.appendRow(collectionRow);
        mSource.appendRow(row(article(1, mKde, u"Old unread"_s, day(1))));
        mSource.appendRow(row(article(2, mKde, u"New read"_s, day(5), true)));
        mSource.appendRow(row(article(3, mLwn, u"Starred read"_s, day(3), true, true)));
        mSource.appendRow(row(article(4, mLwn, u"Newest unread"_s, day(9))));
        auto broken = Akonadi::Item(5);
        broken.setParentCollection(mLwn);
        broken.setPayload<QByteArray>("not an article");
        mSource.appendRow(row(broken));
    }

    void allUnreadIsTheDefaultNewestFirst()
    {
        NewsArticleFilterModel model;
        model.setSourceModel(&mSource);
        QCOMPARE(model.source(), NewsArticleFilterModel::Source::AllUnread);
        QCOMPARE(titles(model), (QStringList{u"Newest unread"_s, u"Old unread"_s}));
    }

    void starredShowsReadAndUnreadStarredArticles()
    {
        NewsArticleFilterModel model;
        model.setSourceModel(&mSource);
        model.setSource(NewsArticleFilterModel::Source::Starred);
        QCOMPARE(titles(model), (QStringList{u"Starred read"_s}));
    }

    void feedsShowEveryArticleOfTheChosenFeeds()
    {
        NewsArticleFilterModel model;
        model.setSourceModel(&mSource);
        model.setFeeds({mKde.id()});
        QCOMPARE(model.source(), NewsArticleFilterModel::Source::Feeds);
        QCOMPARE(titles(model), (QStringList{u"New read"_s, u"Old unread"_s}));
        model.setFeeds({mKde.id(), mLwn.id()});
        QCOMPARE(titles(model), (QStringList{u"Newest unread"_s, u"New read"_s, u"Starred read"_s, u"Old unread"_s}));
        model.setFeeds({});
        QCOMPARE(model.rowCount(), 0);
    }

    void rolesDescribeTheArticle()
    {
        NewsArticleFilterModel model;
        model.setSourceModel(&mSource);
        model.setFeeds({mLwn.id()});
        const QModelIndex starred = model.index(1, 0);
        QCOMPARE(starred.data(NewsArticleFilterModel::TitleRole).toString(), u"Starred read"_s);
        QCOMPARE(starred.data(NewsArticleFilterModel::FeedTitleRole).toString(), u"LWN"_s);
        QCOMPARE(starred.data(NewsArticleFilterModel::DateRole).toDateTime(), day(3));
        QCOMPARE(starred.data(NewsArticleFilterModel::LinkRole).toUrl(), QUrl(u"https://example.org/3"_s));
        QVERIFY(starred.data(NewsArticleFilterModel::ReadRole).toBool());
        QVERIFY(starred.data(NewsArticleFilterModel::StarredRole).toBool());
        QVERIFY(starred.data(Qt::DisplayRole).toString().contains(u"Starred read"_s));
        QVERIFY(starred.data(Qt::DisplayRole).toString().contains(u"LWN"_s));
        QVERIFY(!starred.data(Qt::FontRole).value<QFont>().bold());
        QVERIFY(model.index(0, 0).data(Qt::FontRole).value<QFont>().bold());
        QCOMPARE(model.item(starred).id(), 3);
        QCOMPARE(model.article(starred)->id, u"guid-3"_s);
    }

    void readArticleStaysWhileKeptAndGoesWhenTheSourceChanges()
    {
        NewsArticleFilterModel model;
        model.setSourceModel(&mSource);
        QCOMPARE(model.rowCount(), 2);
        model.keepVisible(4);
        Akonadi::Item read = article(4, mLwn, u"Newest unread"_s, day(9), true);
        read.setRevision(1);
        replaceItem(mSource.item(4), read);
        QCOMPARE(model.rowCount(), 2);
        QVERIFY(model.index(0, 0).data(NewsArticleFilterModel::ReadRole).toBool());

        model.setSource(NewsArticleFilterModel::Source::AllUnread);
        QCOMPARE(titles(model), (QStringList{u"Old unread"_s}));
    }

    void changedPayloadIsDecodedAgain()
    {
        NewsArticleFilterModel model;
        model.setSourceModel(&mSource);
        QCOMPARE(model.index(1, 0).data(NewsArticleFilterModel::TitleRole).toString(), u"Old unread"_s);
        Akonadi::Item edited = article(1, mKde, u"Edited title"_s, day(1));
        edited.setRevision(2);
        replaceItem(mSource.item(1), edited);
        QCOMPARE(titles(model), (QStringList{u"Newest unread"_s, u"Edited title"_s}));
    }
};

QTEST_MAIN(NewsArticleFilterModelTest)
#include "newsarticlefiltermodeltest.moc"
