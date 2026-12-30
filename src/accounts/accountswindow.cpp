/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accountswindow.h"
#include "config-kmail.h"

#include "accountcolors.h"
#include "accountlistmodel.h"
#include "accountnames.h"
#include "accountsync.h"
#include "changejournal.h"
#include "conflictreport.h"
#include "features/featureregistry.h"
#include "googleaccountdialog.h"
#include "googleaccountsetup.h"
#include "googlesignindialog.h"
#include "localsources.h"
#include "nextcloudaccountdialog.h"
#include "nextcloudsignin.h"
#include "onlineaccounts.h"
#if OPUS_MC_WITH_NEWS
#include "news/nextcloudnewsaccountdialog.h"
#endif

#include <Akonadi/AgentConfigurationDialog>
#include <Akonadi/AgentFilterProxyModel>
#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>
#include <Akonadi/AgentTypeDialog>
#include <Akonadi/ServerManager>
#include <Akonadi/SpecialMailCollections>

#include <KConfig>
#include <KConfigGroup>
#include <KGuiItem>
#include <KIdentityManagementCore/IdentityManager>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KSharedConfig>
#include <KStandardGuiItem>
#include <KWindowConfig>

#include <QAction>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QHBoxLayout>
#include <QPointer>
#include <QToolButton>

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QNetworkAccessManager>
#include <QSortFilterProxyModel>
#include <QTimer>
#include <QTreeView>
#include <QVBoxLayout>
#include <QWindow>

#include <memory>

#include <qt6keychain/keychain.h>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
constexpr auto configGroupName = "AccountsWindow"_L1;
// KDE's CalDAV/CardDAV resource. By default it keeps only recent events
// (limitSyncRange, three months), which the offline scenario cannot accept.
constexpr auto davResourceType = "akonadi_davgroupware_resource"_L1;
constexpr auto davSettingsInterface = "org.kde.Akonadi.davGroupware.Settings"_L1;
// Opus MC's optional Nextcloud News sync (#297), set up through its D-Bus interface.
constexpr auto nextcloudNewsResourceType = "akonadi_opusmc_nextcloud_news_resource"_L1;
// Opus MC's optional Nextcloud Notes sync (#455), set up the same way.
constexpr auto nextcloudNotesResourceType = "akonadi_opusmc_nextcloud_notes_resource"_L1;
// Opus MC's optional Nextcloud Deck sync (#455), set up the same way as Notes.
constexpr auto nextcloudDeckResourceType = "akonadi_opusmc_nextcloud_deck_resource"_L1;

/** The state config key that holds when the conflicts of an account were last dismissed. */
QString conflictsSeenKey(const QString &identifier)
{
    return u"ConflictsSeen "_s + identifier;
}

/** Calls @p method on the DAV settings of the resource @p identifier without blocking. */
QDBusPendingCall callDavSettings(const QString &identifier, const QString &method, const QVariantList &arguments = {})
{
    QDBusMessage message = QDBusMessage::createMethodCall(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier),
                                                          u"/Settings"_s,
                                                          davSettingsInterface,
                                                          method);
    message.setArguments(arguments);
    return QDBusConnection::sessionBus().asyncCall(message);
}

/** Returns whether the Nextcloud News resource is installed and built in. */
bool nextcloudNewsInstalled()
{
#if OPUS_MC_WITH_NEWS
    return Akonadi::AgentManager::self()->type(QString(nextcloudNewsResourceType)).isValid();
#else
    return false;
#endif
}

/** Returns whether the Nextcloud Notes resource is installed. */
bool nextcloudNotesInstalled()
{
    return Akonadi::AgentManager::self()->type(QString(nextcloudNotesResourceType)).isValid();
}

/** Returns whether the Nextcloud Deck resource is installed. */
bool nextcloudDeckInstalled()
{
    return Akonadi::AgentManager::self()->type(QString(nextcloudDeckResourceType)).isValid();
}

/** Returns whether @p type is one of Opus MC's own Nextcloud resources, which keep their account in "General". */
bool isOwnNextcloudResource(const QString &type)
{
    return type == nextcloudNewsResourceType || type == nextcloudNotesResourceType || type == nextcloudDeckResourceType;
}

/** The resource type, and its D-Bus path and interface, of the Notes or Deck service. */
struct OwnResource {
    QLatin1StringView type;
    QString path;
    QString interface;
};

OwnResource ownResource(NextcloudSignIn::Service service)
{
    if (service == NextcloudSignIn::Service::Deck) {
        return {nextcloudDeckResourceType, u"/NextcloudDeck"_s, u"org.kde.opusmc.NextcloudDeck"_s};
    }
    return {nextcloudNotesResourceType, u"/NextcloudNotes"_s, u"org.kde.opusmc.NextcloudNotes"_s};
}

/** Returns @p server as written in settings, without a trailing slash, for comparing. */
QUrl comparableServer(const QUrl &server)
{
    return server.adjusted(QUrl::StripTrailingSlash | QUrl::NormalizePathSegments);
}

/** Returns the Nextcloud sign-in of a News, Notes, Deck, or DAV account, from its settings, or an invalid one. */
NextcloudSignIn::SignIn nextcloudSignIn(const Akonadi::AgentInstance &instance)
{
    const QString type = instance.type().identifier();
    if (!isOwnNextcloudResource(type) && type != davResourceType) {
        return {};
    }
    const KConfig settings(Akonadi::ServerManager::addNamespace(instance.identifier()) + u"rc"_s, KConfig::SimpleConfig);
    const KConfigGroup general(&settings, u"General"_s);
    if (isOwnNextcloudResource(type)) {
        return {QUrl(general.readEntry("ServerUrl", QString())), general.readEntry("UserName", QString()), {}};
    }
    return NextcloudSignIn::davSignIn(general.readEntry("remoteUrls", QStringList()), general.readEntry("defaultUsername", QString()));
}

/** Returns the instance of @p type that already syncs @p user on @p server, or an invalid one. */
Akonadi::AgentInstance existingAccount(QLatin1StringView type, const QUrl &server, const QString &user)
{
    const Akonadi::AgentInstance::List instances = Akonadi::AgentManager::self()->instances();
    for (const Akonadi::AgentInstance &instance : instances) {
        if (instance.type().identifier() != type) {
            continue;
        }
        const KConfig settings(Akonadi::ServerManager::addNamespace(instance.identifier()) + u"rc"_s, KConfig::SimpleConfig);
        const KConfigGroup general(&settings, u"General"_s);
        if (comparableServer(QUrl(general.readEntry("ServerUrl", QString()))) == comparableServer(server) && general.readEntry("UserName", QString()) == user) {
            return instance;
        }
    }
    return {};
}

/** Settings of KDE Online Accounts use: whether the user opted in, and the sign-ins taken from it. */
constexpr auto onlineAccountsGroup = "OnlineAccounts"_L1;

QString onlineSignInKey(const QUrl &server, const QString &user)
{
    return user + u'|' + comparableServer(server).toString();
}

/** Returns whether @p signIn came from KDE Online Accounts, whose password the desktop account still uses. */
bool fromOnlineAccounts(const NextcloudSignIn::SignIn &signIn)
{
    const KConfigGroup group(KSharedConfig::openConfig(), onlineAccountsGroup);
    return group.readEntry("SignIns", QStringList()).contains(onlineSignInKey(signIn.server, signIn.user));
}
} // namespace

