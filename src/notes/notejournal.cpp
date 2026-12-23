/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notejournal.h"

#include <KLocalizedString>

using namespace Qt::Literals::StringLiterals;

namespace KMail::NoteJournal
{
QString name(QDate day)
{
    // ISO dates sort in order and match the daily notes of Obsidian and opus-fm.
    return day.toString(Qt::ISODate);
}

QByteArray text(QDate day)
{
    return "# " + name(day).toUtf8() + "\n\n";
}

bool isJournalFolder(const QString &folderName)
{
    const QString folder = folderName.trimmed();
    return folder.compare(u"Journal"_s, Qt::CaseInsensitive) == 0
        || folder.compare(i18nc("@item the name of the notes folder that holds daily notes", "Journal"), Qt::CaseInsensitive) == 0;
}
}
