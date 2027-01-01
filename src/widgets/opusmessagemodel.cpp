/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "opusmessagemodel.h"

#include <Akonadi/EntityTreeModel>
#include <Akonadi/MessageStatus>
#include <KLocalizedString>
#include <KMime/Message>

#include <QLocale>
#include <QMimeData>
#include <QUrl>
#include <QUrlQuery>

#include <algorithm>
#include <limits>
#include <memory>
#include <utility>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
constexpr qint64 undated = std::numeric_limits<qint64>::min();

qint64 secondsOf(const QDateTime &dateTime)
{
    return dateTime.isValid() ? dateTime.toSecsSinceEpoch() : undated;
}

Akonadi::MessageStatus statusOf(const Akonadi::Item &item)
{
    Akonadi::MessageStatus status;
    status.setStatusFromFlags(item.flags());
    return status;
}

std::shared_ptr<KMime::Message> messageOf(const Akonadi::Item &item)
{
    if (!item.hasPayload<std::shared_ptr<KMime::Message>>()) {
        return {};
    }
    return item.payload<std::shared_ptr<KMime::Message>>();
}

void appendRows(const QAbstractItemModel *model, const QModelIndex &parent, QModelIndexList &out)
{
    for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
        const QModelIndex child = model->index(row, 0, parent);
        out.append(child);
        appendRows(model, child, out);
    }
}
}

OpusMessageModel::OpusMessageModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    // A thread with a matching reply keeps the messages above it.
    setRecursiveFilteringEnabled(true);
    // dataChanged() only re-filters a row when the filter role changed; flags change in the item.
    setFilterRole(Akonadi::EntityTreeModel::ItemRole);
    sort(0, Qt::DescendingOrder);

    // The message kept shown until now goes once another is current, if it no longer matches.
    mRefilterTimer.setSingleShot(true);
    mRefilterTimer.setInterval(0);
    connect(&mRefilterTimer, &QTimer::timeout, this, [this]() {
        beginFilterChange();
        endFilterChange(QSortFilterProxyModel::Direction::Rows);
    });

    // A reply arriving or leaving can move its thread: threads sort by their latest message.
    mResortTimer.setSingleShot(true);
    mResortTimer.setInterval(0);
    connect(&mResortTimer, &QTimer::timeout, this, &QSortFilterProxyModel::invalidate);

    // A reply's change shows in its closed thread's row.
    connect(this, &QAbstractItemModel::dataChanged, this, [this](const QModelIndex &topLeft) {
        notifyThreadRow(topLeft);
    });
    // The view forgets which threads were open when the rows are replaced.
    connect(this, &QAbstractItemModel::modelReset, this, [this]() {
        mOpenThreads.clear();
    });
}

OpusMessageModel::~OpusMessageModel() = default;

OpusMessageModel::DateGroup OpusMessageModel::dateGroup(const QDate &date, const QDate &today, Qt::DayOfWeek firstDayOfWeek)
{
    if (!date.isValid()) {
        return DateGroup::Older;
    }
    if (date >= today) {
        return DateGroup::Today;
    }
    if (date == today.addDays(-1)) {
        return DateGroup::Yesterday;
    }
    const int daysIntoWeek = (today.dayOfWeek() - firstDayOfWeek + 7) % 7;
    const QDate startOfWeek = today.addDays(-daysIntoWeek);
    if (date >= startOfWeek) {
        return DateGroup::ThisWeek;
    }
    if (date >= startOfWeek.addDays(-7)) {
        return DateGroup::LastWeek;
    }
    if (date >= QDate(today.year(), today.month(), 1)) {
        return DateGroup::ThisMonth;
    }
    return DateGroup::Older;
}

QString OpusMessageModel::dateGroupName(DateGroup group)
{
    switch (group) {
    case DateGroup::Today:
        return i18nc("@title:group messages from today", "Today");
    case DateGroup::Yesterday:
        return i18nc("@title:group messages from yesterday", "Yesterday");
    case DateGroup::ThisWeek:
        return i18nc("@title:group messages from earlier this week", "This Week");
    case DateGroup::LastWeek:
        return i18nc("@title:group messages from last week", "Last Week");
    case DateGroup::ThisMonth:
        return i18nc("@title:group messages from earlier this month", "This Month");
    case DateGroup::Older:
        return i18nc("@title:group messages from before this month", "Older");
    }
    return {};
}

