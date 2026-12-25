/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "newsarticlebrowser.h"

#include <KLocalizedString>

#include <QLocale>
#include <QRegularExpression>
#include <QTextDocument>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
NewsArticleBrowser::NewsArticleBrowser(QWidget *parent)
    : QTextBrowser(parent)
{
    setOpenLinks(false);
    setOpenExternalLinks(false);
    connect(this, &QTextBrowser::anchorClicked, this, [this](const QUrl &link) {
        const QUrl target = externalLink(link, mBaseUrl);
        if (!target.isEmpty()) {
            Q_EMIT linkActivated(target);
        }
    });
}

NewsArticleBrowser::~NewsArticleBrowser() = default;

QUrl NewsArticleBrowser::baseUrl() const
{
    return mBaseUrl;
}

void NewsArticleBrowser::showArticle(const OpusMC::Feeds::Article &article, const QString &feedTitle, bool fullText)
{
    mBaseUrl = article.link;
    setHtml(articleHtml(article, feedTitle, fullText));
}

void NewsArticleBrowser::showPlaceholder(const QString &message)
{
    mBaseUrl.clear();
    setHtml(u"<p align=\"center\">%1</p>"_s.arg(message.toHtmlEscaped()));
}

QVariant NewsArticleBrowser::loadResource(int type, const QUrl &name)
{
    Q_UNUSED(type)
    Q_UNUSED(name)
    return {};
}

QUrl NewsArticleBrowser::externalLink(const QUrl &link, const QUrl &base)
{
    const QUrl resolved = link.isRelative() ? (base.isValid() && !base.isRelative() ? base.resolved(link) : QUrl()) : link;
    const QString scheme = resolved.scheme().toLower();
    if (scheme == "http"_L1 || scheme == "https"_L1 || scheme == "mailto"_L1) {
        return resolved;
    }
    return {};
}

QString NewsArticleBrowser::sanitizedContent(const QString &html)
{
    static const QRegularExpression pairedElements(
        uR"re(<(script|style|iframe|object|embed|form|noscript|template|svg|math|frameset|applet|audio|video|select|textarea|button)\b[^>]*>.*?</\1\s*>)re"_s,
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression leftoverTags(
        uR"re(</?(script|style|iframe|object|embed|form|noscript|template|svg|math|frameset|frame|applet|audio|video|source|track|select|textarea|button|input|option|param|link|meta|base)\b[^>]*>)re"_s,
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression tag(uR"re(<[a-zA-Z][^>]*>)re"_s);
    static const QRegularExpression eventHandler(uR"re(\s+on[a-zA-Z]+\s*=\s*("[^"]*"|'[^']*'|[^\s>]+))re"_s, QRegularExpression::CaseInsensitiveOption);

    QString result = html;
    result.remove(pairedElements);
    result.remove(leftoverTags);

    QString cleaned;
    cleaned.reserve(result.size());
    qsizetype last = 0;
    auto it = tag.globalMatch(result);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        cleaned += QStringView(result).mid(last, match.capturedStart() - last);
        QString element = match.captured();
        element.remove(eventHandler);
        cleaned += element;
        last = match.capturedEnd();
    }
    cleaned += QStringView(result).mid(last);
    return cleaned;
}

QString NewsArticleBrowser::articleHtml(const OpusMC::Feeds::Article &article, const QString &feedTitle, bool fullText)
{
    const QString title = article.title.isEmpty() ? i18nc("@title article without a title", "(No title)") : article.title;
    QString heading = title.toHtmlEscaped();
    if (article.link.isValid() && !article.link.isRelative()) {
        heading = u"<a href=\"%1\">%2</a>"_s.arg(article.link.toString(QUrl::FullyEncoded).toHtmlEscaped(), heading);
    }

    QStringList details;
    if (!feedTitle.isEmpty()) {
        details.append(feedTitle.toHtmlEscaped());
    }
    if (!article.author.isEmpty()) {
        details.append(article.author.toHtmlEscaped());
    }
    const QDateTime date = article.published.isValid() ? article.published : article.updated;
    if (date.isValid()) {
        details.append(QLocale().toString(date.toLocalTime(), QLocale::LongFormat).toHtmlEscaped());
    }

    const QString text = fullText && !article.fullText.isEmpty() ? article.fullText : article.content.isEmpty() ? article.summary : article.content;
    const QString body = Qt::mightBeRichText(text) ? sanitizedContent(text) : Qt::convertFromPlainText(text, Qt::WhiteSpaceNormal);

    return u"<html><body><h2>%1</h2><p><small>%2</small></p><hr/>%3</body></html>"_s.arg(heading, details.join(u" · "_s), body);
}
} // namespace KMail
