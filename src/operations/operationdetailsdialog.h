/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDateTime>
#include <QDialog>

#include <functional>

class QFormLayout;
class QLabel;
class QTimer;

namespace KMail
{
class OperationLog;

/**
 * The details of one background job, opened with Details… in the operations
 * center (#417): what it does, its account, state and progress, its full
 * status or error, when it started and ended, and how long it took.
 *
 * It follows the job while it runs and keeps the last details when the job
 * leaves the list, saying so. Copy puts the details on the clipboard as text.
 */
class OperationDetailsDialog : public QDialog
{
    Q_OBJECT
public:
    /** Returns an account's display name from its identifier, or an empty string. */
    using AccountNamer = std::function<QString(const QString &account)>;

    OperationDetailsDialog(OperationLog *log, int row, AccountNamer accountName, QWidget *parent = nullptr);
    ~OperationDetailsDialog() override;

    /** Returns the details as text, one "Label: value" line per detail. */
    [[nodiscard]] QString text() const;
    /** Returns whether the job is still in the list. */
    [[nodiscard]] bool isListed() const;

private:
    void refresh();

    OperationLog *const mLog;
    const AccountNamer mAccountName;
    QString mKey;
    QDateTime mStarted;
    QFormLayout *const mForm;
    QLabel *const mGone;
    QTimer *const mTick;
    QString mText;
    bool mListed = true;
};
} // namespace KMail
