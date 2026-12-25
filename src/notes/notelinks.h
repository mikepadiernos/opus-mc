/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QString>
#include <QUrl>

#include <functional>
#include <optional>

/**
 * Links between Markdown notes (roadmap M05 items 3 and 6, #329), as Obsidian
 * writes them: `[[Note]]`, `[[Note|label]]`, `[[Note#Heading]]`, and
 * `![[embed]]`. Links in code blocks and inline code do not count.
 */
namespace KMail::NoteLinks
{
struct Link {
    /** The linked note or file as written, such as "Plan" or "Projects/Plan". */
    QString target;
    QString heading;
    QString label;
    /** Written with "!" to show the target in place. */
    bool embed = false;
};

/** Returns the links of @p markdown in the order they appear. */
[[nodiscard]] QList<Link> extract(const QString &markdown);

/** Returns the text of the note a link names, or of its heading's section; nothing when there is no such note. */
using EmbedText = std::function<std::optional<QString>(const Link &link)>;

/**
 * Returns @p markdown with each link as a Markdown link to url(), and each
 * embedded image as an image relative to the note, for the preview. With
 * @p embedText, an embedded note, such as ![[Plan]] or ![[Plan#Goals]], is
 * shown in place as a quote under a link to it (#30); its own embeds stay
 * links, so notes cannot embed each other without end.
 */
[[nodiscard]] QString toMarkdown(const QString &markdown, const EmbedText &embedText = {});

/** Returns the line of @p markdown where the heading @p heading is, ignoring case, or -1. */
[[nodiscard]] int headingLine(const QString &markdown, const QString &heading);

/**
 * Returns the section of @p markdown under @p heading, down to the next
 * heading of the same or a higher level, or the whole text for an empty
 * @p heading; nothing when there is no such heading.
 */
[[nodiscard]] std::optional<QString> section(const QString &markdown, const QString &heading);

/** The URL the preview gives a link: "note:" with the target, and the heading as its fragment. */
[[nodiscard]] QUrl url(const Link &link);
/** Reads a link back from url(); other URLs give a link without a target. */
[[nodiscard]] Link fromUrl(const QUrl &url);

/**
 * Returns whether @p link points to the note with @p remoteId, its path in
 * the notes folder such as "Projects/Plan.md", or with @p title. The ".md"
 * may be left out, a target without a folder matches the file in any folder,
 * and case is ignored.
 */
[[nodiscard]] bool refersTo(const Link &link, const QString &remoteId, const QString &title);
}
