/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <optional>

namespace KMail
{
/** One feed in an OPML subscription list. */
struct OpmlFeed {
    QUrl address;
    /** The feed's name; may be empty. */
    QString title;
    /** Address of the site the feed belongs to; may be empty. */
    QUrl site;
    /** Folder name, or empty for the top level. */
    QString folder;

    bool operator==(const OpmlFeed &) const = default;
};

/**
 * An OPML subscription list, with folders one level deep as in Nextcloud
 * News. Feeds nested deeper belong to their top-level folder.
 */
struct OpmlDocument {
    QString title;
    /** Folders in document order, including empty ones. */
    QStringList folders;
    /** Feeds in document order, each address once. */
    QList<OpmlFeed> feeds;
    /** Feed addresses that were left out because they are not http or https. */
    QStringList skipped;
};

/**
 * Reads an OPML 1.0 or 2.0 document.
 * @return the list, or nothing when @p data is not OPML; @p error then says why.
 */
[[nodiscard]] std::optional<OpmlDocument> parseOpml(const QByteArray &data, QString *error = nullptr);

/** Writes @p document as OPML 2.0: top-level feeds first, then each folder with its feeds. */
[[nodiscard]] QByteArray writeOpml(const OpmlDocument &document);

/** Returns @p name, or it with a number added, so that it is not in @p taken. */
[[nodiscard]] QString uniqueName(const QString &name, const QSet<QString> &taken);
} // namespace KMail