QDateTime OpusMessageModel::messageDate(const Akonadi::Item &item)
{
    const std::shared_ptr<KMime::Message> message = messageOf(item);
    if (!message) {
        return {};
    }
    const KMime::Headers::Date *date = std::as_const(*message).date();
    return date ? date->dateTime() : QDateTime();
}

bool OpusMessageModel::isUnread(const Akonadi::Item &item)
{
    return item.isValid() && !statusOf(item).isRead();
}

void OpusMessageModel::setToday(const QDate &today)
{
    if (mToday == today) {
        return;
    }
    mToday = today;
    if (rowCount() > 0) {
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1));
    }
}

QDate OpusMessageModel::today() const
{
    return mToday.isValid() ? mToday : QDate::currentDate();
}

void OpusMessageModel::setDateGroupsShown(bool shown)
{
    if (mDateGroups == shown) {
        return;
    }
    mDateGroups = shown;
    // Rows that start a group are taller; the view lays out again on a layout change.
    Q_EMIT layoutAboutToBeChanged();
    Q_EMIT layoutChanged();
}

bool OpusMessageModel::dateGroupsShown() const
{
    return mDateGroups;
}

void OpusMessageModel::setShowsRecipients(bool recipients)
{
    if (mShowsRecipients == recipients) {
        return;
    }
    mShowsRecipients = recipients;
    if (rowCount() > 0) {
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1));
    }
}

bool OpusMessageModel::showsRecipients() const
{
    return mShowsRecipients;
}

void OpusMessageModel::setThreadOpen(const QModelIndex &index, bool open)
{
    const Akonadi::Item::Id id = ownItem(index).id();
    if (id < 0 || mOpenThreads.contains(id) == open) {
        return;
    }
    if (open) {
        mOpenThreads.insert(id);
    } else {
        mOpenThreads.remove(id);
    }
    Q_EMIT dataChanged(index.siblingAtColumn(0), index.siblingAtColumn(columnCount(index.parent()) - 1));
}

bool OpusMessageModel::isThreadOpen(const QModelIndex &index) const
{
    return rowCount(index) > 0 && mOpenThreads.contains(ownItem(index).id());
}

void OpusMessageModel::setAboutToBeRemoved(const QList<Akonadi::Item::Id> &ids, bool removed)
{
    bool changed = false;
    for (const Akonadi::Item::Id id : ids) {
        if (removed) {
            if (!mAboutToBeRemoved.contains(id)) {
                mAboutToBeRemoved.insert(id);
                changed = true;
            }
        } else {
            changed = mAboutToBeRemoved.remove(id) || changed;
        }
    }
    if (!changed) {
        return;
    }
    const QModelIndexList rows = rowsInOrder();
    for (const QModelIndex &row : rows) {
        if (ids.contains(ownItem(row).id())) {
            Q_EMIT dataChanged(row, row);
        }
    }
}

void OpusMessageModel::setSearchFilter(const MessageSearchFilter &filter)
{
    if (mSearchFilter == filter) {
        return;
    }
    beginFilterChange();
    mSearchFilter = filter;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

MessageSearchFilter OpusMessageModel::searchFilter() const
{
    return mSearchFilter;
}

void OpusMessageModel::setKeptVisible(Akonadi::Item::Id id)
{
    if (mKeptVisible == id) {
        return;
    }
    const Akonadi::Item::Id previous = std::exchange(mKeptVisible, id);
    if (mSearchFilter.isEmpty() || previous < 0) {
        return;
    }
    // Rows are filtered once; the one kept until now is filtered again only if the filter would hide it.
    if (const QModelIndex row = indexOf(previous); row.isValid() && !mSearchFilter.matches(ownItem(row))) {
        mRefilterTimer.start();
    }
}

Akonadi::Item::Id OpusMessageModel::keptVisible() const
{
    return mKeptVisible;
}

bool OpusMessageModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (mSearchFilter.isEmpty()) {
        return true;
    }
    const Akonadi::Item item = sourceModel()->index(sourceRow, 0, sourceParent).data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
    if (mKeptVisible >= 0 && item.id() == mKeptVisible) {
        return true;
    }
    return mSearchFilter.matches(item);
}

