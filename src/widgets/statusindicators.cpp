/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "statusindicators.h"

#include <KLocalizedString>

#include <QHBoxLayout>
#include <QIcon>
#include <QMenu>
#include <QToolButton>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
StatusIndicators::StatusIndicators(QWidget *parent)
    : QWidget(parent)
    , mConnection(addButton(connectionName))
    , mAttention(addButton(attentionName))
    , mPending(addButton(pendingName))
    , mOutbox(addButton(outboxName))
    , mOperations(addButton(operationsName))
    , mSignIn(addButton(signInName))
    , mSyncing(addButton(syncingName))
    , mPendingKeys(addButton(pendingKeysName))
    , mSignInMenu(new QMenu(this))
{
    setObjectName(u"statusIndicators"_s);
    auto layout = new QHBoxLayout(this);
    layout->setContentsMargins({});
    // The keys being typed first, nearest the message; Sign In before the problems it fixes.
    for (QToolButton *button : {mPendingKeys, mConnection, mSignIn, mAttention, mSyncing, mPending, mOutbox, mOperations}) {
        layout->addWidget(button);
    }

    mSignIn->setIcon(QIcon::fromTheme(u"dialog-password-symbolic"_s));
    mSignIn->setText(i18nc("@action:button status bar", "Sign In"));
    mSyncing->setIcon(QIcon::fromTheme(u"view-refresh-symbolic"_s));
    mPendingKeys->setIcon(QIcon::fromTheme(u"input-keyboard-symbolic"_s));
    mPendingKeys->setToolTip(i18nc("@info:tooltip", "The keys typed so far of a shortcut. Type the next key, or press Escape to cancel."));
    mPendingKeys->setFocusPolicy(Qt::NoFocus);

    mAttention->setIcon(QIcon::fromTheme(u"data-warning-symbolic"_s));
    mPending->setIcon(QIcon::fromTheme(u"state-sync"_s));
    mPending->setToolTip(i18nc("@info:tooltip",
                               "Changes made on this computer that are waiting to be sent to their accounts. They are sent in order when the "
                               "accounts are online. Click to open Accounts."));
    mOutbox->setIcon(QIcon::fromTheme(u"mail-folder-outbox"_s));
    mOutbox->setToolTip(i18nc("@info:tooltip", "Mail waiting in the outbox. It is sent when you are online. Click to open the outbox."));
    mOperations->setToolTip(i18nc("@info:tooltip", "Open Mail Operations"));

    connect(mConnection, &QToolButton::clicked, this, [this]() {
        if (mConnectionState == Connection::WorkingOffline) {
            Q_EMIT goOnlineRequested();
        }
    });
    connect(mAttention, &QToolButton::clicked, this, &StatusIndicators::accountsRequested);
    connect(mPending, &QToolButton::clicked, this, &StatusIndicators::accountsRequested);
    connect(mOutbox, &QToolButton::clicked, this, &StatusIndicators::outboxRequested);
    connect(mOperations, &QToolButton::clicked, this, &StatusIndicators::operationsRequested);
    connect(mSyncing, &QToolButton::clicked, this, &StatusIndicators::accountsRequested);
    // One account signs in at once; several are chosen from a menu.
    connect(mSignIn, &QToolButton::clicked, this, [this]() {
        if (mSignInAccounts.size() == 1) {
            Q_EMIT signInRequested(mSignInAccounts.constFirst().identifier);
        }
    });

    setConnection(Connection::Online);
    setAttention(0, {});
    setPendingChanges(0);
    setOutboxCount(0);
    setOperationCounts(0, 0);
    setSignIn({});
    setSyncing({});
    setPendingKeys({});
}

StatusIndicators::~StatusIndicators() = default;

QToolButton *StatusIndicators::addButton(const char *name)
{
    auto button = new QToolButton(this);
    button->setObjectName(QLatin1StringView(name));
    button->setAutoRaise(true);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    return button;
}

void StatusIndicators::setConnection(Connection connection)
{
    mConnectionState = connection;
    switch (connection) {
    case Connection::Online:
        mConnection->hide();
        return;
    case Connection::WorkingOffline:
        mConnection->setIcon(QIcon::fromTheme(u"network-offline-symbolic"_s));
        mConnection->setText(i18nc("@action:button status bar", "Offline"));
        mConnection->setCursor(Qt::PointingHandCursor);
        break;
    case Connection::NoNetwork:
        mConnection->setIcon(QIcon::fromTheme(u"network-disconnect-symbolic"_s));
        mConnection->setText(i18nc("@info status bar", "No network"));
        mConnection->unsetCursor();
        break;
    }
    updateConnectionToolTip();
    mConnection->show();
}

void StatusIndicators::updateConnectionToolTip()
{
    QString text;
    switch (mConnectionState) {
    case Connection::Online:
        return;
    case Connection::WorkingOffline:
        text = i18nc("@info:tooltip",
                     "Working offline. Everything stays readable, and changes are kept on this computer and sent when you go "
                     "online. Click to go online.");
        break;
    case Connection::NoNetwork:
        text = i18nc("@info:tooltip",
                     "No network connection. Everything stays readable, and changes are kept on this computer and sent when "
                     "the connection returns.");
        break;
    }
    if (!mLastSynced.isEmpty()) {
        text = i18nc("@info:tooltip %1 says what working offline means, %2 lists when each account last synced", "%1\n\n%2", text, mLastSynced);
    }
    mConnection->setToolTip(text);
}

StatusIndicators::Connection StatusIndicators::connection() const
{
    return mConnectionState;
}

