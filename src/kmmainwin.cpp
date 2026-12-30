/*
 * kmail: KDE mail client
 * SPDX-FileCopyrightText: 1996-1998 Stefan Taferner <taferner@kde.org>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */

#include "kmmainwin.h"
#include "config-kmail.h"

#include "accounts/accountswindow.h"
#include "accounts/accountsync.h"
#include "accounts/accountsyncmonitor.h"
#include "accounts/changejournal.h"
#include "operations/operationlog.h"
#include "operations/operationswindow.h"
#include "operations/operationtracker.h"
#if OPUS_MC_WITH_CALENDAR
#include "calendar/calendarworkspace.h"
#endif
#if OPUS_MC_WITH_CONTACTS_WORKSPACE
#include "contacts/contactsworkspace.h"
#endif
#if OPUS_MC_WITH_TASKS
#include "tasks/tasksworkspace.h"
#endif
#include "features/featureregistry.h"
#if OPUS_MC_WITH_NOTES
#include "notes/notesworkspace.h"
#endif
#if OPUS_MC_WITH_NEWS
#include "news/newsworkspace.h"
#endif
#include "configuredialog/iconnormalizationsettings.h"
#include "kmail_debug.h"
#include "kmmainwidget.h"
#include "settings/kmailsettings.h"
#include "tag/tagactionmanager.h"
#include "util.h"
#include "widgets/accentselectionstyle.h"
#include "widgets/areashortcuts.h"
#include "widgets/columnnavigator.h"
#include "widgets/featureselector.h"
#include "widgets/featureworkspacestack.h"
#include "widgets/linevisibilitystyle.h"
#include "widgets/maintoolbaractions.h"
#include "widgets/pendingkeys.h"
#include "widgets/sidebarpresentation.h"
#include "widgets/statusindicators.h"
#include "widgets/stylechain.h"
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>
#include <Akonadi/CollectionStatistics>
#include <Akonadi/CollectionStatisticsJob>
#include <Akonadi/Monitor>
#include <Akonadi/SpecialMailCollections>
#include <Libkdepim/ProgressManager>
#include <Libkdepim/ProgressStatusBarWidget>
#include <Libkdepim/StatusbarProgressWidget>
#include <PimCommon/BroadcastStatus>
#include <PimCommon/NetworkManager>

#include <TextAddonsWidgets/NeedUpdateVersionUtils>
#include <TextAddonsWidgets/NeedUpdateVersionWidget>

#include <KConfig>
#include <KConfigGroup>
#include <KToolBar>
#include <QApplication>
#include <QStatusBar>
#include <QTimer>

#include <KActionCollection>
#include <KConfigGui>
#include <KEditToolBar>
#include <KHamburgerMenu>
#include <KLocalizedString>
#include <KMessageBox>
#include <KStandardAction>
#include <KToggleFullScreenAction>
#include <KXMLGUIClient>
#include <KXMLGUIFactory>
#include <MailCommon/FolderTreeView>
#include <MailCommon/MailKernel>
#include <QMenuBar>

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QLabel>
#include <QMenu>
#include <QPointer>
#include <QSaveFile>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

// signal handler for SIGINT & SIGTERM
#ifdef Q_OS_UNIX
#include <KSignalHandler>
#include <csignal>
#endif

#include <chrono>
using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;

KMMainWin::KMMainWin(QWidget *)
    : KXmlGuiWindow(nullptr)
    , mMessageLabel(new QLabel(i18nc("@label:textbox", "Starting…")))

