/*
    SPDX-FileCopyrightText: 2026 Opus MC contributors
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../opusmcdbus.h"
#include "agents/followupreminderagent/jobs/followupremindershowmessagejob.h"
#include "agents/snoozeagent/job/showmessagejob.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QLoggingCategory>
#include <QProcess>
#include <QTest>

Q_LOGGING_CATEGORY(SNOOZEAGENT_LOG, "org.kde.pim.snoozeagent")
Q_LOGGING_CATEGORY(FOLLOWUPREMINDERAGENT_LOG, "org.kde.pim.followupreminderagent")

using namespace Qt::Literals::StringLiterals;

class MailReceiver : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.kmail.kmail")

public:
    int calls = 0;
    qint64 lastId = -1;
    bool accept = true;

public Q_SLOTS:
    Q_SCRIPTABLE bool showMail(qint64 id)
    {
        ++calls;
        lastId = id;
        return accept;
    }
};

class AgentActivationTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void routesToProfile_data();
    void routesToProfile();
};

void AgentActivationTest::routesToProfile_data()
{
    QTest::addColumn<QString>("agent");
    QTest::addColumn<bool>("available");
    QTest::addColumn<bool>("accept");
    for (const auto &agent : {u"snooze"_s, u"followup"_s}) {
        QTest::newRow(qPrintable(agent + u"-success"_s)) << agent << true << true;
        QTest::newRow(qPrintable(agent + u"-rejected"_s)) << agent << true << false;
        QTest::newRow(qPrintable(agent + u"-absent"_s)) << agent << false << false;
    }
}

void AgentActivationTest::routesToProfile()
{
    QFETCH(QString, agent);
    QFETCH(bool, available);
    QFETCH(bool, accept);
    auto nativeBus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"agent-native"_s);
    auto opusBus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"agent-opus"_s);
    MailReceiver native;
    MailReceiver opus;
    opus.accept = accept;
    QVERIFY(nativeBus.registerObject(u"/KMail"_s, &native, QDBusConnection::ExportScriptableSlots));
    QVERIFY(nativeBus.registerService(u"org.kde.kmail"_s));
    if (available) {
        QVERIFY(opusBus.registerObject(u"/KMail"_s, &opus, QDBusConnection::ExportScriptableSlots));
        QVERIFY(opusBus.registerService(OpusMC::dbusServiceName(u"opus-mc-agent-test"_s)));
    }
    QProcess worker;
    worker.start(QCoreApplication::applicationFilePath(), {u"--job-worker"_s, agent});
    QVERIFY(worker.waitForStarted());
    QTRY_COMPARE_WITH_TIMEOUT(worker.state(), QProcess::NotRunning, 10000);
    QCOMPARE(worker.exitStatus(), QProcess::NormalExit);
    QCOMPARE(native.calls, 0);
    QCOMPARE(opus.calls, available ? 1 : 0);
    if (available) {
        QCOMPARE(opus.lastId, 42);
    }
    const bool success = available && accept;
    QCOMPARE(worker.exitCode(), agent == u"snooze" && !success ? 2 : 0);
    if (!success) {
        QVERIFY(worker.readAllStandardError().contains("Cannot show the message"));
    }
    opusBus.unregisterService(OpusMC::dbusServiceName(u"opus-mc-agent-test"_s));
    nativeBus.unregisterService(u"org.kde.kmail"_s);
    opusBus.unregisterObject(u"/KMail"_s);
    nativeBus.unregisterObject(u"/KMail"_s);
    QDBusConnection::disconnectFromBus(u"agent-opus"_s);
    QDBusConnection::disconnectFromBus(u"agent-native"_s);
}

int main(int argc, char **argv)
{
    // The tests read the worker's warnings from stderr. Without a terminal,
    // Qt sends them to the journal instead, as on CI runners.
    qputenv("QT_FORCE_STDERR_LOGGING", "1");
    QCoreApplication app(argc, argv);
    const auto arguments = app.arguments();
    if (arguments.size() == 3 && arguments.at(1) == u"--job-worker") {
        qputenv("AKONADI_INSTANCE", "opus-mc-agent-test");
        if (arguments.at(2) == u"snooze") {
            ShowMessageJob job(42);
            job.start();
            return job.error() ? 2 : 0;
        }
        auto job = new FollowUpReminderShowMessageJob(42);
        job->start();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        return 0;
    }
    AgentActivationTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "agentactivationtest.moc"
