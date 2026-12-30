/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accountlistmodel.h"
#include "accountcolors.h"
#include "accountsync.h"

#include <KLocalizedString>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
struct AreaContent {
    AccountListModel::Feature area;
    QLatin1StringView mimeType;
};

// text/calendar is what DAV and iCalendar file resources declare for all of
// their content, so it counts for both Calendar and Tasks.
constexpr AreaContent areaContent[] = {
    {AccountListModel::Feature::Mail, "message/rfc822"_L1},
    {AccountListModel::Feature::Calendar, "text/calendar"_L1},
    {AccountListModel::Feature::Calendar, "application/x-vnd.akonadi.calendar.event"_L1},
    {AccountListModel::Feature::Calendar, "application/x-vnd.akonadi.calendar.journal"_L1},
    {AccountListModel::Feature::Contacts, "text/directory"_L1},
    {AccountListModel::Feature::Contacts, "text/vcard"_L1},
    {AccountListModel::Feature::Contacts, "application/x-vnd.kde.contactgroup"_L1},
    {AccountListModel::Feature::News, "application/x-vnd.opus-mc.feed-article"_L1},
    {AccountListModel::Feature::Tasks, "text/calendar"_L1},
    {AccountListModel::Feature::Tasks, "application/x-vnd.akonadi.calendar.todo"_L1},
    {AccountListModel::Feature::Notes, "text/x-vnd.akonadi.note"_L1},
    {AccountListModel::Feature::Notes, "text/markdown"_L1},
};
} // namespace

QList<AccountListModel::Feature> AccountListModel::areasFor(const QStringList &mimeTypes)
{
    QList<Feature> areas;
    for (const Feature feature : {Feature::Mail, Feature::Calendar, Feature::Contacts, Feature::News, Feature::Tasks, Feature::Notes}) {
        const bool serves = std::any_of(std::begin(areaContent), std::end(areaContent), [&](const AreaContent &content) {
            return content.area == feature && mimeTypes.contains(content.mimeType);
        });
        if (serves) {
            areas.append(feature);
        }
    }
    return areas;
}

bool AccountListModel::isAccount(const QStringList &capabilities, const QStringList &mimeTypes)
{
    return capabilities.contains(u"Resource"_s) && !capabilities.contains(u"Virtual"_s) && !areasFor(mimeTypes).isEmpty();
}

QString AccountListModel::stateText(const AccountRecord &record)
{
    if (record.signInNeeded) {
        return i18nc("@item account state: its server did not accept its sign-in", "Needs sign-in");
    }
    switch (record.status) {
    case AccountRecord::Status::NotSetUp:
        return i18nc("@item account state", "Not set up");
    case AccountRecord::Status::NeedsAttention:
        return i18nc("@item account state", "Needs attention");
    case AccountRecord::Status::Syncing:
    case AccountRecord::Status::Ready:
        break;
    }
    if (!record.online) {
        return i18nc("@item account state", "Offline");
    }
    if (record.status != AccountRecord::Status::Syncing) {
        return i18nc("@item account state", "Ready");
    }
    return record.progress >= 0 ? i18nc("@item account state, %1 is how far the sync is, in percent", "Syncing %1%", record.progress)
                                : i18nc("@item account state", "Syncing");
}

QString AccountListModel::eventRangeText(int count, const QString &unit)
{
    if (count < 0) {
        return {};
    }
    if (unit == u"D"_s) {
        return i18ncp("@info", "Events older than one day are not kept on this computer.", "Events older than %1 days are not kept on this computer.", count);
    }
    if (unit == u"M"_s) {
        return i18ncp("@info",
                      "Events older than one month are not kept on this computer.",
                      "Events older than %1 months are not kept on this computer.",
                      count);
    }
    if (unit == u"Y"_s) {
        return i18ncp("@info", "Events older than one year are not kept on this computer.", "Events older than %1 years are not kept on this computer.", count);
    }
    return {};
}

