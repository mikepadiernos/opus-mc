/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

/*
 * Opt-in check of the offline scenario (docs/philosophy/scope.md#offline-scenario)
 * for mail, with KDE's IMAP resource against a local IMAP server such as the
 * Dovecot service in dev/compose.yaml. It is skipped unless
 * OPUS_MC_TEST_IMAP_HOST, OPUS_MC_TEST_IMAP_PORT, OPUS_MC_TEST_IMAP_USER, and
 * OPUS_MC_TEST_IMAP_PASSWORD are set, so CI only builds it. Use synthetic test
 * accounts only: it adds messages to the account's INBOX.
 *
 * It syncs the INBOX, takes the resource offline, flags a message and adds a
 * new one, checks that the server has seen neither change, brings the resource
 * back online, and checks that both reached the server, reading the server
 * directly over IMAP.
 */

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ItemCreateJob>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <Akonadi/ServerManager>
#include <akonadi/qtest_akonadi.h>

#include <QApplication>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDateTime>
#include <QRegularExpression>
#include <QTcpSocket>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr int timeoutMs = 90000;

/** A minimal blocking IMAP client for checking what the server holds. */
class ImapProbe
{
public:
    bool connectTo(const QString &host, quint16 port, const QString &user, const QString &password)
    {
        mSocket.connectToHost(host, port);
        if (!mSocket.waitForConnected(10000) || !readUntil("* OK")) {
            return false;
        }
        return command(u"LOGIN \"%1\" \"%2\""_s.arg(user, password)).contains(" OK") && command(u"SELECT INBOX"_s).contains(" OK");
    }

    /** Sends @p text and returns every line up to and including the tagged response. */
    QByteArray command(const QString &text)
    {
        const QByteArray tag = "t" + QByteArray::number(++mTag);
        mSocket.write(tag + ' ' + text.toUtf8() + "\r\n");
        QByteArray response;
        readUntil(tag + ' ', &response);
        return response;
    }

    /** Appends @p message to INBOX with a synchronizing literal. */
    bool append(const QByteArray &message)
    {
        const QByteArray tag = "t" + QByteArray::number(++mTag);
        mSocket.write(tag + " APPEND INBOX {" + QByteArray::number(message.size()) + "}\r\n");
        if (!readUntil("+")) {
            return false;
        }
        mSocket.write(message + "\r\n");
        QByteArray response;
        readUntil(tag + ' ', &response);
        return response.contains(QByteArray(tag + " OK"));
    }

    /** Returns the server's flags of the message whose subject contains @p subject, or nothing when there is none. */
    std::optional<QByteArray> flagsOf(const QString &subject)
    {
        command(u"NOOP"_s);
        const QByteArray found = command(u"SEARCH SUBJECT \"%1\""_s.arg(subject));
        const QRegularExpression numbers(u"^\\* SEARCH ([0-9 ]+)"_s, QRegularExpression::MultilineOption);
        const auto match = numbers.match(QString::fromUtf8(found));
        if (!match.hasMatch() || match.captured(1).trimmed().isEmpty()) {
            return std::nullopt;
        }
        const QString first = match.captured(1).trimmed().split(u' ').constFirst();
        const QByteArray fetched = command(u"FETCH %1 (FLAGS)"_s.arg(first));
        const qsizetype start = fetched.indexOf("FLAGS (");
        return start < 0 ? QByteArray() : fetched.mid(start + 7, fetched.indexOf(')', start) - start - 7);
    }

private:
    bool readUntil(const QByteArray &prefix, QByteArray *all = nullptr)
    {
        QByteArray line;
        while (true) {
            while (!mSocket.canReadLine()) {
                if (!mSocket.waitForReadyRead(15000)) {
                    return false;
                }
            }
            line = mSocket.readLine();
            if (all) {
                all->append(line);
            }
            if (line.startsWith(prefix)) {
                return true;
            }
        }
    }

    QTcpSocket mSocket;
    int mTag = 0;
};

QByteArray testMessage(const QString &subject)
{
    return "From: Alice Example <alice@example.test>\r\nTo: alice@example.test\r\nSubject: " + subject.toUtf8() + "\r\nMessage-ID: <"
        + QByteArray::number(QDateTime::currentMSecsSinceEpoch()) + "@opus.test>\r\nDate: " + QDateTime::currentDateTimeUtc().toString(Qt::RFC2822Date).toUtf8()
        + "\r\n\r\nOffline scenario fixture.\r\n";
}
} // namespace

class ImapOfflineScenarioTest : public QObject
{
    Q_OBJECT
private:
    QString mHost;
    quint16 mPort = 0;
    QString mUser;
    QString mPassword;
    QString mStamp;
    QString mService;
    Akonadi::AgentInstance mInstance;
    ImapProbe mServer;

    /**
     * Brings the resource online. Without a keychain the resource forgets the
     * password when it goes offline, so it is handed over again first; on a
     * desktop the resource rereads it from the keychain.
     */
    void goOnline()
    {
        for (int attempt = 0; attempt < 5; ++attempt) {
            QDBusInterface wallet(mService, u"/Settings"_s, u"org.kde.Akonadi.Imap.Wallet"_s);
            wallet.call(u"setPassword"_s, mPassword);
            mInstance.setIsOnline(true);
            QTest::qWait(3000);
            if (Akonadi::AgentManager::self()->instance(mInstance.identifier()).isOnline()) {
                return;
            }
        }
    }

