/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

#include <QSet>
#include <QSortFilterProxyModel>
#include <QString>

namespace KMail
{
/**
 * Sits on the checkable collection model of an Akonadi calendar and owns the
 * user's choices about calendars or task lists.
 *
 * - **Unchecked**: a calendar the user unchecked. Only a check box the user
 *   clicks changes this (setData() with Qt::CheckStateRole). Rows that leave
 *   the model, such as while Akonadi resyncs an account or shuts down, are
 *   never recorded as unchecked; the selection model deselects them before
 *   they go, and saving that is what reset the choices before.
 * - **Hidden calendars**: left out of the list and, like unchecked ones, out
 *   of the views. Akonadi keeps syncing them. Hiding does not change the
 *   check box, so showing a calendar again restores it as it was.
 * - **Hidden accounts**: every calendar of the account's resource is hidden,
 *   and the account's row with them.
 *
 * The rows carry Akonadi collections under EntityTreeModel::CollectionRole.
 * Only collections whose content includes the model's MIME type are choices;
 * an account's own row is not.
 */
class CalendarSourceFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit CalendarSourceFilterModel(const QString &mimeType, QObject *parent = nullptr);
    ~CalendarSourceFilterModel() override;

    /** Returns whether @p collection holds this model's entries, such as events. */
    [[nodiscard]] bool isSource(const Akonadi::Collection &collection) const;

    [[nodiscard]] QSet<Akonadi::Collection::Id> uncheckedCalendars() const;
    void setUncheckedCalendars(const QSet<Akonadi::Collection::Id> &calendars);

    [[nodiscard]] QSet<Akonadi::Collection::Id> hiddenCalendars() const;
    void setHiddenCalendars(const QSet<Akonadi::Collection::Id> &calendars);
    [[nodiscard]] bool isCalendarHidden(Akonadi::Collection::Id calendar) const;
    void setCalendarHidden(Akonadi::Collection::Id calendar, bool hidden);

    [[nodiscard]] QSet<QString> hiddenAccounts() const;
    void setHiddenAccounts(const QSet<QString> &accounts);
    [[nodiscard]] bool isAccountHidden(const QString &resource) const;
    void setAccountHidden(const QString &resource, bool hidden);

    /** Returns whether @p collection's entries feed the views: checked and not hidden. */
    [[nodiscard]] bool isShown(const Akonadi::Collection &collection) const;

    /**
     * Returns whether @p collection should be checked in the source model:
     * not unchecked by the user and not hidden. Collections the model has not
     * seen yet are checked unless a choice says otherwise.
     */
    [[nodiscard]] bool shouldBeChecked(const Akonadi::Collection &collection) const;

    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    /** An account's own row holds no entries, so it has no check box. */
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex &index) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

Q_SIGNALS:
    /** Emitted when the user checks or unchecks a calendar. */
    void uncheckedChanged();
    /** Emitted when a calendar or an account is hidden or shown again. */
    void hiddenChanged();

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    const QString mMimeType;
    QSet<Akonadi::Collection::Id> mUnchecked;
    QSet<Akonadi::Collection::Id> mHiddenCalendars;
    QSet<QString> mHiddenAccounts;
};
} // namespace KMail
