/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "statusindicators.h"

#include <KLocalizedString>

#include <QHBoxLayout>
#include <QIcon>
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
{
    setObjectName(u"statusIndicators"_s);
    auto layout = new QHBoxLayout(this);
    layout->setContentsMargins({});
    for (QToolButton *button : {mConnection, mAttention, mPending, mOutbox, mOperations}) {
        layout->addWidget(button);
    }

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

    setConnection(Connection::Online);
    setAttention(0, {});
    setPendingChanges(0);
    setOutboxCount(0);
    setOperationCounts(0, 0);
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
        mConnection->setToolTip(i18nc("@info:tooltip",
                                      "Working offline. Everything stays readable, and changes are kept on this computer and sent when you go "
                                      "online. Click to go online."));
        mConnection->setCursor(Qt::PointingHandCursor);
        break;
    case Connection::NoNetwork:
        mConnection->setIcon(QIcon::fromTheme(u"network-disconnect-symbolic"_s));
        mConnection->setText(i18nc("@info status bar", "No network"));
        mConnection->setToolTip(i18nc("@info:tooltip",
                                      "No network connection. Everything stays readable, and changes are kept on this computer and sent when "
                                      "the connection returns."));
        mConnection->unsetCursor();
        break;
    }
    mConnection->show();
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
} // namespace KMail

#include "moc_statusindicators.cpp"
