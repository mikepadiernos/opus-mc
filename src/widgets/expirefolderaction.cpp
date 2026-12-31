/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "expirefolderaction.h"

#include <KLocalizedString>

using namespace Qt::Literals::StringLiterals;

QString KMail::ExpireFolderAction::text()
{
    return i18nc("@action", "E&xpire Old Messages Now");
}

bool KMail::ExpireFolderAction::canExpire(const Akonadi::Collection &folder, qint64 messageCount)
{
    if (!folder.isValid() || messageCount <= 0) {
        return false;
    }
    if (!folder.contentMimeTypes().contains(u"message/rfc822"_s)) {
        return false;
    }
    if (folder.isVirtual() || folder.resource() == "akonadi_search_resource"_L1) {
        return false;
    }
    return folder.rights().testFlag(Akonadi::Collection::CanDeleteItem);
}
