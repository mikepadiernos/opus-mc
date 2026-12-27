/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "operationswindow.h"
#include "accounts/googlesignindialog.h"
#include "operationdetailsdialog.h"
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

/** The progress item still running @p operation, if it can be canceled. */
KPIM::ProgressItem *cancelableItem(const Operation &operation)
{
    if (operation.state != Operation::State::Running) {
        return nullptr;
    }
    KPIM::ProgressItem *item = KPIM::ProgressManager::instance()->progressItem(operation.key);
    return item && item->canBeCanceled() ? item : nullptr;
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
    , mCancelAction(new QAction(QIcon::fromTheme(u"process-stop-symbolic"_s), i18nc("@action:button stop a running job", "Cancel"), this))
    , mDetailsAction(new QAction(QIcon::fromTheme(u"documentinfo-symbolic"_s), i18nc("@action:button", "Details…"), this))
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
    mSignInAction->setToolTip(i18nc("@info:tooltip", "Sign in to the account again, or check how it signs in"));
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
    mCancelAction->setToolTip(i18nc("@info:tooltip", "Stop this job; work already done on the server is kept"));
    mDetailsAction->setToolTip(i18nc("@info:tooltip", "Show everything about this job, with its full status or error"));
    connect(mCancelAction, &QAction::triggered, this, &OperationsWindow::cancel);
    connect(mDetailsAction, &QAction::triggered, this, &OperationsWindow::showDetails);
    connect(mView, &QAbstractItemView::doubleClicked, this, &OperationsWindow::showDetails);

    auto actionRow = new QHBoxLayout;
    for (QAction *action : {mRetryAction, mCancelAction, mSignInAction, mReviewRuleAction, mDismissAction, mClearAction}) {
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
    mView->insertAction(mView->actions().value(0), mDetailsAction);
    mView->setContextMenuPolicy(Qt::ActionsContextMenu);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    auto details = buttons->addButton(mDetailsAction->text(), QDialogButtonBox::ActionRole);
    details->setObjectName(u"operationDetailsButton"_s);
    details->setIcon(mDetailsAction->icon());
    details->setToolTip(mDetailsAction->toolTip());
    connect(details, &QPushButton::clicked, mDetailsAction, &QAction::trigger);
    connect(mDetailsAction, &QAction::changed, details, [details, this]() {
        details->setEnabled(mDetailsAction->isEnabled());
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
    mCancelAction->setEnabled(row >= 0 && cancelableItem(mLog->operationAt(row)));
    mDetailsAction->setEnabled(row >= 0);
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
    // Gmail's settings hold no password: it signs in through the browser.
    if (!instance.isValid() || GoogleSignInDialog::signInAgain(instance, this)) {
        return;
    }
    QPointer<Akonadi::AgentConfigurationDialog> dialog = new Akonadi::AgentConfigurationDialog(instance, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}
void OperationsWindow::cancel()
{
    const int row = currentRow();
    if (row < 0) {
        return;
    }
    if (KPIM::ProgressItem *item = cancelableItem(mLog->operationAt(row))) {
        item->cancel();
    }
}

void OperationsWindow::showDetails()
{
    const int row = currentRow();
    if (row < 0) {
        return;
    }
    // One details window, showing the job chosen last.
    if (mDetailsDialog) {
        mDetailsDialog->close();
    }
    mDetailsDialog = new OperationDetailsDialog(
        mLog,
        row,
        [](const QString &account) {
            const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(account);
            return instance.isValid() ? instance.name() : QString();
        },
        this);
    mDetailsDialog->setAttribute(Qt::WA_DeleteOnClose);
    mDetailsDialog->show();
    mDetailsDialog->raise();
    mDetailsDialog->activateWindow();
}
} // namespace KMail

#include "moc_operationswindow.cpp"
