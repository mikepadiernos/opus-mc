/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "archivefoldernotice.h"

#include <KLocalizedString>

QString KMail::ArchiveFolderNotice::warning(const Source &source)
{
    if (!source.onServer) {
        return {};
    }
    if (source.online) {
        return i18nc("@info",
                     "This folder is on a mail server. Messages that reached the server since the folder was last checked are not archived, "
                     "so check it for new mail first. Message contents not stored on this computer are downloaded while archiving.");
    }
    return i18nc("@info",
                 "This folder is on a mail server, and its account is offline. Messages that reached the server since the folder was last "
                 "checked are not archived. If a message's contents are not stored on this computer, archiving stops with an error and "
                 "deletes nothing.");
}

QString KMail::ArchiveFolderNotice::deleteQuestion(const QString &folderName, const Source &source)
{
    if (source.onServer) {
        return i18nc("@info",
                     "After archiving, delete the folder \"%1\" and all its subfolders? They are also deleted on the mail server, "
                     "together with any messages that reached it since the folder was last checked, which are not in the archive.",
                     folderName);
    }
    return i18nc("@info", "After archiving, delete the folder \"%1\" and all its subfolders? Their messages will then be only in the archive.", folderName);
}
