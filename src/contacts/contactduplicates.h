/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KContacts/Addressee>
#include <KContacts/ContactGroup>

#include <QList>

/**
 * Duplicate contacts (#518): which contacts of an address book look like the
 * same person, and one contact with the details of several. Nothing here
 * changes an address book; the workspace saves the result after asking.
 */
namespace KMail::ContactDuplicates
{
enum Reason {
    SameEmail = 1,
    SamePhone = 2,
    SameName = 4,
};

struct Group {
    /** Positions in the list given, in list order. */
    QList<int> members;
    /** Why they match, as Reason flags. */
    int reasons = 0;
};

/**
 * Returns the sets of @p contacts that share an email address (ignoring
 * case), a phone number (its last nine digits, for numbers of seven or more),
 * or a name (ignoring case, punctuation, and word order). Contacts that each
 * match a third are one set.
 */
[[nodiscard]] QList<Group> find(const KContacts::Addressee::List &contacts);

/** Returns which of @p members has the most details, the first of them when several do. */
[[nodiscard]] int mostComplete(const KContacts::Addressee::List &contacts, const QList<int> &members);

/**
 * Returns @p kept with the addresses, numbers, links, and tags of @p others
 * added, its empty fields filled from them, and their notes appended.
 */
[[nodiscard]] KContacts::Addressee merged(const KContacts::Addressee &kept, const KContacts::Addressee::List &others);

/** A contact as a group refers to it: its item's id and, when known, its UID. */
struct Reference {
    QString id;
    QString uid;
};

/**
 * Makes @p group's references to any of @p removed refer to @p kept instead,
 * each once, keeping their chosen email addresses; returns whether it changed.
 */
bool redirect(KContacts::ContactGroup &group, const QList<Reference> &removed, const Reference &kept);
}
