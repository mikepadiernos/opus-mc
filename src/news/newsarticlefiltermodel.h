/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "feedparser.h"

#include <Akonadi/Collection>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/Item>

#include <QHash>
#include <QSet>
#include <QSortFilterProxyModel>

#include <optional>

namespace KMail
{
/**
 * Lists the articles of one News source, newest first.
 *
 * The source model is a flat list of Akonadi entities, such as a
 * KDescendantsProxyModel over an EntityTreeModel; rows that are not article
 * items are hidden. The chosen source decides which articles show: every
 * unread article, every starred article, or every article of a set of feeds.
 *
 * An article read while it is shown stays in the All Unread list until the
 * source changes, so the list does not jump under the reader; call
 * keepVisible() before marking it read.
 *
 * Article payloads are decoded once per item revision and cached.
 */
class NewsArticleFilterModel final : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    /** Akonadi flags for read and starred articles, as the feed resource stores them. */
    static constexpr QByteArrayView readFlag{"\\SEEN"};
    static constexpr QByteArrayView starredFlag{"\\FLAGGED"};

    enum Role {
        TitleRole = Akonadi::EntityTreeModel::UserRole,
        /** Article link (QUrl). */
        LinkRole,
        AuthorRole,
        /** Publication time, or the update time when there is none (QDateTime, UTC). */
        DateRole,
        /** Name of the feed the article belongs to. */
        FeedTitleRole,
        ReadRole,
        StarredRole,
        /** Whether a feed filter marked the article read when it arrived. */
        FilteredRole,
    };
    Q_ENUM(Role)

    enum class Source {
        AllUnread,
        Starred,
        /** The articles of the feeds set with setFeeds(). */
        Feeds,
    };
    Q_ENUM(Source)

    /** How much each row shows. */
    enum class RowStyle {
        /** Title, feed and date, and a one-line preview of the summary. */
        Default,
        /** The title only, with the feed and date in the tooltip. */
        Compact,
    };
    Q_ENUM(RowStyle)

    /** Longest preview shown in Default rows, in characters. */
    static constexpr int previewLength = 160;

    /** Returns the summary, or else the content, of @p article as one line of plain text, shortened to @p length. */
    [[nodiscard]] static QString previewText(const OpusMC::Feeds::Article &article, int length = previewLength);

    explicit NewsArticleFilterModel(QObject *parent = nullptr);
    ~NewsArticleFilterModel() override;

    [[nodiscard]] RowStyle rowStyle() const;
    void setRowStyle(RowStyle style);

    /** Newest first is the default; false lists the oldest first. */
    [[nodiscard]] bool newestFirst() const;
    void setNewestFirst(bool newestFirst);

    /**
     * Hides read articles of feeds, folders, and Starred. All Unread shows only
     * unread articles anyway. Kept articles stay shown.
     */
    [[nodiscard]] bool unreadOnly() const;
    void setUnreadOnly(bool unreadOnly);

    [[nodiscard]] Source source() const;

    /** Shows every unread article, or every starred article. Clears kept articles. */
    void setSource(Source source);

    /** Shows every article of the feeds in @p feeds. Clears kept articles. */
    void setFeeds(const QSet<Akonadi::Collection::Id> &feeds);

    /** Keeps @p item shown until the source changes, even if it no longer matches. */
    void keepVisible(Akonadi::Item::Id item);

    /** Returns the Akonadi item at @p index; invalid for other rows. */
    [[nodiscard]] Akonadi::Item item(const QModelIndex &index) const;

    /** Returns the decoded article at @p index, or nothing when it has no valid payload. */
    [[nodiscard]] std::optional<OpusMC::Feeds::Article> article(const QModelIndex &index) const;

    [[nodiscard]] static bool isRead(const Akonadi::Item &item);
    [[nodiscard]] static bool isStarred(const Akonadi::Item &item);
    [[nodiscard]] static bool isFiltered(const Akonadi::Item &item);

    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    [[nodiscard]] bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    struct CachedArticle {
        int revision = -1;
        std::optional<OpusMC::Feeds::Article> article;
        /** previewText() of the article, made on first use. */
        std::optional<QString> preview;
    };
    [[nodiscard]] QString cachedPreview(const Akonadi::Item &item) const;
    [[nodiscard]] std::optional<OpusMC::Feeds::Article> decoded(const Akonadi::Item &item) const;
    [[nodiscard]] QDateTime dateOf(const Akonadi::Item &item) const;
    void refilter();

    Source mSource = Source::AllUnread;
    QSet<Akonadi::Collection::Id> mFeeds;
    QSet<Akonadi::Item::Id> mKept;
    RowStyle mRowStyle = RowStyle::Default;
    bool mNewestFirst = true;
    bool mUnreadOnly = false;
    mutable QHash<Akonadi::Item::Id, CachedArticle> mCache;
};
} // namespace KMail
