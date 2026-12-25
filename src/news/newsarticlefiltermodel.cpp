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
#include <QTextDocumentFragment>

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

QString NewsArticleFilterModel::previewText(const OpusMC::Feeds::Article &article, int length)
{
    const QString html = article.summary.isEmpty() ? article.content : article.summary;
    if (html.isEmpty()) {
        return {};
    }
    // Plain text of the markup, without loading anything it refers to.
    QString text = QTextDocumentFragment::fromHtml(html).toPlainText();
    // Images and other objects become U+FFFC; they have no text to preview.
    text.remove(QChar::ObjectReplacementCharacter);
    text = text.simplified();
    if (text.size() <= length) {
        return text;
    }
    QString shortened = text.left(length);
    if (const qsizetype space = shortened.lastIndexOf(u' '); space > length / 2) {
        shortened.truncate(space);
    }
    return shortened + u'…';
}

NewsArticleFilterModel::RowStyle NewsArticleFilterModel::rowStyle() const
{
    return mRowStyle;
}

void NewsArticleFilterModel::setRowStyle(RowStyle style)
{
    if (style == mRowStyle) {
        return;
    }
    mRowStyle = style;
    if (rowCount() > 0) {
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0), {Qt::DisplayRole, Qt::ToolTipRole});
    }
}

bool NewsArticleFilterModel::newestFirst() const
{
    return mNewestFirst;
}

void NewsArticleFilterModel::setNewestFirst(bool newestFirst)
{
    mNewestFirst = newestFirst;
    sort(0, newestFirst ? Qt::DescendingOrder : Qt::AscendingOrder);
}

bool NewsArticleFilterModel::unreadOnly() const
{
    return mUnreadOnly;
}

void NewsArticleFilterModel::setUnreadOnly(bool unreadOnly)
{
    if (unreadOnly == mUnreadOnly) {
        return;
    }
    mUnreadOnly = unreadOnly;
    invalidate();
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

bool NewsArticleFilterModel::isFiltered(const Akonadi::Item &item)
{
    return item.hasFlag(OpusMC::Feeds::articleFilteredFlag.toByteArray());
}

Akonadi::Item NewsArticleFilterModel::item(const QModelIndex &index) const
{
    return itemAt(index);
}

std::optional<OpusMC::Feeds::Article> NewsArticleFilterModel::article(const QModelIndex &index) const
{
    return decoded(itemAt(index));
}

QString NewsArticleFilterModel::cachedPreview(const Akonadi::Item &item) const
{
    if (!decoded(item)) {
        return {};
    }
    CachedArticle &entry = mCache[item.id()];
    if (!entry.preview) {
        entry.preview = entry.article ? previewText(*entry.article) : QString();
    }
    return *entry.preview;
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
    if (mUnreadOnly && isRead(item)) {
        return false;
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
    case FilteredRole:
        return isFiltered(item);
    case Qt::DisplayRole:
    case Qt::ToolTipRole: {
        QString details = feedTitle;
        if (date.isValid()) {
            const QString when = QLocale().toString(date.toLocalTime(), QLocale::ShortFormat);
            details = details.isEmpty() ? when : i18nc("@item feed name and article date", "%1 · %2", details, when);
        }
        if (mRowStyle == RowStyle::Compact) {
            // One line per article; the details move to the tooltip.
            return role == Qt::DisplayRole || details.isEmpty() ? title : QString(title + u'\n' + details);
        }
        if (role == Qt::ToolTipRole) {
            return isFiltered(item) ? i18nc("@info:tooltip %1 is an article title", "%1\nFiltered: a feed filter marked it read", title) : title;
        }
        QString text = details.isEmpty() ? title : QString(title + u'\n' + details);
        if (const QString preview = cachedPreview(item); !preview.isEmpty()) {
            text += u'\n' + preview;
        }
        return text;
    }
    case Qt::AccessibleDescriptionRole: {
        QStringList state;
        state.append(isRead(item) ? i18nc("@info article state", "Read") : i18nc("@info article state", "Unread"));
        if (isStarred(item)) {
            state.append(i18nc("@info article state", "Starred"));
        }
        if (isFiltered(item)) {
            state.append(i18nc("@info article state: a feed filter marked it read", "Filtered"));
        }
        return state.join(u", "_s);
    }
    case Qt::FontRole: {
        QFont font;
        font.setBold(!isRead(item));
        // Filtered articles stay listed, set apart.
        font.setItalic(isFiltered(item));
        return font;
    }
    case Qt::DecorationRole:
        return isStarred(item) ? QIcon::fromTheme(u"starred-symbolic"_s) : QVariant();
    default:
        return QSortFilterProxyModel::data(index, role);
    }
}
} // namespace KMail
