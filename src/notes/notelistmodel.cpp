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
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0), {Qt::DecorationRole, Qt::ToolTipRole});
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
    // Favorites show a star (#568).
    if (role == Qt::DecorationRole) {
        const Akonadi::Item item = noteAt(mapToSource(index));
        if (item.isValid() && mFavorites.contains(item.id())) {
            return QIcon::fromTheme(u"starred-symbolic"_s);
        }
    }
    if (role == Qt::DisplayRole || role == Qt::ToolTipRole) {
        const Akonadi::Item item = noteAt(mapToSource(index));
        if (item.isValid()) {
            const QString title = OpusMC::Notes::titleOf(contentOf(item), item.remoteId());
            if (role == Qt::DisplayRole) {
                return title.isEmpty() ? i18nc("@item a note without a title", "(No title)") : title;
            }
            if (item.modificationTime().isValid()) {
                return i18nc("@info:tooltip %1 is a note title, %2 a date and time",
                             "%1\nChanged %2",
                             title,
                             QLocale().toString(item.modificationTime().toLocalTime(), QLocale::ShortFormat));
            }
            return title;
        }
    }
    return QSortFilterProxyModel::data(index, role);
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
