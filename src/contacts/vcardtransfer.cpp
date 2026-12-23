/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "vcardtransfer.h"

#include <KContacts/VCardConverter>

namespace KMail::VCardTransfer
{
Parsed parse(const QByteArray &data)
{
    Parsed parsed;
    KContacts::VCardConverter converter;
    const KContacts::Addressee::List contacts = converter.parseVCards(data);
    for (const KContacts::Addressee &contact : contacts) {
        if (contact.realName().trimmed().isEmpty() && contact.formattedName().trimmed().isEmpty() && contact.emails().isEmpty()
            && contact.organization().trimmed().isEmpty()) {
            ++parsed.skipped;
            continue;
        }
        parsed.contacts.append(contact);
    }
    return parsed;
}

QByteArray write(const KContacts::Addressee::List &contacts)
{
    KContacts::VCardConverter converter;
    return converter.exportVCards(contacts, KContacts::VCardConverter::v3_0);
}
}
