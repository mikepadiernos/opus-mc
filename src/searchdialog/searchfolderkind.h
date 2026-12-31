/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

namespace KMail::SearchFolderKind
{
enum class Kind {
    /** Not a search folder: the dialog starts a new search on it. */
    NotSearchFolder,
    /** A search folder this dialog saved, with the rules it needs to edit it. */
    Editable,
    /** A search folder another program made: its results can be shown, but its search cannot be edited. */
    Foreign,
};

/**
 * Returns how the search dialog can treat @p collection. Only this dialog
 * stores the rules of a search with the search folder, so a search folder
 * without them was made by another program.
 */
[[nodiscard]] Kind of(const Akonadi::Collection &collection);
}
