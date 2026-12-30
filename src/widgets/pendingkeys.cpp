/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "pendingkeys.h"

#include <QAction>
#include <QApplication>
#include <QKeyEvent>
#include <QWidget>

#include <utility>

namespace KMail
{
namespace
{
bool isModifierKey(int key)
{
    return key >= Qt::Key_Shift && key <= Qt::Key_ScrollLock;
}

bool isUsable(const QKeySequence &sequence)
{
    if (sequence.isEmpty()) {
        return false;
    }
    for (int i = 0; i < sequence.count(); ++i) {
        const Qt::Key key = sequence[i].key();
        if (key == Qt::Key(0) || key == Qt::Key_unknown) {
            return false;
        }
    }
    return true;
}

QKeySequence sequenceOf(const QList<QKeyCombination> &keys)
{
    QKeyCombination parts[4] = {QKeyCombination::fromCombined(0),
                                QKeyCombination::fromCombined(0),
                                QKeyCombination::fromCombined(0),
                                QKeyCombination::fromCombined(0)};
    for (int i = 0; i < std::min<int>(4, int(keys.size())); ++i) {
        parts[i] = keys.at(i);
    }
    return QKeySequence(parts[0], parts[1], parts[2], parts[3]);
}

/** The ways @p event can be read as a key, in the order Qt's shortcut map tries them. */
QList<QKeyCombination> combinationsOf(const QKeyEvent *event)
{
    const Qt::KeyboardModifiers modifiers = event->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
    const auto key = Qt::Key(event->key());
    QList<QKeyCombination> combinations{QKeyCombination(modifiers, key)};
    if (event->modifiers() & Qt::KeypadModifier) {
        combinations.prepend(QKeyCombination(modifiers | Qt::KeypadModifier, key));
    }
    // Shift with a symbol, such as Shift+1 for "!", also matches the symbol alone.
    if ((modifiers & Qt::ShiftModifier) && event->text().size() == 1 && !event->text().at(0).isLetter() && event->text().at(0).isPrint()) {
        const auto symbol = Qt::Key(event->text().at(0).toUpper().unicode());
        if (symbol != key) {
            combinations.append(QKeyCombination(modifiers & ~Qt::ShiftModifier, symbol));
        }
    }
    return combinations;
}

bool associatedWith(const QAction *action, const QWidget *focus, bool withChildren)
{
    const QList<QObject *> objects = action->associatedObjects();
    for (const QObject *object : objects) {
        const auto widget = qobject_cast<const QWidget *>(object);
        if (widget && (widget == focus || (withChildren && widget->isAncestorOf(focus)))) {
            return true;
        }
    }
    return false;
}
} // namespace

PendingKeys::PendingKeys(QWidget *window, ActionSource actions, QObject *parent)
    : QObject(parent)
    , mWindow(window)
    , mActions(std::move(actions))
{
    mTimer.setSingleShot(true);
    mTimer.setInterval(defaultTimeout);
    connect(&mTimer, &QTimer::timeout, this, &PendingKeys::cancel);
    qApp->installEventFilter(this);
}

PendingKeys::~PendingKeys()
{
    if (qApp) {
        qApp->removeEventFilter(this);
    }
}

QKeySequence PendingKeys::pending() const
{
    return sequenceOf(mKeys);
}

void PendingKeys::setTimeout(std::chrono::milliseconds timeout)
{
    mTimer.setInterval(timeout);
}

std::chrono::milliseconds PendingKeys::timeout() const
{
    return mTimer.intervalAsDuration();
}

void PendingKeys::cancel()
{
    mTimer.stop();
    if (!mKeys.isEmpty()) {
        setPending({});
    }
}

void PendingKeys::setPending(const QList<QKeyCombination> &keys)
{
    mKeys = keys;
    if (mKeys.isEmpty()) {
        mTimer.stop();
    } else {
        mTimer.start();
    }
    Q_EMIT pendingChanged(pending());
}

QKeySequence::SequenceMatch PendingKeys::match(const QList<QKeyCombination> &typed, const QList<QKeySequence> &shortcuts)
{
    if (typed.isEmpty() || typed.size() > 4) {
        return QKeySequence::NoMatch;
    }
    bool partial = false;
    for (const QKeySequence &shortcut : shortcuts) {
        if (!isUsable(shortcut) || shortcut.count() < typed.size()) {
            continue;
        }
        bool same = true;
        for (int i = 0; same && i < typed.size(); ++i) {
            same = shortcut[i] == typed.at(i);
        }
        if (!same) {
            continue;
        }
        if (shortcut.count() == typed.size()) {
            return QKeySequence::ExactMatch;
        }
        partial = true;
    }
    return partial ? QKeySequence::PartialMatch : QKeySequence::NoMatch;
}

QList<QAction *> PendingKeys::applicableActions(const QWidget *focus) const
{
    QList<QAction *> applicable;
    if (!mActions) {
        return applicable;
    }
    const QList<QAction *> actions = mActions();
    for (QAction *action : actions) {
        if (!action || !action->isEnabled() || action->shortcuts().isEmpty()) {
            continue;
        }
        switch (action->shortcutContext()) {
        case Qt::WidgetShortcut:
            if (!associatedWith(action, focus, false)) {
                continue;
            }
            break;
        case Qt::WidgetWithChildrenShortcut:
            if (!associatedWith(action, focus, true)) {
                continue;
            }
            break;
        case Qt::WindowShortcut:
        case Qt::ApplicationShortcut:
            break;
        }
        applicable.append(action);
    }
    return applicable;
}

QList<QKeySequence> PendingKeys::shortcutsOf(const QList<QAction *> &actions)
{
    QList<QKeySequence> shortcuts;
    for (const QAction *action : actions) {
        shortcuts.append(action->shortcuts());
    }
    return shortcuts;
}

bool PendingKeys::claimedByWidget(QWidget *target, const QKeyEvent *event)
{
    // The same question Qt asks before it looks up shortcuts; it ignores the answer while a sequence is partial.
    QKeyEvent copy(QEvent::ShortcutOverride,
                   event->key(),
                   event->modifiers(),
                   event->nativeScanCode(),
                   event->nativeVirtualKey(),
                   event->nativeModifiers(),
                   event->text(),
                   event->isAutoRepeat(),
                   event->count());
    copy.ignore();
    mForwarding = true;
    QCoreApplication::sendEvent(target, &copy);
    mForwarding = false;
    return copy.isAccepted();
}

bool PendingKeys::eventFilter(QObject *watched, QEvent *event)
{
    const QEvent::Type type = event->type();
    if (type == QEvent::WindowDeactivate && watched == mWindow) {
        cancel();
        return false;
    }
    if (mForwarding || (type != QEvent::ShortcutOverride && type != QEvent::KeyPress) || !mWindow) {
        return false;
    }
    auto target = qobject_cast<QWidget *>(watched);
    // Key events go to the focus widget, then to its parents; look at them once.
    const QWidget *focus = QApplication::focusWidget();
    if (!target || (focus ? target != focus : !target->isWindow())) {
        return false;
    }
    if (target->window() != mWindow) {
        cancel();
        return false;
    }
    auto keyEvent = static_cast<QKeyEvent *>(event);
    const int key = keyEvent->key();

    if (type == QEvent::KeyPress) {
        if (!std::exchange(mSwallowPress, false)) {
            return false;
        }
        if (const QPointer<QAction> completed = std::exchange(mCompleted, nullptr); completed && completed->isEnabled()) {
            completed->activate(QAction::Trigger);
        }
        return true;
    }

    // Modifiers alone change nothing, as in Qt.
    if (key == 0 || key == Qt::Key_unknown || isModifierKey(key)) {
        return false;
    }
    mSwallowPress = false;
    const QList<QAction *> actions = applicableActions(target);
    const QList<QKeySequence> shortcuts = shortcutsOf(actions);

    QKeyCombination typedKey = QKeyCombination::fromCombined(0);
    QKeySequence::SequenceMatch result = QKeySequence::NoMatch;
    const QList<QKeyCombination> combinations = combinationsOf(keyEvent);
    for (const QKeyCombination combination : combinations) {
        result = match(QList<QKeyCombination>(mKeys) << combination, shortcuts);
        if (result != QKeySequence::NoMatch) {
            typedKey = combination;
            break;
        }
    }

    if (mKeys.isEmpty()) {
        // Only a key that starts a longer sequence, and nothing else wants, is taken over.
        if (result != QKeySequence::PartialMatch || claimedByWidget(target, keyEvent)) {
            return false;
        }
        event->accept();
        mSwallowPress = true;
        setPending({typedKey});
        return true;
    }

    // A started sequence owns the key, as in Qt's shortcut map.
    event->accept();
    mSwallowPress = true;
    if (key == Qt::Key_Escape && (keyEvent->modifiers() & ~Qt::KeypadModifier) == Qt::NoModifier && result == QKeySequence::NoMatch) {
        cancel();
        return true;
    }
    switch (result) {
    case QKeySequence::PartialMatch:
        setPending(QList<QKeyCombination>(mKeys) << typedKey);
        break;
    case QKeySequence::ExactMatch: {
        const QKeySequence completed = sequenceOf(QList<QKeyCombination>(mKeys) << typedKey);
        QList<QAction *> matching;
        for (QAction *action : actions) {
            if (action->shortcuts().contains(completed)) {
                matching.append(action);
            }
        }
        // Two actions with the same shortcut are ambiguous; Qt triggers neither.
        mCompleted = matching.size() == 1 ? matching.constFirst() : nullptr;
        setPending({});
        break;
    }
    case QKeySequence::NoMatch:
        cancel();
        break;
    }
    return true;
}
} // namespace KMail

#include "moc_pendingkeys.cpp"
