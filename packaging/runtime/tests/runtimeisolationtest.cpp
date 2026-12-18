/*
    SPDX-FileCopyrightText: 2026 Opus MC contributors
    SPDX-License-Identifier: BSD-3-Clause
*/

#include "runtimeisolation.h"
#include <KGAPI/Account>
#include <KGAPI/AccountManager>
#include <MailTransport/TransportManager>
#include <qtkeychain/keychain.h>

#include <QApplication>
#include <QCryptographicHash>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QTextStream>
#include <QTimer>
#include <memory>

namespace
{
const auto walletService = QStringLiteral("org.kde.kwalletd6");
const auto walletPath = QStringLiteral("/modules/kwalletd6");
const auto transportInterface = QStringLiteral("io.github.mikepadiernos.opus_mc.TransportManager");
const auto nativeTransport = QStringLiteral("org.kde.pim.TransportManager");
const auto profileA = QStringLiteral("opus-mc-runtime-a");
const auto profileB = QStringLiteral("opus-mc-runtime-b");

QString profileNamespace(const QString &instance)
{
    return QStringLiteral("io.github.mikepadiernos.opus_mc.p")
        + QString::fromLatin1(QCryptographicHash::hash(instance.toUtf8(), QCryptographicHash::Sha256).toHex().first(16));
}

QByteArray accountMap(const QString &token)
{
    const auto json =
        QJsonDocument(QJsonObject{
                          {QStringLiteral("name"), QStringLiteral("test@example.invalid")},
                          {QStringLiteral("accessToken"), token},
                          {QStringLiteral("refreshToken"), QStringLiteral("synthetic-refresh-token")},
                          {QStringLiteral("expires"), QStringLiteral("2999-01-01T00:00:00Z")},
                          {QStringLiteral("scopes"), QJsonArray{QStringLiteral("https://test.invalid/one"), QStringLiteral("https://test.invalid/two")}},
                      })
            .toJson(QJsonDocument::Compact);
    QByteArray data;
    QDataStream stream(&data, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_4_0);
    stream << QMap<QString, QString>{{QStringLiteral("test@example.invalid"), QString::fromUtf8(json)}};
    return data;
}
}

class SyntheticWallet : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.KWallet")
public:
    SyntheticWallet()
    {
        mPasswords[QStringLiteral("mailtransports")][QStringLiteral("collision")] = QStringLiteral("native");
        mMaps[QStringLiteral("LibKGAPI")][QStringLiteral("test-api")] = accountMap(QStringLiteral("native"));
    }

public Q_SLOTS:
    bool isEnabled() const
    {
        return true;
    }
    QString networkWallet() const
    {
        return QStringLiteral("synthetic-wallet");
    }
    int open(const QString &, qlonglong, const QString &) const
    {
        return 1;
    }
    int openAsync(const QString &, qlonglong, const QString &, bool)
    {
        const auto transaction = ++mTransaction;
        QTimer::singleShot(0, this, [this, transaction]() {
            Q_EMIT walletAsyncOpened(transaction, 1);
        });
        return transaction;
    }
    bool isOpen(const QString &) const
    {
        return true;
    }
    bool isOpen(int) const
    {
        return true;
    }
    int close(int, bool, const QString &) const
    {
        return 0;
    }
    void sync(int, const QString &)
    {
    }
    bool hasFolder(int, const QString &folder, const QString &) const
    {
        return mPasswords.contains(folder) || mMaps.contains(folder);
    }
    bool createFolder(int, const QString &folder, const QString &)
    {
        mPasswords[folder];
        return true;
    }
    bool hasEntry(int, const QString &folder, const QString &key, const QString &) const
    {
        return mPasswords.value(folder).contains(key) || mMaps.value(folder).contains(key);
    }
    int entryType(int, const QString &folder, const QString &key, const QString &) const
    {
        return mPasswords.value(folder).contains(key) ? 1 : 0;
    }
    QString readPassword(int, const QString &folder, const QString &key, const QString &) const
    {
        return mPasswords.value(folder).value(key);
    }
    int writePassword(int, const QString &folder, const QString &key, const QString &value, const QString &)
    {
        mPasswords[folder][key] = value;
        return 0;
    }
    int removeEntry(int, const QString &folder, const QString &key, const QString &)
    {
        mPasswords[folder].remove(key);
        return 0;
    }
    QByteArray readMap(int, const QString &folder, const QString &key, const QString &) const
    {
        return mMaps.value(folder).value(key);
    }
    int writeMap(int, const QString &folder, const QString &key, const QByteArray &value, const QString &)
    {
        mMaps[folder][key] = value;
        return 0;
    }
    void seedAccount(const QString &folder, const QString &token)
    {
        mMaps[folder][QStringLiteral("test-api")] = accountMap(token);
    }

