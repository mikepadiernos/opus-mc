/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "columnnavigator.h"

#include <QAbstractButton>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMetaMethod>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QTreeView>

namespace KMail
{
namespace
{
bool sLetterKeys = false;

// Keys typed without Shift on most layouts; Qt's key codes for them are their uppercase characters.
constexpr QLatin1StringView sSupportedLetters("abcdefghijklmnopqrstuvwxyz0123456789;,./'[]-=\\`");

QString &currentLetters()
{
    static QString letters = ColumnNavigator::defaultLetters();
    return letters;
}
std::function<bool(QWidget *)> &featureChoice()
{
    static std::function<bool(QWidget *)> open;
    return open;
}
}

void ColumnNavigator::setFeatureChoice(const std::function<bool(QWidget *from)> &open)
{
    featureChoice() = open;
}

ColumnNavigator::ColumnNavigator(QObject *parent)
    : QObject(parent)
{
    qApp->installEventFilter(this);
}

ColumnNavigator::~ColumnNavigator()
{
    if (qApp) {
        qApp->removeEventFilter(this);
    }
}

void ColumnNavigator::setColumns(const QList<Column> &columns)
{
    mColumns = columns;
}

bool ColumnNavigator::letterKeys()
{
    return sLetterKeys;
}

void ColumnNavigator::setLetterKeys(bool enabled)
{
    sLetterKeys = enabled;
}

QString ColumnNavigator::defaultLetters()
{
    return QStringLiteral("hjkl");
}

QString ColumnNavigator::letters()
{
    return currentLetters();
}

ColumnNavigator::LettersProblem ColumnNavigator::lettersProblem(const QString &letters)
{
    if (letters.size() != 4) {
        return LettersProblem::Count;
    }
    const QString lower = letters.toLower();
    for (int index = 0; index < lower.size(); ++index) {
        if (!sSupportedLetters.contains(lower.at(index))) {
            return LettersProblem::Unsupported;
        }
        if (lower.indexOf(lower.at(index), index + 1) >= 0) {
            return LettersProblem::Repeated;
        }
    }
    return LettersProblem::None;
}

bool ColumnNavigator::setLetters(const QString &letters)
{
    if (lettersProblem(letters) != LettersProblem::None) {
        return false;
    }
    currentLetters() = letters.toLower();
    return true;
}

ColumnNavigator::Move ColumnNavigator::letterMove(int key, Qt::KeyboardModifiers modifiers)
{
    if ((modifiers & ~Qt::KeypadModifier) != Qt::NoModifier) {
        return Move::None;
    }
    static constexpr Move moves[] = {Move::Previous, Move::Down, Move::Up, Move::Next};
    const QString &letters = currentLetters();
    for (int index = 0; index < letters.size(); ++index) {
        if (key == letters.at(index).toUpper().unicode()) {
            return moves[index];
        }
    }
    return Move::None;
}

ColumnNavigator::Move ColumnNavigator::moveFor(int key, Qt::KeyboardModifiers modifiers, bool letterKeys)
{
    // The keypad flag comes with arrow keys on some platforms; anything else is another shortcut.
    if ((modifiers & ~Qt::KeypadModifier) != Qt::NoModifier) {
        return Move::None;
    }
    switch (key) {
    case Qt::Key_Left:
        return Move::Previous;
    case Qt::Key_Right:
        return Move::Next;
    default:
        return letterKeys ? letterMove(key, modifiers) : Move::None;
    }
}

bool ColumnNavigator::isTextEntry(const QWidget *widget)
{
    if (!widget) {
        return false;
    }
    if (qobject_cast<const QAbstractItemView *>(widget)) {
        // While an entry is edited, its editor has focus instead.
        return false;
    }
    if (qobject_cast<const QLineEdit *>(widget) || qobject_cast<const QAbstractSpinBox *>(widget)) {
        return true;
    }
    if (const auto edit = qobject_cast<const QTextEdit *>(widget)) {
        return !edit->isReadOnly();
    }
    if (const auto edit = qobject_cast<const QPlainTextEdit *>(widget)) {
        return !edit->isReadOnly();
    }
    if (const auto combo = qobject_cast<const QComboBox *>(widget)) {
        return combo->isEditable();
    }
    // Web views turn input methods on while an editable element has focus.
    return widget->testAttribute(Qt::WA_InputMethodEnabled);
}

bool ColumnNavigator::keepsActivationKeys(const QWidget *widget, int key)
{
    // Buttons, boxes, and sliders press, open, or move with these keys.
    if (qobject_cast<const QAbstractButton *>(widget) || qobject_cast<const QComboBox *>(widget) || qobject_cast<const QAbstractSlider *>(widget)) {
        return true;
    }
    // Space ticks a check box entry, such as a calendar shown or hidden.
    if (key == Qt::Key_Space) {
        if (const auto view = qobject_cast<const QAbstractItemView *>(widget)) {
            const QModelIndex current = view->currentIndex();
            return current.isValid() && (current.flags() & Qt::ItemIsUserCheckable);
        }
    }
    return false;
}

int ColumnNavigator::columnOf(const QWidget *widget) const
{
    int found = -1;
    for (int index = 0; index < mColumns.size(); ++index) {
        const QWidget *column = mColumns.at(index).widget;
        if (!column || !widget || (widget != column && !column->isAncestorOf(widget))) {
            continue;
        }
        // A column inside the one found so far, such as attachments within the preview, is the closer one.
        if (found < 0 || mColumns.at(found).widget->isAncestorOf(column)) {
            found = index;
        }
    }
    return found;
}

bool ColumnNavigator::focusColumn(int index, int step)
{
    for (; index >= 0 && index < mColumns.size(); index += step) {
        const Column &column = mColumns.at(index);
        if (!column.widget || !column.widget->isVisible() || !column.widget->isEnabled()) {
            continue;
        }
        if (column.focus) {
            column.focus();
        } else {
            column.widget->setFocus(Qt::OtherFocusReason);
        }
        return true;
    }
    return false;
}

bool ColumnNavigator::entryTakesKey(QWidget *target, Move move) const
{
    const auto tree = qobject_cast<QTreeView *>(target);
    if (!tree || !tree->model()) {
        return false;
    }
    const QModelIndex current = tree->currentIndex();
    if (!current.isValid()) {
        return false;
    }
    const bool hasChildren = tree->model()->hasChildren(current);
    if (move == Move::Next) {
        // Expand, or descend into the first child.
        return hasChildren;
    }
    if (move == Move::Previous) {
        // Collapse, or climb to the parent.
        return (hasChildren && tree->isExpanded(current)) || current.parent().isValid();
    }
    return false;
}

void ColumnNavigator::forward(QWidget *target, int key)
{
    mForwarding = true;
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier);
    QCoreApplication::sendEvent(target, &press);
    mForwarding = false;
}

