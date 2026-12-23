/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QFileInfo>
#include <QString>
#include <QStringList>

/**
 * Rules for a folder of Markdown notes (#305), kept apart from the resource so
 * they can be tested on their own.
 */
namespace OpusMC::Notes
{
/** The MIME type of a note. */
inline constexpr QLatin1StringView noteMimeType{"text/markdown"};

/** Whether @p fileName is a note: a visible file ending in .md. */
[[nodiscard]] bool isNoteFile(const QString &fileName);

/** Whether @p name is a folder of notes; hidden folders, such as .obsidian or .trash, are not. */
[[nodiscard]] bool isNoteFolder(const QString &name);

/**
 * Returns a note's title: its first level-one heading, past any front matter,
 * or else its file name without .md.
 */
[[nodiscard]] QString titleOf(const QByteArray &content, const QString &fileName);

/**
 * Returns the file name for a new note: its first heading or first line, with
 * characters that file systems refuse removed, and a number added when
 * @p taken, the names already in its folder, has it. Names compare without
 * case, since some file systems ignore it.
 */
[[nodiscard]] QString fileNameFor(const QByteArray &content, const QStringList &taken);

/** Returns the name for a folder called @p name among @p taken, made safe and unique the same way. */
[[nodiscard]] QString folderNameFor(const QString &name, const QStringList &taken);

/** Returns the name under which a version that would overwrite @p fileName is kept instead. */
[[nodiscard]] QString conflictCopyName(const QString &fileName, const QStringList &taken);

/** Returns the revision of a file as Akonadi stores it: modification time and size. */
[[nodiscard]] QString revisionOf(const QFileInfo &info);

/**
 * Moves @p path to the system trash, or, where there is none, into the
 * folder's hidden .trash folder under @p vault. Returns whether it is gone
 * from its place; nothing is ever deleted outright.
 */
bool moveToTrash(const QString &path, const QString &vault);
}
