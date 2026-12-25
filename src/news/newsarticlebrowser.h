/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "feedparser.h"

#include <QTextBrowser>

namespace KMail
{
/**
 * Shows one News article: its title, feed, author, date, and content.
 *
 * Feed content is untrusted. Scripts, styles, frames, embedded objects, and
 * forms are removed before display, and no resource is loaded at all: remote
 * images stay blocked, as in mail, and local files cannot be read through an
 * article. Following a link does not navigate the view; http, https, and
 * mailto links, resolved against the article's address, are passed on with
 * linkActivated() so the caller can open the default browser.
 */
class NewsArticleBrowser final : public QTextBrowser
{
    Q_OBJECT
public:
    explicit NewsArticleBrowser(QWidget *parent = nullptr);
    ~NewsArticleBrowser() override;

    /**
     * Shows @p article from the feed called @p feedTitle; with @p fullText,
     * its downloaded web page text when it has one (#460).
     */
    void showArticle(const OpusMC::Feeds::Article &article, const QString &feedTitle, bool fullText = false);

    /** Shows @p message, such as a hint to choose an article, instead of an article. */
    void showPlaceholder(const QString &message);

    /** Returns the address relative links resolve against. */
    [[nodiscard]] QUrl baseUrl() const;

    /** Returns the HTML document shown for @p article. */
    [[nodiscard]] static QString articleHtml(const OpusMC::Feeds::Article &article, const QString &feedTitle, bool fullText = false);

    /** Returns @p html without scripts, styles, frames, objects, forms, and event handlers. */
    [[nodiscard]] static QString sanitizedContent(const QString &html);

    /** Returns @p link resolved against @p base when it may be opened outside, else an empty URL. */
    [[nodiscard]] static QUrl externalLink(const QUrl &link, const QUrl &base);

    /** Refuses every resource; see the class description. */
    [[nodiscard]] QVariant loadResource(int type, const QUrl &name) override;

Q_SIGNALS:
    /** Emitted when the user follows a link that may be opened outside. */
    void linkActivated(const QUrl &url);

private:
    QUrl mBaseUrl;
};
} // namespace KMail
