/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "newsarticlefiltermodel.h"

#include "articlesync.h"

#include <KLocalizedString>

#include <QFont>
#include <QIcon>
#include <QLocale>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
Akonadi::Item itemAt(const QModelIndex &index)
{
    return index.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
}

Akonadi::Collection feedOf(const QModelIndex &index, const Akonadi::Item &item)
{
    const auto parent = index.data(Akonadi::EntityTreeModel::ParentCollectionRole).value<Akonadi::Collection>();
    return parent.isValid() ? parent : item.parentCollection();
}
} // namespace

NewsArticleFilterModel::NewsArticleFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    sort(0, Qt::DescendingOrder);
    connect(this, &QAbstractItemModel::modelReset, this, [this]() {
        mCache.clear();
    });
}

NewsArticleFilterModel::~NewsArticleFilterModel() = default;

NewsArticleFilterModel::Source NewsArticleFilterModel::source() const
{
    return mSource;
}

void NewsArticleFilterModel::setSource(Source source)
{
    mSource = source;
    mFeeds.clear();
    refilter();
}

void NewsArticleFilterModel::setFeeds(const QSet<Akonadi::Collection::Id> &feeds)
{
    mSource = Source::Feeds;
    mFeeds = feeds;
    refilter();
}

void NewsArticleFilterModel::keepVisible(Akonadi::Item::Id item)
{
    mKept.insert(item);
}

void NewsArticleFilterModel::refilter()
{
    mKept.clear();
    invalidate();
}

bool NewsArticleFilterModel::isRead(const Akonadi::Item &item)
{
    return item.hasFlag(readFlag.toByteArray());
}

bool NewsArticleFilterModel::isStarred(const Akonadi::Item &item)
{
    return item.hasFlag(starredFlag.toByteArray());
}

Akonadi::Item NewsArticleFilterModel::item(const QModelIndex &index) const
{
    return itemAt(index);
}

std::optional<OpusMC::Feeds::Article> NewsArticleFilterModel::article(const QModelIndex &index) const
{
    return decoded(itemAt(index));
}

std::optional<OpusMC::Feeds::Article> NewsArticleFilterModel::decoded(const Akonadi::Item &item) const
{
    if (!item.isValid() || !item.hasPayload<QByteArray>()) {
        return std::nullopt;
    }
    const auto cached = mCache.constFind(item.id());
    if (cached != mCache.cend() && cached->revision == item.revision()) {
        return cached->article;
    }
    CachedArticle entry;
    entry.revision = item.revision();
    entry.article = OpusMC::Feeds::decodeArticle(item.payload<QByteArray>());
    mCache.insert(item.id(), entry);
    return entry.article;
}

QDateTime NewsArticleFilterModel::dateOf(const Akonadi::Item &item) const
{
    const auto value = decoded(item);
    if (!value) {
        return {};
    }
    return value->published.isValid() ? value->published : value->updated;
}

bool NewsArticleFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    const Akonadi::Item item = itemAt(index);
    if (!decoded(item)) {
        return false;
    }
    if (mKept.contains(item.id())) {
        return true;
    }
    switch (mSource) {
    case Source::AllUnread:
        return !isRead(item);
    case Source::Starred:
        return isStarred(item);
    case Source::Feeds:
        return mFeeds.contains(feedOf(index, item).id());
    }
    return false;
}

bool NewsArticleFilterModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    const Akonadi::Item leftItem = itemAt(left);
    const Akonadi::Item rightItem = itemAt(right);
    const QDateTime leftDate = dateOf(leftItem);
    const QDateTime rightDate = dateOf(rightItem);
    if (leftDate != rightDate) {
        // Articles without a date sort as the oldest.
        if (!leftDate.isValid() || !rightDate.isValid()) {
            return !leftDate.isValid();
        }
        return leftDate < rightDate;
    }
    return leftItem.id() < rightItem.id();
}

QVariant NewsArticleFilterModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }
    const QModelIndex sourceIndex = mapToSource(index);
    const Akonadi::Item item = itemAt(sourceIndex);
    const auto value = decoded(item);
    if (!value) {
        return QSortFilterProxyModel::data(index, role);
    }
    const QString feedTitle = feedOf(sourceIndex, item).displayName();
    const QDateTime date = value->published.isValid() ? value->published : value->updated;
    const QString title = value->title.isEmpty() ? i18nc("@item article without a title", "(No title)") : value->title;
    switch (role) {
    case TitleRole:
        return value->title;
    case LinkRole:
        return value->link;
    case AuthorRole:
        return value->author;
    case DateRole:
        return date;
    case FeedTitleRole:
        return feedTitle;
    case ReadRole:
        return isRead(item);
    case StarredRole:
        return isStarred(item);
    case Qt::DisplayRole: {
        QString details = feedTitle;
        if (date.isValid()) {
            const QString when = QLocale().toString(date.toLocalTime(), QLocale::ShortFormat);
            details = details.isEmpty() ? when : i18nc("@item feed name and article date", "%1 · %2", details, when);
        }
        return details.isEmpty() ? title : title + u'\n' + details;
    }
    case Qt::ToolTipRole:
        return title;
    case Qt::AccessibleDescriptionRole: {
        QStringList state;
        state.append(isRead(item) ? i18nc("@info article state", "Read") : i18nc("@info article state", "Unread"));
        if (isStarred(item)) {
            state.append(i18nc("@info article state", "Starred"));
        }
        return state.join(u", "_s);
    }
    case Qt::FontRole: {
        QFont font;
        font.setBold(!isRead(item));
        return font;
    }
    case Qt::DecorationRole:
        return isStarred(item) ? QIcon::fromTheme(u"starred-symbolic"_s) : QVariant();
    default:
        return QSortFilterProxyModel::data(index, role);
    }
}
} // namespace KMail
