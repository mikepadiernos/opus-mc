/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KContacts/Addressee>

#include <QByteArray>

/** Moving contacts in and out as vCard files (#347). */
namespace KMail::VCardTransfer
{
struct Parsed {
    KContacts::Addressee::List contacts;
    /** Entries left out because they have neither a name nor an address. */
    int skipped = 0;
};

/** Reads the contacts of a vCard file, of any vCard version KDE reads. */
[[nodiscard]] Parsed parse(const QByteArray &data);

/** Writes @p contacts as vCard 3.0, which most apps and Nextcloud read. */
[[nodiscard]] QByteArray write(const KContacts::Addressee::List &contacts);
}
