/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "contacthandoffs.h"

#include <KContacts/PhoneNumber>

namespace KMail::ContactHandoffs
{
QString emailRecipient(const KContacts::Addressee &contact)
{
    if (contact.preferredEmail().isEmpty()) {
        return {};
    }
    // The name is quoted where an address needs it.
    return contact.fullEmail();
}

QString phoneNumber(const KContacts::Addressee &contact)
{
    const KContacts::PhoneNumber preferred = contact.phoneNumber(KContacts::PhoneNumber::Pref);
    if (!preferred.number().trimmed().isEmpty()) {
        return preferred.number().trimmed();
    }
    const KContacts::PhoneNumber::List numbers = contact.phoneNumbers();
    for (const KContacts::PhoneNumber &number : numbers) {
        if (!number.number().trimmed().isEmpty()) {
            return number.number().trimmed();
        }
    }
    return {};
}
}
