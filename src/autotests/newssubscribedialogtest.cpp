/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../news/newssubscribedialog.h"

#include <KMessageWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::FeedProbeResult;
using KMail::NewsSubscribeDialog;
using OpusMC::Feeds::FetchResult;

namespace
{
const QByteArray rssBody =
    "<?xml version=\"1.0\"?><rss version=\"2.0\"><channel><title>Example News</title>"
    "<link>https://example.org/</link><item><title>One</title><guid>1</guid></item></channel></rss>";
const QByteArray atomBody =
    "<?xml version=\"1.0\" encoding=\"utf-8\"?><feed xmlns=\"http://www.w3.org/2005/Atom\"><title>Example Atom</title>"
    "<id>urn:x</id><updated>2026-12-01T00:00:00Z</updated></feed>";

QByteArray page(const QStringList &feeds)
{
    QByteArray html = "<html><head><title>Example</title>";
    for (const QString &feed : feeds) {
        html += "<link rel=\"alternate\" type=\"application/rss+xml\" href=\"" + feed.toUtf8() + "\">";
    }
    return html + "</head><body>Hello</body></html>";
}

FetchResult ok(const QByteArray &body, const QUrl &finalAddress)
{
    FetchResult result;
    result.outcome = FetchResult::Outcome::Changed;
    result.body = body;
    result.finalAddress = finalAddress;
    return result;
}

FetchResult failed(const QString &error)
{
    FetchResult result;
    result.outcome = FetchResult::Outcome::Failed;
    result.error = error;
    return result;
}

/** Answers downloads from a table at once and records the addresses asked for. */
struct FakeWeb {
    QHash<QUrl, FetchResult> responses;
    QList<QUrl> requested;
    QList<OpusMC::Feeds::Credentials> credentials;

    NewsSubscribeDialog::Download download()
    {
        return [this](const QUrl &address, const OpusMC::Feeds::Credentials &sent, std::function<void(const FetchResult &)> done) {
            requested.append(address);
            credentials.append(sent);
            done(responses.value(address, failed(u"Not found"_s)));
        };
    }
};

QPushButton *subscribeButton(const NewsSubscribeDialog &dialog)
{
    return dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
}
} // namespace

class NewsSubscribeDialogTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void probeRecognisesFeeds()
    {
        const QUrl address(u"http://example.org/feed"_s);
        const QUrl redirected(u"https://example.org/feed"_s);
        const FeedProbeResult rss = KMail::probeFeed(address, ok(rssBody, redirected));
        QCOMPARE(rss.kind, FeedProbeResult::Kind::Feed);
        QCOMPARE(rss.title, u"Example News"_s);
        QCOMPARE(rss.address, redirected);

        const FeedProbeResult atom = KMail::probeFeed(address, ok(atomBody, {}));
        QCOMPARE(atom.kind, FeedProbeResult::Kind::Feed);
        QCOMPARE(atom.title, u"Example Atom"_s);
        QCOMPARE(atom.address, address);
    }

    void probeListsFeedsAdvertisedByAPage()
    {
        const QUrl address(u"https://example.org/blog/"_s);
        const FeedProbeResult result = KMail::probeFeed(address, ok(page({u"/feed.xml"_s, u"https://other.example/atom"_s}), address));
        QCOMPARE(result.kind, FeedProbeResult::Kind::Page);
        QCOMPARE(result.candidates, (QList<QUrl>{QUrl(u"https://example.org/feed.xml"_s), QUrl(u"https://other.example/atom"_s)}));
    }

    void probeExplainsFailures()
    {
        const QUrl address(u"https://example.org/"_s);
        const FeedProbeResult plain = KMail::probeFeed(address, ok(page({}), address));
        QCOMPARE(plain.kind, FeedProbeResult::Kind::Failed);
        QVERIFY(!plain.error.isEmpty());

        const FeedProbeResult down = KMail::probeFeed(address, failed(u"Connection refused"_s));
        QCOMPARE(down.kind, FeedProbeResult::Kind::Failed);
        QVERIFY(down.error.contains(u"Connection refused"_s));

        FetchResult notModified;
        notModified.outcome = FetchResult::Outcome::NotModified;
        QCOMPARE(KMail::probeFeed(address, notModified).kind, FeedProbeResult::Kind::Failed);
    }

    void feedAddressIsReadyToSubscribe()
    {
        FakeWeb web;
        web.responses.insert(QUrl(u"https://example.org/feed"_s), ok(rssBody, QUrl(u"https://example.org/feed"_s)));
        NewsSubscribeDialog dialog({u"Local Feeds"_s, u"Tech"_s}, web.download());
        QVERIFY(!subscribeButton(dialog)->isEnabled());

        dialog.setAddress(u"example.org/feed"_s);
        dialog.find();
        QCOMPARE(web.requested, (QList<QUrl>{QUrl(u"https://example.org/feed"_s)}));
        QCOMPARE(dialog.feedAddress(), QUrl(u"https://example.org/feed"_s));
        QCOMPARE(dialog.feedName(), u"Example News"_s);
        QVERIFY(subscribeButton(dialog)->isEnabled());
        QCOMPARE(dialog.location(), 0);

        auto location = dialog.findChild<QComboBox *>();
        QCOMPARE(location->count(), 2);
        QCOMPARE(location->itemText(0), u"Local Feeds"_s);
        location->setCurrentIndex(1);
        QCOMPARE(dialog.location(), 1);

        auto name = dialog.findChild<QLineEdit *>(u"feedName"_s);
        name->setText(u"   "_s);
        QVERIFY(!subscribeButton(dialog)->isEnabled());
        name->setText(u"My name"_s);
        QCOMPARE(dialog.feedName(), u"My name"_s);
        QVERIFY(subscribeButton(dialog)->isEnabled());

        // Editing the address again asks for a new search.
        dialog.findChild<QLineEdit *>(u"feedAddress"_s)->setText(u"https://example.org/other"_s);
        QVERIFY(dialog.feedAddress().isEmpty());
        QVERIFY(!subscribeButton(dialog)->isEnabled());
    }

    void pageWithOneFeedOpensIt()
    {
        FakeWeb web;
        const QUrl blog(u"https://example.org/blog"_s);
        web.responses.insert(blog, ok(page({u"/feed"_s}), blog));
        web.responses.insert(QUrl(u"https://example.org/feed"_s), ok(rssBody, QUrl(u"https://example.org/feed"_s)));
        NewsSubscribeDialog dialog({}, web.download());
        dialog.setAddress(blog.toString());
        dialog.find();
        QCOMPARE(web.requested.size(), 2);
        QCOMPARE(dialog.feedAddress(), QUrl(u"https://example.org/feed"_s));
        QVERIFY(dialog.findChild<QListWidget *>()->isHidden());
    }

    void pageWithSeveralFeedsOffersAChoice()
    {
        FakeWeb web;
        const QUrl blog(u"https://example.org/blog"_s);
        web.responses.insert(blog, ok(page({u"/rss"_s, u"/atom"_s}), blog));
        web.responses.insert(QUrl(u"https://example.org/atom"_s), ok(atomBody, QUrl(u"https://example.org/atom"_s)));
        NewsSubscribeDialog dialog({}, web.download());
        dialog.setAddress(blog.toString());
        dialog.find();
        auto candidates = dialog.findChild<QListWidget *>();
        QVERIFY(!candidates->isHidden());
        QCOMPARE(candidates->count(), 2);
        QVERIFY(dialog.feedAddress().isEmpty());
        QVERIFY(!subscribeButton(dialog)->isEnabled());

        candidates->setCurrentRow(1);
        QCOMPARE(dialog.feedAddress(), QUrl(u"https://example.org/atom"_s));
        QCOMPARE(dialog.feedName(), u"Example Atom"_s);
        QVERIFY(subscribeButton(dialog)->isEnabled());

        // A candidate that fails leaves nothing chosen and says why.
        candidates->setCurrentRow(0);
        QVERIFY(dialog.feedAddress().isEmpty());
        QVERIFY(dialog.findChild<KMessageWidget *>()->isVisibleTo(&dialog));
    }

    void invalidAddressesAreRefusedWithoutDownloading()
    {
        FakeWeb web;
        NewsSubscribeDialog dialog({}, web.download());
        for (const auto &address : {u"ftp://example.org/feed"_s, u"file:///etc/passwd"_s, u""_s}) {
            dialog.setAddress(address);
            dialog.find();
            QVERIFY(dialog.feedAddress().isEmpty());
        }
        QVERIFY(web.requested.isEmpty());
        QVERIFY(dialog.findChild<KMessageWidget *>()->isVisibleTo(&dialog));
    }

    void protectedFeedsAskForCredentialsAndUseThem()
    {
        FakeWeb web;
        const QUrl address(u"https://example.org/private"_s);
        FetchResult denied = failed(u"This feed needs a user name and password."_s);
        denied.authenticationRequired = true;
        web.responses.insert(address, denied);
        NewsSubscribeDialog dialog({u"Local Feeds"_s}, web.download());
        auto needsPassword = dialog.findChild<QCheckBox *>(u"feedNeedsPassword"_s);
        auto user = dialog.findChild<QLineEdit *>(u"feedUser"_s);
        auto password = dialog.findChild<QLineEdit *>(u"feedPassword"_s);
        QVERIFY(needsPassword && user && password);
        QVERIFY(!needsPassword->isChecked());
        QVERIFY(!user->isVisibleTo(&dialog));
        QVERIFY(dialog.credentials().isEmpty());

        // A 401 answer opens the credentials and keeps the feed unfound.
        dialog.setAddress(address.toString());
        dialog.find();
        QVERIFY(web.credentials.constFirst().isEmpty());
        QVERIFY(needsPassword->isChecked());
        QVERIFY(user->isVisibleTo(&dialog));
        QCOMPARE(password->echoMode(), QLineEdit::Password);
        QVERIFY(dialog.feedAddress().isEmpty());

        // Find again sends them, and the dialog returns them for the keychain.
        user->setText(u" alice "_s);
        password->setText(u"secret"_s);
        web.responses.insert(address, ok(rssBody, address));
        dialog.find();
        QCOMPARE(web.credentials.constLast().user, u"alice"_s);
        QCOMPARE(web.credentials.constLast().password, u"secret"_s);
        QCOMPARE(dialog.feedAddress(), address);
        QCOMPARE(dialog.credentials().user, u"alice"_s);

        // Unchecking means no credentials, whatever the fields hold.
        needsPassword->setChecked(false);
        QVERIFY(dialog.credentials().isEmpty());
    }

    void lateAnswersAreIgnored()
    {
        std::function<void(const FetchResult &)> pending;
        NewsSubscribeDialog dialog({}, [&pending](const QUrl &, const OpusMC::Feeds::Credentials &, std::function<void(const FetchResult &)> done) {
            pending = std::move(done);
        });
        dialog.setAddress(u"https://example.org/first"_s);
        dialog.find();
        auto first = pending;
        dialog.setAddress(u"https://example.org/second"_s);
        dialog.find();
        first(ok(rssBody, QUrl(u"https://example.org/first"_s)));
        QVERIFY(dialog.feedAddress().isEmpty());
        pending(ok(atomBody, QUrl(u"https://example.org/second"_s)));
        QCOMPARE(dialog.feedAddress(), QUrl(u"https://example.org/second"_s));
    }
};

QTEST_MAIN(NewsSubscribeDialogTest)
#include "newssubscribedialogtest.moc"