{
#ifdef Q_OS_UNIX
    /**
     * Set up signal handler for SIGINT and SIGTERM
     */
    KSignalHandler::self()->watchSignal(SIGINT);
    KSignalHandler::self()->watchSignal(SIGTERM);
    connect(KSignalHandler::self(), &KSignalHandler::signalReceived, this, [this](int signal) {
        if (signal == SIGINT || signal == SIGTERM) {
            // Intercept console.
            printf("Shutting down…\n");
            slotQuit();
        }
    });
#endif
    setObjectName("kmail-mainwindow#"_L1);
    KMail::Util::setWindowTag(this, u"main"_s);

    resize(700, 500); // The default size

    auto mainWidget = new QWidget(this);
    auto mainWidgetLayout = new QVBoxLayout(mainWidget);
    mainWidgetLayout->setContentsMargins({});
    if (TextAddonsWidgets::NeedUpdateVersionUtils::checkVersion()) {
        if (const auto status =
                TextAddonsWidgets::NeedUpdateVersionUtils::obsoleteVersionStatus(QLatin1String(KMAIL_RELEASE_VERSION_DATE), QDate::currentDate());
            status != TextAddonsWidgets::NeedUpdateVersionUtils::ObsoleteVersion::NotObsoleteYet) {
            auto needUpdateVersionWidget = new TextAddonsWidgets::NeedUpdateVersionWidget(this);
            mainWidgetLayout->addWidget(needUpdateVersionWidget);
            needUpdateVersionWidget->setObsoleteVersion(status);
        }
    }

    mKMMainWidget = new KMMainWidget(this, this, actionCollection());
    // Mail is the first workspace; other features open beside it in the same
    // window when their toolbar buttons are chosen. Factories run on first
    // use, which the feature registry allows only for active features.
    mFeatureRegistry = new KMail::FeatureRegistry(kmkernel->config(), KMail::FeatureRegistry::compiledFeatures(), this);
    // The Settings window saves feature choices; apply them when it closes.
    connect(kmkernel, &KMKernel::configChanged, mFeatureRegistry, &KMail::FeatureRegistry::reload);
    connect(kmkernel, &KMKernel::configChanged, this, &KMMainWin::applyStyleOptions);
    mWorkspaceStack = new KMail::FeatureWorkspaceStack(mainWidget);
    mWorkspaceStack->setObjectName(u"featureWorkspaceStack"_s);
    mWorkspaceStack->setWorkspace(KMail::MainToolBarActions::Feature::Mail, mKMMainWidget);
#if OPUS_MC_WITH_CALENDAR
    mWorkspaceStack->setWorkspaceFactory(KMail::MainToolBarActions::Feature::Calendar, [](QWidget *parent) {
        return new KMail::CalendarWorkspace(parent);
    });
#endif
#if OPUS_MC_WITH_CONTACTS_WORKSPACE
    mWorkspaceStack->setWorkspaceFactory(KMail::MainToolBarActions::Feature::Contacts, [](QWidget *parent) {
        auto contacts = new KMail::ContactsWorkspace(parent);
        // Write Email… opens the composer; the message waits in the outbox while offline (#345).
        QObject::connect(contacts, &KMail::ContactsWorkspace::composeRequested, contacts, [](const QStringList &recipients) {
            KMKernel::self()->openComposer(recipients.join(u", "_s), QString(), QString(), QString(), QString(), false);
        });
        return contacts;
    });
#endif
#if OPUS_MC_WITH_TASKS
    mWorkspaceStack->setWorkspaceFactory(KMail::MainToolBarActions::Feature::Tasks, [](QWidget *parent) {
        return new KMail::TasksWorkspace(parent);
    });
#endif
#if OPUS_MC_WITH_NOTES
    KMail::NotesWorkspace::trackBackend(mFeatureRegistry);
    mWorkspaceStack->setWorkspaceFactory(KMail::MainToolBarActions::Feature::Notes, [](QWidget *parent) {
        return new KMail::NotesWorkspace(parent);
    });
#endif
#if OPUS_MC_WITH_NEWS
    KMail::NewsWorkspace::trackBackend(mFeatureRegistry);
    mWorkspaceStack->setWorkspaceFactory(KMail::MainToolBarActions::Feature::News, [](QWidget *parent) {
        return new KMail::NewsWorkspace(parent);
    });
#endif
    mainWidgetLayout->addWidget(mWorkspaceStack);

    // Don't initialize in constructor. We need this statusbar created
    // Bug 460289
    mProgressBar = new KPIM::ProgressStatusBarWidget(statusBar(), this);
    connect(mKMMainWidget, &KMMainWidget::recreateGui, this, &KMMainWin::slotUpdateGui);
    setCentralWidget(mainWidget);
    setupStatusBar();
    if (!kmkernel->xmlGuiInstanceName().isEmpty()) {
        setComponentName(kmkernel->xmlGuiInstanceName(), i18n("KMail2"));
    }
    // View > Show Main Toolbar and Settings show and hide the toolbar; a Settings > Show Toolbar would be a third place (#408).
    setStandardToolBarMenuEnabled(false);

    KStandardActions::configureToolbars(this, &KMMainWin::slotEditToolbars, actionCollection());

    KStandardActions::keyBindings(this, &KMMainWin::slotConfigureShortcuts, actionCollection());

    mShowMenuBarAction = KStandardAction::showMenubar(this, &KMMainWin::slotToggleMenubar, actionCollection());
    if (menuBar()) {
        mHamburgerMenu = KStandardAction::hamburgerMenu(nullptr, nullptr, actionCollection());
        mHamburgerMenu->setShowMenuBarAction(mShowMenuBarAction);
        mHamburgerMenu->setMenuBar(menuBar());
        connect(mHamburgerMenu, &KHamburgerMenu::aboutToShowMenu, this, [this]() {
            updateHamburgerMenu();
            // Immediately disconnect. We only need to run this once, but on demand.
            // NOTE: The nullptr at the end disconnects all connections between
            // q and mHamburgerMenu's aboutToShowMenu signal.
            disconnect(mHamburgerMenu, &KHamburgerMenu::aboutToShowMenu, this, nullptr);
        });
    }

    KStandardActions::quit(this, &KMMainWin::slotQuit, actionCollection());
    // KMainWindow saves the status bar's and toolbars' visibility with the window state.
    createStandardStatusBarAction();
    actionCollection()->addAction(QLatin1StringView(KMail::SidebarPresentation::visibilityActionName),
                                  KMail::SidebarPresentation::createVisibilityAction(this));
    setupMainToolBarActions();
    setupStatusIndicators();
    // Before createGUI(), which applies the shortcuts the user saved over these defaults.
    KMail::AreaShortcuts::assignDefaults(actionCollection());
    createGUI(u"kmmainwin.rc"_s);

    // must be after createGUI, otherwise e.g toolbar settings are not loaded
    setStateConfigGroup(u"Main Window"_s);
    // The next line implicitly calls applyMainWindowSettings(stateConfigGroup())
    setAutoSaveSettings(stateConfigGroup(), true);
    applyDefaultMainToolBarPlacement();
    KMail::SidebarPresentation::syncVisibilityAction(this, actionCollection()->action(QLatin1StringView(KMail::SidebarPresentation::visibilityActionName)));

    connect(PimCommon::BroadcastStatus::instance(), &PimCommon::BroadcastStatus::statusMsg, this, &KMMainWin::displayStatusMessage);

    connect(mKMMainWidget, &KMMainWidget::captionChangeRequest, this, qOverload<const QString &>(&KMainWindow::setCaption));

    mKMMainWidget->updateQuickSearchLineText();
    mShowMenuBarAction->setChecked(KMailSettings::self()->showMenuBar());
    slotToggleMenubar(true);
    connect(guiFactory(), &KXMLGUIFactory::shortcutsSaved, this, &KMMainWin::slotShortcutSaved);

    mShowFullScreenAction = KStandardAction::fullScreen(nullptr, nullptr, this, actionCollection());
    actionCollection()->setDefaultShortcut(mShowFullScreenAction, Qt::Key_F11);
    connect(mShowFullScreenAction, &QAction::toggled, this, &KMMainWin::slotFullScreen);
    KMKernel::self()->setSystemTryAssociatedWindow(windowHandle());
    applyStyleOptions();
}

