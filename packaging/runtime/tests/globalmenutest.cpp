/*
    SPDX-FileCopyrightText: 2026 Opus MC contributors
    SPDX-License-Identifier: BSD-3-Clause
*/

#include <QApplication>
#include <QCryptographicHash>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusVariant>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QProcess>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

class Registrar : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.canonical.AppMenu.Registrar")
public:
    struct Menu {
        QString service;
        QString path;
    };
    QList<Menu> menus;

public Q_SLOTS:
    void RegisterWindow(uint, const QDBusObjectPath &path)
    {
        menus.append({message().service(), path.path()});
    }
    void UnregisterWindow(uint)
    {
    }
};

namespace
{
int visibilityAction(const QDBusArgument &layout, int &checked, const QString &wantedLabel = {})
{
    layout.beginStructure();
    int id;
    QVariantMap properties;
    layout >> id >> properties;
    auto label = properties.value(QStringLiteral("label")).toString();
    label.remove(QLatin1Char('_'));
    label.remove(QLatin1Char(' '));
    auto result = -1;
    const bool matchingLabel = wantedLabel.isEmpty()
        ? label.contains(QStringLiteral("MenuBar"), Qt::CaseInsensitive) || label.contains(QStringLiteral("ToolBar"), Qt::CaseInsensitive)
        : label.contains(wantedLabel, Qt::CaseInsensitive);
    if (matchingLabel && properties.contains(QStringLiteral("toggle-state")) && properties.value(QStringLiteral("enabled"), true).toBool()
        && properties.value(QStringLiteral("visible"), true).toBool()) {
        checked = properties.value(QStringLiteral("toggle-state")).toInt();
        result = id;
    }
    layout.beginArray();
    while (!layout.atEnd()) {
        QDBusVariant child;
        layout >> child;
        const auto candidate = visibilityAction(qvariant_cast<QDBusArgument>(child.variant()), checked, wantedLabel);
        if (candidate >= 0) {
            result = candidate;
        }
    }
    layout.endArray();
    layout.endStructure();
    return result;
}

QDBusMessage menuCall(const Registrar::Menu &menu, const QString &method, const QList<QVariant> &arguments)
{
    auto message = QDBusMessage::createMethodCall(menu.service, menu.path, QStringLiteral("com.canonical.dbusmenu"), method);
    message.setArguments(arguments);
    QDBusPendingCallWatcher watcher(QDBusConnection::sessionBus().asyncCall(message, 2000));
    QEventLoop loop;
    QObject::connect(&watcher, &QDBusPendingCallWatcher::finished, &loop, &QEventLoop::quit);
    if (!watcher.isFinished()) {
        loop.exec();
    }
    return watcher.reply();
}
}

