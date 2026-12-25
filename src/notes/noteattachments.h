/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QString>
#include <QStringList>

/**
 * Files attached to a note (#29): copied into the note's folder in the notes
 * vault, so they stay plain files that opus-fm and other Markdown editors
 * see, and linked from the note's Markdown. Images show in the preview,
 * which loads nothing from outside the vault.
 */
namespace KMail::NoteAttachments
{
/** Whether @p fileName is an image the preview can show, by its suffix. */
[[nodiscard]] bool isImage(const QString &fileName);

/** Returns @p fileName, or the same with a number, such as "photo (2).png", when it is among @p taken. */
[[nodiscard]] QString uniqueName(const QString &fileName, const QStringList &taken);

/** The Markdown that links @p fileName, in the note's folder: an image to show, or a link to open. */
[[nodiscard]] QString markdownFor(const QString &fileName);

/**
 * Copies @p source into @p folder under a name no file there has, and
 * returns that name; empty with @p error set when it cannot.
 */
[[nodiscard]] QString attach(const QString &source, const QString &folder, QString *error);
}
