/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "opml.h"

#include <KLocalizedString>

#include <QXmlStreamReader>
#include <QXmlStreamWriter>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
/** Returns the attribute called @p name, ignoring case, as feed readers disagree on it. */
QString attribute(const QXmlStreamAttributes &attributes, QLatin1StringView name)
{
    for (const QXmlStreamAttribute &candidate : attributes) {
        if (candidate.name().compare(name, Qt::CaseInsensitive) == 0) {
            return candidate.value().toString().trimmed();
        }
    }
    return {};
}

QString outlineTitle(const QXmlStreamAttributes &attributes)
{
    const QString title = attribute(attributes, "title"_L1);
    return title.isEmpty() ? attribute(attributes, "text"_L1) : title;
}

void writeFeed(QXmlStreamWriter &writer, const OpmlFeed &feed)
{
    writer.writeEmptyElement(u"outline"_s);
    writer.writeAttribute(u"type"_s, u"rss"_s);
    writer.writeAttribute(u"text"_s, feed.title);
    writer.writeAttribute(u"title"_s, feed.title);
    writer.writeAttribute(u"xmlUrl"_s, feed.address.toString(QUrl::FullyEncoded));
    if (feed.site.isValid()) {
        writer.writeAttribute(u"htmlUrl"_s, feed.site.toString(QUrl::FullyEncoded));
    }
}
} // namespace

std::optional<OpmlDocument> parseOpml(const QByteArray &data, QString *error)
{
    const auto fail = [error](const QString &message) -> std::optional<OpmlDocument> {
        if (error) {
            *error = message;
        }
        return std::nullopt;
    };

    QXmlStreamReader reader(data);
    if (!reader.readNextStartElement() || reader.name().compare("opml"_L1, Qt::CaseInsensitive) != 0) {
        return fail(reader.hasError() ? i18nc("@info %1 is the parser's message", "The file is not valid XML: %1", reader.errorString())
                                      : i18nc("@info", "The file is not an OPML subscription list."));
    }

    OpmlDocument document;
    QSet<QUrl> seen;
    // Names of the outlines that enclose the current one; the first is the folder.
    QStringList enclosing;
    bool inBody = false;
    bool inTitle = false;
    while (!reader.atEnd()) {
        const QXmlStreamReader::TokenType token = reader.readNext();
        if (token == QXmlStreamReader::StartElement) {
            const QStringView name = reader.name();
            if (name.compare("body"_L1, Qt::CaseInsensitive) == 0) {
                inBody = true;
            } else if (!inBody && name.compare("title"_L1, Qt::CaseInsensitive) == 0) {
                inTitle = true;
            } else if (inBody && name.compare("outline"_L1, Qt::CaseInsensitive) == 0) {
                const QXmlStreamAttributes attributes = reader.attributes();
                const QString xmlUrl = attribute(attributes, "xmlUrl"_L1);
                if (xmlUrl.isEmpty()) {
                    // A folder. Only top-level folders are kept.
                    const QString folder = outlineTitle(attributes);
                    if (enclosing.isEmpty() && !folder.isEmpty() && !document.folders.contains(folder)) {
                        document.folders.append(folder);
                    }
                    enclosing.append(folder);
                    continue;
                }
                enclosing.append(QString());
                const QUrl address(xmlUrl);
                const QString scheme = address.scheme().toLower();
                if (!address.isValid() || address.host().isEmpty() || (scheme != "http"_L1 && scheme != "https"_L1)) {
                    document.skipped.append(xmlUrl);
                    continue;
                }
                if (seen.contains(address)) {
                    continue;
                }
                seen.insert(address);
                OpmlFeed feed;
                feed.address = address;
                feed.title = outlineTitle(attributes);
                const QString site = attribute(attributes, "htmlUrl"_L1);
                if (!site.isEmpty()) {
                    feed.site = QUrl(site);
                }
                // The enclosing folders, without this feed's own entry.
                for (qsizetype i = 0; i + 1 < enclosing.size(); ++i) {
                    if (!enclosing.at(i).isEmpty()) {
                        feed.folder = enclosing.at(i);
                        break;
                    }
                }
                document.feeds.append(feed);
            }
        } else if (token == QXmlStreamReader::EndElement) {
            const QStringView name = reader.name();
            if (inBody && name.compare("outline"_L1, Qt::CaseInsensitive) == 0 && !enclosing.isEmpty()) {
                enclosing.removeLast();
            } else if (name.compare("body"_L1, Qt::CaseInsensitive) == 0) {
                inBody = false;
            } else if (name.compare("title"_L1, Qt::CaseInsensitive) == 0) {
                inTitle = false;
            }
        } else if (token == QXmlStreamReader::Characters && inTitle) {
            document.title += reader.text().toString();
        }
    }
    if (reader.hasError()) {
        return fail(i18nc("@info %1 is the parser's message", "The file is not valid XML: %1", reader.errorString()));
    }
    document.title = document.title.trimmed();
    // A folder named only by a nested outline still holds feeds.
    for (const OpmlFeed &feed : std::as_const(document.feeds)) {
        if (!feed.folder.isEmpty() && !document.folders.contains(feed.folder)) {
            document.folders.append(feed.folder);
        }
    }
    return document;
}

QByteArray writeOpml(const OpmlDocument &document)
{
    QByteArray data;
    QXmlStreamWriter writer(&data);
    writer.setAutoFormatting(true);
    writer.writeStartDocument();
    writer.writeStartElement(u"opml"_s);
    writer.writeAttribute(u"version"_s, u"2.0"_s);
    writer.writeStartElement(u"head"_s);
    writer.writeTextElement(u"title"_s, document.title);
    writer.writeEndElement();
    writer.writeStartElement(u"body"_s);
    for (const OpmlFeed &feed : document.feeds) {
        if (feed.folder.isEmpty()) {
            writeFeed(writer, feed);
        }
    }
    for (const QString &folder : document.folders) {
        writer.writeStartElement(u"outline"_s);
        writer.writeAttribute(u"text"_s, folder);
        writer.writeAttribute(u"title"_s, folder);
        for (const OpmlFeed &feed : document.feeds) {
            if (feed.folder == folder) {
                writeFeed(writer, feed);
            }
        }
        writer.writeEndElement();
    }
    writer.writeEndElement();
    writer.writeEndElement();
    writer.writeEndDocument();
    return data;
}

QString uniqueName(const QString &name, const QSet<QString> &taken)
{
    QString candidate = name;
    for (int number = 2; taken.contains(candidate); ++number) {
        candidate = i18nc("@title name made unique, %1 is the name, %2 a number", "%1 (%2)", name, number);
    }
    return candidate;
}
} // namespace KMail