    Akonadi::Collection inbox()
    {
        auto job = new Akonadi::CollectionFetchJob(Akonadi::Collection::root(), Akonadi::CollectionFetchJob::Recursive, this);
        job->fetchScope().setResource(mInstance.identifier());
        if (!job->exec()) {
            return {};
        }
        const auto collections = job->collections();
        for (const Akonadi::Collection &collection : collections) {
            if (collection.name().compare(u"INBOX"_s, Qt::CaseInsensitive) == 0) {
                return collection;
            }
        }
        return {};
    }

    Akonadi::Item itemWithSubject(const QString &subject)
    {
        const Akonadi::Collection folder = inbox();
        if (!folder.isValid()) {
            return {};
        }
        auto job = new Akonadi::ItemFetchJob(folder, this);
        job->fetchScope().fetchFullPayload(true);
        if (!job->exec()) {
            return {};
        }
        // Raw data keeps the test independent of the KMime version.
        const QByteArray header = "Subject: " + subject.toUtf8();
        const auto items = job->items();
        for (const Akonadi::Item &item : items) {
            if (item.payloadData().contains(header)) {
                return item;
            }
        }
        return {};
    }

private Q_SLOTS:
    void initTestCase()
    {
        mHost = qEnvironmentVariable("OPUS_MC_TEST_IMAP_HOST");
        mPort = quint16(qEnvironmentVariableIntValue("OPUS_MC_TEST_IMAP_PORT"));
        mUser = qEnvironmentVariable("OPUS_MC_TEST_IMAP_USER");
        mPassword = qEnvironmentVariable("OPUS_MC_TEST_IMAP_PASSWORD");
        if (mHost.isEmpty() || mPort == 0 || mUser.isEmpty() || mPassword.isEmpty()) {
            QSKIP("Set OPUS_MC_TEST_IMAP_HOST, _PORT, _USER, and _PASSWORD to a synthetic test account to run the offline scenario.");
        }
        AkonadiTest::checkTestIsIsolated();
        mStamp = QString::number(QDateTime::currentMSecsSinceEpoch());
        QVERIFY2(mServer.connectTo(mHost, mPort, mUser, mPassword), "Cannot log in to the test IMAP server");
        QVERIFY(mServer.append(testMessage(u"Synced before going offline "_s + mStamp)));

        auto create = new Akonadi::AgentInstanceCreateJob(u"akonadi_imap_resource"_s, this);
        AKVERIFYEXEC(create);
        mInstance = create->instance();
        mService = Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, mInstance.identifier());
        QDBusInterface settings(mService, u"/Settings"_s, u"org.kde.Akonadi.Imap.Settings"_s);
        QTRY_VERIFY_WITH_TIMEOUT(settings.isValid(), 30000);
        settings.call(u"setImapServer"_s, mHost);
        settings.call(u"setImapPort"_s, int(mPort));
        settings.call(u"setUserName"_s, mUser);
        settings.call(u"setSafety"_s, u"NONE"_s);
        settings.call(u"setAuthentication"_s, 1); // PLAIN; the test server allows it without TLS.
        settings.call(u"setSubscriptionEnabled"_s, false);
        const QDBusReply<void> saved = settings.call(u"save"_s);
        QVERIFY2(saved.isValid(), qPrintable(saved.error().message()));
        QCOMPARE(settings.call(u"disconnectedModeEnabled"_s).arguments().value(0).toBool(), true);
        // Kept in memory where no keychain or wallet is available. Set after
        // saving, and without reconfiguring, which would drop it again.
        goOnline();
        mInstance.synchronize();
    }

    void downloadsBeforeGoingOffline()
    {
        QTRY_VERIFY_WITH_TIMEOUT(itemWithSubject(u"Synced before going offline "_s + mStamp).isValid(), timeoutMs);
    }

    void changesMadeOfflineReachTheServerWhenBackOnline()
    {
        const QString synced = u"Synced before going offline "_s + mStamp;
        const QString created = u"Created while offline "_s + mStamp;
        mInstance.setIsOnline(false);
        QTRY_VERIFY_WITH_TIMEOUT(!Akonadi::AgentManager::self()->instance(mInstance.identifier()).isOnline(), 30000);

        // Offline: flag a synced message and add a new one; both apply locally at once.
        Akonadi::Item item = itemWithSubject(synced);
        QVERIFY(item.isValid());
        item.setFlag(QByteArrayLiteral("\\FLAGGED"));
        auto modify = new Akonadi::ItemModifyJob(item, this);
        modify->setIgnorePayload(true);
        AKVERIFYEXEC(modify);

        QByteArray content = testMessage(created);
        content.replace("\r\n", "\n");
        Akonadi::Item newItem(u"message/rfc822"_s);
        newItem.setPayloadFromData(content);
        newItem.setFlag(QByteArrayLiteral("\\SEEN"));
        auto add = new Akonadi::ItemCreateJob(newItem, inbox(), this);
        AKVERIFYEXEC(add);
        QVERIFY(itemWithSubject(created).isValid());

        // The server has seen neither change.
        QTest::qWait(3000);
        QVERIFY(!mServer.flagsOf(synced).value_or(QByteArray()).contains("\\Flagged"));
        QVERIFY(!mServer.flagsOf(created).has_value());

        // Back online: the recorded changes are sent.
        goOnline();
        QTRY_VERIFY_WITH_TIMEOUT(mServer.flagsOf(synced).value_or(QByteArray()).contains("\\Flagged"), timeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(mServer.flagsOf(created).has_value(), timeoutMs);
    }
};

QTEST_AKONADIMAIN(ImapOfflineScenarioTest)

#include "imapofflinescenariotest.moc"