AccountsWindow::AccountsWindow(FeatureRegistry *features, AccountColors *colors, QWidget *parent)
    : QDialog(parent)
    , mFeatures(features)
    , mModel(new AccountListModel(this))
    , mSortedModel(new QSortFilterProxyModel(this))
    , mView(new QTreeView(this))
    , mEmptyLabel(new QLabel(this))
    , mOfflineLimitMessage(new KMessageWidget(this))
    , mKeepEverythingAction(new QAction(QIcon::fromTheme(u"folder-download-symbolic"_s), i18nc("@action:button", "Keep Everything Offline"), this))
    , mConflictMessage(new KMessageWidget(this))
    , mDismissConflictsAction(new QAction(QIcon::fromTheme(u"dialog-ok-symbolic"_s), i18nc("@action:button", "Dismiss"), this))
    , mSyncAction(new QAction(QIcon::fromTheme(u"view-refresh-symbolic"_s), i18nc("@action:button", "Sync Now"), this))
    , mToggleOnlineAction(new QAction(this))
    , mSignInAction(new QAction(QIcon::fromTheme(u"internet-services-symbolic"_s), i18nc("@action:button", "Sign In Again…"), this))
    , mSignInButton(new QToolButton(this))
    , mConfigureAction(new QAction(QIcon::fromTheme(u"configure-symbolic"_s), i18nc("@action:button", "Settings…"), this))
    , mRenameAction(new QAction(QIcon::fromTheme(u"edit-rename-symbolic"_s), i18nc("@action:button", "Rename…"), this))
    , mRemoveAction(new QAction(QIcon::fromTheme(u"list-remove-symbolic"_s), i18nc("@action:button", "Remove…"), this))
    , mColorAction(new QAction(QIcon::fromTheme(u"color-management-symbolic"_s), i18nc("@action:button account color", "Color"), this))
    , mColors(colors)
{
    setObjectName(u"accountsWindow"_s);
    setWindowTitle(i18nc("@title:window", "Accounts"));
    setModal(false);

    auto layout = new QVBoxLayout(this);
    auto intro = new QLabel(i18nc("@info", "Each account keeps its data on this computer, so it stays available offline, and syncs while it is online."), this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    mSortedModel->setSourceModel(mModel);
    mSortedModel->setSortCaseSensitivity(Qt::CaseInsensitive);
    mSortedModel->setSortLocaleAware(true);
    // Last Synced sorts by time, not by its text.
    mSortedModel->setSortRole(AccountListModel::SortRole);
    mView->setObjectName(u"accountList"_s);
    mView->setModel(mSortedModel);
    mView->setRootIsDecorated(false);
    mView->setUniformRowHeights(true);
    mView->setSortingEnabled(true);
    mView->sortByColumn(AccountListModel::NameColumn, Qt::AscendingOrder);
    mView->setAlternatingRowColors(true);
    mView->setSelectionBehavior(QAbstractItemView::SelectRows);
    mView->header()->setStretchLastSection(false);
    mView->header()->setSectionResizeMode(AccountListModel::NameColumn, QHeaderView::Stretch);
    mView->header()->setSectionResizeMode(AccountListModel::AreasColumn, QHeaderView::ResizeToContents);
    mView->header()->setSectionResizeMode(AccountListModel::StateColumn, QHeaderView::ResizeToContents);
    mView->header()->setSectionResizeMode(AccountListModel::LastSyncedColumn, QHeaderView::ResizeToContents);
    layout->addWidget(mView);

    // Actions for the current account, also in its context menu; double-click opens its settings.
    mSyncAction->setObjectName(u"syncAccount"_s);
    mSyncAction->setToolTip(i18nc("@info:tooltip", "Download what changed and send waiting changes now"));
    mToggleOnlineAction->setObjectName(u"toggleAccountOnline"_s);
    mSignInAction->setObjectName(u"signInAccount"_s);
    connect(mSignInAction, &QAction::triggered, this, [this]() {
        signIn(currentAccount());
    });
    mConfigureAction->setObjectName(u"configureAccount"_s);
    mConfigureAction->setToolTip(i18nc("@info:tooltip", "Change the account's server, sign-in, and sync settings"));
    connect(mSyncAction, &QAction::triggered, this, &AccountsWindow::syncCurrentAccount);
    connect(mToggleOnlineAction, &QAction::triggered, this, &AccountsWindow::toggleCurrentAccountOnline);
    connect(mConfigureAction, &QAction::triggered, this, &AccountsWindow::configureCurrentAccount);
    mRenameAction->setObjectName(u"renameAccount"_s);
    mRenameAction->setShortcut(Qt::Key_F2);
    mRenameAction->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(mRenameAction, &QAction::triggered, this, [this]() {
        AccountNames::self()->askAndRename(currentAccount(), this);
    });
    mRemoveAction->setObjectName(u"removeAccount"_s);
    mRemoveAction->setToolTip(i18nc("@info:tooltip", "Remove the account and its copy on this computer; the server is not changed"));
    connect(mRemoveAction, &QAction::triggered, this, &AccountsWindow::removeCurrentAccount);
    // The color choices of the current account, built when the menu opens.
    mColorAction->setObjectName(u"accountColor"_s);
    mColorAction->setToolTip(i18nc("@info:tooltip", "Choose the color of the account's header in the folder list"));
    auto colorMenu = new QMenu(this);
    mColorAction->setMenu(colorMenu);
    connect(colorMenu, &QMenu::aboutToShow, this, [this, colorMenu]() {
        colorMenu->clear();
        if (mColors && !currentAccount().isEmpty()) {
            mColors->addChoices(colorMenu, currentAccount(), this);
        }
    });
    mColorAction->setVisible(mColors != nullptr);

    // Adding: the inherited mail account wizard, or any resource that serves an area.
    auto addButton = new QToolButton(this);
    addButton->setObjectName(u"addAccount"_s);
    addButton->setIcon(QIcon::fromTheme(u"list-add-symbolic"_s));
    addButton->setText(i18nc("@action:button", "Add Account"));
    addButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    addButton->setPopupMode(QToolButton::InstantPopup);
    auto addMenu = new QMenu(addButton);
    addMenu->addAction(QIcon::fromTheme(u"mail-message-new-symbolic"_s), i18nc("@action:inmenu", "Mail Account…"), this, &AccountsWindow::mailAccountRequested);
    if (GoogleAccountSetup::isInstalled(GoogleAccountSetup::Service::Mail) || GoogleAccountSetup::isInstalled(GoogleAccountSetup::Service::Groupware)) {
        auto google = addMenu->addAction(QIcon::fromTheme(u"internet-services-symbolic"_s),
                                         i18nc("@action:inmenu", "Google Account…"),
                                         this,
                                         &AccountsWindow::addGoogleAccount);
        google->setObjectName(u"addGoogleAccount"_s);
    }
    // One sign-in for every Nextcloud service this installation can sync.
    if (Akonadi::AgentManager::self()->type(QString(davResourceType)).isValid() || nextcloudNewsInstalled() || nextcloudNotesInstalled()
        || nextcloudDeckInstalled()) {
        auto nextcloud = addMenu->addAction(QIcon::fromTheme(u"internet-services-symbolic"_s),
                                            i18nc("@action:inmenu", "Nextcloud Account…"),
                                            this,
                                            &AccountsWindow::addNextcloudAccount);
        nextcloud->setObjectName(u"addNextcloudAccount"_s);
        // Only after the user opts in, and only when built with KDE Online Accounts.
        if (OnlineAccounts::isAvailable()) {
            auto online = addMenu->addAction(QIcon::fromTheme(u"internet-services-symbolic"_s),
                                             i18nc("@action:inmenu", "Nextcloud from Online Accounts…"),
                                             this,
                                             &AccountsWindow::addOnlineAccount);
            online->setObjectName(u"addOnlineAccount"_s);
            online->setToolTip(i18nc("@info:tooltip", "Use a Nextcloud or ownCloud account added in KDE's Online Accounts settings"));
        }
    }
    addMenu->addAction(QIcon::fromTheme(u"list-add-symbolic"_s), i18nc("@action:inmenu", "Other Account…"), this, &AccountsWindow::addOtherAccount);
    addButton->setMenu(addMenu);

    auto actionRow = new QHBoxLayout;
    actionRow->addWidget(addButton);
    QWidget *previous = addButton;
    for (QAction *action : {mSyncAction, mToggleOnlineAction, mSignInAction, mConfigureAction, mRenameAction, mColorAction, mRemoveAction}) {
        auto button = action == mSignInAction ? mSignInButton : new QToolButton(this);
        button->setDefaultAction(action);
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        if (action == mColorAction) {
            button->setPopupMode(QToolButton::InstantPopup);
        }
        actionRow->addWidget(button);
        // The sign-in button is made before the others.
        QWidget::setTabOrder(previous, button);
        previous = button;
        mView->addAction(action);
    }
    actionRow->addStretch();
    layout->addLayout(actionRow);
    mView->setContextMenuPolicy(Qt::ActionsContextMenu);
    connect(mView, &QAbstractItemView::doubleClicked, this, [this]() {
        if (mConfigureAction->isEnabled()) {
            configureCurrentAccount();
        }
    });

    mOfflineLimitMessage->setObjectName(u"offlineLimitMessage"_s);
    mOfflineLimitMessage->setMessageType(KMessageWidget::Information);
    mOfflineLimitMessage->setCloseButtonVisible(false);
    mOfflineLimitMessage->setWordWrap(true);
    mOfflineLimitMessage->addAction(mKeepEverythingAction);
    mOfflineLimitMessage->hide();
    mKeepEverythingAction->setToolTip(i18nc("@info:tooltip", "Download every event of this account and keep it on this computer"));
    connect(mKeepEverythingAction, &QAction::triggered, this, &AccountsWindow::keepEverythingOffline);
    layout->addWidget(mOfflineLimitMessage);

    mConflictMessage->setObjectName(u"conflictMessage"_s);
    mConflictMessage->setMessageType(KMessageWidget::Warning);
    mConflictMessage->setCloseButtonVisible(false);
    mConflictMessage->setWordWrap(true);
    mConflictMessage->addAction(mDismissConflictsAction);
    mConflictMessage->hide();
    mDismissConflictsAction->setToolTip(i18nc("@info:tooltip", "Stop showing these conflicts; the items and their copies stay"));
    connect(mDismissConflictsAction, &QAction::triggered, this, &AccountsWindow::dismissConflicts);
    layout->addWidget(mConflictMessage);

    mEmptyLabel->setObjectName(u"accountListEmpty"_s);
    mEmptyLabel->setText(i18nc("@info", "No accounts yet."));
    mEmptyLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(mEmptyLabel);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    auto manager = Akonadi::AgentManager::self();
    connect(manager, &Akonadi::AgentManager::instanceAdded, this, &AccountsWindow::updateAccount);
    connect(manager, &Akonadi::AgentManager::instanceStatusChanged, this, &AccountsWindow::updateAccount);
    connect(manager, &Akonadi::AgentManager::instanceProgressChanged, this, &AccountsWindow::updateAccount);
    connect(manager, &Akonadi::AgentManager::instanceNameChanged, this, &AccountsWindow::updateAccount);
    connect(manager, &Akonadi::AgentManager::instanceOnline, this, [this](const Akonadi::AgentInstance &instance) {
        updateAccount(instance);
    });
    connect(manager, &Akonadi::AgentManager::instanceRemoved, this, [this](const Akonadi::AgentInstance &instance) {
        mModel->removeAccount(instance.identifier());
        updateEmptyState();
    });
    if (mFeatures) {
        connect(mFeatures, &FeatureRegistry::stateChanged, this, &AccountsWindow::updateInactiveAreas);
    }
    if (mColors) {
        connect(mColors, &AccountColors::colorChanged, this, &AccountsWindow::updateAccountColor);
    }

    connect(mModel, &QAbstractItemModel::dataChanged, this, &AccountsWindow::updateOfflineLimitMessage);
    connect(mView->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &AccountsWindow::updateOfflineLimitMessage);
    connect(mModel, &QAbstractItemModel::dataChanged, this, &AccountsWindow::updateConflictMessage);
    connect(mView->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &AccountsWindow::updateConflictMessage);
    connect(mModel, &QAbstractItemModel::dataChanged, this, &AccountsWindow::updateAccountActions);
    connect(mModel, &QAbstractItemModel::rowsRemoved, this, &AccountsWindow::updateAccountActions);
    connect(mView->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &AccountsWindow::updateAccountActions);

    loadAccounts();
    updateInactiveAreas();
    // Waiting changes come and go as accounts sync; reading them is a small local file read.
    updatePendingChanges();
    auto pendingTimer = new QTimer(this);
    connect(pendingTimer, &QTimer::timeout, this, &AccountsWindow::updatePendingChanges);
    pendingTimer->start(5000);
    if (mSortedModel->rowCount() > 0) {
        mView->setCurrentIndex(mSortedModel->index(0, AccountListModel::NameColumn));
    }
    updateAccountActions();
    mView->setFocus(Qt::OtherFocusReason);

    resize(560, 340);
    create();
    KWindowConfig::restoreWindowSize(windowHandle(), KSharedConfig::openStateConfig()->group(configGroupName));
}

AccountsWindow::~AccountsWindow()
{
    KConfigGroup group = KSharedConfig::openStateConfig()->group(configGroupName);
    KWindowConfig::saveWindowSize(windowHandle(), group);
}

AccountRecord AccountsWindow::recordFor(const Akonadi::AgentInstance &instance)
{
    AccountRecord record;
    record.identifier = instance.identifier();
    record.name = instance.name();
    record.typeName = instance.type().name();
    record.icon = instance.type().icon();
    record.mimeTypes = instance.type().mimeTypes();
    record.online = instance.isOnline();
    record.configurable = !instance.type().capabilities().contains(u"NoConfig"_s);
    // Local Folders holds the outbox, drafts, and sent mail; Local Feeds is the default news source.
    const auto *specialCollections = Akonadi::SpecialMailCollections::self();
    record.essential = (specialCollections->hasDefaultCollection(Akonadi::SpecialMailCollections::Root)
                        && specialCollections->defaultCollection(Akonadi::SpecialMailCollections::Root).resource() == instance.identifier())
        || instance.type().identifier() == "akonadi_opusmc_feed_resource"_L1
        || instance.type().identifier() == "akonadi_opusmc_markdown_notes_resource"_L1
        // Local Calendar and Local Address Book are where new items go when no account is chosen (#373).
        || LocalSources::isLocalSource(instance.identifier());
    record.statusMessage = instance.statusMessage();
    switch (instance.status()) {
    case Akonadi::AgentInstance::Idle:
        record.status = AccountRecord::Status::Ready;
        break;
    case Akonadi::AgentInstance::Running:
        record.status = AccountRecord::Status::Syncing;
        record.progress = instance.progress();
        break;
    case Akonadi::AgentInstance::Broken:
        record.status = AccountRecord::Status::NeedsAttention;
        break;
    case Akonadi::AgentInstance::NotConfigured:
        record.status = AccountRecord::Status::NotSetUp;
        break;
    }
    return record;
}

void AccountsWindow::loadAccounts()
{
    QList<AccountRecord> accounts;
    const Akonadi::AgentInstance::List instances = Akonadi::AgentManager::self()->instances();
    for (const Akonadi::AgentInstance &instance : instances) {
        if (AccountListModel::isAccount(instance.type().capabilities(), instance.type().mimeTypes())) {
            AccountRecord record = recordFor(instance);
            record.signInNeeded = mSyncTracker && mSyncTracker->account(record.identifier).signInNeeded;
            accounts.append(record);
        }
    }
    mModel->setAccounts(accounts);
    updateEmptyState();
    for (const Akonadi::AgentInstance &instance : instances) {
        readOfflineLimit(instance);
        updateAccountColor(instance.identifier());
        updateSyncState(instance.identifier());
    }
}

void AccountsWindow::setSyncTracker(AccountSyncTracker *tracker)
{
    if (mSyncTracker) {
        disconnect(mSyncTracker, nullptr, this, nullptr);
    }
    mSyncTracker = tracker;
    if (mSyncTracker) {
        connect(mSyncTracker, &AccountSyncTracker::changed, this, &AccountsWindow::updateSyncState);
    }
    for (int row = 0; row < mModel->rowCount(); ++row) {
        updateSyncState(mModel->accountAt(row).identifier);
    }
}

void AccountsWindow::updateSyncState(const QString &identifier)
{
    const int row = mModel->rowOf(identifier);
    if (row < 0) {
        return;
    }
    const AccountSyncTracker::Account state = mSyncTracker ? mSyncTracker->account(identifier) : AccountSyncTracker::Account();
    mModel->setLastSynced(identifier, state.lastSynced);
    if (mModel->accountAt(row).signInNeeded != state.signInNeeded) {
        AccountRecord record = mModel->accountAt(row);
        record.signInNeeded = state.signInNeeded;
        mModel->updateAccount(record);
    }
}

void AccountsWindow::updateAccountColor(const QString &identifier)
{
    if (mColors) {
        mModel->setAccountColor(identifier, mColors->color(identifier));
    }
}

void AccountsWindow::updateAccount(const Akonadi::AgentInstance &instance)
{
    if (AccountListModel::isAccount(instance.type().capabilities(), instance.type().mimeTypes())) {
        AccountRecord record = recordFor(instance);
        record.signInNeeded = mSyncTracker && mSyncTracker->account(record.identifier).signInNeeded;
        mModel->updateAccount(record);
        updateEmptyState();
        updatePendingChanges();
        // Also after a change in the account's own settings dialog.
        readOfflineLimit(instance);
        updateAccountColor(instance.identifier());
        updateSyncState(instance.identifier());
    }
}

void AccountsWindow::readOfflineLimit(const Akonadi::AgentInstance &instance)
{
    if (instance.type().identifier() != davResourceType) {
        return;
    }
    // A local D-Bus read of the resource's settings; it starts no sync.
    const QString identifier = instance.identifier();
    auto limited = new QDBusPendingCallWatcher(callDavSettings(identifier, u"limitSyncRange"_s), this);
    connect(limited, &QDBusPendingCallWatcher::finished, this, [this, identifier](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<bool> reply = *call;
        if (reply.isError() || !reply.value()) {
            mModel->setOfflineLimit(identifier, {});
            return;
        }
        auto count = new QDBusPendingCallWatcher(callDavSettings(identifier, u"syncRangeStartNumber"_s), this);
        connect(count, &QDBusPendingCallWatcher::finished, this, [this, identifier](QDBusPendingCallWatcher *countCall) {
            countCall->deleteLater();
            const QDBusPendingReply<QString> countReply = *countCall;
            auto unit = new QDBusPendingCallWatcher(callDavSettings(identifier, u"syncRangeStartType"_s), this);
            const int number = countReply.isError() ? -1 : countReply.value().toInt();
            connect(unit, &QDBusPendingCallWatcher::finished, this, [this, identifier, number](QDBusPendingCallWatcher *unitCall) {
                unitCall->deleteLater();
                const QDBusPendingReply<QString> unitReply = *unitCall;
                mModel->setOfflineLimit(identifier, unitReply.isError() ? QString() : AccountListModel::eventRangeText(number, unitReply.value()));
            });
        });
    });
}

void AccountsWindow::updateOfflineLimitMessage()
{
    // The selected account when it has a limit, otherwise the first one that has.
    QString identifier;
    const QModelIndex current = mView->currentIndex();
    if (current.isValid() && !current.data(AccountListModel::OfflineLimitRole).toString().isEmpty()) {
        identifier = current.data(AccountListModel::IdentifierRole).toString();
    }
    for (int row = 0; identifier.isEmpty() && row < mSortedModel->rowCount(); ++row) {
        const QModelIndex index = mSortedModel->index(row, AccountListModel::NameColumn);
        if (!index.data(AccountListModel::OfflineLimitRole).toString().isEmpty()) {
            identifier = index.data(AccountListModel::IdentifierRole).toString();
        }
    }
    mOfflineLimitAccount = identifier;
    if (identifier.isEmpty()) {
        mOfflineLimitMessage->animatedHide();
        return;
    }
    const QModelIndex row = mModel->index(mModel->rowOf(identifier), AccountListModel::NameColumn);
    mOfflineLimitMessage->setText(i18nc("@info %1 is an account name, %2 a sentence such as: Events older than 3 months are not kept on this computer.",
                                        "%1: %2 Keep everything to have the whole calendar available offline.",
                                        row.data(Qt::DisplayRole).toString(),
                                        mModel->offlineLimit(identifier)));
    mKeepEverythingAction->setEnabled(true);
    mOfflineLimitMessage->animatedShow();
}

void AccountsWindow::keepEverythingOffline()
{
    const QString identifier = mOfflineLimitAccount;
    if (identifier.isEmpty()) {
        return;
    }
    mKeepEverythingAction->setEnabled(false);
    auto changed = new QDBusPendingCallWatcher(callDavSettings(identifier, u"setLimitSyncRange"_s, {false}), this);
    connect(changed, &QDBusPendingCallWatcher::finished, this, [this, identifier](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        if (call->isError()) {
            mKeepEverythingAction->setEnabled(true);
            return;
        }
        auto saved = new QDBusPendingCallWatcher(callDavSettings(identifier, u"save"_s), this);
        connect(saved, &QDBusPendingCallWatcher::finished, this, [this, identifier](QDBusPendingCallWatcher *saveCall) {
            saveCall->deleteLater();
            mModel->setOfflineLimit(identifier, {});
            // The resource reads the range on every sync; this one fetches the older events.
            Akonadi::AgentManager::self()->instance(identifier).synchronize();
        });
    });
}

void AccountsWindow::updateInactiveAreas()
{
    if (!mFeatures) {
        return;
    }
    QList<AccountListModel::Feature> inactive;
    for (const AccountListModel::Feature feature : FeatureRegistry::allFeatures()) {
        if (!mFeatures->isActive(feature)) {
            inactive.append(feature);
        }
    }
    mModel->setInactiveAreas(inactive);
}

void AccountsWindow::updateEmptyState()
{
    const bool empty = mModel->rowCount() == 0;
    mView->setVisible(!empty);
    mEmptyLabel->setVisible(empty);
}

QString AccountsWindow::currentAccount() const
{
    const QModelIndex current = mView->currentIndex();
    return current.isValid() ? current.data(AccountListModel::IdentifierRole).toString() : QString();
}

void AccountsWindow::updateAccountActions()
{
    const int row = mModel->rowOf(currentAccount());
    // Gmail accounts sign in through the browser here; others whose sign-in was refused, in their settings.
    const bool gmail = row >= 0 && !GoogleAccountSetup::mailAddress(Akonadi::AgentManager::self()->instance(currentAccount())).isEmpty();
    const bool refused = row >= 0 && mModel->accountAt(row).signInNeeded;
    mSignInAction->setVisible(gmail || refused);
    mSignInButton->setVisible(gmail || refused);
    mSignInAction->setEnabled(gmail || (row >= 0 && mModel->accountAt(row).configurable));
    mSignInAction->setToolTip(gmail ? i18nc("@info:tooltip", "Sign in to Google again, for example after changing the password")
                                    : i18nc("@info:tooltip", "The server did not accept the account's sign-in. Change its password or sign-in settings."));
    if (row < 0) {
        for (QAction *action : {mSyncAction, mToggleOnlineAction, mConfigureAction, mRenameAction, mColorAction, mRemoveAction}) {
            action->setEnabled(false);
        }
        mToggleOnlineAction->setText(i18nc("@action:button", "Work Offline"));
        mToggleOnlineAction->setIcon(QIcon::fromTheme(u"network-disconnect-symbolic"_s));
        return;
    }
    const AccountRecord &record = mModel->accountAt(row);
    const AccountListModel::Actions actions = AccountListModel::availableActions(record);
    mSyncAction->setEnabled(actions.testFlag(AccountListModel::Action::Sync));
    mToggleOnlineAction->setEnabled(actions.testFlag(AccountListModel::Action::ToggleOnline));
    mConfigureAction->setEnabled(actions.testFlag(AccountListModel::Action::Configure));
    mRemoveAction->setEnabled(actions.testFlag(AccountListModel::Action::Remove));
    mRenameAction->setEnabled(actions.testFlag(AccountListModel::Action::Rename));
    mRenameAction->setToolTip(record.essential ? i18nc("@info:tooltip", "Opus MC needs this account, so it keeps its name")
                                               : i18nc("@info:tooltip", "Change the account's name on this computer"));
    mRemoveAction->setToolTip(record.essential ? i18nc("@info:tooltip", "Opus MC needs this account, so it cannot be removed")
                                               : i18nc("@info:tooltip", "Remove the account and its copy on this computer; the server is not changed"));
    mColorAction->setEnabled(true);
    mToggleOnlineAction->setText(AccountListModel::toggleOnlineText(record));
    mToggleOnlineAction->setIcon(QIcon::fromTheme(record.online ? u"network-disconnect-symbolic"_s : u"network-connect-symbolic"_s));
    mToggleOnlineAction->setToolTip(record.online ? i18nc("@info:tooltip", "Stop syncing this account; changes wait on this computer")
                                                  : i18nc("@info:tooltip", "Sync this account again and send its waiting changes"));
}

void AccountsWindow::syncCurrentAccount()
{
    const QString identifier = currentAccount();
    if (!identifier.isEmpty()) {
        Akonadi::AgentManager::self()->instance(identifier).synchronize();
    }
}

void AccountsWindow::toggleCurrentAccountOnline()
{
    const QString identifier = currentAccount();
    if (identifier.isEmpty()) {
        return;
    }
    Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(identifier);
    instance.setIsOnline(!instance.isOnline());
}

void AccountsWindow::signIn(const QString &identifier)
{
    const int row = mModel->rowOf(identifier);
    if (row < 0) {
        return;
    }
    const QModelIndex index = mSortedModel->mapFromSource(mModel->index(row, AccountListModel::NameColumn));
    mView->setCurrentIndex(index);
    mView->scrollTo(index);
    Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(identifier);
    // Gmail's settings hold no password: it signs in through the browser, then connects again.
    if (!instance.isValid() || GoogleSignInDialog::signInAgain(instance, this)) {
        return;
    }
    if (!mModel->accountAt(row).configurable) {
        return;
    }
    if (openSettings(instance) && instance.isOnline()) {
        // Sync with the new sign-in now, rather than at the next interval.
        instance.synchronize();
    }
}

void AccountsWindow::configureCurrentAccount()
{
    const QString identifier = currentAccount();
    if (identifier.isEmpty()) {
        return;
    }
    openSettings(Akonadi::AgentManager::self()->instance(identifier));
}

bool AccountsWindow::openSettings(const Akonadi::AgentInstance &instance)
{
    if (instance.type().identifier() == nextcloudNotesResourceType || instance.type().identifier() == nextcloudDeckResourceType) {
        // Signing in again gives the account its new address or app password.
        addNextcloudAccount();
        return false;
    }
#if OPUS_MC_WITH_NEWS
    if (instance.type().identifier() == nextcloudNewsResourceType) {
        editNextcloudNewsAccount(instance);
        return false;
    }
#endif
    // The resource's own dialog, as in Settings; the window follows any change it makes.
    QPointer<Akonadi::AgentConfigurationDialog> dialog = new Akonadi::AgentConfigurationDialog(instance, this);
    const bool accepted = dialog->exec() == QDialog::Accepted;
    delete dialog;
    return accepted;
}

void AccountsWindow::addOtherAccount()
{
    QPointer<Akonadi::AgentTypeDialog> dialog = new Akonadi::AgentTypeDialog(this);
    dialog->setWindowTitle(i18nc("@title:window", "Add Account"));
    dialog->agentFilterProxyModel()->addCapabilityFilter(u"Resource"_s);
    for (const auto &mimeType : {u"message/rfc822"_s,
                                 u"text/calendar"_s,
                                 u"application/x-vnd.akonadi.calendar.event"_s,
                                 u"application/x-vnd.akonadi.calendar.todo"_s,
                                 u"text/directory"_s,
                                 u"application/x-vnd.opus-mc.feed-article"_s,
                                 u"text/x-vnd.akonadi.note"_s,
                                 u"text/markdown"_s}) {
        dialog->agentFilterProxyModel()->addMimeTypeFilter(mimeType);
    }
    if (dialog->exec() != QDialog::Accepted || !dialog) {
        delete dialog;
        return;
    }
    const Akonadi::AgentType type = dialog->agentType();
    delete dialog;
    if (!type.isValid()) {
        return;
    }
    // Creates the account and opens its own settings; the list shows it when it appears.
    auto create = new Akonadi::AgentInstanceCreateJob(type, this);
    connect(create, &KJob::result, this, [this, create]() {
        if (create->error()) {
            KMessageBox::error(this, create->errorString(), i18nc("@title:window", "Cannot Add the Account"));
            return;
        }
        Akonadi::AgentInstance instance = create->instance();
        if (instance.type().identifier() != davResourceType) {
            openSettings(instance);
            return;
        }
        // A new calendar account keeps every event offline (#252); its settings can still limit the range.
        const QString identifier = instance.identifier();
        auto limit = new QDBusPendingCallWatcher(callDavSettings(identifier, u"setLimitSyncRange"_s, {false}), this);
        connect(limit, &QDBusPendingCallWatcher::finished, this, [this, identifier](QDBusPendingCallWatcher *call) {
            call->deleteLater();
            auto saved = new QDBusPendingCallWatcher(callDavSettings(identifier, u"save"_s), this);
            connect(saved, &QDBusPendingCallWatcher::finished, this, [this, identifier](QDBusPendingCallWatcher *saveCall) {
                saveCall->deleteLater();
                openSettings(Akonadi::AgentManager::self()->instance(identifier));
            });
        });
    });
    create->start();
}

void AccountsWindow::addGoogleAccount()
{
    using Service = GoogleAccountSetup::Service;
    QSet<Service> installed;
    for (const Service service : {Service::Mail, Service::Groupware}) {
        if (GoogleAccountSetup::isInstalled(service)) {
            installed.insert(service);
        }
    }
    QPointer<GoogleAccountDialog> dialog = new GoogleAccountDialog(installed, &GoogleAccountSetup::existingServices, this);
    if (dialog->exec() != QDialog::Accepted || !dialog) {
        delete dialog;
        return;
    }
    const QString address = dialog->address();
    const bool mail = dialog->chosenServices().contains(Service::Mail);
    const bool groupware = dialog->chosenServices().contains(Service::Groupware);
    delete dialog;

    auto setup = new GoogleAccountSetup(KIdentityManagementCore::IdentityManager::self(), this);
    // One sign-in at a time: mail starts its own once the other account is done.
    const auto addMail = [this, setup, address, mail]() {
        // Added only once Google confirmed the sign-in, so no account is left waiting for one.
        const QString signedInAs = mail ? GoogleSignInDialog::signIn(address, false, this) : QString();
        if (signedInAs.isEmpty()) {
            setup->deleteLater();
        } else {
            setup->addMail(signedInAs);
        }
    };
    connect(setup, &GoogleAccountSetup::mailReady, setup, &QObject::deleteLater);
    connect(setup, &GoogleAccountSetup::groupwareCreated, this, [this, addMail](const QString &identifier) {
        const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(identifier);
        QPointer<Akonadi::AgentConfigurationDialog> settings = new Akonadi::AgentConfigurationDialog(instance, this);
        if (settings->exec() != QDialog::Accepted) {
            // Not signed in: no empty account is left behind.
            Akonadi::AgentManager::self()->removeInstance(instance);
        }
        delete settings;
        addMail();
    });
    connect(setup, &GoogleAccountSetup::failed, this, [this, setup, addMail](Service service, const QString &message) {
        KMessageBox::error(this, message, i18nc("@title:window", "Cannot Add the Account"));
        if (service == Service::Groupware) {
            addMail();
        } else {
            setup->deleteLater();
        }
    });
    if (groupware) {
        setup->addGroupware(address);
    } else {
        addMail();
    }
}

void AccountsWindow::addNextcloudAccount()
{
    addNextcloudServices(nullptr);
}

void AccountsWindow::addNextcloudServices(const NextcloudSignIn::Credentials *signIn)
{
    const bool davInstalled = Akonadi::AgentManager::self()->type(QString(davResourceType)).isValid();
    QPointer<NextcloudAccountDialog> dialog = new NextcloudAccountDialog(this);
    const QString missing = i18nc("@info a Nextcloud service", "Needs a part of Opus MC that is not installed");
    if (!davInstalled) {
        dialog->setUnavailable(NextcloudSignIn::Service::CalendarAndTasks, missing);
        dialog->setUnavailable(NextcloudSignIn::Service::Contacts, missing);
    }
    if (!nextcloudNewsInstalled()) {
        dialog->setUnavailable(NextcloudSignIn::Service::News, missing);
    }
    if (!nextcloudNotesInstalled()) {
        dialog->setUnavailable(NextcloudSignIn::Service::Notes, missing);
    }
    if (!nextcloudDeckInstalled()) {
        dialog->setUnavailable(NextcloudSignIn::Service::Deck, missing);
    }
    if (signIn) {
        dialog->useSignIn(*signIn);
    }
    if (dialog->exec() != QDialog::Accepted || !dialog) {
        delete dialog;
        return;
    }
    const NextcloudSignIn::Credentials credentials = dialog->credentials();
    const QSet<NextcloudSignIn::Service> chosen = dialog->chosenServices();
    delete dialog;
    if (signIn) {
        // Removing these accounts must not revoke the desktop account's password.
        KConfigGroup group(KSharedConfig::openConfig(), onlineAccountsGroup);
        QStringList signIns = group.readEntry("SignIns", QStringList());
        const QString key = onlineSignInKey(credentials.server, credentials.user);
        if (!signIns.contains(key)) {
            signIns.append(key);
            group.writeEntry("SignIns", signIns);
            group.sync();
        }
    }

    const bool calendar = chosen.contains(NextcloudSignIn::Service::CalendarAndTasks);
    const bool contacts = chosen.contains(NextcloudSignIn::Service::Contacts);
    if (calendar || contacts) {
        addNextcloudDavAccount(credentials, calendar, contacts);
    }
    for (const NextcloudSignIn::Service service : {NextcloudSignIn::Service::Notes, NextcloudSignIn::Service::Deck}) {
        if (!chosen.contains(service)) {
            continue;
        }
        // An account for the same user and server takes the new app password instead of a second copy.
        const Akonadi::AgentInstance existing = existingAccount(ownResource(service).type, credentials.server, credentials.user);
        if (existing.isValid()) {
            sendNextcloudServiceAccount(service, existing.identifier(), credentials.server, credentials.user, credentials.appPassword, 0);
        } else {
            createNextcloudServiceAccount(service, credentials.server, credentials.user, credentials.appPassword);
        }
    }
#if OPUS_MC_WITH_NEWS
    if (chosen.contains(NextcloudSignIn::Service::News)) {
        // A News account for the same user and server takes the new app password instead of a second copy.
        const Akonadi::AgentInstance existing = existingAccount(nextcloudNewsResourceType, credentials.server, credentials.user);
        if (existing.isValid()) {
            sendNextcloudNewsAccount(existing.identifier(), credentials.server, credentials.user, credentials.appPassword, 0);
            return;
        }
        createNextcloudNewsAccount(credentials.server, credentials.user, credentials.appPassword);
    }
#endif
}

void AccountsWindow::addOnlineAccount()
{
    KConfigGroup group(KSharedConfig::openConfig(), onlineAccountsGroup);
    if (!group.readEntry("Enabled", false)) {
        // Nothing is read from Online Accounts until the user agrees.
        const int choice = KMessageBox::questionTwoActions(
            this,
            i18nc("@info",
                  "Opus MC can use a Nextcloud or ownCloud account you added in KDE's Online Accounts settings, instead of signing in again. "
                  "It then reads the server and user of those accounts, and the password of the one you choose. The accounts set up here keep "
                  "their own copy of it, so removing them leaves the desktop account as it is."),
            i18nc("@title:window", "Use Online Accounts"),
            KGuiItem(i18nc("@action:button", "Use Online Accounts"), u"internet-services-symbolic"_s),
            KStandardGuiItem::cancel());
        if (choice != KMessageBox::PrimaryAction) {
            return;
        }
        group.writeEntry("Enabled", true);
        group.sync();
    }
    const QList<OnlineAccounts::Entry> entries = OnlineAccounts::nextcloudEntries();
    if (entries.isEmpty()) {
        KMessageBox::information(this,
                                 i18nc("@info",
                                       "There is no Nextcloud or ownCloud account with an https address in Online Accounts. Add one in System "
                                       "Settings, Online Accounts, or choose Nextcloud Account… to sign in here."),
                                 i18nc("@title:window", "No Online Accounts"));
        return;
    }
    QStringList names;
    for (const OnlineAccounts::Entry &entry : entries) {
        names.append(entry.displayName());
    }
    bool chosen = false;
    const QString name =
        QInputDialog::getItem(this, i18nc("@title:window", "Nextcloud from Online Accounts"), i18nc("@label:listbox", "Account:"), names, 0, false, &chosen);
    if (!chosen) {
        return;
    }
    const OnlineAccounts::Entry entry = entries.at(std::max<qsizetype>(0, names.indexOf(name)));
    OnlineAccounts::credentials(entry, this, [this](const QString &error, const NextcloudSignIn::Credentials &credentials) {
        if (!error.isEmpty()) {
            KMessageBox::error(this, error, i18nc("@title:window", "Cannot Add the Account"));
            return;
        }
        addNextcloudServices(&credentials);
    });
}

void AccountsWindow::createNextcloudServiceAccount(NextcloudSignIn::Service service, const QUrl &server, const QString &user, const QString &password)
{
    auto create = new Akonadi::AgentInstanceCreateJob(QString(ownResource(service).type), this);
    connect(create, &KJob::result, this, [this, create, service, server, user, password]() {
        if (create->error()) {
            KMessageBox::error(this, create->errorString(), i18nc("@title:window", "Cannot Add the Account"));
            return;
        }
        Akonadi::AgentInstance instance = create->instance();
        instance.setName(service == NextcloudSignIn::Service::Deck
                             ? i18nc("@item account name, %1 is the user and %2 the server", "Nextcloud Deck (%1 on %2)", user, server.host())
                             : i18nc("@item account name, %1 is the user and %2 the server", "Nextcloud Notes (%1 on %2)", user, server.host()));
        sendNextcloudServiceAccount(service, instance.identifier(), server, user, password, 0);
    });
    create->start();
}

void AccountsWindow::sendNextcloudServiceAccount(NextcloudSignIn::Service service,
                                                 const QString &identifier,
                                                 const QUrl &server,
                                                 const QString &user,
                                                 const QString &password,
                                                 int attempt)
{
    const OwnResource resource = ownResource(service);
    const QString dbusService = Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier);
    QDBusMessage message = QDBusMessage::createMethodCall(dbusService, resource.path, resource.interface, u"configureAccount"_s);
    message << server.toString() << user << password;
    auto watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=, this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        if (!call->isError()) {
            return;
        }
        // A new resource may still be starting.
        if (attempt < 20) {
            QTimer::singleShot(500, this, [=, this]() {
                sendNextcloudServiceAccount(service, identifier, server, user, password, attempt + 1);
            });
            return;
        }
        KMessageBox::error(this,
                           service == NextcloudSignIn::Service::Deck
                               ? i18nc("@info %1 is the error message", "The Nextcloud Deck account could not be set up: %1", call->error().message())
                               : i18nc("@info %1 is the error message", "The Nextcloud Notes account could not be set up: %1", call->error().message()),
                           i18nc("@title:window", "Cannot Set Up the Account"));
    });
}