Akonadi::Item OpusMessageModel::ownItem(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return {};
    }
    return QSortFilterProxyModel::data(index.siblingAtColumn(0), Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
}

Akonadi::Item OpusMessageModel::shownItem(const QModelIndex &index) const
{
    return ownItem(showsLatest(index) ? latestBelow(index) : index);
}

QModelIndex OpusMessageModel::indexOf(Akonadi::Item::Id id) const
{
    if (id < 0) {
        return {};
    }
    const QModelIndexList rows = rowsInOrder();
    for (const QModelIndex &row : rows) {
        if (ownItem(row).id() == id) {
            return row;
        }
    }
    return {};
}

QModelIndex OpusMessageModel::topOf(const QModelIndex &index)
{
    QModelIndex top = index.siblingAtColumn(0);
    while (top.parent().isValid()) {
        top = top.parent();
    }
    return top;
}

QModelIndex OpusMessageModel::latestBelow(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return {};
    }
    QModelIndex latest = index.siblingAtColumn(0);
    qint64 latestSeconds = secondsOf(messageDate(ownItem(latest)));
    QModelIndexList below;
    appendRows(this, latest, below);
    for (const QModelIndex &row : std::as_const(below)) {
        const qint64 seconds = secondsOf(messageDate(ownItem(row)));
        if (seconds > latestSeconds) {
            latest = row;
            latestSeconds = seconds;
        }
    }
    return latest;
}

Akonadi::Item::List OpusMessageModel::threadItems(const QModelIndex &index) const
{
    Akonadi::Item::List items;
    if (!index.isValid()) {
        return items;
    }
    const QModelIndex first = index.siblingAtColumn(0);
    QModelIndexList rows{first};
    appendRows(this, first, rows);
    for (const QModelIndex &row : std::as_const(rows)) {
        const Akonadi::Item item = ownItem(row);
        if (item.isValid()) {
            items.append(item);
        }
    }
    return items;
}

Akonadi::Item::List OpusMessageModel::rowItems(const QModelIndex &index, bool includeClosedThread) const
{
    if (includeClosedThread && rowCount(index.siblingAtColumn(0)) > 0 && !isThreadOpen(index.siblingAtColumn(0))) {
        return threadItems(index);
    }
    const Akonadi::Item shown = shownItem(index);
    return shown.isValid() ? Akonadi::Item::List{shown} : Akonadi::Item::List();
}

QModelIndexList OpusMessageModel::rowsInOrder() const
{
    QModelIndexList rows;
    appendRows(this, QModelIndex(), rows);
    return rows;
}

void OpusMessageModel::setSourceModel(QAbstractItemModel *sourceModel)
{
    for (const QMetaObject::Connection &connection : std::as_const(mSourceConnections)) {
        disconnect(connection);
    }
    mSourceConnections.clear();
    mOpenThreads.clear();
    QSortFilterProxyModel::setSourceModel(sourceModel);
    if (!sourceModel) {
        return;
    }
    mSourceConnections = {
        connect(sourceModel,
                &QAbstractItemModel::rowsInserted,
                this,
                [this](const QModelIndex &parent) {
                    scheduleResort(parent);
                }),
        connect(sourceModel,
                &QAbstractItemModel::rowsRemoved,
                this,
                [this](const QModelIndex &parent) {
                    scheduleResort(parent);
                }),
    };
}

