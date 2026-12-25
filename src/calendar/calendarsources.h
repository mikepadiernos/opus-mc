/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/ETMCalendar>

#include <QObject>
#include <QSet>

class QAbstractItemModel;
class QModelIndex;

namespace KMail
{
/**
 * The calendars or task lists of an Akonadi calendar, each with a checkbox
 * that shows or hides its entries (#299, #303). Every one starts checked; the
 * ones the user unchecks are kept under @p configKey in the CalendarWorkspace
 * settings group, so the choice survives a restart and a calendar added later
 * shows up checked.
 */
class CalendarSources : public QObject
{
    Q_OBJECT
public:
    CalendarSources(const Akonadi::ETMCalendar::Ptr &calendar, const QString &configKey, const QString &mimeType, QObject *parent = nullptr);
    ~CalendarSources() override;

    /** The sources as a tree of collections, for a view. */
    [[nodiscard]] QAbstractItemModel *model() const;

    /** Returns whether @p collection is shown. */
    [[nodiscard]] bool isShown(const Akonadi::Collection &collection) const;

private:
    void checkNew(const QModelIndex &parent, int first, int last);
    void saveHidden();

    const Akonadi::ETMCalendar::Ptr mCalendar;
    const QString mConfigKey;
    const QString mMimeType;
    QAbstractItemModel *mModel = nullptr;
    QSet<Akonadi::Collection::Id> mHidden;
    bool mApplying = false;
};
} // namespace KMail
