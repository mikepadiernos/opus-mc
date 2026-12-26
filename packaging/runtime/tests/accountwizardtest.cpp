/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: BSD-3-Clause
*/

#include "configurationmodel.h"
#include "consolelog.h"

#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>

#include <KConfig>
#include <KConfigGroup>

#include <QApplication>
#include <QDir>
#include <QProcess>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

/** Runs the wizard's automatic setup against an Akonadi of its own; started by tests/runtime-isolation.sh. */
class AccountWizardTest : public QObject
{
    Q_OBJECT
private:
    static int akonadictl(const QString &command)
    {
        return QProcess::execute(u"akonadictl"_s, {command, u"--wait"_s});
    }

private Q_SLOTS:
    void initTestCase()
    {
        QCOMPARE(qEnvironmentVariable("OPUS_MC_ISOLATED_RUNTIME_TEST"), u"1"_s);
        // Only the account under test runs.
        qputenv("AKONADI_DISABLE_AGENT_AUTOSTART", "true");
        QCOMPARE(akonadictl(u"start"_s), 0);
        QTRY_VERIFY_WITH_TIMEOUT(Akonadi::AgentManager::self()->type(u"akonadi_imap_resource"_s).isValid(), 20000);
    }

    void cleanupTestCase()
    {
        QCOMPARE(akonadictl(u"stop"_s), 0);
    }

    /** The settings are written after createAutomaticAccount() has deleted its configuration (GH499). */
    void savesTheSettingsOfAnAutomaticAccount()
    {
        Server incoming;
        incoming.type = Server::Type::IMAP;
        incoming.hostname = u"imap.example.invalid"_s;
        incoming.port = 993;
        incoming.username = u"ana@example.invalid"_s;
        incoming.socketType = MailTransport::Transport::EnumEncryption::SSL;
        incoming.authType = MailTransport::Transport::EnumAuthenticationType::PLAIN;
        EmailProvider provider;
        provider.imapServers = {incoming};

        ConfigurationModel model;
        model.setEmail(u"ana@example.invalid"_s);
        model.setEmailProvider(provider);
        QCOMPARE_GT(model.rowCount(), 0);
        ConsoleLog log;
        model.createAutomaticAccount(0, &log, false);

        const QDir config(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation));
        const auto savedServer = [&config]() {
            const QStringList files = config.entryList({u"akonadi_imap_resource_*rc"_s}, QDir::Files);
            return files.isEmpty() ? QString()
                                   : KConfig(config.filePath(files.constFirst()), KConfig::SimpleConfig).group(u"network"_s).readEntry("ImapServer", QString());
        };
        QTRY_COMPARE_WITH_TIMEOUT(savedServer(), incoming.hostname, 10000);
    }
};

QTEST_MAIN(AccountWizardTest)

#include "accountwizardtest.moc"
