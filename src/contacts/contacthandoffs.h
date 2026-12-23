/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KContacts/Addressee>

#include <QString>

/** What Contacts hands to Mail and the clipboard for a contact (#345). */
namespace KMail::ContactHandoffs
{
/**
 * Returns the contact's preferred address with its name, such as
 * "Ada Lovelace <ada@example.org>", or an empty string when it has none.
 */
[[nodiscard]] QString emailRecipient(const KContacts::Addressee &contact);

/** Returns the contact's preferred phone number, else its first one, or an empty string. */
[[nodiscard]] QString phoneNumber(const KContacts::Addressee &contact);
}
