/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "notefilter.h"

#include <Akonadi/Collection>
#include <Akonadi/Item>

#include <QList>
#include <QSet>
#include <QSortFilterProxyModel>

#include <functional>

namespace KMail
{
/**
 * The notes of a folder for the Notes workspace (#307): each row of the source
 * model that holds a note item, titled by its first heading or file name,
 * newest first, and filtered by the search text in its title or text.
 */
class NoteListModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    /** The pinned views above the folders (#568). */
    enum class Pinned {
        /** No pinned view: every note of the source. */
        None,
        /** Notes marked as favorites. */
        Favorites,
        /** Notes changed in the past week. */
        Recent,
        /** The daily notes, newest day first (#580). */
        Journal,
    };

    enum Roles {
        /**
         * The name of the source a note is kept in, such as Local Notes or a
         * Nextcloud account, when sources are shown (#613); otherwise empty.
         */
        SourceRole = Qt::UserRole + 60,
    };

    /** Names the source of a note in @p folder, such as its resource's name. */
    using SourceName = std::function<QString(const Akonadi::Collection &folder)>;

    explicit NoteListModel(QObject *parent = nullptr);
    ~NoteListModel() override;

    void setSourceModel(QAbstractItemModel *source) override;

    /**
     * Names each note's source with @p name; without one, the folder's
     * resource identifier is used.
     */
    void setSourceName(const SourceName &name);
    /**
     * Names each note's source, for lists that span folders (#613). The names
     * show only when the notes come from more than one source.
     */
    void setShowSources(bool show);
    /** Whether the rows name their sources now: asked for, and more than one source. */
    [[nodiscard]] bool sourcesShown() const;
    /** The name of the source of the note at @p index, shown or not. */
    [[nodiscard]] QString sourceOf(const QModelIndex &index) const;

    /** Lists only the notes of @p pinned, as well as the search, tag, and filter. */
    void setPinned(Pinned pinned);
    [[nodiscard]] Pinned pinned() const;
    /** The item ids of the favorite notes, which show a star. */
    void setFavorites(const QSet<qint64> &favorites);
    [[nodiscard]] QSet<qint64> favorites() const;
    /** Uses @p today instead of the current date for Recent; tests set it. */
    void setToday(QDate today);
    /**
     * Counts the notes among @p source's top-level rows that belong in
     * @p pinned, for its count; None counts every note.
     */
    [[nodiscard]] static int count(const QAbstractItemModel *source, Pinned pinned, const QSet<qint64> &favorites, QDate today);

    /** Shows only notes whose title or text contains @p text, ignoring case. */
    void setSearchText(const QString &text);
    /** Shows only notes that carry @p tag or a tag nested below it (#327); an empty tag shows every note. */
    void setTag(const QString &tag);
    [[nodiscard]] QString tag() const;
    /** Shows only notes @p filter accepts (#521), as well as the search and tag. */
    void setFilter(const NoteFilter &filter);
    [[nodiscard]] NoteFilter filter() const;
    /**
     * Keeps the note with item id @p id listed while it is edited, even when
     * an edit removes what the search or tag matched. Choosing another search
     * or tag ends it.
     */
    void keepVisible(qint64 id);

    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    [[nodiscard]] bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    [[nodiscard]] static bool inPinned(const Akonadi::Item &item, Pinned pinned, const QSet<qint64> &favorites, QDate today);
    [[nodiscard]] QDate today() const;
    [[nodiscard]] static Akonadi::Collection folderOf(const QModelIndex &sourceIndex);
    [[nodiscard]] QString sourceNameOf(const Akonadi::Collection &folder) const;
    /** Counts the sources again, and repaints the rows when they start or stop naming them. */
    void updateSources(bool renamed = false);

    QString mSearch;
    QString mTag;
    Pinned mPinned = Pinned::None;
    QSet<qint64> mFavorites;
    QDate mToday;
    NoteFilter mFilter;
    qint64 mKept = -1;
    SourceName mSourceName;
    bool mShowSources = false;
    bool mSourcesShown = false;
    QList<QMetaObject::Connection> mSourceConnections;
};
} // namespace KMail
