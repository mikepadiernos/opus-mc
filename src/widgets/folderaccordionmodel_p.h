/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "accentfoldericon.h"

#include <Akonadi/Collection>
#include <Akonadi/CollectionStatistics>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/SpecialMailCollections>
#include <KLocalizedString>
#include <QLocale>
#include <QSortFilterProxyModel>

namespace KMail
{
enum class SectionKind {
    Unified,
    Snoozed,
    Local,
    Account,
};

inline SectionKind sectionKind(const QModelIndex &index)
{
    const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    if (collection.resource() == QLatin1StringView("akonadi_unifiedmailbox_agent")) {
        return SectionKind::Unified;
    }
    if (collection.resource() == QLatin1StringView("akonadi_snooze_agent")) {
        return SectionKind::Snoozed;
    }
    if (Akonadi::SpecialMailCollections::specialCollectionType(collection) == Akonadi::SpecialMailCollections::Root) {
        return SectionKind::Local;
    }
    return SectionKind::Account;
}

inline QString sectionKey(const QModelIndex &index)
{
    return QString::number(index.data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong());
}

/** The section's identifier for visibility choices: "unified", "snoozed", "local", or "account:" and its key. */
inline QString sectionId(const QModelIndex &index)
{
    switch (sectionKind(index)) {
    case SectionKind::Unified:
        return QStringLiteral("unified");
    case SectionKind::Snoozed:
        return QStringLiteral("snoozed");
    case SectionKind::Local:
        return QStringLiteral("local");
    case SectionKind::Account:
        break;
    }
    return QStringLiteral("account:") + sectionKey(index);
}

class FolderAccordionModel final : public QSortFilterProxyModel
{
public:
    explicit FolderAccordionModel(QObject *parent)
        : QSortFilterProxyModel(parent)
    {
    }

    void updatePresentation(bool enabled, const QStringList &order)
    {
        if (accordion == enabled && accountOrder == order && sortColumn() == 0) {
            return;
        }
        accordion = enabled;
        accountOrder = order;
        invalidate();
        QSortFilterProxyModel::sort(0);
    }

    void sort(int column, Qt::SortOrder order) override
    {
        sourceModel()->sort(column, order);
        QSortFilterProxyModel::sort(0);
    }

    QVariant data(const QModelIndex &index, int role) const override
    {
        const QVariant value = QSortFilterProxyModel::data(index, role);
        if (role != Qt::DecorationRole || value.typeId() != QMetaType::QIcon) {
            return value;
        }
        return AccentFolderIcon::followAccent(value.value<QIcon>());
    }

    QString countsText(QModelIndex index) const
    {
        // Account totals must not shrink when the visible folder list is filtered.
        while (const auto proxy = qobject_cast<const QAbstractProxyModel *>(index.model())) {
            index = proxy->mapToSource(index);
        }
        const auto counts = collectionCounts(index);
        if (!counts.available) {
            return i18nc("@info:status folder counts are not loaded", "(unknown)");
        }
        if (counts.total == 0 && counts.unread == 0) {
            return i18nc("@info:status empty folder counts", "(0)");
        }
        return i18nc("@info:status unread messages + total messages", "(%1 + %2)", QLocale().toString(counts.unread), QLocale().toString(counts.total));
    }

    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override
    {
        if (!accordion || left.parent().isValid()) {
            return left.row() < right.row();
        }
        const auto leftKind = sectionKind(left);
        const auto rightKind = sectionKind(right);
        if (leftKind != rightKind) {
            return leftKind < rightKind;
        }
        if (leftKind == SectionKind::Account) {
            return accountLessThan(left, right);
        }
        return left.row() < right.row();
    }

private:
    struct Counts {
        qint64 unread = 0;
        qint64 total = 0;
        bool available = true;
    };

    static Counts collectionCounts(const QModelIndex &index)
    {
        Counts counts;
        const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        if (collection.contentMimeTypes().contains(QLatin1StringView("message/rfc822"))) {
            const auto statistics = collection.statistics();
            counts.available = statistics.unreadCount() >= 0 && statistics.count() >= 0;
            if (counts.available) {
                counts.unread = statistics.unreadCount();
                counts.total = statistics.count();
            }
        }
        for (int row = 0; row < index.model()->rowCount(index); ++row) {
            const auto child = collectionCounts(index.model()->index(row, 0, index));
            counts.available &= child.available;
            counts.unread += child.unread;
            counts.total += child.total;
        }
        return counts;
    }

    bool accountLessThan(const QModelIndex &left, const QModelIndex &right) const
    {
        const int leftOrder = accountOrder.indexOf(sectionKey(left));
        const int rightOrder = accountOrder.indexOf(sectionKey(right));
        if (leftOrder == rightOrder) {
            return left.row() < right.row();
        }
        if (leftOrder < 0 || rightOrder < 0) {
            return rightOrder < 0;
        }
        return leftOrder < rightOrder;
    }

    bool accordion = false;
    QStringList accountOrder;
};
}
