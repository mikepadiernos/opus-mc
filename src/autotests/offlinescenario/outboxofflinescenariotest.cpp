/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

/*
 * Opt-in check of the offline scenario (docs/philosophy/scope.md#offline-scenario)
 * for sending mail, with KDE's mail dispatcher agent and an SMTP server that
 * accepts mail without authentication, such as the Mailpit service in
 * dev/compose.yaml. It is skipped unless OPUS_MC_TEST_SMTP_HOST,
 * OPUS_MC_TEST_SMTP_PORT, and OPUS_MC_TEST_MAILPIT_URL are set, so CI only builds
 * it. The Mailpit address is used to read what the server received.
 *
 * The dispatcher runs outgoing filters through Opus MC's mail filter agent, which
 * the test replaces with a stand-in that accepts every message.
 *
 * It takes the dispatcher offline, queues a message in the outbox, restarts the
 * dispatcher, checks that the message is still waiting and the server has not
 * received it, brings the dispatcher back online, and checks that the message
 * was sent and left the outbox.
 */

#include <Akonadi/AddressAttribute>
#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/MessageQueueJob>
#include <Akonadi/SentBehaviourAttribute>
#include <Akonadi/ServerManager>
#include <Akonadi/SpecialMailCollections>
#include <Akonadi/SpecialMailCollectionsRequestJob>
#include <Akonadi/TransportAttribute>
#include <MailTransport/Transport>
#include <MailTransport/TransportManager>
#include <akonadi/qtest_akonadi.h>

#include <KMime/Message>

#include <QApplication>
#include <QDBusConnection>
#include <QDateTime>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTest>
#include <QTimer>
#include <QUrlQuery>

#include <utility>

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr int timeoutMs = 90000;

// KMime's message pointer type differs between KDE PIM releases.
using MessagePtr = decltype(std::declval<Akonadi::MessageQueueJob &>().message());

/** Stands in for the mail filter agent, which the dispatcher asks to filter each message before and after sending. */
class MailFilterAgentStandIn : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Akonadi.MailFilterAgent")
public:
    QList<int> filterSets;

public Q_SLOTS:
    Q_SCRIPTABLE void filterItem(qlonglong item, int filterSet, const QString &resourceId)
    {
        Q_UNUSED(item)
        Q_UNUSED(resourceId)
        filterSets.append(filterSet);
    }
};

/** Returns what Mailpit's search API answers for messages with @p subject. */
QByteArray mailpitSearch(QNetworkAccessManager &network, const QUrl &base, const QString &subject)
{
    QUrl url = base.resolved(QUrl(u"api/v1/search"_s));
    QUrlQuery query;
    query.addQueryItem(u"query"_s, u"subject:\"%1\""_s.arg(subject));
    url.setQuery(query);
    QNetworkReply *reply = network.get(QNetworkRequest(url));
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(15000, &loop, &QEventLoop::quit);
    loop.exec();
    const QByteArray body = reply->isFinished() ? reply->readAll() : QByteArray();
    reply->deleteLater();
    return body;
}
} // namespace

class OutboxOfflineScenarioTest : public QObject
{
    Q_OBJECT
private:
    QString mHost;
    quint16 mPort = 0;
    QUrl mMailpit;
    QString mSubject;
    int mTransportId = 0;
    Akonadi::AgentInstance mDispatcher;
    Akonadi::Collection mOutbox;
    QNetworkAccessManager mNetwork;
    MailFilterAgentStandIn mFilterAgent;

    bool serverReceived()
    {
        return mailpitSearch(mNetwork, mMailpit, mSubject).contains(mSubject.toUtf8());
    }