Q_SIGNALS:
    void walletAsyncOpened(int transaction, int handle);

private:
    int mTransaction = 0;
    QMap<QString, QMap<QString, QString>> mPasswords;
    QMap<QString, QMap<QString, QByteArray>> mMaps;
};

class TransportProbe : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.mikepadiernos.opus_mc.RuntimeProbe")
public:
    TransportProbe()
        : mManager(MailTransport::TransportManager::self())
    {
        connect(mManager, &MailTransport::TransportManager::transportsChanged, this, [this]() {
            ++mChanges;
        });
    }

public Q_SLOTS:
    int changeCount() const
    {
        return mChanges;
    }
    void commit()
    {
        Q_EMIT mManager->changesCommitted();
    }

private:
    MailTransport::TransportManager *mManager;
    int mChanges = 0;
};

static int keychainProbe(QApplication &application, const QString &operation, const QString &value)
{
    std::unique_ptr<QKeychain::Job> job;
    if (operation == QStringLiteral("write") || operation == QStringLiteral("write-clone")) {
        QKeychain::WritePasswordJob original(QStringLiteral("mailtransports"));
        auto write =
            std::make_unique<QKeychain::WritePasswordJob>(operation == QStringLiteral("write-clone") ? original.service() : QStringLiteral("mailtransports"));
        write->setTextData(value);
        job = std::move(write);
    } else if (operation == QStringLiteral("delete")) {
        job = std::make_unique<QKeychain::DeletePasswordJob>(QStringLiteral("mailtransports"));
    } else {
        job = std::make_unique<QKeychain::ReadPasswordJob>(QStringLiteral("mailtransports"));
    }
    job->setKey(QStringLiteral("collision"));
    job->setAutoDelete(false);
    job->setInsecureFallback(false);
    QObject::connect(job.get(), &QKeychain::Job::finished, &application, [&application, &job]() {
        if (job->error()) {
            QTextStream(stderr) << job->errorString();
            application.exit(job->error() == QKeychain::EntryNotFound ? 2 : 3);
            return;
        }
        if (const auto read = qobject_cast<QKeychain::ReadPasswordJob *>(job.get())) {
            QTextStream(stdout) << read->textData();
        }
        application.exit(0);
    });
    job->start();
    return application.exec();
}

static int kgapiProbe(QApplication &application, const QString &operation)
{
    auto manager = KGAPI2::AccountManager::instance();
    auto promise = manager->findAccount(QStringLiteral("test-api"), QStringLiteral("test@example.invalid"));
    QObject::connect(promise, &KGAPI2::AccountPromise::finished, &application, [&application, manager, operation](KGAPI2::AccountPromise *result) {
        if (result->hasError()) {
            QTextStream(stderr) << result->errorText();
            application.exit(3);
        } else if (!result->account()) {
            application.exit(2);
        } else {
            if (operation == QStringLiteral("remove-one")) {
                manager->removeScopes(QStringLiteral("test-api"), QStringLiteral("test@example.invalid"), {QUrl(QStringLiteral("https://test.invalid/one"))});
            } else if (operation == QStringLiteral("remove-all")) {
                manager->removeScopes(QStringLiteral("test-api"),
                                      QStringLiteral("test@example.invalid"),
                                      {QUrl(QStringLiteral("https://test.invalid/one")), QUrl(QStringLiteral("https://test.invalid/two"))});
            }
            QTextStream(stdout) << result->account()->accessToken();
            application.exit(0);
        }
    });
    return application.exec();
}