void KMMainWin::applyStyleOptions()
{
    KMail::IconNormalizationStyle::apply(KMail::IconNormalizationSettings::load());
    KMail::LineVisibilityStyle::apply(KMailSettings::self()->showLines());
    KMail::AccentSelectionStyle::apply(KMailSettings::self()->messageListSelection() == static_cast<int>(KMail::AccentSelectionStyle::Choice::Accent));
}

void KMMainWin::changeEvent(QEvent *event)
{
    KXmlGuiWindow::changeEvent(event);
    // A new Plasma widget style replaces the application style, including the
    // icon normalization, line visibility, and accent selection wrappers; wrap the new style once
    // every widget has it. Each apply wraps only when its option needs it.
    if (event->type() == QEvent::StyleChange
        && (!KMail::StyleChain::find<KMail::IconNormalizationStyle>(QApplication::style())
            || !KMail::StyleChain::find<KMail::LineVisibilityStyle>(QApplication::style())
            || !KMail::StyleChain::find<KMail::AccentSelectionStyle>(QApplication::style()))) {
        QMetaObject::invokeMethod(this, &KMMainWin::applyStyleOptions, Qt::QueuedConnection);
    }
}

KMMainWin::~KMMainWin()
{
    // Avoids a crash if there are any Akonadi jobs running, which may
    // attempt to display a status message when they are killed.
    disconnect(PimCommon::BroadcastStatus::instance(), &PimCommon::BroadcastStatus::statusMsg, this, nullptr);
}

void KMMainWin::slotFullScreen(bool t)
{
    KToggleFullScreenAction::setFullScreen(this, t);
    QMenuBar *mb = menuBar();
    if (t) {
        auto b = new QToolButton(mb);
        b->setDefaultAction(mShowFullScreenAction);
        b->setSizePolicy(QSizePolicy(QSizePolicy::Minimum, QSizePolicy::Ignored));
        b->setFont(QFontDatabase::systemFont(QFontDatabase::SmallestReadableFont));
        mb->setCornerWidget(b, Qt::TopRightCorner);
        b->setVisible(true);
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    } else {
        if (QWidget *w = mb->cornerWidget(Qt::TopRightCorner)) {
            mb->setCornerWidget(nullptr, Qt::TopRightCorner);
            w->hide();
            w->deleteLater();
        }
    }
}

