/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notelinks.h"

#include <QRegularExpression>
#include <QStringList>

#include <functional>

using namespace Qt::Literals::StringLiterals;

namespace KMail::NoteLinks
{
namespace
{
const QRegularExpression &linkPattern()
{
    static const QRegularExpression pattern(u"(!?)\\[\\[([^\\[\\]|#\\n]+)(?:#([^\\[\\]|\\n]*))?(?:\\|([^\\[\\]\\n]*))?\\]\\]"_s);
    return pattern;
}

Link linkFrom(const QRegularExpressionMatch &match)
{
    Link link;
    link.embed = !match.captured(1).isEmpty();
    link.target = match.captured(2).trimmed();
    link.heading = match.captured(3).trimmed();
    link.label = match.captured(4).trimmed();
    return link;
}

/**
 * Calls @p visit with each part of @p markdown outside code, and returns the
 * text with those parts replaced by what @p visit returns.
 */
QString outsideCode(const QString &markdown, const std::function<QString(const QString &)> &visit)
{
    static const QRegularExpression inlineCode(u"`[^`\\n]*`"_s);
    QStringList lines = markdown.split(u'\n');
    QString fence;
    for (QString &line : lines) {
        const QString trimmed = line.trimmed();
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
        QString result;
        qsizetype from = 0;
        for (auto it = inlineCode.globalMatch(line); it.hasNext();) {
            const QRegularExpressionMatch code = it.next();
            result += visit(line.mid(from, code.capturedStart() - from)) + code.captured();
            from = code.capturedEnd();
        }
        result += visit(line.mid(from));
        line = result;
    }
    return lines.join(u'\n');
}

bool isImage(const QString &target)
{
    static const QStringList extensions{u".png"_s, u".jpg"_s, u".jpeg"_s, u".gif"_s, u".svg"_s, u".webp"_s, u".bmp"_s};
    for (const QString &extension : extensions) {
        if (target.endsWith(extension, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}

QString withoutExtension(QString path)
{
    if (path.endsWith(u".md"_s, Qt::CaseInsensitive)) {
        path.chop(3);
    }
    return path;
}

/** Escapes what would end or format a Markdown link text. */
QString linkText(const QString &text)
{
    QString escaped;
    for (const QChar c : text) {
        if (c == u'[' || c == u']' || c == u'*' || c == u'_' || c == u'`' || c == u'\\') {
            escaped += u'\\';
        }
        escaped += c;
    }
    return escaped;
}
}

QList<Link> extract(const QString &markdown)
{
    QList<Link> links;
    (void)outsideCode(markdown, [&links](const QString &text) {
        for (auto it = linkPattern().globalMatch(text); it.hasNext();) {
            links.append(linkFrom(it.next()));
        }
        return text;
    });
    return links;
}

QString toMarkdown(const QString &markdown, const EmbedText &embedText)
{
    return outsideCode(markdown, [&embedText](const QString &text) {
        QString result;
        qsizetype from = 0;
        for (auto it = linkPattern().globalMatch(text); it.hasNext();) {
            const QRegularExpressionMatch match = it.next();
            const Link link = linkFrom(match);
            result += text.mid(from, match.capturedStart() - from);
            from = match.capturedEnd();
            if (link.embed && isImage(link.target)) {
                const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(link.target, "/"));
                result += u"!["_s + linkText(link.label.isEmpty() ? link.target : link.label) + u"]("_s + encoded + u')';
                continue;
            }
            QString shown = link.label;
            if (shown.isEmpty()) {
                shown = link.heading.isEmpty() ? link.target : link.target + u" › "_s + link.heading;
            }
            // Parentheses would end the Markdown link early.
            const QString destination = QString::fromUtf8(url(link).toEncoded()).replace(u'(', u"%28"_s).replace(u')', u"%29"_s);
            const QString markdownLink = u'[' + linkText(shown) + u"]("_s + destination + u')';
            const std::optional<QString> embedded = link.embed && embedText ? embedText(link) : std::nullopt;
            if (!embedded) {
                result += markdownLink;
                continue;
            }
            // The note in place, as a quote under its link, on lines of its own.
            QString quoted = u"\n\n> "_s + markdownLink + u"\n>\n"_s;
            const QStringList lines = toMarkdown(*embedded).split(u'\n');
            for (const QString &line : lines) {
                quoted += line.isEmpty() ? u">\n"_s : u"> "_s + line + u'\n';
            }
            result += quoted + u'\n';
        }
        result += text.mid(from);
        return result;
    });
}

namespace
{
/** The heading level and text of @p line, or level 0 when it is no heading. */
std::pair<int, QString> headingOf(const QString &line)
{
    static const QRegularExpression pattern(u"^ {0,3}(#{1,6})[ \\t]+(.*?)[ \\t#]*$"_s);
    const QRegularExpressionMatch match = pattern.match(line);
    return match.hasMatch() ? std::pair<int, QString>{int(match.capturedLength(1)), match.captured(2).trimmed()} : std::pair<int, QString>{0, QString()};
}
}

int headingLine(const QString &markdown, const QString &heading)
{
    const QStringList lines = markdown.split(u'\n');
    bool inCode = false;
    for (int i = 0; i < lines.size(); ++i) {
        if (lines.at(i).trimmed().startsWith(u"```"_s)) {
            inCode = !inCode;
            continue;
        }
        if (inCode) {
            continue;
        }
        const auto [level, text] = headingOf(lines.at(i));
        if (level > 0 && text.compare(heading.trimmed(), Qt::CaseInsensitive) == 0) {
            return i;
        }
    }
    return -1;
}

std::optional<QString> section(const QString &markdown, const QString &heading)
{
    if (heading.trimmed().isEmpty()) {
        return markdown;
    }
    const int start = headingLine(markdown, heading);
    if (start < 0) {
        return std::nullopt;
    }
    const QStringList lines = markdown.split(u'\n');
    const int level = headingOf(lines.at(start)).first;
    int end = static_cast<int>(lines.size());
    bool inCode = false;
    for (int i = start + 1; i < lines.size(); ++i) {
        if (lines.at(i).trimmed().startsWith(u"```"_s)) {
            inCode = !inCode;
        }
        const int next = inCode ? 0 : headingOf(lines.at(i)).first;
        if (next > 0 && next <= level) {
            end = i;
            break;
        }
    }
    return lines.mid(start, end - start).join(u'\n').trimmed();
}

QUrl url(const Link &link)
{
    QUrl result;
    result.setScheme(u"note"_s);
    result.setPath(link.target);
    if (!link.heading.isEmpty()) {
        result.setFragment(link.heading);
    }
    return result;
}

Link fromUrl(const QUrl &url)
{
    Link link;
    if (url.scheme() == "note"_L1) {
        link.target = url.path();
        link.heading = url.fragment();
    }
    return link;
}

bool refersTo(const Link &link, const QString &remoteId, const QString &title)
{
    const QString target = withoutExtension(link.target.trimmed());
    if (target.isEmpty()) {
        return false;
    }
    const QString path = withoutExtension(remoteId);
    if (target.contains(u'/')) {
        return path.compare(target, Qt::CaseInsensitive) == 0 || path.endsWith(u'/' + target, Qt::CaseInsensitive);
    }
    return path.section(u'/', -1).compare(target, Qt::CaseInsensitive) == 0 || (!title.isEmpty() && title.compare(target, Qt::CaseInsensitive) == 0);
}
}