class RuntimeIsolationTest : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir mProfiles;
    QProcess mWallet;
    int mNativeChanges = 0;

    QProcessEnvironment environment(const QString &profile) const
    {
        auto result = QProcessEnvironment::systemEnvironment();
        result.insert(QStringLiteral("AKONADI_INSTANCE"), profile.isEmpty() ? profileA : profile);
        result.insert(QStringLiteral("XDG_CONFIG_HOME"), mProfiles.path() + QLatin1Char('/') + (profile.isEmpty() ? QStringLiteral("native") : profile));
        if (profile.isEmpty()) {
            result.insert(QStringLiteral("OPUS_MC_SESSION_MODE"), QStringLiteral("private"));
            result.remove(QStringLiteral("OPUS_MC_PROFILE_NAMESPACE"));
        } else {
            result.insert(QStringLiteral("OPUS_MC_SESSION_MODE"), QStringLiteral("desktop"));
            result.insert(QStringLiteral("OPUS_MC_PROFILE_NAMESPACE"), profileNamespace(profile));
        }
        result.insert(QStringLiteral("OPUS_MC_RUNTIME_POLICY"), QString::fromUtf8(OPUS_MC_TEST_POLICY));
        QDir().mkpath(result.value(QStringLiteral("XDG_CONFIG_HOME")));
        return result;
    }

    void start(QProcess &process, const QString &profile, const QStringList &arguments)
    {
        process.setProcessEnvironment(environment(profile));
        process.start(QCoreApplication::applicationFilePath(), arguments);
        QVERIFY2(process.waitForStarted(), qPrintable(process.errorString()));
    }

    void
    probe(const QString &profile, const QStringList &arguments, int expectedCode, const QByteArray &expectedOutput = {}, const QByteArray &expectedError = {})
    {
        QProcess process;
        start(process, profile, QStringList{QStringLiteral("--probe")} + arguments);
        QVERIFY2(process.waitForFinished(10000), qPrintable(process.errorString()));
        QCOMPARE(process.exitStatus(), QProcess::NormalExit);
        const auto error = process.readAllStandardError();
        QVERIFY2(process.exitCode() == expectedCode, error.constData());
        QVERIFY2(expectedError.isEmpty() || error.contains(expectedError), error.constData());
        QCOMPARE(process.readAllStandardOutput(), expectedOutput);
    }

    static int changes(const QString &service)
    {
        QDBusInterface object(service, QStringLiteral("/RuntimeProbe"), QStringLiteral("io.github.mikepadiernos.opus_mc.RuntimeProbe"));
        const QDBusReply<int> reply = object.call(QStringLiteral("changeCount"));
        return reply.isValid() ? reply.value() : -1;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(mProfiles.isValid());
        QVERIFY(QDBusConnection::sessionBus().registerService(nativeTransport));
        QVERIFY(QDBusConnection::sessionBus().connect(QString(), QString(), nativeTransport, QStringLiteral("changesCommitted"), this, SLOT(nativeChange())));
        start(mWallet, {}, {QStringLiteral("--wallet-service")});
        QTRY_VERIFY(QDBusConnection::sessionBus().interface()->isServiceRegistered(walletService).value());
    }

    void keychainReadWriteDeleteIsolation()
    {
        probe({}, {QStringLiteral("keychain"), QStringLiteral("read")}, 0, "native");
        probe(profileA, {QStringLiteral("keychain"), QStringLiteral("write"), QStringLiteral("alpha")}, 0);
        probe(profileB, {QStringLiteral("keychain"), QStringLiteral("read")}, 2);
        probe(profileB, {QStringLiteral("keychain"), QStringLiteral("write"), QStringLiteral("beta")}, 0);
        probe(profileA, {QStringLiteral("keychain"), QStringLiteral("write-clone"), QStringLiteral("alpha-clone")}, 0);
        probe(profileA, {QStringLiteral("keychain"), QStringLiteral("read")}, 0, "alpha-clone");
        probe(profileA, {QStringLiteral("keychain"), QStringLiteral("delete")}, 0);
        probe(profileA, {QStringLiteral("keychain"), QStringLiteral("read")}, 2);
        probe(profileB, {QStringLiteral("keychain"), QStringLiteral("read")}, 0, "beta");
        probe({}, {QStringLiteral("keychain"), QStringLiteral("read")}, 0, "native");
    }

    void oauthFolderReadWriteDeleteIsolation()
    {
        QDBusInterface wallet(walletService, walletPath, QStringLiteral("org.kde.KWallet"));
        QVERIFY(wallet.call(QStringLiteral("seedAccount"), profileNamespace(profileA) + QStringLiteral(".LibKGAPI"), QStringLiteral("alpha")).type()
                != QDBusMessage::ErrorMessage);
        probe(profileA, {QStringLiteral("kgapi"), QStringLiteral("read")}, 0, "alpha");
        probe(profileB, {QStringLiteral("kgapi"), QStringLiteral("read")}, 2);
        QVERIFY(wallet.call(QStringLiteral("seedAccount"), profileNamespace(profileB) + QStringLiteral(".LibKGAPI"), QStringLiteral("beta")).type()
                != QDBusMessage::ErrorMessage);
        probe(profileA, {QStringLiteral("kgapi"), QStringLiteral("remove-one")}, 0, "alpha");
        probe(profileA, {QStringLiteral("kgapi"), QStringLiteral("read")}, 0);
        probe(profileA, {QStringLiteral("kgapi"), QStringLiteral("remove-all")}, 0);
        probe(profileA, {QStringLiteral("kgapi"), QStringLiteral("read")}, 2);
        probe(profileB, {QStringLiteral("kgapi"), QStringLiteral("read")}, 0, "beta");
        probe({}, {QStringLiteral("kgapi"), QStringLiteral("read")}, 0, "native");
    }

    void transportSignalsAreProfileScoped()
    {
        QProcess first;
        QProcess second;
        QProcess other;
        const auto firstService = QStringLiteral("io.github.mikepadiernos.opus_mc.Test.First");
        const auto secondService = QStringLiteral("io.github.mikepadiernos.opus_mc.Test.Second");
        const auto otherService = QStringLiteral("io.github.mikepadiernos.opus_mc.Test.Other");
        start(first, profileA, {QStringLiteral("--transport-service"), firstService});
        start(second, profileA, {QStringLiteral("--transport-service"), secondService});
        start(other, profileB, {QStringLiteral("--transport-service"), otherService});
        QTRY_COMPARE(changes(firstService), 0);
        QTRY_COMPARE(changes(secondService), 0);
        QTRY_COMPARE(changes(otherService), 0);

        QVERIFY(QDBusConnection::sessionBus().send(
            QDBusMessage::createSignal(QStringLiteral("/TransportManager"), nativeTransport, QStringLiteral("changesCommitted"))));
        QTRY_COMPARE(mNativeChanges, 1);
        QTest::qWait(150);
        QCOMPARE(changes(firstService), 0);
        QCOMPARE(changes(secondService), 0);
        QCOMPARE(changes(otherService), 0);

        const auto otherPath = QStringLiteral("/TransportManager/") + profileNamespace(profileB).section(QLatin1Char('.'), -1);
        QVERIFY(QDBusConnection::sessionBus().send(QDBusMessage::createSignal(otherPath, transportInterface, QStringLiteral("changesCommitted"))));
        QTRY_COMPARE(changes(otherService), 1);
        QCOMPARE(changes(firstService), 0);
        QCOMPARE(changes(secondService), 0);

        QDBusInterface sender(secondService, QStringLiteral("/RuntimeProbe"), QStringLiteral("io.github.mikepadiernos.opus_mc.RuntimeProbe"));
        QVERIFY(sender.call(QStringLiteral("commit")).type() != QDBusMessage::ErrorMessage);
        QTRY_COMPARE(changes(firstService), 1);
        QTRY_COMPARE(changes(secondService), 1);
        QCOMPARE(changes(otherService), 1);
        QCOMPARE(mNativeChanges, 1);
        QCOMPARE(QDBusConnection::sessionBus().interface()->serviceOwner(nativeTransport).value(), QDBusConnection::sessionBus().baseService());

        for (auto process : {&first, &second, &other}) {
            process->terminate();
            QVERIFY(process->waitForFinished(5000));
        }
    }

    void invalidNamespaceFailsBeforeCredentialAccess()
    {
        QProcess process;
        auto invalidEnvironment = environment(profileA);
        invalidEnvironment.insert(QStringLiteral("OPUS_MC_PROFILE_NAMESPACE"), QStringLiteral("native-kmail"));
        process.setProcessEnvironment(invalidEnvironment);
        process.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--probe"), QStringLiteral("keychain"), QStringLiteral("read")});
        QVERIFY(process.waitForFinished(10000));
        QCOMPARE(process.exitStatus(), QProcess::CrashExit);
        QVERIFY(process.readAllStandardError().contains("Invalid Opus MC runtime profile namespace"));
    }

    void runtimeGuardChecksLoadedLibrariesAndAgentPolicy()
    {
        probe(profileA, {QStringLiteral("guard")}, 0);
        QProcess unconfigured;
        auto unconfiguredEnvironment = environment(profileA);
        unconfiguredEnvironment.remove(QStringLiteral("OPUS_MC_SESSION_MODE"));
        unconfigured.setProcessEnvironment(unconfiguredEnvironment);
        unconfigured.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--probe"), QStringLiteral("guard")});
        QVERIFY(unconfigured.waitForFinished(10000));
        QCOMPARE(unconfigured.exitCode(), 1);
        QVERIFY(unconfigured.readAllStandardError().contains("through the opus-mc launcher"));
        const auto configHome = environment(profileA).value(QStringLiteral("XDG_CONFIG_HOME"));
        const auto path = configHome + QStringLiteral("/akonadi/instance/") + profileA + QStringLiteral("/agentsrc");
        {
            QSettings settings(path, QSettings::IniFormat);
            settings.setValue(QStringLiteral("Instances/test_resource/AgentType"), QStringLiteral("akonadi_ews_resource"));
            settings.sync();
            QCOMPARE(settings.status(), QSettings::NoError);
        }
        probe(profileA, {QStringLiteral("guard")}, 1, {}, "unsupported agent");
        {
            QSettings settings(path, QSettings::IniFormat);
            settings.setValue(QStringLiteral("Instances/test_resource/AgentType"), QStringLiteral("akonadi_maildir_resource"));
        }
        probe(profileA, {QStringLiteral("guard")}, 0);
        {
            QSettings settings(path, QSettings::IniFormat);
            settings.setValue(QStringLiteral("Instances/akonadi_migration_agent/AgentType"), QStringLiteral("akonadi_migration_agent"));
            settings.setValue(QStringLiteral("Instances/akonadi_newmailnotifier_agent/AgentType"), QStringLiteral("akonadi_newmailnotifier_agent"));
        }
        QFile configuration(path);
        QVERIFY(configuration.open(QIODevice::ReadOnly));
        const auto original = configuration.readAll();
        configuration.close();
        probe(profileA, {QStringLiteral("guard")}, 0, {}, "Disabled legacy agent");
        QVERIFY(configuration.open(QIODevice::ReadOnly));
        QCOMPARE(configuration.readAll(), original);
        configuration.close();
        QVERIFY(QFile::remove(path));
        QFile unscoped(configHome + QStringLiteral("/akonadi/agentsrc"));
        QVERIFY(unscoped.open(QIODevice::WriteOnly));
        unscoped.close();
        probe(profileA, {QStringLiteral("guard")}, 1, {}, "unscoped Akonadi agentsrc");
        QVERIFY(unscoped.remove());
    }

    void cleanupTestCase()
    {
        mWallet.terminate();
        QVERIFY(mWallet.waitForFinished(5000));
    }