void ColumnNavigator::pass(QWidget *target, int key)
{
    if (!target) {
        return;
    }
    mForwarding = true;
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier);
    QCoreApplication::sendEvent(target, &press);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier);
    QCoreApplication::sendEvent(target, &release);
    mForwarding = false;
}

void ColumnNavigator::setListColumn(int column)
{
    mListColumn = column;
}

bool ColumnNavigator::cycleColumn(int from, int step)
{
    const int count = int(mColumns.size());
    for (int offset = 1; offset < count; ++offset) {
        const int index = ((from + step * offset) % count + count) % count;
        if (focusColumn(index, step) && columnOf(QApplication::focusWidget()) == index) {
            return true;
        }
    }
    return false;
}

bool ColumnNavigator::eventFilter(QObject *watched, QEvent *event)
{
    if (mForwarding || (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride) || mColumns.isEmpty()) {
        return false;
    }
    auto target = qobject_cast<QWidget *>(watched);
    if (!target || target != QApplication::focusWidget()) {
        return false;
    }
    auto keyEvent = static_cast<QKeyEvent *>(event);
    // Escape in the preview or another column after the list returns to the list; text keeps it.
    if (keyEvent->key() == Qt::Key_Escape && (keyEvent->modifiers() & ~Qt::KeypadModifier) == Qt::NoModifier) {
        const int column = columnOf(target);
        if (mListColumn < 0 || column <= mListColumn || isTextEntry(target)) {
            return false;
        }
        if (event->type() == QEvent::ShortcutOverride) {
            event->accept();
            return true;
        }
        focusColumn(mListColumn, -1);
        return true;
    }
    // Enter and Space are the feature's actions in columns that have them; text and other columns keep them.
    if ((keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter || keyEvent->key() == Qt::Key_Space)
        && (keyEvent->modifiers() & ~Qt::KeypadModifier) == Qt::NoModifier) {
        const int column = columnOf(target);
        if (column < 0 || isTextEntry(target) || keepsActivationKeys(target, keyEvent->key())) {
            return false;
        }
        const Column &owner = mColumns.at(column);
        const auto &action = keyEvent->key() == Qt::Key_Space ? owner.space : owner.enter;
        if (!action) {
            return false;
        }
        if (event->type() == QEvent::ShortcutOverride) {
            // Here the key is the column's action, not a window shortcut such as Space for Read On.
            event->accept();
            return true;
        }
        return action(target);
    }
    // F6 and Shift+F6 cycle the regions from anywhere inside them; they type nothing.
    if (keyEvent->key() == Qt::Key_F6) {
        const Qt::KeyboardModifiers modifiers = keyEvent->modifiers() & ~Qt::KeypadModifier;
        const int column = columnOf(target);
        if (column < 0 || (modifiers != Qt::NoModifier && modifiers != Qt::ShiftModifier)) {
            return false;
        }
        if (event->type() == QEvent::ShortcutOverride) {
            event->accept();
            return true;
        }
        cycleColumn(column, modifiers == Qt::ShiftModifier ? -1 : 1);
        return true;
    }
    const Move move = moveFor(keyEvent->key(), keyEvent->modifiers(), sLetterKeys);
    if (move == Move::None) {
        return false;
    }
    const int column = columnOf(target);
    if (column < 0 || isTextEntry(target)) {
        return false;
    }
    const bool isLetter = keyEvent->key() != Qt::Key_Left && keyEvent->key() != Qt::Key_Right;
    if (event->type() == QEvent::ShortcutOverride) {
        // Letters are navigation here, not single-key shortcuts.
        if (isLetter) {
            event->accept();
            return true;
        }
        return false;
    }

    if (move == Move::Down || move == Move::Up) {
        forward(target, move == Move::Down ? Qt::Key_Down : Qt::Key_Up);
        return true;
    }
    if (const auto &step = mColumns.at(column).step; step && step(target, move == Move::Next)) {
        return true;
    }
    if (entryTakesKey(target, move)) {
        if (isLetter) {
            forward(target, move == Move::Next ? Qt::Key_Right : Qt::Key_Left);
            return true;
        }
        return false;
    }
    const bool moved = move == Move::Next ? focusColumn(column + 1, 1) : focusColumn(column - 1, -1);
    if (moved) {
        return true;
    }
    if (move == Move::Next && mColumns.at(column).next && mColumns.at(column).next(target)) {
        return true;
    }
    if (move == Move::Previous && isSignalConnected(QMetaMethod::fromSignal(&ColumnNavigator::leftFirstColumn))) {
        Q_EMIT leftFirstColumn();
        return true;
    }
    // Left from the first column opens feature choice.
    if (move == Move::Previous && featureChoice() && featureChoice()(target)) {
        return true;
    }
    // Nowhere to go: letters do nothing, arrows keep their usual meaning.
    return isLetter;
}
} // namespace KMail

#include "moc_columnnavigator.cpp"
