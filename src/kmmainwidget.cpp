/*
  This file is part of KMail, the KDE mail client.
  SPDX-FileCopyrightText: 2002 Don Sanders <sanders@kde.org>
  SPDX-FileCopyrightText: 2009-2026 Laurent Montel <montel@kde.org>

  Based on the work of Stefan Taferner <taferner@kde.org>

  SPDX-License-Identifier: GPL-2.0-only
*/

// KMail includes
#include "kmmainwidget.h"
#include "config-kmail.h"
#include "editor/composer.h"
#include "job/clearcachejobinfolderandsubfolderjob.h"
#include "job/composenewmessagejob.h"
#include "kmcommands.h"
#include "kmreadermainwin.h"
#include "kmundoredomanager.h"
#include "searchdialog/quicksearchtofullsearch.h"
#include "searchdialog/searchwindowdialog.h"
#include "snooze/snoozefilterproxymodel.h"
#include "snooze/snoozeutil.h"
#include "util.h"
#include "widgets/accentselectionstyle.h"
#include "widgets/addressbookphotos.h"
#include "widgets/areashortcuts.h"
#include "widgets/attachmentcolumn.h"
#include "widgets/columnnavigator.h"
#include "widgets/expirefolderaction.h"
#include "widgets/filtertabbar.h"
#include "widgets/filtertabmemory.h"
#include "widgets/foldercolumns.h"
#include "widgets/iconnormalizer.h"
#include "widgets/maintoolbaractions.h"
#include "widgets/messagecontacts.h"
#include "widgets/messagecontactsselector.h"
#include "widgets/messagelistfactory.h"
#include "widgets/messagelistspacing.h"
#include "widgets/messageliststate.h"
#include "widgets/messagelisttoolbar.h"
#include "widgets/messagelisttoolbarlayout.h"
#include "widgets/navigationlettersdialog.h"
#include "widgets/searchfieldaction.h"
#include "widgets/searchfieldactions.h"
#include "widgets/senderavatarstrip.h"
#include "widgets/statusfilteractions.h"
#include "widgets/vacationscriptindicatorwidget.h"
#include "widgets/zoomlabelwidget.h"
#include <MailCommon/FolderSelectionDialog>
#include <TemplateParser/CustomTemplatesMenu>
#include <TextAddonsWidgets/ExecutableUtils>

#include "accounts/accountcolors.h"
#include "accounts/accountnames.h"
#include "dialog/archivefolderdialog.h"
#include "foldershortcutactionmanager.h"
#include "job/markallmessagesasreadinfolderandsubfolderjob.h"
#include "job/removeduplicatemessageinfolderandsubfolderjob.h"
#include "manageshowcollectionproperties.h"
#include "plugininterface/kmailplugininterface.h"
#include "settings/kmailsettings.h"
#include "sieveimapinterface/kmsieveimappasswordprovider.h"
#include "tag/tagactionmanager.h"
#include "widgets/collectionpane.h"
#include "widgets/folderaccordion.h"
#include "widgets/folderheadermenu.h"
#include "widgets/foldericonsize.h"
#include "widgets/folderroles.h"
#include "widgets/kactionmenuaccount.h"
#include "widgets/kactionmenutransport.h"
#include <KActionCollection>
#include <KSieveUi/SieveDebugDialog>
#include <MailCommon/FolderTreeView>
#include <MailCommon/MailKernel>
#include <MailCommon/MailUtil>
#include <kconfig_version.h>

#include "collectionpage/collectionmailinglistpage.h"
#include "collectionpage/collectionquotapage.h"
#include "collectionpage/collectionshortcutpage.h"
#include "collectionpage/collectiontemplatespage.h"
#include "collectionpage/collectionviewpage.h"
#include "folderarchive/folderarchiveaccountinfo.h"
#include "folderarchive/folderarchivemanager.h"
#include "folderarchive/folderarchiveutil.h"
#include "job/createnewcontactjob.h"
#include "tag/tagselectdialog.h"
#include <Akonadi/CollectionMaintenancePage>

#include <Akonadi/AgentConfigurationDialog>
#include <MailCommon/CollectionExpiryPage>
#include <MailCommon/CollectionGeneralPage>
#include <MailCommon/ExpireCollectionAttribute>
#include <MailCommon/FavoriteCollectionOrderProxyModel>
#include <MailCommon/FavoriteCollectionWidget>
#include <MailCommon/FilterManager>
#include <MailCommon/MailFilter>
#include <PimCommonAkonadi/CollectionAclPage>

#include <TextAddonsWidgets/WhatsNewMessageNgWidget>
#include <TextAddonsWidgets/WhatsNewNgDialog>

#include <mailcommon/mailcommonsettings_base.h>

#include <MessageViewer/HeaderStyle>
#include <MessageViewer/HeaderStylePlugin>
#include <MessageViewer/MessageViewerSettings>
#include <MessageViewer/Viewer>

#include <KColorSchemeMenu>
#include <KCursorSaver>

#include <MessageComposer/MessageHelper>
#include <MessageComposer/MessageSender>
#include <MessageList/QuickSearchLine>
#include <MessageList/StorageModel>
#include <MessageList/WidgetBase>
#include <QTreeView>
#include <messagelist/messagelistsettings.h>

#include <MessageCore/MessageCoreSettings>

#include "dialog/kmknotify.h"
#include "widgets/displaymessageformatactionmenu.h"

#include "kmlaunchexternalcomponent.h"
#include <KSieveUi/VacationManager>

#include <Libkdepim/ProgressManager>
#include <PimCommon/BroadcastStatus>

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentManager>
#include <Akonadi/CachePolicy>
#include <Akonadi/ChangeRecorder>
#include <Akonadi/ClearCacheFoldersJob>
#include <Akonadi/CollectionPropertiesDialog>
#include <Akonadi/CollectionStatistics>
#include <Akonadi/ContactSearchJob>
#include <Akonadi/ControlGui>
#include <Akonadi/ETMViewStateSaver>
#include <Akonadi/EntityListView>
#include <Akonadi/EntityMimeTypeFilterModel>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/FavoriteCollectionsModel>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <Akonadi/MessageFlags>
#include <Akonadi/StandardActionManager>
#include <Akonadi/Tag>

#include <KEmailAddress>
#include <KIdentityManagementCore/Identity>
#include <KIdentityManagementCore/IdentityManager>
#include <KMime/Message>
#include <KSieveCore/Util>
#include <KSieveUi/ManageSieveScriptsDialog>
#include <MailTransport/Transport>

#include "kmail_debug.h"

#include <KAcceleratorManager>
#include <KActionMenu>
#include <KMessageBox>
#include <KStandardShortcut>
#include <KWindowSystem>

#include <KConfig>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KNotification>
#include <KRecentFilesMenu>
#include <KSelectAction>
#include <KStringHandler>
#include <KToggleAction>
#include <KXMLGUIFactory>

#include <QAbstractItemView>
#include <QAbstractProxyModel>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QByteArray>
#include <QHBoxLayout>
#include <QKeyCombination>
#include <QLineEdit>
#include <QList>
#include <QMenu>
#include <QProcess>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStatusBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <WebEngineViewer/WebHitTestResult>
#if KMAIL_HAVE_ACTIVITY_SUPPORT
#include "activities/accountactivities.h"
#include "activities/activitiesmanager.h"
#endif

#include <KColorSchemeManager>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>

#include "historyclosedreader/historyclosedreadermanager.h"
#include "historyclosedreader/historyclosedreadermenu.h"
#include "job/removecollectionjob.h"
#include "job/removeduplicatemailjob.h"

#include <MessageViewer/DKIMViewerMenu>
#include <MessageViewer/DKIMWidgetInfo>
#include <MessageViewer/RemoteContentMenu>

#include "historyswitchfolder/collectionswitchertreeviewmanager.h"
#include "plugininterface/kmailplugincheckbeforedeletingmanagerinterface.h"

#if KMAIL_WITH_KUSERFEEDBACK
#include <KUserFeedback/NotificationPopup>
#include <KUserFeedback/Provider>
#endif

using namespace std::chrono_literals;
#include <algorithm>
#include <chrono>
#include <memory>
#include <optional>

using namespace KMime;
using namespace Akonadi;
using namespace MailCommon;
using namespace KMail;

using namespace Qt::Literals::StringLiterals;

namespace
{
/**
 * Returns who the row at @p index is from, or when @p outgoing to, from the
 * headers the list already loaded; nothing for rows that are not messages.
 */
KMail::SenderAvatarStrip::Sender messageSender(const QModelIndex &index, bool outgoing)
{
    const auto item = index.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
    if (!item.hasPayload<std::shared_ptr<KMime::Message>>()) {
        return {};
    }
    const auto message = item.payload<std::shared_ptr<KMime::Message>>();
    const KMime::Message &headers = std::as_const(*message);
    QList<KMime::Types::Mailbox> mailboxes;
    if (outgoing) {
        if (const auto to = headers.to()) {
            mailboxes = to->mailboxes();
        }
    }
    if (mailboxes.isEmpty()) {
        if (const auto from = headers.from()) {
            mailboxes = from->mailboxes();
        }
    }
    if (mailboxes.isEmpty()) {
        return {};
    }
    const KMime::Types::Mailbox &mailbox = mailboxes.constFirst();
    return {mailbox.name(), QString::fromLatin1(mailbox.address())};
}

QString messageListToolBarGroup(KMail::MessageListToolBarLayout::Kind kind);
} // namespace

using KPIM::ProgressManager;
using PimCommon::BroadcastStatus;

static KMMainWidget *myMainWidget = nullptr;

/** The group the inherited folder view keeps its icon size, tooltip, and sorting choices in. */
static KConfigGroup mainFolderViewGroup()
{
    return KConfigGroup(KMKernel::self()->config(), u"MainFolderView"_s);
}

namespace
{
/** Gives the folder header menu access to the inherited folder view's protected sorting setter (#408). */
struct FolderSortingAccess : MailCommon::FolderTreeView {
    using MailCommon::FolderTreeView::setSortingPolicy;
};

static_assert(KMail::FolderHeaderMenu::toolTipsAlways == FolderTreeWidget::DisplayAlways);
static_assert(KMail::FolderHeaderMenu::toolTipsNever == FolderTreeWidget::DisplayNever);
static_assert(KMail::FolderHeaderMenu::sortByCurrentColumn == FolderTreeWidget::SortByCurrentColumn);
static_assert(KMail::FolderHeaderMenu::sortManually == FolderTreeWidget::SortByDragAndDropKey);
} // namespace
//-----------------------------------------------------------------------------
KMMainWidget::KMMainWidget(QWidget *parent, KXMLGUIClient *aGUIClient, KActionCollection *actionCollection, const KSharedConfig::Ptr &config)
    : QWidget(parent)
    , mToolbarActionSeparator(new QAction(this))
    , mSievePasswordProvider(new KMSieveImapPasswordProvider(this))
    , mLaunchExternalComponent(new KMLaunchExternalComponent(this, this))
    , mManageShowCollectionProperties(new ManageShowCollectionProperties(this, this))
    , mCollectionSwitcherTreeViewManager(new CollectionSwitcherTreeViewManager(this))
{
    // must be the first line of the constructor:
    mActionCollection = actionCollection;
    mTopLayout = new QVBoxLayout(this);
    mTopLayout->setContentsMargins({});
    QString newFeaturesMD5;
    const KAboutData aboutData = KAboutData::fromAppStreamId(u"org.kde.kmail2"_s);
    mReleasesInfo = aboutData.releases();
    if (!mReleasesInfo.isEmpty()) {
        newFeaturesMD5 = mReleasesInfo.constFirst().untranslatedDescription();
    }
    if (!newFeaturesMD5.isEmpty()) {
        if (const QString previousNewFeaturesMD5 = KMailSettings::self()->previousNewFeaturesMD5(); !previousNewFeaturesMD5.isEmpty()) {
            if (previousNewFeaturesMD5 != newFeaturesMD5) {
                auto whatsNewMessageWidget = new TextAddonsWidgets::WhatsNewMessageNgWidget(i18n("KMail"), this);
                whatsNewMessageWidget->setReleases(mReleasesInfo);
                whatsNewMessageWidget->setObjectName(u"whatsNewMessageWidget"_s);
                mTopLayout->addWidget(whatsNewMessageWidget);
                KMailSettings::self()->setPreviousNewFeaturesMD5(newFeaturesMD5);
                KMailSettings::self()->save();
                whatsNewMessageWidget->animatedShow();
            }
        } else {
            KMailSettings::self()->setPreviousNewFeaturesMD5(newFeaturesMD5);
            KMailSettings::self()->save();
        }
    }

    mConfig = config;
    mGUIClient = aGUIClient;
    Akonadi::ControlGui::widgetNeedsAkonadi(this);
    mVacationManager = new KSieveUi::VacationManager(mSievePasswordProvider, this);
    connect(mVacationManager,
            &KSieveUi::VacationManager::updateVacationScriptStatus,
            this,
            qOverload<bool, const QString &>(&KMMainWidget::updateVacationScriptStatus));

#if KMAIL_WITH_KUSERFEEDBACK
    auto userFeedBackNotificationPopup = new KUserFeedback::NotificationPopup(this);
    userFeedBackNotificationPopup->setFeedbackProvider(kmkernel->userFeedbackProvider());
#endif

    mToolbarActionSeparator->setSeparator(true);

    KMailPluginInterface::self()->setActionCollection(mActionCollection);
    KMailPluginInterface::self()->initializePlugins();
    KMailPluginInterface::self()->setMainWidget(this);
    mPluginCheckBeforeDeletingManagerInterface = new KMailPluginCheckBeforeDeletingManagerInterface(this);
    mPluginCheckBeforeDeletingManagerInterface->setParentWidget(this);
    mPluginCheckBeforeDeletingManagerInterface->setActionCollection(mActionCollection);
    mPluginCheckBeforeDeletingManagerInterface->initializePlugins();

    myMainWidget = this;

    readPreConfig();
    createWidgets();
    setupActions();

    readConfig();

    if (!kmkernel->isOffline()) { // kmail is set to online mode, make sure the agents are also online
        kmkernel->setAccountStatus(true);
    }

    QTimer::singleShot(0, this, &KMMainWidget::slotShowStartupFolder);

    connect(kmkernel, &KMKernel::startCheckMail, this, &KMMainWidget::slotStartCheckMail);

    connect(kmkernel, &KMKernel::endCheckMail, this, &KMMainWidget::slotEndCheckMail);

    connect(kmkernel, &KMKernel::configChanged, this, &KMMainWidget::slotConfigChanged);

    connect(kmkernel, &KMKernel::onlineStatusChanged, this, &KMMainWidget::slotUpdateOnlineStatus);

    connect(mTagActionManager, &KMail::TagActionManager::tagActionTriggered, this, &KMMainWidget::slotUpdateMessageTagList);

    connect(mTagActionManager, &KMail::TagActionManager::tagMoreActionClicked, this, &KMMainWidget::slotSelectMoreMessageTagList);

    kmkernel->toggleSystemTray();
    connect(HistoryClosedReaderManager::self(), &HistoryClosedReaderManager::historyClosedReaderChanged, this, &KMMainWidget::slotHistoryClosedReaderChanged);
    slotHistoryClosedReaderChanged();

    {
        // make sure the pages are registered only once, since there can be multiple instances of KMMainWidget
        static bool pagesRegistered = false;

        if (!pagesRegistered) {
            Akonadi::CollectionPropertiesDialog::registerPage(new PimCommon::CollectionAclPageFactory);
            Akonadi::CollectionPropertiesDialog::registerPage(new MailCommon::CollectionGeneralPageFactory);
            Akonadi::CollectionPropertiesDialog::registerPage(new CollectionMaintenancePageFactory);
            Akonadi::CollectionPropertiesDialog::registerPage(new CollectionQuotaPageFactory);
            Akonadi::CollectionPropertiesDialog::registerPage(new CollectionTemplatesPageFactory);
            Akonadi::CollectionPropertiesDialog::registerPage(new MailCommon::CollectionExpiryPageFactory);
            Akonadi::CollectionPropertiesDialog::registerPage(new CollectionViewPageFactory);
            Akonadi::CollectionPropertiesDialog::registerPage(new CollectionMailingListPageFactory);
            Akonadi::CollectionPropertiesDialog::registerPage(new CollectionShortcutPageFactory);

            pagesRegistered = true;
        }
    }

    auto mainWin = qobject_cast<KMainWindow *>(window());
    mCurrentStatusBar = mainWin ? mainWin->statusBar() : nullptr;
    mVacationScriptIndicator = new KMail::VacationScriptIndicatorWidget(mCurrentStatusBar);
    mVacationScriptIndicator->hide();

    mZoomLabelIndicator = new ZoomLabelWidget(mCurrentStatusBar);
    if (mMsgView) {
        connect(mZoomLabelIndicator, &ZoomLabelWidget::changeZoom, mMsgView, &KMReaderWin::zoomChangeRequested);
        setZoomChanged(mMsgView->viewer()->webViewZoomFactor());
    }
    connect(mVacationScriptIndicator, &KMail::VacationScriptIndicatorWidget::clicked, this, &KMMainWidget::slotEditVacation);
    if (KSieveCore::Util::checkOutOfOfficeOnStartup()) {
        QTimer::singleShot(0, this, &KMMainWidget::slotCheckVacation);
    }

    connect(mFolderTreeWidget->folderTreeView()->model(), &QAbstractItemModel::modelReset, this, &KMMainWidget::restoreCollectionFolderViewConfig);
    restoreCollectionFolderViewConfig();

    if (kmkernel->firstStart()) {
        const QStringList listOfMailerFound = MailCommon::Util::foundMailer();
        if (!listOfMailerFound.isEmpty()) {
            const int answer = KMessageBox::questionTwoActionsList(this,
                                                                   i18n("Another mailer was found on system. Do you want to import data from it?"),
                                                                   listOfMailerFound,
                                                                   QString(),
                                                                   KGuiItem(i18nc("@action:button", "Import"), u"document-import"_s),
                                                                   KGuiItem(i18nc("@action:button", "Do Not Import"), u"dialog-cancel"_s));
            if (answer == KMessageBox::ButtonCode::PrimaryAction) {
                const QString path = TextAddonsWidgets::ExecutableUtils::findExecutable(u"akonadiimportwizard"_s);
                if (path.isEmpty() || !QProcess::startDetached(path, QStringList())) {
                    KMessageBox::error(this,
                                       i18n("Could not start the import wizard. "
                                            "Please check your installation."),
                                       i18n("Unable to start import wizard"));
                }
            } else {
                mLaunchExternalComponent->slotAccountWizard();
            }
        } else {
            mLaunchExternalComponent->slotAccountWizard();
        }
        // The Accounts window then shows what is set up and adds calendars, contacts, and feeds beside mail.
        QTimer::singleShot(0, this, [this]() {
            if (auto action = window()->findChild<QAction *>(QLatin1StringView(KMail::MainToolBarActions::accountsActionName))) {
                action->trigger();
            }
        });
    }

    mCheckMailTimer.setInterval(3s);
    mCheckMailTimer.setSingleShot(true);
    connect(&mCheckMailTimer, &QTimer::timeout, this, &KMMainWidget::slotUpdateActionsAfterMailChecking);

    setupUnifiedMailboxChecker();
    mCollectionSwitcherTreeViewManager->setParentWidget(this);
    connect(mCollectionSwitcherTreeViewManager, &CollectionSwitcherTreeViewManager::switchToFolder, this, &KMMainWidget::slotHistorySwitchFolder);

    // must be the last line of the constructor:
    mStartupDone = true;
}

QWidget *KMMainWidget::dkimWidgetInfo() const
{
    if (mMsgView) {
        return mMsgView->viewer()->dkimWidgetInfo();
    }
    return nullptr;
}

void KMMainWidget::restoreCollectionFolderViewConfig()
{
    if (!myMainWidget) // We are in the destructor
        return;

    auto saver = new ETMViewStateSaver;
    saver->setView(mFolderTreeWidget->folderTreeView());
    const KConfigGroup cfg(KMKernel::self()->config(), u"CollectionFolderView"_s);
    mFolderTreeWidget->restoreHeaderState(cfg.readEntry("HeaderState", QByteArray()));
    mFolderAccordion->refresh();
    saver->restoreState(cfg);
    // Restore startup folder

    Akonadi::Collection::Id id = -1;
    if (mCurrentCollection.isValid()) {
        id = mCurrentCollection.id();
    }

    if (id == -1) {
        if (KMailSettings::self()->startSpecificFolderAtStartup()) {
            if (const Akonadi::Collection::Id startupFolder = KMailSettings::self()->startupFolder(); startupFolder > 0) {
                saver->restoreCurrentItem(u"c%1"_s.arg(startupFolder));
            }
        }
    } else {
        saver->restoreCurrentItem(u"c%1"_s.arg(id));
    }
}

//-----------------------------------------------------------------------------
// The kernel may have already been deleted when this method is called,
// perform all cleanup that requires the kernel in destruct()
KMMainWidget::~KMMainWidget()
{
    myMainWidget = nullptr;
    qDeleteAll(mFilterCommands);
    destruct();
}

//-----------------------------------------------------------------------------
// This method performs all cleanup that requires the kernel to exist.
void KMMainWidget::destruct()
{
    if (mDestructCalled) {
        return;
    }
    mDestructCalled = true;

    if (mSearchWinDlg) {
        mSearchWinDlg->close();
    }
    disconnect(mFolderTreeWidget->folderTreeView()->selectionModel(), &QItemSelectionModel::selectionChanged, this, &KMMainWidget::updateFolderMenu);
    writeConfig(false); /* don't force kmkernel sync when close BUG: 289287 */
    writeFolderConfig();
    deleteWidgets();
    clearCurrentFolder();
    delete mMoveOrCopyToDialog;
    delete mSelectFromAllFoldersDialog;
    delete mSievePasswordProvider;

    // clang-format off
    disconnect(kmkernel->folderCollectionMonitor(), SIGNAL(itemAdded(Akonadi::Item,Akonadi::Collection)), this, nullptr);
    disconnect(kmkernel->folderCollectionMonitor(), SIGNAL(itemMoved(Akonadi::Item,Akonadi::Collection,Akonadi::Collection)), this, nullptr);
    disconnect(kmkernel->folderCollectionMonitor(), SIGNAL(collectionChanged(Akonadi::Collection,QSet<QByteArray>)), this, nullptr);
    disconnect(kmkernel->folderCollectionMonitor(), SIGNAL(collectionStatisticsChanged(Akonadi::Collection::Id,Akonadi::CollectionStatistics)), this, nullptr);
    // clang-format on
    disconnect(kmkernel->folderCollectionMonitor(), SIGNAL(itemRemoved(Akonadi::Item)), this, nullptr);
}

void KMMainWidget::clearCurrentFolder()
{
    mCurrentFolderSettings.clear();
    mCurrentCollection = Akonadi::Collection();
}

void KMMainWidget::slotStartCheckMail()
{
    if (mCheckMailTimer.isActive()) {
        mCheckMailTimer.stop();
    }
}

void KMMainWidget::slotEndCheckMail()
{
    if (!mCheckMailTimer.isActive()) {
        mCheckMailTimer.start();
    }
}

void KMMainWidget::slotUpdateActionsAfterMailChecking()
{
    const bool sendOnAll = KMailSettings::self()->sendOnCheck() == KMailSettings::EnumSendOnCheck::SendOnAllChecks;
    const bool sendOnManual = KMailSettings::self()->sendOnCheck() == KMailSettings::EnumSendOnCheck::SendOnManualChecks;
    if (!kmkernel->isOffline() && (sendOnAll || sendOnManual)) {
        slotSendQueued();
    }
    // update folder menus in case some mail got filtered to trash/current folder
    // and we can enable "empty trash/move all to trash" action etc.
    updateFolderMenu();
}

void KMMainWidget::setCurrentCollection(const Akonadi::Collection &col)
{
    mCurrentCollection = col;
    if (mCurrentFolderSettings) {
        mCurrentFolderSettings->setCollection(col);
    }
}

void KMMainWidget::slotCollectionFetched(int collectionId)
{
    // Called when a collection is fetched for the first time by the ETM.
    // This is the right time to update the caption (which still says "Loading…")
    // and to update the actions that depend on the number of mails in the folder.
    if (collectionId == mCurrentCollection.id()) {
        setCurrentCollection(CommonKernel->collectionFromId(mCurrentCollection.id()));
        updateMessageActions();
        updateFolderMenu();
    }
    // We call this for any collection, it could be one of our parents…
    if (mCurrentCollection.isValid()) {
        Q_EMIT captionChangeRequest(fullCollectionPath());
    }
}

QString KMMainWidget::fullCollectionPath() const
{
    if (mCurrentCollection.isValid()) {
        return MailCommon::Util::fullCollectionPath(mCurrentCollection);
    }
    return {};
}

// Connected to the currentChanged signals from the folderTreeView and favorites view.
void KMMainWidget::slotFolderChanged(const Akonadi::Collection &collection)
{
    if (mCurrentCollection == collection) {
        return;
    }
    mCollectionSwitcherTreeViewManager->addHistory(collection, MailCommon::Util::fullCollectionPath(collection));
    slotHistorySwitchFolder(collection);
}

void KMMainWidget::slotHistorySwitchFolder(const Akonadi::Collection &collection)
{
    if (mCurrentCollection == collection) {
        return;
    }
    // The pane resets the search and filters for the new folder; that is not a tab to remember for this one.
    if (mFilterTabMemory) {
        mFilterTabMemory->leaveFolder();
    }
    if (mFolderTreeWidget) {
        mFolderTreeWidget->selectCollectionFolder(collection, false); // Don't expand treewidget
    }
    // Store previous collection
    if (mGoToFirstUnreadMessageInSelectedFolder) {
        // the default action has been overridden from outside
        mPreSelectionMode = MessageListView::PreSelection::FirstUnreadCentered;
    } else {
        // use the default action
        switch (KMailSettings::self()->actionEnterFolder()) {
        case KMailSettings::EnumActionEnterFolder::SelectFirstUnread:
            mPreSelectionMode = MessageListView::PreSelection::FirstUnreadCentered;
            break;
        case KMailSettings::EnumActionEnterFolder::SelectLastSelected:
            mPreSelectionMode = MessageListView::PreSelection::LastSelected;
            break;
        case KMailSettings::EnumActionEnterFolder::SelectNewest:
            mPreSelectionMode = MessageListView::PreSelection::NewestCentered;
            break;
        case KMailSettings::EnumActionEnterFolder::SelectOldest:
            mPreSelectionMode = MessageListView::PreSelection::OldestCentered;
            break;
        default:
            mPreSelectionMode = MessageListView::PreSelection::None;
            break;
        }
    }

    mGoToFirstUnreadMessageInSelectedFolder = false;
    KCursorSaver saver(Qt::WaitCursor);

    if (mMsgView) {
        mMsgView->clear(true);
    }
    const bool newFolder = mCurrentCollection != collection;

    // Delete any pending timer, if needed it will be recreated below
    delete mShowBusySplashTimer;
    mShowBusySplashTimer = nullptr;
    if (newFolder && mCurrentCollection.isValid()) {
        // We're changing folder: write configuration for the old one
        writeFolderConfig();
    }

    mCurrentFolderSettings = FolderSettings::forCollection(collection);
    mCurrentCollection = collection;

    readFolderConfig();
    if (mMsgView) {
        assignLoadExternalReference();
    }

    mMessageList->widget()->show();

    // The message pane uses the selection model of the folder view to load the correct aggregation model and theme
    //  settings. At this point the selection model hasn't been updated yet to the user's new choice, so it would load
    //  the old folder settings instead.
    QTimer::singleShot(0, this, &KMMainWidget::slotShowSelectedFolderInPane);
    if (collection.cachePolicy().syncOnDemand()) {
        AgentManager::self()->synchronizeCollection(collection, false);
    }
    mMsgActions->setCurrentMessage(Akonadi::Item());
    Q_EMIT captionChangeRequest(MailCommon::Util::fullCollectionPath(collection));
}

void KMMainWidget::slotShowSelectedFolderInPane()
{
    if (mCurrentCollection.isValid()) {
        if (const QModelIndex idx = Akonadi::EntityTreeModel::modelIndexForCollection(KMKernel::self()->entityTreeModel(), mCurrentCollection); idx.isValid()) {
            // The pane resets the search and filters, also for the same folder; not a choice to remember.
            if (mFilterTabMemory) {
                mFilterTabMemory->leaveFolder();
            }
            mMessageList->setCurrentFolder(mCurrentCollection, idx, mPreSelectionMode);
            restoreFilterTab();
        }
    }
    updateMessageActions();
    updateFolderMenu();
}

//-----------------------------------------------------------------------------
void KMMainWidget::readPreConfig()
{
    mLongFolderList = KMailSettings::self()->folderList() == KMailSettings::EnumFolderList::longlist;
    mReaderWindowActive = KMailSettings::self()->readerWindowMode() != KMailSettings::EnumReaderWindowMode::hide;
    mReaderWindowBelow = KMailSettings::self()->readerWindowMode() == KMailSettings::EnumReaderWindowMode::below;

    mHtmlGlobalSetting = MessageViewer::MessageViewerSettings::self()->htmlMail();
    mHtmlLoadExtGlobalSetting = MessageViewer::MessageViewerSettings::self()->htmlLoadExternal();

    mEnableFavoriteFolderView =
        (KMKernel::self()->mailCommonSettings()->favoriteCollectionViewMode() != MailCommon::MailCommonSettings::EnumFavoriteCollectionViewMode::HiddenMode);
    mEnableFolderQuickSearch = KMailSettings::self()->enableFolderQuickSearch();
}

