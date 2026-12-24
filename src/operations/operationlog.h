/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QAbstractTableModel>
#include <QDateTime>
#include <QList>
#include <QString>

namespace KMail
{
/** One background job of the operations center. */
struct Operation {
    enum class State {
        Running,
        Finished,
        Failed,
        Canceled,
    };
    enum class Kind {
        /** Downloading or syncing an account. */
        Sync,
        /** Sending the outbox. */
        Send,
        /** Running mail filters. */
        Rule,
        Other,
    };

    /** The job's identifier, such as a progress item's id; unique among running jobs. */
    QString key;
    QString title;
    /** The identifier of the account's Akonadi resource or agent, or an empty string. */
    QString account;
    Kind kind = Kind::Other;
    State state = State::Running;
    /** 0 to 100, or -1 while unknown. */
    int percent = -1;
    /** The latest status, or the error of a failed job. */
    QString status;
    QDateTime started;
    QDateTime ended;
};

/**
 * The operations center's list (roadmap M01 item 4, R15): background jobs
 * newest first, with their account, progress, and outcome. Failed jobs stay
 * until dismissed; finished and canceled ones until cleared. It holds plain
 * records, so tests feed it directly; OperationTracker feeds it from the
 * progress manager and Akonadi.
 */
class OperationLog : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Column {
        OperationColumn,
        StateColumn,
        StartedColumn,
        ColumnCount,
    };

    enum Role {
        StateRole = Qt::UserRole + 1,
        KindRole,
        AccountRole,
        KeyRole,
    };

    /** What can be done with a job from the operations center. */
    enum class Action {
        Retry = 0x1,
        SignIn = 0x2,
        ReviewRule = 0x4,
        Dismiss = 0x8,
    };
    Q_DECLARE_FLAGS(Actions, Action)

    /**
     * Returns the actions for @p operation: Retry for a sync or send that is
     * over, Sign In for a failed sync of an account with settings, Review Rule
     * for a filter job, and Dismiss for a failure.
     */
    [[nodiscard]] static Actions availableActions(const Operation &operation, bool accountConfigurable);

    /** How many jobs are kept; the oldest finished ones go first. */
    static constexpr int capacity = 200;
    /** How long after a job ends an account error still belongs to it. */
    static constexpr int errorWindowSeconds = 60;

    explicit OperationLog(QObject *parent = nullptr);
    ~OperationLog() override;

    /** Records a job that started; a running job with the same key is kept as it is. */
    void started(const QString &key, const QString &title, const QString &account, Operation::Kind kind, const QDateTime &now);
    /** Updates a running job's progress (-1 when unknown) and status. */
    void progressed(const QString &key, int percent, const QString &status);
    void finished(const QString &key, const QDateTime &now);
    void canceled(const QString &key, const QDateTime &now);
    /**
     * Records an error of @p account: it fails the account's running job, or
     * the one that ended within errorWindowSeconds, or else adds a failed
     * sync with @p title.
     */
    void failed(const QString &account, const QString &title, const QString &message, const QDateTime &now);

    /** Removes the failed job in @p row once the user has seen it. */
    void dismiss(int row);
    /** Removes the finished and canceled jobs; running and failed ones stay. */
    void clearFinished();

    /** Returns the failed jobs as JSON, to list them again after a restart (#325). */
    [[nodiscard]] QByteArray saveFailures() const;
    /**
     * Lists the failed jobs in @p json, as saveFailures() wrote them, after
     * the current jobs, and returns how many were added. Data that cannot be
     * read adds nothing.
     */
    int restoreFailures(const QByteArray &json);
    /** Returns where the failed jobs are kept between runs. */
    [[nodiscard]] static QString failuresPath();

    [[nodiscard]] const Operation &operationAt(int row) const;
    /**
     * Returns the row of the job @p key that started at @p started, or -1.
     * A key alone can repeat, as each sync of an account lists a new job.
     */
    [[nodiscard]] int rowOf(const QString &key, const QDateTime &started) const;
    [[nodiscard]] int runningCount() const;
    [[nodiscard]] int failedCount() const;

    /** Returns the words for @p state, such as "Failed". */
    [[nodiscard]] static QString stateText(Operation::State state);
    /** Returns the words for @p kind, such as "Syncing an account". */
    [[nodiscard]] static QString kindText(Operation::Kind kind);

    struct Detail {
        QString label;
        QString value;
    };
    /**
     * Returns what the details window shows for @p operation, in order: the
     * operation, its kind, the account (named @p accountName, or by its
     * identifier), the state with any progress, the status or error, when it
     * started and ended, and how long it took, or has been running at @p now.
     * Rows without a value are left out.
     */
    [[nodiscard]] static QList<Detail> details(const Operation &operation, const QString &accountName, const QDateTime &now);

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] int columnCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

Q_SIGNALS:
    /** Emitted when the number of running or failed jobs changes. */
    void countsChanged();

private:
    [[nodiscard]] int runningRow(const QString &key) const;
    void changedRow(int row);
    void end(const QString &key, Operation::State state, const QDateTime &now);
    void trim();

    QList<Operation> mOperations;
};
} // namespace KMail

Q_DECLARE_OPERATORS_FOR_FLAGS(KMail::OperationLog::Actions)
