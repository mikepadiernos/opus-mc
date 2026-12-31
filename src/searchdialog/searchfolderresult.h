/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

namespace KMail::SearchFolderResult
{
/**
 * Returns whether @p folder, as a finished search folder job returned it, can
 * be saved as the last search: it is valid and holds a persistent search.
 */
[[nodiscard]] bool isUsable(const Akonadi::Collection &folder);
}