void KMMainWin::updateHamburgerMenu()
{
    delete mHamburgerMenu->menu();
    auto menu = new QMenu(this);
    menu->addAction(actionCollection()->action(KStandardActions::name(KStandardActions::Open)));
    menu->addAction(actionCollection()->action(KStandardActions::name(KStandardActions::SaveAs)));
    menu->addAction(actionCollection()->action(KStandardActions::name(KStandardActions::Print)));
    menu->addSeparator();
    menu->addAction(actionCollection()->action(u"check_mail"_s));
    menu->addAction(actionCollection()->action(u"check_mail_in"_s));
    menu->addAction(actionCollection()->action(u"send_queued"_s));
    menu->addAction(actionCollection()->action(u"send_queued_via"_s));
    menu->addSeparator();

    menu->addAction(actionCollection()->action(QLatin1StringView(KMail::MainToolBarActions::accountsActionName)));
    menu->addAction(actionCollection()->action(u"kmail_configure_kmail"_s));
    menu->addAction(actionCollection()->action(u"kmail_configure_notifications"_s));
    menu->addSeparator();

    menu->addAction(actionCollection()->action(KStandardActions::name(KStandardActions::Quit)));
    mHamburgerMenu->setMenu(menu);
}

KMMainWidget *KMMainWin::mainKMWidget() const
{
    return mKMMainWidget;
}

void KMMainWin::displayStatusMessage(const QString &aText)
{
    if (!statusBar() || !mProgressBar->littleProgress()) {
        return;
    }
    const int statusWidth = statusBar()->width() - mProgressBar->littleProgress()->width() - fontMetrics().maxWidth();

    const QString text = fontMetrics().elidedText(u' ' + aText, Qt::ElideRight, statusWidth);

    // ### FIXME: We should disable richtext/HTML (to avoid possible denial of service attacks),
    // but this code would double the size of the status bar if the user hovers
    // over an <foo@bar.com>-style email address :-(
    //  text.replace("&", "&amp;");
    //  text.replace("<", "&lt;");
    //  text.replace(">", "&gt;");
    mMessageLabel->setText(text);
    mMessageLabel->setToolTip(aText);
}

void KMMainWin::slotToggleMenubar(bool dontShowWarning)
{
    if (menuBar()) {
        if (mShowMenuBarAction->isChecked()) {
            menuBar()->show();
        } else {
            if (!dontShowWarning && (!toolBar()->isVisible() || !toolBar()->actions().contains(mHamburgerMenu))) {
                const QString accel = mShowMenuBarAction->shortcut().toString(QKeySequence::NativeText);
                KMessageBox::information(this,
                                         i18n("<qt>This will hide the menu bar completely."
                                              " You can show it again by typing %1.</qt>",
                                              accel),
                                         i18nc("@title:window", "Hide menu bar"),
                                         u"HideMenuBarWarning"_s);
            }
            menuBar()->hide();
        }
        KMailSettings::self()->setShowMenuBar(mShowMenuBarAction->isChecked());
    }
}

void KMMainWin::slotEditToolbars()
{
    // The settings must be saved to the stateConfigGroup(), because
    // slotUpdateGui() restores them from there.
    KConfigGroup grp = stateConfigGroup();
    saveMainWindowSettings(grp);
    QPointer<KEditToolBar> dlg = new KEditToolBar(guiFactory(), this);
    connect(dlg.data(), &KEditToolBar::newToolBarConfig, this, &KMMainWin::slotUpdateGui);

    dlg->exec();
    delete dlg;
}

void KMMainWin::slotUpdateGui()
{
    // remove dynamically created actions before editing
    mKMMainWidget->clearFilterActions();
    mKMMainWidget->tagActionManager()->clearActions();
    mKMMainWidget->clearPluginActions();

    createGUI(u"kmmainwin.rc"_s);
    applyMainWindowSettings(stateConfigGroup());
    KMail::SidebarPresentation::syncVisibilityAction(this, actionCollection()->action(QLatin1StringView(KMail::SidebarPresentation::visibilityActionName)));
    if (mMainToolBarActions) {
        mMainToolBarActions->refreshWrappedActions();
    }

    // plug dynamically created actions again
    mKMMainWidget->initializeFilterActions(false);
    mKMMainWidget->updateFolderSectionActions();
    mKMMainWidget->tagActionManager()->createActions();
    // FIXME mKMMainWidget->initializePluginActions();
}

bool KMMainWin::openFeatureChoice(QWidget *from)
{
    if (!from || !mWorkspaceStack || !mMainToolBarActions || !mWorkspaceStack->isAncestorOf(from)) {
        return false;
    }
    using Feature = KMail::MainToolBarActions::Feature;
    QList<KMail::FeatureSelector::Entry> entries;
    for (const Feature feature : {Feature::Mail, Feature::Calendar, Feature::Contacts, Feature::News, Feature::Tasks, Feature::Notes}) {
        const QAction *action = mMainToolBarActions->featureAction(feature);
        // Features turned off are not offered; ones not available yet say why.
        if (!action || !action->isVisible()) {
            continue;
        }
        const bool available = mMainToolBarActions->isFeatureAvailable(feature);
        entries.append(
            {static_cast<int>(feature), KMail::MainToolBarActions::featureName(feature), action->icon(), available, available ? QString() : action->toolTip()});
    }
    if (entries.size() < 2) {
        return false;
    }
    if (!mFeatureSelector) {
        mFeatureSelector = new KMail::FeatureSelector(this);
        // As the toolbar button: switches and focuses the feature's first column, also for the current one.
        connect(mFeatureSelector, &KMail::FeatureSelector::chosen, this, [this](int id) {
            if (QAction *action = mMainToolBarActions->featureAction(static_cast<Feature>(id))) {
                action->trigger();
            }
        });
    }
    const QPoint position = mWorkspaceStack->mapToGlobal(QPoint(0, 0));
    mFeatureSelector->open(entries, static_cast<int>(mWorkspaceStack->currentFeature()), position, from);
    return true;
}