void KMMainWidget::updateDisplayFormatMessage()
{
    readFolderConfig();
    updateHtmlMenuEntry();
    if (mMsgView) {
        mMsgView->setDisplayFormatMessageOverwrite(mFolderDisplayFormatPreference);
        mMsgView->update(true);
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::readFolderConfig()
{
    if (!mCurrentCollection.isValid()) {
        return;
    }
    KSharedConfig::Ptr config = KMKernel::self()->config();
    KConfigGroup group(config, MailCommon::FolderSettings::configGroupName(mCurrentCollection));
    if (group.hasKey("htmlMailOverride")) {
        const bool useHtml = group.readEntry("htmlMailOverride", false);
        mFolderDisplayFormatPreference = useHtml ? MessageViewer::Viewer::Html : MessageViewer::Viewer::Text;
        group.deleteEntry("htmlMailOverride");
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
        group.syncNow();
#else
        group.sync();
#endif
    } else {
        mFolderDisplayFormatPreference = static_cast<MessageViewer::Viewer::DisplayFormatMessage>(
            group.readEntry("displayFormatOverride", static_cast<int>(MessageViewer::Viewer::UseGlobalSetting)));
    }
    mFolderHtmlLoadExtPreference = group.readEntry("htmlLoadExternalOverride", false);
}

//-----------------------------------------------------------------------------
void KMMainWidget::writeFolderConfig()
{
    if (mCurrentFolderSettings) {
        mCurrentFolderSettings->setFolderHtmlLoadExtPreference(mFolderHtmlLoadExtPreference);
        mCurrentFolderSettings->setFormatMessage(mFolderDisplayFormatPreference);
        mCurrentFolderSettings->writeConfig();
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::layoutSplitters()
{
    // This function can only be called when the old splitters are already deleted
    Q_ASSERT(!mSplitter1);
    Q_ASSERT(!mSplitter2);

    // For some reason, this is necessary here so that the copy action still
    // works after changing the folder layout.
    if (mMsgView) {
        disconnect(mMsgView->copyAction(), &QAction::triggered, mMsgView, &KMReaderWin::slotCopySelectedText);
    }

    // If long folder list is enabled, the splitters are:
    // Splitter 1: FolderView vs (HeaderAndSearch vs MessageViewer)
    // Splitter 2: HeaderAndSearch vs MessageViewer
    //
    // If long folder list is disabled, the splitters are:
    // Splitter 1: (FolderView vs HeaderAndSearch) vs MessageViewer
    // Splitter 2: FolderView vs HeaderAndSearch

    // The folder view is both the folder tree and the favorite folder view, if
    // enabled

    const bool readerWindowAtSide = !mReaderWindowBelow && mReaderWindowActive;
    const bool readerWindowBelow = mReaderWindowBelow && mReaderWindowActive;

    mSplitter1 = new QSplitter(this);
    mSplitter2 = new QSplitter(mSplitter1);

    QWidget *folderTreeWidget = mFolderTreeWidget;
    if (mFavoriteCollectionsView) {
        mFolderViewSplitter = new QSplitter(Qt::Vertical);
        mFolderViewSplitter->setChildrenCollapsible(false);
        mFolderViewSplitter->addWidget(mFavoriteCollectionsView);
        mFolderViewSplitter->addWidget(mFolderTreeWidget);
        folderTreeWidget = mFolderViewSplitter;
    }

    if (mLongFolderList) {
        // add folder tree
        mSplitter1->setOrientation(Qt::Horizontal);
        mSplitter1->addWidget(folderTreeWidget);

        // and the rest to the right
        mSplitter1->addWidget(mSplitter2);

        // add the message list to the right or below
        if (readerWindowAtSide) {
            mSplitter2->setOrientation(Qt::Horizontal);
        } else {
            mSplitter2->setOrientation(Qt::Vertical);
        }
        mSplitter2->addWidget(mMessageListColumn);

        // add the preview window, if there is one
        if (mMsgView) {
            mSplitter2->addWidget(mMsgView);
        }
    } else { // short folder list
        if (mReaderWindowBelow) {
            mSplitter1->setOrientation(Qt::Vertical);
            mSplitter2->setOrientation(Qt::Horizontal);
        } else { // at side or none
            mSplitter1->setOrientation(Qt::Horizontal);
            mSplitter2->setOrientation(Qt::Vertical);
        }

        mSplitter1->addWidget(mSplitter2);

        // add folder tree
        mSplitter2->addWidget(folderTreeWidget);
        // add message list to splitter 2
        mSplitter2->addWidget(mMessageListColumn);

        // add the preview window, if there is one
        if (mMsgView) {
            mSplitter1->addWidget(mMsgView);
        }
    }

    //
    // Set splitter properties
    //
    mSplitter1->setObjectName(QLatin1StringView("splitter1"));
    mSplitter1->setChildrenCollapsible(false);
    mSplitter2->setObjectName(QLatin1StringView("splitter2"));
    mSplitter2->setChildrenCollapsible(false);

    //
    // Set the stretch factors
    //
    mSplitter1->setStretchFactor(0, 0);
    mSplitter2->setStretchFactor(0, 0);
    mSplitter1->setStretchFactor(1, 1);
    mSplitter2->setStretchFactor(1, 1);

    if (mFavoriteCollectionsView) {
        mFolderViewSplitter->setStretchFactor(0, 0);
        mFolderViewSplitter->setStretchFactor(1, 1);
    }

    // Because the reader windows's width increases a tiny bit after each
    // restart in short folder list mode with message window at side, disable
    // the stretching as a workaround here
    if (readerWindowAtSide && !mLongFolderList) {
        mSplitter1->setStretchFactor(0, 1);
        mSplitter1->setStretchFactor(1, 0);
    }

    //
    // Set the sizes of the splitters to the values stored in the config
    //
    QList<int> splitter1Sizes;
    QList<int> splitter2Sizes;

    const int folderViewWidth = KMailSettings::self()->folderViewWidth();
    const int ftHeight = KMailSettings::self()->folderTreeHeight();
    int headerHeight = KMailSettings::self()->searchAndHeaderHeight();
    int messageViewerWidth = KMailSettings::self()->readerWindowWidth();
    int headerWidth = KMailSettings::self()->searchAndHeaderWidth();

    // If the reader window at the side was never stored, the stored message list width belongs to another
    // layout; if it was squeezed to almost nothing by such a width, it is unusable: start over with the defaults
    if (readerWindowAtSide && (KMailSettings::self()->readerWindowWidthItem()->isDefault() || messageViewerWidth < 200)) {
        KMailSettings::self()->searchAndHeaderWidthItem()->setDefault();
        KMailSettings::self()->readerWindowWidthItem()->setDefault();
        messageViewerWidth = KMailSettings::self()->readerWindowWidth();
        headerWidth = KMailSettings::self()->searchAndHeaderWidth();
    }
    int messageViewerHeight = KMailSettings::self()->readerWindowHeight();

    int ffvHeight = mFolderViewSplitter ? KMKernel::self()->mailCommonSettings()->favoriteCollectionViewHeight() : 0;

    // If the message viewer was hidden before, make sure it is not zero height
    if (messageViewerHeight < 10 && readerWindowBelow) {
        headerHeight /= 2;
        messageViewerHeight = headerHeight;
    }

    if (mLongFolderList) {
        if (!readerWindowAtSide) {
            splitter1Sizes << folderViewWidth << headerWidth;
            splitter2Sizes << headerHeight << messageViewerHeight;
        } else {
            splitter1Sizes << folderViewWidth << (headerWidth + messageViewerWidth);
            splitter2Sizes << headerWidth << messageViewerWidth;
        }
    } else {
        if (!readerWindowAtSide) {
            splitter1Sizes << headerHeight << messageViewerHeight;
            splitter2Sizes << folderViewWidth << headerWidth;
        } else {
            splitter1Sizes << headerWidth << messageViewerWidth;
            splitter2Sizes << ftHeight + ffvHeight << messageViewerHeight;
        }
    }

    mSplitter1->setSizes(splitter1Sizes);
    mSplitter2->setSizes(splitter2Sizes);

    if (mFolderViewSplitter) {
        QList<int> splitterSizes;
        splitterSizes << ffvHeight << ftHeight;
        mFolderViewSplitter->setSizes(splitterSizes);
    }

    //
    // Now add the splitters to the main layout
    //
    // One column at a time names the columns above them (#562); it stays above relaid splitters.
    if (mColumnNavigator) {
        QWidget *pathBar = mColumnNavigator->pathBar(this);
        if (mTopLayout->indexOf(pathBar) < 0) {
            mTopLayout->addWidget(pathBar);
        }
    }
    mTopLayout->addWidget(mSplitter1);
    applyFolderListVisibility();

    // Make sure the focus is on the view, and not on the quick search line edit, because otherwise
    // shortcuts like + or j go to the wrong place.
    // This would normally be done in the message list itself, but apparently something resets the focus
    // again, probably all the reparenting we do here.
    mMessageList->focusView();

    // By default hide th unread and size columns on first run.
    if (kmkernel->firstStart()) {
        mFolderTreeWidget->folderTreeView()->hideColumn(1);
        mFolderTreeWidget->folderTreeView()->hideColumn(3);
        mFolderTreeWidget->folderTreeView()->header()->resizeSection(0, static_cast<int>(folderViewWidth * 0.8));
    }

    // Make the copy action work, see disconnect comment above
    if (mMsgView) {
        connect(mMsgView->copyAction(), &QAction::triggered, mMsgView, &KMReaderWin::slotCopySelectedText);
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::refreshFavoriteFoldersViewProperties()
{
    if (mFavoriteCollectionsView) {
        if (KMKernel::self()->mailCommonSettings()->favoriteCollectionViewMode() == MailCommon::MailCommonSettings::EnumFavoriteCollectionViewMode::IconMode) {
            mFavoriteCollectionsView->changeViewMode(QListView::IconMode);
        } else if (KMKernel::self()->mailCommonSettings()->favoriteCollectionViewMode()
                   == MailCommon::MailCommonSettings::EnumFavoriteCollectionViewMode::ListMode) {
            mFavoriteCollectionsView->changeViewMode(QListView::ListMode);
        } else {
            Q_ASSERT(false); // we should never get here in hidden mode
        }
        mFavoriteCollectionsView->setDropActionMenuEnabled(kmkernel->showPopupAfterDnD());
        mFolderTreeWidget->folderTreeView()->setEnableDragDrop(KMailSettings::self()->enableFolderDnD());
        mFavoriteCollectionsView->setWordWrap(true);
        mFavoriteCollectionsView->updateMode();
    }
}

//-----------------------------------------------------------------------------
namespace
{
/** The message list Settings and View > Message List chose (#401); Classic until the Opus MC list passes slice 5. */
KMail::MessageListKind savedMessageListKind()
{
    return KMailSettings::self()->messageListKind() == KMailSettings::EnumMessageListKind::OpusMC ? KMail::MessageListKind::OpusMC
                                                                                                  : KMail::MessageListKind::Classic;
}
}

void KMMainWidget::readConfig()
{
    const bool oldLongFolderList = mLongFolderList;
    const bool oldReaderWindowActive = mReaderWindowActive;
    const bool oldReaderWindowBelow = mReaderWindowBelow;
    const bool oldFavoriteFolderView = mEnableFavoriteFolderView;
    const bool oldFolderQuickSearch = mEnableFolderQuickSearch;

    // on startup, the layout is always new and we need to relayout the widgets
    bool layoutChanged = !mStartupDone;

    if (mStartupDone) {
        readPreConfig();

        layoutChanged = (oldLongFolderList != mLongFolderList) || (oldReaderWindowActive != mReaderWindowActive) || (oldReaderWindowBelow != mReaderWindowBelow)
            || (oldFavoriteFolderView != mEnableFavoriteFolderView);

        if (layoutChanged) {
            // A message list chosen in the same Apply keeps what a switch keeps (#401).
            std::optional<KMail::MessageListState> carried;
            // Also while the last switch's state is still being put back, which the old list's going would drop.
            if (mMessageList && (savedMessageListKind() != mMessageListKind || mCarriedListState)) {
                carried = captureMessageListState();
                mMessageList->saveCurrentSelection();
                releaseSearchRow();
            }
            // The plugin interfaces keep pointers to actions owned by the widgets recreated below
            // (the reader window provides "toggle_mimeparttree" for instance). Unplug them from the
            // GUI while they are still valid, then rebuild them around the new widgets.
            clearPluginActions();
            deleteWidgets();
            createWidgets(!carried);
            KMailPluginInterface::self()->setParentWidget(this);
            KMailPluginInterface::self()->createPluginInterface();
            restoreCollectionFolderViewConfig();
            if (carried) {
                restoreMessageListState(*carried);
            } else {
                slotShowSelectedFolderInPane();
            }
            Q_EMIT recreateGui();
        } else if (oldFolderQuickSearch != mEnableFolderQuickSearch) {
            if (mEnableFolderQuickSearch) {
                mFolderTreeWidget->filterFolderLineEdit()->show();
            } else {
                mFolderTreeWidget->filterFolderLineEdit()->hide();
            }
        }
        // The message list chosen in Settings (#401); a new layout above has already made it.
        if (!layoutChanged && savedMessageListKind() != mMessageListKind) {
            setMessageListKind(savedMessageListKind());
        }
    }

    {
        // Read the config of the folder views and the header
        if (mMsgView) {
            mMsgView->readConfig();
        }
        mMessageList->reloadGlobalConfiguration();
        applyMessageListSpacing();
        applyMessageListStripes();
        applySenderAvatars();
        markMessageLists();
        mFolderTreeWidget->readConfig();
        applyFolderIconSize();
        mFolderAccordion->refresh();
        if (mFavoriteCollectionsView) {
            mFavoriteCollectionsView->readConfig();
        }
        refreshFavoriteFoldersViewProperties();
    }

    {
        // area for config group "General"
        if (!mStartupDone) {
            // check mail on startup
            // do it after building the kmmainwin, so that the progressdialog is available
            QTimer::singleShot(0, this, &KMMainWidget::slotCheckMailOnStartup);
        }
    }

    if (layoutChanged) {
        layoutSplitters();
    }

    if (auto action = actionCollection()->action(u"view_show_message_preview"_s)) {
        const QSignalBlocker blocker(action);
        action->setChecked(mReaderWindowActive);
    }

    updateMessageMenu();
    updateFileMenu();
    kmkernel->toggleSystemTray();
    mAccountActionMenu->setAccountsOrder(KMKernel::self()->mailCommonSettings()->order());

    disconnect(Akonadi::AgentManager::self(), &AgentManager::instanceAdded, this, &KMMainWidget::updateFileMenu);
    disconnect(Akonadi::AgentManager::self(), &AgentManager::instanceRemoved, this, &KMMainWidget::updateFileMenu);
    connect(Akonadi::AgentManager::self(), &AgentManager::instanceAdded, this, &KMMainWidget::updateFileMenu);
    connect(Akonadi::AgentManager::self(), &AgentManager::instanceRemoved, this, &KMMainWidget::updateFileMenu);
}

//-----------------------------------------------------------------------------
void KMMainWidget::writeConfig(bool force)
{
    // Don't save the sizes of all the widgets when we were never shown.
    // This can happen in Kontact, where the KMail plugin is automatically
    // loaded, but not necessarily shown.
    // This prevents invalid sizes from being saved
    if (mWasEverShown) {
        // One column at a time hides the others, so the sizes from before it was on stay (#562).
        const bool sizesShown = !mColumnNavigator || !mColumnNavigator->showsOneColumn();
        // The height of the header widget can be 0, this happens when the user
        // did not switch to the header widget onced and the "Welcome to KMail"
        // HTML widget was shown the whole time
        int headersHeight = mMessageList->widget()->height();
        if (headersHeight == 0) {
            headersHeight = height() / 2;
        }

        if (sizesShown) {
            KMailSettings::self()->setSearchAndHeaderHeight(headersHeight);
        }
        // With a long folder list and the reader window below or hidden, the message list takes all
        // the remaining width, so its width isn't meaningful (and would squeeze a reader window at the side)
        if (sizesShown && (!mLongFolderList || (mReaderWindowActive && !mReaderWindowBelow))) {
            KMailSettings::self()->setSearchAndHeaderWidth(mMessageList->widget()->width());
        }
        // A hidden folder list has no size; keep the sizes it had when shown.
        const bool folderListShown = KMailSettings::self()->showFolderList();
        if (!folderListShown || !sizesShown) {
        } else if (mFavoriteCollectionsView) {
            KMKernel::self()->mailCommonSettings()->setFavoriteCollectionViewHeight(mFavoriteCollectionsView->height());
            KMailSettings::self()->setFolderTreeHeight(mFolderTreeWidget->height());
            if (!mLongFolderList) {
                KMailSettings::self()->setFolderViewHeight(mFolderViewSplitter->height());
            }
        } else if (!mLongFolderList && mFolderTreeWidget) {
            KMailSettings::self()->setFolderTreeHeight(mFolderTreeWidget->height());
        }
        if (mFolderTreeWidget) {
            if (folderListShown && sizesShown) {
                KMailSettings::self()->setFolderViewWidth(mFolderTreeWidget->width());
            }
            KSharedConfig::Ptr config = KMKernel::self()->config();
            KConfigGroup group(config, u"CollectionFolderView"_s);

            ETMViewStateSaver saver;
            saver.setView(mFolderTreeWidget->folderTreeView());
            saver.saveState(group);

            group.writeEntry("HeaderState", mFolderTreeWidget->folderTreeView()->header()->saveState());
            // Work around from startup folder
            group.deleteEntry("Selection");
#if 0
            if (!KMailSettings::self()->startSpecificFolderAtStartup()) {
                group.deleteEntry("Current");
            }
#endif
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
            group.syncNow();
#else
            group.sync();
#endif
        }

        if (mMsgView) {
            if (!mReaderWindowBelow && sizesShown) {
                KMailSettings::self()->setReaderWindowWidth(mMsgView->width());
            }
            mMsgView->viewer()->writeConfig(force);
            if (sizesShown) {
                KMailSettings::self()->setReaderWindowHeight(mMsgView->height());
            }
        }
    }
}

void KMMainWidget::writeReaderConfig()
{
    if (mWasEverShown) {
        if (mMsgView) {
            mMsgView->viewer()->writeConfig();
        }
    }
}

KMReaderWin *KMMainWidget::messageView() const
{
    return mMsgView;
}

KMail::MessageListView *KMMainWidget::messageList() const
{
    return mMessageList;
}

CollectionPane *KMMainWidget::messageListPane() const
{
    return mMessagePane;
}

KMail::MessageListKind KMMainWidget::messageListKind() const
{
    return mMessageListKind;
}

void KMMainWidget::createMessageList(bool restoreSession)
{
    mMessageListKind = savedMessageListKind();
    if (mMessageListKind == KMail::MessageListKind::Classic) {
        mMessagePane = new CollectionPane(restoreSession && !KMailSettings::self()->startSpecificFolderAtStartup(),
                                          KMKernel::self()->entityTreeModel(),
                                          mFolderTreeWidget->folderTreeView()->selectionModel(),
                                          this);
        // The pane's child, so it goes with the pane.
        mMessageList = KMail::createMessageList(KMail::MessageListKind::Classic, {.pane = mMessagePane}, mMessagePane);
    } else {
        // No pane: it would load every folder the folder list selects a second time.
        mMessagePane = nullptr;
        // As the Classic list's storage (CollectionPane::createStorageModel()): snoozed messages stay hidden until
        // they wake, except in the Snoozed folder, and leave their threads before threading.
        mMessageList = KMail::createMessageList(KMail::MessageListKind::OpusMC,
                                                {.entityTreeModel = KMKernel::self()->entityTreeModel(),
                                                 .config = mConfig,
                                                 .parentWidget = this,
                                                 .itemFilter = new SnoozeFilterProxyModel,
                                                 .itemFilterForFolder =
                                                     [](QAbstractProxyModel *filter, const Akonadi::Collection &folder) {
                                                         static_cast<SnoozeFilterProxyModel *>(filter)->setShowSnoozed(folder.resource()
                                                                                                                       == KMail::SnoozeUtil::agentIdentifier());
                                                     }},
                                                this);
    }
}

void KMMainWidget::connectMessageList()
{
    connect(mMessageList, &KMail::MessageListView::messageSelected, this, &KMMainWidget::slotMessageSelected);
    connect(mMessageList, &KMail::MessageListView::selectionChanged, this, &KMMainWidget::startUpdateMessageActionsTimer);
    connect(mMessageList, &KMail::MessageListView::messageCollapsed, this, &KMMainWidget::startUpdateMessageActionsTimer);
    connect(mMessageList, &KMail::MessageListView::messageExpanded, this, &KMMainWidget::startUpdateMessageActionsTimer);
    connect(mMessageList, &KMail::MessageListView::currentFolderChanged, this, &KMMainWidget::refreshMessageListSelection);
    connect(mMessageList, &KMail::MessageListView::messageActivated, this, &KMMainWidget::slotMessageActivated);
    connect(mMessageList, &KMail::MessageListView::messageStatusChangeRequest, this, &KMMainWidget::slotMessageStatusChangeRequest);
    connect(mMessageList, &KMail::MessageListView::statusMessage, this, &KMMainWidget::showMessageActivities);
    connect(mMessageList, &KMail::MessageListView::focusLeft, this, &KMMainWidget::slotSetFocusToViewer);
    // Each Classic tab has its own search row; the status filters follow the current one.
    connect(mMessageList, &KMail::MessageListView::searchRowChanged, this, &KMMainWidget::bindStatusFilters);

    // What only the Classic list's pane has: its tab commands, and the styling of each tab's list (#401). The Opus MC
    // list draws its own rows.
    if (mMessagePane) {
        mMessagePane->setXmlGuiClient(mGUIClient);
        // The pane's own View > Message List, whose entries fillMessageListMenu() shows.
        QAction *paneMenu = mGUIClient->actionCollection()->action(u"view_message_list"_s);
        mPaneMessageListMenu = paneMenu != mMessageListMenu ? qobject_cast<KActionMenu *>(paneMenu) : nullptr;
        // messagelib adds Show Quick Search Bar each time; Show Search Toolbar replaces it, with its Ctrl+H.
        if (QAction *quickSearch = mGUIClient->actionCollection()->action(u"show_quick_search"_s)) {
            mGUIClient->actionCollection()->removeAction(quickSearch);
        }
        // A new tab has its own list, which needs the spacing too.
        connect(mMessagePane, &QTabWidget::currentChanged, this, &KMMainWidget::applyMessageListSpacing);
        // A new tab's list gets the striped rows setting too; messagelib turns stripes on for each new list.
        connect(mMessagePane, &QTabWidget::currentChanged, this, &KMMainWidget::applyMessageListStripes);
        // A new tab's list gets the sender pictures too.
        connect(mMessagePane, &QTabWidget::currentChanged, this, &KMMainWidget::applySenderAvatars);
        // A new tab's list gets the accent selection too.
        connect(mMessagePane, &QTabWidget::currentChanged, this, &KMMainWidget::markMessageLists);
    } else {
        mPaneMessageListMenu = nullptr;
    }
    fillMessageListMenu();
    applyMessageListSpacing();
    applyMessageListStripes();
    applySenderAvatars();
    markMessageLists();
}

void KMMainWidget::setupMessageListChoice()
{
    if (mMessageListMenu) {
        return;
    }
    // View > Message List: the one place in the menus for the choice, also in Settings > Appearance > Message List
    // (#401, #408). It stays across switches, so the menu bar keeps it without rebuilding the GUI.
    mMessageListMenu = new KActionMenu(QIcon(), i18nc("@title:menu", "Message List"), this);
    // messagelib adds an entry for each new Classic tab to its own menu; this one copies them as it opens.
    connect(mMessageListMenu->menu(), &QMenu::aboutToShow, this, &KMMainWidget::fillMessageListMenu);
    auto group = new QActionGroup(this);
    group->setExclusive(true);
    const auto addChoice = [this, group](KMail::MessageListKind kind, const QString &name, const QString &text, const QString &toolTip) {
        auto choice = new KToggleAction(text, this);
        choice->setToolTip(toolTip);
        choice->setActionGroup(group);
        actionCollection()->addAction(name, choice);
        connect(choice, &QAction::triggered, this, [this, kind]() {
            setMessageListKind(kind);
        });
        return choice;
    };
    mOpusMessageListAction = addChoice(KMail::MessageListKind::OpusMC,
                                       u"view_message_list_opus"_s,
                                       i18nc("@option:radio View > Message List", "Opus MC"),
                                       i18nc("@info:tooltip", "Show the Opus MC message list, with one row for each thread and date groups"));
    mClassicMessageListAction = addChoice(KMail::MessageListKind::Classic,
                                          u"view_message_list_classic"_s,
                                          i18nc("@option:radio View > Message List", "Classic"),
                                          i18nc("@info:tooltip", "Show the Classic message list, with its tabs, themes, and aggregations"));
}

void KMMainWidget::fillMessageListMenu()
{
    setupMessageListChoice();
    KActionCollection *collection = mGUIClient->actionCollection();
    QMenu *menu = mMessageListMenu->menu();
    menu->clear();
    menu->addAction(mOpusMessageListAction);
    menu->addAction(mClassicMessageListAction);
    if (mMessagePane && mPaneMessageListMenu) {
        menu->addSeparator();
        // Sorting, Aggregation, and Theme are in the list's header menu and in Settings > Appearance > Message List;
        // View keeps the tab commands (#408).
        const QList<QAction *> entries = mPaneMessageListMenu->menu()->actions();
        for (QAction *entry : entries) {
            if (!entry->menu()) {
                menu->addAction(entry);
            }
        }
    }
    // The pane adds its own menu under this name each time it gets the GUI client; this one takes the name back, so
    // the menu bar keeps one View > Message List whichever list is shown.
    if (collection->action(u"view_message_list"_s) != mMessageListMenu) {
        collection->addAction(u"view_message_list"_s, mMessageListMenu);
    }
    const QSignalBlocker opusBlocker(mOpusMessageListAction);
    const QSignalBlocker classicBlocker(mClassicMessageListAction);
    mOpusMessageListAction->setChecked(mMessageListKind == KMail::MessageListKind::OpusMC);
    mClassicMessageListAction->setChecked(mMessageListKind == KMail::MessageListKind::Classic);
}

void KMMainWidget::setMessageListKind(KMail::MessageListKind kind)
{
    if (KMailSettings::self()->messageListKind() != static_cast<int>(kind)) {
        KMailSettings::self()->setMessageListKind(static_cast<int>(kind));
        KMailSettings::self()->save();
    }
    auto listRow = mMessageListColumn ? mMessageListColumn->findChild<QWidget *>(u"messageListRow"_s) : nullptr;
    auto rowLayout = listRow ? qobject_cast<QBoxLayout *>(listRow->layout()) : nullptr;
    QWidget *oldWidget = mMessageList ? mMessageList->widget() : nullptr;
    if (kind == mMessageListKind || !rowLayout || !oldWidget) {
        fillMessageListMenu();
        return;
    }

    // What the new list carries over: the folder, the selection, the search and filters, and the focus. Composer
    // windows, with any unsaved edits, are not touched.
    const KMail::MessageListState state = captureMessageListState();
    mMessageList->saveCurrentSelection();
    releaseSearchRow();
    KMail::MessageListView *oldList = mMessageList;
    CollectionPane *oldPane = mMessagePane;
    disconnect(oldList, nullptr, this, nullptr);
    if (oldPane) {
        disconnect(oldPane, nullptr, this, nullptr);
    }

    createMessageList(false);
    delete rowLayout->replaceWidget(oldWidget, mMessageList->widget());
    mMessageList->widget()->show();
    if (mAkonadiStandardActionManager) {
        mAkonadiStandardActionManager->setItemSelectionModel(mMessageList->itemSelectionModel());
    }
    // The Classic list goes with its pane; the Opus MC list before its widget.
    if (oldPane) {
        delete oldPane;
    } else {
        delete oldList;
        delete oldWidget;
    }
    connectMessageList();
    bindStatusFilters();
    placeMessageListToolBars();
    updateQuickSearchLineText();
    restoreMessageListState(state);
}

KMail::MessageListState KMMainWidget::captureMessageListState() const
{
    KMail::MessageListState state = KMail::MessageListState::capture(*mMessageList, QApplication::focusWidget());
    if (mStatusFilters) {
        state.statusFilters = mStatusFilters->checkedNames();
    }
    if (mSearchFieldActions) {
        state.searchLocked = mSearchFieldActions->lockSearch()->isChecked();
    }
    // Switching again before the last switch's state is back: that state, with whatever the user did meanwhile.
    if (mCarriedListState && mCarriedChanges && mCarriedListState->folder == state.folder) {
        state = KMail::MessageListState::stillPending(*mCarriedListState, state, *mCarriedChanges);
    }
    return state;
}

void KMMainWidget::releaseSearchRow()
{
    // First, so the filter tabs following the emptied filters to All do not become the folder's remembered tab.
    if (mFilterTabMemory) {
        mFilterTabMemory->leaveFolder();
    }
    if (mStatusFilters) {
        mStatusFilters->setSearchRow(nullptr);
    }
    if (mSearchFieldActions) {
        mSearchFieldActions->setSearchRow(nullptr);
    }
    if (mSearchField) {
        mSearchField->setSearchRow(nullptr);
    }
    if (mFilterTabs) {
        mFilterTabs->setSearchRow(nullptr);
    }
}

void KMMainWidget::restoreMessageListState(const KMail::MessageListState &state)
{
    if (mCurrentCollection.isValid()) {
        if (const QModelIndex idx = Akonadi::EntityTreeModel::modelIndexForCollection(KMKernel::self()->entityTreeModel(), mCurrentCollection); idx.isValid()) {
            if (mFilterTabMemory) {
                mFilterTabMemory->leaveFolder();
            }
            // No pre-selection: the selection comes over from the other list.
            mMessageList->setCurrentFolder(mCurrentCollection, idx, MessageListView::PreSelection::None);
        }
    }
    // The selection before the search and filters: a current message they no longer match, such as one read under
    // Unread, is there to select, and the Opus MC list then keeps it shown while it is current.
    const Akonadi::Collection shown = mMessageList->currentFolder();
    auto restorer = new KMail::MessageListSelectionRestorer(mMessageList, state.selected, state.current, std::chrono::seconds(30), this);
    // What the user does to the search, the filters, or the lock meanwhile, clearing included, wins for that part.
    // Rebinding the row, as when a toolbar is shown or hidden, is not a change.
    auto changes = std::make_shared<KMail::MessageListState::Changes>();
    if (QLineEdit *field = KMail::searchFieldOf(mMessageList->searchRow())) {
        connect(field, &QLineEdit::textChanged, restorer, [changes]() {
            changes->search = true;
        });
    }
    if (auto quickSearch = qobject_cast<MessageList::Core::QuickSearchLine *>(mMessageList->searchRow())) {
        connect(quickSearch, &MessageList::Core::QuickSearchLine::searchOptionChanged, restorer, [changes]() {
            changes->search = true;
        });
    }
    if (mStatusFilters) {
        connect(mStatusFilters, &KMail::StatusFilterActions::checkedChanged, restorer, [changes]() {
            changes->statusFilters = true;
        });
    }
    if (mSearchFieldActions) {
        connect(mSearchFieldActions, &KMail::SearchFieldActions::lockSearchChanged, restorer, [changes]() {
            changes->lock = true;
        });
    }
    // Choosing a tab sets both the search and the filters, even when they stay as they are, as All does with an
    // empty search and no filters; following the filters and a folder's remembered tab are not the user's choice.
    if (mFilterTabs) {
        connect(mFilterTabs, &KMail::FilterTabBar::tabApplied, restorer, [changes]() {
            changes->search = true;
            changes->statusFilters = true;
        });
    }
    // Until it is back, a switch or a new layout carries this state over rather than the list's, still loading.
    mCarriedListState = state;
    mCarriedListState->folder = shown;
    mCarriedChanges = changes;
    connect(restorer,
            &KMail::MessageListSelectionRestorer::finished,
            this,
            [this, state, shown, changes, list = QPointer<KMail::MessageListView>(mMessageList)]() {
                // Done, or given up, as when the list goes in another switch, which has already read it.
                if (mCarriedChanges == changes) {
                    mCarriedListState.reset();
                    mCarriedChanges.reset();
                }
                // Nor does the search follow into another folder shown meanwhile.
                if (list && list == mMessageList && mMessageList->currentFolder() == shown) {
                    restoreMessageListSearch(state, *changes);
                }
            });
    state.restoreFocus(*mMessageList);
    updateMessageActions();
    updateFolderMenu();
}

void KMMainWidget::restoreMessageListSearch(const KMail::MessageListState &state, const KMail::MessageListState::Changes &changes)
{
    if (!changes.lock && state.searchLocked && mSearchFieldActions && mSearchFieldActions->lockSearch()->isEnabled()
        && !mSearchFieldActions->lockSearch()->isChecked()) {
        mSearchFieldActions->lockSearch()->trigger();
    }
    if (!changes.search) {
        state.restoreSearch(*mMessageList);
    }
    if (!changes.statusFilters && mStatusFilters) {
        mStatusFilters->setCheckedNames(state.statusFilters);
    }
    if (mFilterTabMemory && mCurrentCollection.isValid() && mMessageList->currentFolder() == mCurrentCollection) {
        mFilterTabMemory->followFolder(mCurrentCollection.id());
    }
}

Collection KMMainWidget::currentCollection() const
{
    return mCurrentCollection;
}

//-----------------------------------------------------------------------------
void KMMainWidget::deleteWidgets()
{
    // Simply delete the top splitter, which always is mSplitter1, regardless
    // of the layout. This deletes all children.
    // akonadi action manager is created in createWidgets(), parented to this
    //  so not autocleaned up.
    delete mAkonadiStandardActionManager;
    mAkonadiStandardActionManager = nullptr;
    // The Classic list goes with its pane below; the Opus MC list is this widget's, and goes before its widget.
    if (!mMessagePane) {
        delete mMessageList.data();
    }
    auto splitter = mSplitter1;
    mMsgView = nullptr;
    mFolderViewSplitter = nullptr;
    if (mFavoriteCollectionsView) {
        static_cast<MailCommon::FavoriteCollectionOrderProxyModel *>(mFavoriteCollectionsView->model())->setSourceModel(nullptr);
        mFavoriteCollectionsView->setModel(nullptr);
        mFavoriteCollectionsView = nullptr;
    }
    mFolderTreeWidget = nullptr;
    mFolderAccordion = nullptr;
    mFolderColumns = nullptr;
    mSplitter1 = nullptr;
    mSplitter2 = nullptr;
    mFavoritesModel = nullptr;
    delete splitter;
}

//-----------------------------------------------------------------------------
void KMMainWidget::createWidgets(bool restoreListSession)
{
    // Note that all widgets we create in this function have the parent 'this'.
    // They will be properly reparented in layoutSplitters()

    //
    // Create the folder tree
    //
    FolderTreeWidget::TreeViewOptions opt = FolderTreeWidget::ShowUnreadCount;
    opt |= FolderTreeWidget::UseLineEditForFiltering;
    opt |= FolderTreeWidget::ShowCollectionStatisticAnimation;
    opt |= FolderTreeWidget::DontKeyFilter;
    mFolderTreeWidget = new FolderTreeWidget(this, mGUIClient, opt);
    {
        // The header menu without the inherited Icon Size, which View > Folder Icon Size and Settings offer (#408).
        auto headerMenu = new KMail::FolderHeaderMenu(mFolderTreeWidget->folderTreeView(), mainFolderViewGroup());
        connect(headerMenu, &KMail::FolderHeaderMenu::toolTipsPolicyRequested, this, [this](int policy) {
            // The same value as Settings > Appearance > Layout > Folder tooltips.
            KMailSettings::self()->setToolTipDisplayPolicy(policy);
            KMailSettings::self()->save();
            mFolderTreeWidget->folderTreeView()->setTooltipsPolicy(static_cast<FolderTreeWidget::ToolTipDisplayPolicy>(policy));
        });
        connect(headerMenu, &KMail::FolderHeaderMenu::sortingPolicyRequested, this, [this](int policy) {
            FolderTreeView *treeView = mFolderTreeWidget->folderTreeView();
            const auto setSortingPolicy = &FolderSortingAccess::setSortingPolicy;
            (treeView->*setSortingPolicy)(static_cast<FolderTreeWidget::SortingPolicy>(policy), true);
        });
    }
    // The accordion places its section headers in the folder tree widget too.
    KMail::IconNormalizer::setArea(mFolderTreeWidget, KMail::IconNormalizer::Area::FolderList);
    mFolderAccordion = new KMail::FolderAccordion(mFolderTreeWidget->folderTreeView(), KConfigGroup(mConfig, u"FolderAccordion"_s));
    mAccountColors = new KMail::AccountColors(mConfig, this);
    mFolderAccordion->setAccountColors(mAccountColors);
    auto accountNames = KMail::AccountNames::self();
    mFolderAccordion->setAccountNames(&KMail::AccountNames::name, [this, accountNames](const QString &identifier) {
        accountNames->askAndRename(identifier, this);
    });
    connect(accountNames, &KMail::AccountNames::nameChanged, mFolderAccordion, &KMail::FolderAccordion::refresh);
    connect(mFolderAccordion, &KMail::FolderAccordion::enabledChanged, this, [this](bool enabled) {
        if (auto action = actionCollection()->action(u"view_folder_accordion"_s)) {
            action->setChecked(enabled);
        }
    });
    connect(mFolderAccordion, &KMail::FolderAccordion::localFoldersVisibleChanged, this, [this](bool visible) {
        if (auto action = actionCollection()->action(u"view_local_folder_section"_s)) {
            action->setChecked(visible);
        }
    });
    connect(mFolderAccordion, &KMail::FolderAccordion::sectionsChanged, this, &KMMainWidget::updateFolderSectionActions);
    connect(mFolderAccordion, &KMail::FolderAccordion::enabledChanged, this, &KMMainWidget::updateFolderSectionActions);
#if KMAIL_HAVE_ACTIVITY_SUPPORT
    mFolderTreeWidget->setAccountActivities(ActivitiesManager::self()->accountActivities());
#endif
    mFolderTreeWidget->folderTreeView()->setEnableDragDrop(KMailSettings::self()->enableFolderDnD());

    connect(mFolderTreeWidget->folderTreeView()->selectionModel(), &QItemSelectionModel::selectionChanged, this, &KMMainWidget::updateFolderMenu);

    connect(mFolderTreeWidget->folderTreeView(), &FolderTreeView::newTabRequested, this, &KMMainWidget::slotCreateNewTab);

    //
    // Create the message pane
    //
    // Show Search Toolbar is the one setting for the search field (#237). messagelib's Show Quick Search Bar hid the
    // field's contents instead: its last state carries over once, and it stays on so the rows are never empty.
    {
        KConfigGroup searchGroup(mConfig, messageListToolBarGroup(KMail::MessageListToolBarLayout::Kind::Search));
        if (KMail::MessageListToolBarLayout::mergeQuickSearchSetting(searchGroup, MessageList::MessageListSettings::self()->showQuickSearch())) {
            searchGroup.syncNow();
        }
        if (!MessageList::MessageListSettings::self()->showQuickSearch()) {
            MessageList::MessageListSettings::self()->setShowQuickSearch(true);
            MessageList::MessageListSettings::self()->save();
        }
    }
    // The message list the settings choose (#401): the Classic list, the inherited pane behind the interface, or the
    // Opus MC list. Either stands for the list wherever the main window uses one.
    createMessageList(restoreListSession);

    // Connect this only once mMessagePane exists: the CollectionPane constructor restores the
    // session by setting the current index on the folder tree's selection model, which would
    // re-enter slotFolderChanged() while this widget is still being built. Both mMessagePane and
    // mMsgActions (created later, in setupActions()) are null at that point. See BUG: 523845.
    connect(mFolderTreeWidget->folderTreeView(),
            qOverload<const Akonadi::Collection &>(&EntityTreeView::currentChanged),
            this,
            &KMMainWidget::slotFolderChanged);

    connect(KMKernel::self()->entityTreeModel(), &Akonadi::EntityTreeModel::collectionFetched, this, &KMMainWidget::slotCollectionFetched);

    // The message list sits in a column with the toolbars that go above or below it (#237).
    mMessageListColumn = new QWidget(this);
    mMessageListColumn->setObjectName(u"messageListColumn"_s);
    auto columnLayout = new QVBoxLayout(mMessageListColumn);
    columnLayout->setContentsMargins({});
    columnLayout->setSpacing(0);
    // Subfolders open in columns left of the messages when Folder Columns is on (#546).
    auto listRow = new QWidget(mMessageListColumn);
    listRow->setObjectName(u"messageListRow"_s);
    auto listRowLayout = new QHBoxLayout(listRow);
    listRowLayout->setContentsMargins({});
    listRowLayout->setSpacing(2);
    mFolderColumns = new KMail::FolderColumns(mFolderTreeWidget->folderTreeView(), listRow);
    mFolderColumns->setOn(KConfigGroup(mConfig, u"FolderColumns"_s).readEntry("Enabled", false));
    listRowLayout->addWidget(mFolderColumns);
    listRowLayout->addWidget(mMessageList->widget(), 1);
    columnLayout->addWidget(listRow, 1);
    connectMessageList();
    if (mStatusFilters) {
        createMessageListToolBars();
        bindStatusFilters();
    }

    //
    // Create the reader window
    //
    if (mReaderWindowActive) {
        mMsgView = new KMReaderWin(this, this, actionCollection());
        if (mMsgActions) {
            mMsgActions->setMessageView(mMsgView);
        }
        connect(mMsgView->viewer(), &MessageViewer::Viewer::displayPopupMenu, this, &KMMainWidget::slotMessagePopup);
        connect(mMsgView->viewer(), &MessageViewer::Viewer::moveMessageToTrash, this, &KMMainWidget::slotMoveMessageToTrash);
        connect(mMsgView->viewer(), &MessageViewer::Viewer::pageIsScrolledToBottom, this, &KMMainWidget::slotPageIsScrolledToBottom);
        connect(mMsgView->viewer(), &MessageViewer::Viewer::replyMessageTo, this, &KMMainWidget::slotReplyMessageTo);
        connect(mMsgView->viewer(), &MessageViewer::Viewer::showStatusBarMessage, this, &KMMainWidget::setShowStatusBarMessage);
        connect(mMsgView->viewer(), &MessageViewer::Viewer::zoomChanged, this, &KMMainWidget::setZoomChanged);
        if (mShowWhatsNews) {
            mShowWhatsNews->setEnabled(true);
        }
    } else {
        if (mMsgActions) {
            mMsgActions->setMessageView(nullptr);
        }
        if (mShowWhatsNews) {
            mShowWhatsNews->setEnabled(false);
        }
    }
    if (!KMailSettings::self()->enableFolderQuickSearch()) {
        mFolderTreeWidget->filterFolderLineEdit()->hide();
    }

    //
    // Create the favorite folder view
    //
    mAkonadiStandardActionManager = new Akonadi::StandardMailActionManager(mGUIClient->actionCollection(), this);
    connect(mAkonadiStandardActionManager, &Akonadi::StandardMailActionManager::actionStateUpdated, this, &KMMainWidget::slotAkonadiStandardActionUpdated);

    mAkonadiStandardActionManager->setCollectionSelectionModel(mFolderTreeWidget->folderTreeView()->selectionModel());
    mAkonadiStandardActionManager->setItemSelectionModel(mMessageList->itemSelectionModel());

    if (mEnableFavoriteFolderView) {
        mFavoriteCollectionsView = new FavoriteCollectionWidget(KMKernel::self()->mailCommonSettings(), mGUIClient, this);
        KMail::IconNormalizer::setArea(mFavoriteCollectionsView, KMail::IconNormalizer::Area::FolderList);
        refreshFavoriteFoldersViewProperties();
        connect(mFavoriteCollectionsView, qOverload<const Akonadi::Collection &>(&EntityListView::currentChanged), this, &KMMainWidget::slotFolderChanged);
        connect(mFavoriteCollectionsView, &FavoriteCollectionWidget::newTabRequested, this, &KMMainWidget::slotCreateNewTab);
        mFavoritesModel = new Akonadi::FavoriteCollectionsModel(mFolderTreeWidget->folderTreeWidgetProxyModel(),
                                                                KMKernel::self()->config()->group(u"FavoriteCollections"_s),
                                                                mFavoriteCollectionsView);

        auto orderProxy = new MailCommon::FavoriteCollectionOrderProxyModel(this);
        orderProxy->setOrderConfig(KMKernel::self()->config()->group(u"FavoriteCollectionsOrder"_s));
        orderProxy->setSourceModel(mFavoritesModel);
        orderProxy->sort(0, Qt::AscendingOrder);
#if KMAIL_HAVE_ACTIVITY_SUPPORT
        orderProxy->setAccountActivities(ActivitiesManager::self()->accountActivities());
#endif

        mFavoriteCollectionsView->setModel(orderProxy);

        mAkonadiStandardActionManager->setFavoriteCollectionsModel(mFavoritesModel);
        mAkonadiStandardActionManager->setFavoriteSelectionModel(mFavoriteCollectionsView->selectionModel());
    }

    // Don't use mMailActionManager->createAllActions() to save memory by not
    // creating actions that doesn't make sense.
    const auto standardActions = {
        StandardActionManager::CreateCollection,
        StandardActionManager::CopyCollections,
        StandardActionManager::DeleteCollections,
        StandardActionManager::SynchronizeCollections,
        StandardActionManager::CollectionProperties,
        StandardActionManager::CopyItems,
        StandardActionManager::Paste,
        StandardActionManager::DeleteItems,
        StandardActionManager::ManageLocalSubscriptions,
        StandardActionManager::CopyCollectionToMenu,
        StandardActionManager::CopyItemToMenu,
        StandardActionManager::MoveItemToMenu,
        StandardActionManager::MoveCollectionToMenu,
        StandardActionManager::CutItems,
        StandardActionManager::CutCollections,
        StandardActionManager::CreateResource,
        StandardActionManager::DeleteResources,
        StandardActionManager::ResourceProperties,
        StandardActionManager::SynchronizeResources,
        StandardActionManager::ToggleWorkOffline,
        StandardActionManager::SynchronizeCollectionsRecursive,
    };

    // TODO intercept StandardActionManager::MoveItemToMenu

    for (StandardActionManager::Type standardAction : standardActions) {
        mAkonadiStandardActionManager->createAction(standardAction);
    }

    if (mEnableFavoriteFolderView) {
        const auto favoriteActions = {
            StandardActionManager::AddToFavoriteCollections,
            StandardActionManager::RemoveFromFavoriteCollections,
            StandardActionManager::RenameFavoriteCollection,
            StandardActionManager::SynchronizeFavoriteCollections,
        };
        for (StandardActionManager::Type favoriteAction : favoriteActions) {
            mAkonadiStandardActionManager->createAction(favoriteAction);
        }
    }

    const auto mailActions = {StandardMailActionManager::MarkAllMailAsRead,
                              StandardMailActionManager::MoveToTrash,
                              StandardMailActionManager::MoveAllToTrash,
                              StandardMailActionManager::RemoveDuplicates,
                              StandardMailActionManager::EmptyAllTrash,
                              StandardMailActionManager::MarkMailAsRead,
                              StandardMailActionManager::MarkMailAsUnread,
                              StandardMailActionManager::MarkMailAsImportant,
                              StandardMailActionManager::MarkMailAsActionItem};

    for (StandardMailActionManager::Type mailAction : mailActions) {
        mAkonadiStandardActionManager->createAction(mailAction);
    }

    mAkonadiStandardActionManager->interceptAction(Akonadi::StandardActionManager::CollectionProperties);
    connect(mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::CollectionProperties),
            &QAction::triggered,
            mManageShowCollectionProperties,
            &ManageShowCollectionProperties::slotCollectionProperties);

    //
    // Create all kinds of actions
    //
    mAkonadiStandardActionManager->action(Akonadi::StandardMailActionManager::RemoveDuplicates)->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Asterisk));
    mAkonadiStandardActionManager->interceptAction(Akonadi::StandardMailActionManager::RemoveDuplicates);
    connect(mAkonadiStandardActionManager->action(Akonadi::StandardMailActionManager::RemoveDuplicates),
            &QAction::triggered,
            this,
            &KMMainWidget::slotRemoveDuplicates);

    mCollectionProperties = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::CollectionProperties);
    connect(kmkernel->folderCollectionMonitor(), &Monitor::collectionRemoved, this, &KMMainWidget::slotCollectionRemoved);
    connect(kmkernel->folderCollectionMonitor(), &Monitor::itemAdded, this, &KMMainWidget::slotItemAdded);
    connect(kmkernel->folderCollectionMonitor(), &Monitor::itemRemoved, this, &KMMainWidget::slotItemRemoved);
    connect(kmkernel->folderCollectionMonitor(), &Monitor::itemMoved, this, &KMMainWidget::slotItemMoved);
    connect(kmkernel->folderCollectionMonitor(),
            qOverload<const Akonadi::Collection &, const QSet<QByteArray> &>(&ChangeRecorder::collectionChanged),
            this,
            &KMMainWidget::slotCollectionChanged);

    connect(kmkernel->folderCollectionMonitor(), &Monitor::collectionStatisticsChanged, this, &KMMainWidget::slotCollectionStatisticsChanged);

    // Folders > messages > preview, for Left and Right (roadmap M00 item 7).
    if (!mColumnNavigator) {
        mColumnNavigator = new KMail::ColumnNavigator(this);
        const KConfigGroup navigation = KMKernel::self()->config()->group(u"Navigation"_s);
        KMail::ColumnNavigator::setLetterKeys(navigation.readEntry("LetterKeys", false));
        KMail::ColumnNavigator::setLetters(navigation.readEntry("Letters", KMail::ColumnNavigator::defaultLetters()));
        KMail::ColumnNavigator::setOneAtATime(navigation.readEntry("OneAtATime", false));
        KMail::ColumnNavigator::setOneWhenNarrow(navigation.readEntry("OneWhenNarrow", false));
    }
    // Space in the folders starts a new message; Enter on a message shows it in the
    // preview and moves there; Enter in the preview starts a reply (#532). Composers
    // only open: sending stays a separate, explicit action.
    const auto compose = [this](QWidget *) {
        slotCompose();
        return true;
    };
    // Names for the path bar of one column at a time (#562); columns inside others have none.
    QStringList titles{i18nc("@title:column", "Folders"), QString(), i18nc("@title:column", "Messages")};
    QList<KMail::ColumnNavigator::Column> columns{
        // With Folder Columns on, Right on a folder with subfolders moves into their column (#546).
        {mFolderTreeWidget,
         [this]() {
             mFolderTreeWidget->folderTreeView()->setFocus(Qt::OtherFocusReason);
         },
         {},
         compose,
         {},
         [this](QWidget *target, bool forward) {
             return forward && mFolderColumns && target == mFolderTreeWidget->folderTreeView() && mFolderColumns->enter();
         }},
        // Inside the message list's column; the closest column counts.
        {mFolderColumns,
         [this]() {
             mFolderColumns->focusChosen();
         },
         {},
         compose,
         {},
         [this](QWidget *target, bool forward) {
             return mFolderColumns->step(target, forward);
         }},
        {mMessageListColumn,
         [this]() {
             mMessageList->focusView();
         },
         [this](QWidget *) {
             return openInPreview();
         },
         {}},
    };
    if (mMsgView) {
        columns.append(KMail::ColumnNavigator::Column{mMsgView,
                                                      [this]() {
                                                          mMsgView->viewer()->setFocus(Qt::OtherFocusReason);
                                                      },
                                                      [this](QWidget *target) {
                                                          return replyFromPreview(target);
                                                      },
                                                      [this](QWidget *target) {
                                                          return showMessageContacts(target);
                                                      },
                                                      // Right in the preview opens the message's attachments (#538).
                                                      [this](QWidget *) {
                                                          return mMsgView->openAttachments();
                                                      }});
        // Within the preview, after the message: Left returns to it.
        columns.append(KMail::ColumnNavigator::Column{mMsgView->attachmentColumn(), [this]() {
                                                          mMsgView->attachmentColumn()->focusList();
                                                      }});
        titles << i18nc("@title:column the message preview", "Message") << QString();
    }
    mColumnNavigator->setColumns(columns);
    mColumnNavigator->setTitles(titles);
}

void KMMainWidget::updateMoveAction(const Akonadi::CollectionStatistics &statistic)
{
    const bool hasUnreadMails = (statistic.unreadCount() > 0);
    updateMoveAction(hasUnreadMails);
}

void KMMainWidget::updateMoveAction(bool hasUnreadMails)
{
    const bool enable_goto_unread = hasUnreadMails || (KMailSettings::self()->loopOnGotoUnread() == KMailSettings::EnumLoopOnGotoUnread::LoopInAllFolders)
        || (KMailSettings::self()->loopOnGotoUnread() == KMailSettings::EnumLoopOnGotoUnread::LoopInAllMarkedFolders);
    actionCollection()->action(u"go_next_unread_message"_s)->setEnabled(enable_goto_unread);
    actionCollection()->action(u"go_prev_unread_message"_s)->setEnabled(enable_goto_unread);
    if (mAkonadiStandardActionManager && mAkonadiStandardActionManager->action(Akonadi::StandardMailActionManager::MarkAllMailAsRead)) {
        mAkonadiStandardActionManager->action(Akonadi::StandardMailActionManager::MarkAllMailAsRead)->setEnabled(hasUnreadMails);
    }
}

void KMMainWidget::updateAllToTrashAction(qint64 statistics)
{
    if (mAkonadiStandardActionManager->action(Akonadi::StandardMailActionManager::MoveAllToTrash)) {
        const bool folderWithContent = mCurrentFolderSettings && !mCurrentFolderSettings->isStructural();
        mAkonadiStandardActionManager->action(Akonadi::StandardMailActionManager::MoveAllToTrash)
            ->setEnabled(folderWithContent && (statistics > 0) && mCurrentFolderSettings->canDeleteMessages());
    }
}

void KMMainWidget::slotCollectionStatisticsChanged(Akonadi::Collection::Id id, const Akonadi::CollectionStatistics &statistic)
{
    if (id == CommonKernel->outboxCollectionFolder().id()) {
        const bool enableAction = (statistic.count() > 0);
        mSendQueued->setEnabled(enableAction);
        mSendActionMenu->setEnabled(enableAction);
    } else if (id == mCurrentCollection.id()) {
        updateMoveAction(statistic);
        updateAllToTrashAction(statistic.count());
        mExpireFolderAction->setEnabled(KMail::ExpireFolderAction::canExpire(mCurrentCollection, statistic.count()));
        setCurrentCollection(CommonKernel->collectionFromId(mCurrentCollection.id()));
    }
}

void KMMainWidget::slotCreateNewTab(bool preferNewTab)
{
    // Only the Classic list has tabs (#401).
    if (mMessagePane) {
        mMessagePane->setPreferEmptyTab(preferNewTab);
    }
}

void KMMainWidget::slotCollectionChanged(const Akonadi::Collection &collection, const QSet<QByteArray> &set)
{
    if ((collection == mCurrentCollection) && (set.contains("MESSAGEFOLDER") || set.contains("expirationcollectionattribute"))) {
        if (set.contains("MESSAGEFOLDER")) {
            mMessageList->resetModelStorage();
        } else {
            setCurrentCollection(collection);
        }
    } else if (set.contains("ENTITYDISPLAY") || set.contains("NAME")) {
        if (const QModelIndex idx = Akonadi::EntityTreeModel::modelIndexForCollection(KMKernel::self()->collectionModel(), collection);
            idx.isValid() && mMessagePane) {
            const QString text = idx.data().toString();
            const auto icon = idx.data(Qt::DecorationRole).value<QIcon>();
            mMessagePane->updateTabIconText(collection, text, icon);
        }
    }
}

void KMMainWidget::slotItemAdded([[maybe_unused]] const Akonadi::Item &msg, const Akonadi::Collection &col)
{
    if (col.isValid()) {
        if (col == CommonKernel->outboxCollectionFolder()) {
            startUpdateMessageActionsTimer();
        }
    }
}

void KMMainWidget::slotItemRemoved(const Akonadi::Item &item)
{
    if (item.isValid() && item.parentCollection().isValid()) {
        HistoryClosedReaderManager::self()->removeItem(item.id());
        if (item.parentCollection() == CommonKernel->outboxCollectionFolder()) {
            startUpdateMessageActionsTimer();
        }
    }
}

void KMMainWidget::slotItemMoved(const Akonadi::Item &item, const Akonadi::Collection &from, const Akonadi::Collection &to)
{
    if (item.isValid() && ((from.id() == CommonKernel->outboxCollectionFolder().id()) || to.id() == CommonKernel->outboxCollectionFolder().id())) {
        startUpdateMessageActionsTimer();
    }
}

//-------------------------------------------------------------------------
void KMMainWidget::slotFocusQuickSearch()
{
    // A hidden search field is shown first, so the shortcut always reaches it.
    if (QAction *searchToggle = actionCollection()->action(u"view_search_toolbar"_s); searchToggle && !searchToggle->isChecked()) {
        searchToggle->setChecked(true);
        if (mSearchField) {
            mSearchField->placeNow();
        }
    }
    const QString text = mMsgView ? mMsgView->copyText() : QString();
    mMessageList->focusSearch(text);
}

//-------------------------------------------------------------------------
bool KMMainWidget::showSearchDialog()
{
    if (!mSearchWinDlg) {
        mSearchWinDlg = new SearchWindowDialog(this, mCurrentCollection);
        mSearchWinDlg->setModal(false);
        mSearchWinDlg->setObjectName(QLatin1StringView("Search"));
    } else {
        mSearchWinDlg->activateFolder(mCurrentCollection);
    }

    mSearchWinDlg->show();
    KWindowSystem::activateWindow(mSearchWinDlg->windowHandle());
    return true;
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotFilter()
{
    FilterIf->openFilterDialog(true);
}

void KMMainWidget::slotManageSieveScripts()
{
    if (!kmkernel->askToGoOnline()) {
        return;
    }
    if (mManageSieveDialog) {
        return;
    }

    mManageSieveDialog = new KSieveUi::ManageSieveScriptsDialog(mSievePasswordProvider);
    // TODO mManageSieveDialog->setTextAutoGenerateManager(kmkernel->)
    connect(mManageSieveDialog.data(), &KSieveUi::ManageSieveScriptsDialog::finished, this, &KMMainWidget::slotCheckVacation);
    mManageSieveDialog->show();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotCheckMail()
{
    kmkernel->checkMail();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotCheckMailOnStartup()
{
    kmkernel->checkMailOnStartup();
}

bool KMMainWidget::openInPreview()
{
    // Without a preview, Enter opens the message in its own window as before.
    if (!mMsgView || !mMsgView->isVisible()) {
        return false;
    }
    const Akonadi::Item item = mMessageList->currentItem();
    // Drafts, the outbox, and templates keep Enter for editing or using them.
    if (!item.isValid() || !mCurrentCollection.isValid() || CommonKernel->folderIsDraftOrOutbox(mCurrentCollection)
        || CommonKernel->folderIsTemplates(mCurrentCollection)) {
        return false;
    }
    if (mMsgView->messageItem().id() != item.id()) {
        slotMessageSelected(item);
    }
    mMsgView->viewer()->setFocus(Qt::OtherFocusReason);
    return true;
}

bool KMMainWidget::replyFromPreview(QWidget *target)
{
    QAction *reply = actionCollection()->action(u"reply"_s);
    if (!mMsgView || !reply || !reply->isEnabled() || !mMsgView->messageItem().isValid()) {
        return false;
    }
    // A link or button in the message keeps its own Enter.
    QPointer<QWidget> focused = target;
    QPointer<QAction> action = reply;
    mMsgView->checkFocusedElement([this, focused, action](bool elementFocused) {
        if (elementFocused) {
            if (mColumnNavigator && focused) {
                mColumnNavigator->pass(focused, Qt::Key_Return);
            }
            return;
        }
        if (action && action->isEnabled()) {
            // Opens the composer only; sending stays a separate action.
            action->trigger();
        }
    });
    return true;
}

bool KMMainWidget::showMessageContacts(QWidget *target)
{
    if (!mMsgView) {
        return false;
    }
    const Akonadi::Item item = mMsgView->messageItem();
    if (!item.hasPayload<std::shared_ptr<KMime::Message>>()) {
        return false;
    }
    // From, Reply-To, To, and Cc, in that order, as the message has them.
    const auto message = item.payload<std::shared_ptr<KMime::Message>>();
    const KMime::Message &headers = std::as_const(*message);
    QList<KMail::MessageContacts::Address> addresses;
    // From is a mailbox list and the others address lists; both list mailboxes.
    const auto add = [&addresses](const auto *list, KMail::MessageContacts::Role role) {
        if (!list) {
            return;
        }
        const QList<KMime::Types::Mailbox> mailboxes = list->mailboxes();
        for (const KMime::Types::Mailbox &mailbox : mailboxes) {
            addresses.append({mailbox.name(), QString::fromLatin1(mailbox.address()), role});
        }
    };
    add(headers.from(), KMail::MessageContacts::From);
    add(headers.replyTo(), KMail::MessageContacts::ReplyTo);
    add(headers.to(), KMail::MessageContacts::To);
    add(headers.cc(), KMail::MessageContacts::Cc);
    const QList<KMail::MessageContacts::Participant> people = KMail::MessageContacts::participants(addresses);
    if (people.isEmpty()) {
        return false;
    }
    // A link or button in the message keeps its own Space.
    QPointer<QWidget> focused = target;
    mMsgView->checkFocusedElement([this, focused, people](bool elementFocused) {
        if (elementFocused) {
            if (mColumnNavigator && focused) {
                mColumnNavigator->pass(focused, Qt::Key_Space);
            }
            return;
        }
        if (!mMessageContacts) {
            mMessageContacts = new KMail::MessageContactsSelector(this);
            connect(mMessageContacts, &KMail::MessageContactsSelector::composeRequested, this, [this](const QStringList &recipients) {
                // From the message's folder, so its identity writes; opening never sends.
                auto job = new ComposeNewMessageJob;
                job->setFolderSettings(mCurrentFolderSettings);
                job->setCurrentCollection(mCurrentCollection);
                job->setRecipients(recipients);
                job->start();
            });
        }
        mMessageContacts->open(people, mMsgView->mapToGlobal(QPoint(0, 0)), focused);
    });
    return true;
}

void KMMainWidget::slotCompose()
{
    auto job = new ComposeNewMessageJob;
    job->setFolderSettings(mCurrentFolderSettings);
    job->setCurrentCollection(mCurrentCollection);
    job->start();
}

//-----------------------------------------------------------------------------
// TODO: do we want the list sorted alphabetically?
void KMMainWidget::slotShowNewFromTemplate()
{
    if (mCurrentFolderSettings) {
        const KIdentityManagementCore::Identity &ident = kmkernel->identityManager()->identityForUoidOrDefault(mCurrentFolderSettings->identity());
        mTemplateFolder = CommonKernel->collectionFromId(ident.templates().toLongLong());
    }

    if (!mTemplateFolder.isValid()) {
        mTemplateFolder = CommonKernel->templatesCollectionFolder();
    }
    if (!mTemplateFolder.isValid()) {
        qCWarning(KMAIL_LOG) << "Template folder not found";
        return;
    }

    mTemplateMenu->menu()->clear();
    // Since Qt 6.9 it's necessary to have a non-empty menu to show at the end of this slot
    // otherwise nothing gets displayed and the menu isn't updated in slotDelayedShowNewFromTemplate
    QAction *noAction = mTemplateMenu->menu()->addAction(i18nc("@action", "(loading templates…)"));
    noAction->setEnabled(false);

    auto job = new Akonadi::ItemFetchJob(mTemplateFolder);
    job->fetchScope().setAncestorRetrieval(ItemFetchScope::Parent);
    job->fetchScope().fetchFullPayload();
    connect(job, &Akonadi::ItemFetchJob::result, this, &KMMainWidget::slotDelayedShowNewFromTemplate);
}

void KMMainWidget::slotDelayedShowNewFromTemplate(KJob *job)
{
    mTemplateMenu->menu()->clear();
    auto fetchJob = qobject_cast<Akonadi::ItemFetchJob *>(job);

    const Akonadi::Item::List items = fetchJob->items();
    const int numberOfItems = items.count();
    for (int idx = 0; idx < numberOfItems; ++idx) {
        if (std::shared_ptr<KMime::Message> msg = MessageComposer::Util::message(items.at(idx))) {
            QString subj;
            if (auto subject = msg->subject(KMime::CreatePolicy::DontCreate)) {
                subj = subject->asUnicodeString();
            }

            if (subj.isEmpty()) {
                subj = i18n("No Subject");
            }

            QAction *templateAction = mTemplateMenu->menu()->addAction(KStringHandler::rsqueeze(subj.replace(u'&', u"&&"_s)));
            QVariant var;
            var.setValue(items.at(idx));
            templateAction->setData(var);
        }
    }

    // If there are no templates available, add a menu entry which informs
    // the user about this.
    if (mTemplateMenu->menu()->actions().isEmpty()) {
        QAction *noAction = mTemplateMenu->menu()->addAction(i18n("(no templates)"));
        noAction->setEnabled(false);
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotNewFromTemplate(QAction *action)
{
    if (!mTemplateFolder.isValid()) {
        return;
    }
    const auto item = action->data().value<Akonadi::Item>();
    newFromTemplate(item);
}

//-----------------------------------------------------------------------------
void KMMainWidget::newFromTemplate(const Akonadi::Item &msg)
{
    if (!msg.isValid()) {
        return;
    }
    auto command = new KMUseTemplateCommand(this, msg);
    command->start();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotPostToML()
{
    if (mCurrentFolderSettings && mCurrentFolderSettings->isMailingListEnabled()) {
        if (KMail::Util::mailingListPost(mCurrentFolderSettings, mCurrentCollection)) {
            return;
        }
    }
    slotCompose();
}

void KMMainWidget::slotExpireFolder()
{
    if (!mCurrentFolderSettings) {
        return;
    }
    const MailCommon::ExpireCollectionAttribute *attr = mCurrentCollection.attribute<MailCommon::ExpireCollectionAttribute>();
    const bool canBeExpired = attr && attr->isAutoExpire()
        && (attr->unreadExpireUnits() != MailCommon::ExpireCollectionAttribute::ExpireNever
            || attr->readExpireUnits() != MailCommon::ExpireCollectionAttribute::ExpireNever);
    if (!canBeExpired) {
        const QString message = i18n("This folder does not have any expiry options set");
        KMessageBox::information(this, message);
        return;
    }

    if (KMailSettings::self()->warnBeforeExpire()) {
        if (const QString message = i18n("<qt>Are you sure you want to expire the folder <b>%1</b>?</qt>", mCurrentFolderSettings->name().toHtmlEscaped());
            KMessageBox::warningContinueCancel(this, message, i18n("Expire Folder"), KGuiItem(i18nc("@action:button", "&Expire"))) != KMessageBox::Continue) {
            return;
        }
    }

    MailCommon::Util::expireOldMessages(mCurrentCollection, true /*immediate*/);
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotEmptyFolder()
{
    if (!mCurrentCollection.isValid()) {
        return;
    }
    const bool isJunk = mCurrentFolderIsJunk && !CommonKernel->folderIsTrash(mCurrentCollection);
    // Junk empties like Trash: its messages are deleted, not moved to the trash.
    const bool isTrash = CommonKernel->folderIsTrash(mCurrentCollection) || isJunk;
    QString title = (isTrash) ? i18nc("@title:window", "Empty Trash") : i18nc("@title:window", "Move to Trash");
    QString text = (isTrash) ? i18n("Are you sure you want to empty the trash folder?")
                             : i18n(
                                   "<qt>Are you sure you want to move all messages from "
                                   "folder <b>%1</b> to the trash?</qt>",
                                   mCurrentCollection.name().toHtmlEscaped());
    if (isJunk) {
        title = i18nc("@title:window", "Empty Junk");
        text = i18nc("@info", "Permanently delete every message in the junk folder?");
    }
    const QString icon = (isTrash) ? u"edit-delete-shred"_s : u"edit-delete"_s;

    if (KMessageBox::warningContinueCancel(this, text, title, KGuiItem(title, icon)) != KMessageBox::Continue) {
        return;
    }
    KCursorSaver saver(Qt::WaitCursor);
    slotSelectAllMessages();
    if (isTrash) {
        /* Don't ask for confirmation again when deleting, the user has already
        confirmed. */
        deleteSelectedMessages(false);
    } else {
        slotTrashSelectedMessages();
    }

    if (mMsgView) {
        mMsgView->clearCache();
    }

    if (!isTrash) {
        const QString str = i18n("Moved all messages to the trash");
        showMessageActivities(str);
    }

    updateMessageActions();

    // Disable empty trash/move all to trash action - we've just deleted/moved
    // all folder contents.
    mAkonadiStandardActionManager->action(Akonadi::StandardMailActionManager::MoveAllToTrash)->setEnabled(false);
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotArchiveFolder()
{
    if (mCurrentCollection.isValid()) {
        KMail::ArchiveFolderDialog archiveDialog(this);
        archiveDialog.setFolder(mCurrentCollection);
        archiveDialog.exec();
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotRemoveFolder()
{
    if (!mCurrentFolderSettings) {
        return;
    }
    if (!mCurrentFolderSettings->isValid()) {
        return;
    }
    if (mCurrentFolderSettings->isSystemFolder()) {
        return;
    }
    if (mCurrentFolderSettings->isReadOnly()) {
        return;
    }

    auto job = new RemoveCollectionJob(this);
    connect(job, &RemoveCollectionJob::clearCurrentFolder, this, &KMMainWidget::slotClearCurrentFolder);
    job->setMainWidget(this);
    job->setCurrentFolder(mCurrentCollection);
    job->start();
}

void KMMainWidget::slotClearCurrentFolder()
{
    clearCurrentFolder();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotExpireAll()
{
    if (KMailSettings::self()->warnBeforeExpire()) {
        const int ret = KMessageBox::warningContinueCancel(KMainWindow::memberList().constFirst(),
                                                           i18n("Are you sure you want to expire all old messages?"),
                                                           i18n("Expire Old Messages?"),
                                                           KGuiItem(i18nc("@action:button", "Expire")));
        if (ret != KMessageBox::Continue) {
            return;
        }
    }

    kmkernel->expireAllFoldersNow();
}

void KMMainWidget::assignLoadExternalReference()
{
    if (mFolderHtmlLoadExtPreference) {
        mMsgView->setHtmlLoadExtDefault(mFolderHtmlLoadExtPreference);
    } else {
        mMsgView->setHtmlLoadExtDefault(mHtmlLoadExtGlobalSetting);
    }
    mMsgView->setDisplayFormatMessageOverwrite(mFolderDisplayFormatPreference);
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotOverrideHtmlLoadExt()
{
    if (mHtmlLoadExtGlobalSetting == mFolderHtmlLoadExtPreference) {
        int result = KMessageBox::warningContinueCancel(this,
                                                        // the warning text is taken from configuredialog.cpp:
                                                        i18n("Loading external references in html mail will make you more vulnerable to "
                                                             "\"spam\" and may increase the likelihood that your system will be "
                                                             "compromised by other present and anticipated security exploits."),
                                                        i18nc("@title:window", "Security Warning"),
                                                        KGuiItem(i18nc("@action:button", "Load External References")),
                                                        KStandardGuiItem::cancel(),
                                                        u"OverrideHtmlLoadExtWarning"_s,
                                                        KMessageBox::Option());
        if (result == KMessageBox::Cancel) {
            mPreferHtmlLoadExtAction->setChecked(false);
            return;
        }
    }
    mFolderHtmlLoadExtPreference = !mFolderHtmlLoadExtPreference;

    if (mMsgView) {
        assignLoadExternalReference();
        mMsgView->update(true);
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotForwardInlineMsg()
{
    if (!mCurrentFolderSettings) {
        return;
    }

    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.isEmpty()) {
        return;
    }
    const QString text = mMsgView ? mMsgView->copyText() : QString();
    auto command = new KMForwardCommand(this, selectedMessages, mCurrentFolderSettings->identity(), QString(), text);

    command->start();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotForwardAttachedMessage()
{
    if (!mCurrentFolderSettings) {
        return;
    }

    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.isEmpty()) {
        return;
    }
    auto command = new KMForwardAttachedCommand(this, selectedMessages, mCurrentFolderSettings->identity());

    command->start();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotUseTemplate()
{
    newFromTemplate(mMessageList->currentItem());
}

//-----------------------------------------------------------------------------
// Message moving and permanent deletion
//

void KMMainWidget::moveMessageSelected(MessageListView::MessageSet ref, const Akonadi::Collection &dest, bool confirmOnDeletion)
{
    Akonadi::Item::List selectMsg = mMessageList->itemsOf(ref);
    selectMsg = mPluginCheckBeforeDeletingManagerInterface->confirmBeforeDeleting(selectMsg);
    if (selectMsg.isEmpty()) {
        mMessageList->deleteMessageSet(ref);
        return;
    }
    // If this is a deletion, ask for confirmation
    if (confirmOnDeletion) {
        const int selectedMessageCount = selectMsg.count();
        int ret =
            KMessageBox::warningContinueCancel(this,
                                               i18np("<qt>Do you really want to delete the selected message?<br />"
                                                     "Once deleted, it cannot be restored.</qt>",
                                                     "<qt>Do you really want to delete the %1 selected messages?<br />"
                                                     "Once deleted, they cannot be restored.</qt>",
                                                     selectedMessageCount),
                                               selectedMessageCount > 1 ? i18nc("@title:window", "Delete Messages") : i18nc("@title:window", "Delete Message"),
                                               KStandardGuiItem::del(),
                                               KStandardGuiItem::cancel());
        if (ret == KMessageBox::Cancel) {
            mMessageList->deleteMessageSet(ref);
            return; // user canceled the action
        }
    }
    mMessageList->markAboutToBeRemoved(ref, true);
    // And stuff them into a KMMoveCommand :)
    auto command = new KMMoveCommand(dest, selectMsg, ref);
    // The set belongs to this list; a switch may replace it before the command is done.
    connect(command, &KMMoveCommand::moveDone, this, [this, origin = QPointer<KMail::MessageListView>(mMessageList)](KMMoveCommand *done) {
        slotMoveMessagesCompleted(done, origin);
    });
    command->start();

    if (dest.isValid()) {
        showMessageActivities(i18n("Moving messages…"));
    } else {
        showMessageActivities(i18n("Deleting messages…"));
    }
}

void KMMainWidget::slotMoveMessagesCompleted(KMMoveCommand *command, const QPointer<KMail::MessageListView> &origin)
{
    Q_ASSERT(command);
    // A list replaced since took its sets with it; another list's sets may have the same numbers.
    if (origin) {
        origin->markAboutToBeRemoved(command->refSet(), false);
        origin->deleteMessageSet(command->refSet());
    }
    // Bleah :D
    const bool moveWasReallyADelete = !command->destFolder().isValid();

    QString str;
    if (command->result() == KMCommand::OK) {
        if (moveWasReallyADelete) {
            str = i18n("Messages deleted successfully.");
        } else {
            str = i18n("Messages moved successfully.");
        }
    } else {
        if (moveWasReallyADelete) {
            if (command->result() == KMCommand::Failed) {
                str = i18n("Deleting messages failed.");
            } else {
                str = i18n("Deleting messages canceled.");
            }
        } else {
            if (command->result() == KMCommand::Failed) {
                str = i18n("Moving messages failed.");
            } else {
                str = i18n("Moving messages canceled.");
            }
        }
    }
    showMessageActivities(str);
    // The command will autodelete itself and will also kill the set.
}

void KMMainWidget::slotDeleteMessages()
{
    deleteSelectedMessages(true && !KMailSettings::self()->deleteMessageWithoutConfirmation());
}

Akonadi::Item::List KMMainWidget::currentSelection() const
{
    Akonadi::Item::List selectMsg;
    if (MessageListView::MessageSet ref = mMessageList->selectionAsMessageSet(); ref != MessageListView::noMessageSet) {
        selectMsg = mMessageList->itemsOf(ref);
    }
    return selectMsg;
}

void KMMainWidget::deleteSelectedMessages(bool confirmDelete)
{
    // Create a persistent message set from the current selection
    if (MessageListView::MessageSet ref = mMessageList->selectionAsMessageSet(); ref != MessageListView::noMessageSet) {
        moveMessageSelected(ref, Akonadi::Collection(), confirmDelete);
    }
}

void KMMainWidget::slotDeleteThread(bool confirmDelete)
{
    // Create a persistent set from the current thread.
    if (MessageListView::MessageSet ref = mMessageList->currentThreadAsMessageSet(); ref != MessageListView::noMessageSet) {
        moveMessageSelected(ref, Akonadi::Collection(), confirmDelete);
    }
}

FolderSelectionDialog *KMMainWidget::moveOrCopyToDialog()
{
    if (!mMoveOrCopyToDialog) {
        FolderSelectionDialog::SelectionFolderOption options = FolderSelectionDialog::HideVirtualFolder;
        mMoveOrCopyToDialog = new FolderSelectionDialog(this, options);
#if KMAIL_HAVE_ACTIVITY_SUPPORT
        mMoveOrCopyToDialog->setAccountActivities(ActivitiesManager::self()->accountActivities());
#endif
        mMoveOrCopyToDialog->setModal(true);
    }
    return mMoveOrCopyToDialog;
}

FolderSelectionDialog *KMMainWidget::selectFromAllFoldersDialog()
{
    if (!mSelectFromAllFoldersDialog) {
        FolderSelectionDialog::SelectionFolderOptions options = FolderSelectionDialog::None;
        options |= FolderSelectionDialog::NotAllowToCreateNewFolder;

        mSelectFromAllFoldersDialog = new FolderSelectionDialog(this, options);
#if KMAIL_HAVE_ACTIVITY_SUPPORT
        mSelectFromAllFoldersDialog->setAccountActivities(ActivitiesManager::self()->accountActivities());
#endif
        mSelectFromAllFoldersDialog->setModal(true);
    }
    return mSelectFromAllFoldersDialog;
}

void KMMainWidget::slotMoveSelectedMessageToFolder()
{
    QPointer<MailCommon::FolderSelectionDialog> dialog(moveOrCopyToDialog());
    dialog->setWindowTitle(i18nc("@title:window", "Move Messages to Folder"));
    if (dialog->exec() && dialog) {
        if (const Akonadi::Collection dest = dialog->selectedCollection(); dest.isValid()) {
            moveSelectedMessagesToFolder(dest);
        }
    }
}

void KMMainWidget::moveSelectedMessagesToFolder(const Akonadi::Collection &dest)
{
    if (MessageListView::MessageSet ref = mMessageList->selectionAsMessageSet(); ref != MessageListView::noMessageSet) {
        // Need to verify if dest == src ??? akonadi do it for us.
        moveMessageSelected(ref, dest, false);
    }
}

void KMMainWidget::copyMessageSelected(const Akonadi::Item::List &selectMsg, const Akonadi::Collection &dest)
{
    if (selectMsg.isEmpty()) {
        return;
    }
    // And stuff them into a KMCopyCommand :)
    auto command = new KMCopyCommand(dest, selectMsg);
    connect(command, &KMCommand::completed, this, &KMMainWidget::slotCopyMessagesCompleted);
    command->start();
    showMessageActivities(i18n("Copying messages…"));
}

void KMMainWidget::slotCopyMessagesCompleted(KMCommand *command)
{
    Q_ASSERT(command);
    QString str;
    if (command->result() == KMCommand::OK) {
        str = i18n("Messages copied successfully.");
    } else {
        if (command->result() == KMCommand::Failed) {
            str = i18n("Copying messages failed.");
        } else {
            str = i18n("Copying messages canceled.");
        }
    }
    showMessageActivities(str);
    // The command will autodelete itself and will also kill the set.
}

void KMMainWidget::slotCopySelectedMessagesToFolder()
{
    QPointer<MailCommon::FolderSelectionDialog> dialog(moveOrCopyToDialog());
    dialog->setWindowTitle(i18nc("@title:window", "Copy Messages to Folder"));

    if (dialog->exec() && dialog) {
        if (const Akonadi::Collection dest = dialog->selectedCollection(); dest.isValid()) {
            copySelectedMessagesToFolder(dest);
        }
    }
}

void KMMainWidget::copySelectedMessagesToFolder(const Akonadi::Collection &dest)
{
    if (const Akonadi::Item::List lstMsg = mMessageList->selectedItems(); !lstMsg.isEmpty()) {
        copyMessageSelected(lstMsg, dest);
    }
}

//-----------------------------------------------------------------------------
// Message trashing
//
void KMMainWidget::trashMessageSelected(MessageListView::MessageSet ref)
{
    if (!mCurrentCollection.isValid()) {
        return;
    }

    Akonadi::Item::List select = mMessageList->itemsOf(ref);

    select = mPluginCheckBeforeDeletingManagerInterface->confirmBeforeDeleting(select);
    if (select.isEmpty()) {
        mMessageList->deleteMessageSet(ref);
        return;
    }

    mMessageList->markAboutToBeRemoved(ref, true);

    // FIXME: Why we don't use KMMoveCommand( trashFolder(), selectedMessages ); ?
    // And stuff them into a KMTrashMsgCommand :)
    auto command = new KMTrashMsgCommand(mCurrentCollection, select, ref);

    connect(command, &KMTrashMsgCommand::moveDone, this, [this, origin = QPointer<KMail::MessageListView>(mMessageList)](KMTrashMsgCommand *done) {
        slotTrashMessagesCompleted(done, origin);
    });
    command->start();
    switch (command->operation()) {
    case KMTrashMsgCommand::MoveToTrash:
        showMessageActivities(i18n("Moving messages to trash…"));
        break;
    case KMTrashMsgCommand::Delete:
        showMessageActivities(i18n("Deleting messages…"));
        break;
    case KMTrashMsgCommand::Both:
    case KMTrashMsgCommand::Unknown:
        showMessageActivities(i18n("Deleting and moving messages to trash…"));
        break;
    }
}

void KMMainWidget::slotTrashMessagesCompleted(KMTrashMsgCommand *command, const QPointer<KMail::MessageListView> &origin)
{
    if (!command) {
        Q_ASSERT(command);
        qCWarning(KMAIL_LOG) << "Command is nullptr. It's bug";
        return;
    }
    // As in slotMoveMessagesCompleted(): only the list that made the set lets it go.
    if (origin) {
        origin->markAboutToBeRemoved(command->refSet(), false);
        origin->deleteMessageSet(command->refSet());
    }
    if (command->result() == KMCommand::OK) {
        switch (command->operation()) {
        case KMTrashMsgCommand::MoveToTrash:
            showMessageActivities(i18n("Messages moved to trash successfully."));
            break;
        case KMTrashMsgCommand::Delete:
            showMessageActivities(i18n("Messages deleted successfully."));
            break;
        case KMTrashMsgCommand::Both:
        case KMTrashMsgCommand::Unknown:
            showMessageActivities(i18n("Messages moved to trash or deleted successfully"));
            break;
        }
    } else if (command->result() == KMCommand::Failed) {
        switch (command->operation()) {
        case KMTrashMsgCommand::MoveToTrash:
            showMessageActivities(i18n("Moving messages to trash failed."));
            break;
        case KMTrashMsgCommand::Delete:
            showMessageActivities(i18n("Deleting messages failed."));
            break;
        case KMTrashMsgCommand::Both:
        case KMTrashMsgCommand::Unknown:
            showMessageActivities(i18n("Deleting or moving messages to trash failed."));
            break;
        }
    } else {
        switch (command->operation()) {
        case KMTrashMsgCommand::MoveToTrash:
            showMessageActivities(i18n("Moving messages to trash canceled."));
            break;
        case KMTrashMsgCommand::Delete:
            showMessageActivities(i18n("Deleting messages canceled."));
            break;
        case KMTrashMsgCommand::Both:
        case KMTrashMsgCommand::Unknown:
            showMessageActivities(i18n("Deleting or moving messages to trash canceled."));
            break;
        }
    }

    // The command will autodelete itself and will also kill the set.
}

void KMMainWidget::slotTrashSelectedMessages()
{
    if (MessageListView::MessageSet ref = mMessageList->selectionAsMessageSet(); ref != MessageListView::noMessageSet) {
        trashMessageSelected(ref);
    }
}

void KMMainWidget::slotTrashThread()
{
    if (MessageListView::MessageSet ref = mMessageList->currentThreadAsMessageSet(); ref != MessageListView::noMessageSet) {
        trashMessageSelected(ref);
    }
}

//-----------------------------------------------------------------------------
// Message tag setting for messages
//
// FIXME: The "selection" version of these functions is in MessageActions.
//        We should probably move everything there….
void KMMainWidget::toggleMessageSetTag(const Akonadi::Item::List &select, const Akonadi::Tag &tag)
{
    if (select.isEmpty()) {
        return;
    }
    auto command = new KMSetTagCommand(Akonadi::Tag::List() << tag, select, KMSetTagCommand::Toggle);
    command->start();
}

void KMMainWidget::slotSelectMoreMessageTagList()
{
    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.isEmpty()) {
        return;
    }

    QPointer<TagSelectDialog> dlg = new TagSelectDialog(this, selectedMessages.count(), selectedMessages.first());
    dlg->setActionCollection(QList<KActionCollection *>{actionCollection()});
    if (dlg->exec()) {
        const Akonadi::Tag::List lst = dlg->selectedTag();
        auto command = new KMSetTagCommand(lst, selectedMessages, KMSetTagCommand::CleanExistingAndAddNew);
        command->start();
    }
    delete dlg;
}

void KMMainWidget::slotUpdateMessageTagList(const Akonadi::Tag &tag)
{
    // Create a persistent set from the current thread.
    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.isEmpty()) {
        return;
    }
    toggleMessageSetTag(selectedMessages, tag);
}

void KMMainWidget::refreshMessageListSelection()
{
    setCurrentCollection(mMessageList->currentFolder());
    mAkonadiStandardActionManager->setItemSelectionModel(mMessageList->itemSelectionModel());
    slotMessageSelected(mMessageList->currentItem());
    Q_EMIT captionChangeRequest(MailCommon::Util::fullCollectionPath(mMessageList->currentFolder()));
}

//-----------------------------------------------------------------------------
// Status setting for threads
//
// FIXME: The "selection" version of these functions is in MessageActions.
//        We should probably move everything there….
void KMMainWidget::setMessageSetStatus(const Akonadi::Item::List &select, Akonadi::MessageStatus status, bool toggle)
{
    auto command = new KMSetStatusCommand(status, select, toggle);
    command->start();
}

void KMMainWidget::setCurrentThreadStatus(Akonadi::MessageStatus status, bool toggle)
{
    const Akonadi::Item::List select = mMessageList->currentThreadItems();
    if (select.isEmpty()) {
        return;
    }
    setMessageSetStatus(select, status, toggle);
}

void KMMainWidget::slotSetThreadStatusUnread()
{
    setCurrentThreadStatus(MessageStatus::statusRead(), true);
}

void KMMainWidget::slotSetThreadStatusImportant()
{
    setCurrentThreadStatus(MessageStatus::statusImportant(), true);
}

void KMMainWidget::slotSetThreadStatusRead()
{
    setCurrentThreadStatus(MessageStatus::statusRead(), false);
}

void KMMainWidget::slotSetThreadStatusToAct()
{
    setCurrentThreadStatus(MessageStatus::statusToAct(), true);
}

void KMMainWidget::slotSetThreadStatusWatched()
{
    setCurrentThreadStatus(MessageStatus::statusWatched(), true);
    if (mWatchThreadAction->isChecked()) {
        mIgnoreThreadAction->setChecked(false);
    }
}

void KMMainWidget::slotSetThreadStatusIgnored()
{
    setCurrentThreadStatus(MessageStatus::statusIgnored(), true);
    if (mIgnoreThreadAction->isChecked()) {
        mWatchThreadAction->setChecked(false);
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotRedirectMessage()
{
    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.isEmpty()) {
        return;
    }

    auto command = new KMRedirectCommand(this, selectedMessages);
    command->start();
}

void KMMainWidget::slotNewMessageToRecipients()
{
    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.count() != 1) {
        return;
    }

    auto job = new ComposeNewMessageJob;
    job->setFolderSettings(mCurrentFolderSettings);
    job->setCurrentCollection(mCurrentCollection);
    job->setRecipientsFromMessage(selectedMessages.constFirst());
    job->start();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotCustomReplyToMsg(const QString &tmpl)
{
    const Akonadi::Item msg = mMessageList->currentItem();
    if (!msg.isValid()) {
        return;
    }

    qCDebug(KMAIL_LOG) << "Reply with template:" << tmpl;

    replyMessage(msg, MessageComposer::ReplySmart, mMsgView ? mMsgView->copyText() : QString(), tmpl);
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotCustomReplyAllToMsg(const QString &tmpl)
{
    const Akonadi::Item msg = mMessageList->currentItem();
    if (!msg.isValid()) {
        return;
    }

    qCDebug(KMAIL_LOG) << "Reply to All with template:" << tmpl;

    replyMessage(msg, MessageComposer::ReplyAll, mMsgView ? mMsgView->copyText() : QString(), tmpl);
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotCustomForwardMsg(const QString &tmpl)
{
    if (!mCurrentFolderSettings) {
        return;
    }

    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.isEmpty()) {
        return;
    }
    const QString text = mMsgView ? mMsgView->copyText() : QString();
    qCDebug(KMAIL_LOG) << "Forward with template:" << tmpl;
    auto command = new KMForwardCommand(this, selectedMessages, mCurrentFolderSettings->identity(), tmpl, text);

    command->start();
}

void KMMainWidget::openFilterDialog(const QByteArray &field, const QString &value)
{
    FilterIf->openFilterDialog(false);
    FilterIf->createFilter(field, value);
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotSubjectFilter()
{
    const std::shared_ptr<KMime::Message> msg = mMessageList->currentMessage();
    if (!msg) {
        return;
    }
    QString str;
    if (auto subject = msg->subject(KMime::CreatePolicy::DontCreate)) {
        str = subject->asUnicodeString();
    }
    openFilterDialog("Subject", str);
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotFromFilter()
{
    std::shared_ptr<KMime::Message> msg = mMessageList->currentMessage();
    if (!msg) {
        return;
    }

    if (const auto al = MessageHelper::extractAddrSpecs(msg, "From"); al.empty()) {
        const auto from = msg->from(KMime::DontCreate);
        openFilterDialog("From", from ? from->asUnicodeString() : QString());
    } else {
        openFilterDialog("From", al.front().asString());
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotToFilter()
{
    std::shared_ptr<KMime::Message> msg = mMessageList->currentMessage();
    if (!msg) {
        return;
    }
    QString str;
    if (auto to = msg->to(KMime::CreatePolicy::DontCreate)) {
        str = to->asUnicodeString();
    }
    openFilterDialog("To", str);
}

void KMMainWidget::slotCcFilter()
{
    std::shared_ptr<KMime::Message> msg = mMessageList->currentMessage();
    if (!msg) {
        return;
    }
    QString str;
    if (auto cc = msg->cc(KMime::CreatePolicy::DontCreate)) {
        str = cc->asUnicodeString();
    }
    openFilterDialog("Cc", str);
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotUndo()
{
    updateMessageActions();
    updateFolderMenu();
}

void KMMainWidget::slotRedo()
{
    updateMessageActions();
    updateFolderMenu();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotJumpToFolder()
{
    QPointer<MailCommon::FolderSelectionDialog> dialog(selectFromAllFoldersDialog());
    dialog->setWindowTitle(i18nc("@title:window", "Jump to Folder"));
    if (dialog->exec() && dialog) {
        if (Akonadi::Collection collection = dialog->selectedCollection(); collection.isValid()) {
            slotSelectCollectionFolder(collection);
            mMessageList->focusView();
        }
    }
}

void KMMainWidget::slotSelectCollectionFolder(const Akonadi::Collection &col)
{
    if (mFolderTreeWidget) {
        mFolderTreeWidget->selectCollectionFolder(col);
        slotFolderChanged(col); // call it explicitly in case the collection is filtered out in the foldertreeview
    }
}

void KMMainWidget::slotApplyFilters()
{
    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.isEmpty()) {
        return;
    }
    applyFilters(selectedMessages);
}

Akonadi::Collection::List KMMainWidget::applyFilterOnCollection(bool recursive)
{
    Akonadi::Collection::List cols;
    if (recursive) {
        cols = KMKernel::self()->subfolders(mCurrentCollection);
    } else {
        cols << mCurrentCollection;
    }
    return cols;
}

void KMMainWidget::slotApplyFiltersOnFolder(bool recursive)
{
    if (mCurrentCollection.isValid()) {
        const Akonadi::Collection::List cols = applyFilterOnCollection(recursive);
        applyFilters(cols);
    }
}

void KMMainWidget::slotApplyFilterOnFolder(bool recursive)
{
    if (mCurrentCollection.isValid()) {
        const Akonadi::Collection::List cols = applyFilterOnCollection(recursive);
        auto action = qobject_cast<QAction *>(sender());
        if (action) {
            applyFilter(cols, action->property("filter_id").toString());
        }
    }
}

void KMMainWidget::applyFilters(const Akonadi::Item::List &selectedMessages)
{
    KCursorSaver saver(Qt::WaitCursor);

    MailCommon::FilterManager::instance()->filter(selectedMessages);
}

void KMMainWidget::applyFilters(const Akonadi::Collection::List &selectedCols)
{
    KCursorSaver saver(Qt::WaitCursor);
    MailCommon::FilterManager::instance()->filter(selectedCols);
}

void KMMainWidget::applyFilter(const Akonadi::Collection::List &selectedCols, const QString &filter)
{
    KCursorSaver saver(Qt::WaitCursor);
    MailCommon::FilterManager::instance()->filter(selectedCols, {filter});
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotCheckVacation()
{
    updateVacationScriptStatus(false);
    if (!kmkernel->askToGoOnline()) {
        return;
    }

    mVacationManager->checkVacation();
}

void KMMainWidget::slotEditCurrentVacation()
{
    slotEditVacation(QString());
}

void KMMainWidget::slotEditVacation(const QString &serverName)
{
    if (!kmkernel->askToGoOnline()) {
        return;
    }

    mVacationManager->slotEditVacation(serverName);
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotDebugSieve()
{
    if (kmkernel->allowToDebug()) {
        QPointer<KSieveUi::SieveDebugDialog> mSieveDebugDialog = new KSieveUi::SieveDebugDialog(mSievePasswordProvider, this);
        mSieveDebugDialog->exec();
        delete mSieveDebugDialog;
    }
}

void KMMainWidget::slotConfigChanged()
{
    readConfig();
    mMsgActions->setupForwardActions(actionCollection());
    mMsgActions->setupForwardingActionsList(mGUIClient);
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotSaveMsg()
{
    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.isEmpty()) {
        return;
    }
    auto saveCommand = new KMSaveMsgCommand(this, selectedMessages);
    saveCommand->start();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotOpenMsg()
{
    auto openCommand = new KMOpenMsgCommand(this, QUrl(), overrideEncoding(), this);

    openCommand->start();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotSaveAttachments()
{
    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.isEmpty()) {
        return;
    }
    if (!mMsgView) {
        return;
    }
    // Avoid re-downloading in the common case that only one message is selected, and the message
    // is also displayed in the viewer. For this, create a dummy item without a parent collection / item id,
    // so that KMCommand doesn't download it.
    KMSaveAttachmentsCommand *saveCommand = nullptr;
    if (mMsgView && selectedMessages.size() == 1 && mMsgView->messageItem().hasPayload<std::shared_ptr<KMime::Message>>()
        && selectedMessages.first().id() == mMsgView->messageItem().id()) {
        Akonadi::Item dummyItem;
        dummyItem.setPayload<std::shared_ptr<KMime::Message>>(mMsgView->messageItem().payload<std::shared_ptr<KMime::Message>>());
        saveCommand = new KMSaveAttachmentsCommand(this, dummyItem, mMsgView->viewer());
    } else {
        saveCommand = new KMSaveAttachmentsCommand(this, selectedMessages, mMsgView->viewer());
    }

    saveCommand->start();
}

//-----------------------------------------------------------------------------

static std::pair<int, int> countMessages(const Akonadi::Item::List &items)
{
    int signedMsgs = 0;
    int encryptedMsgs = 0;
    for (const auto &item : items) {
        if (item.flags().contains(Akonadi::MessageFlags::Signed)) {
            ++signedMsgs;
        }
        if (item.flags().contains(Akonadi::MessageFlags::Encrypted)) {
            ++encryptedMsgs;
        }
    }

    return {signedMsgs, encryptedMsgs};
}

void KMMainWidget::slotDeleteAttachments()
{
    const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
    if (selectedMessages.isEmpty()) {
        return;
    }
    if (!mMsgView) {
        return;
    }

    const auto [signedMessages, encryptedMessages] = countMessages(selectedMessages);
    if (encryptedMessages == selectedMessages.size()) {
        KMessageBox::information(
            this,
            i18np("The selected message is encrypted. It's currently not possible to delete attachments from encrypted messages.",
                  "The selection contains only encrypted messages, from which it's currently not possible to delete attachments.",
                  encryptedMessages),
            i18ncp("@title:window", "Delete Attachments from Encrypted Message", "Delete Attachments from Encrypted Messages", encryptedMessages));
        return;
    }

    QString message = i18np(
        "<html><p>Do you really want to delete all attachments from the selected message?<br />"
        "Once deleted, they cannot be restored.</p></html>",
        "<html>Do you really want to delete all attachments from the %1 selected messages?<br />"
        "Once deleted, they cannot be restored.</html>",
        selectedMessages.size());
    if (signedMessages > 0) {
        message += i18n(
            "<html><p>Note that deleting attachments from a cryptographically signed message "
            "will invalidate its signature.</p></html>");
    }
    if (encryptedMessages > 0) {
        message += i18n(
            "<html><p>It's not currently possible to delete attachments from encrypted messages.<br />"
            "Encrypted messages will be ignored.</p></html>");
    }

    const int ret =
        KMessageBox::warningContinueCancel(this, message, i18nc("@title:window", "Delete Attachments"), KStandardGuiItem::del(), KStandardGuiItem::cancel());
    if (ret == KMessageBox::Cancel) {
        return; // user canceled the action
    }

    auto deleteCommand = new KMDeleteAttachmentsCommand(this, selectedMessages);
    deleteCommand->start();
}

void KMMainWidget::slotOnlineStatus()
{
    // KMKernel will emit a signal when we toggle the network state that is caught by
    // KMMainWidget::slotUpdateOnlineStatus to update our GUI
    if (KMailSettings::self()->networkState() == KMailSettings::EnumNetworkState::Online) {
        // if online; then toggle and set it offline.
        kmkernel->stopNetworkJobs();
    } else {
        kmkernel->resumeNetworkJobs();
        slotCheckVacation();
    }
}

void KMMainWidget::slotUpdateOnlineStatus(KMailSettings::EnumNetworkState::type)
{
    if (!mAkonadiStandardActionManager) {
        return;
    }
    QAction *action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::ToggleWorkOffline);
    if (KMailSettings::self()->networkState() == KMailSettings::EnumNetworkState::Online) {
        action->setText(i18n("Work Offline"));
        action->setIcon(QIcon::fromTheme(u"user-offline"_s));
    } else {
        action->setText(i18n("Work Online"));
        action->setIcon(QIcon::fromTheme(u"user-online"_s));
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotSendQueued()
{
    if (kmkernel->msgSender()) {
        if (!kmkernel->msgSender()->sendQueued()) {
            KNotification::event(u"sent-mail-error"_s, i18n("Send Email"), i18n("Impossible to send email"), u"kmail"_s, KNotification::CloseOnTimeout);
        }
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotSendQueuedVia(MailTransport::Transport *transport)
{
    if (transport) {
        if (kmkernel->msgSender()) {
            if (!kmkernel->msgSender()->sendQueued(transport->id())) {
                KNotification::event(u"sent-mail-error"_s, i18n("Send Email"), i18n("Impossible to send email"), u"kmail"_s, KNotification::CloseOnTimeout);
            }
        }
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotShowBusySplash()
{
    if (mReaderWindowActive && mMsgView) {
        mMsgView->displayBusyPage();
    }
}

void KMMainWidget::showOfflinePage()
{
    if (!mReaderWindowActive) {
        return;
    }

    mMsgView->displayOfflinePage();
}

void KMMainWidget::showResourceOfflinePage()
{
    if (!mReaderWindowActive) {
        return;
    }

    mMsgView->displayResourceOfflinePage();
}

void KMMainWidget::slotFocusOnNextMessage()
{
    std::ignore = mMessageList->focusNext(MessageListView::Messages::Any, true, false);
}

void KMMainWidget::slotFocusOnPrevMessage()
{
    std::ignore = mMessageList->focusPrevious(MessageListView::Messages::Any, true, false);
}

void KMMainWidget::slotSelectFirstMessage()
{
    std::ignore = mMessageList->selectFirst(MessageListView::Messages::Any, true);
}

void KMMainWidget::slotSelectLastMessage()
{
    std::ignore = mMessageList->selectLast(MessageListView::Messages::Any, true);
}

void KMMainWidget::slotSelectFocusedMessage()
{
    mMessageList->selectFocused(true);
}

void KMMainWidget::slotSelectNextMessage()
{
    std::ignore = mMessageList->selectNext(MessageListView::Messages::Any, MessageListView::ExistingSelection::Clear, true, false);
}

void KMMainWidget::slotExtendSelectionToNextMessage()
{
    std::ignore = mMessageList->selectNext(MessageListView::Messages::Any,
                                           MessageListView::ExistingSelection::GrowOrShrink,
                                           true, // center item
                                           false // don't loop in folder
    );
}

void KMMainWidget::slotSelectNextUnreadMessage()
{
    // The looping logic is: "Don't loop" just never loops, "Loop in current folder"
    // loops just in current folder, "Loop in all folders" loops in the current folder
    // first and then after confirmation jumps to the next folder.
    // A bad point here is that if you answer "No, and don't ask me again" to the confirmation
    // dialog then you have "Loop in current folder" and "Loop in all folders" that do
    // the same thing and no way to get the old behaviour. However, after a consultation on #kontact,
    // for bug-to-bug backward compatibility, the masters decided to keep it b0rken :D
    // If nobody complains, it stays like it is: if you complain enough maybe the masters will
    // decide to reconsider :)
    if (!mMessageList->selectNext(MessageListView::Messages::UnreadOnly,
                                  MessageListView::ExistingSelection::Clear,
                                  true, // center item
                                  KMailSettings::self()->loopOnGotoUnread() != KMailSettings::EnumLoopOnGotoUnread::DontLoop)) {
        // no next unread message was found in the current folder
        if ((KMailSettings::self()->loopOnGotoUnread() == KMailSettings::EnumLoopOnGotoUnread::LoopInAllFolders)
            || (KMailSettings::self()->loopOnGotoUnread() == KMailSettings::EnumLoopOnGotoUnread::LoopInAllMarkedFolders)) {
            mGoToFirstUnreadMessageInSelectedFolder = true;
            mFolderTreeWidget->folderTreeView()->selectNextUnreadFolder(true);
            mGoToFirstUnreadMessageInSelectedFolder = false;
        }
    }
}

void KMMainWidget::slotSelectPreviousMessage()
{
    std::ignore = mMessageList->selectPrevious(MessageListView::Messages::Any, MessageListView::ExistingSelection::Clear, true, false);
}

void KMMainWidget::slotExtendSelectionToPreviousMessage()
{
    std::ignore = mMessageList->selectPrevious(MessageListView::Messages::Any,
                                               MessageListView::ExistingSelection::GrowOrShrink,
                                               true, // center item
                                               false // don't loop in folder
    );
}

void KMMainWidget::slotSelectPreviousUnreadMessage()
{
    if (!mMessageList->selectPrevious(MessageListView::Messages::UnreadOnly,
                                      MessageListView::ExistingSelection::Clear,
                                      true, // center item
                                      KMailSettings::self()->loopOnGotoUnread() == KMailSettings::EnumLoopOnGotoUnread::LoopInCurrentFolder)) {
        // no next unread message was found in the current folder
        if ((KMailSettings::self()->loopOnGotoUnread() == KMailSettings::EnumLoopOnGotoUnread::LoopInAllFolders)
            || (KMailSettings::self()->loopOnGotoUnread() == KMailSettings::EnumLoopOnGotoUnread::LoopInAllMarkedFolders)) {
            mGoToFirstUnreadMessageInSelectedFolder = true;
            mFolderTreeWidget->folderTreeView()->selectPrevUnreadFolder();
            mGoToFirstUnreadMessageInSelectedFolder = false;
        }
    }
}

void KMMainWidget::slotDisplayCurrentMessage()
{
    if (mMessageList->currentItem().isValid() && !mMessageList->searchHasFocus()) {
        slotMessageActivated(mMessageList->currentItem());
    }
}

// Called by double-clicked or 'Enter' in the messagelist -> pop up reader window
void KMMainWidget::slotMessageActivated(const Akonadi::Item &msg)
{
    if (!mCurrentCollection.isValid() || !msg.isValid()) {
        return;
    }

    if (CommonKernel->folderIsDraftOrOutbox(mCurrentCollection)) {
        mMsgActions->setCurrentMessage(msg);
        mMsgActions->editCurrentMessage();
        return;
    }

    if (CommonKernel->folderIsTemplates(mCurrentCollection)) {
        slotUseTemplate();
        return;
    }

    KMReaderMainWin *win = nullptr;
    if (!mMsgView) {
        win = new KMReaderMainWin(mFolderDisplayFormatPreference, mFolderHtmlLoadExtPreference || mHtmlLoadExtGlobalSetting);
    }
    // Try to fetch the mail, even in offline mode, it might be cached
    auto cmd = new KMFetchMessageCommand(this, msg, win ? win->viewer() : mMsgView->viewer(), win);
    connect(cmd, &KMCommand::completed, this, &KMMainWidget::slotItemsFetchedForActivation);
    cmd->start();
}

void KMMainWidget::slotItemsFetchedForActivation(KMCommand *command)
{
    if (KMCommand::Result result = command->result(); result != KMCommand::OK) {
        qCDebug(KMAIL_LOG) << "slotItemsFetchedForActivation result:" << result;
        return;
    }

    auto fetchCmd = qobject_cast<KMFetchMessageCommand *>(command);
    const Item msg = fetchCmd->item();
    KMReaderMainWin *win = fetchCmd->readerMainWin();
    if (!win) {
        win = new KMReaderMainWin(mFolderDisplayFormatPreference, mFolderHtmlLoadExtPreference || mHtmlLoadExtGlobalSetting);
    }
    win->showMessage(overrideEncoding(), msg, CommonKernel->collectionFromId(msg.parentCollection().id()));
    const bool useFixedFont = mMsgView ? mMsgView->isFixedFont() : MessageViewer::MessageViewerSettings::self()->useFixedFont();
    win->setUseFixedFont(useFixedFont);
    if (mMsgView) {
        if (auto viewer = mMsgView->viewer()) {
            win->viewer()->setWebViewZoomFactor(viewer->webViewZoomFactor());
            win->viewer()->setHtmlLoadExtOverride(viewer->htmlLoadExtOverride());
            win->viewer()->setDisplayFormatMessageOverwrite(viewer->displayFormatMessageOverwrite());
        }
    }
    win->show();
}

void KMMainWidget::slotMessageStatusChangeRequest(const Akonadi::Item &item, const Akonadi::MessageStatus &set, const Akonadi::MessageStatus &clear)
{
    if (!item.isValid()) {
        return;
    }

    if (clear.toQInt32() != Akonadi::MessageStatus().toQInt32()) {
        auto command = new KMSetStatusCommand(clear, Akonadi::Item::List() << item, true);
        command->start();
    }

    if (set.toQInt32() != Akonadi::MessageStatus().toQInt32()) {
        auto command = new KMSetStatusCommand(set, Akonadi::Item::List() << item, false);
        command->start();
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotSelectAllMessages()
{
    mMessageList->selectAll();
    updateMessageActions();
}

void KMMainWidget::slotMessagePopup(const Akonadi::Item &msg, const WebEngineViewer::WebHitTestResult &result, QPoint aPoint)
{
    QUrl aUrl = result.linkUrl();
    QUrl imageUrl = result.imageUrl();
    updateMessageMenu();

    const QString email = KEmailAddress::firstEmailAddress(aUrl.path()).toLower();
    if (aUrl.scheme() == QLatin1StringView("mailto") && !email.isEmpty()) {
        auto job = new Akonadi::ContactSearchJob(this);
        job->setLimit(1);
        job->setQuery(Akonadi::ContactSearchJob::Email, email, Akonadi::ContactSearchJob::ExactMatch);
        job->setProperty("msg", QVariant::fromValue(msg));
        job->setProperty("point", aPoint);
        job->setProperty("imageUrl", imageUrl);
        job->setProperty("url", aUrl);
        job->setProperty("webhitresult", QVariant::fromValue(result));
        connect(job, &Akonadi::ContactSearchJob::result, this, &KMMainWidget::slotContactSearchJobForMessagePopupDone);
    } else {
        showMessagePopup(msg, aUrl, imageUrl, aPoint, false, false, result);
    }
}

void KMMainWidget::slotContactSearchJobForMessagePopupDone(KJob *job)
{
    const Akonadi::ContactSearchJob *searchJob = qobject_cast<Akonadi::ContactSearchJob *>(job);
    const bool contactAlreadyExists = !searchJob->contacts().isEmpty();

    const Akonadi::Item::List listContact = searchJob->items();
    const bool uniqueContactFound = (listContact.count() == 1);
    if (uniqueContactFound) {
        mMsgView->setContactItem(listContact.first(), searchJob->contacts().at(0));
    } else {
        mMsgView->clearContactItem();
    }
    const auto msg = job->property("msg").value<Akonadi::Item>();
    const QPoint aPoint = job->property("point").toPoint();
    const QUrl imageUrl = job->property("imageUrl").toUrl();
    const QUrl url = job->property("url").toUrl();
    const auto result = job->property("webhitresult").value<WebEngineViewer::WebHitTestResult>();

    showMessagePopup(msg, url, imageUrl, aPoint, contactAlreadyExists, uniqueContactFound, result);
}

void KMMainWidget::showMessagePopup(const Akonadi::Item &msg,
                                    const QUrl &url,
                                    const QUrl &imageUrl,
                                    const QPoint &aPoint,
                                    bool contactAlreadyExists,
                                    bool uniqueContactFound,
                                    const WebEngineViewer::WebHitTestResult &result)
{
    QMenu menu(this);
    bool urlMenuAdded = false;

    if (!url.isEmpty()) {
        if (url.scheme() == QLatin1StringView("mailto")) {
            // popup on a mailto URL
            menu.addAction(mMsgView->mailToComposeAction());
            menu.addAction(mMsgView->mailToReplyAction());
            menu.addAction(mMsgView->mailToForwardAction());

            menu.addSeparator();

            if (contactAlreadyExists) {
                if (uniqueContactFound) {
                    menu.addAction(mMsgView->editContactAction());
                } else {
                    menu.addAction(mMsgView->openAddrBookAction());
                }
            } else {
                menu.addAction(mMsgView->addAddrBookAction());
                menu.addAction(mMsgView->addToExistingContactAction());
            }
            menu.addSeparator();
            menu.addMenu(mMsgView->viewHtmlOption());
            menu.addSeparator();
            menu.addAction(mMsgView->copyURLAction());
            urlMenuAdded = true;
        } else if (url.scheme() != QLatin1StringView("attachment")) {
            // popup on a not-mailto URL
            menu.addAction(mMsgView->urlOpenAction());
            menu.addAction(mMsgView->addUrlToBookmarkAction());
            menu.addAction(mMsgView->urlSaveAsAction());
            menu.addAction(mMsgView->copyURLAction());
            menu.addSeparator();
            menu.addAction(mMsgView->shareServiceUrlMenu());
            menu.addActions(mMsgView->viewerPluginActionList(MessageViewer::ViewerPluginInterface::NeedUrl));
            if (!imageUrl.isEmpty()) {
                mMsgView->addImageMenuActions(&menu);
            }
            urlMenuAdded = true;
        }
        qCDebug(KMAIL_LOG) << "URL is:" << url;
    }
    if (const QString selectedText = mMsgView ? mMsgView->copyText() : QString(); mMsgView && !selectedText.isEmpty()) {
        if (urlMenuAdded) {
            menu.addSeparator();
        }
        menu.addAction(mMsgActions->replyMenu());
        menu.addSeparator();

        menu.addAction(mMsgView->copyAction());
        menu.addAction(mMsgView->selectAllAction());
        menu.addSeparator();
        mMsgActions->addWebShortcutsMenu(&menu, selectedText);
        menu.addSeparator();
        menu.addActions(mMsgView->viewerPluginActionList(MessageViewer::ViewerPluginInterface::NeedSelection));
#if HAVE_TEXT_TO_SPEECH_SUPPORT
        menu.addSeparator();
        menu.addAction(mMsgView->speakTextAction());
#endif
        menu.addSeparator();
        menu.addAction(mMsgView->shareTextAction());
    } else if (!urlMenuAdded) {
        // popup somewhere else (i.e., not a URL) on the message
        if (!mMessageList->currentMessage()) {
            // no messages
            return;
        }
        Akonadi::Collection parentCol = msg.parentCollection();
        if (parentCol.isValid() && CommonKernel->folderIsTemplates(parentCol)) {
            menu.addAction(mMsgActions->newMessageFromTemplateAction());
        } else {
            menu.addAction(mMsgActions->replyMenu());
            menu.addAction(mMsgActions->forwardMenu());
        }
        if (parentCol.isValid() && CommonKernel->folderIsSentMailFolder(parentCol)) {
            menu.addAction(mMsgActions->sendAgainAction());
        } else {
            menu.addAction(mMsgActions->editAsNewAction());
        }
        menu.addAction(mailingListActionMenu());
        menu.addSeparator();

        menu.addAction(mCopyActionMenu);
        menu.addAction(mMoveActionMenu);

        menu.addSeparator();

        menu.addAction(mMsgActions->messageStatusMenu());
        menu.addSeparator();
        if (mMsgView) {
            if (!imageUrl.isEmpty()) {
                mMsgView->addImageMenuActions(&menu);
                menu.addSeparator();
            }
            menu.addSeparator();
            menu.addAction(mMsgActions->printPreviewAction());
            menu.addAction(mMsgActions->printAction());
            menu.addSeparator();
        }
        menu.addAction(mSaveAsAction);
        menu.addSeparator();
        menu.addAction(mSaveAttachmentsAction);
        menu.addAction(mDeleteAttachmentsAction);
        menu.addSeparator();
        menu.addAction(mMsgActions->exportToPdfAction());
        menu.addSeparator();
        if (parentCol.isValid() && CommonKernel->folderIsTrash(parentCol)) {
            menu.addAction(mDeleteAction);
        } else {
            menu.addAction(akonadiStandardAction(Akonadi::StandardMailActionManager::MoveToTrash));
        }
        menu.addSeparator();

        if (mMsgView) {
            if (mMsgView->dkimViewerMenu()) {
                menu.addMenu(mMsgView->dkimViewerMenu()->menu());
                menu.addSeparator();
            }
            if (mMsgView->remoteContentMenu()) {
                menu.addMenu(mMsgView->remoteContentMenu());
                menu.addSeparator();
            }
            menu.addActions(mPluginCheckBeforeDeletingManagerInterface->actions());
            menu.addSeparator();

            menu.addActions(mMsgView->viewerPluginActionList(MessageViewer::ViewerPluginInterface::NeedMessage));
            menu.addSeparator();
        }
        menu.addAction(mMsgActions->addFollowupReminderAction());
        if (kmkernel->allowToDebug()) {
            menu.addSeparator();
            menu.addAction(mMsgActions->debugAkonadiSearchAction());
            menu.addSeparator();
            menu.addAction(mMsgView->developmentToolsAction());
        }
    }
    if (mMsgView) {
        if (const QList<QAction *> interceptorUrlActions = mMsgView->interceptorUrlActions(result); !interceptorUrlActions.isEmpty()) {
            menu.addSeparator();
            menu.addActions(interceptorUrlActions);
        }
    }

    KAcceleratorManager::manage(&menu);
    menu.exec(aPoint, nullptr);
}

void KMMainWidget::setZoomChanged(qreal zoomFactor)
{
    if (mZoomLabelIndicator) {
        mZoomLabelIndicator->setZoom(zoomFactor);
    }
}

void KMMainWidget::applyFolderIconSize()
{
    const KConfigGroup group = mainFolderViewGroup();
    KMail::FolderIconSize::apply(mFolderTreeWidget->folderTreeView(), group);
    if (auto action = qobject_cast<KSelectAction *>(actionCollection()->action(u"view_folder_icon_size"_s))) {
        action->setCurrentItem(KMail::FolderIconSize::iconSizes().indexOf(KMail::FolderIconSize::savedIconSize(group)));
    }
}

namespace
{
/** Whether the search row is in its Classic placement, as in KMail, instead of the toolbars and tabs (#237). */
bool classicSearch(const KSharedConfig::Ptr &config)
{
    return KConfigGroup(config, u"MessageListSearch"_s).readEntry("Classic", false);
}

/** The settings group of a message-list toolbar; the names are kept from before the toolbars shared a class. */
QString messageListToolBarGroup(KMail::MessageListToolBarLayout::Kind kind)
{
    return kind == KMail::MessageListToolBarLayout::Kind::Search ? u"SearchToolBar"_s : u"StatusFiltersToolBar"_s;
}

/** The View menu action that shows or hides a message-list toolbar. */
QString messageListToolBarToggle(KMail::MessageListToolBarLayout::Kind kind)
{
    return kind == KMail::MessageListToolBarLayout::Kind::Search ? u"view_search_toolbar"_s : u"view_status_filters_toolbar"_s;
}
}

KMail::MessageListToolBar *KMMainWidget::searchToolBar() const
{
    return mSearchToolBar;
}

KMail::MessageListToolBar *KMMainWidget::statusFiltersToolBar() const
{
    return mStatusFiltersToolBar;
}

KMail::FilterTabBar *KMMainWidget::filterTabBar() const
{
    return mFilterTabs;
}

void KMMainWidget::createMessageListToolBars()
{
    if (!mMessageListColumn || !mStatusFilters || !mSearchField) {
        return;
    }
    delete mSearchToolBar;
    delete mStatusFiltersToolBar;
    const auto make = [this](KMail::MessageListToolBarLayout::Kind kind) {
        KMail::MessageListToolBarLayout layout(kind);
        layout.load(KConfigGroup(mConfig, messageListToolBarGroup(kind)));
        auto toolBar = new KMail::MessageListToolBar(
            layout,
            [this](const QString &name) {
                return actionCollection()->action(name);
            },
            mMessageListColumn);
        // The editor offers the search field, the status filters, and the search field's actions first, then every other named action.
        toolBar->setAvailableActions([this]() {
            QList<QAction *> available{mSearchField};
            available += mStatusFilters->actions() + mSearchFieldActions->actions();
            QList<QAction *> others;
            const QList<QAction *> all = actionCollection()->actions();
            for (QAction *action : all) {
                const QString name = action->objectName();
                if (available.contains(action) || name.isEmpty() || name.startsWith(u"view_status_filters"_s) || name.startsWith(u"view_search_toolbar"_s)
                    || action->text().isEmpty()) {
                    continue;
                }
                others.append(action);
            }
            std::sort(others.begin(), others.end(), [](const QAction *first, const QAction *second) {
                return KLocalizedString::removeAcceleratorMarker(first->text()).localeAwareCompare(KLocalizedString::removeAcceleratorMarker(second->text()))
                    < 0;
            });
            return available + others;
        });
        connect(toolBar, &KMail::MessageListToolBar::layoutChanged, this, [this, kind](const KMail::MessageListToolBarLayout &changed) {
            KConfigGroup group(mConfig, messageListToolBarGroup(kind));
            changed.save(group);
            group.sync();
            placeMessageListToolBars();
        });
        return toolBar;
    };
    mSearchToolBar = make(KMail::MessageListToolBarLayout::Kind::Search);
    mStatusFiltersToolBar = make(KMail::MessageListToolBarLayout::Kind::StatusFilters);
    delete mFilterTabs;
    mFilterTabs = new KMail::FilterTabBar(mStatusFilters, mMessageListColumn);
    mFilterTabs->load(KConfigGroup(mConfig, u"FilterTabs"_s));
    // Owned by the tabs, so it goes with them; the next folder shown sets its folder again.
    mFilterTabMemory = new KMail::FilterTabMemory(mFilterTabs, mConfig, mFilterTabs);
    connect(mFilterTabs, &KMail::FilterTabBar::settingsChanged, this, [this]() {
        KConfigGroup group(mConfig, u"FilterTabs"_s);
        mFilterTabs->save(group);
        group.sync();
        placeMessageListToolBars();
    });
    placeMessageListToolBars();
}

void KMMainWidget::placeMessageListToolBars()
{
    if (!mMessageListColumn) {
        return;
    }
    auto columnLayout = qobject_cast<QVBoxLayout *>(mMessageListColumn->layout());
    const QList<KMail::MessageListToolBar *> toolBars{mSearchToolBar, mStatusFiltersToolBar};
    // Outermost first: the Search toolbar, the Status filters toolbar, then the filter tabs.
    QList<std::pair<QWidget *, bool>> strips;
    for (KMail::MessageListToolBar *toolBar : toolBars) {
        if (toolBar) {
            strips.append({toolBar, toolBar->toolBarLayout().placement() == KMail::MessageListToolBarLayout::Placement::Above});
        }
    }
    if (mFilterTabs) {
        strips.append({mFilterTabs, mFilterTabs->placement() == KMail::FilterTabBar::Placement::Above});
    }
    for (const auto &strip : std::as_const(strips)) {
        columnLayout->removeWidget(strip.first);
    }
    // Above the list in that order; below it mirrored, so the tabs and filters stay next to the list.
    int top = 0;
    for (const auto &strip : std::as_const(strips)) {
        if (strip.second) {
            columnLayout->insertWidget(top++, strip.first);
        }
    }
    for (auto it = strips.crbegin(); it != strips.crend(); ++it) {
        if (!it->second) {
            columnLayout->addWidget(it->first);
        }
    }
    // The tabs replace the Status filters toolbar while they are on; its own setting is kept for when they go.
    const bool tabsOn = mFilterTabs && mFilterTabs->isOn();
    // The Classic placement keeps everything in messagelib's row; the toolbars and tabs keep their settings meanwhile.
    const bool classic = classicSearch(mConfig);
    if (mSearchToolBar) {
        mSearchToolBar->setVisible(mSearchToolBar->toolBarLayout().visible() && !classic);
    }
    if (mStatusFiltersToolBar) {
        mStatusFiltersToolBar->setVisible(mStatusFiltersToolBar->toolBarLayout().visible() && !tabsOn && !classic);
    }
    if (mFilterTabs) {
        mFilterTabs->setVisible(tabsOn && !classic);
    }
    // Show Search Toolbar stays: it shows and hides the Classic row too.
    for (const auto &name : {u"view_filter_tabs"_s, u"view_filter_tabs_save"_s}) {
        if (auto action = actionCollection()->action(name)) {
            action->setEnabled(!classic);
        }
    }
    for (const auto &name : {u"view_filter_tabs_next"_s, u"view_filter_tabs_previous"_s}) {
        if (auto action = actionCollection()->action(name)) {
            action->setEnabled(tabsOn && !classic);
        }
    }
    if (auto toggle = actionCollection()->action(u"view_status_filters_toolbar"_s)) {
        toggle->setEnabled(!tabsOn && !classic);
    }
    if (auto toggle = actionCollection()->action(u"view_filter_tabs"_s)) {
        const QSignalBlocker blocker(toggle);
        toggle->setChecked(tabsOn);
    }
    for (KMail::MessageListToolBar *toolBar : toolBars) {
        if (!toolBar) {
            continue;
        }
        if (auto toggle = actionCollection()->action(messageListToolBarToggle(toolBar->toolBarLayout().kind()))) {
            const QSignalBlocker blocker(toggle);
            toggle->setChecked(toolBar->toolBarLayout().visible());
        }
    }
    if (mSearchField) {
        // With no toolbar holding it, the field falls back to its tab; Show Search Toolbar still decides there.
        mSearchField->setShownAtHome(!mSearchToolBar || mSearchToolBar->toolBarLayout().visible());
        mSearchField->updatePlacement();
    }
}

void KMMainWidget::applyMessageListSpacing()
{
    if (!mMessagePane) {
        return;
    }
    const int extraHeight = KMail::MessageListSpacing::extraHeight(static_cast<KMail::MessageListSpacing::Choice>(KMailSettings::self()->messageListSpacing()));
    // messagelib names each tab's list so.
    const QList<QAbstractItemView *> lists = mMessagePane->findChildren<QAbstractItemView *>(u"messagealistview"_s);
    for (QAbstractItemView *list : lists) {
        KMail::MessageListSpacing::apply(list, extraHeight);
    }
}

void KMMainWidget::applyMessageListStripes()
{
    if (!mMessagePane) {
        return;
    }
    const bool striped = KMailSettings::self()->messageListStripes();
    const QList<QAbstractItemView *> lists = mMessagePane->findChildren<QAbstractItemView *>(u"messagealistview"_s);
    for (QAbstractItemView *list : lists) {
        list->setAlternatingRowColors(striped);
    }
}

void KMMainWidget::markMessageLists()
{
    if (!mMessagePane) {
        return;
    }
    const QList<QAbstractItemView *> lists = mMessagePane->findChildren<QAbstractItemView *>(u"messagealistview"_s);
    for (QAbstractItemView *list : lists) {
        KMail::AccentSelectionStyle::mark(list);
    }
}

void KMMainWidget::applySenderAvatars()
{
    if (!mMessagePane) {
        return;
    }
    const bool show = KMailSettings::self()->showSenderAvatars();
    const auto shape = static_cast<KMail::SenderAvatar::Shape>(KMailSettings::self()->senderAvatarShape());
    for (int i = 0; i < mMessagePane->count(); ++i) {
        QPointer<MessageList::Core::Widget> widget = qobject_cast<MessageList::Core::Widget *>(mMessagePane->widget(i));
        if (!widget || !widget->view()) {
            continue;
        }
        auto strip = KMail::SenderAvatarStrip::of(widget->view());
        if (!strip) {
            if (!show) {
                continue;
            }
            if (!mAddressBookPhotos) {
                mAddressBookPhotos = new KMail::AddressBookPhotos(this);
            }
            strip = KMail::SenderAvatarStrip::install(widget->view(), messageSender, mAddressBookPhotos);
            // Sent, Drafts and Outbox show whom the message went to.
            strip->setOutgoing([widget]() {
                return widget && widget->storageModel() && widget->storageModel()->containsOutboundMessages();
            });
        }
        strip->setShape(shape);
        strip->setVisible(show);
    }
}

void KMMainWidget::bindStatusFilters()
{
    if (!mMessageList || !mStatusFilters || !mSearchField) {
        return;
    }
    // A mail tab keeps its own filters, which are the folder's filter tab only while that mail tab shows the folder.
    if (mFilterTabMemory) {
        mFilterTabMemory->leaveFolder();
    }
    QWidget *row = mMessageList->searchRow();
    // The filters are the actions now, in the toolbars and the View menu; the rows keep the search field. The Classic
    // placement puts them back in the rows, and the row stays in its tab.
    const bool classic = classicSearch(mConfig);
    const QList<QWidget *> rows = mMessageList->searchRows();
    for (QWidget *each : rows) {
        KMail::StatusFilterActions::setInlineButtonsVisible(each, classic);
        KMail::SearchFieldActions::setInlineButtonsVisible(each, classic);
    }
    mStatusFilters->setSearchRow(row);
    mSearchFieldActions->setSearchRow(row);
    mSearchField->setSearchRow(classic ? nullptr : row);
    if (classic) {
        // The Classic row stays in its tab, so Show Search Toolbar shows and hides it there.
        const bool shown = !mSearchToolBar || mSearchToolBar->toolBarLayout().visible();
        for (QWidget *each : rows) {
            each->setVisible(shown);
        }
    }
    if (mFilterTabs) {
        mFilterTabs->setSearchRow(row);
    }
    if (mFilterTabMemory && mCurrentCollection.isValid() && mMessageList->currentFolder() == mCurrentCollection) {
        mFilterTabMemory->followFolder(mCurrentCollection.id());
    }
}

void KMMainWidget::restoreFilterTab()
{
    if (!mFilterTabMemory || !mCurrentCollection.isValid()) {
        return;
    }
    const Akonadi::Collection::Id folder = mCurrentCollection.id();
    // A locked search keeps its search and filters in every folder.
    if (mSearchFieldActions && mSearchFieldActions->lockSearch() && mSearchFieldActions->lockSearch()->isChecked()) {
        mFilterTabMemory->followFolder(folder);
        return;
    }
    QString folderReason;
    const QStringList types = mCurrentCollection.contentMimeTypes();
    if (!types.isEmpty() && !types.contains(KMime::Message::mimeType())) {
        folderReason = i18nc("@info:status why a filter tab cannot be used", "this folder holds only other folders");
    }
    const QString message = mFilterTabMemory->restoreFolder(folder, folderReason);
    if (!message.isEmpty()) {
        BroadcastStatus::instance()->setStatusMsg(message);
    }
}

void KMMainWidget::setupActions()
{
    // The search field, Lock search, the saved filters, and the status filters as actions, and the toolbars that show them (#237).
    mStatusFilters = new KMail::StatusFilterActions(actionCollection(), this);
    mSearchFieldActions = new KMail::SearchFieldActions(actionCollection(), this);
    mSearchField = new KMail::SearchFieldAction(this);
    actionCollection()->addAction(mSearchField->objectName(), mSearchField);
    {
        auto menu = new KActionMenu(QIcon::fromTheme(u"view-filter-symbolic"_s), i18nc("@title:menu", "Search and Filters"), this);
        menu->setPopupMode(QToolButton::InstantPopup);
        actionCollection()->addAction(u"view_status_filters"_s, menu);
        // Each toolbar's position, icon size, labels, and buttons are in its context menu and in Settings, their two places (#408).
        const auto addToolBarEntries = [this, menu](KMail::MessageListToolBarLayout::Kind kind, const QString &showText) {
            auto toggle = new KToggleAction(showText, this);
            actionCollection()->addAction(messageListToolBarToggle(kind), toggle);
            connect(toggle, &QAction::toggled, this, [this, kind](bool show) {
                KMail::MessageListToolBar *toolBar =
                    kind == KMail::MessageListToolBarLayout::Kind::Search ? mSearchToolBar.data() : mStatusFiltersToolBar.data();
                if (!toolBar) {
                    return;
                }
                KMail::MessageListToolBarLayout layout = toolBar->toolBarLayout();
                layout.setVisible(show);
                toolBar->applyLayout(layout);
                KConfigGroup group(mConfig, messageListToolBarGroup(kind));
                layout.save(group);
                group.sync();
                if (kind == KMail::MessageListToolBarLayout::Kind::Search) {
                    bindStatusFilters();
                }
                placeMessageListToolBars();
            });
            menu->addAction(toggle);
        };
        addToolBarEntries(KMail::MessageListToolBarLayout::Kind::Search, i18nc("@action:inmenu", "Show Search Toolbar"));
        // The one setting for the search field, also in Settings; it keeps the shortcut of messagelib's Show Quick Search Bar.
        if (QAction *searchToggle = actionCollection()->action(messageListToolBarToggle(KMail::MessageListToolBarLayout::Kind::Search))) {
            searchToggle->setToolTip(i18nc("@info:tooltip", "Show the search field above or below the message list"));
            actionCollection()->setDefaultShortcut(searchToggle, QKeySequence(Qt::CTRL | Qt::Key_H));
        }
        addToolBarEntries(KMail::MessageListToolBarLayout::Kind::StatusFilters, i18nc("@action:inmenu", "Show Status Filters Toolbar"));
        menu->addSeparator();
        auto tabsToggle = new KToggleAction(QIcon::fromTheme(u"tab-new-background-symbolic"_s), i18nc("@action:inmenu", "Show Filter Tabs"), this);
        tabsToggle->setToolTip(i18nc("@info:tooltip", "Tabs that set the status filters: All, Unread, Flagged, and With Attachments"));
        actionCollection()->addAction(u"view_filter_tabs"_s, tabsToggle);
        connect(tabsToggle, &QAction::toggled, this, [this](bool on) {
            if (!mFilterTabs) {
                return;
            }
            mFilterTabs->setOn(on);
            KConfigGroup group(mConfig, u"FilterTabs"_s);
            mFilterTabs->save(group);
            group.sync();
            placeMessageListToolBars();
        });
        menu->addAction(tabsToggle);
        auto saveAsTab = new QAction(QIcon::fromTheme(u"tab-new-symbolic"_s), i18nc("@action:inmenu", "Save Current Filter as Tab…"), this);
        saveAsTab->setToolTip(i18nc("@info:tooltip", "Keep the current search and status filters as a filter tab"));
        actionCollection()->addAction(u"view_filter_tabs_save"_s, saveAsTab);
        connect(saveAsTab, &QAction::triggered, this, [this]() {
            if (!mFilterTabs) {
                return;
            }
            // The tab is shown once saved, so the tabs are turned on.
            if (!mFilterTabs->isOn()) {
                if (auto toggle = actionCollection()->action(u"view_filter_tabs"_s)) {
                    toggle->setChecked(true);
                }
            }
            mFilterTabs->askSaveAsTab();
        });
        menu->addAction(saveAsTab);
        // Alt with Page Up and Page Down, so Ctrl with them stays with the mail tabs.
        const auto addStepEntry = [this, menu](const QString &name, const QString &icon, const QString &text, const QString &toolTip, Qt::Key key, bool next) {
            auto step = new QAction(QIcon::fromTheme(icon), text, this);
            step->setToolTip(toolTip);
            actionCollection()->addAction(name, step);
            actionCollection()->setDefaultShortcut(step, QKeySequence(Qt::ALT | key));
            connect(step, &QAction::triggered, this, [this, next]() {
                if (!mFilterTabs || !mFilterTabs->isOn()) {
                    return;
                }
                if (next) {
                    mFilterTabs->chooseNextTab();
                } else {
                    mFilterTabs->choosePreviousTab();
                }
            });
            menu->addAction(step);
        };
        addStepEntry(u"view_filter_tabs_next"_s,
                     u"go-next-view-symbolic"_s,
                     i18nc("@action:inmenu", "Next Filter Tab"),
                     i18nc("@info:tooltip", "Choose the filter tab after the current one"),
                     Qt::Key_PageDown,
                     true);
        addStepEntry(u"view_filter_tabs_previous"_s,
                     u"go-previous-view-symbolic"_s,
                     i18nc("@action:inmenu", "Previous Filter Tab"),
                     i18nc("@info:tooltip", "Choose the filter tab before the current one"),
                     Qt::Key_PageUp,
                     false);
        menu->addSeparator();
        auto classicToggle = new KToggleAction(i18nc("@action:inmenu", "Classic Search Row"), this);
        classicToggle->setToolTip(
            i18nc("@info:tooltip", "Show the search field, Lock Search, saved filters, and status buttons together above the list, as in KMail"));
        classicToggle->setChecked(classicSearch(mConfig));
        actionCollection()->addAction(u"view_classic_search"_s, classicToggle);
        connect(classicToggle, &QAction::toggled, this, [this](bool classic) {
            KConfigGroup group(mConfig, u"MessageListSearch"_s);
            group.writeEntry("Classic", classic);
            group.sync();
            bindStatusFilters();
            placeMessageListToolBars();
        });
        menu->addAction(classicToggle);
        menu->addSeparator();
        // Lock search and the saved filters leave the search field for here, and any toolbar they are added to.
        menu->addAction(mSearchFieldActions->lockSearch());
        menu->addAction(mSearchFieldActions->savedFilters());
        menu->addSeparator();
        const QList<QAction *> filters = mStatusFilters->actions();
        for (QAction *filter : filters) {
            menu->addAction(filter);
        }
    }
    createMessageListToolBars();
    bindStatusFilters();

    // Subfolders in columns, as in Yazi (#546); off by default.
    auto folderColumnsAction = new KToggleAction(i18nc("@action:inmenu", "Folder Columns"), this);
    folderColumnsAction->setToolTip(i18nc("@info:tooltip", "Open a folder's subfolders in columns beside the messages"));
    folderColumnsAction->setChecked(KConfigGroup(mConfig, u"FolderColumns"_s).readEntry("Enabled", false));
    actionCollection()->addAction(u"view_folder_columns"_s, folderColumnsAction);

    // Only the column with focus, in every feature (#562); Left and Right slide between them.
    auto oneColumnAction = new KToggleAction(i18nc("@action:inmenu", "One Column at a Time"), this);
    oneColumnAction->setToolTip(i18nc("@info:tooltip", "Show only the column you are in, in every feature, with the columns named above it"));
    oneColumnAction->setChecked(KMail::ColumnNavigator::oneAtATime());
    actionCollection()->addAction(u"view_one_column"_s, oneColumnAction);
    connect(oneColumnAction, &QAction::toggled, this, [](bool enabled) {
        KConfigGroup group = KMKernel::self()->config()->group(u"Navigation"_s);
        group.writeEntry("OneAtATime", enabled);
        group.sync();
        KMail::ColumnNavigator::setOneAtATime(enabled);
    });

    // The same, by itself while the window is narrow (#581).
    auto narrowAction = new KToggleAction(i18nc("@action:inmenu", "One Column When Narrow"), this);
    narrowAction->setToolTip(i18nc("@info:tooltip", "Show only the column you are in while the window is narrow, in every feature"));
    narrowAction->setChecked(KMail::ColumnNavigator::oneWhenNarrow());
    actionCollection()->addAction(u"view_one_column_narrow"_s, narrowAction);
    connect(narrowAction, &QAction::toggled, this, [](bool enabled) {
        KConfigGroup group = KMKernel::self()->config()->group(u"Navigation"_s);
        group.writeEntry("OneWhenNarrow", enabled);
        group.sync();
        KMail::ColumnNavigator::setOneWhenNarrow(enabled);
    });
    connect(folderColumnsAction, &QAction::toggled, this, [this](bool enabled) {
        KConfigGroup group(mConfig, u"FolderColumns"_s);
        group.writeEntry("Enabled", enabled);
        group.sync();
        if (mFolderColumns) {
            mFolderColumns->setOn(enabled);
        }
    });

    auto accordionAction = new QAction(i18nc("@action:inmenu", "Accordion Folder List"), this);
    accordionAction->setCheckable(true);
    accordionAction->setChecked(mFolderAccordion->isEnabled());
    actionCollection()->addAction(u"view_folder_accordion"_s, accordionAction);
    connect(accordionAction, &QAction::toggled, this, [this](bool enabled) {
        mFolderAccordion->setEnabled(enabled);
    });
    auto localSectionAction = new QAction(i18nc("@action:inmenu", "Show Local Folder Section"), this);
    localSectionAction->setCheckable(true);
    localSectionAction->setChecked(mFolderAccordion->localFoldersVisible());
    localSectionAction->setEnabled(mFolderAccordion->isEnabled());
    actionCollection()->addAction(u"view_local_folder_section"_s, localSectionAction);
    connect(accordionAction, &QAction::toggled, localSectionAction, &QAction::setEnabled);
    connect(localSectionAction, &QAction::toggled, this, [this](bool visible) {
        mFolderAccordion->setLocalFoldersVisible(visible);
    });
    const auto addSectionAction = [this, accordionAction](const QString &name, const QString &text, const char *id) {
        auto action = new KToggleAction(text, this);
        action->setChecked(mFolderAccordion->isSectionVisible(QLatin1StringView(id)));
        action->setEnabled(mFolderAccordion->isEnabled());
        actionCollection()->addAction(name, action);
        connect(accordionAction, &QAction::toggled, action, &QAction::setEnabled);
        connect(action, &QAction::toggled, this, [this, id](bool visible) {
            mFolderAccordion->setSectionVisible(QLatin1StringView(id), visible);
        });
    };
    addSectionAction(u"view_show_unified_section"_s, i18nc("@action:inmenu", "Show Unified Mailboxes Section"), KMail::FolderAccordion::unifiedSectionId);
    addSectionAction(u"view_show_snoozed_section"_s, i18nc("@action:inmenu", "Show Snoozed Section"), KMail::FolderAccordion::snoozedSectionId);

    auto folderListAction = new KToggleAction(i18nc("@action:inmenu", "Show Folder List"), this);
    folderListAction->setChecked(KMailSettings::self()->showFolderList());
    actionCollection()->addAction(u"view_show_folder_list"_s, folderListAction);
    connect(folderListAction, &QAction::toggled, this, [this](bool shown) {
        KMailSettings::self()->setShowFolderList(shown);
        KMailSettings::self()->save();
        applyFolderListVisibility();
    });
    auto previewAction = new KToggleAction(i18nc("@action:inmenu", "Show Message Preview Pane"), this);
    previewAction->setChecked(mReaderWindowActive);
    actionCollection()->addAction(u"view_show_message_preview"_s, previewAction);
    connect(previewAction, &QAction::toggled, this, [this](bool shown) {
        // Relaying out replaces the widgets and the GUI, so leave the menu that triggered this first.
        QMetaObject::invokeMethod(
            this,
            [this, shown]() {
                setMessagePreviewShown(shown);
            },
            Qt::QueuedConnection);
    });
    // Kontact's mail part has no KMMainWin to assign these.
    KMail::AreaShortcuts::assignDefaults(actionCollection());

    const QList<int> iconSizes = KMail::FolderIconSize::iconSizes();
    auto iconSizeAction = new KSelectAction(i18nc("@action:inmenu", "Folder Icon Size"), this);
    QStringList iconSizeItems;
    for (const int size : iconSizes) {
        iconSizeItems << (size == KMail::FolderIconSize::defaultIconSize ? i18nc("@item:inmenu icon size in pixels", "%1 px (default)", size)
                                                                         : i18nc("@item:inmenu icon size in pixels", "%1 px", size));
    }
    iconSizeAction->setItems(iconSizeItems);
    actionCollection()->addAction(u"view_folder_icon_size"_s, iconSizeAction);
    connect(iconSizeAction, &KSelectAction::indexTriggered, this, [this, iconSizes](int index) {
        KMail::FolderIconSize::save(mainFolderViewGroup(), iconSizes.at(index));
        applyFolderIconSize();
    });
    applyFolderIconSize();

    KMailPluginInterface::self()->setParentWidget(this);
    KMailPluginInterface::self()->createPluginInterface();
    mMsgActions = new KMail::MessageActions(actionCollection(), this);
    connect(mMsgActions, &KMail::MessageActions::archiveAgentAvailableChanged, this, &KMMainWidget::updateMessageActionsDelayed);
    mMsgActions->fillAkonadiStandardAction(mAkonadiStandardActionManager);
    mMsgActions->setMessageView(mMsgView);

    //----- File Menu
    mSaveAsAction = new QAction(QIcon::fromTheme(u"document-save"_s), i18n("Save &As…"), this);
    actionCollection()->addAction(u"file_save_as"_s, mSaveAsAction);
    connect(mSaveAsAction, &QAction::triggered, this, &KMMainWidget::slotSaveMsg);
    actionCollection()->setDefaultShortcuts(mSaveAsAction, KStandardShortcut::save());

    mOpenAction = KStandardActions::open(this, &KMMainWidget::slotOpenMsg, actionCollection());

    mOpenRecentMenu = new KRecentFilesMenu(this);
    actionCollection()->addAction(u"kmail_file_open_recent"_s, mOpenRecentMenu->menuAction());
    connect(mOpenRecentMenu, &KRecentFilesMenu::urlTriggered, this, &KMMainWidget::slotOpenRecentMessage);
    {
        auto action = new QAction(i18nc("@action", "&Expire All Folders"), this);
        actionCollection()->addAction(u"expire_all_folders"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotExpireAll);
    }
    {
        auto action = new QAction(QIcon::fromTheme(u"mail-receive"_s), i18n("Check &Mail"), this);
        actionCollection()->addAction(u"check_mail"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotCheckMail);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::CTRL | Qt::Key_L));
    }

    mAccountActionMenu = new KActionMenuAccount(this);
    mAccountActionMenu->setIcon(QIcon::fromTheme(u"mail-receive"_s));
    mAccountActionMenu->setText(i18n("Check Mail In"));
#if KMAIL_HAVE_ACTIVITY_SUPPORT
    mAccountActionMenu->setAccountActivitiesAbstract(ActivitiesManager::self()->accountActivities());
#endif

    mAccountActionMenu->setIconText(i18n("Check Mail"));
    mAccountActionMenu->setToolTip(i18nc("@info:tooltip", "Check Mail"));
    actionCollection()->addAction(u"check_mail_in"_s, mAccountActionMenu);
    connect(mAccountActionMenu, &KActionMenu::triggered, this, &KMMainWidget::slotCheckMail);

    mSendQueued = new QAction(QIcon::fromTheme(u"mail-send"_s), i18n("&Send Queued Messages"), this);
    actionCollection()->addAction(u"send_queued"_s, mSendQueued);
    connect(mSendQueued, &QAction::triggered, this, &KMMainWidget::slotSendQueued);
    {
        QAction *action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::ToggleWorkOffline);
        mAkonadiStandardActionManager->interceptAction(Akonadi::StandardActionManager::ToggleWorkOffline);
        action->setCheckable(false);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotOnlineStatus);
        action->setText(i18n("Online status (unknown)"));
    }

    mSendActionMenu = new KActionMenuTransport(this);
    mSendActionMenu->setIcon(QIcon::fromTheme(u"mail-send"_s));
    mSendActionMenu->setText(i18n("Send Queued Messages Via"));
#if KMAIL_HAVE_ACTIVITY_SUPPORT
    mSendActionMenu->setTransportActivitiesAbstract(ActivitiesManager::self()->transportActivities());
#endif
    actionCollection()->addAction(u"send_queued_via"_s, mSendActionMenu);

    connect(mSendActionMenu, &KActionMenuTransport::transportSelected, this, &KMMainWidget::slotSendQueuedVia);

    //----- Tools menu
    if (parent()->inherits("KMMainWin")) {
        auto action = new QAction(QIcon::fromTheme(u"x-office-address-book"_s), i18n("&Address Book"), this);
        actionCollection()->addAction(u"addressbook"_s, action);
        connect(action, &QAction::triggered, mLaunchExternalComponent, &KMLaunchExternalComponent::slotRunAddressBook);
        if (const QString exec = TextAddonsWidgets::ExecutableUtils::findExecutable(u"kaddressbook"_s); exec.isEmpty()) {
            action->setEnabled(false);
        }
    }

    {
        auto action = new QAction(QIcon::fromTheme(u"pgp-keys"_s), i18n("Certificate Manager"), this);
        actionCollection()->addAction(u"tools_start_certman"_s, action);
        connect(action, &QAction::triggered, mLaunchExternalComponent, &KMLaunchExternalComponent::slotStartCertManager);
        // disable action if no certman binary is around
        if (const QString exec = TextAddonsWidgets::ExecutableUtils::findExecutable(u"kleopatra"_s); exec.isEmpty()) {
            action->setEnabled(false);
        }
    }

    {
        auto action = new QAction(QIcon::fromTheme(u"document-import"_s), i18n("&Import Messages…"), this);
        actionCollection()->addAction(u"import"_s, action);
        connect(action, &QAction::triggered, mLaunchExternalComponent, &KMLaunchExternalComponent::slotImport);
        if (const QString exec = TextAddonsWidgets::ExecutableUtils::findExecutable(u"akonadiimportwizard"_s); exec.isEmpty()) {
            action->setEnabled(false);
        }
    }

    {
        if (kmkernel->allowToDebug()) {
            auto action = new QAction(i18nc("@action", "&Debug Sieve…"), this);
            actionCollection()->addAction(u"tools_debug_sieve"_s, action);
            connect(action, &QAction::triggered, this, &KMMainWidget::slotDebugSieve);
        }
    }

    {
        auto action = new QAction(i18nc("@action", "Filter &Log Viewer…"), this);
        actionCollection()->addAction(u"filter_log_viewer"_s, action);
        connect(action, &QAction::triggered, mLaunchExternalComponent, &KMLaunchExternalComponent::slotFilterLogViewer);
    }
    {
        auto action = new QAction(i18nc("@action", "Notification History…"), this);
        actionCollection()->addAction(u"notification_history"_s, action);
        connect(action, &QAction::triggered, mLaunchExternalComponent, &KMLaunchExternalComponent::slotShowNotificationHistory);
    }
    {
        auto action = new QAction(i18nc("@action", "&Import from another Email Client…"), this);
        actionCollection()->addAction(u"importWizard"_s, action);
        connect(action, &QAction::triggered, mLaunchExternalComponent, &KMLaunchExternalComponent::slotImportWizard);
    }
    if (KSieveCore::Util::allowOutOfOfficeSettings()) {
        auto action = new QAction(i18nc("@action", "Edit \"Out of Office\" Replies…"), this);
        actionCollection()->addAction(u"tools_edit_vacation"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotEditCurrentVacation);
    }

    connect(mMsgActions->configureAutomaticArchivingAction(),
            &QAction::triggered,
            mLaunchExternalComponent,
            &KMLaunchExternalComponent::slotConfigureAutomaticArchiving);
    connect(mMsgActions->delayedMessagesAction(), &QAction::triggered, mLaunchExternalComponent, &KMLaunchExternalComponent::slotConfigureSendLater);
    connect(mMsgActions->followupReminderMessagesAction(),
            &QAction::triggered,
            mLaunchExternalComponent,
            &KMLaunchExternalComponent::slotConfigureFollowupReminder);
    connect(mMsgActions->configureSnoozeAction(), &QAction::triggered, mLaunchExternalComponent, &KMLaunchExternalComponent::slotConfigureSnooze);

    {
        auto action = new QAction(i18nc("@action", "Expand All"), this);
        actionCollection()->addAction(u"expand_all"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotExpandAll);
    }
    {
        auto action = new QAction(i18nc("@action", "Collapse All"), this);
        actionCollection()->addAction(u"collapse_all"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotCollapseAll);
    }

    // Disable the standard action delete key shortcut.
    QAction *const standardDelAction = akonadiStandardAction(Akonadi::StandardActionManager::DeleteItems);
    standardDelAction->setShortcut(QKeySequence());

    //----- Edit Menu

    mDeleteAction = new QAction(QIcon::fromTheme(u"edit-delete"_s), i18nc("@action Hard delete, bypassing trash", "&Delete"), this);
    actionCollection()->addAction(u"delete"_s, mDeleteAction);
    connect(mDeleteAction, &QAction::triggered, this, &KMMainWidget::slotDeleteMessages);
    actionCollection()->setDefaultShortcut(mDeleteAction, QKeySequence(Qt::SHIFT | Qt::Key_Delete));

    mTrashThreadAction = new QAction(i18nc("@action", "M&ove Thread to Trash"), this);
    actionCollection()->addAction(u"move_thread_to_trash"_s, mTrashThreadAction);
    actionCollection()->setDefaultShortcut(mTrashThreadAction, QKeySequence(Qt::CTRL | Qt::Key_Delete));
    mTrashThreadAction->setIcon(QIcon::fromTheme(u"edit-delete"_s));
    KMail::Util::addQActionHelpText(mTrashThreadAction, i18n("Move thread to trashcan"));
    connect(mTrashThreadAction, &QAction::triggered, this, &KMMainWidget::slotTrashThread);

    mDeleteThreadAction = new QAction(QIcon::fromTheme(u"edit-delete-shred"_s), i18n("Delete T&hread"), this);
    actionCollection()->addAction(u"delete_thread"_s, mDeleteThreadAction);
    // Don't use new connect api.
    connect(mDeleteThreadAction, &QAction::triggered, this, [this]() {
        slotDeleteThread(!KMailSettings::self()->deleteMessageWithoutConfirmation());
    });
    actionCollection()->setDefaultShortcut(mDeleteThreadAction, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Delete));

#ifndef Q_OS_WIN
    mSearchMessages = new QAction(QIcon::fromTheme(u"edit-find-mail"_s), i18n("&Find Messages…"), this);
    actionCollection()->addAction(u"search_messages"_s, mSearchMessages);
    connect(mSearchMessages, &QAction::triggered, this, &KMMainWidget::slotRequestFullSearchFromQuickSearch);
    actionCollection()->setDefaultShortcut(mSearchMessages, QKeySequence(Qt::Key_S));
#endif

    {
        // Selection commands on the shown message list; remappable, no default shortcuts.
        auto selectThread = new QAction(i18nc("@action", "Select &Thread"), this);
        actionCollection()->addAction(u"select_thread"_s, selectThread);
        KMail::Util::addQActionHelpText(selectThread, i18n("Select every message in the current thread"));
        connect(selectThread, &QAction::triggered, this, [this]() {
            mMessageList->selectCurrentThread();
        });

        auto selectSimilar = new QAction(i18nc("@action", "Select &Similar Messages"), this);
        actionCollection()->addAction(u"select_similar"_s, selectSimilar);
        KMail::Util::addQActionHelpText(selectSimilar, i18n("Select every message with the same subject, ignoring Re: and Fwd:"));
        connect(selectSimilar, &QAction::triggered, this, [this]() {
            mMessageList->selectSimilar();
        });

        auto invertSelection = new QAction(i18nc("@action", "&Invert Selection"), this);
        actionCollection()->addAction(u"invert_selection"_s, invertSelection);
        KMail::Util::addQActionHelpText(invertSelection, i18n("Select the visible messages that are not selected, and deselect the others"));
        connect(invertSelection, &QAction::triggered, this, [this]() {
            mMessageList->invertSelection();
        });
    }

    mSelectAllMessages = new QAction(i18nc("@action", "Select &All Messages"), this);
    actionCollection()->addAction(u"mark_all_messages"_s, mSelectAllMessages);
    connect(mSelectAllMessages, &QAction::triggered, this, &KMMainWidget::slotSelectAllMessages);
    actionCollection()->setDefaultShortcut(mSelectAllMessages, QKeySequence(Qt::CTRL | Qt::Key_A));

    //----- Folder Menu

    mFolderMailingListPropertiesAction = new QAction(i18nc("@action", "&Mailing List Management…"), this);
    actionCollection()->addAction(u"folder_mailinglist_properties"_s, mFolderMailingListPropertiesAction);
    connect(mFolderMailingListPropertiesAction,
            &QAction::triggered,
            mManageShowCollectionProperties,
            &ManageShowCollectionProperties::slotFolderMailingListProperties);
    // mFolderMailingListPropertiesAction->setIcon(QIcon::fromTheme("document-properties-mailing-list"));

    mClearFolderCacheAction = new QAction(i18nc("@action", "&Clear Akonadi Cache…"), this);
    actionCollection()->addAction(u"folder_clear_akonadi_cache"_s, mClearFolderCacheAction);
    connect(mClearFolderCacheAction, &QAction::triggered, this, &KMMainWidget::slotClearFolder);

    {
        auto action = new QAction(i18nc("@action", "&Clear Akonadi Cache in This Folder and All its Subfolders"), this);
        actionCollection()->addAction(u"folder_clear_akonadi_cache_and_subfolders"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotClearFolderAndSubFolders);
    }

    mShowFolderShortcutDialogAction = new QAction(QIcon::fromTheme(u"configure-shortcuts"_s), i18n("&Assign Shortcut…"), this);
    actionCollection()->addAction(u"folder_shortcut_command"_s, mShowFolderShortcutDialogAction);
    connect(mShowFolderShortcutDialogAction,
            &QAction::triggered,
            mManageShowCollectionProperties,
            &ManageShowCollectionProperties::slotShowFolderShortcutDialog);
    // No .rc file places this action; it can be added from Configure Toolbars.
    // The folder menu's "expire_settings" action opens the expiry settings.
    mExpireFolderAction = new QAction(KMail::ExpireFolderAction::text(), this);
    mExpireFolderAction->setEnabled(false);
    actionCollection()->addAction(u"expire"_s, mExpireFolderAction);
    connect(mExpireFolderAction, &QAction::triggered, this, &KMMainWidget::slotExpireFolder);

    mAkonadiStandardActionManager->interceptAction(Akonadi::StandardMailActionManager::MoveToTrash);
    connect(mAkonadiStandardActionManager->action(Akonadi::StandardMailActionManager::MoveToTrash),
            &QAction::triggered,
            this,
            &KMMainWidget::slotTrashSelectedMessages);

    mAkonadiStandardActionManager->interceptAction(Akonadi::StandardMailActionManager::MoveAllToTrash);
    connect(mAkonadiStandardActionManager->action(Akonadi::StandardMailActionManager::MoveAllToTrash),
            &QAction::triggered,
            this,
            &KMMainWidget::slotEmptyFolder);

    mAkonadiStandardActionManager->interceptAction(Akonadi::StandardActionManager::DeleteCollections);
    connect(mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::DeleteCollections),
            &QAction::triggered,
            this,
            &KMMainWidget::slotRemoveFolder);

    // ### PORT ME: Add this to the context menu. Not possible right now because
    //              the context menu uses XMLGUI, and that would add the entry to
    //              all collection context menus
    mArchiveFolderAction = new QAction(i18nc("@action", "&Archive Folder…"), this);
    actionCollection()->addAction(u"archive_folder"_s, mArchiveFolderAction);
    connect(mArchiveFolderAction, &QAction::triggered, this, &KMMainWidget::slotArchiveFolder);

    mDisplayMessageFormatMenu = new DisplayMessageFormatActionMenu(this);
    connect(mDisplayMessageFormatMenu, &DisplayMessageFormatActionMenu::changeDisplayMessageFormat, this, &KMMainWidget::slotChangeDisplayMessageFormat);
    actionCollection()->addAction(u"display_format_message"_s, mDisplayMessageFormatMenu);

    mPreferHtmlLoadExtAction = new KToggleAction(i18nc("@action", "Load E&xternal References"), this);
    actionCollection()->addAction(u"prefer_html_external_refs"_s, mPreferHtmlLoadExtAction);
    connect(mPreferHtmlLoadExtAction, &KToggleAction::triggered, this, &KMMainWidget::slotOverrideHtmlLoadExt);

    {
        QAction *action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::CopyCollections);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::SHIFT | Qt::CTRL | Qt::Key_C));
    }
    {
        QAction *action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::Paste);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::SHIFT | Qt::CTRL | Qt::Key_V));
    }
    {
        QAction *action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::CopyItems);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::ALT | Qt::CTRL | Qt::Key_C));
    }
    {
        QAction *action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::CutItems);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::ALT | Qt::CTRL | Qt::Key_X));
    }

    {
        QAction *action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::CopyItemToMenu);
        action->setText(i18n("Copy Message To…"));
        action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::MoveItemToMenu);
        action->setText(i18n("Move Message To…"));
    }

    //----- Message Menu
    {
        auto action = new QAction(QIcon::fromTheme(u"mail-message-new"_s), i18n("&New Message…"), this);
        actionCollection()->addAction(u"new_message"_s, action);
        action->setIconText(i18nc("@action:intoolbar New Empty Message", "New"));
        connect(action, &QAction::triggered, this, &KMMainWidget::slotCompose);
        // do not set a New shortcut if kmail is a component
        if (kmkernel->xmlGuiInstanceName().isEmpty()) {
            actionCollection()->setDefaultShortcuts(action, KStandardShortcut::openNew());
        }
    }

    mTemplateMenu = new KActionMenu(QIcon::fromTheme(u"document-new"_s), i18n("Message From &Template"), actionCollection());
    mTemplateMenu->setPopupMode(QToolButton::DelayedPopup);
    actionCollection()->addAction(u"new_from_template"_s, mTemplateMenu);
    connect(mTemplateMenu->menu(), &QMenu::aboutToShow, this, &KMMainWidget::slotShowNewFromTemplate);
    connect(mTemplateMenu->menu(), &QMenu::triggered, this, &KMMainWidget::slotNewFromTemplate);

    mMessageNewList = new QAction(QIcon::fromTheme(u"mail-message-new-list"_s), i18n("New Message t&o Mailing-List…"), this);
    actionCollection()->addAction(u"post_message"_s, mMessageNewList);
    connect(mMessageNewList, &QAction::triggered, this, &KMMainWidget::slotPostToML);
    actionCollection()->setDefaultShortcut(mMessageNewList, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N));

    //----- Create filter actions
    mFilterMenu = new KActionMenu(QIcon::fromTheme(u"view-filter"_s), i18n("&Create Filter"), this);
    actionCollection()->addAction(u"create_filter"_s, mFilterMenu);
    connect(mFilterMenu, &QAction::triggered, this, &KMMainWidget::slotFilter);
    {
        auto action = new QAction(i18nc("@action", "Filter on &Subject…"), this);
        actionCollection()->addAction(u"subject_filter"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotSubjectFilter);
        mFilterMenu->addAction(action);
    }

    {
        auto action = new QAction(i18nc("@action", "Filter on &From…"), this);
        actionCollection()->addAction(u"from_filter"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotFromFilter);
        mFilterMenu->addAction(action);
    }
    {
        auto action = new QAction(i18nc("@action", "Filter on &To…"), this);
        actionCollection()->addAction(u"to_filter"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotToFilter);
        mFilterMenu->addAction(action);
    }
    {
        auto action = new QAction(i18nc("@action", "Filter on &Cc…"), this);
        actionCollection()->addAction(u"cc_filter"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotCcFilter);
        mFilterMenu->addAction(action);
    }
    mFilterMenu->addAction(mMsgActions->listFilterAction());

    mRestoreClosedMessageMenu = new HistoryClosedReaderMenu(this);
    actionCollection()->addAction(u"restore_closed_messageviewer"_s, mRestoreClosedMessageMenu);
    connect(mRestoreClosedMessageMenu, &HistoryClosedReaderMenu::openMessage, this, &KMMainWidget::slotRestoreClosedMessage);
    mRestoreClosedMessageMenu->createReOpenClosedAction();
    actionCollection()->addAction(u"restore_reopen_closed_messageviewer"_s, mRestoreClosedMessageMenu->reopenAction());

    //----- "Mark Thread" submenu
    mThreadStatusMenu = new KActionMenu(i18n("Mark &Thread"), this);
    actionCollection()->addAction(u"thread_status"_s, mThreadStatusMenu);

    mMarkThreadAsReadAction = new QAction(QIcon::fromTheme(u"mail-mark-read"_s), i18n("Mark Thread as &Read"), this);
    actionCollection()->addAction(u"thread_read"_s, mMarkThreadAsReadAction);
    connect(mMarkThreadAsReadAction, &QAction::triggered, this, &KMMainWidget::slotSetThreadStatusRead);
    KMail::Util::addQActionHelpText(mMarkThreadAsReadAction, i18n("Mark all messages in the selected thread as read"));
    mThreadStatusMenu->addAction(mMarkThreadAsReadAction);

    mMarkThreadAsUnreadAction = new QAction(QIcon::fromTheme(u"mail-mark-unread"_s), i18n("Mark Thread as &Unread"), this);
    actionCollection()->addAction(u"thread_unread"_s, mMarkThreadAsUnreadAction);
    connect(mMarkThreadAsUnreadAction, &QAction::triggered, this, &KMMainWidget::slotSetThreadStatusUnread);
    KMail::Util::addQActionHelpText(mMarkThreadAsUnreadAction, i18n("Mark all messages in the selected thread as unread"));
    mThreadStatusMenu->addAction(mMarkThreadAsUnreadAction);

    mThreadStatusMenu->addSeparator();

    //----- "Mark Thread" toggle actions
    mToggleThreadImportantAction = new KToggleAction(QIcon::fromTheme(u"mail-mark-important"_s), i18n("Mark Thread as &Important"), this);
    actionCollection()->addAction(u"thread_flag"_s, mToggleThreadImportantAction);
    connect(mToggleThreadImportantAction, &KToggleAction::triggered, this, &KMMainWidget::slotSetThreadStatusImportant);
    mToggleThreadImportantAction->setCheckedState(KGuiItem(i18nc("@action:button", "Remove &Important Thread Mark")));
    mThreadStatusMenu->addAction(mToggleThreadImportantAction);

    mToggleThreadToActAction = new KToggleAction(QIcon::fromTheme(u"mail-mark-task"_s), i18n("Mark Thread as &Action Item"), this);
    actionCollection()->addAction(u"thread_toact"_s, mToggleThreadToActAction);
    connect(mToggleThreadToActAction, &KToggleAction::triggered, this, &KMMainWidget::slotSetThreadStatusToAct);
    mToggleThreadToActAction->setCheckedState(KGuiItem(i18nc("@action:button", "Remove &Action Item Thread Mark")));
    mThreadStatusMenu->addAction(mToggleThreadToActAction);

    //------- "Watch and ignore thread" actions
    mWatchThreadAction = new KToggleAction(QIcon::fromTheme(u"mail-thread-watch"_s), i18n("&Watch Thread"), this);
    actionCollection()->addAction(u"thread_watched"_s, mWatchThreadAction);
    connect(mWatchThreadAction, &KToggleAction::triggered, this, &KMMainWidget::slotSetThreadStatusWatched);

    mIgnoreThreadAction = new KToggleAction(QIcon::fromTheme(u"mail-thread-ignored"_s), i18n("&Ignore Thread"), this);
    actionCollection()->addAction(u"thread_ignored"_s, mIgnoreThreadAction);
    connect(mIgnoreThreadAction, &KToggleAction::triggered, this, &KMMainWidget::slotSetThreadStatusIgnored);

    mThreadStatusMenu->addSeparator();
    mThreadStatusMenu->addAction(mWatchThreadAction);
    mThreadStatusMenu->addAction(mIgnoreThreadAction);

    mSaveAttachmentsAction = new QAction(QIcon::fromTheme(u"mail-attachment"_s), i18n("Save A&ttachments…"), this);
    actionCollection()->addAction(u"file_save_attachments"_s, mSaveAttachmentsAction);
    connect(mSaveAttachmentsAction, &QAction::triggered, this, &KMMainWidget::slotSaveAttachments);

    mDeleteAttachmentsAction = new QAction(QIcon::fromTheme(u"edit-delete"_s), i18nc("@action:inmenu", "Delete All Attachments"), this);
    actionCollection()->addAction(u"delete_all_attachments"_s, mDeleteAttachmentsAction);
    connect(mDeleteAttachmentsAction, &QAction::triggered, this, &KMMainWidget::slotDeleteAttachments);

    mMoveActionMenu = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::MoveItemToMenu);

    mCopyActionMenu = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::CopyItemToMenu);

    mCopyDecryptedActionMenu = new KActionMenu(i18n("Copy Decrypted To…"), this);
    actionCollection()->addAction(u"copy_decrypted_to_menu"_s, mCopyDecryptedActionMenu);
    connect(mCopyDecryptedActionMenu->menu(), &QMenu::triggered, this, &KMMainWidget::slotCopyDecryptedTo);

    mApplyAllFiltersAction = new QAction(QIcon::fromTheme(u"view-filter"_s), i18n("Appl&y All Filters"), this);
    actionCollection()->addAction(u"apply_filters"_s, mApplyAllFiltersAction);
    connect(mApplyAllFiltersAction, &QAction::triggered, this, &KMMainWidget::slotApplyFilters);
    actionCollection()->setDefaultShortcut(mApplyAllFiltersAction, QKeySequence(Qt::CTRL | Qt::Key_J));

    mApplyFilterActionsMenu = new KActionMenu(i18n("A&pply Filter"), this);
    actionCollection()->addAction(u"apply_filter_actions"_s, mApplyFilterActionsMenu);

    {
        auto action = new QAction(i18nc("View->", "&Expand Thread / Group"), this);
        actionCollection()->addAction(u"expand_thread"_s, action);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::Key_Period));
        KMail::Util::addQActionHelpText(action, i18n("Expand the current thread or group"));
        connect(action, &QAction::triggered, this, &KMMainWidget::slotExpandThread);
    }
    {
        auto action = new QAction(i18nc("View->", "&Collapse Thread / Group"), this);
        actionCollection()->addAction(u"collapse_thread"_s, action);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::Key_Comma));
        KMail::Util::addQActionHelpText(action, i18n("Collapse the current thread or group"));
        connect(action, &QAction::triggered, this, &KMMainWidget::slotCollapseThread);
    }
    {
        auto action = new QAction(i18nc("View->", "Ex&pand All Threads"), this);
        actionCollection()->addAction(u"expand_all_threads"_s, action);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::CTRL | Qt::Key_Period));
        KMail::Util::addQActionHelpText(action, i18n("Expand all threads in the current folder"));
        connect(action, &QAction::triggered, this, &KMMainWidget::slotExpandAllThreads);
    }
    {
        auto action = new QAction(i18nc("View->", "C&ollapse All Threads"), this);
        actionCollection()->addAction(u"collapse_all_threads"_s, action);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::CTRL | Qt::Key_Comma));
        KMail::Util::addQActionHelpText(action, i18n("Collapse all threads in the current folder"));
        connect(action, &QAction::triggered, this, &KMMainWidget::slotCollapseAllThreads);
    }

    auto dukeOfMonmoth = new QAction(i18nc("@action", "&Display Message"), this);
    actionCollection()->addAction(u"display_message"_s, dukeOfMonmoth);
    connect(dukeOfMonmoth, &QAction::triggered, this, &KMMainWidget::slotDisplayCurrentMessage);
    actionCollection()->setDefaultShortcuts(dukeOfMonmoth, QList<QKeySequence>{QKeySequence(Qt::Key_Enter), QKeySequence(Qt::Key_Return)});

    //----- Go Menu
    {
        auto action = new QAction(i18nc("@action", "&Next Message"), this);
        actionCollection()->addAction(u"go_next_message"_s, action);
        actionCollection()->setDefaultShortcuts(action, QList<QKeySequence>{QKeySequence(Qt::Key_N), QKeySequence(Qt::Key_Right)});
        KMail::Util::addQActionHelpText(action, i18n("Go to the next message"));
        connect(action, &QAction::triggered, this, &KMMainWidget::slotSelectNextMessage);
    }
    {
        auto action = new QAction(i18nc("@action", "Next &Unread Message"), this);
        actionCollection()->addAction(u"go_next_unread_message"_s, action);
        actionCollection()->setDefaultShortcuts(action, QList<QKeySequence>{QKeySequence(Qt::Key_Plus), QKeySequence(Qt::Key_Plus | Qt::KeypadModifier)});
        if (QApplication::isRightToLeft()) {
            action->setIcon(QIcon::fromTheme(u"go-previous"_s));
        } else {
            action->setIcon(QIcon::fromTheme(u"go-next"_s));
        }
        action->setIconText(i18nc("@action:inmenu Goto next unread message", "Next"));
        KMail::Util::addQActionHelpText(action, i18n("Go to the next unread message"));
        connect(action, &QAction::triggered, this, &KMMainWidget::slotSelectNextUnreadMessage);
    }
    {
        auto action = new QAction(i18nc("@action", "&Previous Message"), this);
        actionCollection()->addAction(u"go_prev_message"_s, action);
        KMail::Util::addQActionHelpText(action, i18n("Go to the previous message"));
        actionCollection()->setDefaultShortcuts(action, QList<QKeySequence>{QKeySequence(Qt::Key_P), QKeySequence(Qt::Key_Left)});
        connect(action, &QAction::triggered, this, &KMMainWidget::slotSelectPreviousMessage);
    }
    {
        auto action = new QAction(i18nc("@action", "Previous Unread &Message"), this);
        actionCollection()->addAction(u"go_prev_unread_message"_s, action);
        actionCollection()->setDefaultShortcuts(action, QList<QKeySequence>{QKeySequence(Qt::Key_Minus), QKeySequence(Qt::Key_Minus | Qt::KeypadModifier)});
        if (QApplication::isRightToLeft()) {
            action->setIcon(QIcon::fromTheme(u"go-next"_s));
        } else {
            action->setIcon(QIcon::fromTheme(u"go-previous"_s));
        }
        action->setIconText(i18nc("@action:inmenu Goto previous unread message.", "Previous"));
        KMail::Util::addQActionHelpText(action, i18n("Go to the previous unread message"));
        connect(action, &QAction::triggered, this, &KMMainWidget::slotSelectPreviousUnreadMessage);
    }
    for (const bool forward : {true, false}) {
        // Step between threads; in a flat list, between messages.
        auto action = new QAction(forward ? i18nc("@action", "Next T&hread") : i18nc("@action", "Previous Th&read"), this);
        actionCollection()->addAction(forward ? u"go_next_thread"_s : u"go_prev_thread"_s, action);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::ALT | (forward ? Qt::Key_Down : Qt::Key_Up)));
        KMail::Util::addQActionHelpText(action,
                                        forward ? i18n("Go to the first message of the next thread") : i18n("Go to the first message of the previous thread"));
        connect(action, &QAction::triggered, this, [this, forward]() {
            mMessageList->selectAdjacentThread(forward);
        });
    }
    {
        auto action = new QAction(i18nc("@action", "Next Unread &Folder"), this);
        actionCollection()->addAction(u"go_next_unread_folder"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotNextUnreadFolder);
        actionCollection()->setDefaultShortcuts(action,
                                                QList<QKeySequence>{QKeySequence(Qt::ALT | Qt::Key_Plus),
                                                                    QKeySequence(QKeyCombination(Qt::ALT, Qt::Key_Plus), QKeyCombination(Qt::KeypadModifier))});
        KMail::Util::addQActionHelpText(action, i18n("Go to the next folder with unread messages"));
    }
    {
        auto action = new QAction(i18nc("@action", "Previous Unread F&older"), this);
        actionCollection()->addAction(u"go_prev_unread_folder"_s, action);
        actionCollection()->setDefaultShortcuts(
            action,
            QList<QKeySequence>{QKeySequence(Qt::ALT | Qt::Key_Minus),
                                QKeySequence(QKeyCombination(Qt::ALT, Qt::Key_Minus), QKeyCombination(Qt::KeypadModifier))});
        KMail::Util::addQActionHelpText(action, i18n("Go to the previous folder with unread messages"));
        connect(action, &QAction::triggered, this, &KMMainWidget::slotPrevUnreadFolder);
    }
    {
        auto action = new QAction(i18nc("Go->", "Next Unread &Text"), this);
        actionCollection()->addAction(u"go_next_unread_text"_s, action);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::Key_Space));
        KMail::Util::addQActionHelpText(action, i18n("Go to the next unread text"));
        action->setWhatsThis(
            i18n("Scroll down current message. "
                 "If at end of current message, "
                 "go to next unread message."));
        connect(action, &QAction::triggered, this, &KMMainWidget::slotReadOn);
    }

    //----- Settings Menu
    {
        auto action = new QAction(QIcon::fromTheme(u"dialog-filters"_s), i18n("Configure &Filters…"), this);
        action->setMenuRole(QAction::NoRole); // do not move to application menu on OS X
        actionCollection()->addAction(u"filter"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotFilter);
    }
    {
        auto action = new QAction(i18nc("@action", "Manage &Sieve Scripts…"), this);
        actionCollection()->addAction(u"sieveFilters"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotManageSieveScripts);
    }
    {
        auto action = new QAction(QIcon::fromTheme(u"list-resource-add"_s), i18n("&Add Account…"), this);
        actionCollection()->addAction(u"accountWizard"_s, action);
        connect(action, &QAction::triggered, mLaunchExternalComponent, &KMLaunchExternalComponent::slotAccountWizard);
    }
    {
        mShowWhatsNews = new QAction(QIcon::fromTheme(u"kmail"_s), i18nc("@action:inmenu", "What's new"), this);
        actionCollection()->addAction(u"whatsnew"_s, mShowWhatsNews);
        connect(mShowWhatsNews, &QAction::triggered, this, &KMMainWidget::slotShowWhatsNews);
    }

    // ----- Standard Actions
    {
        auto action = new QAction(QIcon::fromTheme(u"preferences-desktop-notification"_s), i18n("Configure &Notifications…"), this);
        action->setMenuRole(QAction::NoRole); // do not move to application menu on OS X
        actionCollection()->addAction(u"kmail_configure_notifications"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotEditNotifications);
    }

    {
        auto action = new QAction(QIcon::fromTheme(u"configure"_s), i18n("&Configure KMail…"), this);
        action->setMenuRole(QAction::PreferencesRole); // this one should move to the application menu on OS X
        actionCollection()->addAction(u"kmail_configure_kmail"_s, action);
        connect(action, &QAction::triggered, kmkernel, &KMKernel::slotShowConfigurationDialog);
    }

    {
        mExpireConfigAction = new QAction(i18nc("@action", "Expire…"), this);
        actionCollection()->addAction(u"expire_settings"_s, mExpireConfigAction);
        connect(mExpireConfigAction, &QAction::triggered, mManageShowCollectionProperties, &ManageShowCollectionProperties::slotShowExpiryProperties);
    }

    {
        auto action = new QAction(QIcon::fromTheme(u"bookmark-new"_s), i18n("Add Favorite Folder…"), this);
        actionCollection()->addAction(u"add_favorite_folder"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotAddFavoriteFolder);
    }

    {
        mApplyAllFiltersFolderAction = new QAction(QIcon::fromTheme(u"view-filter"_s), i18n("Apply All Filters"), this);
        actionCollection()->addAction(u"apply_filters_folder"_s, mApplyAllFiltersFolderAction);
        connect(mApplyAllFiltersFolderAction, &QAction::triggered, this, [this] {
            slotApplyFiltersOnFolder(/* recursive */ false);
        });
    }

    {
        mApplyAllFiltersFolderRecursiveAction = new QAction(QIcon::fromTheme(u"view-filter"_s), i18n("Apply All Filters"), this);
        actionCollection()->addAction(u"apply_filters_folder_recursive"_s, mApplyAllFiltersFolderRecursiveAction);
        connect(mApplyAllFiltersFolderRecursiveAction, &QAction::triggered, this, [this] {
            slotApplyFiltersOnFolder(/* recursive */ true);
        });
    }

    {
        mApplyFilterFolderActionsMenu = new KActionMenu(i18n("Apply Filters on Folder"), this);
        actionCollection()->addAction(u"apply_filters_on_folder_actions"_s, mApplyFilterFolderActionsMenu);
    }

    {
        mApplyFilterFolderRecursiveActionsMenu = new KActionMenu(i18n("Apply Filters on Folder and All its Subfolders"), this);
        actionCollection()->addAction(u"apply_filters_on_folder_recursive_actions"_s, mApplyFilterFolderRecursiveActionsMenu);
    }

    {
        auto action = new QAction(QIcon::fromTheme(u"kontact"_s), i18n("Import/Export KMail Data…"), this);
        actionCollection()->addAction(u"kmail_export_data"_s, action);
        connect(action, &QAction::triggered, mLaunchExternalComponent, &KMLaunchExternalComponent::slotExportData);
    }

    {
        auto action = new QAction(QIcon::fromTheme(u"contact-new"_s), i18n("New AddressBook Contact…"), this);
        actionCollection()->addAction(u"kmail_new_addressbook_contact"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotCreateAddressBookContact);
    }

    QAction *undoAct = actionCollection()->addAction(u"kmail_undo"_s, KMKernel::self()->undoRedoManager()->undoStack()->createUndoAction(this));
    undoAct->setIcon(QIcon::fromTheme(u"edit-undo"_s));
    actionCollection()->setDefaultShortcuts(undoAct, KStandardShortcut::undo());
    connect(undoAct, &QAction::triggered, this, &KMMainWidget::slotUndo);

    QAction *redoAct = actionCollection()->addAction(u"kmail_redo"_s, KMKernel::self()->undoRedoManager()->undoStack()->createRedoAction(this));
    redoAct->setIcon(QIcon::fromTheme(u"edit-redo"_s));
    actionCollection()->setDefaultShortcuts(redoAct, KStandardShortcut::redo());
    connect(redoAct, &QAction::triggered, this, &KMMainWidget::slotRedo);

    mAccountSettings = new QAction(QIcon::fromTheme(u"configure"_s), i18n("Account &Settings"), this);
    actionCollection()->addAction(u"resource_settings"_s, mAccountSettings);
    connect(mAccountSettings, &QAction::triggered, this, &KMMainWidget::slotAccountSettings);

    mRestartAccountSettings = new QAction(QIcon::fromTheme(u"view-refresh"_s), i18n("Restart Account"), this);
    actionCollection()->addAction(u"resource_restart"_s, mRestartAccountSettings);
    connect(mRestartAccountSettings, &QAction::triggered, this, &KMMainWidget::slotRestartAccount);

    menutimer = new QTimer(this);
    menutimer->setObjectName(QLatin1StringView("menutimer"));
    menutimer->setSingleShot(true);
    connect(menutimer, &QTimer::timeout, this, &KMMainWidget::updateMessageActionsDelayed);
    connect(kmkernel->undoRedoManager()->undoStack(), &QUndoStack::undoTextChanged, this, &KMMainWidget::slotUpdateUndoText);
    connect(kmkernel->undoRedoManager()->undoStack(), &QUndoStack::redoTextChanged, this, &KMMainWidget::slotUpdateRedoText);

    updateMessageActions();
    updateFolderMenu();
    mTagActionManager = new KMail::TagActionManager(this, actionCollection(), mMsgActions, mGUIClient);
    mFolderShortcutActionManager = new KMail::FolderShortcutActionManager(this, actionCollection());

    {
        auto action = new QAction(i18nc("@action", "Copy Message to Folder"), this);
        actionCollection()->addAction(u"copy_message_to_folder"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotCopySelectedMessagesToFolder);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::Key_C));
    }
    {
        auto action = new QAction(QIcon::fromTheme(u"go-jump"_s), i18nc("@action", "Go to Folder…"), this);
        action->setToolTip(i18nc("@info:tooltip", "Search the folders and open one"));
        actionCollection()->addAction(u"jump_to_folder"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotJumpToFolder);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::Key_J));
    }
    {
        // h, j, k, and l move between and within the columns, as Left, Down, Up, and Right do.
        // Off by default: they replace single-key shortcuts such as J while a list has focus.
        auto action = new KToggleAction(i18nc("@action", "Vim-Style Navigation Keys"), this);
        const KConfigGroup navigation = KMKernel::self()->config()->group(u"Navigation"_s);
        KMail::ColumnNavigator::setLetters(navigation.readEntry("Letters", KMail::ColumnNavigator::defaultLetters()));
        // The tooltip names the letters in use, which Navigation Letters… changes (#560).
        const auto describeLetters = [action]() {
            const QString letters = KMail::ColumnNavigator::letters();
            action->setToolTip(i18nc("@info:tooltip, %1 to %4 are the keys for Left, Down, Up, and Right",
                                     "Use %1, %2, %3, and %4 like the arrow keys Left, Down, Up, and Right in every feature's columns",
                                     letters.at(0),
                                     letters.at(1),
                                     letters.at(2),
                                     letters.at(3)));
        };
        describeLetters();
        action->setChecked(navigation.readEntry("LetterKeys", false));
        actionCollection()->addAction(u"opus_letter_navigation"_s, action);
        connect(action, &QAction::toggled, this, [this](bool enabled) {
            KConfigGroup group = KMKernel::self()->config()->group(u"Navigation"_s);
            group.writeEntry("LetterKeys", enabled);
            group.sync();
            KMail::ColumnNavigator::setLetterKeys(enabled);
        });

        auto choose = new QAction(i18nc("@action", "Navigation Letters…"), this);
        choose->setToolTip(i18nc("@info:tooltip", "Choose the keys that act as the arrow keys when Vim-Style Navigation Keys is on"));
        actionCollection()->addAction(u"opus_navigation_letters"_s, choose);
        connect(choose, &QAction::triggered, this, [this, action, describeLetters]() {
            KMail::NavigationLettersDialog dialog(KMail::ColumnNavigator::letters(), this);
            if (dialog.exec() != QDialog::Accepted || !KMail::ColumnNavigator::setLetters(dialog.letters())) {
                return;
            }
            KConfigGroup group = KMKernel::self()->config()->group(u"Navigation"_s);
            group.writeEntry("Letters", KMail::ColumnNavigator::letters());
            group.sync();
            describeLetters();
            // Choosing letters is for using them.
            action->setChecked(true);
        });
    }
    // Folder roles of the current folder's account (docs/philosophy/design.md, "Folder roles and navigation").
    for (const KMail::FolderRoles::Role role : KMail::FolderRoles::allRoles()) {
        auto action = new QAction(QIcon::fromTheme(KMail::FolderRoles::iconName(role)), KMail::FolderRoles::name(role), this);
        static const QStringList names{u"go_to_inbox"_s, u"go_to_drafts"_s, u"go_to_sent"_s, u"go_to_archive"_s, u"go_to_junk"_s, u"go_to_trash"_s};
        actionCollection()->addAction(names.at(static_cast<int>(role)), action);
        action->setEnabled(false);
        connect(action, &QAction::triggered, this, [this, action]() {
            const Akonadi::Collection target = CommonKernel->collectionFromId(action->data().toLongLong());
            if (target.isValid()) {
                slotSelectCollectionFolder(target);
                mMessageList->focusView();
            }
        });
        mFolderRoleActions.append(action);
    }
    {
        auto action = new QAction(i18nc("@action", "Abort Current Operation"), this);
        actionCollection()->addAction(u"cancel"_s, action);
        connect(action, &QAction::triggered, ProgressManager::instance(), &KPIM::ProgressManager::slotAbortAll);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::Key_Escape));
    }
    {
        auto action = new QAction(i18nc("@action", "Focus on Next Folder"), this);
        actionCollection()->addAction(u"inc_current_folder"_s, action);
        connect(action, &QAction::triggered, mFolderTreeWidget->folderTreeView(), &FolderTreeView::slotFocusNextFolder);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::CTRL | Qt::Key_Right));
    }
    {
        auto action = new QAction(i18nc("@action", "Focus on Previous Folder"), this);
        actionCollection()->addAction(u"dec_current_folder"_s, action);
        connect(action, &QAction::triggered, mFolderTreeWidget->folderTreeView(), &FolderTreeView::slotFocusPrevFolder);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::CTRL | Qt::Key_Left));
    }
    {
        auto action = new QAction(i18nc("@action", "Select Folder with Focus"), this);
        actionCollection()->addAction(u"select_current_folder"_s, action);

        connect(action, &QAction::triggered, mFolderTreeWidget->folderTreeView(), &FolderTreeView::slotSelectFocusFolder);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::CTRL | Qt::Key_Space));
    }
    {
        auto action = new QAction(i18nc("@action", "Focus on First Folder"), this);
        actionCollection()->addAction(u"focus_first_folder"_s, action);
        connect(action, &QAction::triggered, mFolderTreeWidget->folderTreeView(), &FolderTreeView::slotFocusFirstFolder);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::CTRL | Qt::Key_Home));
    }
    {
        auto action = new QAction(i18nc("@action", "Focus on Last Folder"), this);
        actionCollection()->addAction(u"focus_last_folder"_s, action);
        connect(action, &QAction::triggered, mFolderTreeWidget->folderTreeView(), &FolderTreeView::slotFocusLastFolder);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::CTRL | Qt::Key_End));
    }
    {
        auto action = new QAction(i18nc("@action", "Focus on Next Message"), this);
        actionCollection()->addAction(u"inc_current_message"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotFocusOnNextMessage);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::ALT | Qt::Key_Right));
    }
    {
        auto action = new QAction(i18nc("@action", "Focus on Previous Message"), this);
        actionCollection()->addAction(u"dec_current_message"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotFocusOnPrevMessage);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::ALT | Qt::Key_Left));
    }
    {
        auto action = new QAction(i18nc("@action", "Select First Message"), this);
        actionCollection()->addAction(u"select_first_message"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotSelectFirstMessage);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::ALT | Qt::Key_Home));
    }
    {
        auto action = new QAction(i18nc("@action", "Select Last Message"), this);
        actionCollection()->addAction(u"select_last_message"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotSelectLastMessage);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::ALT | Qt::Key_End));
    }
    {
        auto action = new QAction(i18nc("@action", "Select Message with Focus"), this);
        actionCollection()->addAction(u"select_current_message"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotSelectFocusedMessage);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::ALT | Qt::Key_Space));
    }

    {
        mQuickSearchAction = new QAction(i18nc("@action", "Set Focus to Quick Search"), this);
        // If change shortcut change Panel::setQuickSearchClickMessage(…) message
        actionCollection()->setDefaultShortcut(mQuickSearchAction, QKeySequence(Qt::ALT | Qt::Key_Q));
        actionCollection()->addAction(u"focus_to_quickseach"_s, mQuickSearchAction);
        connect(mQuickSearchAction, &QAction::triggered, this, &KMMainWidget::slotFocusQuickSearch);
        updateQuickSearchLineText();
    }
    {
        auto action = new QAction(i18nc("@action", "Extend Selection to Previous Message"), this);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::SHIFT | Qt::Key_Left));
        actionCollection()->addAction(u"previous_message"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotExtendSelectionToPreviousMessage);
    }
    {
        auto action = new QAction(i18nc("@action", "Extend Selection to Next Message"), this);
        actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::SHIFT | Qt::Key_Right));
        actionCollection()->addAction(u"next_message"_s, action);
        connect(action, &QAction::triggered, this, &KMMainWidget::slotExtendSelectionToNextMessage);
    }

    {
        mMoveMsgToFolderAction = new QAction(i18nc("@action", "Move Message to Folder"), this);
        actionCollection()->setDefaultShortcut(mMoveMsgToFolderAction, QKeySequence(Qt::Key_M));
        actionCollection()->addAction(u"move_message_to_folder"_s, mMoveMsgToFolderAction);
        connect(mMoveMsgToFolderAction, &QAction::triggered, this, &KMMainWidget::slotMoveSelectedMessageToFolder);
    }

    mArchiveAction = new QAction(i18nc("@action", "Archive"), this);
    actionCollection()->addAction(u"archive_mails"_s, mArchiveAction);
    connect(mArchiveAction, &QAction::triggered, this, &KMMainWidget::slotArchiveMails);

    mMarkAllMessageAsReadAndInAllSubFolder = new QAction(i18nc("@action", "Mark All Messages As Read in This Folder and All its Subfolder"), this);
    mMarkAllMessageAsReadAndInAllSubFolder->setIcon(QIcon::fromTheme(u"mail-mark-read"_s));
    actionCollection()->addAction(u"markallmessagereadcurentfolderandsubfolder"_s, mMarkAllMessageAsReadAndInAllSubFolder);
    connect(mMarkAllMessageAsReadAndInAllSubFolder, &KToggleAction::triggered, this, &KMMainWidget::slotMarkAllMessageAsReadInCurrentFolderAndSubfolder);

    mRemoveDuplicateRecursiveAction = new QAction(i18nc("@action", "Remove Duplicates in This Folder and All its Subfolder"), this);
    actionCollection()->addAction(u"remove_duplicate_recursive"_s, mRemoveDuplicateRecursiveAction);
    connect(mRemoveDuplicateRecursiveAction, &KToggleAction::triggered, this, &KMMainWidget::slotRemoveDuplicateRecursive);

    {
        QList<QAction *> listActions;
        auto actSelect = new QAction(i18nc("@action", "Previous Selected Folder"), this); // TODO fix me i18n
        actionCollection()->setDefaultShortcut(actSelect, QKeySequence(Qt::CTRL | Qt::Key_Tab));
        actionCollection()->addAction(u"previous_folder"_s, actSelect);
        listActions.append(actSelect);

        connect(actSelect, &QAction::triggered, this, &KMMainWidget::undoSwitchFolder);

        actSelect = new QAction(i18nc("@action", "Next Selected Folder"), this); // TODO fix me i18n
        actionCollection()->addAction(u"next_folder"_s, actSelect);
        QKeyCombination combinationKeys(Qt::SHIFT, Qt::Key_Tab);
        actionCollection()->setDefaultShortcut(actSelect, QKeySequence(combinationKeys, QKeyCombination(Qt::CTRL)));
        connect(actSelect, &QAction::triggered, this, &KMMainWidget::redoSwitchFolder);
        listActions.append(actSelect);

        mCollectionSwitcherTreeViewManager->addActions(listActions);
    }
    auto manager = KColorSchemeManager::instance();
    actionCollection()->addAction(u"colorscheme_menu"_s, KColorSchemeMenu::createMenu(manager, this));
}

