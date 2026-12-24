/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "operationlog.h"

#include <KFormat>
#include <KLocalizedString>

#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
OperationLog::OperationLog(QObject *parent)
    : QAbstractTableModel(parent)
{
}

OperationLog::~OperationLog() = default;

int OperationLog::runningRow(const QString &key) const
{
    for (int row = 0; row < mOperations.size(); ++row) {
        const Operation &operation = mOperations.at(row);
        if (operation.key == key && operation.state == Operation::State::Running) {
            return row;
        }
    }
    return -1;
}

void OperationLog::changedRow(int row)
{
    Q_EMIT dataChanged(index(row, 0), index(row, ColumnCount - 1));
}

void OperationLog::started(const QString &key, const QString &title, const QString &account, Operation::Kind kind, const QDateTime &now)
{
    if (runningRow(key) >= 0) {
        return;
    }
    Operation operation;
    operation.key = key;
    operation.title = title;
    operation.account = account;
    operation.kind = kind;
    operation.started = now;
    beginInsertRows({}, 0, 0);
    mOperations.prepend(operation);
    endInsertRows();
    trim();
    Q_EMIT countsChanged();
}

void OperationLog::progressed(const QString &key, int percent, const QString &status)
{
    const int row = runningRow(key);
    if (row < 0) {
        return;
    }
    Operation &operation = mOperations[row];
    const int clamped = percent < 0 ? -1 : std::min(percent, 100);
    if (operation.percent == clamped && (status.isEmpty() || operation.status == status)) {
        return;
    }
    operation.percent = clamped;
    if (!status.isEmpty()) {
        operation.status = status;
    }
    changedRow(row);
}

void OperationLog::end(const QString &key, Operation::State state, const QDateTime &now)
{
    const int row = runningRow(key);
    if (row < 0) {
        return;
    }
    Operation &operation = mOperations[row];
    operation.state = state;
    operation.ended = now;
    if (state == Operation::State::Finished) {
        operation.percent = 100;
    }
    changedRow(row);
    Q_EMIT countsChanged();
}

void OperationLog::finished(const QString &key, const QDateTime &now)
{
    end(key, Operation::State::Finished, now);
}

void OperationLog::canceled(const QString &key, const QDateTime &now)
{
    end(key, Operation::State::Canceled, now);
}

void OperationLog::failed(const QString &account, const QString &title, const QString &message, const QDateTime &now)
{
    if (account.isEmpty()) {
        return;
    }
    for (int row = 0; row < mOperations.size(); ++row) {
        Operation &operation = mOperations[row];
        if (operation.account != account) {
            continue;
        }
        const bool running = operation.state == Operation::State::Running;
        const bool justEnded = operation.state == Operation::State::Finished && operation.ended.secsTo(now) <= errorWindowSeconds;
        if (operation.state == Operation::State::Failed && operation.status == message) {
            // The same error again; the job already says so.
            return;
        }
        if (running || justEnded) {
            operation.state = Operation::State::Failed;
            operation.status = message;
            if (running) {
                operation.ended = now;
            }
            changedRow(row);
            Q_EMIT countsChanged();
            return;
        }
        break;
    }
    Operation operation;
    operation.key = account;
    operation.title = title;
    operation.account = account;
    operation.kind = Operation::Kind::Sync;
    operation.state = Operation::State::Failed;
    operation.status = message;
    operation.started = now;
    operation.ended = now;
    beginInsertRows({}, 0, 0);
    mOperations.prepend(operation);
    endInsertRows();
    trim();
    Q_EMIT countsChanged();
}

void OperationLog::dismiss(int row)
{
    if (row < 0 || row >= mOperations.size() || mOperations.at(row).state != Operation::State::Failed) {
        return;
    }
    beginRemoveRows({}, row, row);
    mOperations.removeAt(row);
    endRemoveRows();
    Q_EMIT countsChanged();
}

void OperationLog::clearFinished()
{
    for (int row = int(mOperations.size()) - 1; row >= 0; --row) {
        const Operation::State state = mOperations.at(row).state;
        if (state == Operation::State::Finished || state == Operation::State::Canceled) {
            beginRemoveRows({}, row, row);
            mOperations.removeAt(row);
            endRemoveRows();
        }
    }
}

namespace
{
QString kindName(Operation::Kind kind)
{
    switch (kind) {
    case Operation::Kind::Sync:
        return u"sync"_s;
    case Operation::Kind::Send:
        return u"send"_s;
    case Operation::Kind::Rule:
        return u"rule"_s;
    case Operation::Kind::Other:
        break;
    }
    return u"other"_s;
}

Operation::Kind kindFromName(const QString &name)
{
    if (name == "sync"_L1) {
        return Operation::Kind::Sync;
    }
    if (name == "send"_L1) {
        return Operation::Kind::Send;
    }
    if (name == "rule"_L1) {
        return Operation::Kind::Rule;
    }
    return Operation::Kind::Other;
}
}

