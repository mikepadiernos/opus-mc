/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QDate>
#include <QString>

/** The daily journal note (#353): one note per day, named for its date. */
namespace KMail::NoteJournal
{
/** Returns the name of @p day's note, such as "2026-12-23". */
[[nodiscard]] QString name(QDate day);
/** Returns the text a new note for @p day starts with: its name as a heading, so the file is named for the date. */
[[nodiscard]] QByteArray text(QDate day);
/** Returns the day a daily note titled @p title is for, such as 2026-12-23, or an invalid date for any other note (#580). */
[[nodiscard]] QDate dayOf(const QString &title);
/** Returns whether a folder called @p folderName holds the journal, such as "Journal". */
[[nodiscard]] bool isJournalFolder(const QString &folderName);
}
