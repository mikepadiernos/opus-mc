/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "maintoolbaractions.h"

#include <KActionCollection>
#include <KActionMenu>
#include <KLocalizedString>
#include <QAction>
#include <QActionGroup>
#include <QIcon>
#include <QToolButton>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
struct FeatureInfo {
    const char *actionName;
    const char *iconName;
};

constexpr FeatureInfo featureInfo[] = {
    {MainToolBarActions::mailActionName, "mail-message-symbolic"},
    {MainToolBarActions::calendarActionName, "view-calendar-symbolic"},
    {MainToolBarActions::contactsActionName, "view-pim-contacts-symbolic"},
    {MainToolBarActions::newsActionName, "rss-symbolic"},
    {MainToolBarActions::tasksActionName, "view-pim-tasks-symbolic"},
    {MainToolBarActions::notesActionName, "view-pim-notes-symbolic"},
};

constexpr MainToolBarActions::Feature allFeatures[] = {
    MainToolBarActions::Feature::Mail,
    MainToolBarActions::Feature::Calendar,
    MainToolBarActions::Feature::Contacts,
    MainToolBarActions::Feature::News,
    MainToolBarActions::Feature::Tasks,
    MainToolBarActions::Feature::Notes,
};
} // namespace

MainToolBarActions::MainToolBarActions(KActionCollection *collection, QObject *parent)
    : QObject(parent)
    , mCollection(collection)
    , mFeatureGroup(new QActionGroup(this))
{
    mFeatureGroup->setExclusive(true);
    createFeatureActions();
    createSyncAction();
    createApplicationMenu();
    // The main window creates the hamburger menu; the sidebar shows only
    // symbolic icons.
    if (QAction *hamburger = existingAction(hamburgerMenuActionName)) {
        hamburger->setIcon(QIcon::fromTheme(u"application-menu-symbolic"_s));
    }
}

MainToolBarActions::~MainToolBarActions() = default;

QAction *MainToolBarActions::existingAction(const char *name) const
{
    return mCollection->action(QLatin1StringView(name));
}

QString MainToolBarActions::featureName(Feature feature)
{
    switch (feature) {
    case Feature::Mail:
        return i18nc("@action feature area", "Mail");
    case Feature::Calendar:
        return i18nc("@action feature area", "Calendar");
    case Feature::Contacts:
        return i18nc("@action feature area", "Contacts");
    case Feature::News:
        return i18nc("@action feature area: RSS and Atom feeds", "News");
    case Feature::Tasks:
        return i18nc("@action feature area", "Tasks");
    case Feature::Notes:
        return i18nc("@action feature area", "Notes");
    }
    return {};
}

void MainToolBarActions::createFeatureActions()
{
    for (const Feature feature : allFeatures) {
        const FeatureInfo &info = featureInfo[index(feature)];
        auto action = new QAction(QIcon::fromTheme(QLatin1StringView(info.iconName)), featureName(feature), this);
        action->setCheckable(true);
        mFeatureGroup->addAction(action);
        mCollection->addAction(QLatin1StringView(info.actionName), action);
        mFeatureActions[index(feature)] = action;
        connect(action, &QAction::triggered, this, [this, feature]() {
            if (!mFeatureAvailable[index(feature)]) {
                return;
            }
            mActiveFeature = feature;
            for (const Feature other : allFeatures) {
                updateFeatureAction(other);
            }
            updateSyncAction();
            Q_EMIT featureRequested(feature);
        });
    }
    for (const Feature feature : allFeatures) {
        updateFeatureAction(feature);
    }
}

