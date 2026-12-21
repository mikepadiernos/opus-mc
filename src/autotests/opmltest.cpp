/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../news/opml.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::OpmlDocument;
using KMail::OpmlFeed;

class OpmlTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void readsFeedsAndFolders()
    {
        const QByteArray data =
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<opml version=\"1.0\">\n"
            "  <head><title>My Feeds</title></head>\n"
            "  <body>\n"
            "    <outline type=\"rss\" text=\"Top Text\" title=\"Top\" xmlUrl=\"https://top.example/feed\" htmlUrl=\"https://top.example/\"/>\n"
            "    <outline text=\"Tech\">\n"
            "      <outline type=\"rss\" text=\"KDE\" xmlUrl=\"https://planet.kde.org/atom.xml\"/>\n"
            "      <outline text=\"Deeper\">\n"
            "        <outline type=\"rss\" xmlUrl=\"http://deep.example/rss\"/>\n"
            "      </outline>\n"
            "    </outline>\n"
            "    <outline title=\"Empty Folder\"/>\n"
            "    <outline type=\"rss\" text=\"Duplicate\" xmlUrl=\"https://top.example/feed\"/>\n"
            "    <outline type=\"rss\" text=\"FTP\" xmlUrl=\"ftp://files.example/feed\"/>\n"
            "  </body>\n"
            "</opml>";
        QString error;
        const auto document = KMail::parseOpml(data, &error);
        QVERIFY2(document, qPrintable(error));
        QCOMPARE(document->title, u"My Feeds"_s);
        QCOMPARE(document->folders, (QStringList{u"Tech"_s, u"Empty Folder"_s}));
        QCOMPARE(document->feeds.size(), 3);
        QCOMPARE(document->feeds.at(0), (OpmlFeed{QUrl(u"https://top.example/feed"_s), u"Top"_s, QUrl(u"https://top.example/"_s), {}}));
        QCOMPARE(document->feeds.at(1), (OpmlFeed{QUrl(u"https://planet.kde.org/atom.xml"_s), u"KDE"_s, {}, u"Tech"_s}));
        // Deeper folders fold into their top-level folder; a missing title stays empty.
        QCOMPARE(document->feeds.at(2), (OpmlFeed{QUrl(u"http://deep.example/rss"_s), {}, {}, u"Tech"_s}));
        QCOMPARE(document->skipped, (QStringList{u"ftp://files.example/feed"_s}));
    }

    void attributeNamesAreCaseInsensitive()
    {
        const QByteArray data = "<opml version=\"2.0\"><body><outline TEXT=\"Lower\" xmlurl=\"https://example.org/feed\"/></body></opml>";
        const auto document = KMail::parseOpml(data);
        QVERIFY(document);
        QCOMPARE(document->feeds.size(), 1);
        QCOMPARE(document->feeds.at(0).title, u"Lower"_s);
    }

    void refusesWhatIsNotOpml()
    {
        QString error;
        QVERIFY(!KMail::parseOpml("<rss version=\"2.0\"><channel/></rss>", &error));
        QVERIFY(!error.isEmpty());
        error.clear();
        QVERIFY(!KMail::parseOpml("<opml><body><outline", &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!KMail::parseOpml(QByteArray()));
    }

    void writesWhatItReads()
    {
        OpmlDocument document;
        document.title = u"Export & <test>"_s;
        document.folders = {u"News & Views"_s, u"Empty"_s};
        document.feeds = {
            {QUrl(u"https://a.example/feed?x=1&y=2"_s), u"A \"quoted\" <feed>"_s, QUrl(u"https://a.example/"_s), {}},
            {QUrl(u"https://b.example/atom"_s), u"B"_s, {}, u"News & Views"_s},
        };
        const QByteArray data = KMail::writeOpml(document);
        QVERIFY(data.startsWith("<?xml"));
        QVERIFY(data.contains("version=\"2.0\""));
        const auto read = KMail::parseOpml(data);
        QVERIFY(read);
        QCOMPARE(read->title, document.title);
        QCOMPARE(read->folders, document.folders);
        QCOMPARE(read->feeds, document.feeds);
        QVERIFY(read->skipped.isEmpty());
    }

    void namesAreMadeUnique()
    {
        QCOMPARE(KMail::uniqueName(u"Blog"_s, {}), u"Blog"_s);
        QCOMPARE(KMail::uniqueName(u"Blog"_s, {u"Blog"_s}), u"Blog (2)"_s);
        QCOMPARE(KMail::uniqueName(u"Blog"_s, {u"Blog"_s, u"Blog (2)"_s}), u"Blog (3)"_s);
    }
};

QTEST_GUILESS_MAIN(OpmlTest)
#include "opmltest.moc"
