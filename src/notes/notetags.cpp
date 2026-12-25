/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notetags.h"

#include <QHash>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail::NoteTags
{
namespace
{
bool isTagCharacter(QChar c)
{
    return c.isLetterOrNumber() || c == u'_' || c == u'-' || c == u'/';
}

/** Cleans @p tag up, or returns an empty string when it is not a tag. */
QString cleanedTag(QString tag)
{
    tag = tag.trimmed();
    while (tag.startsWith(u'#')) {
        tag.remove(0, 1);
    }
    while (tag.endsWith(u'/')) {
        tag.chop(1);
    }
    while (tag.startsWith(u'/')) {
        tag.remove(0, 1);
    }
    if (tag.isEmpty() || !std::all_of(tag.cbegin(), tag.cend(), isTagCharacter)) {
        return {};
    }
    // "#1984" is not a tag; "#y1984" is.
    if (std::all_of(tag.cbegin(), tag.cend(), [](QChar c) {
            return c.isDigit() || c == u'/';
        })) {
        return {};
    }
    return tag;
}

QString unquoted(QString value)
{
    value = value.trimmed();
    if (value.size() >= 2 && (value.front() == u'"' || value.front() == u'\'') && value.back() == value.front()) {
        value = value.mid(1, value.size() - 2);
    }
    return value;
}

/** Splits a front matter value such as "[a, b]", "a, b", or "a b" into its words. */
QStringList listValue(QString value)
{
    value = value.trimmed();
    if (value.startsWith(u'[') && value.endsWith(u']')) {
        value = value.mid(1, value.size() - 2);
    }
    const QStringList parts = value.contains(u',') ? value.split(u',') : value.split(QRegularExpression(u"\\s+"_s));
    QStringList words;
    for (const QString &part : parts) {
        if (const QString word = unquoted(part); !word.isEmpty()) {
            words.append(word);
        }
    }
    return words;
}
}

QStringList extract(const QString &markdown)
{
    QStringList tags;
    QSet<QString> seen;
    const auto add = [&tags, &seen](const QString &candidate) {
        const QString tag = cleanedTag(candidate);
        if (!tag.isEmpty() && !seen.contains(tag.toLower())) {
            seen.insert(tag.toLower());
            tags.append(tag);
        }
    };

    const QStringList lines = markdown.split(u'\n');
    qsizetype first = 0;
    if (!lines.isEmpty() && lines.constFirst().trimmed() == "---"_L1) {
        qsizetype end = 1;
        while (end < lines.size() && lines.at(end).trimmed() != "---"_L1 && lines.at(end).trimmed() != "..."_L1) {
            ++end;
        }
        if (end < lines.size()) {
            static const QRegularExpression key(u"^tags?\\s*:\\s*(.*)$"_s, QRegularExpression::CaseInsensitiveOption);
            static const QRegularExpression listItem(u"^\\s*-\\s+(.*)$"_s);
            for (qsizetype i = 1; i < end; ++i) {
                const QRegularExpressionMatch match = key.match(lines.at(i));
                if (!match.hasMatch()) {
                    continue;
                }
                const QString value = match.captured(1).trimmed();
                if (!value.isEmpty()) {
                    for (const QString &word : listValue(value)) {
                        add(word);
                    }
                    continue;
                }
                // A YAML list on the lines that follow.
                while (i + 1 < end) {
                    const QRegularExpressionMatch item = listItem.match(lines.at(i + 1));
                    if (!item.hasMatch()) {
                        break;
                    }
                    add(unquoted(item.captured(1)));
                    ++i;
                }
            }
            first = end + 1;
        }
    }

    static const QRegularExpression inlineCode(u"`[^`]*`"_s);
    static const QRegularExpression inlineTag(u"(?:^|(?<=\\s))#([\\p{L}\\p{N}_\\-/]+)"_s, QRegularExpression::UseUnicodePropertiesOption);
    QString fence;
    for (qsizetype i = first; i < lines.size(); ++i) {
        const QString trimmed = lines.at(i).trimmed();
        if (trimmed.startsWith("```"_L1) || trimmed.startsWith("~~~"_L1)) {
            const QString marker = trimmed.left(3);
            if (fence.isEmpty()) {
                fence = marker;
            } else if (marker == fence) {
                fence.clear();
            }
            continue;
        }
        if (!fence.isEmpty()) {
            continue;
        }
        QString line = lines.at(i);
        line.remove(inlineCode);
        for (auto it = inlineTag.globalMatch(line); it.hasNext();) {
            add(it.next().captured(1));
        }
    }
    return tags;
}

QString cleaned(const QString &tag)
{
    return cleanedTag(tag);
}

QString renamed(const QString &markdown, const QString &from, const QString &to)
{
    const QString oldTag = cleanedTag(from);
    const QString newTag = cleanedTag(to);
    if (oldTag.isEmpty() || newTag.isEmpty() || oldTag == newTag) {
        return markdown;
    }
    const QString escaped = QRegularExpression::escape(oldTag);
    // The tag itself or one nested below it, and not a longer tag that starts the same way.
    const QRegularExpression inlineTag(u"(?:^|(?<=\\s))#"_s + escaped + u"(?=/|[^\\p{L}\\p{N}_\\-/]|$)"_s,
                                       QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
    const QRegularExpression frontMatterTag(u"(?<=^|[\\s,\\[\\]'\"#])"_s + escaped + u"(?=/|$|[\\s,\\[\\]'\"])"_s,
                                            QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
    static const QRegularExpression key(u"^(tags?\\s*:)(.*)$"_s, QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression listItem(u"^(\\s*-\\s+)(.*)$"_s);
    static const QRegularExpression inlineCode(u"`[^`]*`"_s);

    QStringList lines = markdown.split(u'\n');
    qsizetype first = 0;
    if (!lines.isEmpty() && lines.constFirst().trimmed() == "---"_L1) {
        qsizetype end = 1;
        while (end < lines.size() && lines.at(end).trimmed() != "---"_L1 && lines.at(end).trimmed() != "..."_L1) {
            ++end;
        }
        if (end < lines.size()) {
            for (qsizetype i = 1; i < end; ++i) {
                const QRegularExpressionMatch match = key.match(lines.at(i));
                if (!match.hasMatch()) {
                    continue;
                }
                QString value = match.captured(2);
                value.replace(frontMatterTag, newTag);
                lines[i] = match.captured(1) + value;
                // A YAML list on the lines that follow.
                while (i + 1 < end) {
                    const QRegularExpressionMatch item = listItem.match(lines.at(i + 1));
                    if (!item.hasMatch()) {
                        break;
                    }
                    QString entry = item.captured(2);
                    entry.replace(frontMatterTag, newTag);
                    lines[i + 1] = item.captured(1) + entry;
                    ++i;
                }
            }
            first = end + 1;
        }
    }

    QString fence;
    for (qsizetype i = first; i < lines.size(); ++i) {
        const QString trimmed = lines.at(i).trimmed();
        if (trimmed.startsWith("```"_L1) || trimmed.startsWith("~~~"_L1)) {
            const QString marker = trimmed.left(3);
            if (fence.isEmpty()) {
                fence = marker;
            } else if (marker == fence) {
                fence.clear();
            }
            continue;
        }
        if (!fence.isEmpty()) {
            continue;
        }
        // Outside inline code only.
        const QString line = lines.at(i);
        QString result;
        qsizetype position = 0;
        for (auto it = inlineCode.globalMatch(line); it.hasNext();) {
            const QRegularExpressionMatch code = it.next();
            result += line.mid(position, code.capturedStart() - position).replace(inlineTag, u'#' + newTag) + code.captured();
            position = code.capturedEnd();
        }
        result += line.mid(position).replace(inlineTag, u'#' + newTag);
        lines[i] = result;
    }
    return lines.join(u'\n');
}

bool matches(const QStringList &tags, const QString &tag)
{
    const QString wanted = cleanedTag(tag);
    if (wanted.isEmpty()) {
        return false;
    }
    const QString below = wanted + u'/';
    return std::any_of(tags.cbegin(), tags.cend(), [&wanted, &below](const QString &candidate) {
        return candidate.compare(wanted, Qt::CaseInsensitive) == 0 || candidate.startsWith(below, Qt::CaseInsensitive);
    });
}

QList<Count> count(const QList<QStringList> &notes)
{
    QHash<QString, Count> counts;
    for (const QStringList &tags : notes) {
        QSet<QString> counted;
        for (const QString &tag : tags) {
            const QStringList parts = tag.split(u'/', Qt::SkipEmptyParts);
            QString path;
            for (const QString &part : parts) {
                path = path.isEmpty() ? part : path + u'/' + part;
                const QString key = path.toLower();
                if (counted.contains(key)) {
                    continue;
                }
                counted.insert(key);
                Count &entry = counts[key];
                if (entry.tag.isEmpty()) {
                    entry.tag = path;
                }
                ++entry.notes;
            }
        }
    }
    QList<Count> sorted = counts.values();
    std::sort(sorted.begin(), sorted.end(), [](const Count &left, const Count &right) {
        return left.tag.compare(right.tag, Qt::CaseInsensitive) < 0;
    });
    return sorted;
}
}