AccountListModel::Actions AccountListModel::availableActions(const AccountRecord &record)
{
    Actions actions;
    if (record.status != AccountRecord::Status::NotSetUp) {
        actions |= Action::ToggleOnline;
        if (record.online) {
            actions |= Action::Sync;
        }
    }
    if (record.configurable) {
        actions |= Action::Configure;
    }
    if (!record.essential) {
        actions |= Action::Remove;
        actions |= Action::Rename;
    }
    return actions;
}

QString AccountListModel::removalQuestion(const AccountRecord &record)
{
    const QList<Feature> areas = areasFor(record.mimeTypes);
    QStringList names;
    for (const Feature area : areas) {
        names.append(MainToolBarActions::featureName(area));
    }
    return i18nc("@info %1 is an account name, %2 the areas it serves, such as Mail, Calendar",
                 "Remove the account %1 (%2) from Opus MC? Its copy on this computer is deleted, including changes made offline that have not "
                 "been sent yet. Nothing on the server is changed.",
                 record.name,
                 names.join(i18nc("@item separator between area names", ", ")));
}

QString AccountListModel::toggleOnlineText(const AccountRecord &record)
{
    return record.online ? i18nc("@action:button", "Work Offline") : i18nc("@action:button", "Work Online");
}

AccountListModel::AccountListModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

AccountListModel::~AccountListModel() = default;

void AccountListModel::setAccounts(const QList<AccountRecord> &accounts)
{
    beginResetModel();
    mAccounts = accounts;
    endResetModel();
}

void AccountListModel::updateAccount(const AccountRecord &record)
{
    const int row = rowOf(record.identifier);
    if (row < 0) {
        beginInsertRows({}, int(mAccounts.size()), int(mAccounts.size()));
        mAccounts.append(record);
        endInsertRows();
        return;
    }
    mAccounts[row] = record;
    Q_EMIT dataChanged(index(row, 0), index(row, ColumnCount - 1));
}

void AccountListModel::setOfflineLimit(const QString &identifier, const QString &limit)
{
    if (mOfflineLimits.value(identifier) == limit) {
        return;
    }
    if (limit.isEmpty()) {
        mOfflineLimits.remove(identifier);
    } else {
        mOfflineLimits.insert(identifier, limit);
    }
    if (const int row = rowOf(identifier); row >= 0) {
        Q_EMIT dataChanged(index(row, 0), index(row, ColumnCount - 1));
    }
}

QString AccountListModel::offlineLimit(const QString &identifier) const
{
    return mOfflineLimits.value(identifier);
}

void AccountListModel::setAccountColor(const QString &identifier, const QColor &color)
{
    if (mColors.value(identifier) == color) {
        return;
    }
    if (color.isValid()) {
        mColors.insert(identifier, color);
    } else {
        mColors.remove(identifier);
    }
    if (const int row = rowOf(identifier); row >= 0) {
        Q_EMIT dataChanged(index(row, NameColumn), index(row, NameColumn), {Qt::DecorationRole, AccountColorRole});
    }
}

void AccountListModel::setPendingChanges(const QString &identifier, qint64 count)
{
    if (mPendingChanges.value(identifier) == count) {
        return;
    }
    if (count > 0) {
        mPendingChanges.insert(identifier, count);
    } else {
        mPendingChanges.remove(identifier);
    }
    if (const int row = rowOf(identifier); row >= 0) {
        Q_EMIT dataChanged(index(row, StateColumn), index(row, StateColumn));
    }
}

QString AccountListModel::pendingChangesText(qint64 count)
{
    if (count <= 0) {
        return {};
    }
    return i18ncp("@item account state", "1 change waiting", "%1 changes waiting", count);
}

void AccountListModel::setLastSynced(const QString &identifier, const QDateTime &when)
{
    if (mLastSynced.value(identifier) == when) {
        return;
    }
    if (when.isValid()) {
        mLastSynced.insert(identifier, when);
    } else {
        mLastSynced.remove(identifier);
    }
    if (const int row = rowOf(identifier); row >= 0) {
        Q_EMIT dataChanged(index(row, LastSyncedColumn), index(row, LastSyncedColumn));
    }
}

