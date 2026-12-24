/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDialog>
#include <QPointer>

class QAction;
class QTreeView;

namespace KMail
{
class OperationDetailsDialog;
class OperationLog;

/**
 * The operations center (roadmap M01 item 4, R15), opened from Application >
 * Activities: background mail jobs per account with their progress and
 * outcome, and Retry, Sign In, and Review Rule where they apply. It is about
 * mail operations only and never switches Plasma Activities.
 */
class OperationsWindow : public QDialog
{
    Q_OBJECT
public:
    explicit OperationsWindow(OperationLog *log, QWidget *parent = nullptr);
    ~OperationsWindow() override;

Q_SIGNALS:
    /** Asks for the filter log, where filter rules and their results are shown. */
    void filterLogRequested();

private:
    [[nodiscard]] int currentRow() const;
    void updateActions();
    void retry();
    void signIn();
    void cancel();
    void showDetails();

    OperationLog *const mLog;
    QTreeView *const mView;
    QAction *const mRetryAction;
    QAction *const mSignInAction;
    QAction *const mReviewRuleAction;
    QAction *const mDismissAction;
    QAction *const mClearAction;
    QAction *const mCancelAction;
    QAction *const mDetailsAction;
    QPointer<OperationDetailsDialog> mDetailsDialog;
};
} // namespace KMail