public Q_SLOTS:
    void nativeChange()
    {
        ++mNativeChanges;
    }
};

int main(int argc, char **argv)
{
    if (qEnvironmentVariable("OPUS_MC_ISOLATED_RUNTIME_TEST") != QStringLiteral("1")) {
        qCritical("Run this test through tests/runtime-isolation.sh, never on a desktop bus");
        return 1;
    }
    QApplication application(argc, argv);
    const auto arguments = application.arguments();
    QTimer::singleShot(60000, &application, []() {
        qFatal("Isolated runtime probe timed out");
    });
    if (arguments.value(1) == QStringLiteral("--wallet-service")) {
        SyntheticWallet wallet;
        if (!QDBusConnection::sessionBus().registerObject(walletPath, &wallet, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)
            || !QDBusConnection::sessionBus().registerService(walletService)) {
            return 1;
        }
        return application.exec();
    }
    if (arguments.value(1) == QStringLiteral("--transport-service")) {
        TransportProbe probe;
        if (!QDBusConnection::sessionBus().registerObject(QStringLiteral("/RuntimeProbe"), &probe, QDBusConnection::ExportAllSlots)
            || !QDBusConnection::sessionBus().registerService(arguments.value(2))) {
            return 1;
        }
        return application.exec();
    }
    if (arguments.value(1) == QStringLiteral("--probe")) {
        if (arguments.value(2) == QStringLiteral("guard")) {
            const auto error = OpusMC::verifyRuntimeIsolation();
            if (!error.isEmpty()) {
                QTextStream(stderr) << error;
                return 1;
            }
            return 0;
        }
        if (arguments.value(2) == QStringLiteral("keychain")) {
            return keychainProbe(application, arguments.value(3), arguments.value(4));
        }
        return kgapiProbe(application, arguments.value(3));
    }
    RuntimeIsolationTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "runtimeisolationtest.moc"