void AccountsWindow::addNextcloudDavAccount(const NextcloudSignIn::Credentials &credentials, bool calendar, bool contacts)
{
    // The DAV resource reads passwords only from the system keychain, one per protocol.
    const QString url = NextcloudSignIn::davUrl(credentials.server);
    QStringList protocols;
    if (calendar) {
        protocols.append(u"CalDav"_s);
    }
    if (contacts) {
        protocols.append(u"CardDav"_s);
    }
    auto remaining = std::make_shared<int>(protocols.size());
    auto failed = std::make_shared<bool>(false);
    for (const QString &protocol : std::as_const(protocols)) {
        auto job = new QKeychain::WritePasswordJob(u"Passwords"_s, this);
        job->setKey(NextcloudSignIn::davPasswordKey(url, protocol, credentials.user));
        job->setTextData(credentials.appPassword);
        connect(job, &QKeychain::Job::finished, this, [this, credentials, calendar, contacts, remaining, failed](QKeychain::Job *finished) {
            if (*failed) {
                return;
            }
            if (finished->error() != QKeychain::NoError) {
                *failed = true;
                KMessageBox::error(this,
                                   i18nc("@info %1 is the error message",
                                         "The Nextcloud password could not be stored in the system keychain, so the calendar and contacts account "
                                         "was not added: %1",
                                         finished->errorString()),
                                   i18nc("@title:window", "Cannot Add the Account"));
                return;
            }
            if (--*remaining > 0) {
                return;
            }
            auto create = new Akonadi::AgentInstanceCreateJob(QString(davResourceType), this);
            connect(create, &KJob::result, this, [this, create, credentials, calendar, contacts]() {
                if (create->error()) {
                    KMessageBox::error(this, create->errorString(), i18nc("@title:window", "Cannot Add the Account"));
                    return;
                }
                Akonadi::AgentInstance instance = create->instance();
                const QString name =
                    i18nc("@item account name, %1 is the user and %2 the server", "Nextcloud (%1 on %2)", credentials.user, credentials.server.host());
                instance.setName(name);
                configureNextcloudDav(instance.identifier(),
                                      name,
                                      credentials.user,
                                      NextcloudSignIn::davRemoteUrls(credentials.server, credentials.user, calendar, contacts),
                                      0);
            });
            create->start();
        });
        job->start();
    }
}

