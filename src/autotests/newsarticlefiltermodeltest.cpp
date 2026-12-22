/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../news/newsarticlefiltermodel.h"

#include "articlesync.h"

#include <QSignalSpy>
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

Akonadi::Item article(Akonadi::Item::Id id,
                      const Akonadi::Collection &collection,
                      const QString &title,
                      const QDateTime &published,
                      bool read = false,
                      bool starred = false,
                      const QString &summary = {})
{
    Article value;
    value.id = u"guid-%1"_s.arg(id);
    value.title = title;
    value.summary = summary;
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

    void previewIsOneLineOfPlainText()
    {
        Article value;
        value.summary = u"<p>Hello <b>world</b>,</p>\n<p>second   paragraph <img src=\"https://example.org/x.png\"></p>"_s;
        QCOMPARE(NewsArticleFilterModel::previewText(value), u"Hello world, second paragraph"_s);
        value.summary.clear();
        value.content = u"<div>Only content</div>"_s;
        QCOMPARE(NewsArticleFilterModel::previewText(value), u"Only content"_s);
        value.content = u"word "_s.repeated(100);
        const QString shortened = NewsArticleFilterModel::previewText(value, 40);
        QVERIFY(shortened.size() <= 41);
        // Cut at a word boundary.
        QVERIFY(shortened.endsWith(u"word…"_s));
        QVERIFY(!shortened.contains(u"  "_s));
        value.content.clear();
        QVERIFY(NewsArticleFilterModel::previewText(value).isEmpty());
    }

    void rowStylesShowAPreviewOrOneLine()
    {
        mSource.appendRow(row(article(6, mKde, u"With summary"_s, day(7), false, false, u"<p>A short summary</p>"_s)));
        NewsArticleFilterModel model;
        model.setSourceModel(&mSource);
        model.setFeeds({mKde.id()});
        const QModelIndex first = model.index(0, 0);
        QCOMPARE(first.data(NewsArticleFilterModel::TitleRole).toString(), u"With summary"_s);
        QCOMPARE(model.rowStyle(), NewsArticleFilterModel::RowStyle::Default);
        const QStringList lines = first.data(Qt::DisplayRole).toString().split(u'\n');
        QCOMPARE(lines.size(), 3);
        QCOMPARE(lines.constFirst(), u"With summary"_s);
        QVERIFY(lines.at(1).startsWith(u"KDE"_s));
        QCOMPARE(lines.constLast(), u"A short summary"_s);
        QCOMPARE(first.data(Qt::ToolTipRole).toString(), u"With summary"_s);
        // Without a summary, no preview line.
        QCOMPARE(model.index(1, 0).data(Qt::DisplayRole).toString().split(u'\n').size(), 2);

        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setRowStyle(NewsArticleFilterModel::RowStyle::Compact);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(first.data(Qt::DisplayRole).toString(), u"With summary"_s);
        QVERIFY(first.data(Qt::ToolTipRole).toString().startsWith(u"With summary\nKDE"_s));
        model.setRowStyle(NewsArticleFilterModel::RowStyle::Compact);
        QCOMPARE(changed.count(), 1);
    }

    void oldestFirstReversesTheOrder()
    {
        NewsArticleFilterModel model;
        model.setSourceModel(&mSource);
        QVERIFY(model.newestFirst());
        model.setFeeds({mKde.id(), mLwn.id()});
        model.setNewestFirst(false);
        QVERIFY(!model.newestFirst());
        QCOMPARE(titles(model), (QStringList{u"Old unread"_s, u"Starred read"_s, u"New read"_s, u"Newest unread"_s}));
        model.setNewestFirst(true);
        QCOMPARE(titles(model), (QStringList{u"Newest unread"_s, u"New read"_s, u"Starred read"_s, u"Old unread"_s}));
    }

    void unreadOnlyHidesReadArticlesButKeepsTheShownOne()
    {
        NewsArticleFilterModel model;
        model.setSourceModel(&mSource);
        model.setFeeds({mKde.id(), mLwn.id()});
        model.setUnreadOnly(true);
        QVERIFY(model.unreadOnly());
        QCOMPARE(titles(model), (QStringList{u"Newest unread"_s, u"Old unread"_s}));
        model.setSource(NewsArticleFilterModel::Source::Starred);
        QCOMPARE(model.rowCount(), 0);

        // An article read while shown stays until the list changes.
        model.setFeeds({mLwn.id()});
        model.keepVisible(4);
        Akonadi::Item read = article(4, mLwn, u"Newest unread"_s, day(9), true);
        read.setRevision(1);
        replaceItem(mSource.item(4), read);
        QCOMPARE(titles(model), (QStringList{u"Newest unread"_s}));

        model.setUnreadOnly(false);
        QCOMPARE(titles(model), (QStringList{u"Newest unread"_s, u"Starred read"_s}));
    }
};

QTEST_MAIN(NewsArticleFilterModelTest)
#include "newsarticlefiltermodeltest.moc"
