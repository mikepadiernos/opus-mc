/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "readablecontent.h"

#include <QList>
#include <QRegularExpression>

#include <algorithm>
#include <functional>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::Feeds
{
namespace
{
/** Shorter than this, the chosen text is not taken for an article. */
constexpr qsizetype minimumText = 200;
/** A child that holds this share of its parent's paragraph text is the tighter choice. */
constexpr double narrowShare = 0.75;

struct Element {
    QString name;
    /** Where its content starts and ends, between its tags. */
    qsizetype contentStart = 0;
    qsizetype contentEnd = -1;
    int parent = -1;
    /** Characters of paragraph text inside it. */
    qsizetype score = 0;
};

bool isContainer(const QString &name)
{
    return name == "div"_L1 || name == "section"_L1 || name == "article"_L1 || name == "main"_L1 || name == "td"_L1;
}

bool isParagraph(const QString &name)
{
    return name == "p"_L1 || name == "pre"_L1 || name == "blockquote"_L1;
}

qsizetype textLength(QStringView html)
{
    static const QRegularExpression tag(u"<[^>]*>"_s);
    static const QRegularExpression space(u"\\s+"_s);
    QString text = html.toString();
    text.remove(tag);
    text.replace(space, u" "_s);
    return text.trimmed().size();
}

QString withoutNoise(const QString &html)
{
    QString cleaned = html;
    static const QRegularExpression comments(u"<!--.*?-->"_s, QRegularExpression::DotMatchesEverythingOption);
    cleaned.remove(comments);
    // Elements that are never the article, with everything inside them.
    for (const auto name :
         {"script"_L1, "style"_L1, "noscript"_L1, "template"_L1, "svg"_L1, "iframe"_L1, "form"_L1, "nav"_L1, "header"_L1, "footer"_L1, "aside"_L1}) {
        const QRegularExpression block(u"<"_s + name + u"\\b[^>]*>.*?</"_s + name + u"\\s*>"_s,
                                       QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
        cleaned.remove(block);
    }
    return cleaned;
}

QString absolute(const QString &html, const QUrl &address)
{
    if (!address.isValid()) {
        return html;
    }
    static const QRegularExpression link(u"\\b(href|src)\\s*=\\s*([\"'])(.*?)\\2"_s, QRegularExpression::CaseInsensitiveOption);
    QString result;
    qsizetype last = 0;
    auto matches = link.globalMatch(html);
    while (matches.hasNext()) {
        const QRegularExpressionMatch match = matches.next();
        result += QStringView(html).mid(last, match.capturedStart() - last);
        const QUrl resolved = address.resolved(QUrl(match.captured(3).trimmed()));
        result += match.captured(1) + u'=' + match.captured(2) + resolved.toString(QUrl::FullyEncoded).toHtmlEscaped() + match.captured(2);
        last = match.capturedEnd();
    }
    result += QStringView(html).mid(last);
    return result;
}
} // namespace

QString readableContent(const QString &page, const QUrl &address)
{
    if (page.size() > maximumPageSize) {
        return {};
    }
    const QString html = withoutNoise(page);

    // One pass over the tags, keeping containers and paragraphs with their extents.
    static const QRegularExpression tagPattern(u"<(/?)([a-zA-Z][a-zA-Z0-9]*)\\b[^>]*?(/?)>"_s);
    QList<Element> elements;
    QList<int> open;
    QList<std::pair<qsizetype, qsizetype>> paragraphs;
    QList<std::pair<QString, qsizetype>> openParagraphs;
    auto matches = tagPattern.globalMatch(html);
    while (matches.hasNext()) {
        const QRegularExpressionMatch match = matches.next();
        const QString name = match.captured(2).toLower();
        const bool closing = !match.captured(1).isEmpty();
        if (isContainer(name)) {
            if (!closing && match.captured(3).isEmpty()) {
                Element element;
                element.name = name;
                element.contentStart = match.capturedEnd();
                element.parent = open.isEmpty() ? -1 : open.constLast();
                elements.append(element);
                open.append(static_cast<int>(elements.size() - 1));
            } else if (closing) {
                // Close up to the matching element; unclosed ones end here too.
                for (qsizetype i = open.size() - 1; i >= 0; --i) {
                    if (elements.at(open.at(i)).name == name) {
                        while (open.size() > i) {
                            elements[open.takeLast()].contentEnd = match.capturedStart();
                        }
                        break;
                    }
                }
            }
        } else if (isParagraph(name)) {
            if (!closing) {
                // A paragraph left open ends where the next one starts.
                if (name == "p"_L1 && !openParagraphs.isEmpty() && openParagraphs.constLast().first == name) {
                    paragraphs.append({openParagraphs.takeLast().second, match.capturedStart()});
                }
                openParagraphs.append({name, match.capturedEnd()});
            } else if (!openParagraphs.isEmpty() && openParagraphs.constLast().first == name) {
                paragraphs.append({openParagraphs.takeLast().second, match.capturedStart()});
            }
        }
    }
    for (const int index : std::as_const(open)) {
        elements[index].contentEnd = html.size();
    }

    // Each paragraph's text counts for every container it is in.
    for (const auto &[start, end] : std::as_const(paragraphs)) {
        const qsizetype length = textLength(QStringView(html).mid(start, end - start));
        for (Element &element : elements) {
            if (element.contentStart <= start && end <= element.contentEnd) {
                element.score += length;
            }
        }
    }

    const auto best = [&elements](const std::function<bool(const Element &)> &accept) {
        int chosen = -1;
        for (int i = 0; i < elements.size(); ++i) {
            if (accept(elements.at(i)) && (chosen < 0 || elements.at(i).score > elements.at(chosen).score)) {
                chosen = i;
            }
        }
        return chosen;
    };
    int chosen = best([](const Element &element) {
        return element.name == "article"_L1;
    });
    if (chosen < 0 || elements.at(chosen).score < minimumText) {
        chosen = best([](const Element &element) {
            return element.name == "main"_L1;
        });
    }
    if (chosen < 0 || elements.at(chosen).score < minimumText) {
        chosen = best([](const Element &) {
            return true;
        });
        // A child that holds most of the text is closer to the article.
        bool narrowed = chosen >= 0;
        while (narrowed) {
            narrowed = false;
            for (int i = 0; i < elements.size(); ++i) {
                if (elements.at(i).parent == chosen && elements.at(i).score >= narrowShare * elements.at(chosen).score) {
                    chosen = i;
                    narrowed = true;
                    break;
                }
            }
        }
    }
    if (chosen < 0 || elements.at(chosen).score < minimumText) {
        return {};
    }
    const Element &element = elements.at(chosen);
    return absolute(html.mid(element.contentStart, element.contentEnd - element.contentStart).trimmed(), address);
}
}