void AccountsWindow::configureNextcloudDav(const QString &identifier, const QString &name, const QString &user, const QStringList &remoteUrls, int attempt)
{
    auto first = new QDBusPendingCallWatcher(callDavSettings(identifier, u"setDisplayName"_s, {name}), this);
    connect(first, &QDBusPendingCallWatcher::finished, this, [=, this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        if (call->isError()) {
            // A new resource may still be starting.
            if (attempt < 20) {
                QTimer::singleShot(500, this, [=, this]() {
                    configureNextcloudDav(identifier, name, user, remoteUrls, attempt + 1);
                });
                return;
            }
            KMessageBox::error(this,
                               i18nc("@info %1 is the error message", "The Nextcloud account could not be set up: %1", call->error().message()),
                               i18nc("@title:window", "Cannot Set Up the Account"));
            return;
        }
        // The calls arrive in order; every event stays offline (#252).
        (void)callDavSettings(identifier, u"setDefaultUsername"_s, {user});
        (void)callDavSettings(identifier, u"setRemoteUrls"_s, {remoteUrls});
        (void)callDavSettings(identifier, u"setLimitSyncRange"_s, {false});
        auto saved = new QDBusPendingCallWatcher(callDavSettings(identifier, u"save"_s), this);
        connect(saved, &QDBusPendingCallWatcher::finished, this, [this, identifier](QDBusPendingCallWatcher *saveCall) {
            saveCall->deleteLater();
            if (saveCall->isError()) {
                KMessageBox::error(this,
                                   i18nc("@info %1 is the error message", "The Nextcloud account could not be set up: %1", saveCall->error().message()),
                                   i18nc("@title:window", "Cannot Set Up the Account"));
                return;
            }
            Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(identifier);
            instance.reconfigure();
            instance.synchronize();
        });
    });
}

