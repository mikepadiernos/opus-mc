/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../news/newsarticlebrowser.h"

#include <QSignalSpy>
#include <QTest>
#include <QTextDocument>

using namespace Qt::Literals::StringLiterals;
using KMail::NewsArticleBrowser;
using OpusMC::Feeds::Article;

namespace
{
Article sampleArticle()
{
    Article article;
    article.id = u"guid-1"_s;
    article.title = u"Kernel <b>6.20</b> & friends"_s;
    article.link = QUrl(u"https://example.org/posts/kernel"_s);
    article.author = u"Ada"_s;
    article.published = QDateTime(QDate(2026, 12, 1), QTime(9, 30), QTimeZone::UTC);
    article.content = u"<p>Body text <a href=\"/related\">related</a></p><script>alert(1)</script><img src=\"https://tracker.example/pixel.gif\">"_s;
    article.summary = u"Summary text"_s;
    return article;
}
} // namespace

class NewsArticleBrowserTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void headerShowsEscapedMetadata()
    {
        const QString html = NewsArticleBrowser::articleHtml(sampleArticle(), u"Example <Feed>"_s);
        QVERIFY(html.contains(u"Kernel &lt;b&gt;6.20&lt;/b&gt; &amp; friends"_s));
        QVERIFY(html.contains(u"Example &lt;Feed&gt;"_s));
        QVERIFY(html.contains(u"Ada"_s));
        QVERIFY(html.contains(u"2026"_s));
        QVERIFY(html.contains(u"Body text"_s));
        QVERIFY(!html.contains(u"Summary text"_s));
    }

    void summaryStandsInForMissingContent()
    {
        Article article = sampleArticle();
        article.content.clear();
        QVERIFY(NewsArticleBrowser::articleHtml(article, u"Feed"_s).contains(u"Summary text"_s));
    }

    void fullTextIsShownWhenTheFeedAsksForIt()
    {
        Article article = sampleArticle();
        article.fullText = u"<p>The whole page<script>steal()</script></p>"_s;
        // Only for a feed set to show full text, and still sanitized.
        QVERIFY(!NewsArticleBrowser::articleHtml(article, u"Feed"_s).contains(u"The whole page"_s));
        const QString html = NewsArticleBrowser::articleHtml(article, u"Feed"_s, true);
        QVERIFY(html.contains(u"The whole page"_s));
        QVERIFY(!html.contains(u"steal()"_s));
        QVERIFY(!html.contains(u"Body text"_s));
        // Without a downloaded page, the feed's text.
        article.fullText.clear();
        QVERIFY(NewsArticleBrowser::articleHtml(article, u"Feed"_s, true).contains(u"Body text"_s));
    }

    void sanitizerRemovesActiveContent()
    {
        const QString dirty =
            u"<p onclick=\"steal()\" class=\"x\">Keep</p>"
            u"<script type=\"text/javascript\">alert('x')</script>"
            u"<STYLE>body{display:none}</STYLE>"
            u"<iframe src=\"https://evil.example\"></iframe>"
            u"<object data=\"x.swf\"><param name=\"a\"></object>"
            u"<embed src=\"x.swf\">"
            u"<form action=\"https://evil.example\"><input name=\"q\"></form>"
            u"<a href=\"https://example.org\" onmouseover='x()'>link</a>"
            u"<img src=\"https://example.org/a.png\" onerror=steal()>"_s;
        const QString clean = NewsArticleBrowser::sanitizedContent(dirty);
        QVERIFY(clean.contains(u"Keep"_s));
        QVERIFY(clean.contains(u"href=\"https://example.org\""_s));
        QVERIFY(clean.contains(u"<img"_s));
        for (const auto &banned : {u"script"_s,
                                   u"alert"_s,
                                   u"style"_s,
                                   u"display:none"_s,
                                   u"iframe"_s,
                                   u"object"_s,
                                   u"embed"_s,
                                   u"<form"_s,
                                   u"<input"_s,
                                   u"onclick"_s,
                                   u"onmouseover"_s,
                                   u"onerror"_s,
                                   u"steal"_s}) {
            QVERIFY2(!clean.contains(banned, Qt::CaseInsensitive), qPrintable(banned + u" in "_s + clean));
        }
    }

    void noResourceIsLoaded()
    {
        NewsArticleBrowser browser;
        browser.showArticle(sampleArticle(), u"Feed"_s);
        for (const auto &url : {u"https://tracker.example/pixel.gif"_s, u"file:///etc/passwd"_s, u"/etc/passwd"_s, u"qrc:/icon.png"_s}) {
            QVERIFY2(!browser.loadResource(QTextDocument::ImageResource, QUrl(url)).isValid(), qPrintable(url));
            QVERIFY(!browser.loadResource(QTextDocument::StyleSheetResource, QUrl(url)).isValid());
        }
    }

    void externalLinksAreResolvedAndLimited()
    {
        const QUrl base(u"https://example.org/posts/kernel"_s);
        QCOMPARE(NewsArticleBrowser::externalLink(QUrl(u"/related"_s), base), QUrl(u"https://example.org/related"_s));
        QCOMPARE(NewsArticleBrowser::externalLink(QUrl(u"http://other.example/x"_s), base), QUrl(u"http://other.example/x"_s));
        QCOMPARE(NewsArticleBrowser::externalLink(QUrl(u"mailto:ada@example.org"_s), base), QUrl(u"mailto:ada@example.org"_s));
        QVERIFY(NewsArticleBrowser::externalLink(QUrl(u"javascript:alert(1)"_s), base).isEmpty());
        QVERIFY(NewsArticleBrowser::externalLink(QUrl(u"file:///etc/passwd"_s), base).isEmpty());
        QVERIFY(NewsArticleBrowser::externalLink(QUrl(u"/relative"_s), QUrl()).isEmpty());
    }

    void followingALinkDoesNotNavigate()
    {
        NewsArticleBrowser browser;
        browser.showArticle(sampleArticle(), u"Feed"_s);
        QCOMPARE(browser.baseUrl(), sampleArticle().link);
        const QString before = browser.toPlainText();
        QSignalSpy activated(&browser, &NewsArticleBrowser::linkActivated);
        Q_EMIT browser.anchorClicked(QUrl(u"/related"_s));
        QCOMPARE(activated.count(), 1);
        QCOMPARE(activated.at(0).at(0).toUrl(), QUrl(u"https://example.org/related"_s));
        QCOMPARE(browser.toPlainText(), before);

        Q_EMIT browser.anchorClicked(QUrl(u"javascript:alert(1)"_s));
        QCOMPARE(activated.count(), 1);
    }

    void placeholderReplacesTheArticle()
    {
        NewsArticleBrowser browser;
        browser.showArticle(sampleArticle(), u"Feed"_s);
        browser.showPlaceholder(u"Choose an article"_s);
        QCOMPARE(browser.toPlainText().trimmed(), u"Choose an article"_s);
        QVERIFY(browser.baseUrl().isEmpty());
    }
};

QTEST_MAIN(NewsArticleBrowserTest)
#include "newsarticlebrowsertest.moc"