void KMMainWidget::redoSwitchFolder()
{
    mCollectionSwitcherTreeViewManager->selectBackward();
}

void KMMainWidget::undoSwitchFolder()
{
    mCollectionSwitcherTreeViewManager->selectForward();
}

void KMMainWidget::slotAddFavoriteFolder()
{
    if (!mFavoritesModel) {
        return;
    }
    QPointer<MailCommon::FolderSelectionDialog> dialog(selectFromAllFoldersDialog());
    dialog->setWindowTitle(i18nc("@title:window", "Add Favorite Folder"));
    if (dialog->exec() && dialog) {
        if (const Akonadi::Collection collection = dialog->selectedCollection(); collection.isValid()) {
            mFavoritesModel->addCollection(collection);
        }
    }
    delete dialog;
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotEditNotifications()
{
    QPointer<KMail::KMKnotify> notifyDlg = new KMail::KMKnotify(this);
    notifyDlg->exec();
    delete notifyDlg;
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotReadOn()
{
    if (!mMsgView) {
        return;
    }
    mMsgView->viewer()->atBottom();
}

void KMMainWidget::slotPageIsScrolledToBottom(bool isAtBottom)
{
    if (isAtBottom) {
        slotSelectNextUnreadMessage();
    } else {
        if (mMsgView) {
            mMsgView->viewer()->slotJumpDown();
        }
    }
}

void KMMainWidget::slotNextUnreadFolder()
{
    if (!mFolderTreeWidget) {
        return;
    }
    const Akonadi::Collection before = mCurrentCollection;
    mGoToFirstUnreadMessageInSelectedFolder = true;
    // Wraps around to the first folder when none follows.
    mFolderTreeWidget->folderTreeView()->selectNextUnreadFolder();
    mGoToFirstUnreadMessageInSelectedFolder = false;
    focusMessageListAfterFolderJump(before);
}

void KMMainWidget::focusMessageListAfterFolderJump(const Akonadi::Collection &before)
{
    // Continue reading where the unread mail is, not in the folder list.
    if (mCurrentCollection != before && mMessageList) {
        mMessageList->focusView();
    }
}

void KMMainWidget::slotPrevUnreadFolder()
{
    if (!mFolderTreeWidget) {
        return;
    }
    const Akonadi::Collection before = mCurrentCollection;
    mGoToFirstUnreadMessageInSelectedFolder = true;
    // Wraps around to the last folder when none comes before.
    mFolderTreeWidget->folderTreeView()->selectPrevUnreadFolder();
    mGoToFirstUnreadMessageInSelectedFolder = false;
    focusMessageListAfterFolderJump(before);
}

void KMMainWidget::slotExpandThread()
{
    mMessageList->setCurrentThreadExpanded(true);
}

void KMMainWidget::slotCollapseThread()
{
    mMessageList->setCurrentThreadExpanded(false);
}

void KMMainWidget::slotExpandAllThreads()
{
    // TODO: Make this asynchronous ? (if there is enough demand)
    const KCursorSaver saver(Qt::WaitCursor);
    mMessageList->setAllThreadsExpanded(true);
}

void KMMainWidget::slotCollapseAllThreads()
{
    const KCursorSaver saver(Qt::WaitCursor);
    mMessageList->setAllThreadsExpanded(false);
}

//-----------------------------------------------------------------------------
void KMMainWidget::updateMessageMenu()
{
    updateMessageActions();
}

void KMMainWidget::startUpdateMessageActionsTimer()
{
    // FIXME: This delay effectively CAN make the actions to be in an incoherent state
    //        Maybe we should mark actions as "dirty" here and check it in every action handler…
    updateMessageActions(true);

    menutimer->stop();
    menutimer->start(500ms);
}

void KMMainWidget::updateMessageActions(bool fast)
{
    const bool currentFolderSettingsIsValid = mCurrentFolderSettings && mCurrentFolderSettings->isValid();
    if (const auto stats = currentFolderSettingsIsValid ? mMessageList->selectionStats() : std::nullopt) {
        mMsgActions->setCurrentMessage(mMessageList->currentItem(), stats->selectedVisible);
    } else {
        mMsgActions->setCurrentMessage(Akonadi::Item());
    }

    if (!fast) {
        updateMessageActionsDelayed();
    }
}

void KMMainWidget::updateMessageActionsDelayed()
{
    int count;
    Akonadi::Item::List selectedVisibleItems;
    bool allSelectedBelongToSameThread = false;
    Akonadi::Item currentMessage;
    bool currentFolderSettingsIsValid = mCurrentFolderSettings && mCurrentFolderSettings->isValid();
    if (const auto stats = currentFolderSettingsIsValid ? mMessageList->selectionStats() : std::nullopt) {
        count = stats->selected.count();
        selectedVisibleItems = stats->selectedVisible;
        allSelectedBelongToSameThread = stats->allInOneThread;

        currentMessage = mMessageList->currentItem();
    } else {
        count = 0;
        currentMessage = Akonadi::Item();
    }

    mApplyFilterActionsMenu->setEnabled(currentFolderSettingsIsValid);
    mApplyFilterFolderRecursiveActionsMenu->setEnabled(currentFolderSettingsIsValid);

    //
    // Here we have:
    //
    // - A list of selected messages stored in selectedSernums.
    //   The selected messages might contain some invisible ones as a selected
    //   collapsed node "includes" all the children in the selection.
    // - A list of selected AND visible messages stored in selectedVisibleSernums.
    //   This list does not contain children of selected and collapsed nodes.
    //
    // Now, actions can operate on:
    // - Any set of messages
    //     These are called "mass actions" and are enabled whenever we have a message selected.
    //     In fact we should differentiate between actions that operate on visible selection
    //     and those that operate on the selection as a whole (without considering visibility)…
    // - A single thread
    //     These are called "thread actions" and are enabled whenever all the selected messages belong
    //     to the same thread. If the selection doesn't cover the whole thread then the action
    //     will act on the whole thread anyway (thus will silently extend the selection)
    // - A single message
    //     And we have two sub-cases:
    //     - The selection must contain exactly one message
    //       These actions can't ignore the hidden messages and thus must be disabled if
    //       the selection contains any.
    //     - The selection must contain exactly one visible message
    //       These actions will ignore the hidden message and thus can be enabled if
    //       the selection contains any.
    //

    const bool readOnly = currentFolderSettingsIsValid && (mCurrentFolderSettings->rights() & Akonadi::Collection::ReadOnly);
    // can we apply strictly single message actions ? (this is false if the whole selection contains more than one message)
    const bool single_actions = count == 1;
    // can we apply loosely single message actions ? (this is false if the VISIBLE selection contains more than one message)
    const bool singleVisibleMessageSelected = selectedVisibleItems.count() == 1;
    // can we apply "mass" actions to the selection ? (this is actually always true if the selection is non-empty)
    const bool mass_actions = count >= 1;
    // does the selection identify a single thread ?
    const bool thread_actions = mass_actions && allSelectedBelongToSameThread && mMessageList->isThreaded();
    // can we apply flags to the selected messages ?
    const bool flags_available = KMailSettings::self()->allowLocalFlags() || !(currentFolderSettingsIsValid ? readOnly : true);

    mThreadStatusMenu->setEnabled(thread_actions);
    // these need to be handled individually, the user might have them
    // in the toolbar
    mWatchThreadAction->setEnabled(thread_actions && flags_available);
    mIgnoreThreadAction->setEnabled(thread_actions && flags_available);
    mMarkThreadAsReadAction->setEnabled(thread_actions);
    mMarkThreadAsUnreadAction->setEnabled(thread_actions);
    mToggleThreadToActAction->setEnabled(thread_actions && flags_available);
    mToggleThreadImportantAction->setEnabled(thread_actions && flags_available);
    bool canDeleteMessages = currentFolderSettingsIsValid && (mCurrentFolderSettings->rights() & Akonadi::Collection::CanDeleteItem);

    mTrashThreadAction->setEnabled(thread_actions && canDeleteMessages);
    mDeleteThreadAction->setEnabled(thread_actions && canDeleteMessages);
    if (messageView() && messageView()->viewer() && messageView()->viewer()->headerStylePlugin()) {
        messageView()->viewer()->headerStylePlugin()->headerStyle()->setReadOnlyMessage(!canDeleteMessages);
    }

    if (currentMessage.isValid()) {
        MessageStatus status;
        status.setStatusFromFlags(currentMessage.flags());
        mTagActionManager->updateActionStates(count, mMessageList->currentItem());
        if (thread_actions) {
            mToggleThreadToActAction->setChecked(status.isToAct());
            mToggleThreadImportantAction->setChecked(status.isImportant());
            mWatchThreadAction->setChecked(status.isWatched());
            mIgnoreThreadAction->setChecked(status.isIgnored());
        }
    }

    mMoveActionMenu->setEnabled(mass_actions && canDeleteMessages);
    if (mMoveMsgToFolderAction) {
        mMoveMsgToFolderAction->setEnabled(mass_actions && canDeleteMessages);
    }
    // mCopyActionMenu->setEnabled( mass_actions );

    mDeleteAction->setEnabled(mass_actions && canDeleteMessages);

    mExpireConfigAction->setEnabled(canDeleteMessages && !MailCommon::Util::isVirtualCollection(mCurrentCollection));

    // folderIsTemplates() walks the whole identity list, so compute it once
    const bool isTemplatesFolder = CommonKernel->folderIsTemplates(mCurrentCollection);

    if (mMsgView) {
        mMsgView->findInMessageAction()->setEnabled(mass_actions && !isTemplatesFolder);
    }
    mMsgActions->forwardInlineAction()->setEnabled(mass_actions && !isTemplatesFolder);
    mMsgActions->forwardAttachedAction()->setEnabled(mass_actions && !isTemplatesFolder);
    mMsgActions->forwardMenu()->setEnabled(mass_actions && !isTemplatesFolder);

    mMsgActions->editAsNewAction()->setEnabled(single_actions);
    mMsgActions->newMessageFromTemplateAction()->setEnabled(single_actions && isTemplatesFolder);
    filterMenu()->setEnabled(single_actions);
    mMsgActions->redirectAction()->setEnabled(/*single_actions &&*/ mass_actions && !isTemplatesFolder);
    mMsgActions->newToRecipientsAction()->setEnabled(single_actions);

    if (auto menuCustom = mMsgActions->customTemplatesMenu()) {
        menuCustom->forwardActionMenu()->setEnabled(mass_actions);
        menuCustom->replyActionMenu()->setEnabled(single_actions);
        menuCustom->replyAllActionMenu()->setEnabled(single_actions);
    }

    // "Print" will act on the current message: it will ignore any hidden selection
    mMsgActions->printAction()->setEnabled(singleVisibleMessageSelected && mMsgView);
    // "Print preview" will act on the current message: it will ignore any hidden selection
    if (QAction *printPreviewAction = mMsgActions->printPreviewAction()) {
        printPreviewAction->setEnabled(singleVisibleMessageSelected && mMsgView);
    }

    // "View Source" will act on the current message: it will ignore any hidden selection
    if (mMsgView) {
        mMsgView->viewSourceAction()->setEnabled(singleVisibleMessageSelected);
        mMsgView->selectAllAction()->setEnabled(count);
    }
    MessageStatus status;
    status.setStatusFromFlags(currentMessage.flags());

    QList<QAction *> actionList;
    bool statusSendAgain = single_actions
        && ((currentMessage.isValid() && status.isSent()) || (currentMessage.isValid() && CommonKernel->folderIsSentMailFolder(mCurrentCollection)));
    if (statusSendAgain) {
        actionList << mMsgActions->sendAgainAction();
    } else if (single_actions) {
        actionList << mMsgActions->editAsNewAction();
    }
    actionList << mSaveAttachmentsAction << mDeleteAttachmentsAction;
    if (mMsgActions->archiveAgentAvailable() && mCurrentCollection.isValid()
        && FolderArchive::FolderArchiveUtil::resourceSupportArchiving(mCurrentCollection.resource())) {
        actionList << mArchiveAction;
    }
    mGUIClient->unplugActionList(u"messagelist_actionlist"_s);
    mGUIClient->plugActionList(u"messagelist_actionlist"_s, actionList);
    mMsgActions->sendAgainAction()->setEnabled(statusSendAgain);

    if (currentFolderSettingsIsValid) {
        updateMoveAction(mCurrentFolderSettings->statistics());
    } else {
        updateMoveAction(false);
    }

    const auto col = CommonKernel->collectionFromId(CommonKernel->outboxCollectionFolder().id());
    const bool nbMsgOutboxCollectionIsNotNull = (col.statistics().count() > 0);

    mSendQueued->setEnabled(nbMsgOutboxCollectionIsNotNull);
    mSendActionMenu->setEnabled(nbMsgOutboxCollectionIsNotNull);

    const bool newPostToMailingList = mCurrentFolderSettings && mCurrentFolderSettings->isMailingListEnabled();
    mMessageNewList->setEnabled(newPostToMailingList);

    slotUpdateOnlineStatus(static_cast<GlobalSettingsBase::EnumNetworkState::type>(KMailSettings::self()->networkState()));
    // Enable / disable all filters.
    for (QAction *filterAction : std::as_const(mFilterMenuActions)) {
        filterAction->setEnabled(count > 0);
    }

    mApplyAllFiltersAction->setEnabled(count);
    mApplyFilterActionsMenu->setEnabled(count);
    mSelectAllMessages->setEnabled(count);

    if (currentMessage.hasFlag(Akonadi::MessageFlags::Encrypted) || count > 1) {
        mCopyDecryptedActionMenu->setVisible(true);
        mCopyDecryptedActionMenu->menu()->clear();
        mAkonadiStandardActionManager->standardActionManager()->createActionFolderMenu(mCopyDecryptedActionMenu->menu(),
                                                                                       Akonadi::StandardActionManager::CopyItemToMenu);
    } else {
        mCopyDecryptedActionMenu->setVisible(false);
    }
}

void KMMainWidget::slotAkonadiStandardActionUpdated()
{
    if (mCollectionProperties) {
        if (mCurrentCollection.isValid()) {
            const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(mCurrentCollection.resource());

            mCollectionProperties->setEnabled(mCurrentFolderSettings && !mCurrentFolderSettings->isStructural()
                                              && (instance.status() != Akonadi::AgentInstance::Broken));
        } else {
            mCollectionProperties->setEnabled(false);
        }
        QList<QAction *> collectionProperties;
        if (mCollectionProperties->isEnabled()) {
            collectionProperties << mCollectionProperties;
        }
        mGUIClient->unplugActionList(u"akonadi_collection_collectionproperties_actionlist"_s);
        mGUIClient->plugActionList(u"akonadi_collection_collectionproperties_actionlist"_s, collectionProperties);
    }

    if (QAction *act = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::DeleteCollections)) {
        const bool folderWithContent = mCurrentFolderSettings && !mCurrentFolderSettings->isStructural();
        act->setEnabled(mCurrentFolderSettings && (mCurrentCollection.rights() & Collection::CanDeleteCollection) && !mCurrentFolderSettings->isSystemFolder()
                        && folderWithContent);
    }

    updateMoveAllToTrash();

    QList<QAction *> addToFavorite;
    QAction *actionAddToFavoriteCollections = akonadiStandardAction(Akonadi::StandardActionManager::AddToFavoriteCollections);
    if (actionAddToFavoriteCollections) {
        if (mEnableFavoriteFolderView && actionAddToFavoriteCollections->isEnabled()) {
            addToFavorite << actionAddToFavoriteCollections;
        }
        mGUIClient->unplugActionList(u"akonadi_collection_add_to_favorites_actionlist"_s);
        mGUIClient->plugActionList(u"akonadi_collection_add_to_favorites_actionlist"_s, addToFavorite);
    }

    QList<QAction *> syncActionList;
    QAction *actionSync = akonadiStandardAction(Akonadi::StandardActionManager::SynchronizeCollections);
    if (actionSync && actionSync->isEnabled()) {
        syncActionList << actionSync;
    }
    actionSync = akonadiStandardAction(Akonadi::StandardActionManager::SynchronizeCollectionsRecursive);
    if (actionSync && actionSync->isEnabled()) {
        syncActionList << actionSync;
    }
    mGUIClient->unplugActionList(u"akonadi_collection_sync_actionlist"_s);
    mGUIClient->plugActionList(u"akonadi_collection_sync_actionlist"_s, syncActionList);

    QList<QAction *> actionList;

    QAction *action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::CreateCollection);
    if (action && action->isEnabled()) {
        actionList << action;
    }

    action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::MoveCollectionToMenu);
    if (action && action->isEnabled()) {
        actionList << action;
    }

    action = mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::CopyCollectionToMenu);
    if (action && action->isEnabled()) {
        actionList << action;
    }
    mGUIClient->unplugActionList(u"akonadi_collection_move_copy_menu_actionlist"_s);
    mGUIClient->plugActionList(u"akonadi_collection_move_copy_menu_actionlist"_s, actionList);
}

