/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "temporaryattachmentcleanup.h"

#include <QDir>
#include <QFileInfo>

#include <unistd.h>

namespace KMail::TemporaryAttachmentCleanup
{
int removeStale(const QString &tempPath, const QDateTime &olderThan)
{
    int removed = 0;
    const QFileInfoList entries =
        QDir(tempPath).entryInfoList({QString(prefix) + QLatin1Char('*')}, QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden | QDir::NoSymLinks);
    for (const QFileInfo &entry : entries) {
        // Only this user's copies; the temporary directory is shared.
        if (entry.ownerId() != ::getuid() || entry.lastModified() >= olderThan) {
            continue;
        }
        const bool done = entry.isDir() ? QDir(entry.filePath()).removeRecursively() : QFile::remove(entry.filePath());
        if (done) {
            ++removed;
        }
    }
    return removed;
}
}
