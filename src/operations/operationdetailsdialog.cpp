/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "operationdetailsdialog.h"
#include "operationlog.h"

#include <KLocalizedString>

#include <QApplication>
#include <QClipboard>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;

namespace KMail
{
OperationDetailsDialog::OperationDetailsDialog(OperationLog *log, int row, AccountNamer accountName, QWidget *parent)
    : QDialog(parent)
    , mLog(log)
    , mAccountName(std::move(accountName))
    , mForm(new QFormLayout)
    , mGone(new QLabel(this))
    , mTick(new QTimer(this))
{
    setObjectName(u"operationDetails"_s);
    setWindowTitle(i18nc("@title:window", "Operation Details"));
    setModal(false);
    if (row >= 0 && row < mLog->rowCount()) {
        mKey = mLog->operationAt(row).key;
        mStarted = mLog->operationAt(row).started;
    }

    auto layout = new QVBoxLayout(this);
    mGone->setObjectName(u"operationGone"_s);
    mGone->setText(i18nc("@info", "This job is no longer listed. These are its last details."));
    mGone->setWordWrap(true);
    mGone->hide();
    layout->addWidget(mGone);
    mForm->setObjectName(u"operationDetailsForm"_s);
    layout->addLayout(mForm);
    layout->addStretch(1);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    auto copy = buttons->addButton(i18nc("@action:button", "Copy"), QDialogButtonBox::ActionRole);
    copy->setObjectName(u"copyDetails"_s);
    copy->setIcon(QIcon::fromTheme(u"edit-copy-symbolic"_s));
    copy->setToolTip(i18nc("@info:tooltip", "Copy these details, such as to report a problem"));
    connect(copy, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(mText);
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(mLog, &QAbstractItemModel::dataChanged, this, &OperationDetailsDialog::refresh);
    connect(mLog, &QAbstractItemModel::rowsRemoved, this, &OperationDetailsDialog::refresh);
    connect(mLog, &QAbstractItemModel::rowsInserted, this, &OperationDetailsDialog::refresh);
    connect(mLog, &QAbstractItemModel::modelReset, this, &OperationDetailsDialog::refresh);
    // A running job's time keeps counting.
    connect(mTick, &QTimer::timeout, this, &OperationDetailsDialog::refresh);
    mTick->setInterval(1s);

    refresh();
    resize(480, sizeHint().height());
}

OperationDetailsDialog::~OperationDetailsDialog() = default;

QString OperationDetailsDialog::text() const
{
    return mText;
}

bool OperationDetailsDialog::isListed() const
{
    return mListed;
}

void OperationDetailsDialog::refresh()
{
    const int row = mKey.isEmpty() ? -1 : mLog->rowOf(mKey, mStarted);
    mListed = row >= 0;
    mGone->setVisible(!mListed);
    if (!mListed) {
        mTick->stop();
        return;
    }
    const Operation &operation = mLog->operationAt(row);
    const QList<OperationLog::Detail> details =
        OperationLog::details(operation, mAccountName ? mAccountName(operation.account) : QString(), QDateTime::currentDateTimeUtc());

    while (mForm->rowCount() > 0) {
        mForm->removeRow(0);
    }
    QStringList lines;
    for (const OperationLog::Detail &detail : details) {
        auto value = new QLabel(detail.value, this);
        value->setWordWrap(true);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
        value->setTextFormat(Qt::PlainText);
        mForm->addRow(detail.label, value);
        lines.append(detail.label + u' ' + detail.value);
    }
    mText = lines.join(u'\n');

    if (operation.state == Operation::State::Running) {
        if (!mTick->isActive()) {
            mTick->start();
        }
    } else {
        mTick->stop();
    }
}
} // namespace KMail

#include "moc_operationdetailsdialog.cpp"