QString OperationLog::failuresPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/opus-mc/operation-failures.json"_s;
}

QByteArray OperationLog::saveFailures() const
{
    QJsonArray failures;
    for (const Operation &operation : mOperations) {
        if (operation.state != Operation::State::Failed) {
            continue;
        }
        failures.append(QJsonObject{
            {u"key"_s, operation.key},
            {u"title"_s, operation.title},
            {u"account"_s, operation.account},
            {u"kind"_s, kindName(operation.kind)},
            {u"error"_s, operation.status},
            {u"started"_s, operation.started.toString(Qt::ISODateWithMs)},
            {u"ended"_s, operation.ended.toString(Qt::ISODateWithMs)},
        });
    }
    return QJsonDocument(QJsonObject{{u"version"_s, 1}, {u"failures"_s, failures}}).toJson(QJsonDocument::Compact);
}

int OperationLog::restoreFailures(const QByteArray &json)
{
    const QJsonArray entries = QJsonDocument::fromJson(json).object().value(u"failures"_s).toArray();
    QList<Operation> restored;
    for (const QJsonValue &value : entries) {
        const QJsonObject entry = value.toObject();
        Operation operation;
        operation.key = entry.value(u"key"_s).toString();
        operation.title = entry.value(u"title"_s).toString();
        operation.account = entry.value(u"account"_s).toString();
        operation.kind = kindFromName(entry.value(u"kind"_s).toString());
        operation.state = Operation::State::Failed;
        operation.status = entry.value(u"error"_s).toString();
        operation.started = QDateTime::fromString(entry.value(u"started"_s).toString(), Qt::ISODateWithMs);
        operation.ended = QDateTime::fromString(entry.value(u"ended"_s).toString(), Qt::ISODateWithMs);
        if (operation.title.isEmpty() && operation.status.isEmpty()) {
            continue;
        }
        restored.append(operation);
    }
    if (restored.isEmpty()) {
        return 0;
    }
    const int first = int(mOperations.size());
    beginInsertRows({}, first, first + int(restored.size()) - 1);
    mOperations.append(restored);
    endInsertRows();
    Q_EMIT countsChanged();
    return int(restored.size());
}

void OperationLog::trim()
{
    // Drop the oldest jobs that are over, keeping running and failed ones.
    for (int row = int(mOperations.size()) - 1; row >= 0 && mOperations.size() > capacity; --row) {
        const Operation::State state = mOperations.at(row).state;
        if (state == Operation::State::Finished || state == Operation::State::Canceled) {
            beginRemoveRows({}, row, row);
            mOperations.removeAt(row);
            endRemoveRows();
        }
    }
}

const Operation &OperationLog::operationAt(int row) const
{
    return mOperations.at(row);
}

int OperationLog::runningCount() const
{
    return int(std::count_if(mOperations.cbegin(), mOperations.cend(), [](const Operation &operation) {
        return operation.state == Operation::State::Running;
    }));
}

int OperationLog::failedCount() const
{
    return int(std::count_if(mOperations.cbegin(), mOperations.cend(), [](const Operation &operation) {
        return operation.state == Operation::State::Failed;
    }));
}

OperationLog::Actions OperationLog::availableActions(const Operation &operation, bool accountConfigurable)
{
    Actions actions;
    const bool over = operation.state != Operation::State::Running;
    if (over && (operation.kind == Operation::Kind::Sync || operation.kind == Operation::Kind::Send) && !operation.account.isEmpty()) {
        actions |= Action::Retry;
    }
    if (operation.state == Operation::State::Failed && operation.kind == Operation::Kind::Sync && accountConfigurable) {
        actions |= Action::SignIn;
    }
    if (operation.kind == Operation::Kind::Rule) {
        actions |= Action::ReviewRule;
    }
    if (operation.state == Operation::State::Failed) {
        actions |= Action::Dismiss;
    }
    return actions;
}

int OperationLog::rowOf(const QString &key, const QDateTime &started) const
{
    for (int row = 0; row < mOperations.size(); ++row) {
        const Operation &operation = mOperations.at(row);
        if (operation.key == key && operation.started == started) {
            return row;
        }
    }
    return -1;
}

QString OperationLog::kindText(Operation::Kind kind)
{
    switch (kind) {
    case Operation::Kind::Sync:
        return i18nc("@item kind of background job", "Syncing an account");
    case Operation::Kind::Send:
        return i18nc("@item kind of background job", "Sending mail");
    case Operation::Kind::Rule:
        return i18nc("@item kind of background job", "Running filters");
    case Operation::Kind::Other:
        return i18nc("@item kind of background job", "Other");
    }
    return {};
}