void AccountListModel::setConflicts(const QString &identifier, const QList<ConflictReport::Conflict> &conflicts)
{
    if (mConflicts.value(identifier) == conflicts) {
        return;
    }
    if (conflicts.isEmpty()) {
        mConflicts.remove(identifier);
    } else {
        mConflicts.insert(identifier, conflicts);
    }
    if (const int row = rowOf(identifier); row >= 0) {
        Q_EMIT dataChanged(index(row, NameColumn), index(row, StateColumn));
    }
}

QList<ConflictReport::Conflict> AccountListModel::conflicts(const QString &identifier) const
{
    return mConflicts.value(identifier);
}

QString AccountListModel::conflictsText(qsizetype count)
{
    if (count <= 0) {
        return {};
    }
    return i18ncp("@item account state", "1 conflict", "%1 conflicts", count);
}

QString AccountListModel::conflictsReport(const QList<ConflictReport::Conflict> &conflicts)
{
    if (conflicts.isEmpty()) {
        return {};
    }
    QStringList titles;
    bool allKept = true;
    for (const ConflictReport::Conflict &conflict : conflicts) {
        const QString title = conflict.title.isEmpty() ? i18nc("@item an item without a title", "an item without a title")
                                                       : i18nc("@item a quoted item title", "“%1”", conflict.title);
        if (!titles.contains(title)) {
            titles.append(title);
        }
        allKept = allKept && conflict.kept;
    }
    const QString items = titles.join(i18nc("@item separator between item titles", ", "));
    if (allKept) {
        return i18ncp("@info %2 lists item titles",
                      "Changed here and on the server: %2. The server's version is shown, and yours was kept as a conflict copy next to it.",
                      "Changed here and on the server: %2. The server's versions are shown, and yours were kept as conflict copies next to them.",
                      conflicts.size(),
                      items);
    }
    return i18ncp("@info %2 lists item titles",
                  "Changed here and on the server: %2. The server's version is shown; yours could not be kept.",
                  "Changed here and on the server: %2. The server's versions are shown; not all of yours could be kept.",
                  conflicts.size(),
                  items);
}

void AccountListModel::removeAccount(const QString &identifier)
{
    mConflicts.remove(identifier);
    mPendingChanges.remove(identifier);
    mLastSynced.remove(identifier);
    mOfflineLimits.remove(identifier);
    mColors.remove(identifier);
    const int row = rowOf(identifier);
    if (row < 0) {
        return;
    }
    beginRemoveRows({}, row, row);
    mAccounts.removeAt(row);
    endRemoveRows();
}

void AccountListModel::setInactiveAreas(const QList<Feature> &areas)
{
    if (areas == mInactiveAreas) {
        return;
    }
    mInactiveAreas = areas;
    if (!mAccounts.isEmpty()) {
        Q_EMIT dataChanged(index(0, AreasColumn), index(int(mAccounts.size()) - 1, AreasColumn));
    }
}

const AccountRecord &AccountListModel::accountAt(int row) const
{
    return mAccounts.at(row);
}

int AccountListModel::rowOf(const QString &identifier) const
{
    for (int row = 0; row < mAccounts.size(); ++row) {
        if (mAccounts.at(row).identifier == identifier) {
            return row;
        }
    }
    return -1;
}

int AccountListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(mAccounts.size());
}

int AccountListModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QString AccountListModel::areasText(const QList<Feature> &areas) const
{
    QStringList names;
    for (const Feature area : areas) {
        const QString name = MainToolBarActions::featureName(area);
        names.append(mInactiveAreas.contains(area) ? i18nc("@item %1 is an area such as Calendar that is turned off or unavailable", "%1 (off)", name) : name);
    }
    return names.join(i18nc("@item separator between area names", ", "));
}

