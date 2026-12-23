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

QString toMarkdown(const QString &markdown)
{
    return outsideCode(markdown, [](const QString &text) {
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
            result += u'[' + linkText(shown) + u"]("_s + destination + u')';
        }
        result += text.mid(from);
        return result;
    });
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