#if OPUS_MC_WITH_NEWS
void AccountsWindow::createNextcloudNewsAccount(const QUrl &server, const QString &user, const QString &password)
{
    auto create = new Akonadi::AgentInstanceCreateJob(QString(nextcloudNewsResourceType), this);
    connect(create, &KJob::result, this, [this, create, server, user, password]() {
        if (create->error()) {
            KMessageBox::error(this, create->errorString(), i18nc("@title:window", "Cannot Add the Account"));
            return;
        }
        Akonadi::AgentInstance instance = create->instance();
        instance.setName(i18nc("@item account name, %1 is the user and %2 the server", "Nextcloud News (%1 on %2)", user, server.host()));
        sendNextcloudNewsAccount(instance.identifier(), server, user, password, 0);
    });
    create->start();
}

void AccountsWindow::editNextcloudNewsAccount(const Akonadi::AgentInstance &instance)
{
    // The resource keeps the address and user in its settings; the password stays in the keychain.
    const KConfig settings(Akonadi::ServerManager::addNamespace(instance.identifier()) + u"rc"_s, KConfig::SimpleConfig);
    const KConfigGroup general(&settings, u"General"_s);
    QPointer<NextcloudNewsAccountDialog> dialog =
        new NextcloudNewsAccountDialog(this, QUrl(general.readEntry("ServerUrl", QString())), general.readEntry("UserName", QString()));
    if (dialog->exec() == QDialog::Accepted && dialog) {
        sendNextcloudNewsAccount(instance.identifier(), dialog->server(), dialog->user(), dialog->appPassword(), 0);
    }
    delete dialog;
}