void KMMainWin::setupMainToolBarActions()
{
    // Registered before createGUI() so kmmainwin.rc can place them. The
    // inherited actions stay in the collection, so Configure Toolbars still
    // offers them even though the default toolbar no longer shows them.
    mMainToolBarActions = new KMail::MainToolBarActions(actionCollection(), this);
    mMainToolBarActions->setDebugLoggingEnabled(KMAIL_LOG().isDebugEnabled());
    KMail::bindFeatureShell(mFeatureRegistry, mMainToolBarActions, mWorkspaceStack);
    // Window-level commands keep their shortcuts while another workspace hides
    // Mail; mail commands do not, so they cannot act on the hidden selection.
    mWorkspaceStack->setMailActions(actionCollection(),
                                    {KStandardActions::name(KStandardActions::Quit),
                                     KStandardActions::name(KStandardActions::ConfigureToolbars),
                                     KStandardActions::name(KStandardActions::KeyBindings),
                                     KStandardActions::name(KStandardActions::ShowMenubar),
                                     KStandardActions::name(KStandardActions::HamburgerMenu),
                                     KStandardActions::name(KStandardActions::FullScreen),
                                     u"kmail_configure_kmail"_s,
                                     u"addressbook"_s});

    connect(mMainToolBarActions, &KMail::MainToolBarActions::featureRequested, this, [this](KMail::MainToolBarActions::Feature feature) {
        // Activating a feature shows its workspace and focuses its primary column.
        QWidget *workspace = mWorkspaceStack->showFeature(feature);
        if (feature == KMail::MainToolBarActions::Feature::Mail) {
            if (auto view = mKMMainWidget->folderTreeView()) {
                view->setFocus(Qt::ShortcutFocusReason);
            }
            return;
        }
#if OPUS_MC_WITH_CALENDAR
        if (auto calendar = qobject_cast<KMail::CalendarWorkspace *>(workspace)) {
            calendar->focusPrimaryColumn();
        }
#endif
#if OPUS_MC_WITH_CONTACTS_WORKSPACE
        if (auto contacts = qobject_cast<KMail::ContactsWorkspace *>(workspace)) {
            contacts->focusPrimaryColumn();
        }
#endif
#if OPUS_MC_WITH_TASKS
        if (auto tasks = qobject_cast<KMail::TasksWorkspace *>(workspace)) {
            tasks->focusPrimaryColumn();
        }
#endif
#if OPUS_MC_WITH_NOTES
        if (auto notes = qobject_cast<KMail::NotesWorkspace *>(workspace)) {
            notes->focusPrimaryColumn();
        }
#endif
#if OPUS_MC_WITH_NEWS
        if (auto news = qobject_cast<KMail::NewsWorkspace *>(workspace)) {
            news->focusPrimaryColumn();
        }
#endif
        Q_UNUSED(workspace)
    });
    // Left from a feature's first column opens feature choice (roadmap M00 item 7).
    KMail::ColumnNavigator::setFeatureChoice([window = QPointer<KMMainWin>(this)](QWidget *from) {
        return window && window->openFeatureChoice(from);
    });
    connect(mMainToolBarActions, &KMail::MainToolBarActions::accountsRequested, this, &KMMainWin::showAccountsWindow);
    // The operations center records jobs from the start, whether or not it is open.
    mOperationLog = new KMail::OperationLog(this);
    // Failures stay listed across restarts until dismissed (#325).
    if (QFile failures(KMail::OperationLog::failuresPath()); failures.open(QIODevice::ReadOnly)) {
        mOperationLog->restoreFailures(failures.readAll());
    }
    mSavedOperationFailures = mOperationLog->saveFailures();
    new KMail::OperationTracker(mOperationLog, mOperationLog);
    mMainToolBarActions->setFailedOperationCount(mOperationLog->failedCount());
    connect(mOperationLog, &KMail::OperationLog::countsChanged, this, [this]() {
        mMainToolBarActions->setFailedOperationCount(mOperationLog->failedCount());
        const QByteArray failures = mOperationLog->saveFailures();
        if (failures == mSavedOperationFailures) {
            return;
        }
        const QString path = KMail::OperationLog::failuresPath();
        QDir().mkpath(QFileInfo(path).absolutePath());
        QSaveFile file(path);
        if (file.open(QIODevice::WriteOnly) && file.write(failures) == failures.size() && file.commit()) {
            mSavedOperationFailures = failures;
        } else {
            qCWarning(KMAIL_LOG) << "Cannot save the failed operations to" << path << file.errorString();
        }
    });
    connect(mMainToolBarActions, &KMail::MainToolBarActions::activitiesRequested, this, &KMMainWin::showOperationsWindow);

    // Count top-level operations for the Activities entry; children belong to
    // an operation already counted.
    auto progressManager = KPIM::ProgressManager::instance();
    mActiveOperationCount = progressManager->isEmpty() ? 0 : 1;
    mMainToolBarActions->setActiveOperationCount(mActiveOperationCount);
    connect(progressManager, &KPIM::ProgressManager::progressItemAdded, this, [this](KPIM::ProgressItem *item) {
        if (!item->parent()) {
            mMainToolBarActions->setActiveOperationCount(++mActiveOperationCount);
        }
    });
    connect(progressManager, &KPIM::ProgressManager::progressItemCompleted, this, [this, progressManager](KPIM::ProgressItem *item) {
        if (!item->parent()) {
            mActiveOperationCount = progressManager->isEmpty() ? 0 : std::max(0, mActiveOperationCount - 1);
            mMainToolBarActions->setActiveOperationCount(mActiveOperationCount);
        }
    });
}

