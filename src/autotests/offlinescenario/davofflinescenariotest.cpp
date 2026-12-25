/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

/*
 * Opt-in check of the offline scenario (docs/philosophy/scope.md#offline-scenario)
 * for calendars and contacts, with KDE's DAV groupware resource against a local
 * CalDAV/CardDAV server such as the Radicale service in dev/compose.yaml. It is
 * skipped unless OPUS_MC_TEST_DAV_URL, OPUS_MC_TEST_DAV_USER, and
 * OPUS_MC_TEST_DAV_PASSWORD are set, so CI only builds it. Use synthetic test
 * accounts only: it creates and then deletes a calendar and an address book
 * under the account's home collection.
 *
 * The resource reads its password only from the keychain, so the test needs a
 * Secret Service on the test session bus. It starts gnome-keyring-daemon when
 * none is running and skips when neither is available.
 *
 * It syncs an event and a contact, takes the resource offline, changes the
 * event, adds a contact, and deletes the synced contact, checks that the server
 * has seen none of it, brings the resource back online, and checks that all
 * three changes reached the server, reading the server directly over HTTP.
 *
 * When the Opus MC conflict guard agent is available, it then changes the event
 * offline while the server gets a different change, and checks that both
 * versions survive on the server and in Akonadi (#281).
 */

#include "../../accounts/changejournal.h"
#include "../../accounts/conflictreport.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ItemCreateJob>
#include <Akonadi/ItemDeleteJob>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <Akonadi/ServerManager>
#include <akonadi/qtest_akonadi.h>

#include <qt6keychain/keychain.h>

#include <QApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDateTime>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTest>
#include <QTimer>

#include <algorithm>
#include <memory>

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr int timeoutMs = 90000;

struct DavResponse {
    int status = 0;
    QByteArray body;
};

/** A minimal blocking WebDAV client for setting up and checking what the server holds. */
class DavProbe
{
public:
    void setCredentials(const QString &user, const QString &password)
    {
        mAuthorization = "Basic " + (user + u':' + password).toUtf8().toBase64();
    }

    DavResponse send(const QByteArray &verb, const QUrl &url, const QByteArray &body = {}, const QByteArray &contentType = {}, const QByteArray &depth = {})
    {
        QNetworkRequest request(url);
        request.setRawHeader("Authorization", mAuthorization);
        if (!contentType.isEmpty()) {
            request.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
        }
        if (!depth.isEmpty()) {
            request.setRawHeader("Depth", depth);
        }
        QNetworkReply *reply = mNetwork.sendCustomRequest(request, verb, body);
        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        QTimer::singleShot(15000, &loop, &QEventLoop::quit);
        loop.exec();
        DavResponse response;
        if (reply->isFinished()) {
            response.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            response.body = reply->readAll();
        } else {
            reply->abort();
        }
        reply->deleteLater();
        return response;
    }

    /** Returns the bodies of every resource in the collection at @p url. */
    QList<QByteArray> contents(const QUrl &url)
    {
        QList<QByteArray> found;
        const DavResponse listing = send("PROPFIND", url, {}, {}, "1");
        static const QRegularExpression href(u"<(?:[A-Za-z0-9]+:)?href>([^<]+)</(?:[A-Za-z0-9]+:)?href>"_s);
        auto matches = href.globalMatch(QString::fromUtf8(listing.body));
        while (matches.hasNext()) {
            const QUrl resource = url.resolved(QUrl(matches.next().captured(1)));
            if (resource.path() != url.path()) {
                found.append(send("GET", resource).body);
            }
        }
        return found;
    }

private:
    QNetworkAccessManager mNetwork;
    QByteArray mAuthorization;
};

/** Stores @p password in the keychain the way the DAV resource reads it, or returns false. */
bool storePassword(const QString &key, const QString &password)
{
    auto job = new QKeychain::WritePasswordJob(u"Passwords"_s);
    job->setKey(key);
    job->setTextData(password);
    auto result = std::make_shared<std::optional<bool>>();
    QObject::connect(job, &QKeychain::Job::finished, job, [result](QKeychain::Job *finished) {
        *result = finished->error() == QKeychain::NoError;
    });
    job->start();
    (void)QTest::qWaitFor(
        [result] {
            return result->has_value();
        },
        20000);
    return result->value_or(false);
}

QByteArray eventData(const QString &uid, const QString &summary)
{
    const QDateTime start = QDateTime::currentDateTimeUtc().addDays(1);
    const QString format = u"yyyyMMddTHHmmssZ"_s;
    return u"BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//Opus MC//Offline scenario//EN\r\nBEGIN:VEVENT\r\nUID:%1\r\nDTSTAMP:%2\r\nDTSTART:%3\r\n"
           u"DTEND:%4\r\nSUMMARY:%5\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n"_s
               .arg(uid, QDateTime::currentDateTimeUtc().toString(format), start.toString(format), start.addSecs(3600).toString(format), summary)
               .toUtf8();
}

