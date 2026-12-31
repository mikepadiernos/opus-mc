/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "contactmenuactions.h"

namespace KMail::ContactMenuActions
{
Action contactAction(std::optional<Akonadi::Collection::Rights> rights)
{
    return rights && (*rights & Akonadi::Collection::CanChangeItem) ? Action::EditContact : Action::ShowContact;
}

QList<Action> addressActions(int matches, std::optional<Akonadi::Collection::Rights> rights)
{
    if (matches <= 0) {
        return {Action::AddToAddressBook, Action::AddToExistingContact};
    }
    if (matches == 1) {
        return {contactAction(rights)};
    }
    return {Action::OpenInAddressBook};
}
}