class GlobalMenuTest : public QObject
{
    Q_OBJECT
public:
    QString client;

private Q_SLOTS:
    void actualClientExportsAndActivatesMenu()
    {
        auto bus = QDBusConnection::sessionBus();
        Registrar registrar;
        QVERIFY(bus.registerObject(QStringLiteral("/com/canonical/AppMenu/Registrar"), &registrar, QDBusConnection::ExportAllSlots));
        QVERIFY(bus.registerService(QStringLiteral("com.canonical.AppMenu.Registrar")));
        for (const auto &name : {QStringLiteral("org.kde.kmail"), QStringLiteral("org.kde.kmail2"), QStringLiteral("org.kde.pim.TransportManager")}) {
            QVERIFY(bus.registerService(name));
        }
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile settings(qEnvironmentVariable("XDG_CONFIG_HOME") + QStringLiteral("/kmail2rc"));
        QVERIFY(settings.open(QIODevice::WriteOnly));
        settings.write("[General]\nfirst-start=false\nShowMenuBar=false\n");
        settings.close();
        QVERIFY(QDir().mkpath(directory.path() + QStringLiteral("/bin")));
        QFile controller(directory.path() + QStringLiteral("/bin/akonadi_control"));
        QVERIFY(controller.open(QIODevice::WriteOnly));
        controller.write("#!/bin/sh\nexit 1\n");
        controller.close();
        QVERIFY(controller.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        auto environment = QProcessEnvironment::systemEnvironment();
        const auto instance = QByteArray("opus-mc-menu-smoke");
        const auto agentDirectory = qEnvironmentVariable("XDG_CONFIG_HOME") + QStringLiteral("/akonadi/instance/") + QString::fromLatin1(instance);
        QVERIFY(QDir().mkpath(agentDirectory));
        QFile agents(agentDirectory + QStringLiteral("/agentsrc"));
        QVERIFY(agents.open(QIODevice::WriteOnly));
        agents.write(
            "[Instances]\nakonadi_migration_agent\\AgentType=akonadi_migration_agent\n"
            "akonadi_newmailnotifier_agent\\AgentType=akonadi_newmailnotifier_agent\n");
        agents.close();
        environment.insert(QStringLiteral("AKONADI_INSTANCE"), QString::fromLatin1(instance));
        environment.insert(QStringLiteral("OPUS_MC_SESSION_MODE"), QStringLiteral("desktop"));
        environment.insert(QStringLiteral("OPUS_MC_PROFILE_NAMESPACE"),
                           QStringLiteral("io.github.mikepadiernos.opus_mc.p")
                               + QString::fromLatin1(QCryptographicHash::hash(instance, QCryptographicHash::Sha256).toHex().first(16)));
        environment.insert(QStringLiteral("OPUS_MC_RUNTIME_POLICY"), QString::fromUtf8(OPUS_MC_TEST_POLICY));
        environment.insert(QStringLiteral("QT_QPA_PLATFORMTHEME"), QStringLiteral("kde"));
        environment.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("xcb"));
        environment.insert(QStringLiteral("QT_PLUGIN_PATH"), QStringLiteral("/usr/lib/qt6/plugins"));
        environment.insert(QStringLiteral("LD_LIBRARY_PATH"), QString::fromUtf8(OPUS_MC_TEST_LIBRARY_PATH));
        environment.insert(QStringLiteral("QTWEBENGINE_DISABLE_SANDBOX"), QStringLiteral("1"));
        environment.insert(QStringLiteral("PATH"), directory.path() + QStringLiteral("/bin:/usr/bin:/bin"));
        QProcess application;
        application.setProcessEnvironment(environment);
        application.start(client, {});
        QVERIFY(application.waitForStarted());
        QElapsedTimer timer;
        timer.start();
        int action = -1;
        int initialState = -1;
        Registrar::Menu selected;
        while (timer.elapsed() < 20000 && application.state() != QProcess::NotRunning && action < 0) {
            QTest::qWait(100);
            const auto menus = registrar.menus;
            for (const auto &menu : menus) {
                const auto reply = menuCall(menu, QStringLiteral("GetLayout"), {0, -1, QStringList{QStringLiteral("label"), QStringLiteral("toggle-state")}});
                if (reply.type() == QDBusMessage::ReplyMessage && reply.arguments().size() == 2) {
                    action = visibilityAction(qvariant_cast<QDBusArgument>(reply.arguments().at(1)), initialState);
                    if (action >= 0) {
                        selected = menu;
                        break;
                    }
                }
            }
        }
        QVERIFY2(action >= 0, (application.readAllStandardError() + application.readAllStandardOutput()).constData());
        QVERIFY(initialState == 0 || initialState == 1);
        const auto reply = menuCall(selected, QStringLiteral("Event"), {action, QStringLiteral("clicked"), QVariant::fromValue(QDBusVariant(0)), uint(0)});
        QVERIFY2(reply.type() != QDBusMessage::ErrorMessage, qPrintable(reply.errorMessage()));
        const auto changed = [&]() {
            const auto layout = menuCall(selected, QStringLiteral("GetLayout"), {0, -1, QStringList{QStringLiteral("label"), QStringLiteral("toggle-state")}});
            int currentState = -1;
            return layout.type() == QDBusMessage::ReplyMessage && layout.arguments().size() == 2
                && visibilityAction(qvariant_cast<QDBusArgument>(layout.arguments().at(1)), currentState) == action && currentState == 1 - initialState;
        };
        QTRY_VERIFY_WITH_TIMEOUT(changed(), 10000);
        const auto accordionLayout =
            menuCall(selected, QStringLiteral("GetLayout"), {0, -1, QStringList{QStringLiteral("label"), QStringLiteral("toggle-state")}});
        QCOMPARE(accordionLayout.type(), QDBusMessage::ReplyMessage);
        QCOMPARE(accordionLayout.arguments().size(), 2);
        int accordionState = -1;
        const int accordion =
            visibilityAction(qvariant_cast<QDBusArgument>(accordionLayout.arguments().at(1)), accordionState, QStringLiteral("AccordionFolderList"));
        QVERIFY(accordion >= 0);
        QCOMPARE(accordionState, 1);
        const auto toggled = menuCall(selected, QStringLiteral("Event"), {accordion, QStringLiteral("clicked"), QVariant::fromValue(QDBusVariant(0)), uint(0)});
        QVERIFY2(toggled.type() != QDBusMessage::ErrorMessage, qPrintable(toggled.errorMessage()));
        const auto classicSelected = [&]() {
            const auto layout = menuCall(selected, QStringLiteral("GetLayout"), {0, -1, QStringList{QStringLiteral("label"), QStringLiteral("toggle-state")}});
            int currentState = -1;
            return layout.type() == QDBusMessage::ReplyMessage && layout.arguments().size() == 2
                && visibilityAction(qvariant_cast<QDBusArgument>(layout.arguments().at(1)), currentState, QStringLiteral("AccordionFolderList")) == accordion
                && currentState == 0;
        };
        QTRY_VERIFY_WITH_TIMEOUT(classicSelected(), 10000);
        QSettings saved(settings.fileName(), QSettings::IniFormat);
        QVERIFY(saved.contains(QStringLiteral("FolderAccordion/Enabled")));
        QCOMPARE(saved.value(QStringLiteral("FolderAccordion/Enabled")).toBool(), false);
        for (const auto &name : {QStringLiteral("org.kde.kmail"), QStringLiteral("org.kde.kmail2"), QStringLiteral("org.kde.pim.TransportManager")}) {
            QCOMPARE(bus.interface()->serviceOwner(name).value(), bus.baseService());
        }
        application.kill();
        QVERIFY(application.waitForFinished(5000));
    }
};

int main(int argc, char **argv)
{
    if (qEnvironmentVariable("OPUS_MC_ISOLATED_RUNTIME_TEST") != QStringLiteral("1") || argc != 2) {
        qCritical("Run through tests/runtime-isolation.sh with the absolute client binary path");
        return 1;
    }
    QApplication application(argc, argv);
    GlobalMenuTest test;
    test.client = application.arguments().at(1);
    return QTest::qExec(&test, 1, argv);
}

#include "globalmenutest.moc"
