/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "calendarsources.h"
#include "accounts/localfirstproxymodel.h"
#include "accounts/localsources.h"
#include "calendarsourcefiltermodel.h"
#include "sourcelabelmodel.h"

#include <Akonadi/AgentManager>
#include <Akonadi/EntityMimeTypeFilterModel>
#include <Akonadi/EntityTreeModel>

#include <KCheckableProxyModel>
#include <KSharedConfig>

#include <QItemSelectionModel>

#include <algorithm>
#include <functional>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto configGroupName = "CalendarWorkspace"_L1;

template<typename T>
QList<T> sorted(const QSet<T> &set)
{
    QList<T> list(set.cbegin(), set.cend());
    std::sort(list.begin(), list.end());
    return list;
}
}

CalendarSources::CalendarSources(const Akonadi::ETMCalendar::Ptr &calendar, const QString &configKey, const QString &mimeType, QObject *parent)
    : QObject(parent)
    , mCalendarRef(calendar)
    , mConfig(KSharedConfig::openConfig()->group(configGroupName))
    , mConfigKey(configKey)
{
    // Only checked collections feed the calendar.
    calendar->setCollectionFilteringEnabled(true);
    setUp(calendar->checkableProxyModel(), mimeType);
}

CalendarSources::CalendarSources(KCheckableProxyModel *checkable,
                                 const KConfigGroup &config,
                                 const QString &configKey,
                                 const QString &mimeType,
                                 QObject *parent)
    : QObject(parent)
    , mConfig(config)
    , mConfigKey(configKey)
{
    setUp(checkable, mimeType);
}

CalendarSources::~CalendarSources() = default;

void CalendarSources::setUp(KCheckableProxyModel *checkable, const QString &mimeType)
{
    mCheckable = checkable;
    mFilter = new CalendarSourceFilterModel(mimeType, this);
    loadChoices();

    auto collections = new Akonadi::EntityMimeTypeFilterModel(this);
    collections->setSourceModel(checkable);
    collections->addMimeTypeInclusionFilter(Akonadi::Collection::mimeType());
    collections->setHeaderGroup(Akonadi::EntityTreeModel::CollectionTreeHeaders);
    // Records the user's check boxes and leaves hidden calendars and accounts out.
    mFilter->setSourceModel(collections);
    // Read-only calendars say so, and each names its account (#359).
    auto labels = new SourceLabelModel(
        mimeType,
        [](const QString &resource) {
            const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(resource);
            return instance.isValid() ? instance.name() : QString();
        },
        this);
    labels->setSourceModel(mFilter);
    // Local Calendar first, as Local Folders is in Mail (#456).
    mLocalFirst = new LocalFirstProxyModel(this);
    mLocalFirst->setSourceModel(labels);
    mLocalFirst->setLocalResource(LocalSources::identifier(LocalSources::Kind::Calendar));
    connect(LocalSources::self(), &LocalSources::ready, mLocalFirst, [this](LocalSources::Kind kind, const QString &identifier) {
        if (kind == LocalSources::Kind::Calendar) {
            mLocalFirst->setLocalResource(identifier);
        }
    });
    mModel = mLocalFirst;

    connect(mFilter, &CalendarSourceFilterModel::uncheckedChanged, this, &CalendarSources::saveChoices);
    connect(mFilter, &CalendarSourceFilterModel::hiddenChanged, this, [this]() {
        // A hidden calendar's entries leave the views; one shown again comes back as it was.
        applyAllChecks();
        saveChoices();
        Q_EMIT hiddenChanged();
    });
    connect(checkable, &QAbstractItemModel::rowsInserted, this, &CalendarSources::applyChecks);
    connect(checkable, &QAbstractItemModel::modelReset, this, &CalendarSources::applyAllChecks);
    applyAllChecks();
}

