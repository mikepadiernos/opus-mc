/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QKeySequence>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <chrono>
#include <functional>

class QAction;
class QKeyEvent;
class QWidget;

namespace KMail
{
/**
 * Tracks the keys typed so far of a shortcut made of several keys, such as
 * "Ctrl+K, Ctrl+D", so the status bar can show them (#458).
 *
 * Qt matches such sequences inside its shortcut map, which tells nobody that
 * a sequence has started and swallows the following keys before any widget or
 * event filter sees them; it also never gives up on a started sequence. So
 * for the actions of one window, this takes the sequence over: when a key
 * starts a sequence and no shortcut or focused widget wants the key on its
 * own, it accepts the key's ShortcutOverride, which keeps Qt's shortcut map
 * out, and follows the next keys the same way. It triggers the action whose
 * sequence is completed, as Qt would. Escape, a key that completes nothing,
 * leaving the window, and a pause longer than timeout() end the sequence;
 * those keys are swallowed, as Qt does.
 */
class PendingKeys : public QObject
{
    Q_OBJECT
public:
    /** Returns the actions whose shortcuts apply in the window now. */
    using ActionSource = std::function<QList<QAction *>()>;

    static constexpr std::chrono::milliseconds defaultTimeout{2000};

    /** Watches key presses in @p window, against the shortcuts of @p actions. */
    PendingKeys(QWidget *window, ActionSource actions, QObject *parent = nullptr);
    ~PendingKeys() override;

    /** Returns the keys typed so far, or an empty sequence. */
    [[nodiscard]] QKeySequence pending() const;

    void setTimeout(std::chrono::milliseconds timeout);
    [[nodiscard]] std::chrono::milliseconds timeout() const;

    /** Ends the sequence that was started, if any. */
    void cancel();

    /**
     * Returns whether @p typed completes one of @p shortcuts, is the start of
     * a longer one, or neither. A completed shortcut wins over a longer one,
     * as in Qt.
     */
    [[nodiscard]] static QKeySequence::SequenceMatch match(const QList<QKeyCombination> &typed, const QList<QKeySequence> &shortcuts);

Q_SIGNALS:
    /** The keys typed so far changed; @p keys is empty when no sequence is pending. */
    void pendingChanged(const QKeySequence &keys);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** Returns the enabled actions of the source whose shortcut applies with @p focus focused. */
    [[nodiscard]] QList<QAction *> applicableActions(const QWidget *focus) const;
    [[nodiscard]] static QList<QKeySequence> shortcutsOf(const QList<QAction *> &actions);
    /** Returns whether @p target or an event filter wants @p event's key itself, such as a text field. */
    [[nodiscard]] bool claimedByWidget(QWidget *target, const QKeyEvent *event);
    void setPending(const QList<QKeyCombination> &keys);

    QPointer<QWidget> mWindow;
    ActionSource mActions;
    QList<QKeyCombination> mKeys;
    QTimer mTimer;
    /** The action to trigger when the key press that completed its sequence arrives. */
    QPointer<QAction> mCompleted;
    /** The key press that follows a ShortcutOverride this accepted, which nobody else should get. */
    bool mSwallowPress = false;
    bool mForwarding = false;
};
} // namespace KMail
