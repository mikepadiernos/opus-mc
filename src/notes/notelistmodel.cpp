/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notelistmodel.h"
#include "notefiles.h"
#include "notejournal.h"
#include "notetags.h"

#include <Akonadi/EntityTreeModel>
#include <Akonadi/Item>

#include <KLocalizedString>

#include <QIcon>
#include <QLocale>

#include <utility>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
Akonadi::Item noteAt(const QModelIndex &index)
{
    const auto item = index.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
    return item.isValid() && item.mimeType() == QLatin1StringView(OpusMC::Notes::noteMimeType) ? item : Akonadi::Item();
}

QByteArray contentOf(const Akonadi::Item &item)
{
    return item.hasPayload() ? item.payloadData() : QByteArray();
}
}

NoteListModel::NoteListModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    sort(0, Qt::AscendingOrder);
}

NoteListModel::~NoteListModel() = default;

void NoteListModel::setSourceModel(QAbstractItemModel *source)
{
    for (const QMetaObject::Connection &connection : std::as_const(mSourceConnections)) {
        disconnect(connection);
    }
    mSourceConnections.clear();
    QSortFilterProxyModel::setSourceModel(source);
    if (source) {
        // Notes that come and go can add or remove the last note of a source.
        const auto recount = [this]() {
            updateSources();
        };
        mSourceConnections = {
            connect(source, &QAbstractItemModel::rowsInserted, this, recount),
            connect(source, &QAbstractItemModel::rowsRemoved, this, recount),
            connect(source, &QAbstractItemModel::rowsMoved, this, recount),
            connect(source, &QAbstractItemModel::modelReset, this, recount),
            connect(source, &QAbstractItemModel::layoutChanged, this, recount),
        };
    }
    updateSources();
}

void NoteListModel::setSourceName(const SourceName &name)
{
    mSourceName = name;
    updateSources(true);
}

void NoteListModel::setShowSources(bool show)
{
    if (mShowSources == show) {
        return;
    }
    mShowSources = show;
    updateSources();
}

bool NoteListModel::sourcesShown() const
{
    return mSourcesShown;
}

Akonadi::Collection NoteListModel::folderOf(const QModelIndex &sourceIndex)
{
    // The model's own copy of the folder knows its resource; the item's may not.
    const auto folder = sourceIndex.data(Akonadi::EntityTreeModel::ParentCollectionRole).value<Akonadi::Collection>();
    return folder.isValid() ? folder : noteAt(sourceIndex).parentCollection();
}

QString NoteListModel::sourceNameOf(const Akonadi::Collection &folder) const
{
    const QString name = mSourceName ? mSourceName(folder) : QString();
    return name.isEmpty() ? folder.resource() : name;
}

QString NoteListModel::sourceOf(const QModelIndex &index) const
{
    return index.isValid() ? sourceNameOf(folderOf(mapToSource(index))) : QString();
}

void NoteListModel::updateSources(bool renamed)
{
    bool shown = false;
    if (mShowSources && sourceModel()) {
        QSet<QString> sources;
        for (int row = 0, rows = sourceModel()->rowCount(); row < rows && sources.size() < 2; ++row) {
            const QModelIndex index = sourceModel()->index(row, 0);
            if (!noteAt(index).isValid()) {
                continue;
            }
            const Akonadi::Collection folder = folderOf(index);
            sources.insert(folder.resource().isEmpty() ? sourceNameOf(folder) : folder.resource());
        }
        shown = sources.size() > 1;
    }
    if (shown == mSourcesShown && !(shown && renamed)) {
        return;
    }
    mSourcesShown = shown;
    if (rowCount() > 0) {
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0), {SourceRole, Qt::ToolTipRole, Qt::AccessibleTextRole});
    }
}

void NoteListModel::setPinned(Pinned pinned)
{
    if (mPinned == pinned) {
        return;
    }
    mPinned = pinned;
    mKept = -1;
    // The rows and, for the journal, their order by day.
    invalidate();
}

NoteListModel::Pinned NoteListModel::pinned() const
{
    return mPinned;
}

void NoteListModel::setFavorites(const QSet<qint64> &favorites)
{
    if (mFavorites == favorites) {
        return;
    }
    mFavorites = favorites;
    invalidateFilter();
    // The stars change too.
    if (rowCount() > 0) {
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0), {Qt::DecorationRole, Qt::ToolTipRole, Qt::AccessibleTextRole, Qt::AccessibleDescriptionRole});
    }
}

QSet<qint64> NoteListModel::favorites() const
{
    return mFavorites;
}

void NoteListModel::setToday(QDate today)
{
    mToday = today;
    invalidateFilter();
}

QDate NoteListModel::today() const
{
    return mToday.isValid() ? mToday : QDate::currentDate();
}

bool NoteListModel::inPinned(const Akonadi::Item &item, Pinned pinned, const QSet<qint64> &favorites, QDate today)
{
    switch (pinned) {
    case Pinned::None:
        return true;
    case Pinned::Favorites:
        return favorites.contains(item.id());
    case Pinned::Recent: {
        NoteFilter recent;
        recent.changed = NoteFilter::Changed::PastWeek;
        return recent.accepts(QString(), item.modificationTime(), today);
    }
    case Pinned::Journal:
        return NoteJournal::dayOf(OpusMC::Notes::titleOf(contentOf(item), item.remoteId())).isValid();
    }
    return true;
}

int NoteListModel::count(const QAbstractItemModel *source, Pinned pinned, const QSet<qint64> &favorites, QDate today)
{
    if (!source) {
        return 0;
    }
    int found = 0;
    for (int row = 0, rows = source->rowCount(); row < rows; ++row) {
        const Akonadi::Item item = noteAt(source->index(row, 0));
        if (item.isValid() && inPinned(item, pinned, favorites, today)) {
            ++found;
        }
    }
    return found;
}