QByteArray contactData(const QString &uid, const QString &name)
{
    return u"BEGIN:VCARD\r\nVERSION:3.0\r\nUID:%1\r\nFN:%2\r\nN:%2;;;;\r\nEMAIL:offline@example.test\r\nEND:VCARD\r\n"_s.arg(uid, name).toUtf8();
}
} // namespace

class DavOfflineScenarioTest : public QObject
{
    Q_OBJECT
private:
    QUrl mHome;
    QUrl mCalendar;
    QUrl mAddressBook;
    QString mUser;
    QString mPassword;
    QString mStamp;
    Akonadi::AgentInstance mInstance;
    DavProbe mServer;
    QProcess mKeyring;
    bool mCreatedCollections = false;

    QString syncedEvent() const
    {
        return u"Synced event "_s + mStamp;
    }
    QString changedEvent() const
    {
        return u"Changed offline "_s + mStamp;
    }
    QString syncedContact() const
    {
        return u"Synced contact "_s + mStamp;
    }
    QString createdContact() const
    {
        return u"Created offline "_s + mStamp;
    }
    QString localEdit() const
    {
        return u"Edited here "_s + mStamp;
    }
    QString serverEdit() const
    {
        return u"Edited on the server "_s + mStamp;
    }

    /** Makes sure a Secret Service answers on the test session bus. */
    bool ensureKeychain()
    {
        const QString secrets = u"org.freedesktop.secrets"_s;
        if (QDBusConnection::sessionBus().interface()->isServiceRegistered(secrets).value()) {
            return true;
        }
        const QString daemon = QStandardPaths::findExecutable(u"gnome-keyring-daemon"_s);
        if (daemon.isEmpty()) {
            return false;
        }
        // --unlock creates and unlocks a login keyring with the password read from stdin.
        mKeyring.start(daemon, {u"--foreground"_s, u"--unlock"_s, u"--components=secrets"_s});
        if (!mKeyring.waitForStarted(10000)) {
            return false;
        }
        mKeyring.write("opus-mc-test");
        mKeyring.closeWriteChannel();
        return QTest::qWaitFor(
            [&] {
                return QDBusConnection::sessionBus().interface()->isServiceRegistered(secrets).value();
            },
            15000);
    }

    QList<Akonadi::Collection> collections()
    {
        auto job = new Akonadi::CollectionFetchJob(Akonadi::Collection::root(), Akonadi::CollectionFetchJob::Recursive, this);
        job->fetchScope().setResource(mInstance.identifier());
        return job->exec() ? job->collections() : QList<Akonadi::Collection>();
    }

    Akonadi::Collection collectionAt(const QUrl &url)
    {
        // Remote ids are full, percent-encoded URLs; the folder name is unique to this run.
        const QString folder = url.path().section(u'/', -2, -2);
        const auto all = collections();
        for (const Akonadi::Collection &collection : all) {
            if (collection.remoteId().contains(folder)) {
                return collection;
            }
        }
        return {};
    }

    /** Returns the item whose serialized payload contains @p text, looking in every collection of the resource. */
    Akonadi::Item itemContaining(const QString &text)
    {
        const QByteArray needle = text.toUtf8();
        const auto all = collections();
        for (const Akonadi::Collection &collection : all) {
            auto job = new Akonadi::ItemFetchJob(collection, this);
            job->fetchScope().fetchFullPayload(true);
            if (!job->exec()) {
                continue;
            }
            const auto items = job->items();
            for (const Akonadi::Item &item : items) {
                // Raw data keeps the test independent of the KCalendarCore and KContacts versions.
                if (item.payloadData().contains(needle)) {
                    return item;
                }
            }
        }
        return {};
    }

    bool hasConflictReport() const
    {
        const auto conflicts = KMail::ConflictReport::unseen(KMail::ConflictReport::read(KMail::ConflictReport::path()), mInstance.identifier(), {});
        return std::any_of(conflicts.cbegin(), conflicts.cend(), [this](const KMail::ConflictReport::Conflict &conflict) {
            return conflict.kept && conflict.title == localEdit();
        });
    }