void AccountsWindow::sendNextcloudNewsAccount(const QString &identifier, const QUrl &server, const QString &user, const QString &password, int attempt)
{
    const QString service = Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier);
    QDBusMessage message = QDBusMessage::createMethodCall(service, u"/NextcloudNews"_s, u"org.kde.opusmc.NextcloudNews"_s, u"configureAccount"_s);
    message << server.toString() << user << password;
    auto watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [=, this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        if (!call->isError()) {
            return;
        }
        // A new resource may still be starting.
        if (attempt < 20) {
            QTimer::singleShot(500, this, [=, this]() {
                sendNextcloudNewsAccount(identifier, server, user, password, attempt + 1);
            });
            return;
        }
        KMessageBox::error(this,
                           i18nc("@info %1 is the error message", "The Nextcloud News account could not be set up: %1", call->error().message()),
                           i18nc("@title:window", "Cannot Set Up the Account"));
    });
}
#endif

void AccountsWindow::removeCurrentAccount()
{
    const int row = mModel->rowOf(currentAccount());
    if (row < 0) {
        return;
    }
    const AccountRecord record = mModel->accountAt(row);
    if (!AccountListModel::availableActions(record).testFlag(AccountListModel::Action::Remove)) {
        return;
    }
    const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(record.identifier);
    const NextcloudSignIn::SignIn signIn = nextcloudSignIn(instance);
    if (!signIn.isValid()) {
        if (KMessageBox::warningContinueCancel(this,
                                               AccountListModel::removalQuestion(record),
                                               i18nc("@title:window", "Remove Account"),
                                               KStandardGuiItem::remove(),
                                               KStandardGuiItem::cancel(),
                                               QString(),
                                               KMessageBox::Dangerous)
            != KMessageBox::Continue) {
            return;
        }
        Akonadi::AgentManager::self()->removeInstance(instance);
        return;
    }

    // Another account, such as News beside calendars and contacts, may use the same app password.
    bool shared = false;
    const Akonadi::AgentInstance::List instances = Akonadi::AgentManager::self()->instances();
    for (const Akonadi::AgentInstance &other : instances) {
        if (other.identifier() != instance.identifier() && nextcloudSignIn(other).sameAs(signIn)) {
            shared = true;
            break;
        }
    }
    if (shared || fromOnlineAccounts(signIn)) {
        // A sign-in from Online Accounts is never revoked: the desktop account still uses its password.
        const QString kept = shared ? i18nc("@info %1 is the server", "Its sign-in to %1 stays, as another account still uses it.", signIn.server.host())
                                    : i18nc("@info", "Its sign-in comes from KDE Online Accounts and stays there.");
        if (KMessageBox::warningContinueCancel(this,
                                               AccountListModel::removalQuestion(record) + u"\n\n"_s + kept,
                                               i18nc("@title:window", "Remove Account"),
                                               KStandardGuiItem::remove(),
                                               KStandardGuiItem::cancel(),
                                               QString(),
                                               KMessageBox::Dangerous)
            == KMessageBox::Continue) {
            if (!shared) {
                KConfigGroup group(KSharedConfig::openConfig(), onlineAccountsGroup);
                QStringList signIns = group.readEntry("SignIns", QStringList());
                signIns.removeAll(onlineSignInKey(signIn.server, signIn.user));
                group.writeEntry("SignIns", signIns);
                group.sync();
            }
            removeNextcloudAccount(instance, signIn, shared, false);
        }
        return;
    }
    const int choice = KMessageBox::warningTwoActionsCancel(
        this,
        AccountListModel::removalQuestion(record) + u"\n\n"_s
            + i18nc("@info %1 is the server",
                    "Opus MC can also revoke its access on %1, so its app password stops working there. This needs a connection; you can also "
                    "revoke it later in Nextcloud under Personal settings, Security.",
                    signIn.server.host()),
        i18nc("@title:window", "Remove Account"),
        KGuiItem(i18nc("@action:button", "Remove and Revoke Access"), u"list-remove-symbolic"_s),
        KGuiItem(i18nc("@action:button", "Remove Only"), u"list-remove-symbolic"_s),
        KStandardGuiItem::cancel(),
        QString(),
        KMessageBox::Dangerous);
    if (choice == KMessageBox::Cancel) {
        return;
    }
    removeNextcloudAccount(instance, signIn, false, choice == KMessageBox::PrimaryAction);
}