    int waitingInOutbox()
    {
        auto job = new Akonadi::ItemFetchJob(mOutbox, this);
        return job->exec() ? int(job->items().count()) : -1;
    }

private Q_SLOTS:
    void initTestCase()
    {
        mHost = qEnvironmentVariable("OPUS_MC_TEST_SMTP_HOST");
        mPort = quint16(qEnvironmentVariableIntValue("OPUS_MC_TEST_SMTP_PORT"));
        const QString mailpit = qEnvironmentVariable("OPUS_MC_TEST_MAILPIT_URL");
        if (mHost.isEmpty() || mPort == 0 || mailpit.isEmpty()) {
            QSKIP("Set OPUS_MC_TEST_SMTP_HOST, _PORT, and OPUS_MC_TEST_MAILPIT_URL to a Mailpit test server to run the offline scenario.");
        }
        AkonadiTest::checkTestIsIsolated();
        mMailpit = QUrl(mailpit.endsWith(u'/') ? mailpit : QString(mailpit + u'/'));
        mSubject = u"Queued while offline "_s + QString::number(QDateTime::currentMSecsSinceEpoch());
        QVERIFY2(!mailpitSearch(mNetwork, mMailpit, mSubject).isEmpty(), "Cannot reach the Mailpit API");

        // The local outbox, as the composer gets it.
        auto request = new Akonadi::SpecialMailCollectionsRequestJob(this);
        request->requestDefaultCollection(Akonadi::SpecialMailCollections::Outbox);
        AKVERIFYEXEC(request);
        mOutbox = Akonadi::SpecialMailCollections::self()->defaultCollection(Akonadi::SpecialMailCollections::Outbox);
        QVERIFY(mOutbox.isValid());

        MailTransport::Transport *transport = MailTransport::TransportManager::self()->createTransport();
        transport->setName(u"Offline scenario"_s);
        transport->setHost(mHost);
        transport->setPort(mPort);
        transport->setEncryption(MailTransport::Transport::EnumEncryption::None);
        transport->setRequiresAuthentication(false);
        transport->save();
        MailTransport::TransportManager::self()->addTransport(transport);
        mTransportId = transport->id();

        QDBusConnection bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerObject(u"/MailFilterAgent"_s, &mFilterAgent, QDBusConnection::ExportScriptableSlots));
        QVERIFY(bus.registerService(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Agent, u"akonadi_mailfilter_agent"_s)));

        auto create = new Akonadi::AgentInstanceCreateJob(u"akonadi_maildispatcher_agent"_s, this);
        AKVERIFYEXEC(create);
        mDispatcher = create->instance();
        QTRY_VERIFY_WITH_TIMEOUT(Akonadi::AgentManager::self()->instance(mDispatcher.identifier()).isOnline(), 30000);
    }

    void queuedMailIsSentWhenBackOnline()
    {
        mDispatcher.setIsOnline(false);
        QTRY_VERIFY_WITH_TIMEOUT(!Akonadi::AgentManager::self()->instance(mDispatcher.identifier()).isOnline(), 30000);

        MessagePtr message(new KMime::Message);
        const QString raw =
            u"From: Alice Example <alice@example.test>\nTo: bob@example.test\nSubject: %1\nDate: %2\nMessage-ID: <%3@opus.test>\n\n"
            u"Offline scenario fixture.\n"_s.arg(mSubject,
                                                 QDateTime::currentDateTimeUtc().toString(Qt::RFC2822Date),
                                                 QString::number(QDateTime::currentMSecsSinceEpoch()));
        message->setContent(raw.toUtf8());
        message->parse();
        auto queue = new Akonadi::MessageQueueJob(this);
        queue->setMessage(message);
        queue->transportAttribute().setTransportId(mTransportId);
        queue->addressAttribute().setFrom(u"alice@example.test"_s);
        queue->addressAttribute().setTo({u"bob@example.test"_s});
        queue->sentBehaviourAttribute().setSentBehaviour(Akonadi::SentBehaviourAttribute::Delete);
        AKVERIFYEXEC(queue);

        // Offline, and still offline after a restart: the message waits in the outbox.
        QTRY_COMPARE_WITH_TIMEOUT(waitingInOutbox(), 1, 30000);
        mDispatcher.restart();
        QTest::qWait(5000);
        QVERIFY(!Akonadi::AgentManager::self()->instance(mDispatcher.identifier()).isOnline());
        QCOMPARE(waitingInOutbox(), 1);
        QVERIFY(!serverReceived());
        QVERIFY(mFilterAgent.filterSets.isEmpty());

        // Back online: the message is sent and leaves the outbox.
        mDispatcher.setIsOnline(true);
        QTRY_VERIFY_WITH_TIMEOUT(serverReceived(), timeoutMs);
        QTRY_COMPARE_WITH_TIMEOUT(waitingInOutbox(), 0, timeoutMs);
        // Filters ran before sending (8, BeforeOutbound) and after it (2, Outbound).
        QCOMPARE(mFilterAgent.filterSets, (QList<int>{8, 2}));
    }
};

QTEST_AKONADIMAIN(OutboxOfflineScenarioTest)

#include "outboxofflinescenariotest.moc"