QVariant AccountListModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const AccountRecord &record = mAccounts.at(index.row());
    if (role == IdentifierRole) {
        return record.identifier;
    }
    const QString limit = mOfflineLimits.value(record.identifier);
    if (role == OfflineLimitRole) {
        return limit;
    }
    const QColor color = mColors.value(record.identifier);
    if (role == AccountColorRole) {
        return color;
    }
    const qint64 pending = mPendingChanges.value(record.identifier);
    if (role == PendingChangesRole) {
        return pending;
    }
    const QList<ConflictReport::Conflict> conflicts = mConflicts.value(record.identifier);
    if (role == ConflictsRole) {
        return int(conflicts.size());
    }
    const QDateTime lastSynced = mLastSynced.value(record.identifier);
    if (role == LastSyncedRole) {
        return lastSynced;
    }
    if (role == SortRole) {
        return index.column() == LastSyncedColumn ? QVariant(lastSynced) : data(index, Qt::DisplayRole);
    }
    const QList<Feature> areas = areasFor(record.mimeTypes);
    if (role == AreasRole) {
        QVariantList values;
        for (const Feature area : areas) {
            values.append(QVariant::fromValue(area));
        }
        return values;
    }
    switch (index.column()) {
    case NameColumn:
        switch (role) {
        case Qt::DisplayRole:
            return record.name;
        case Qt::DecorationRole:
            // The account's color, as its accordion header shows it, else the kind of account.
            return color.isValid() ? AccountColors::swatch(color) : record.icon;
        case Qt::ToolTipRole:
            return record.typeName;
        default:
            return {};
        }
    case AreasColumn:
        switch (role) {
        case Qt::DisplayRole:
            return areasText(areas);
        case Qt::ToolTipRole: {
            const bool anyOff = std::any_of(areas.cbegin(), areas.cend(), [this](Feature area) {
                return mInactiveAreas.contains(area);
            });
            return anyOff ? i18nc("@info:tooltip", "Areas that are off keep their accounts and data. Turn them on in Settings → Misc → Features.") : QVariant();
        }
        default:
            return {};
        }
    case StateColumn:
        switch (role) {
        case Qt::DisplayRole: {
            QString text = stateText(record);
            for (const QString &part : {pendingChangesText(pending), conflictsText(conflicts.size())}) {
                if (!part.isEmpty()) {
                    text = i18nc("@item account state, then how many changes wait or conflicts there were, such as: Offline · 3 changes waiting",
                                 "%1 · %2",
                                 text,
                                 part);
                }
            }
            return text;
        }
        case Qt::DecorationRole:
            if (!conflicts.isEmpty()) {
                return QIcon::fromTheme(u"dialog-warning"_s);
            }
            return limit.isEmpty() ? QVariant() : QVariant(QIcon::fromTheme(u"data-information"_s));
        case Qt::ToolTipRole: {
            QStringList lines;
            if (record.signInNeeded) {
                lines.append(i18nc("@info:tooltip", "Its server did not accept its sign-in. Choose Sign In Again to change the password or sign in."));
            }
            if (!record.statusMessage.isEmpty()) {
                lines.append(record.statusMessage);
            }
            if (!limit.isEmpty()) {
                lines.append(limit);
            }
            if (pending > 0) {
                lines.append(i18ncp("@info:tooltip",
                                    "One change made on this computer waits to be sent; it is kept and sent when the account is online.",
                                    "%1 changes made on this computer wait to be sent; they are kept and sent in order when the account is online.",
                                    pending));
            }
            if (!conflicts.isEmpty()) {
                lines.append(conflictsReport(conflicts));
            }
            return lines.isEmpty() ? QVariant() : QVariant(lines.join(u'\n'));
        }
        default:
            return {};
        }
    case LastSyncedColumn:
        switch (role) {
        case Qt::DisplayRole:
            return AccountSyncTracker::syncedWhenText(lastSynced);
        case Qt::ToolTipRole:
            return lastSynced.isValid() ? i18nc("@info:tooltip %1 is a sentence such as: Last synced 10:42",
                                                "%1, without an error. This is kept on this computer, so it shows offline too.",
                                                AccountSyncTracker::lastSyncedText(lastSynced))
                                        : QVariant();
        default:
            return {};
        }
    default:
        return {};
    }
}

QVariant AccountListModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }
    switch (section) {
    case NameColumn:
        return i18nc("@title:column", "Account");
    case AreasColumn:
        return i18nc("@title:column areas such as Mail and Calendar that an account serves", "Areas");
    case StateColumn:
        return i18nc("@title:column", "State");
    case LastSyncedColumn:
        return i18nc("@title:column when the account last synced without an error", "Last Synced");
    default:
        return {};
    }
}

#include "moc_accountlistmodel.cpp"