QList<OperationLog::Detail> OperationLog::details(const Operation &operation, const QString &accountName, const QDateTime &now)
{
    const QLocale locale;
    QList<Detail> rows;
    const auto add = [&rows](const QString &label, const QString &value) {
        if (!value.isEmpty()) {
            rows.append({label, value});
        }
    };
    add(i18nc("@label background job details", "Operation:"), operation.title);
    add(i18nc("@label background job details", "Type:"), kindText(operation.kind));
    add(i18nc("@label background job details", "Account:"), accountName.isEmpty() ? operation.account : accountName);
    QString state = stateText(operation.state);
    if (operation.state == Operation::State::Running && operation.percent >= 0) {
        state = i18nc("@item operation state with progress, such as: Running · 40%", "%1 · %2%", state, operation.percent);
    }
    add(i18nc("@label background job details", "State:"), state);
    add(operation.state == Operation::State::Failed ? i18nc("@label background job details", "Error:") : i18nc("@label background job details", "Status:"),
        operation.status);
    if (operation.started.isValid()) {
        add(i18nc("@label background job details", "Started:"), locale.toString(operation.started.toLocalTime(), QLocale::LongFormat));
    }
    if (operation.ended.isValid()) {
        add(i18nc("@label background job details", "Ended:"), locale.toString(operation.ended.toLocalTime(), QLocale::LongFormat));
    }
    const QDateTime until = operation.ended.isValid() ? operation.ended : now;
    if (operation.started.isValid() && until.isValid() && until >= operation.started) {
        const QString duration = KFormat(locale).formatSpelloutDuration(quint64(operation.started.msecsTo(until)));
        add(operation.state == Operation::State::Running ? i18nc("@label background job details", "Running for:")
                                                         : i18nc("@label background job details", "Took:"),
            duration);
    }
    return rows;
}

QString OperationLog::stateText(Operation::State state)
{
    switch (state) {
    case Operation::State::Running:
        return i18nc("@item operation state", "Running");
    case Operation::State::Finished:
        return i18nc("@item operation state", "Done");
    case Operation::State::Failed:
        return i18nc("@item operation state", "Failed");
    case Operation::State::Canceled:
        return i18nc("@item operation state; work done before canceling is kept", "Canceled");
    }
    return {};
}

int OperationLog::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(mOperations.size());
}

int OperationLog::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant OperationLog::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Operation &operation = mOperations.at(index.row());
    switch (role) {
    case StateRole:
        return static_cast<int>(operation.state);
    case KindRole:
        return static_cast<int>(operation.kind);
    case AccountRole:
        return operation.account;
    case KeyRole:
        return operation.key;
    default:
        break;
    }
    switch (index.column()) {
    case OperationColumn:
        if (role == Qt::DisplayRole) {
            return operation.title;
        }
        if (role == Qt::ToolTipRole && !operation.status.isEmpty()) {
            return operation.status;
        }
        if (role == Qt::DecorationRole) {
            switch (operation.kind) {
            case Operation::Kind::Sync:
                return QIcon::fromTheme(u"view-refresh-symbolic"_s);
            case Operation::Kind::Send:
                return QIcon::fromTheme(u"mail-send-symbolic"_s);
            case Operation::Kind::Rule:
                return QIcon::fromTheme(u"view-filter-symbolic"_s);
            case Operation::Kind::Other:
                return QIcon::fromTheme(u"system-run-symbolic"_s);
            }
        }
        return {};
    case StateColumn:
        if (role == Qt::DisplayRole) {
            QString text = stateText(operation.state);
            if (operation.state == Operation::State::Running && operation.percent >= 0) {
                text = i18nc("@item operation state with progress, such as: Running · 40%", "%1 · %2%", text, operation.percent);
            }
            if (!operation.status.isEmpty() && operation.state != Operation::State::Finished) {
                text = i18nc("@item operation state, then its latest status or error", "%1: %2", text, operation.status);
            }
            return text;
        }
        if (role == Qt::DecorationRole && operation.state == Operation::State::Failed) {
            return QIcon::fromTheme(u"dialog-error-symbolic"_s);
        }
        if (role == Qt::ToolTipRole && operation.state == Operation::State::Canceled) {
            return i18nc("@info:tooltip", "Canceled; work already done on the server is kept.");
        }
        return {};
    case StartedColumn:
        if (role == Qt::DisplayRole) {
            return QLocale().toString(operation.started.toLocalTime().time(), QLocale::ShortFormat);
        }
        if (role == Qt::ToolTipRole) {
            return QLocale().toString(operation.started.toLocalTime(), QLocale::LongFormat);
        }
        return {};
    default:
        return {};
    }
}

QVariant OperationLog::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }
    switch (section) {
    case OperationColumn:
        return i18nc("@title:column", "Operation");
    case StateColumn:
        return i18nc("@title:column", "State");
    case StartedColumn:
        return i18nc("@title:column time an operation started", "Started");
    default:
        return {};
    }
}
} // namespace KMail

#include "moc_operationlog.cpp"
