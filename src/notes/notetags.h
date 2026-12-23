/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QString>
#include <QStringList>

/**
 * Tags of Markdown notes (roadmap M05 item 5, #327), as Obsidian reads them:
 * inline `#tags`, nested `#project/opus`, and `tags:` in YAML front matter.
 * Tags compare ignoring case; the first spelling found is kept.
 */
namespace KMail::NoteTags
{
/**
 * Returns the tags of @p markdown without their "#", each once, in the order
 * they first appear: front matter first, then the text. Code blocks, inline
 * code, headings, and tags made only of digits do not count.
 */
[[nodiscard]] QStringList extract(const QString &markdown);

/** Returns whether @p tags hold @p tag or a tag nested below it, such as "project/opus" for "project". */
[[nodiscard]] bool matches(const QStringList &tags, const QString &tag);

struct Count {
    /** The tag's full path, such as "project/opus". */
    QString tag;
    /** How many notes carry it or a tag nested below it. */
    int notes = 0;
};

/**
 * Counts the notes of each tag, given each note's tags; a nested tag also
 * counts for the tags above it. Sorted by tag, ignoring case.
 */
[[nodiscard]] QList<Count> count(const QList<QStringList> &notes);
}