void KMMainWidget::updateHtmlMenuEntry()
{
    if (mDisplayMessageFormatMenu && mPreferHtmlLoadExtAction) {
        // the visual ones only make sense if we are showing a message list
        const bool isEnabled = (mFolderTreeWidget && mFolderTreeWidget->folderTreeView()->currentFolder().isValid());

        mDisplayMessageFormatMenu->setEnabled(isEnabled);
        const bool useHtml = (mFolderDisplayFormatPreference == MessageViewer::Viewer::Html
                              || (mHtmlGlobalSetting && mFolderDisplayFormatPreference == MessageViewer::Viewer::UseGlobalSetting));
        mPreferHtmlLoadExtAction->setEnabled(isEnabled && useHtml);

        mDisplayMessageFormatMenu->setDisplayMessageFormat(mFolderDisplayFormatPreference);

        if (mFolderHtmlLoadExtPreference) {
            mPreferHtmlLoadExtAction->setChecked(true);
        } else {
            mPreferHtmlLoadExtAction->setChecked(mHtmlLoadExtGlobalSetting);
        }
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::updateFolderRoleActions()
{
    using KMail::FolderRoles::Role;
    const QAbstractItemModel *model = KMKernel::self()->collectionModel();
    const QModelIndex current = mCurrentCollection.isValid() ? Akonadi::EntityTreeModel::modelIndexForCollection(model, mCurrentCollection) : QModelIndex();
    const QModelIndex root = KMail::FolderRoles::accountRoot(current);
    const Akonadi::Collection account = root.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();

    // The account's configured folders: its identity's drafts and sent mail, its trash, and its archive.
    QHash<Role, Akonadi::Collection::Id> configured;
    if (account.isValid()) {
        const uint identityId = mCurrentFolderSettings ? mCurrentFolderSettings->identity() : 0;
        const KIdentityManagementCore::Identity &identity = kmkernel->identityManager()->identityForUoidOrDefault(identityId);
        bool ok = false;
        if (const Akonadi::Collection::Id drafts = identity.drafts().toLongLong(&ok); ok) {
            configured.insert(Role::Drafts, drafts);
        }
        if (const Akonadi::Collection::Id sent = identity.fcc().toLongLong(&ok); ok) {
            configured.insert(Role::Sent, sent);
        }
        if (const Akonadi::Collection trash = CommonKernel->trashCollectionFromResource(account); trash.isValid()) {
            configured.insert(Role::Trash, trash.id());
        }
        // The archive settings, as the folder archive manager reads them.
        const KConfig archiveConfig(FolderArchive::FolderArchiveUtil::configFileName());
        const QString archiveGroup = FolderArchive::FolderArchiveUtil::groupConfigPattern() + account.resource();
        if (archiveConfig.hasGroup(archiveGroup)) {
            const FolderArchiveAccountInfo archive(archiveConfig.group(archiveGroup));
            if (archive.enabled()) {
                configured.insert(Role::Archive, archive.archiveTopLevel());
            }
        }
    }

    mCurrentFolderIsJunk = false;
    for (const Role role : KMail::FolderRoles::allRoles()) {
        const Akonadi::Collection target = account.isValid() ? KMail::FolderRoles::find(model, root, role, configured) : Akonadi::Collection();
        if (role == Role::Junk && target.isValid() && target.id() == mCurrentCollection.id()) {
            mCurrentFolderIsJunk = true;
        }
        QAction *action = mFolderRoleActions.value(static_cast<int>(role));
        if (!action) {
            continue;
        }
        action->setData(target.isValid() ? target.id() : -1);
        action->setEnabled(target.isValid());
        const QString roleName = KMail::FolderRoles::name(role);
        if (target.isValid()) {
            action->setToolTip(
                i18nc("@info:tooltip %1 is a folder role such as Sent, %2 an account", "Open the %1 folder of %2", roleName, account.displayName()));
        } else if (!account.isValid()) {
            action->setToolTip(i18nc("@info:tooltip", "Open a folder of an account first"));
        } else if (role == Role::Drafts || role == Role::Sent) {
            action->setToolTip(i18nc("@info:tooltip %1 is a folder role", "This account has no %1 folder; choose one in the identity's settings", roleName));
        } else if (role == Role::Archive) {
            action->setToolTip(i18nc("@info:tooltip", "This account has no archive folder; set one up in the archive settings"));
        } else {
            action->setToolTip(i18nc("@info:tooltip %1 is a folder role", "This account has no %1 folder", roleName));
        }
    }
}

void KMMainWidget::updateFolderMenu()
{
    updateFolderRoleActions();
    if (!mFolderMailingListPropertiesAction) {
        return;
    }
    if (!CommonKernel->outboxCollectionFolder().isValid()) {
        QTimer::singleShot(1s, this, &KMMainWidget::updateFolderMenu);
        return;
    }

    const bool folderWithContent = mCurrentFolderSettings && !mCurrentFolderSettings->isStructural() && mCurrentFolderSettings->isValid();
    mFolderMailingListPropertiesAction->setEnabled(folderWithContent && !mCurrentFolderSettings->isSystemFolder());

    QList<QAction *> actionlist;
    if (mCurrentCollection.id() == CommonKernel->outboxCollectionFolder().id() && (mCurrentCollection).statistics().count() > 0) {
        qCDebug(KMAIL_LOG) << "Enabling send queued";
        mSendQueued->setEnabled(true);
        actionlist << mSendQueued;
    }
    //   if ( mCurrentCollection.id() != CommonKernel->trashCollectionFolder().id() ) {
    //     actionlist << mTrashAction;
    //   }
    mGUIClient->unplugActionList(u"outbox_folder_actionlist"_s);
    mGUIClient->plugActionList(u"outbox_folder_actionlist"_s, actionlist);
    actionlist.clear();

    if (mCurrentCollection.resource() == QLatin1StringView("akonadi_search_resource")) {
        mAkonadiStandardActionManager->action(Akonadi::StandardActionManager::DeleteCollections)->setText(i18n("&Delete Search"));
    }

    mArchiveFolderAction->setEnabled(mCurrentFolderSettings && folderWithContent);

    const bool isInTrashFolder = (mCurrentFolderSettings && CommonKernel->folderIsTrash(mCurrentCollection));
    QAction *moveToTrash = akonadiStandardAction(Akonadi::StandardMailActionManager::MoveToTrash);
    updateMoveAllToTrash();

    KMail::Util::setActionTrashOrDelete(moveToTrash, isInTrashFolder);

    mTrashThreadAction->setIcon(isInTrashFolder ? QIcon::fromTheme(u"edit-delete-shred"_s) : QIcon::fromTheme(u"edit-delete"_s));
    mTrashThreadAction->setText(isInTrashFolder ? i18n("Delete T&hread") : i18n("M&ove Thread to Trash"));
#ifndef Q_OS_WIN
    mSearchMessages->setText((mCurrentCollection.resource() == QLatin1StringView("akonadi_search_resource")) ? i18n("Edit Search…") : i18n("&Find Messages…"));
#endif

    mExpireConfigAction->setEnabled(mCurrentFolderSettings && !mCurrentFolderSettings->isStructural() && mCurrentFolderSettings->canDeleteMessages()
                                    && folderWithContent && !MailCommon::Util::isVirtualCollection(mCurrentCollection));
    mExpireFolderAction->setEnabled(mCurrentFolderSettings && KMail::ExpireFolderAction::canExpire(mCurrentCollection, mCurrentFolderSettings->count()));

    updateHtmlMenuEntry();

    mShowFolderShortcutDialogAction->setEnabled(folderWithContent);
    actionlist << akonadiStandardAction(Akonadi::StandardActionManager::ManageLocalSubscriptions);
    if (mCurrentCollection.parentCollection() != Akonadi::Collection::root()) {
        mGUIClient->unplugActionList(u"resource_settings"_s);
        mGUIClient->unplugActionList(u"resource_restart"_s);
    } else {
        mGUIClient->plugActionList(u"resource_settings"_s, {mAccountSettings});
        mGUIClient->plugActionList(u"resource_restart"_s, {mRestartAccountSettings});
    }

    mGUIClient->unplugActionList(u"collectionview_actionlist"_s);
    mGUIClient->plugActionList(u"collectionview_actionlist"_s, actionlist);

    mApplyAllFiltersFolderAction->setEnabled(folderWithContent);
    mApplyFilterFolderActionsMenu->setEnabled(folderWithContent);
    mApplyFilterFolderRecursiveActionsMenu->setEnabled(folderWithContent);
    for (auto a : std::as_const(mFilterFolderMenuActions)) {
        a->setEnabled(folderWithContent);
    }
    for (auto a : std::as_const(mFilterFolderMenuRecursiveActions)) {
        a->setEnabled(folderWithContent);
    }
    if (mCurrentCollection.resource() == QLatin1StringView("akonadi_unifiedmailbox_agent")) {
        mAccountSettings->setText(i18n("Configure Unified Mailbox"));
    } else {
        mAccountSettings->setText(i18n("Account &Settings"));
    }
}

void KMMainWidget::updateMoveAllToTrash()
{
    if (QAction *act = mAkonadiStandardActionManager->action(Akonadi::StandardMailActionManager::MoveAllToTrash)) {
        const bool folderWithContent = mCurrentFolderSettings && !mCurrentFolderSettings->isStructural();
        act->setEnabled(folderWithContent && (mCurrentFolderSettings->count() > 0) && mCurrentFolderSettings->canDeleteMessages());
        if (mCurrentFolderSettings && CommonKernel->folderIsTrash(mCurrentCollection)) {
            act->setText(i18n("E&mpty Trash"));
        } else if (mCurrentFolderSettings && mCurrentFolderIsJunk) {
            act->setText(i18nc("@action", "E&mpty Junk"));
        } else {
            act->setText(i18n("&Move All Messages to Trash"));
        }
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotShowWhatsNews()
{
    TextAddonsWidgets::WhatsNewNgDialog dlg(i18n("KMail"), this);
    dlg.setReleases(mReleasesInfo);
    dlg.exec();
}

void KMMainWidget::slotShowStartupFolder()
{
    connect(MailCommon::FilterManager::instance(), &FilterManager::filtersChanged, this, [this]() {
        initializeFilterActions(true);
    });
    // Plug various action lists. This can't be done in the constructor, as that is called before
    // the main window or Kontact calls createGUI().
    // This function however is called with a single shot timer.
    slotServerStateChanged(Akonadi::ServerManager::self()->state());
    mFolderShortcutActionManager->createActions();
    mTagActionManager->createActions();
    messageActions()->setupForwardingActionsList(mGUIClient);
    initializePluginActions();
}

void KMMainWidget::slotServerStateChanged(Akonadi::ServerManager::State state)
{
    disconnect(Akonadi::ServerManager::self(), &ServerManager::stateChanged, this, &KMMainWidget::slotServerStateChanged);
    if (state == Akonadi::ServerManager::Running) {
        initializeFilterActions(true);
    } else {
        connect(Akonadi::ServerManager::self(), &ServerManager::stateChanged, this, &KMMainWidget::slotServerStateChanged);
    }
}

QList<KActionCollection *> KMMainWidget::actionCollections() const
{
    return QList<KActionCollection *>() << actionCollection();
}

//-----------------------------------------------------------------------------
void KMMainWidget::slotUpdateUndoText(const QString &text)
{
    if (actionCollection()->action(u"kmail_undo"_s)) {
        QAction *act = actionCollection()->action(u"kmail_undo"_s);
        if (text.isEmpty()) {
            act->setText(i18n("&Undo"));
        } else {
            act->setText(i18n("&Undo: \"%1\"", text));
        }
    }
}

void KMMainWidget::slotUpdateRedoText(const QString &text)
{
    if (actionCollection()->action(u"kmail_redo"_s)) {
        QAction *act = actionCollection()->action(u"kmail_redo"_s);
        if (text.isEmpty()) {
            act->setText(i18n("&Redo"));
        } else {
            act->setText(i18n("&Redo: \"%1\"", text));
        }
    }
}

//-----------------------------------------------------------------------------
void KMMainWidget::clearFilterActions()
{
    if (mGUIClient->factory()) {
        if (!mFilterTBarActions.isEmpty()) {
            mGUIClient->unplugActionList(u"toolbar_filter_actions"_s);
        }
        if (!mFilterMenuActions.isEmpty()) {
            mGUIClient->unplugActionList(u"menu_filter_actions"_s);
        }
        if (!mFilterFolderMenuActions.isEmpty()) {
            mGUIClient->unplugActionList(u"menu_filter_folder_actions"_s);
        }
        if (!mFilterFolderMenuRecursiveActions.isEmpty()) {
            mGUIClient->unplugActionList(u"menu_filter_folder_recursive_actions"_s);
        }
    }

    for (QAction *a : std::as_const(mFilterMenuActions)) {
        actionCollection()->removeAction(a);
    }
    for (QAction *a : std::as_const(mFilterFolderMenuActions)) {
        actionCollection()->removeAction(a);
    }
    for (QAction *a : std::as_const(mFilterFolderMenuRecursiveActions)) {
        actionCollection()->removeAction(a);
    }

    mApplyFilterActionsMenu->menu()->clear();
    mApplyFilterFolderActionsMenu->menu()->clear();
    mApplyFilterFolderRecursiveActionsMenu->menu()->clear();
    mFilterTBarActions.clear();
    mFilterMenuActions.clear();
    mFilterFolderMenuActions.clear();
    mFilterFolderMenuRecursiveActions.clear();

    qDeleteAll(mFilterCommands);
    mFilterCommands.clear();
}

void KMMainWidget::clearPluginActions()
{
    KMailPluginInterface::self()->clearPluginActions(u"kmail"_s, mGUIClient);
}

void KMMainWidget::updateFolderSectionActions()
{
    if (!mFolderAccordion) {
        return;
    }
    const bool enabled = mFolderAccordion->isEnabled();
    QList<QAction *> accountActions;
    QHash<QString, QAction *> current;
    bool added = false;
    for (const auto &section : mFolderAccordion->sections()) {
        if (!section.id.startsWith(u"account:"_s)) {
            const auto name = section.id == QLatin1StringView(KMail::FolderAccordion::unifiedSectionId) ? u"view_show_unified_section"_s
                : section.id == QLatin1StringView(KMail::FolderAccordion::snoozedSectionId)             ? u"view_show_snoozed_section"_s
                                                                                                        : u"view_local_folder_section"_s;
            if (auto action = actionCollection()->action(name)) {
                const QSignalBlocker blocker(action);
                action->setChecked(section.visible);
            }
            continue;
        }
        QAction *action = mAccountSectionActions.take(section.id);
        if (!action) {
            added = true;
            action = new KToggleAction(this);
            // The collection ID keeps an assigned shortcut with the account across renames.
            actionCollection()->addAction(u"view_show_folder_section_"_s + QString(section.id).replace(u':', u'_'), action);
            const QString id = section.id;
            connect(action, &QAction::toggled, this, [this, id](bool visible) {
                mFolderAccordion->setSectionVisible(id, visible);
            });
        }
        action->setText(i18nc("@action:inmenu %1 is an account name", "Show %1 Section", section.name));
        action->setEnabled(enabled);
        {
            const QSignalBlocker blocker(action);
            action->setChecked(section.visible);
        }
        current.insert(section.id, action);
        accountActions.append(action);
    }
    // Accounts that were removed lose their actions.
    qDeleteAll(mAccountSectionActions);
    mAccountSectionActions = current;
    if (mGUIClient && mGUIClient->factory()) {
        mGUIClient->unplugActionList(u"view_account_sections"_s);
        mGUIClient->plugActionList(u"view_account_sections"_s, accountActions);
        if (added) {
            // Shortcuts the user assigned are applied only to actions that existed when the GUI was built.
            mGUIClient->factory()->refreshActionProperties();
        }
    }
}

void KMMainWidget::applyFolderListVisibility()
{
    QWidget *folderPane = mFolderViewSplitter ? static_cast<QWidget *>(mFolderViewSplitter) : mFolderTreeWidget;
    if (!folderPane) {
        return;
    }
    const bool shown = KMailSettings::self()->showFolderList();
    if (!shown && folderPane->isAncestorOf(QApplication::focusWidget())) {
        mMessageList->focusView();
    }
    // With one column at a time on, the navigator shows it when it is the column shown (#562).
    if (mColumnNavigator) {
        mColumnNavigator->setColumnVisible(folderPane, shown);
    } else {
        folderPane->setVisible(shown);
    }
}

void KMMainWidget::setMessagePreviewShown(bool shown)
{
    auto settings = KMailSettings::self();
    const int mode = settings->readerWindowMode();
    if (shown == (mode != KMailSettings::EnumReaderWindowMode::hide)) {
        return;
    }
    if (shown) {
        const int last = settings->lastShownReaderWindowMode();
        settings->setReaderWindowMode(last == KMailSettings::EnumReaderWindowMode::right ? KMailSettings::EnumReaderWindowMode::right
                                                                                         : KMailSettings::EnumReaderWindowMode::below);
    } else {
        settings->setLastShownReaderWindowMode(mode);
        settings->setReaderWindowMode(KMailSettings::EnumReaderWindowMode::hide);
    }
    settings->save();
    KMKernel::self()->slotConfigChanged();
}

void KMMainWidget::initializePluginActions()
{
    KMailPluginInterface::self()->initializePluginActions(u"kmail"_s, mGUIClient);
}

QAction *KMMainWidget::filterToAction(MailCommon::MailFilter *filter)
{
    const QString displayText = i18n("Filter %1", filter->name());
    QString icon = filter->icon();
    if (icon.isEmpty()) {
        icon = u"system-run"_s;
    }
    auto filterAction = new QAction(QIcon::fromTheme(icon), displayText, actionCollection());
    filterAction->setProperty("filter_id", filter->identifier());
    filterAction->setIconText(filter->toolbarName());

    // The shortcut configuration is done in the filter dialog.
    // The shortcut set in the shortcut dialog would not be saved back to
    // the filter settings correctly.
    actionCollection()->setShortcutsConfigurable(filterAction, false);

    return filterAction;
}

//-----------------------------------------------------------------------------
void KMMainWidget::initializeFilterActions(bool clearFilter)
{
    if (clearFilter) {
        clearFilterActions();
    }
    mApplyFilterActionsMenu->menu()->addAction(mApplyAllFiltersAction);
    mApplyFilterFolderActionsMenu->menu()->addAction(mApplyAllFiltersFolderAction);
    mApplyFilterFolderRecursiveActionsMenu->menu()->addAction(mApplyAllFiltersFolderRecursiveAction);
    bool addedSeparator = false;

    const QList<MailFilter *> lstFilters = MailCommon::FilterManager::instance()->filters();
    // qDebug() << " lstFilters " << lstFilters.count();
    for (MailFilter *filter : lstFilters) {
        if (!filter->isEmpty() && filter->configureShortcut() && filter->isEnabled()) {
            QString filterName = u"Filter %1"_s.arg(filter->name());
            filterName.replace(u' ', u'_');
            if (action(filterName)) {
                continue;
            }

            if (!addedSeparator) {
                QAction *a = mApplyFilterActionsMenu->menu()->addSeparator();
                mFilterMenuActions.append(a);
                a = mApplyFilterFolderActionsMenu->menu()->addSeparator();
                mFilterFolderMenuActions.append(a);
                a = mApplyFilterFolderRecursiveActionsMenu->menu()->addSeparator();
                mFilterFolderMenuRecursiveActions.append(a);
                addedSeparator = true;
            }

            auto filterCommand = new KMMetaFilterActionCommand(filter->identifier(), this);
            mFilterCommands.append(filterCommand);

            auto filterAction = filterToAction(filter);
            actionCollection()->addAction(filterName, filterAction);
            connect(filterAction, &QAction::triggered, filterCommand, &KMMetaFilterActionCommand::start);
            actionCollection()->setDefaultShortcut(filterAction, filter->shortcut());
            mApplyFilterActionsMenu->menu()->addAction(filterAction);
            mFilterMenuActions.append(filterAction);
            if (filter->configureToolbar()) {
                mFilterTBarActions.append(filterAction);
            }

            filterAction = filterToAction(filter);
            actionCollection()->addAction(filterName + u"___folder"_s, filterAction);
            connect(filterAction, &QAction::triggered, this, [this] {
                slotApplyFilterOnFolder(/* recursive */ false);
            });
            mApplyFilterFolderActionsMenu->menu()->addAction(filterAction);
            mFilterFolderMenuActions.append(filterAction);

            filterAction = filterToAction(filter);
            actionCollection()->addAction(filterName + u"___folder_recursive"_s, filterAction);
            connect(filterAction, &QAction::triggered, this, [this] {
                slotApplyFilterOnFolder(/* recursive */ true);
            });
            mApplyFilterFolderRecursiveActionsMenu->menu()->addAction(filterAction);
            mFilterFolderMenuRecursiveActions.append(filterAction);
        }
    }

    if (mGUIClient->factory()) {
        if (!mFilterMenuActions.isEmpty()) {
            mGUIClient->plugActionList(u"menu_filter_actions"_s, mFilterMenuActions);
        }
        if (!mFilterTBarActions.isEmpty()) {
            mFilterTBarActions.prepend(mToolbarActionSeparator);
            mGUIClient->plugActionList(u"toolbar_filter_actions"_s, mFilterTBarActions);
        }
        if (!mFilterFolderMenuActions.isEmpty()) {
            mGUIClient->plugActionList(u"menu_filter_folder_actions"_s, mFilterFolderMenuActions);
        }
        if (!mFilterFolderMenuRecursiveActions.isEmpty()) {
            mGUIClient->plugActionList(u"menu_filter_folder_recursive_actions"_s, mFilterFolderMenuRecursiveActions);
        }
    }

    // Our filters have changed, now enable/disable them
    updateMessageActions();
}

void KMMainWidget::updateFileMenu()
{
    const bool isEmpty = MailCommon::Util::agentInstances().isEmpty();
    actionCollection()->action(u"check_mail"_s)->setEnabled(!isEmpty);
    actionCollection()->action(u"check_mail_in"_s)->setEnabled(!isEmpty);
}

//-----------------------------------------------------------------------------
const KMMainWidget *KMMainWidget::mainWidgetList()
{
    // better safe than sorry; check whether the global static has already been destroyed
    if (!myMainWidget) {
        return nullptr;
    }
    return myMainWidget;
}

QSharedPointer<FolderSettings> KMMainWidget::currentFolder() const
{
    return mCurrentFolderSettings;
}

QAction *KMMainWidget::action(const QString &name)
{
    return mActionCollection->action(name);
}

KActionMenu *KMMainWidget::filterMenu() const
{
    return mFilterMenu;
}

KActionMenu *KMMainWidget::mailingListActionMenu() const
{
    return mMsgActions->mailingListActionMenu();
}

QAction *KMMainWidget::sendQueuedAction() const
{
    return mSendQueued;
}

KActionMenuTransport *KMMainWidget::sendQueueViaMenu() const
{
    return mSendActionMenu;
}

KMail::MessageActions *KMMainWidget::messageActions() const
{
    return mMsgActions;
}

//-----------------------------------------------------------------------------
QString KMMainWidget::overrideEncoding() const
{
    if (mMsgView) {
        return mMsgView->overrideEncoding();
    } else {
        return MessageCore::MessageCoreSettings::self()->overrideCharacterEncoding();
    }
}

void KMMainWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    mWasEverShown = true;
}

KActionCollection *KMMainWidget::actionCollection() const
{
    return mActionCollection;
}

void KMMainWidget::slotRequestFullSearchFromQuickSearch()
{
    // First, open the search window. If we are currently on a search folder,
    // the search associated with that will be loaded.
    if (!showSearchDialog()) {
        return;
    }

    assert(mSearchWinDlg);
    const KMail::FullSearchFromQuickSearch fullSearch = KMail::fullSearchFromQuickSearch(mMessageList->searchTerms(), QDate::currentDate());
    if (!fullSearch.pattern.isEmpty()) {
        qDebug() << " patternNew " << fullSearch.pattern.asString();
        mSearchWinDlg->addRulesToSearchPattern(fullSearch.pattern);
    }
    // Terms the full search cannot take are named rather than dropped.
    if (!fullSearch.leftOut.isEmpty()) {
        mSearchWinDlg->showNotice(KMail::leftOutTermsNotice(fullSearch.leftOut));
    }
}

void KMMainWidget::updateVacationScriptStatus(bool active, const QString &serverName)
{
    mVacationScriptIndicator->setVacationScriptActive(active, serverName);
    mVacationIndicatorActive = mVacationScriptIndicator->hasVacationScriptActive();
}

QWidget *KMMainWidget::vacationScriptIndicator() const
{
    return mVacationScriptIndicator;
}

QWidget *KMMainWidget::zoomLabelIndicator() const
{
    return mZoomLabelIndicator;
}

KMail::AccountColors *KMMainWidget::accountColors() const
{
    return mAccountColors;
}

FolderTreeView *KMMainWidget::folderTreeView() const
{
    return mFolderTreeWidget->folderTreeView();
}

KXMLGUIClient *KMMainWidget::guiClient() const
{
    return mGUIClient;
}

KMail::TagActionManager *KMMainWidget::tagActionManager() const
{
    return mTagActionManager;
}

KMail::FolderShortcutActionManager *KMMainWidget::folderShortcutActionManager() const
{
    return mFolderShortcutActionManager;
}

void KMMainWidget::slotMessageSelected(const Akonadi::Item &item)
{
    delete mShowBusySplashTimer;
    mShowBusySplashTimer = nullptr;
    if (mMsgView) {
        // The current selection was cleared, so we'll remove the previously
        // selected message from the preview pane
        if (!item.isValid()) {
            mMsgView->clear();
        } else {
            mShowBusySplashTimer = new QTimer(this);
            mShowBusySplashTimer->setSingleShot(true);
            connect(mShowBusySplashTimer, &QTimer::timeout, this, &KMMainWidget::slotShowBusySplash);
            mShowBusySplashTimer->start(1s);

            Akonadi::ItemFetchJob *itemFetchJob = mMsgView->viewer()->createFetchJob(item);
            if (mCurrentCollection.isValid()) {
                const QString resource = mCurrentCollection.resource();
                itemFetchJob->setProperty("_resource", QVariant::fromValue(resource));
                connect(itemFetchJob, &ItemFetchJob::itemsReceived, this, &KMMainWidget::itemsReceived);
                connect(itemFetchJob, &Akonadi::ItemFetchJob::result, this, &KMMainWidget::itemsFetchDone);
            } else {
                qCWarning(KMAIL_LOG) << " mCurrentCollection is not valid it's a bug";
            }
        }
    }
}

void KMMainWidget::itemsReceived(const Akonadi::Item::List &list)
{
    // qCDebug(KMAIL_LOG) << " list count  " << list.count();
    // Q_ASSERT(list.size() == 1);
    delete mShowBusySplashTimer;
    mShowBusySplashTimer = nullptr;

    if (!mMsgView) {
        return;
    }

    if (list.isEmpty()) {
        return;
    }
    Item item = list.first();

    if (mMessageList) {
        mMessageList->widget()->show();

        if (mMessageList->currentItem() != item) {
            // The user has selected another email already, so don't render this one.
            // Mark it as read, though, if the user settings say so.
            if (MessageViewer::MessageViewerSettings::self()->delayedMarkAsRead() && MessageViewer::MessageViewerSettings::self()->delayedMarkTime() == 0) {
                item.setFlag(Akonadi::MessageFlags::Seen);
                auto modifyJob = new Akonadi::ItemModifyJob(item, this);
                modifyJob->disableRevisionCheck();
                modifyJob->setIgnorePayload(true);
            }
            return;
        }
    }

    Akonadi::Item copyItem(item);
    if (mCurrentCollection.isValid()) {
        copyItem.setParentCollection(mCurrentCollection);
    }

    mMsgView->setMessage(copyItem);
    assignLoadExternalReference();
    mMsgView->setDecryptMessageOverwrite(false);
    mMsgActions->setCurrentMessage(copyItem);
}

void KMMainWidget::itemsFetchDone(KJob *job)
{
    delete mShowBusySplashTimer;
    mShowBusySplashTimer = nullptr;
    if (job->error()) {
        // Unfortunately job->error() is Job::Unknown in many cases.
        // (see JobPrivate::handleResponse in akonadi/job.cpp)
        // So we show the "offline" page after checking the resource status.
        qCDebug(KMAIL_LOG) << job->error() << job->errorString();

        const QString resource = job->property("_resource").toString();
        if (const Akonadi::AgentInstance agentInstance = Akonadi::AgentManager::self()->instance(resource); !agentInstance.isOnline()) {
            // The resource is offline
            mMessageList->widget()->show();
            if (mMsgView) {
                mMsgView->viewer()->enableMessageDisplay();
                mMsgView->clear(true);
                if (kmkernel->isOffline()) {
                    showOfflinePage();
                } else {
                    showResourceOfflinePage();
                }
            }
        } else {
            // Some other error
            showMessageActivities(job->errorString());
        }
    }
}

QAction *KMMainWidget::akonadiStandardAction(Akonadi::StandardActionManager::Type type) const
{
    return mAkonadiStandardActionManager->action(type);
}

QAction *KMMainWidget::akonadiStandardAction(Akonadi::StandardMailActionManager::Type type) const
{
    return mAkonadiStandardActionManager->action(type);
}

StandardMailActionManager *KMMainWidget::standardMailActionManager() const
{
    return mAkonadiStandardActionManager;
}

void KMMainWidget::slotRemoveDuplicates()
{
    auto job = new RemoveDuplicateMailJob(mFolderTreeWidget->folderTreeView()->selectionModel(), this, this);
    job->start();
}

void KMMainWidget::slotAccountSettings()
{
    if (!mCurrentCollection.isValid() || mCurrentCollection.parentCollection() != Akonadi::Collection::root()) {
        return;
    }

    auto instance = Akonadi::AgentManager::self()->instance(mCurrentCollection.resource());
    if (!instance.isValid()) {
        return;
    }

    AgentConfigurationDialog dlg(instance, this);
    dlg.exec();
}

void KMMainWidget::slotRestartAccount()
{
    if (!mCurrentCollection.isValid() || mCurrentCollection.parentCollection() != Akonadi::Collection::root()) {
        return;
    }

    auto instance = Akonadi::AgentManager::self()->instance(mCurrentCollection.resource());
    if (!instance.isValid()) {
        return;
    }

    instance.restart();
}

void KMMainWidget::savePaneSelection()
{
    if (mMessageList) {
        mMessageList->saveCurrentSelection();
    }
}

void KMMainWidget::updatePaneTagComboBox()
{
    if (mMessageList) {
        mMessageList->reloadTags();
    }
}

void KMMainWidget::slotCreateAddressBookContact()
{
    auto job = new CreateNewContactJob(this);
    job->start();
}

void KMMainWidget::slotOpenRecentMessage(const QUrl &url)
{
    auto openCommand = new KMOpenMsgCommand(this, url, overrideEncoding(), this);
    openCommand->start();
}

void KMMainWidget::addRecentFile(const QUrl &url)
{
    mOpenRecentMenu->addUrl(url);
}

void KMMainWidget::slotMoveMessageToTrash()
{
    if (messageView() && messageView()->viewer() && mCurrentCollection.isValid()) {
        auto command = new KMTrashMsgCommand(mCurrentCollection, messageView()->viewer()->messageItem(), -1);
        command->start();
    }
}

void KMMainWidget::slotArchiveMails()
{
    if (mCurrentCollection.isValid()) {
        const Akonadi::Item::List selectedMessages = mMessageList->selectedItems();
        KMKernel::self()->folderArchiveManager()->setArchiveItems(selectedMessages, mCurrentCollection.resource());
    }
}

void KMMainWidget::updateQuickSearchLineText()
{
    // If change shortcut
    mMessageList->setSearchPlaceholder(
        i18nc("Show shortcut for focus quick search. Don't change it", "Search… <%1>", mQuickSearchAction->shortcut().toString(QKeySequence::NativeText)));
}

void KMMainWidget::slotChangeDisplayMessageFormat(MessageViewer::Viewer::DisplayFormatMessage format)
{
    if (format == MessageViewer::Viewer::Html) {
        const int result = KMessageBox::warningContinueCancel(this,
                                                              // the warning text is taken from configuredialog.cpp:
                                                              i18n("Use of HTML in mail will make you more vulnerable to "
                                                                   "\"spam\" and may increase the likelihood that your system will be "
                                                                   "compromised by other present and anticipated security exploits."),
                                                              i18nc("@title:window", "Security Warning"),
                                                              KGuiItem(i18nc("@action:button", "Use HTML")),
                                                              KStandardGuiItem::cancel(),
                                                              u"OverrideHtmlWarning"_s,
                                                              KMessageBox::Option());
        if (result == KMessageBox::Cancel) {
            mDisplayMessageFormatMenu->setDisplayMessageFormat(MessageViewer::Viewer::Text);
            return;
        }
    }
    mFolderDisplayFormatPreference = format;

    // Update mPrefererHtmlLoadExtAction
    const bool useHtml = (mFolderDisplayFormatPreference == MessageViewer::Viewer::Html
                          || (mHtmlGlobalSetting && mFolderDisplayFormatPreference == MessageViewer::Viewer::UseGlobalSetting));
    mPreferHtmlLoadExtAction->setEnabled(useHtml);

    if (mMsgView) {
        mMsgView->setDisplayFormatMessageOverwrite(mFolderDisplayFormatPreference);
        mMsgView->update(true);
    }
    writeFolderConfig();
}

void KMMainWidget::populateMessageListStatusFilterCombo()
{
    mMessageList->reloadStatusFilters();
}

void KMMainWidget::slotCollectionRemoved(const Akonadi::Collection &col)
{
    if (mFavoritesModel) {
        mFavoritesModel->removeCollection(col);
    }
    if (mFilterTabMemory) {
        mFilterTabMemory->forgetFolder(col.id());
    }
}

void KMMainWidget::slotMarkAllMessageAsReadInCurrentFolderAndSubfolder()
{
    if (mCurrentCollection.isValid()) {
        auto job = new MarkAllMessagesAsReadInFolderAndSubFolderJob(this);
        job->setTopLevelCollection(mCurrentCollection);
        job->start();
    }
}

void KMMainWidget::slotRemoveDuplicateRecursive()
{
    if (mCurrentCollection.isValid()) {
        auto job = new RemoveDuplicateMessageInFolderAndSubFolderJob(this, this);
        job->setTopLevelCollection(mCurrentCollection);
        job->start();
    }
}

void KMMainWidget::slotUpdateConfig()
{
    updateDisplayFormatMessage();
}

void KMMainWidget::slotRedirectCurrentMessage()
{
    if (messageView() && messageView()->viewer()) {
        const Akonadi::Item currentItem = messageView()->viewer()->messageItem();
        if (!currentItem.hasPayload<std::shared_ptr<KMime::Message>>()) {
            return;
        }
        auto command = new KMRedirectCommand(this, currentItem);
        command->start();
    }
}

void KMMainWidget::replyMessageTo(const Akonadi::Item &item, bool replyToAll)
{
    replyMessage(item, replyToAll ? MessageComposer::ReplyAll : MessageComposer::ReplyAuthor);
}

void KMMainWidget::replyMessage(const Akonadi::Item &item, MessageComposer::ReplyStrategy strategy, const QString &selection, const QString &templateName)
{
    auto command = new KMReplyCommand(this, item, strategy, selection, false, templateName);
    command->setReplyAsHtml(mMsgView ? mMsgView->htmlMail() : false);
    command->start();
}

void KMMainWidget::slotReplyMessageTo(const std::shared_ptr<KMime::Message> &message, bool replyToAll)
{
    Akonadi::Item item;

    item.setPayload<std::shared_ptr<KMime::Message>>(message);
    item.setMimeType(KMime::Message::mimeType());
    replyMessageTo(item, replyToAll);
}

void KMMainWidget::showMessageActivities(const QString &str)
{
    BroadcastStatus::instance()->setStatusMsg(str);
}

void KMMainWidget::slotCopyDecryptedTo(QAction *action)
{
    if (action) {
        const auto index = action->data().toModelIndex();
        const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();

        auto command = new KMCopyDecryptedCommand(collection, mMessageList->selectedItems());
        command->start();
    }
}

void KMMainWidget::slotSetFocusToViewer()
{
    if (messageView() && messageView()->viewer()) {
        messageView()->viewer()->setFocus();
    }
}

void KMMainWidget::setShowStatusBarMessage(const QString &msg)
{
    if (mCurrentStatusBar) {
        mCurrentStatusBar->showMessage(msg);
    }
}

void KMMainWidget::setupUnifiedMailboxChecker()
{
    if (!KMailSettings::self()->askEnableUnifiedMailboxes()) {
        return;
    }

    const auto ask = [this]() {
        if (!KMailSettings::self()->askEnableUnifiedMailboxes()) {
            return;
        }

        if (kmkernel->accounts().count() <= 1) {
            return;
        }

        KMailSettings::self()->setAskEnableUnifiedMailboxes(false);

        const auto service = Akonadi::ServerManager::self()->agentServiceName(Akonadi::ServerManager::Agent, u"akonadi_unifiedmailbox_agent"_s);
        QDBusInterface iface(service, u"/"_s, u"org.freedesktop.Akonadi.UnifiedMailboxAgent"_s, QDBusConnection::sessionBus(), this);
        if (!iface.isValid()) {
            return;
        }

        QDBusReply<bool> reply = iface.call(u"enabledAgent"_s);
        if (!reply.isValid() || bool(reply)) {
            return;
        }

        const auto answer = KMessageBox::questionTwoActions(
            this,
            i18n("You have more than one email account set up.\nDo you want to enable the Unified Mailbox feature to "
                 "show unified content of your inbox, sent and drafts folders?\n"
                 "You can configure unified mailboxes, create custom ones or\ndisable the feature completely in KMail's Plugin settings."),
            i18n("Enable Unified Mailboxes?"),
            KGuiItem(i18nc("@action:button", "Enable Unified Mailboxes"), u"dialog-ok"_s),
            KGuiItem(i18nc("@action:button", "Cancel"), u"dialog-cancel"_s));
        if (answer == KMessageBox::ButtonCode::PrimaryAction) {
            iface.call(u"setEnableAgent"_s, true);
        }
    };

    connect(kmkernel, &KMKernel::incomingAccountsChanged, this, ask);

    // Wait for a bit before asking so we at least have the window on screen
    QTimer::singleShot(500ms, this, ask);
}

void KMMainWidget::slotClearFolder()
{
    auto job = new Akonadi::ClearCacheFoldersJob(mCurrentCollection, this);
    job->setParentWidget(this);
    connect(job, &ClearCacheFoldersJob::clearCacheDone, this, &KMMainWidget::slotClearCacheDone);
    job->start();
}

void KMMainWidget::slotClearFolderAndSubFolders()
{
    auto job = new ClearCacheJobInFolderAndSubFolderJob(this, this);
    job->setTopLevelCollection(mCurrentCollection);
    connect(job, &ClearCacheJobInFolderAndSubFolderJob::clearCacheDone, this, &KMMainWidget::slotClearCacheDone);
    job->start();
}

void KMMainWidget::slotClearCacheDone()
{
    if (const QString akonadictlPath = TextAddonsWidgets::ExecutableUtils::findExecutable(u"akonadictl"_s); akonadictlPath.isEmpty()) {
        qCWarning(KMAIL_LOG) << "Impossible to find akonadictl apps";
    } else {
        if (KMessageBox::questionTwoActions(this,
                                            i18n("Do you want to restart Akonadi?"),
                                            i18nc("@title:window", "Restart Akonadi"),
                                            KGuiItem(i18nc("@action:button", "Restart")),
                                            KStandardGuiItem::cancel())
            == KMessageBox::ButtonCode::PrimaryAction) {
            auto process = new QProcess(this);
            process->setProgram(akonadictlPath);
            process->setArguments(QStringList() << u"restart"_s);
            connect(process, &QProcess::finished, this, [this, process]() {
                KMessageBox::information(this, i18n("Akonadi restarted."));
                process->deleteLater();
            });
            process->start();
        }
    }
}

void KMMainWidget::slotRestoreClosedMessage(Akonadi::Item::Id id)
{
    qCDebug(KMAIL_LOG) << " ID " << id;
    slotMessageActivated(Akonadi::Item(id));
}

void KMMainWidget::slotHistoryClosedReaderChanged()
{
    mRestoreClosedMessageMenu->setEnabled(!HistoryClosedReaderManager::self()->isEmpty());
}

void KMMainWidget::slotExpandAll()
{
    mFolderTreeWidget->expandAll();
}

void KMMainWidget::slotCollapseAll()
{
    mFolderTreeWidget->collapseAll();
}

#include "moc_kmmainwidget.cpp"
