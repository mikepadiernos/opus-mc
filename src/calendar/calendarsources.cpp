/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "calendarsources.h"
#include "accounts/localfirstproxymodel.h"
#include "accounts/localsources.h"
#include "sourcelabelmodel.h"

#include <Akonadi/AgentManager>
#include <Akonadi/EntityMimeTypeFilterModel>
#include <Akonadi/EntityTreeModel>

#include <KCheckableProxyModel>
#include <KConfigGroup>
#include <KSharedConfig>

#include <QItemSelectionModel>

#include <functional>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto configGroupName = "CalendarWorkspace"_L1;
}

CalendarSources::CalendarSources(const Akonadi::ETMCalendar::Ptr &calendar, const QString &configKey, const QString &mimeType, QObject *parent)
    : QObject(parent)
    , mCalendar(calendar)
    , mConfigKey(configKey)
    , mMimeType(mimeType)
{
    const QList<qint64> hidden = KSharedConfig::openConfig()->group(configGroupName).readEntry(mConfigKey, QList<qint64>());
    mHidden = QSet<Akonadi::Collection::Id>(hidden.cbegin(), hidden.cend());

    // Only checked collections feed the calendar.
    mCalendar->setCollectionFilteringEnabled(true);
    KCheckableProxyModel *checkable = mCalendar->checkableProxyModel();
    auto collections = new Akonadi::EntityMimeTypeFilterModel(this);
    collections->setSourceModel(checkable);
    collections->addMimeTypeInclusionFilter(Akonadi::Collection::mimeType());
    collections->setHeaderGroup(Akonadi::EntityTreeModel::CollectionTreeHeaders);
    // Read-only calendars say so, and each names its account (#359).
    auto labels = new SourceLabelModel(
        mMimeType,
        [](const QString &resource) {
            const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(resource);
            return instance.isValid() ? instance.name() : QString();
        },
        this);
    labels->setSourceModel(collections);
    // Local Calendar first, as Local Folders is in Mail (#456).
    auto localFirst = new LocalFirstProxyModel(this);
    localFirst->setSourceModel(labels);
    localFirst->setLocalResource(LocalSources::identifier(LocalSources::Kind::Calendar));
    connect(LocalSources::self(), &LocalSources::ready, localFirst, [localFirst](LocalSources::Kind kind, const QString &identifier) {
        if (kind == LocalSources::Kind::Calendar) {
            localFirst->setLocalResource(identifier);
        }
    });
    mModel = localFirst;
    connect(checkable, &QAbstractItemModel::rowsInserted, this, &CalendarSources::checkNew);
    connect(checkable->selectionModel(), &QItemSelectionModel::selectionChanged, this, &CalendarSources::saveHidden);
    if (checkable->rowCount() > 0) {
        checkNew({}, 0, checkable->rowCount() - 1);
    }
}

CalendarSources::~CalendarSources() = default;

QAbstractItemModel *CalendarSources::model() const
{
    return mModel;
}

bool CalendarSources::isShown(const Akonadi::Collection &collection) const
{
    return !mHidden.contains(collection.id());
}

void CalendarSources::checkNew(const QModelIndex &parent, int first, int last)
{
    KCheckableProxyModel *checkable = mCalendar->checkableProxyModel();
    QItemSelection shown;
    for (int row = first; row <= last; ++row) {
        const QModelIndex index = checkable->index(row, 0, parent);
        const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        if (collection.isValid() && !mHidden.contains(collection.id())) {
            shown.select(index, index);
        }
        if (checkable->rowCount(index) > 0) {
            checkNew(index, 0, checkable->rowCount(index) - 1);
        }
    }
    if (!shown.isEmpty()) {
        mApplying = true;
        checkable->selectionModel()->select(shown, QItemSelectionModel::Select);
        mApplying = false;
    }
}

void CalendarSources::saveHidden()
{
    if (mApplying) {
        return;
    }
    // Hidden means listed but unchecked; collections not loaded yet keep their saved state.
    KCheckableProxyModel *checkable = mCalendar->checkableProxyModel();
    const QItemSelectionModel *selection = checkable->selectionModel();
    const std::function<void(const QModelIndex &)> visit = [&](const QModelIndex &parent) {
        for (int row = 0; row < checkable->rowCount(parent); ++row) {
            const QModelIndex index = checkable->index(row, 0, parent);
            const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
            if (collection.isValid() && collection.contentMimeTypes().contains(mMimeType)) {
                if (selection->isSelected(index)) {
                    mHidden.remove(collection.id());
                } else {
                    mHidden.insert(collection.id());
                }
            }
            visit(index);
        }
    };
    visit({});
    KConfigGroup group = KSharedConfig::openConfig()->group(configGroupName);
    group.writeEntry(mConfigKey, QList<qint64>(mHidden.cbegin(), mHidden.cend()));
    group.sync();
}
} // namespace KMail

#include "moc_calendarsources.cpp"