void CalendarSources::loadChoices()
{
    const QString uncheckedKey = mConfigKey + "Unchecked"_L1;
    const QString hiddenKey = mConfigKey + "HiddenIds"_L1;
    const QString accountsKey = mConfigKey + "HiddenAccounts"_L1;
    // Earlier versions kept the unchecked calendars under "Hidden" + key, and a
    // calendar that left the model while Akonadi resynced or shut down was saved
    // as unchecked, so that list mostly holds calendars nobody unchecked. Start
    // over with every calendar checked rather than keep repeating the damage.
    const QString legacyKey = "Hidden"_L1 + mConfigKey;
    if (mConfig.hasKey(legacyKey)) {
        mConfig.deleteEntry(legacyKey);
        mConfig.sync();
    }

    const QList<qint64> unchecked = mConfig.readEntry(uncheckedKey, QList<qint64>());
    mFilter->setUncheckedCalendars(QSet<Akonadi::Collection::Id>(unchecked.cbegin(), unchecked.cend()));
    const QList<qint64> hidden = mConfig.readEntry(hiddenKey, QList<qint64>());
    mFilter->setHiddenCalendars(QSet<Akonadi::Collection::Id>(hidden.cbegin(), hidden.cend()));
    const QStringList accounts = mConfig.readEntry(accountsKey, QStringList());
    mFilter->setHiddenAccounts(QSet<QString>(accounts.cbegin(), accounts.cend()));
}

void CalendarSources::saveChoices()
{
    mConfig.writeEntry(mConfigKey + "Unchecked"_L1, sorted(mFilter->uncheckedCalendars()));
    mConfig.writeEntry(mConfigKey + "HiddenIds"_L1, sorted(mFilter->hiddenCalendars()));
    mConfig.writeEntry(mConfigKey + "HiddenAccounts"_L1, QStringList(sorted(mFilter->hiddenAccounts())));
    mConfig.sync();
}

void CalendarSources::applyChecks(const QModelIndex &parent, int first, int last)
{
    // The selection model works on the check box model's source, so every
    // index is mapped there before it is read or changed.
    QItemSelectionModel *selection = mCheckable->selectionModel();
    QItemSelection select;
    QItemSelection deselect;
    const std::function<void(const QModelIndex &, int, int)> visit = [&](const QModelIndex &under, int from, int to) {
        for (int row = from; row <= to; ++row) {
            const QModelIndex index = mCheckable->index(row, 0, under);
            const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
            if (mFilter->isSource(collection)) {
                const QModelIndex source = mCheckable->mapToSource(index);
                const bool wanted = mFilter->shouldBeChecked(collection);
                if (wanted != selection->isSelected(source)) {
                    (wanted ? select : deselect).select(source, source);
                }
            }
            if (const int children = mCheckable->rowCount(index); children > 0) {
                visit(index, 0, children - 1);
            }
        }
    };
    visit(parent, first, last);
    if (select.isEmpty() && deselect.isEmpty()) {
        return;
    }
    if (!select.isEmpty()) {
        selection->select(select, QItemSelectionModel::Select);
    }
    if (!deselect.isEmpty()) {
        selection->select(deselect, QItemSelectionModel::Deselect);
    }
}

void CalendarSources::applyAllChecks()
{
    if (const int rows = mCheckable->rowCount(); rows > 0) {
        applyChecks({}, 0, rows - 1);
    }
}

QAbstractItemModel *CalendarSources::model() const
{
    return mModel;
}

bool CalendarSources::isShown(const Akonadi::Collection &collection) const
{
    return mFilter->isShown(collection);
}

bool CalendarSources::isCalendarHidden(const Akonadi::Collection &collection) const
{
    return mFilter->isCalendarHidden(collection.id());
}

void CalendarSources::setCalendarHidden(const Akonadi::Collection &collection, bool hidden)
{
    if (collection.isValid()) {
        mFilter->setCalendarHidden(collection.id(), hidden);
    }
}

bool CalendarSources::isAccountHidden(const QString &resource) const
{
    return mFilter->isAccountHidden(resource);
}

void CalendarSources::setAccountHidden(const QString &resource, bool hidden)
{
    mFilter->setAccountHidden(resource, hidden);
}

QSet<Akonadi::Collection::Id> CalendarSources::hiddenCalendars() const
{
    return mFilter->hiddenCalendars();
}

QSet<QString> CalendarSources::hiddenAccounts() const
{
    return mFilter->hiddenAccounts();
}

QModelIndex CalendarSources::findCollection(Akonadi::Collection::Id id, const QModelIndex &parent) const
{
    for (int row = 0; row < mCheckable->rowCount(parent); ++row) {
        const QModelIndex index = mCheckable->index(row, 0, parent);
        if (index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>().id() == id) {
            return index;
        }
        if (const QModelIndex found = findCollection(id, index); found.isValid()) {
            return found;
        }
    }
    return {};
}

Akonadi::Collection CalendarSources::collection(Akonadi::Collection::Id id) const
{
    return findCollection(id).data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
}
} // namespace KMail

#include "moc_calendarsources.cpp"