void MainToolBarActions::updateFeatureAction(Feature feature)
{
    QAction *action = mFeatureActions[index(feature)];
    const bool available = mFeatureAvailable[index(feature)];
    const QString name = featureName(feature);
    action->setEnabled(available);
    action->setChecked(available && feature == mActiveFeature);
    QString tip;
    if (!available && !mUnavailableReasons[index(feature)].isEmpty()) {
        tip = mUnavailableReasons[index(feature)];
    } else if (!available) {
        tip = i18nc("@info:tooltip %1 is a feature area such as Calendar", "%1 is not available yet", name);
    } else if (feature == mActiveFeature) {
        tip = i18nc("@info:tooltip %1 is a feature area such as Mail", "%1 (current)", name);
    } else {
        tip = i18nc("@info:tooltip %1 is a feature area such as Mail", "Switch to %1", name);
    }
    action->setToolTip(tip);
    action->setStatusTip(tip);
    action->setWhatsThis(tip);
}

void MainToolBarActions::createSyncAction()
{
    mSyncAction = new QAction(QIcon::fromTheme(u"view-refresh-symbolic"_s), i18nc("@action", "Sync"), this);
    mCollection->addAction(QLatin1StringView(syncActionName), mSyncAction);
    mCheckMailAction = existingAction(checkMailActionName);
    if (mCheckMailAction) {
        connect(mCheckMailAction, &QAction::changed, this, &MainToolBarActions::updateSyncAction);
    }
    connect(mSyncAction, &QAction::triggered, this, [this]() {
        if (mActiveFeature == Feature::Mail && mCheckMailAction && mCheckMailAction->isEnabled()) {
            mCheckMailAction->trigger();
        }
    });
    updateSyncAction();
}

void MainToolBarActions::updateSyncAction()
{
    const QString name = featureName(mActiveFeature);
    // Only Mail has a synchronization command; never widen Sync to other data.
    const bool canSync = mActiveFeature == Feature::Mail && mCheckMailAction;
    mSyncAction->setEnabled(canSync && mCheckMailAction->isEnabled());
    QString tip;
    if (!canSync) {
        tip = i18nc("@info:tooltip %1 is a feature area such as Mail", "Sync is not available for %1", name);
    } else if (!mCheckMailAction->isEnabled()) {
        tip = i18nc("@info:tooltip", "Sync Mail: no account can be checked right now");
    } else {
        tip = i18nc("@info:tooltip", "Sync Mail: check every account for new messages");
    }
    mSyncAction->setToolTip(tip);
    mSyncAction->setStatusTip(tip);
    mSyncAction->setWhatsThis(tip);
}

void MainToolBarActions::followAction(QAction *wrapper, QAction *wrapped)
{
    if (!wrapped) {
        wrapper->setEnabled(false);
        wrapper->setVisible(false);
        return;
    }
    auto sync = [wrapper, wrapped]() {
        wrapper->setEnabled(wrapped->isEnabled());
    };
    connect(wrapped, &QAction::changed, wrapper, sync);
    connect(wrapper, &QAction::triggered, wrapped, [wrapped]() {
        if (wrapped->isEnabled()) {
            wrapped->trigger();
        }
    });
    sync();
}

