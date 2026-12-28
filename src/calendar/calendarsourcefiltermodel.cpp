/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "calendarsourcefiltermodel.h"

#include <Akonadi/EntityTreeModel>

namespace KMail
{
CalendarSourceFilterModel::CalendarSourceFilterModel(const QString &mimeType, QObject *parent)
    : QSortFilterProxyModel(parent)
    , mMimeType(mimeType)
{
    // A calendar that arrives later, or changes account, is filtered too.
    setDynamicSortFilter(true);
    setRecursiveFilteringEnabled(false);
}

CalendarSourceFilterModel::~CalendarSourceFilterModel() = default;

bool CalendarSourceFilterModel::isSource(const Akonadi::Collection &collection) const
{
    return collection.isValid() && collection.contentMimeTypes().contains(mMimeType);
}

QSet<Akonadi::Collection::Id> CalendarSourceFilterModel::uncheckedCalendars() const
{
    return mUnchecked;
}

void CalendarSourceFilterModel::setUncheckedCalendars(const QSet<Akonadi::Collection::Id> &calendars)
{
    mUnchecked = calendars;
}

QSet<Akonadi::Collection::Id> CalendarSourceFilterModel::hiddenCalendars() const
{
    return mHiddenCalendars;
}

void CalendarSourceFilterModel::setHiddenCalendars(const QSet<Akonadi::Collection::Id> &calendars)
{
    if (calendars == mHiddenCalendars) {
        return;
    }
    mHiddenCalendars = calendars;
    invalidateRowsFilter();
}

bool CalendarSourceFilterModel::isCalendarHidden(Akonadi::Collection::Id calendar) const
{
    return mHiddenCalendars.contains(calendar);
}

void CalendarSourceFilterModel::setCalendarHidden(Akonadi::Collection::Id calendar, bool hidden)
{
    if (isCalendarHidden(calendar) == hidden) {
        return;
    }
    QSet<Akonadi::Collection::Id> calendars = mHiddenCalendars;
    if (hidden) {
        calendars.insert(calendar);
    } else {
        calendars.remove(calendar);
    }
    setHiddenCalendars(calendars);
    Q_EMIT hiddenChanged();
}

QSet<QString> CalendarSourceFilterModel::hiddenAccounts() const
{
    return mHiddenAccounts;
}

void CalendarSourceFilterModel::setHiddenAccounts(const QSet<QString> &accounts)
{
    if (accounts == mHiddenAccounts) {
        return;
    }
    mHiddenAccounts = accounts;
    invalidateRowsFilter();
}

bool CalendarSourceFilterModel::isAccountHidden(const QString &resource) const
{
    return mHiddenAccounts.contains(resource);
}

void CalendarSourceFilterModel::setAccountHidden(const QString &resource, bool hidden)
{
    if (resource.isEmpty() || isAccountHidden(resource) == hidden) {
        return;
    }
    QSet<QString> accounts = mHiddenAccounts;
    if (hidden) {
        accounts.insert(resource);
    } else {
        accounts.remove(resource);
    }
    setHiddenAccounts(accounts);
    Q_EMIT hiddenChanged();
}

bool CalendarSourceFilterModel::isShown(const Akonadi::Collection &collection) const
{
    return shouldBeChecked(collection);
}

bool CalendarSourceFilterModel::shouldBeChecked(const Akonadi::Collection &collection) const
{
    return !mUnchecked.contains(collection.id()) && !mHiddenCalendars.contains(collection.id()) && !mHiddenAccounts.contains(collection.resource());
}

bool CalendarSourceFilterModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (role == Qt::CheckStateRole && index.isValid()) {
        // The only path for a user's check box: record the choice before the
        // selection changes, so nothing else can be mistaken for one.
        const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        if (isSource(collection)) {
            const bool checked = static_cast<Qt::CheckState>(value.toInt()) == Qt::Checked;
            const bool changed = checked ? mUnchecked.remove(collection.id()) : !mUnchecked.contains(collection.id());
            if (!checked) {
                mUnchecked.insert(collection.id());
            }
            const bool result = QSortFilterProxyModel::setData(index, value, role);
            if (changed) {
                Q_EMIT uncheckedChanged();
            }
            return result;
        }
    }
    return QSortFilterProxyModel::setData(index, value, role);
}

Qt::ItemFlags CalendarSourceFilterModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags result = QSortFilterProxyModel::flags(index);
    if (index.isValid() && !isSource(index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>())) {
        result &= ~Qt::ItemIsUserCheckable;
    }
    return result;
}

QVariant CalendarSourceFilterModel::data(const QModelIndex &index, int role) const
{
    if (role == Qt::CheckStateRole && index.isValid()
        && !isSource(QSortFilterProxyModel::data(index, Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>())) {
        return {};
    }
    return QSortFilterProxyModel::data(index, role);
}

bool CalendarSourceFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    if (!collection.isValid()) {
        return true;
    }
    if (mHiddenAccounts.contains(collection.resource())) {
        return false;
    }
    return !mHiddenCalendars.contains(collection.id());
}
} // namespace KMail

#include "moc_calendarsourcefiltermodel.cpp"
