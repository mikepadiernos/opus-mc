/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "operationlog.h"

#include <QObject>

namespace KMail
{
/**
 * Feeds an OperationLog from the progress manager's top-level jobs and the
 * errors Akonadi agents report, so the operations center has them from the
 * start, whether or not it is open.
 */
class OperationTracker : public QObject
{
    Q_OBJECT
public:
    explicit OperationTracker(OperationLog *log, QObject *parent = nullptr);
    ~OperationTracker() override;

    /** The progress item id the mail dispatcher's job uses. */
    static constexpr const char *senderId = "Sender";
    static constexpr const char *mailFilterAgent = "akonadi_mailfilter_agent";

    /** Returns what a job with progress item @p id, for the agent @p account, does. */
    [[nodiscard]] static Operation::Kind kindOf(const QString &id, const QString &account);

private:
    OperationLog *const mLog;
};
} // namespace KMail