void MainToolBarActions::createApplicationMenu()
{
    mApplicationMenu = new KActionMenu(QIcon::fromTheme(u"applications-system-symbolic"_s), i18nc("@action", "Application"), this);
    mApplicationMenu->setPopupMode(QToolButton::InstantPopup);
    const QString menuTip = i18nc("@info:tooltip", "Accounts, network, activities, history, and logs");
    mApplicationMenu->setToolTip(menuTip);
    mApplicationMenu->setStatusTip(menuTip);
    mCollection->addAction(QLatin1StringView(applicationMenuActionName), mApplicationMenu);

    // Network wraps the existing Work Offline / Work Online command. The main
    // widget recreates that action when its layout is rebuilt, so the wrapper
    // is re-pointed in refreshWrappedActions() rather than adding it directly.
    mNetworkAction = new QAction(this);
    mCollection->addAction(QLatin1StringView(networkMenuActionName), mNetworkAction);
    connect(mNetworkAction, &QAction::triggered, this, [this]() {
        if (mWrappedNetworkAction && mWrappedNetworkAction->isEnabled()) {
            mWrappedNetworkAction->trigger();
        }
    });

    mAccountsAction = new QAction(QIcon::fromTheme(u"system-users-symbolic"_s), i18nc("@action", "Accounts…"), this);
    const QString accountsTip = i18nc("@info:tooltip", "Show every account and whether it is online");
    mAccountsAction->setToolTip(accountsTip);
    mAccountsAction->setStatusTip(accountsTip);
    mCollection->addAction(QLatin1StringView(accountsActionName), mAccountsAction);
    connect(mAccountsAction, &QAction::triggered, this, &MainToolBarActions::accountsRequested);
    mApplicationMenu->addAction(mAccountsAction);
    mApplicationMenu->addAction(mNetworkAction);

    mActivitiesAction = new QAction(QIcon::fromTheme(u"view-process-system-symbolic"_s), QString(), this);
    mCollection->addAction(QLatin1StringView(activitiesActionName), mActivitiesAction);
    connect(mActivitiesAction, &QAction::triggered, this, &MainToolBarActions::activitiesRequested);
    mApplicationMenu->addAction(mActivitiesAction);
    updateActivitiesAction();

    mHistoryAction = new QAction(QIcon::fromTheme(u"view-history-symbolic"_s), i18nc("@action", "Folder History…"), this);
    const QString historyTip = i18nc("@info:tooltip", "Choose a recently opened folder");
    mHistoryAction->setToolTip(historyTip);
    mHistoryAction->setStatusTip(historyTip);
    mCollection->addAction(QLatin1StringView(historyActionName), mHistoryAction);
    followAction(mHistoryAction, existingAction(folderHistoryActionName));
    mApplicationMenu->addAction(mHistoryAction);

    mLogsAction = new QAction(QIcon::fromTheme(u"view-list-text-symbolic"_s), i18nc("@action", "Logs…"), this);
    const QString logsTip = i18nc("@info:tooltip", "Open the mail filter log");
    mLogsAction->setToolTip(logsTip);
    mLogsAction->setStatusTip(logsTip);
    mCollection->addAction(QLatin1StringView(logsActionName), mLogsAction);
    mFilterLogAction = existingAction(filterLogActionName);
    followAction(mLogsAction, mFilterLogAction);
    mApplicationMenu->addAction(mLogsAction);
    updateLogsAction();
    refreshWrappedActions();
}

void MainToolBarActions::refreshWrappedActions()
{
    QAction *network = existingAction(networkActionName);
    if (network != mWrappedNetworkAction) {
        disconnect(mNetworkConnection);
        mWrappedNetworkAction = network;
        if (network) {
            mNetworkConnection = connect(network, &QAction::changed, this, &MainToolBarActions::updateNetworkAction);
        }
    }
    updateNetworkAction();
}

void MainToolBarActions::updateNetworkAction()
{
    if (!mWrappedNetworkAction) {
        mNetworkAction->setText(i18nc("@action", "Network"));
        mNetworkAction->setIcon(QIcon::fromTheme(u"network-wired-symbolic"_s));
        mNetworkAction->setEnabled(false);
        const QString tip = i18nc("@info:tooltip", "Network state is not available");
        mNetworkAction->setToolTip(tip);
        mNetworkAction->setStatusTip(tip);
        return;
    }
    // The wrapped command's text names the change it makes, such as
    // "Work Offline", so it doubles as the current network state.
    mNetworkAction->setText(mWrappedNetworkAction->text());
    mNetworkAction->setIcon(mWrappedNetworkAction->icon().isNull() ? QIcon::fromTheme(u"network-wired-symbolic"_s) : mWrappedNetworkAction->icon());
    mNetworkAction->setEnabled(mWrappedNetworkAction->isEnabled());
    const QString tip = i18nc("@info:tooltip", "Switch between working online and offline");
    mNetworkAction->setToolTip(tip);
    mNetworkAction->setStatusTip(tip);
}

