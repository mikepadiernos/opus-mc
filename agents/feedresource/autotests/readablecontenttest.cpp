/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../readablecontent.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
using OpusMC::Feeds::readableContent;

namespace
{
const QString longText = u"This sentence is part of the story the reader came for. "_s.repeated(6);
const QUrl pageAddress(u"https://news.example.org/2026/12/story.html"_s);
}

class ReadableContentTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void takesTheArticle()
    {
        const QString page = u"<html><head><script>track()</script><style>p{}</style></head><body>"
                             u"<header><p>Site name and a long tagline that is not the story at all, repeated to be long enough to matter.</p></header>"
                             u"<nav><a href=\"/\">Home</a></nav>"
                             u"<article><h1>Story</h1><p>"_s
            + longText + u"</p><p>Second paragraph.</p></article>"
                         u"<aside><p>"_s
            + longText + u"</p></aside><footer>Copyright</footer></body></html>"_s;
        const QString text = readableContent(page, pageAddress);
        QVERIFY(text.startsWith(u"<h1>Story</h1>"_s));
        QVERIFY(text.contains(u"Second paragraph."_s));
        QVERIFY(!text.contains(u"track()"_s));
        QVERIFY(!text.contains(u"Home"_s));
        QVERIFY(!text.contains(u"Copyright"_s));
        QVERIFY(!text.contains(u"tagline"_s));
    }

    void findsTheTextWithoutArticleElements()
    {
        const QString page = u"<body><div id=\"page\"><div class=\"menu\"><p>Short link list</p></div>"
                             u"<div class=\"content\"><div class=\"post\"><p>"_s
            + longText + u"<p>An unclosed paragraph that still counts."
                         u"</div><div class=\"share\"><p>Share this</p></div></div></div></body>"_s;
        const QString text = readableContent(page, pageAddress);
        QVERIFY(text.contains(u"An unclosed paragraph"_s));
        // The narrowest element that holds most of the text.
        QVERIFY(!text.contains(u"Share this"_s));
        QVERIFY(!text.contains(u"Short link list"_s));
    }

    void prefersMainWhenArticlesAreShort()
    {
        const QString page = u"<body><article><p>Teaser</p></article><main><p>"_s + longText + u"</p></main></body>"_s;
        const QString text = readableContent(page, pageAddress);
        QVERIFY(text.contains(u"part of the story"_s));
        QVERIFY(!text.contains(u"Teaser"_s));
    }

    void makesLinksAbsolute()
    {
        const QString page = u"<article><p>"_s + longText
            + u"<a href=\"../11/older.html\">older</a> <img src='/images/photo.jpg'> <a href=\"https://elsewhere.example/\">away</a></p></article>"_s;
        const QString text = readableContent(page, pageAddress);
        QVERIFY(text.contains(u"href=\"https://news.example.org/2026/11/older.html\""_s));
        QVERIFY(text.contains(u"src='https://news.example.org/images/photo.jpg'"_s));
        QVERIFY(text.contains(u"href=\"https://elsewhere.example/\""_s));
    }

    void shortPagesHaveNoArticle()
    {
        QVERIFY(readableContent(u"<html><body><p>Not found</p></body></html>"_s, pageAddress).isEmpty());
        QVERIFY(readableContent(QString(), pageAddress).isEmpty());
        QVERIFY(readableContent(u"x"_s.repeated(OpusMC::Feeds::maximumPageSize + 1), pageAddress).isEmpty());
    }
};

QTEST_GUILESS_MAIN(ReadableContentTest)
#include "readablecontenttest.moc"
