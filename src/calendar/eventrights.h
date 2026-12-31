/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

#include <KLocalizedString>

#include <QString>

/**
 * Whether an event's calendar lets it be changed or deleted, and why not
 * (#602), so Edit… and Delete… are offered only where saving can work.
 */
namespace KMail::EventRights
{
enum class Action {
    Change,
    Delete,
};

/**
 * Returns why the events of @p calendar, in the account named @p account,
 * cannot take @p action, or an empty string when they can.
 */
[[nodiscard]] inline QString refusal(const Akonadi::Collection &calendar, const QString &account, Action action)
{
    if (!calendar.isValid()) {
        return i18nc("@info:tooltip", "The event's calendar has not loaded yet.");
    }
    const Akonadi::Collection::Rights rights = calendar.rights();
    if (rights & (action == Action::Change ? Akonadi::Collection::CanChangeItem : Akonadi::Collection::CanDeleteItem)) {
        return {};
    }
    const QString name = calendar.displayName();
    const QString where = account.isEmpty() || account == name ? i18nc("@info:tooltip %1 is a calendar", "“%1”", name)
                                                               : i18nc("@info:tooltip %1 is a calendar, %2 its account", "“%1” in %2", name, account);
    const bool readOnly = !(rights & (Akonadi::Collection::CanChangeItem | Akonadi::Collection::CanDeleteItem));
    if (readOnly) {
        return action == Action::Change ? i18nc("@info:tooltip %1 is a calendar and its account", "%1 is read-only, so its events cannot be changed.", where)
                                        : i18nc("@info:tooltip %1 is a calendar and its account", "%1 is read-only, so its events cannot be deleted.", where);
    }
    return action == Action::Change ? i18nc("@info:tooltip %1 is a calendar and its account", "%1 does not allow changing its events.", where)
                                    : i18nc("@info:tooltip %1 is a calendar and its account", "%1 does not allow deleting its events.", where);
}
}