void KMMainWin::showOperationsWindow()
{
    // One window, raised again when asked for a second time; closing deletes it.
    if (!mOperationsWindow) {
        mOperationsWindow = new KMail::OperationsWindow(mOperationLog, this);
        mOperationsWindow->setAttribute(Qt::WA_DeleteOnClose);
        connect(mOperationsWindow, &KMail::OperationsWindow::filterLogRequested, this, [this]() {
            if (QAction *filterLog = actionCollection()->action(QLatin1StringView(KMail::MainToolBarActions::filterLogActionName))) {
                filterLog->trigger();
            }
        });
    }
    mOperationsWindow->show();
    mOperationsWindow->raise();
    mOperationsWindow->activateWindow();
}

void KMMainWin::setupStatusIndicators()
{
    // Status bar items (#320), each shown only while it applies.
    mStatusIndicators = new KMail::StatusIndicators(statusBar());
    statusBar()->insertPermanentWidget(0, mStatusIndicators);
    // Each account's sync, refused sign-in, and last successful sync (#458), from startup.
    mAccountSync = new KMail::AccountSyncTracker(kmkernel->config(), this);
    new KMail::AccountSyncMonitor(mAccountSync, mAccountSync);

    const auto updateConnection = [this]() {
        using Connection = KMail::StatusIndicators::Connection;
        if (KMailSettings::self()->networkState() == KMailSettings::EnumNetworkState::Offline) {
            mStatusIndicators->setConnection(Connection::WorkingOffline);
        } else {
            mStatusIndicators->setConnection(PimCommon::NetworkManager::self()->isOnline() ? Connection::Online : Connection::NoNetwork);
        }
    };
    connect(kmkernel, &KMKernel::onlineStatusChanged, this, updateConnection);
    connect(PimCommon::NetworkManager::self(), &PimCommon::NetworkManager::networkStatusChanged, this, updateConnection);
    connect(mStatusIndicators, &KMail::StatusIndicators::goOnlineRequested, kmkernel, &KMKernel::resumeNetworkJobs);
    updateConnection();

    // Accounts that are not set up, or report a problem while the app is online (#339).
    const auto updateAttention = [this]() {
        const bool online = mStatusIndicators->connection() == KMail::StatusIndicators::Connection::Online;
        QStringList details;
        const Akonadi::AgentInstance::List instances = Akonadi::AgentManager::self()->instances();
        for (const Akonadi::AgentInstance &instance : instances) {
            if (!instance.type().capabilities().contains(u"Resource"_s)) {
                continue;
            }
            // A refused sign-in has its own item, Sign In.
            if (mAccountSync->account(instance.identifier()).signInNeeded) {
                continue;
            }
            if (instance.status() == Akonadi::AgentInstance::NotConfigured) {
                details.append(i18nc("@info:tooltip %1 is an account name", "%1: not set up", instance.name()));
            } else if (online && instance.status() == Akonadi::AgentInstance::Broken) {
                details.append(instance.statusMessage().isEmpty()
                                   ? instance.name()
                                   : i18nc("@info:tooltip %1 is an account name, %2 its problem", "%1: %2", instance.name(), instance.statusMessage()));
            }
        }
        mStatusIndicators->setAttention(int(details.size()), details.join(u'\n'));
    };
    connect(Akonadi::AgentManager::self(), &Akonadi::AgentManager::instanceStatusChanged, this, updateAttention);
    connect(Akonadi::AgentManager::self(), &Akonadi::AgentManager::instanceAdded, this, updateAttention);
    connect(Akonadi::AgentManager::self(), &Akonadi::AgentManager::instanceRemoved, this, updateAttention);
    connect(Akonadi::AgentManager::self(), &Akonadi::AgentManager::instanceOnline, this, updateAttention);
    connect(kmkernel, &KMKernel::onlineStatusChanged, this, updateAttention);
    connect(PimCommon::NetworkManager::self(), &PimCommon::NetworkManager::networkStatusChanged, this, updateAttention);
    connect(mAccountSync, &KMail::AccountSyncTracker::changed, this, updateAttention);
    updateAttention();

    // Sign In for accounts whose sign-in was refused, which accounts sync now, and when each last synced.
    const auto updateSync = [this]() {
        QList<KMail::StatusIndicators::SignIn> signIn;
        const QList<KMail::AccountSyncTracker::Account> refused = mAccountSync->signInAccounts();
        for (const KMail::AccountSyncTracker::Account &account : refused) {
            signIn.append({account.identifier, account.name, account.signInMessage});
        }
        mStatusIndicators->setSignIn(signIn);
        QList<KMail::StatusIndicators::Syncing> syncing;
        const QList<KMail::AccountSyncTracker::Account> running = mAccountSync->syncingAccounts();
        for (const KMail::AccountSyncTracker::Account &account : running) {
            syncing.append({account.name, account.progress, KMail::AccountSyncTracker::progressText(account)});
        }
        mStatusIndicators->setSyncing(syncing);
        mStatusIndicators->setLastSynced(mAccountSync->lastSyncedDetails());
    };
    connect(mAccountSync, &KMail::AccountSyncTracker::changed, this, updateSync);
    // "Yesterday" and dates follow the clock.
    auto syncClock = new QTimer(mStatusIndicators);
    connect(syncClock, &QTimer::timeout, this, updateSync);
    syncClock->start(1min);
    updateSync();
    connect(mStatusIndicators, &KMail::StatusIndicators::signInRequested, this, [this](const QString &identifier) {
        showAccountsWindow();
        mAccountsWindow->signIn(identifier);
    });

    // The keys typed so far of a shortcut made of several keys.
    mPendingKeys = new KMail::PendingKeys(
        this,
        [this]() {
            QList<QAction *> actions = actionCollection()->actions();
            if (guiFactory()) {
                const QList<KXMLGUIClient *> clients = guiFactory()->clients();
                for (KXMLGUIClient *client : clients) {
                    if (client != this && client->actionCollection()) {
                        actions.append(client->actionCollection()->actions());
                    }
                }
            }
            // Mail shortcuts do nothing while another area is shown.
            actions.removeIf([this](const QAction *action) {
                return mWorkspaceStack->isBlockedAction(action);
            });
            return actions;
        },
        this);
    connect(mPendingKeys, &KMail::PendingKeys::pendingChanged, this, [this](const QKeySequence &keys) {
        mStatusIndicators->setPendingKeys(keys.toString(QKeySequence::NativeText));
    });

    // Changes recorded while accounts are offline or busy, read from the resources' journals.
    const auto updatePendingChanges = [this]() {
        qint64 pending = 0;
        const Akonadi::AgentInstance::List instances = Akonadi::AgentManager::self()->instances();
        for (const Akonadi::AgentInstance &instance : instances) {
            pending += KMail::ChangeJournal::pendingChanges(KMail::ChangeJournal::path(instance.identifier())).value_or(0);
        }
        mStatusIndicators->setPendingChanges(pending);
    };
    auto pendingTimer = new QTimer(mStatusIndicators);
    connect(pendingTimer, &QTimer::timeout, this, updatePendingChanges);
    pendingTimer->start(5s);
    updatePendingChanges();
    connect(mStatusIndicators, &KMail::StatusIndicators::accountsRequested, this, &KMMainWin::showAccountsWindow);

    // The outbox's message count, from Akonadi's statistics as messages are queued and sent.
    auto outboxMonitor = new Akonadi::Monitor(mStatusIndicators);
    outboxMonitor->setObjectName(u"StatusOutboxMonitor"_s);
    outboxMonitor->fetchCollectionStatistics(true);
    auto outboxTimer = new QTimer(mStatusIndicators);
    outboxTimer->setSingleShot(true);
    outboxTimer->setInterval(250ms);
    connect(outboxTimer, &QTimer::timeout, this, [this, outboxMonitor]() {
        const Akonadi::Collection outbox = CommonKernel->outboxCollectionFolder();
        if (!outbox.isValid()) {
            mStatusIndicators->setOutboxCount(0);
            return;
        }
        if (!outboxMonitor->collectionsMonitored().contains(outbox)) {
            outboxMonitor->setCollectionMonitored(outbox);
        }
        auto job = new Akonadi::CollectionStatisticsJob(outbox, mStatusIndicators);
        connect(job, &KJob::result, mStatusIndicators, [this, job]() {
            mStatusIndicators->setOutboxCount(job->error() ? 0 : job->statistics().count());
        });
    });
    const auto updateOutbox = [outboxTimer]() {
        outboxTimer->start();
    };
    connect(Akonadi::SpecialMailCollections::self(), &Akonadi::SpecialMailCollections::defaultCollectionsChanged, this, updateOutbox);
    connect(outboxMonitor, &Akonadi::Monitor::collectionStatisticsChanged, this, updateOutbox);
    connect(outboxMonitor, &Akonadi::Monitor::itemAdded, this, updateOutbox);
    connect(outboxMonitor, &Akonadi::Monitor::itemRemoved, this, updateOutbox);
    connect(outboxMonitor, &Akonadi::Monitor::itemsMoved, this, updateOutbox);
    updateOutbox();
    connect(mStatusIndicators, &KMail::StatusIndicators::outboxRequested, this, &KMMainWin::showOutbox);

    const auto updateOperations = [this]() {
        mStatusIndicators->setOperationCounts(mOperationLog->runningCount(), mOperationLog->failedCount());
    };
    connect(mOperationLog, &KMail::OperationLog::countsChanged, this, updateOperations);
    updateOperations();
    connect(mStatusIndicators, &KMail::StatusIndicators::operationsRequested, this, &KMMainWin::showOperationsWindow);
}