void AccountsWindow::removeNextcloudAccount(const Akonadi::AgentInstance &instance, const NextcloudSignIn::SignIn &signIn, bool shared, bool revoke)
{
    // Where the account keeps its app password: the DAV resource's keys, or the News, Notes, or Deck resource's own entry.
    const QString type = instance.type().identifier();
    const bool ownEntry = isOwnNextcloudResource(type);
    const QString service = type == nextcloudNewsResourceType ? u"opus-mc-nextcloud-news"_s
        : type == nextcloudNotesResourceType                  ? u"opus-mc-nextcloud-notes"_s
        : type == nextcloudDeckResourceType                   ? u"opus-mc-nextcloud-deck"_s
                                                              : u"Passwords"_s;
    QStringList keys = ownEntry ? QStringList{instance.identifier()} : signIn.davPasswordKeys;
    if (shared && !ownEntry) {
        // Another DAV account for the same sign-in reads the same keys.
        keys.clear();
    }
    const QString host = signIn.server.host();
    const auto forget = [this, service, keys]() {
        for (const QString &key : keys) {
            auto job = new QKeychain::DeletePasswordJob(service, this);
            job->setKey(key);
            job->start();
        }
    };
    if (!revoke || keys.isEmpty()) {
        Akonadi::AgentManager::self()->removeInstance(instance);
        forget();
        return;
    }
    // The password is read before the account goes, then revoked; the account is removed either way.
    auto read = new QKeychain::ReadPasswordJob(service, this);
    read->setKey(keys.constFirst());
    connect(read, &QKeychain::Job::finished, this, [this, read, instance, signIn, host, forget]() {
        const QString password = read->error() == QKeychain::NoError ? read->textData() : QString();
        Akonadi::AgentManager::self()->removeInstance(instance);
        const auto report = [this, host](const QString &error) {
            KMessageBox::information(this,
                                     i18nc("@info %1 is the server, %2 the reason",
                                           "The account was removed, but its access on %1 could not be revoked: %2\nRevoke it in Nextcloud under "
                                           "Personal settings, Security.",
                                           host,
                                           error),
                                     i18nc("@title:window", "Access Not Revoked"));
        };
        if (password.isEmpty()) {
            forget();
            report(i18nc("@info", "Its app password was not found in the system keychain."));
            return;
        }
        auto network = new QNetworkAccessManager(this);
        NextcloudSignIn::revokeAppPassword(network, {signIn.server, signIn.user, password}, this, [network, forget, report](const QString &error) {
            network->deleteLater();
            forget();
            if (!error.isEmpty()) {
                report(error);
            }
        });
    });
    read->start();
}