void MainToolBarActions::updateActivitiesAction()
{
    QString text;
    QString tip;
    if (mActiveOperations > 0) {
        text = i18ncp("@action", "Activities (%1 running)", "Activities (%1 running)", mActiveOperations);
        tip = i18nc("@info:tooltip", "Show background mail operations and their progress");
    } else if (mFailedOperations > 0) {
        text = i18ncp("@action", "Activities (%1 failed)", "Activities (%1 failed)", mFailedOperations);
        tip = i18nc("@info:tooltip", "Some background mail operations failed; show what happened and retry");
    } else {
        text = i18nc("@action", "Activities (idle)");
        tip = i18nc("@info:tooltip", "No background mail operations are running; show recent ones");
    }
    mActivitiesAction->setText(text);
    mActivitiesAction->setToolTip(tip);
    mActivitiesAction->setStatusTip(tip);
}

void MainToolBarActions::updateLogsAction()
{
    // Opening the menu never turns debugging on; the entry only appears when
    // the user has already enabled debug logging.
    mLogsAction->setVisible(mFilterLogAction && mDebugLoggingEnabled);
}

QAction *MainToolBarActions::featureAction(Feature feature) const
{
    return mFeatureActions[index(feature)];
}

QAction *MainToolBarActions::syncAction() const
{
    return mSyncAction;
}

KActionMenu *MainToolBarActions::applicationMenu() const
{
    return mApplicationMenu;
}

QAction *MainToolBarActions::networkAction() const
{
    return mNetworkAction;
}

QAction *MainToolBarActions::accountsAction() const
{
    return mAccountsAction;
}

QAction *MainToolBarActions::activitiesAction() const
{
    return mActivitiesAction;
}

QAction *MainToolBarActions::historyAction() const
{
    return mHistoryAction;
}

QAction *MainToolBarActions::logsAction() const
{
    return mLogsAction;
}

MainToolBarActions::Feature MainToolBarActions::activeFeature() const
{
    return mActiveFeature;
}

bool MainToolBarActions::isFeatureAvailable(Feature feature) const
{
    return mFeatureAvailable[index(feature)];
}

void MainToolBarActions::setFeatureAvailable(Feature feature, bool available, const QString &unavailableReason)
{
    // Mail is the application's core feature and always stays available.
    if (feature == Feature::Mail) {
        return;
    }
    const QString reason = available ? QString() : unavailableReason;
    if (mFeatureAvailable[index(feature)] == available) {
        if (mUnavailableReasons[index(feature)] != reason) {
            mUnavailableReasons[index(feature)] = reason;
            updateFeatureAction(feature);
        }
        return;
    }
    mFeatureAvailable[index(feature)] = available;
    mUnavailableReasons[index(feature)] = reason;
    if (!available && mActiveFeature == feature) {
        mActiveFeature = Feature::Mail;
        for (const Feature other : allFeatures) {
            updateFeatureAction(other);
        }
        updateSyncAction();
        return;
    }
    updateFeatureAction(feature);
}

void MainToolBarActions::setActiveOperationCount(int count)
{
    count = std::max(0, count);
    if (count == mActiveOperations) {
        return;
    }
    mActiveOperations = count;
    updateActivitiesAction();
}

void MainToolBarActions::setFailedOperationCount(int count)
{
    count = std::max(0, count);
    if (count == mFailedOperations) {
        return;
    }
    mFailedOperations = count;
    updateActivitiesAction();
}

void MainToolBarActions::setDebugLoggingEnabled(bool enabled)
{
    if (enabled == mDebugLoggingEnabled) {
        return;
    }
    mDebugLoggingEnabled = enabled;
    updateLogsAction();
}
} // namespace KMail

#include "moc_maintoolbaractions.cpp"
