/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accountswindow.h"

#include "accountlistmodel.h"
#include "features/featureregistry.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <KWindowConfig>

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QSortFilterProxyModel>
#include <QTreeView>
#include <QVBoxLayout>
#include <QWindow>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
constexpr auto configGroupName = "AccountsWindow"_L1;
}

AccountsWindow::AccountsWindow(FeatureRegistry *features, QWidget *parent)
    : QDialog(parent)
    , mFeatures(features)
    , mModel(new AccountListModel(this))
    , mSortedModel(new QSortFilterProxyModel(this))
    , mView(new QTreeView(this))
    , mEmptyLabel(new QLabel(this))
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
    layout->addWidget(mView);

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

    loadAccounts();
    updateInactiveAreas();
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
    record.statusMessage = instance.statusMessage();
    switch (instance.status()) {
    case Akonadi::AgentInstance::Idle:
        record.status = AccountRecord::Status::Ready;
        break;
    case Akonadi::AgentInstance::Running:
        record.status = AccountRecord::Status::Syncing;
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
            accounts.append(recordFor(instance));
        }
    }
    mModel->setAccounts(accounts);
    updateEmptyState();
}

void AccountsWindow::updateAccount(const Akonadi::AgentInstance &instance)
{
    if (AccountListModel::isAccount(instance.type().capabilities(), instance.type().mimeTypes())) {
        mModel->updateAccount(recordFor(instance));
        updateEmptyState();
    }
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

#include "moc_accountswindow.cpp"