QVariant OpusMessageModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }
    switch (role) {
    case MessageItemRole: {
        const Akonadi::Item own = ownItem(index);
        return own.isValid() ? QVariant::fromValue(own) : QVariant();
    }
    case Akonadi::EntityTreeModel::ItemRole:
    case ShownItemRole: {
        const Akonadi::Item shown = shownItem(index);
        return shown.isValid() ? QVariant::fromValue(shown) : QVariant();
    }
    case Akonadi::EntityTreeModel::ItemIdRole: {
        const Akonadi::Item shown = shownItem(index);
        return shown.isValid() ? QVariant::fromValue(shown.id()) : QVariant();
    }
    case Qt::DisplayRole:
    case SubjectRole: {
        const std::shared_ptr<KMime::Message> message = messageOf(shownItem(index));
        if (!message) {
            return {};
        }
        const KMime::Headers::Subject *subject = std::as_const(*message).subject();
        const QString text = subject ? subject->asUnicodeString() : QString();
        return text.isEmpty() ? i18nc("@info message list row of a message without subject", "(No subject)") : text;
    }
    case CorrespondentRole:
        return correspondent(shownItem(index));
    case DateRole:
        return messageDate(shownItem(index));
    case DateTextRole: {
        const QDateTime date = messageDate(shownItem(index)).toLocalTime();
        if (!date.isValid()) {
            return QString();
        }
        const QLocale locale;
        return date.date() == today() ? locale.toString(date.time(), QLocale::ShortFormat) : locale.toString(date.date(), QLocale::ShortFormat);
    }
    case UnreadRole:
        return showsLatest(index) ? data(index, ThreadUnreadRole).toInt() > 0 : isUnread(shownItem(index));
    case ImportantRole:
    case AttachmentRole: {
        const Akonadi::Item::List items = showsLatest(index) ? threadItems(index) : Akonadi::Item::List{shownItem(index)};
        for (const Akonadi::Item &item : items) {
            const Akonadi::MessageStatus status = statusOf(item);
            if (role == ImportantRole ? status.isImportant() : status.hasAttachment()) {
                return true;
            }
        }
        return false;
    }
    case ThreadSizeRole:
        return int(threadItems(index).size());
    case ThreadUnreadRole: {
        const Akonadi::Item::List items = threadItems(index);
        return int(std::count_if(items.cbegin(), items.cend(), &OpusMessageModel::isUnread));
    }
    case ThreadOpenRole:
        return isThreadOpen(index);
    case DateGroupRole:
        return index.parent().isValid() ? QVariant() : QVariant(dateGroupOf(index));
    case DateGroupNameRole:
        return index.parent().isValid() ? QVariant() : QVariant(dateGroupName(DateGroup(dateGroupOf(index))));
    case StartsDateGroupRole:
        return startsDateGroup(index);
    case AboutToBeRemovedRole:
        return mAboutToBeRemoved.contains(ownItem(index).id());
    case Qt::AccessibleTextRole:
        return accessibleText(index);
    case Qt::ToolTipRole:
    case Qt::DecorationRole:
    case Qt::EditRole:
        return {};
    default:
        return QSortFilterProxyModel::data(index, role);
    }
}

Qt::ItemFlags OpusMessageModel::flags(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return QSortFilterProxyModel::flags(index);
    }
    if (mAboutToBeRemoved.contains(ownItem(index).id())) {
        return Qt::NoItemFlags;
    }
    Qt::ItemFlags flags = QSortFilterProxyModel::flags(index) & ~(Qt::ItemIsEditable | Qt::ItemIsDropEnabled);
    if (flags & Qt::ItemIsSelectable) {
        flags |= Qt::ItemIsDragEnabled;
    }
    return flags;
}

QMimeData *OpusMessageModel::mimeData(const QModelIndexList &indexes) const
{
    QList<QUrl> urls;
    QSet<Akonadi::Item::Id> seen;
    for (const QModelIndex &index : indexes) {
        if (!index.isValid() || index.column() != 0) {
            continue;
        }
        const Akonadi::Item::List items = rowItems(index, true);
        for (const Akonadi::Item &item : items) {
            if (seen.contains(item.id())) {
                continue;
            }
            seen.insert(item.id());
            QUrl url = item.url(Akonadi::Item::UrlWithMimeType);
            QUrlQuery query(url);
            query.addQueryItem(u"parent"_s, QString::number(item.parentCollection().id()));
            url.setQuery(query);
            urls.append(url);
        }
    }
    if (urls.isEmpty()) {
        return nullptr;
    }
    auto data = new QMimeData;
    data->setUrls(urls);
    return data;
}

QStringList OpusMessageModel::mimeTypes() const
{
    return {u"text/uri-list"_s};
}

Qt::DropActions OpusMessageModel::supportedDragActions() const
{
    return Qt::CopyAction | Qt::MoveAction;
}

bool OpusMessageModel::lessThan(const QModelIndex &sourceLeft, const QModelIndex &sourceRight) const
{
    const qint64 left = sortKey(sourceLeft);
    const qint64 right = sortKey(sourceRight);
    if (left != right) {
        return left < right;
    }
    // A steady order for messages sent at the same second.
    const auto idOf = [](const QModelIndex &index) {
        return index.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>().id();
    };
    return idOf(sourceLeft) < idOf(sourceRight);
}

