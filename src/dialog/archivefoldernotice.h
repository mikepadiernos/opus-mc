/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QString>

/**
 * Texts the Archive Folder dialog shows about what an archive holds and what
 * deleting after archiving removes.
 *
 * MailCommon::BackupJob archives the messages Akonadi has already listed for
 * each folder; it does not check the server for new ones first. It then fetches
 * each message's full contents, which an online account downloads when they are
 * not stored on this computer and an offline account cannot, so archiving stops
 * with an error and deletes nothing.
 */
namespace KMail::ArchiveFolderNotice
{
struct Source {
    /** The folder belongs to an account that keeps mail on a server, such as IMAP. */
    bool onServer = false;
    /** That account is connected now. */
    bool online = false;
};

/** The warning shown in the dialog for a folder from @p source; empty for a local folder. */
[[nodiscard]] QString warning(const Source &source);

/** The question asked before archiving @p folderName with deletion turned on. */
[[nodiscard]] QString deleteQuestion(const QString &folderName, const Source &source);
}