void StatusIndicators::setAttention(int accounts, const QString &details)
{
    mAttention->setText(i18ncp("@action:button status bar", "1 account needs attention", "%1 accounts need attention", accounts));
    mAttention->setToolTip(details.isEmpty() ? i18nc("@info:tooltip", "Click to open Accounts.")
                                             : i18nc("@info:tooltip %1 lists the accounts and their problems", "%1\nClick to open Accounts.", details));
    mAttention->setVisible(accounts > 0);
}

void StatusIndicators::setPendingChanges(qint64 count)
{
    mPending->setText(i18ncp("@action:button status bar", "1 change to sync", "%1 changes to sync", count));
    mPending->setVisible(count > 0);
}

void StatusIndicators::setOutboxCount(qint64 count)
{
    mOutbox->setText(i18ncp("@action:button status bar", "1 message to send", "%1 messages to send", count));
    mOutbox->setVisible(count > 0);
}

void StatusIndicators::setOperationCounts(int running, int failed)
{
    if (failed > 0) {
        mOperations->setIcon(QIcon::fromTheme(u"dialog-warning-symbolic"_s));
        mOperations->setText(i18ncp("@action:button status bar, background jobs", "1 failed", "%1 failed", failed));
    } else {
        mOperations->setIcon(QIcon::fromTheme(u"view-refresh-symbolic"_s));
        mOperations->setText(i18ncp("@action:button status bar, background jobs", "1 running", "%1 running", running));
    }
    mOperations->setVisible(failed > 0 || running > 0);
}

void StatusIndicators::setSignIn(const QList<SignIn> &accounts)
{
    mSignInAccounts = accounts;
    mSignInMenu->clear();
    if (accounts.size() == 1) {
        const SignIn &account = accounts.constFirst();
        mSignIn->setMenu(nullptr);
        mSignIn->setPopupMode(QToolButton::DelayedPopup);
        mSignIn->setText(i18nc("@action:button status bar, %1 is an account name", "Sign In to %1", account.name));
        const QString why = account.message.isEmpty()
            ? i18nc("@info:tooltip %1 is an account name", "The server of %1 did not accept its sign-in.", account.name)
            : i18nc("@info:tooltip %1 is an account name, %2 the server's message",
                    "The server of %1 did not accept its sign-in: %2",
                    account.name,
                    account.message);
        mSignIn->setToolTip(i18nc("@info:tooltip %1 says which account and why", "%1\nClick to sign in again.", why));
    } else if (accounts.size() > 1) {
        QStringList lines;
        for (const SignIn &account : accounts) {
            QAction *action = mSignInMenu->addAction(i18nc("@action:inmenu %1 is an account name", "Sign In to %1…", account.name));
            connect(action, &QAction::triggered, this, [this, identifier = account.identifier]() {
                Q_EMIT signInRequested(identifier);
            });
            lines.append(account.message.isEmpty()
                             ? account.name
                             : i18nc("@info:tooltip %1 is an account name, %2 the server's message", "%1: %2", account.name, account.message));
        }
        mSignIn->setMenu(mSignInMenu);
        mSignIn->setPopupMode(QToolButton::InstantPopup);
        mSignIn->setText(i18ncp("@action:button status bar", "Sign In (1 account)", "Sign In (%1 accounts)", accounts.size()));
        mSignIn->setToolTip(i18nc("@info:tooltip %1 lists the accounts and their servers' messages",
                                  "Their servers did not accept their sign-in:\n%1\nClick to choose one and sign in again.",
                                  lines.join(u'\n')));
    }
    mSignIn->setVisible(!accounts.isEmpty());
}

void StatusIndicators::setSyncing(const QList<Syncing> &accounts)
{
    if (accounts.size() == 1) {
        const Syncing &account = accounts.constFirst();
        mSyncing->setText(account.progress >= 0
                              ? i18nc("@info status bar, %1 is an account name, %2 a percentage", "Syncing %1 (%2%)", account.name, account.progress)
                              : i18nc("@info status bar, %1 is an account name", "Syncing %1", account.name));
    } else {
        mSyncing->setText(i18ncp("@info status bar", "Syncing 1 account", "Syncing %1 accounts", accounts.size()));
    }
    QStringList lines;
    for (const Syncing &account : accounts) {
        lines.append(account.details.isEmpty() ? account.name
                                               : i18nc("@info:tooltip %1 is an account name, %2 how far its sync is", "%1: %2", account.name, account.details));
    }
    mSyncingDetails = lines.join(u'\n');
    updateSyncingToolTip();
    mSyncing->setVisible(!accounts.isEmpty());
}

void StatusIndicators::updateSyncingToolTip()
{
    QString text = i18nc("@info:tooltip %1 lists the accounts syncing and how far they are", "Syncing now:\n%1", mSyncingDetails);
    if (!mLastSynced.isEmpty()) {
        text = i18nc("@info:tooltip %1 lists the accounts syncing, %2 when each account last synced", "%1\n\n%2", text, mLastSynced);
    }
    mSyncing->setToolTip(i18nc("@info:tooltip %1 lists the accounts syncing and when accounts last synced", "%1\nClick to open Accounts.", text));
}

void StatusIndicators::setLastSynced(const QString &details)
{
    mLastSynced = details;
    updateConnectionToolTip();
    updateSyncingToolTip();
}

void StatusIndicators::setPendingKeys(const QString &keys)
{
    mPendingKeys->setText(i18nc("@info status bar, %1 is the keys typed so far of a shortcut, such as Ctrl+K", "%1 …", keys));
    mPendingKeys->setAccessibleName(i18nc("@info %1 is the keys typed so far of a shortcut", "Shortcut keys typed so far: %1", keys));
    mPendingKeys->setVisible(!keys.isEmpty());
}
} // namespace KMail

#include "moc_statusindicators.cpp"