void NoteListModel::setSearchText(const QString &text)
{
    mSearch = text.trimmed();
    mKept = -1;
    invalidateFilter();
}

void NoteListModel::setTag(const QString &tag)
{
    if (mTag == tag) {
        return;
    }
    mTag = tag;
    mKept = -1;
    invalidateFilter();
}

QString NoteListModel::tag() const
{
    return mTag;
}

void NoteListModel::setFilter(const NoteFilter &filter)
{
    if (mFilter == filter) {
        return;
    }
    mFilter = filter;
    mKept = -1;
    invalidateFilter();
}

NoteFilter NoteListModel::filter() const
{
    return mFilter;
}

void NoteListModel::keepVisible(qint64 id)
{
    mKept = id;
}

QVariant NoteListModel::data(const QModelIndex &index, int role) const
{
    const bool noteRole = role == Qt::DecorationRole || role == Qt::DisplayRole || role == Qt::ToolTipRole || role == Qt::AccessibleTextRole
        || role == Qt::AccessibleDescriptionRole || role == SourceRole;
    const Akonadi::Item item = noteRole ? noteAt(mapToSource(index)) : Akonadi::Item();
    if (!item.isValid()) {
        return role == SourceRole ? QVariant() : QSortFilterProxyModel::data(index, role);
    }
    // Favorites show a star (#568), and say so to screen readers (#613).
    const bool favorite = mFavorites.contains(item.id());
    if (role == Qt::DecorationRole) {
        return favorite ? QVariant::fromValue(QIcon::fromTheme(u"starred-symbolic"_s)) : QSortFilterProxyModel::data(index, role);
    }
    if (role == Qt::AccessibleDescriptionRole) {
        return favorite ? QVariant(i18nc("@info:whatsthis a note marked as a favorite", "Favorite")) : QSortFilterProxyModel::data(index, role);
    }
    // Lists that span sources name each note's source (#613).
    const QString source = mSourcesShown ? sourceOf(index) : QString();
    if (role == SourceRole) {
        return source.isEmpty() ? QVariant() : QVariant(source);
    }
    const QString title = OpusMC::Notes::titleOf(contentOf(item), item.remoteId());
    if (role == Qt::DisplayRole) {
        return title.isEmpty() ? i18nc("@item a note without a title", "(No title)") : title;
    }
    if (role == Qt::AccessibleTextRole) {
        QString text = title.isEmpty() ? i18nc("@item a note without a title", "(No title)") : title;
        if (favorite) {
            text = i18nc("@info:whatsthis %1 is a note title", "%1, favorite", text);
        }
        if (!source.isEmpty()) {
            text = i18nc("@info:whatsthis %1 is a note, %2 where it is kept, such as Local Notes or a Nextcloud account", "%1, in %2", text, source);
        }
        return text;
    }
    // The tooltip.
    QString tip = title;
    if (item.modificationTime().isValid()) {
        tip = i18nc("@info:tooltip %1 is a note title, %2 a date and time",
                    "%1\nChanged %2",
                    title,
                    QLocale().toString(item.modificationTime().toLocalTime(), QLocale::ShortFormat));
    }
    if (!source.isEmpty()) {
        tip += u"\n"_s + i18nc("@info:tooltip %1 is where a note is kept, such as Local Notes or a Nextcloud account", "In %1", source);
    }
    if (favorite) {
        tip += u"\n"_s + i18nc("@info:tooltip a note marked as a favorite", "Favorite");
    }
    return tip;
}

bool NoteListModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const Akonadi::Item item = noteAt(sourceModel()->index(sourceRow, 0, sourceParent));
    if (!item.isValid()) {
        return false;
    }
    if (item.id() == mKept) {
        return true;
    }
    if (!inPinned(item, mPinned, mFavorites, today())) {
        return false;
    }
    const QByteArray content = contentOf(item);
    if (!mTag.isEmpty() && !NoteTags::matches(NoteTags::extract(QString::fromUtf8(content)), mTag)) {
        return false;
    }
    if (!mFilter.isEmpty() && !mFilter.accepts(QString::fromUtf8(content), item.modificationTime(), QDate::currentDate())) {
        return false;
    }
    if (mSearch.isEmpty()) {
        return true;
    }
    return OpusMC::Notes::titleOf(content, item.remoteId()).contains(mSearch, Qt::CaseInsensitive)
        || QString::fromUtf8(content).contains(mSearch, Qt::CaseInsensitive);
}

bool NoteListModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    const Akonadi::Item leftItem = noteAt(left);
    const Akonadi::Item rightItem = noteAt(right);
    // The journal by its days, newest first, whenever each was last changed.
    if (mPinned == Pinned::Journal) {
        const QDate leftDay = NoteJournal::dayOf(OpusMC::Notes::titleOf(contentOf(leftItem), leftItem.remoteId()));
        const QDate rightDay = NoteJournal::dayOf(OpusMC::Notes::titleOf(contentOf(rightItem), rightItem.remoteId()));
        if (leftDay != rightDay) {
            return leftDay > rightDay;
        }
    }
    // Newest first.
    if (leftItem.modificationTime() != rightItem.modificationTime()) {
        return leftItem.modificationTime() > rightItem.modificationTime();
    }
    return OpusMC::Notes::titleOf(contentOf(leftItem), leftItem.remoteId())
               .localeAwareCompare(OpusMC::Notes::titleOf(contentOf(rightItem), rightItem.remoteId()))
        < 0;
}
} // namespace KMail

#include "moc_notelistmodel.cpp"