void KMMainWin::showOutbox()
{
    const Akonadi::Collection outbox = CommonKernel->outboxCollectionFolder();
    if (!outbox.isValid()) {
        return;
    }
    if (QAction *mail = actionCollection()->action(QLatin1StringView(KMail::MainToolBarActions::mailActionName))) {
        mail->trigger();
    }
    mKMMainWidget->slotSelectCollectionFolder(outbox);
}

void KMMainWin::showAccountsWindow()
{
    // One window, raised again when asked for a second time; closing deletes it.
    if (!mAccountsWindow) {
        mAccountsWindow = new KMail::AccountsWindow(mFeatureRegistry, mKMMainWidget->accountColors(), this);
        mAccountsWindow->setAttribute(Qt::WA_DeleteOnClose);
        mAccountsWindow->setSyncTracker(mAccountSync);
        connect(mAccountsWindow, &KMail::AccountsWindow::mailAccountRequested, mAccountsWindow, [window = mAccountsWindow.data()]() {
            KMail::Util::executeAccountWizard(window);
        });
    }
    mAccountsWindow->show();
    mAccountsWindow->raise();
    mAccountsWindow->activateWindow();
}

void KMMainWin::applyDefaultMainToolBarPlacement()
{
    // Runs once per profile, after the saved window state is restored, so the
    // left default replaces the top placement saved before this default existed.
    // Later placements are saved normally and are not applied again.
    KConfigGroup grp = stateConfigGroup();
    if (grp.readEntry(u"MainToolBarLeftDefaultApplied"_s, false)) {
        return;
    }
    if (auto mainToolBar = toolBar(u"mainToolBar"_s)) {
        addToolBar(Qt::LeftToolBarArea, mainToolBar);
    }
    grp.writeEntry(u"MainToolBarLeftDefaultApplied"_s, true);
    grp.config()->sync();
}