void AccountsWindow::updatePendingChanges()
{
    const QList<ConflictReport::Conflict> conflicts = ConflictReport::read(ConflictReport::path());
    const KConfigGroup group = KSharedConfig::openStateConfig()->group(configGroupName);
    for (int row = 0; row < mModel->rowCount(); ++row) {
        const QString identifier = mModel->accountAt(row).identifier;
        mModel->setPendingChanges(identifier, ChangeJournal::pendingChanges(ChangeJournal::path(identifier)).value_or(0));
        const QDateTime seen = QDateTime::fromString(group.readEntry(conflictsSeenKey(identifier), QString()), Qt::ISODate);
        mModel->setConflicts(identifier, ConflictReport::unseen(conflicts, identifier, seen));
    }
}

void AccountsWindow::updateConflictMessage()
{
    // The selected account when it had conflicts, otherwise the first one that had.
    QString identifier;
    const QModelIndex current = mView->currentIndex();
    if (current.isValid() && current.data(AccountListModel::ConflictsRole).toInt() > 0) {
        identifier = current.data(AccountListModel::IdentifierRole).toString();
    }
    for (int row = 0; identifier.isEmpty() && row < mSortedModel->rowCount(); ++row) {
        const QModelIndex index = mSortedModel->index(row, AccountListModel::NameColumn);
        if (index.data(AccountListModel::ConflictsRole).toInt() > 0) {
            identifier = index.data(AccountListModel::IdentifierRole).toString();
        }
    }
    mConflictAccount = identifier;
    if (identifier.isEmpty()) {
        mConflictMessage->animatedHide();
        return;
    }
    const QModelIndex row = mModel->index(mModel->rowOf(identifier), AccountListModel::NameColumn);
    const QString text = i18nc("@info %1 is an account name, %2 a sentence that reports conflicts",
                               "%1: %2",
                               row.data(Qt::DisplayRole).toString(),
                               AccountListModel::conflictsReport(mModel->conflicts(identifier)));
    if (mConflictMessage->text() != text) {
        mConflictMessage->setText(text);
    }
    if (!mConflictMessage->isVisible()) {
        mConflictMessage->animatedShow();
    }
}

void AccountsWindow::dismissConflicts()
{
    const QString identifier = mConflictAccount;
    const QList<ConflictReport::Conflict> conflicts = mModel->conflicts(identifier);
    if (identifier.isEmpty() || conflicts.isEmpty()) {
        return;
    }
    QDateTime latest;
    for (const ConflictReport::Conflict &conflict : conflicts) {
        if (!latest.isValid() || conflict.time > latest) {
            latest = conflict.time;
        }
    }
    KConfigGroup group = KSharedConfig::openStateConfig()->group(configGroupName);
    group.writeEntry(conflictsSeenKey(identifier), latest.toString(Qt::ISODate));
    group.sync();
    mModel->setConflicts(identifier, {});
}

#include "moc_accountswindow.cpp"
