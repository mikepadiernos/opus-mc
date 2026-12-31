/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "searchfolderkind.h"
#include "searchdescriptionattribute.h"

#include <Akonadi/PersistentSearchAttribute>

KMail::SearchFolderKind::Kind KMail::SearchFolderKind::of(const Akonadi::Collection &collection)
{
    if (!collection.hasAttribute<Akonadi::PersistentSearchAttribute>()) {
        return Kind::NotSearchFolder;
    }
    return collection.hasAttribute<Akonadi::SearchDescriptionAttribute>() ? Kind::Editable : Kind::Foreign;
}
