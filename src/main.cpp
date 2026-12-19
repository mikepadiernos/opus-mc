/*
 * kmail: KDE mail client
 * SPDX-FileCopyrightText: 1996-1998 Stefan Taferner <taferner@kde.org>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */

#include "config-kmail.h"
#include "kmail_options.h"
#include "kmkernel.h" //control center

#include "kmail_debug.h"
#undef Status // stupid X headers

#include "aboutdata.h"
#include "applicationactivation.h"

#include <KCrash>
#if defined(Q_OS_LINUX)
#include <KStartupInfo>
#include <KWaylandExtras>
#endif
#include <KWindowSystem>
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QIcon>
#include <QSessionManager>
#include <QTextStream>
#include <QWebEngineUrlScheme>

#if KMAIL_WITH_KUSERFEEDBACK
#include "userfeedback/kmailuserfeedbackprovider.h"
#include <KUserFeedback/Provider>
#endif

#include <KIconTheme>

#include <KStyleManager>

#include "runtimeisolation.h"

using namespace Qt::Literals::StringLiterals;

//-----------------------------------------------------------------------------

class OpusMCApplication : public QApplication
{
public:
    using QApplication::QApplication;
    void activate(const QStringList &args, const QString &workingDir, const QString &activationToken);
};

void OpusMCApplication::activate(const QStringList &args, const QString &workingDir, const QString &activationToken)
{
    if (kmkernel->shuttingDown()) {
        qCWarning(KMAIL_LOG) << "Cannot activate Opus MC while it is shutting down";
        return;
    }
#if defined(Q_OS_LINUX)
    if (KWindowSystem::isPlatformX11()) {
        KStartupInfo::setStartupId(activationToken.toUtf8());
    } else if (KWindowSystem::isPlatformWayland()) {
        KWindowSystem::setCurrentXdgActivationToken(activationToken);
    }
#endif
    if (!kmkernel->firstInstance() || !qApp->isSessionRestored()) {
        kmkernel->handleCommandLine(true, args, workingDir);
    }
    kmkernel->setFirstInstance(false);

    KWindowSystem::activateWindow(kmkernel->mainWin()->windowHandle());
}

int main(int argc, char *argv[])
{
    const auto runtimeError = OpusMC::verifyRuntimeIsolation();
    if (!runtimeError.isEmpty()) {
        qCritical().noquote() << runtimeError;
        return 1;
    }
    KIconTheme::initTheme();
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts, true);
    // Necessary for "cid" support in kmail.
    QWebEngineUrlScheme cidScheme("cid");
    cidScheme.setFlags(QWebEngineUrlScheme::SecureScheme | QWebEngineUrlScheme::ContentSecurityPolicyIgnored | QWebEngineUrlScheme::LocalScheme
                       | QWebEngineUrlScheme::LocalAccessAllowed);
    cidScheme.setSyntax(QWebEngineUrlScheme::Syntax::Path);
    QWebEngineUrlScheme::registerScheme(cidScheme);

    OpusMCApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("kmail"_ba);
    app.setWindowIcon(QIcon::fromTheme(u"io.github.mikepadiernos.opus-mc"_s, QIcon(u":/icons/io.github.mikepadiernos.opus-mc.svg"_s)));

    KStyleManager::initStyle();

    KMail::AboutData about;
    KAboutData::setApplicationData(about);
    KCrash::initialize();

    QCommandLineParser parser;
    QCommandLineParser *cmdArgs = &parser;
    about.setupCommandLine(cmdArgs);
    kmail_options(cmdArgs);

    const QStringList args = QApplication::arguments();
    cmdArgs->process(args);
    about.processCommandLine(cmdArgs);

#if KMAIL_WITH_KUSERFEEDBACK
    if (cmdArgs->isSet(u"feedback"_s)) {
        const KMailUserFeedbackProvider userFeedback(nullptr);
        QTextStream(stdout) << userFeedback.describeDataSources() << '\n';
        return 0;
    }
#endif
    bool enableDebug = false;
    if (cmdArgs->isSet(u"debug"_s)) {
        enableDebug = true;
    }

    OpusMC::ApplicationActivation activation(qEnvironmentVariable("AKONADI_INSTANCE"), QDBusConnection::sessionBus());
    const auto token = KWindowSystem::isPlatformWayland() ? qEnvironmentVariable("XDG_ACTIVATION_TOKEN") : qEnvironmentVariable("DESKTOP_STARTUP_ID");
    const auto result = activation.start(args, QDir::currentPath(), token);
    if (result == OpusMC::ApplicationActivation::StartResult::Failed) {
        qCCritical(KMAIL_LOG).noquote() << activation.errorString();
        return 1;
    }
    if (result == OpusMC::ApplicationActivation::StartResult::Forwarded) {
        return 0;
    }
    auto flags = qgetenv("QTWEBENGINE_CHROMIUM_FLAGS");
    if (!flags.contains("--disable-in-process-stack-traces")) {
        flags.append(" --disable-in-process-stack-traces");
        qputenv("QTWEBENGINE_CHROMIUM_FLAGS", flags);
    }
    QObject::connect(&activation, &OpusMC::ApplicationActivation::activationRequested, &app, &OpusMCApplication::activate);
#if defined(Q_OS_LINUX)
    QObject::connect(&app, &QGuiApplication::focusWindowChanged, &app, [](QWindow *window) {
        if (window && KWindowSystem::isPlatformWayland()) {
            KWaylandExtras::exportToplevel(window).then([](const QString &handle) {
                qputenv("PINENTRY_GEOM_HINT", QUrl::toPercentEncoding(handle));
            });
        }
    });
#endif
    // local, do the init
    KMKernel kmailKernel;
    kmailKernel.init();

    // and session management
    kmailKernel.doSessionManagement();

    // any dead letters?
    kmailKernel.recoverDeadLetters();
    QObject::connect(&app, &QGuiApplication::commitDataRequest, &app, [&kmailKernel](QSessionManager &) {
        kmailKernel.dumpDeadLetters();
        kmailKernel.setShuttingDown(true);
    });

    kmkernel->setupDBus(); // Ok. We are ready for D-Bus requests.

    kmkernel->setAllowToDebug(enableDebug);
    activation.setReady();

    // Go!
    const int ret = qApp->exec();
    // clean up
    kmailKernel.cleanup();
    return ret;
}
