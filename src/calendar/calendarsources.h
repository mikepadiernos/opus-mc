/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/ETMCalendar>

#include <KConfigGroup>

#include <QModelIndex>
#include <QObject>
#include <QSet>

class KCheckableProxyModel;
class QAbstractItemModel;

namespace KMail
{
class CalendarSourceFilterModel;
class LocalFirstProxyModel;

/**
 * The calendars or task lists of an Akonadi calendar, each with a check box
 * that shows or hides its entries in the views (#299, #303), and the user's
 * choices to hide a calendar or a whole account from the list.
 *
 * Every calendar starts checked. The choices are kept in the
 * CalendarWorkspace settings group, under keys that start with @p configKey,
 * such as `Calendars`, and survive a restart:
 *
 * - `<configKey>Unchecked`: calendars the user unchecked. Only a check box the
 *   user clicks changes this, so calendars that leave the model while Akonadi
 *   resyncs or shuts down keep their state.
 * - `<configKey>HiddenIds`: calendars hidden from the list and the views.
 * - `<configKey>HiddenAccounts`: accounts, by resource identifier, whose
 *   calendars are all hidden.
 *
 * A calendar added later shows up checked. Hiding never stops Akonadi from
 * syncing a calendar.
 */
class CalendarSources : public QObject
{
    Q_OBJECT
public:
    CalendarSources(const Akonadi::ETMCalendar::Ptr &calendar, const QString &configKey, const QString &mimeType, QObject *parent = nullptr);
    /**
     * Works on @p checkable, a check box model on Akonadi collections, and
     * keeps the choices in @p config. For tests and for callers that build
     * the collection model themselves.
     */
    CalendarSources(KCheckableProxyModel *checkable, const KConfigGroup &config, const QString &configKey, const QString &mimeType, QObject *parent = nullptr);
    ~CalendarSources() override;

    /** The sources as a tree of collections, for a view. */
    [[nodiscard]] QAbstractItemModel *model() const;

    /** Returns whether @p collection's entries are shown: checked and not hidden. */
    [[nodiscard]] bool isShown(const Akonadi::Collection &collection) const;

    [[nodiscard]] bool isCalendarHidden(const Akonadi::Collection &collection) const;
    /** Hides @p collection from the list and the views, or shows it again as it was. */
    void setCalendarHidden(const Akonadi::Collection &collection, bool hidden);

    [[nodiscard]] bool isAccountHidden(const QString &resource) const;
    /** Hides every calendar of the account @p resource, or shows them again as they were. */
    void setAccountHidden(const QString &resource, bool hidden);

    /** Hidden calendars by ID, and hidden accounts by resource, for a menu that shows them again. */
    [[nodiscard]] QSet<Akonadi::Collection::Id> hiddenCalendars() const;
    [[nodiscard]] QSet<QString> hiddenAccounts() const;

    /** Returns the collection with @p id if the source model has it, otherwise an invalid one. */
    [[nodiscard]] Akonadi::Collection collection(Akonadi::Collection::Id id) const;

Q_SIGNALS:
    /** Emitted when a calendar or an account is hidden or shown again. */
    void hiddenChanged();

private:
    void setUp(KCheckableProxyModel *checkable, const QString &mimeType);
    void loadChoices();
    void saveChoices();
    void applyChecks(const QModelIndex &parent, int first, int last);
    void applyAllChecks();
    [[nodiscard]] QModelIndex findCollection(Akonadi::Collection::Id id, const QModelIndex &parent = {}) const;

    /** Keeps the calendar, and so the check box model, alive as long as this. */
    Akonadi::ETMCalendar::Ptr mCalendarRef;
    KCheckableProxyModel *mCheckable = nullptr;
    KConfigGroup mConfig;
    const QString mConfigKey;
    CalendarSourceFilterModel *mFilter = nullptr;
    LocalFirstProxyModel *mLocalFirst = nullptr;
    QAbstractItemModel *mModel = nullptr;
};
} // namespace KMail
