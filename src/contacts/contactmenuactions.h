/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

#include <QList>

#include <optional>

/** Which contact actions the message view's address menu offers (#604). */
namespace KMail::ContactMenuActions
{
enum class Action {
    AddToAddressBook,
    AddToExistingContact,
    EditContact,
    ShowContact,
    OpenInAddressBook,
};

/**
 * Returns EditContact when @p rights allow changing contacts, else
 * ShowContact. Rights not known yet, or not readable, give ShowContact.
 */
[[nodiscard]] Action contactAction(std::optional<Akonadi::Collection::Rights> rights);

/**
 * Returns the contact actions for an address that matched @p matches
 * contacts, in menu order. @p rights belong to the address book of a single
 * match and are ignored otherwise.
 */
[[nodiscard]] QList<Action> addressActions(int matches, std::optional<Akonadi::Collection::Rights> rights);
}
