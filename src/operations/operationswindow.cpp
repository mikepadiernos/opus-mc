/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "operationswindow.h"
#include "operationlog.h"

#include <Akonadi/AgentConfigurationDialog>
#include <Akonadi/AgentInstance>
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>
#include <Akonadi/DispatcherInterface>
#include <Libkdepim/ProgressManager>

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <KWindowConfig>

#include <QAction>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>
#include <QWindow>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto configGroupName = "OperationsWindow"_L1;

bool isConfigurable(const QString &account)
{
    const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(account);
    return instance.isValid() && !instance.type().capabilities().contains(u"NoConfig"_s);
}
}

OperationsWindow::OperationsWindow(OperationLog *log, QWidget *parent)
    : QDialog(parent)
    , mLog(log)
    , mView(new QTreeView(this))
    , mRetryAction(new QAction(QIcon::fromTheme(u"view-refresh-symbolic"_s), i18nc("@action:button", "Retry"), this))
    , mSignInAction(new QAction(QIcon::fromTheme(u"dialog-password-symbolic"_s), i18nc("@action:button", "Sign In…"), this))
    , mReviewRuleAction(new QAction(QIcon::fromTheme(u"view-filter-symbolic"_s), i18nc("@action:button", "Review Rule…"), this))
    , mDismissAction(new QAction(QIcon::fromTheme(u"dialog-ok-symbolic"_s), i18nc("@action:button", "Dismiss"), this))
    , mClearAction(new QAction(QIcon::fromTheme(u"edit-clear-history-symbolic"_s), i18nc("@action:button", "Clear Finished"), this))
{
    setObjectName(u"operationsWindow"_s);
    setWindowTitle(i18nc("@title:window background mail operations; not Plasma Activities", "Mail Operations"));
    setModal(false);

    auto layout = new QVBoxLayout(this);
    auto intro = new QLabel(i18nc("@info", "Syncing, sending, and filtering mail run in the background. Failures stay here until you dismiss them."), this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    mView->setObjectName(u"operationList"_s);
    mView->setModel(mLog);
    mView->setRootIsDecorated(false);
    mView->setUniformRowHeights(true);
    mView->setAllColumnsShowFocus(true);
    mView->header()->setStretchLastSection(false);
    mView->header()->setSectionResizeMode(OperationLog::OperationColumn, QHeaderView::ResizeToContents);
    mView->header()->setSectionResizeMode(OperationLog::StateColumn, QHeaderView::Stretch);
    mView->header()->setSectionResizeMode(OperationLog::StartedColumn, QHeaderView::ResizeToContents);
    layout->addWidget(mView, 1);

    mRetryAction->setToolTip(i18nc("@info:tooltip", "Sync the account or send the outbox again"));
    mSignInAction->setToolTip(i18nc("@info:tooltip", "Open the account's settings to check how it signs in"));
    mReviewRuleAction->setToolTip(i18nc("@info:tooltip", "Show the filter log, with the rules that ran and what they did"));
    mDismissAction->setToolTip(i18nc("@info:tooltip", "Remove this failure from the list"));
    mClearAction->setToolTip(i18nc("@info:tooltip", "Remove the jobs that are done or canceled"));
    connect(mRetryAction, &QAction::triggered, this, &OperationsWindow::retry);
    connect(mSignInAction, &QAction::triggered, this, &OperationsWindow::signIn);
    connect(mReviewRuleAction, &QAction::triggered, this, &OperationsWindow::filterLogRequested);
    connect(mDismissAction, &QAction::triggered, this, [this]() {
        mLog->dismiss(currentRow());
    });
    connect(mClearAction, &QAction::triggered, mLog, &OperationLog::clearFinished);

    auto actionRow = new QHBoxLayout;
    for (QAction *action : {mRetryAction, mSignInAction, mReviewRuleAction, mDismissAction, mClearAction}) {
        auto button = new QToolButton(this);
        button->setDefaultAction(action);
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        actionRow->addWidget(button);
        if (action != mClearAction) {
            mView->addAction(action);
        }
    }
    actionRow->addStretch(1);
    layout->addLayout(actionRow);
    mView->setContextMenuPolicy(Qt::ActionsContextMenu);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    // The inherited progress view, where running jobs can be canceled.
    auto details = buttons->addButton(i18nc("@action:button", "Details…"), QDialogButtonBox::ActionRole);
    details->setToolTip(i18nc("@info:tooltip", "Show the running jobs in detail and cancel them"));
    connect(details, &QPushButton::clicked, this, []() {
        KPIM::ProgressManager::emitShowProgressDialog();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(mView->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &OperationsWindow::updateActions);
    connect(mLog, &QAbstractItemModel::dataChanged, this, &OperationsWindow::updateActions);
    connect(mLog, &QAbstractItemModel::rowsInserted, this, &OperationsWindow::updateActions);
    connect(mLog, &QAbstractItemModel::rowsRemoved, this, &OperationsWindow::updateActions);
    if (mLog->rowCount() > 0) {
        mView->setCurrentIndex(mLog->index(0, OperationLog::OperationColumn));
    }
    updateActions();
    mView->setFocus(Qt::OtherFocusReason);

    resize(620, 360);
    create();
    KWindowConfig::restoreWindowSize(windowHandle(), KSharedConfig::openStateConfig()->group(configGroupName));
}

OperationsWindow::~OperationsWindow()
{
    KConfigGroup group = KSharedConfig::openStateConfig()->group(configGroupName);
    KWindowConfig::saveWindowSize(windowHandle(), group);
}

int OperationsWindow::currentRow() const
{
    const QModelIndex current = mView->currentIndex();
    return current.isValid() ? current.row() : -1;
}

void OperationsWindow::updateActions()
{
    const int row = currentRow();
    OperationLog::Actions actions;
    if (row >= 0) {
        const Operation &operation = mLog->operationAt(row);
        actions = OperationLog::availableActions(operation, isConfigurable(operation.account));
    }
    mRetryAction->setEnabled(actions.testFlag(OperationLog::Action::Retry));
    mSignInAction->setEnabled(actions.testFlag(OperationLog::Action::SignIn));
    mReviewRuleAction->setEnabled(actions.testFlag(OperationLog::Action::ReviewRule));
    mDismissAction->setEnabled(actions.testFlag(OperationLog::Action::Dismiss));
    bool anyOver = false;
    for (int i = 0; i < mLog->rowCount() && !anyOver; ++i) {
        const Operation::State state = mLog->operationAt(i).state;
        anyOver = state == Operation::State::Finished || state == Operation::State::Canceled;
    }
    mClearAction->setEnabled(anyOver);
}

void OperationsWindow::retry()
{
    const int row = currentRow();
    if (row < 0) {
        return;
    }
    const Operation operation = mLog->operationAt(row);
    if (operation.kind == Operation::Kind::Send) {
        Akonadi::DispatcherInterface().dispatchManually();
    } else {
        Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(operation.account);
        if (instance.isValid()) {
            instance.synchronize();
        }
    }
    if (operation.state == Operation::State::Failed) {
        // The new attempt is listed on its own and reports again if it fails.
        mLog->dismiss(row);
    }
}

void OperationsWindow::signIn()
{
    const int row = currentRow();
    if (row < 0) {
        return;
    }
    const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(mLog->operationAt(row).account);
    if (!instance.isValid()) {
        return;
    }
    QPointer<Akonadi::AgentConfigurationDialog> dialog = new Akonadi::AgentConfigurationDialog(instance, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}
} // namespace KMail

#include "moc_operationswindow.cpp"
