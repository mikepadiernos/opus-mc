/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QString>

/**
 * The people on a message (docs/development/layout.md, "Message contacts and
 * recipient selection"): each From, Reply-To, To, and Cc address once, with
 * every role it has. Nothing here reads or writes an address book.
 */
namespace KMail::MessageContacts
{
enum Role {
    From = 1,
    ReplyTo = 2,
    To = 4,
    Cc = 8,
};

/** An address as a header lists it. */
struct Address {
    QString name;
    QString email;
    Role role = From;
};

struct Participant {
    QString name;
    QString email;
    /** Role flags, such as From | Cc. */
    int roles = 0;
};

/**
 * Returns @p addresses, in header order, with each email address once,
 * ignoring case, holding every role it has and the first name given.
 * Different addresses that share a name stay apart; entries without an
 * address are left out.
 */
[[nodiscard]] QList<Participant> participants(const QList<Address> &addresses);

/** Names @p roles, such as "From, Cc". */
[[nodiscard]] QString roleText(int roles);

/** Returns @p participant as a recipient, such as "Ada Lovelace <ada@example.org>", quoting the name when needed. */
[[nodiscard]] QString recipient(const Participant &participant);
}