    bool serverHas(const QUrl &collection, const QString &text)
    {
        const QByteArray needle = text.toUtf8();
        const auto bodies = mServer.contents(collection);
        return std::any_of(bodies.cbegin(), bodies.cend(), [&](const QByteArray &body) {
            return body.contains(needle);
        });
    }

private Q_SLOTS:
    void initTestCase()
    {
        const QString base = qEnvironmentVariable("OPUS_MC_TEST_DAV_URL");
        mUser = qEnvironmentVariable("OPUS_MC_TEST_DAV_USER");
        mPassword = qEnvironmentVariable("OPUS_MC_TEST_DAV_PASSWORD");
        if (base.isEmpty() || mUser.isEmpty() || mPassword.isEmpty()) {
            QSKIP("Set OPUS_MC_TEST_DAV_URL, _USER, and _PASSWORD to a synthetic test account to run the offline scenario.");
        }
        AkonadiTest::checkTestIsIsolated();
        if (!ensureKeychain()) {
            QSKIP("The DAV resource reads its password from the keychain: install gnome-keyring or run a Secret Service on the test bus.");
        }

        mStamp = QString::number(QDateTime::currentMSecsSinceEpoch());
        mServer.setCredentials(mUser, mPassword);
        mHome = QUrl(base.endsWith(u'/') ? base : QString(base + u'/')).resolved(QUrl(QString::fromLatin1(QUrl::toPercentEncoding(mUser)) + u'/'));
        // Radicale creates the home collection on the first authenticated request.
        QCOMPARE(mServer.send("PROPFIND", mHome, {}, {}, "0").status, 207);

        mCalendar = mHome.resolved(QUrl(u"opus-offline-%1-calendar/"_s.arg(mStamp)));
        mAddressBook = mHome.resolved(QUrl(u"opus-offline-%1-contacts/"_s.arg(mStamp)));
        const QByteArray calendar =
            "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<C:mkcalendar xmlns:D=\"DAV:\" xmlns:C=\"urn:ietf:params:xml:ns:caldav\"><D:set><D:prop>"
            "<D:displayname>Offline scenario</D:displayname><C:supported-calendar-component-set><C:comp name=\"VEVENT\"/>"
            "</C:supported-calendar-component-set></D:prop></D:set></C:mkcalendar>";
        const QByteArray addressBook =
            "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<D:mkcol xmlns:D=\"DAV:\" xmlns:A=\"urn:ietf:params:xml:ns:carddav\"><D:set><D:prop>"
            "<D:resourcetype><D:collection/><A:addressbook/></D:resourcetype><D:displayname>Offline scenario</D:displayname></D:prop></D:set></D:mkcol>";
        QCOMPARE(mServer.send("MKCALENDAR", mCalendar, calendar, "application/xml").status, 201);
        mCreatedCollections = true;
        QCOMPARE(mServer.send("MKCOL", mAddressBook, addressBook, "application/xml").status, 201);
        QCOMPARE(mServer.send("PUT", mCalendar.resolved(QUrl(u"synced.ics"_s)), eventData(u"synced-"_s + mStamp, syncedEvent()), "text/calendar").status, 201);
        QCOMPARE(mServer.send("PUT", mAddressBook.resolved(QUrl(u"synced.vcf"_s)), contactData(u"synced-"_s + mStamp, syncedContact()), "text/vcard").status,
                 201);

        auto create = new Akonadi::AgentInstanceCreateJob(u"akonadi_davgroupware_resource"_s, this);
        AKVERIFYEXEC(create);
        mInstance = create->instance();
        // The key the resource uses for its default password.
        QVERIFY2(storePassword(mInstance.identifier() + u",$default$"_s, mPassword), "Cannot store the password in the keychain");

        const QString service = Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, mInstance.identifier());
        QDBusInterface settings(service, u"/Settings"_s, u"org.kde.Akonadi.davGroupware.Settings"_s);
        QTRY_VERIFY_WITH_TIMEOUT(settings.isValid(), 30000);
        settings.call(u"setDefaultUsername"_s, mUser);
        const QString home = mHome.toString();
        settings.call(u"setRemoteUrls"_s, QStringList{u"$default$|CalDav|"_s + home, u"$default$|CardDav|"_s + home});
        const QDBusReply<void> saved = settings.call(u"save"_s);
        QVERIFY2(saved.isValid(), qPrintable(saved.error().message()));
        mInstance.reconfigure();
    }

    void cleanupTestCase()
    {
        if (mCreatedCollections) {
            mServer.send("DELETE", mCalendar);
            mServer.send("DELETE", mAddressBook);
        }
        if (mKeyring.state() != QProcess::NotRunning) {
            mKeyring.terminate();
            mKeyring.waitForFinished(5000);
        }
    }

    void downloadsBeforeGoingOffline()
    {
        QTRY_VERIFY_WITH_TIMEOUT(itemContaining(syncedEvent()).isValid(), timeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(itemContaining(syncedContact()).isValid(), timeoutMs);
    }

    void changesMadeOfflineReachTheServerWhenBackOnline()
    {
        mInstance.setIsOnline(false);
        QTRY_VERIFY_WITH_TIMEOUT(!Akonadi::AgentManager::self()->instance(mInstance.identifier()).isOnline(), 30000);

        // Offline: change the event, add a contact, and delete the synced contact; each applies locally at once.
        Akonadi::Item synced = itemContaining(syncedEvent());
        QVERIFY(synced.isValid());
        QByteArray changed = synced.payloadData();
        changed.replace(syncedEvent().toUtf8(), changedEvent().toUtf8());
        synced.setPayloadFromData(changed);
        auto modify = new Akonadi::ItemModifyJob(synced, this);
        AKVERIFYEXEC(modify);
        QVERIFY(itemContaining(changedEvent()).isValid());

        const Akonadi::Collection addressBook = collectionAt(mAddressBook);
        QVERIFY(addressBook.isValid());
        Akonadi::Item added(u"text/directory"_s);
        added.setPayloadFromData(contactData(u"created-"_s + mStamp, createdContact()));
        auto add = new Akonadi::ItemCreateJob(added, addressBook, this);
        AKVERIFYEXEC(add);
        QVERIFY(itemContaining(createdContact()).isValid());

        const Akonadi::Item removed = itemContaining(syncedContact());
        QVERIFY(removed.isValid());
        auto remove = new Akonadi::ItemDeleteJob(removed, this);
        AKVERIFYEXEC(remove);
        QVERIFY(!itemContaining(syncedContact()).isValid());

        // The changes wait in the resource's journal, as the Accounts window shows (#255).
        const QString journal = KMail::ChangeJournal::path(mInstance.identifier());
        QTRY_VERIFY_WITH_TIMEOUT(KMail::ChangeJournal::pendingChanges(journal).value_or(0) >= 3, 30000);

        // The server has seen none of it.
        QTest::qWait(3000);
        QVERIFY(serverHas(mCalendar, syncedEvent()));
        QVERIFY(!serverHas(mCalendar, changedEvent()));
        QVERIFY(!serverHas(mAddressBook, createdContact()));
        QVERIFY(serverHas(mAddressBook, syncedContact()));

        // Back online: the recorded changes are sent.
        mInstance.setIsOnline(true);
        QTRY_VERIFY_WITH_TIMEOUT(serverHas(mCalendar, changedEvent()), timeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(serverHas(mAddressBook, createdContact()), timeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(!serverHas(mAddressBook, syncedContact()), timeoutMs);
        QTRY_COMPARE_WITH_TIMEOUT(KMail::ChangeJournal::pendingChanges(journal), std::optional<qint64>(0), timeoutMs);
        QVERIFY(!serverHas(mCalendar, syncedEvent()));
    }

    void conflictingChangesKeepBothVersions()
    {
        const QString guardType = u"akonadi_opusmc_conflictguard_agent"_s;
        if (!Akonadi::AgentManager::self()->type(guardType).isValid()) {
            QSKIP("The conflict guard agent is not installed.");
        }
        auto guard = new Akonadi::AgentInstanceCreateJob(guardType, this);
        AKVERIFYEXEC(guard);
        // Let it learn the items before anything changes.
        QTest::qWait(5000);

        mInstance.setIsOnline(false);
        QTRY_VERIFY_WITH_TIMEOUT(!Akonadi::AgentManager::self()->instance(mInstance.identifier()).isOnline(), 30000);
        Akonadi::Item event = itemContaining(changedEvent());
        QVERIFY(event.isValid());
        QByteArray edited = event.payloadData();
        edited.replace(changedEvent().toUtf8(), localEdit().toUtf8());
        event.setPayloadFromData(edited);
        auto modify = new Akonadi::ItemModifyJob(event, this);
        AKVERIFYEXEC(modify);

        // Meanwhile the event changes on the server too.
        const int replaced =
            mServer.send("PUT", mCalendar.resolved(QUrl(u"synced.ics"_s)), eventData(u"synced-"_s + mStamp, serverEdit()), "text/calendar").status;
        QVERIFY2(replaced == 201 || replaced == 204, qPrintable(QString::number(replaced)));

        // Back online the server's version wins, and the local one is kept as a copy next to it.
        mInstance.setIsOnline(true);
        QTRY_VERIFY_WITH_TIMEOUT(serverHas(mCalendar, serverEdit()), timeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(serverHas(mCalendar, localEdit() + u" (conflict copy)"_s), timeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(itemContaining(serverEdit()).isValid(), timeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(itemContaining(localEdit()).isValid(), timeoutMs);
        QVERIFY(itemContaining(serverEdit()).id() != itemContaining(localEdit()).id());
        // The Accounts window reports it for the account (#255).
        QTRY_VERIFY_WITH_TIMEOUT(hasConflictReport(), 30000);
        const QString journal = KMail::ChangeJournal::path(mInstance.identifier());
        QTRY_COMPARE_WITH_TIMEOUT(KMail::ChangeJournal::pendingChanges(journal), std::optional<qint64>(0), timeoutMs);
    }
};

QTEST_AKONADIMAIN(DavOfflineScenarioTest)

#include "davofflinescenariotest.moc"
