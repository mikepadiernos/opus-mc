/*
    SPDX-FileCopyrightText: 2026 Opus MC contributors
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../applicationactivation.h"
#include "../opusmcdbus.h"

#include <QCoreApplication>
#include <QDBusConnectionInterface>
#include <QDir>
#include <QProcess>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

class ApplicationActivationTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void preservesQueuedInvocations();
    void separatesProfilesAndKMail();
    void reportsForwardingFailure();
    void rejectsUnscopedStartup();

private:
    void forward(QProcess &peer, const QString &instance, const QStringList &arguments);
};

void ApplicationActivationTest::forward(QProcess &peer, const QString &instance, const QStringList &arguments)
{
    peer.start(QCoreApplication::applicationFilePath(), QStringList{u"--activation-peer"_s, instance} + arguments);
    QVERIFY(peer.waitForStarted());
    QTRY_COMPARE_WITH_TIMEOUT(peer.state(), QProcess::NotRunning, 10000);
    QCOMPARE(peer.exitStatus(), QProcess::NormalExit);
}

void ApplicationActivationTest::preservesQueuedInvocations()
{
    const auto bus = QDBusConnection::sessionBus();
    OpusMC::ApplicationActivation activation(u"opus-mc-queue"_s, bus);
    QSignalSpy requests(&activation, &OpusMC::ApplicationActivation::activationRequested);
    const QStringList initial{u"opus-mc"_s, u"--composer"_s};
    QCOMPARE(activation.start(initial, u"/tmp"_s, u"initial-token"_s), OpusMC::ApplicationActivation::StartResult::PrimaryInstance);

    QProcess first;
    const QStringList mailto{u"--subject"_s, u"Quoted ; $(not a command)"_s, u"mailto:first@example.test?body=Keep%20this"_s};
    forward(first, u"opus-mc-queue"_s, mailto);
    QCOMPARE(first.exitCode(), 0);
    QProcess second;
    const QStringList attachment{u"--attach"_s, u"relative attachment.eml"_s};
    forward(second, u"opus-mc-queue"_s, attachment);
    QCOMPARE(second.exitCode(), 0);
    QCOMPARE(requests.count(), 0);

    activation.setReady();
    QCOMPARE(requests.count(), 3);
    QCOMPARE(requests.at(0).at(0).toStringList(), initial);
    QCOMPARE(requests.at(0).at(1).toString(), u"/tmp"_s);
    QCOMPARE(requests.at(0).at(2).toString(), u"initial-token"_s);
    QCOMPARE(requests.at(1).at(0).toStringList(), QStringList{u"opus-mc"_s} + mailto);
    QCOMPARE(requests.at(1).at(1).toString(), QDir::currentPath());
    QCOMPARE(requests.at(1).at(2).toString(), u"peer-token"_s);
    QCOMPARE(requests.at(2).at(0).toStringList(), QStringList{u"opus-mc"_s} + attachment);

    activation.setReady();
    QCOMPARE(requests.count(), 3);
    QProcess third;
    forward(third, u"opus-mc-queue"_s, {u"mailto:ready@example.test"_s});
    QCOMPARE(third.exitCode(), 0);
    QCOMPARE(requests.count(), 4);
}

void ApplicationActivationTest::separatesProfilesAndKMail()
{
    auto native = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"native-mail"_s);
    QVERIFY(native.registerService(u"org.kde.kmail"_s));
    QVERIFY(native.registerService(u"org.kde.kmail2"_s));
    const auto nativeOwner = native.baseService();
    {
        auto firstBus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"first-profile"_s);
        auto secondBus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"second-profile"_s);
        OpusMC::ApplicationActivation first(u"opus-mc-first"_s, firstBus);
        OpusMC::ApplicationActivation second(u"opus-mc-second"_s, secondBus);
        QSignalSpy firstRequests(&first, &OpusMC::ApplicationActivation::activationRequested);
        QSignalSpy secondRequests(&second, &OpusMC::ApplicationActivation::activationRequested);
        QCOMPARE(first.start({u"opus-mc"_s}, u"/tmp"_s, {}), OpusMC::ApplicationActivation::StartResult::PrimaryInstance);
        QCOMPARE(second.start({u"opus-mc"_s}, u"/tmp"_s, {}), OpusMC::ApplicationActivation::StartResult::PrimaryInstance);
        first.setReady();
        second.setReady();
        QProcess peer;
        forward(peer, u"opus-mc-second"_s, {u"mailto:second@example.test"_s});
        QCOMPARE(peer.exitCode(), 0);
        QCOMPARE(firstRequests.count(), 1);
        QCOMPARE(secondRequests.count(), 2);
        QCOMPARE(native.interface()->serviceOwner(u"org.kde.kmail"_s).value(), nativeOwner);
        QCOMPARE(native.interface()->serviceOwner(u"org.kde.kmail2"_s).value(), nativeOwner);
    }
    QVERIFY(!native.interface()->isServiceRegistered(OpusMC::dbusServiceName(u"opus-mc-first"_s)).value());
    QVERIFY(!native.interface()->isServiceRegistered(OpusMC::dbusServiceName(u"opus-mc-second"_s)).value());
    QDBusConnection::disconnectFromBus(u"first-profile"_s);
    QDBusConnection::disconnectFromBus(u"second-profile"_s);
    QDBusConnection::disconnectFromBus(u"native-mail"_s);
}

void ApplicationActivationTest::reportsForwardingFailure()
{
    auto owner = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"invalid-owner"_s);
    const auto service = OpusMC::dbusServiceName(u"opus-mc-unavailable"_s);
    QVERIFY(owner.registerService(service));
    QProcess peer;
    forward(peer, u"opus-mc-unavailable"_s, {});
    QCOMPARE(peer.exitCode(), 2);
    QVERIFY(!peer.readAllStandardError().isEmpty());
    QCOMPARE(owner.interface()->serviceOwner(service).value(), owner.baseService());
    QVERIFY(owner.unregisterService(service));
    QDBusConnection::disconnectFromBus(u"invalid-owner"_s);
}

void ApplicationActivationTest::rejectsUnscopedStartup()
{
    OpusMC::ApplicationActivation activation({}, QDBusConnection::sessionBus());
    QCOMPARE(activation.start({u"opus-mc"_s}, u"/tmp"_s, {}), OpusMC::ApplicationActivation::StartResult::Failed);
    QVERIFY(!activation.errorString().isEmpty());
}

int main(int argc, char **argv)
{
    // The tests read the worker's warnings from stderr. Without a terminal,
    // Qt sends them to the journal instead, as on CI runners.
    qputenv("QT_FORCE_STDERR_LOGGING", "1");
    QCoreApplication app(argc, argv);
    const auto arguments = app.arguments();
    if (arguments.size() >= 3 && arguments.at(1) == u"--activation-peer") {
        OpusMC::ApplicationActivation activation(arguments.at(2), QDBusConnection::sessionBus());
        const auto result = activation.start(QStringList{u"opus-mc"_s} + arguments.mid(3), QDir::currentPath(), u"peer-token"_s);
        if (result == OpusMC::ApplicationActivation::StartResult::Failed) {
            qWarning().noquote() << activation.errorString();
            return 2;
        }
        return result == OpusMC::ApplicationActivation::StartResult::Forwarded ? 0 : 3;
    }
    ApplicationActivationTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "applicationactivationtest.moc"
