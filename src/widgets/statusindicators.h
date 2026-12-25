/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QWidget>

class QToolButton;

namespace KMail
{
/**
 * Status bar items (roadmap M07 item 9, #320), each shown only while it
 * applies: the connection while the app works offline or has no network,
 * accounts that need attention (#339), changes waiting to sync, mail waiting
 * in the outbox, and failed or running operations. Each is a button with text as well as an icon. It holds plain
 * state, so tests set it directly; the main window feeds it.
 */
class StatusIndicators : public QWidget
{
    Q_OBJECT
public:
    enum class Connection {
        Online,
        /** The app is set to work offline. */
        WorkingOffline,
        /** The system has no network connection. */
        NoNetwork,
    };

    explicit StatusIndicators(QWidget *parent = nullptr);
    ~StatusIndicators() override;

    void setConnection(Connection connection);
    [[nodiscard]] Connection connection() const;
    /**
     * Sets how many accounts need attention, such as one whose server refuses
     * its password; @p details names them for the tooltip.
     */
    void setAttention(int accounts, const QString &details);
    /** Sets how many changes made on this computer still wait to be sent to their accounts. */
    void setPendingChanges(qint64 count);
    /** Sets how many messages wait in the outbox. */
    void setOutboxCount(qint64 count);
    void setOperationCounts(int running, int failed);

    static constexpr const char *connectionName = "statusConnection";
    static constexpr const char *attentionName = "statusAttention";
    static constexpr const char *pendingName = "statusPendingChanges";
    static constexpr const char *outboxName = "statusOutbox";
    static constexpr const char *operationsName = "statusOperations";

Q_SIGNALS:
    void goOnlineRequested();
    void accountsRequested();
    void outboxRequested();
    void operationsRequested();

private:
    QToolButton *addButton(const char *name);

    QToolButton *const mConnection;
    QToolButton *const mAttention;
    QToolButton *const mPending;
    QToolButton *const mOutbox;
    QToolButton *const mOperations;
    Connection mConnectionState = Connection::Online;
};
} // namespace KMail
