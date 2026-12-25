/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "conflictcopy.h"

#include <QHash>
#include <QList>

#include <optional>

namespace OpusMC::ConflictGuard
{
namespace
{
struct Property {
    QByteArray name;
    /** Everything before the value: the name, its parameters, and the colon. */
    QByteArray head;
    QByteArray value;
};

/** Splits a content line; parameters may hold colons inside quotes. */
std::optional<Property> parse(const QByteArray &line)
{
    bool quoted = false;
    qsizetype nameEnd = -1;
    for (qsizetype i = 0; i < line.size(); ++i) {
        const char c = line.at(i);
        if (c == '"') {
            quoted = !quoted;
        } else if (!quoted && (c == ';' || c == ':') && nameEnd < 0) {
            nameEnd = i;
        }
        if (!quoted && c == ':') {
            return Property{line.left(nameEnd).trimmed().toUpper(), line.left(i + 1), line.mid(i + 1)};
        }
    }
    return std::nullopt;
}

QList<QByteArray> unfoldedLines(const QByteArray &content)
{
    QByteArray unfolded = content;
    unfolded.replace("\r\n", "\n");
    unfolded.replace("\n ", "");
    unfolded.replace("\n\t", "");
    QList<QByteArray> lines = unfolded.split('\n');
    if (!lines.isEmpty() && lines.constLast().isEmpty()) {
        lines.removeLast();
    }
    return lines;
}

QByteArray escapedText(const QString &text)
{
    QByteArray escaped = text.toUtf8();
    escaped.replace('\\', "\\\\");
    escaped.replace(',', "\\,");
    escaped.replace(';', "\\;");
    escaped.replace('\n', "\\n");
    return escaped;
}

QString unescapedText(const QByteArray &value)
{
    QByteArray text;
    for (qsizetype i = 0; i < value.size(); ++i) {
        const char c = value.at(i);
        if (c == '\\' && i + 1 < value.size()) {
            const char next = value.at(++i);
            text += (next == 'n' || next == 'N') ? '\n' : next;
        } else {
            text += c;
        }
    }
    return QString::fromUtf8(text);
}

/** Whether properties at this level describe the item itself rather than, say, an alarm or a time zone. */
bool isItemLevel(const QList<QByteArray> &open)
{
    if (open.isEmpty()) {
        return false;
    }
    const QByteArray &component = open.constLast();
    return component == "VEVENT" || component == "VTODO" || component == "VJOURNAL" || component == "VCARD";
}

QByteArray titleProperty(const QList<QByteArray> &open)
{
    return open.constLast() == "VCARD" ? QByteArray("FN") : QByteArray("SUMMARY");
}

bool isKnownFormat(const QList<QByteArray> &lines)
{
    for (const QByteArray &line : lines) {
        const QByteArray upper = line.trimmed().toUpper();
        if (upper.isEmpty()) {
            continue;
        }
        return upper == "BEGIN:VCALENDAR" || upper == "BEGIN:VCARD";
    }
    return false;
}
}

QByteArray conflictCopy(const QByteArray &content, const QString &titleSuffix, const QString &uidSuffix)
{
    const QList<QByteArray> lines = unfoldedLines(content);
    if (!isKnownFormat(lines)) {
        return {};
    }
    const QByteArray newline = content.contains("\r\n") ? QByteArray("\r\n") : QByteArray("\n");
    const QByteArray uidTail = uidSuffix.toUtf8();
    const QByteArray titleTail = escapedText(titleSuffix);
    QHash<QByteArray, QByteArray> uids;
    QList<QByteArray> open;
    QByteArray copy;
    for (QByteArray line : lines) {
        if (line.endsWith('\r')) {
            line.chop(1);
        }
        if (const std::optional<Property> property = parse(line)) {
            if (property->name == "BEGIN") {
                open.append(property->value.trimmed().toUpper());
            } else if (property->name == "END") {
                if (!open.isEmpty()) {
                    open.removeLast();
                }
            } else if (isItemLevel(open) && property->name == "UID") {
                // Exceptions of a recurring event share the UID, so they keep sharing the new one.
                auto renamed = uids.find(property->value);
                if (renamed == uids.end()) {
                    renamed = uids.insert(property->value, property->value + uidTail);
                }
                line = property->head + *renamed;
            } else if (isItemLevel(open) && property->name == titleProperty(open)) {
                line = property->head + property->value + titleTail;
            }
        }
        copy += line + newline;
    }
    return copy;
}

QString conflictTitle(const QByteArray &content)
{
    const QList<QByteArray> lines = unfoldedLines(content);
    QList<QByteArray> open;
    for (QByteArray line : lines) {
        if (line.endsWith('\r')) {
            line.chop(1);
        }
        const std::optional<Property> property = parse(line);
        if (!property) {
            continue;
        }
        if (property->name == "BEGIN") {
            open.append(property->value.trimmed().toUpper());
        } else if (property->name == "END") {
            if (!open.isEmpty()) {
                open.removeLast();
            }
        } else if (isItemLevel(open) && property->name == titleProperty(open)) {
            return unescapedText(property->value);
        }
    }
    return {};
}
}