void KMMainWin::setupStatusBar()
{
    /* Create a progress dialog and hide it. */
    mMessageLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    statusBar()->addWidget(mMessageLabel);

    QTimer::singleShot(2s, PimCommon::BroadcastStatus::instance(), &PimCommon::BroadcastStatus::reset);
    statusBar()->addPermanentWidget(mKMMainWidget->dkimWidgetInfo());
    statusBar()->addPermanentWidget(mKMMainWidget->zoomLabelIndicator());
    statusBar()->addPermanentWidget(mKMMainWidget->vacationScriptIndicator());
    statusBar()->addPermanentWidget(mProgressBar->littleProgress());
}

void KMMainWin::slotQuit()
{
    mReallyClose = true;
    close();
}

//-----------------------------------------------------------------------------
bool KMMainWin::restoreDockedState(int n)
{
    // Default restore behavior is to show the window once it is restored.
    // Override this if the main window was hidden in the system tray
    // when the session was saved.
    KConfigGroup config(KConfigGui::sessionConfig(), QString::number(n));
    const bool show = !config.readEntry("docked", false);

    return KMainWindow::restore(n, show);
}

void KMMainWin::showAndActivateWindow()
{
    show();
    raise();
    activateWindow();
}

void KMMainWin::saveProperties(KConfigGroup &config)
{
    // This is called by the session manager on log-off
    // Save the shown/hidden status so we can restore to the same state.
    KMainWindow::saveProperties(config);
    config.writeEntry("docked", isHidden());
}

bool KMMainWin::queryClose()
{
    if (kmkernel->shuttingDown() || qApp->isSavingSession() || mReallyClose) {
        return true;
    }
    return kmkernel->canQueryClose();
}

void KMMainWin::slotConfigureShortcuts()
{
    guiFactory()->showConfigureShortcutsDialog();
}

void KMMainWin::slotShortcutSaved()
{
    mKMMainWidget->updateQuickSearchLineText();
}

#include "moc_kmmainwin.cpp"
