/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "searchfolderresult.h"

#include <Akonadi/PersistentSearchAttribute>

bool KMail::SearchFolderResult::isUsable(const Akonadi::Collection &folder)
{
    return folder.isValid() && folder.hasAttribute<Akonadi::PersistentSearchAttribute>();
}