qint64 OpusMessageModel::sortKey(const QModelIndex &sourceIndex) const
{
    if (sourceIndex.parent().isValid()) {
        return secondsOf(messageDate(sourceIndex.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>()));
    }
    return latestSecsBelow(sourceIndex);
}

qint64 OpusMessageModel::latestSecsBelow(const QModelIndex &sourceIndex) const
{
    qint64 latest = secondsOf(messageDate(sourceIndex.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>()));
    const QAbstractItemModel *source = sourceIndex.model();
    for (int row = 0, count = source->rowCount(sourceIndex); row < count; ++row) {
        latest = std::max(latest, latestSecsBelow(source->index(row, 0, sourceIndex)));
    }
    return latest;
}

bool OpusMessageModel::showsLatest(const QModelIndex &index) const
{
    return index.isValid() && !index.parent().isValid() && rowCount(index.siblingAtColumn(0)) > 0 && !isThreadOpen(index.siblingAtColumn(0));
}

QString OpusMessageModel::correspondent(const Akonadi::Item &item) const
{
    const std::shared_ptr<KMime::Message> message = messageOf(item);
    if (!message) {
        return {};
    }
    const KMime::Message &headers = std::as_const(*message);
    QList<KMime::Types::Mailbox> mailboxes;
    if (mShowsRecipients) {
        if (const KMime::Headers::To *to = headers.to()) {
            mailboxes = to->mailboxes();
        }
    } else if (const KMime::Headers::From *from = headers.from()) {
        mailboxes = from->mailboxes();
    }
    QStringList names;
    names.reserve(mailboxes.size());
    for (const KMime::Types::Mailbox &mailbox : std::as_const(mailboxes)) {
        names.append(mailbox.name().isEmpty() ? QString::fromUtf8(mailbox.address()) : mailbox.name());
    }
    if (names.isEmpty()) {
        return i18nc("@info message list row of a message without sender or recipients", "Unknown");
    }
    return names.join(u", "_s);
}

QString OpusMessageModel::accessibleText(const QModelIndex &index) const
{
    QStringList parts{data(index, CorrespondentRole).toString(), data(index, SubjectRole).toString(), data(index, DateTextRole).toString()};
    const int size = data(index, ThreadSizeRole).toInt();
    if (!index.parent().isValid() && size > 1) {
        parts.append(i18ncp("@info accessible name of a thread row", "thread, %1 message", "thread, %1 messages", size));
        if (const int unread = data(index, ThreadUnreadRole).toInt(); unread > 0) {
            parts.append(i18ncp("@info accessible name of a thread row", "%1 unread", "%1 unread", unread));
        }
        if (isThreadOpen(index)) {
            parts.append(i18nc("@info accessible name of an open thread row", "expanded"));
        }
    } else if (data(index, UnreadRole).toBool()) {
        parts.append(i18nc("@info accessible name of a message row", "unread"));
    }
    if (data(index, ImportantRole).toBool()) {
        parts.append(i18nc("@info accessible name of a message row", "flagged"));
    }
    if (data(index, AttachmentRole).toBool()) {
        parts.append(i18nc("@info accessible name of a message row", "with attachments"));
    }
    parts.removeAll(QString());
    return parts.join(u", "_s);
}

int OpusMessageModel::dateGroupOf(const QModelIndex &index) const
{
    const QDateTime latest = messageDate(ownItem(latestBelow(index))).toLocalTime();
    return int(dateGroup(latest.date(), today(), QLocale().firstDayOfWeek()));
}

bool OpusMessageModel::startsDateGroup(const QModelIndex &index) const
{
    if (!mDateGroups || index.parent().isValid()) {
        return false;
    }
    if (index.row() == 0) {
        return true;
    }
    return dateGroupOf(index.siblingAtRow(index.row() - 1)) != dateGroupOf(index);
}

void OpusMessageModel::scheduleResort(const QModelIndex &sourceParent)
{
    if (sourceParent.isValid()) {
        mResortTimer.start();
    }
}

void OpusMessageModel::notifyThreadRow(const QModelIndex &topLeft)
{
    if (!topLeft.parent().isValid()) {
        return;
    }
    const QModelIndex top = topOf(topLeft);
    Q_EMIT dataChanged(top, top.siblingAtColumn(columnCount() - 1));
}

#include "moc_opusmessagemodel.cpp"
