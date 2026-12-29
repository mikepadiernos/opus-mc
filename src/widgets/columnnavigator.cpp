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
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMetaMethod>
#include <QPlainTextEdit>
#include <QScopedValueRollback>
#include <QTextEdit>
#include <QToolButton>
#include <QTreeView>

#include <algorithm>

namespace KMail
{
namespace
{
bool sLetterKeys = false;
bool sOneAtATime = false;
bool sOneWhenNarrow = false;
/** Narrower than this many average characters, a window shows one column when that is on; wider than the second, every column again. */
constexpr int narrowStartChars = 100;
constexpr int narrowEndChars = 110;

/** Whether the feature hid @p widget itself; a widget not shown yet only waits for its window. */
bool hiddenOnPurpose(const QWidget *widget)
{
    return widget->testAttribute(Qt::WA_WState_ExplicitShowHide) && widget->testAttribute(Qt::WA_WState_Hidden);
}

/** Every navigator, so one column at a time applies to all features at once. */
QList<ColumnNavigator *> &navigators()
{
    static QList<ColumnNavigator *> all;
    return all;
}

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
    navigators().append(this);
    // A click or a feature's own focus change can choose another column too.
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget *, QWidget *now) {
        // Hiding the focused column moves focus on its own; that is not a choice.
        if (!showsOneColumn() || !now || mArranging) {
            return;
        }
        if (const int column = columnOf(now); column >= 0) {
            arrange(outerColumn(column));
        }
    });
}

ColumnNavigator::~ColumnNavigator()
{
    navigators().removeAll(this);
    if (qApp) {
        qApp->removeEventFilter(this);
    }
}

void ColumnNavigator::setColumns(const QList<Column> &columns)
{
    // The feature may lay its columns out again; start from all of them shown.
    for (const QPointer<QWidget> &widget : std::as_const(mHiddenColumns)) {
        if (widget) {
            widget->show();
        }
    }
    mHiddenColumns.clear();
    mColumns = columns;
    mShownColumn = -1;
    updateNarrow();
    if (showsOneColumn()) {
        const int focused = columnOf(QApplication::focusWidget());
        arrange(focused >= 0 ? outerColumn(focused) : outerColumn(0));
    }
    updatePathBar();
}

void ColumnNavigator::setTitles(const QStringList &titles)
{
    mTitles = titles;
    updatePathBar();
}

bool ColumnNavigator::oneAtATime()
{
    return sOneAtATime;
}

void ColumnNavigator::setOneAtATime(bool on)
{
    sOneAtATime = on;
    for (ColumnNavigator *navigator : std::as_const(navigators())) {
        navigator->rearrange();
    }
}

bool ColumnNavigator::oneWhenNarrow()
{
    return sOneWhenNarrow;
}

void ColumnNavigator::setOneWhenNarrow(bool on)
{
    sOneWhenNarrow = on;
    for (ColumnNavigator *navigator : std::as_const(navigators())) {
        navigator->updateNarrow();
        navigator->rearrange();
    }
}

bool ColumnNavigator::showsOneColumn() const
{
    return sOneAtATime || (sOneWhenNarrow && mNarrow);
}

void ColumnNavigator::rearrange()
{
    const int focused = columnOf(QApplication::focusWidget());
    const int shown = mShownColumn >= 0 ? mShownColumn : outerColumn(0);
    arrange(focused >= 0 ? outerColumn(focused) : shown);
}

QWidget *ColumnNavigator::columnsWindow() const
{
    for (const Column &column : mColumns) {
        if (column.widget) {
            return column.widget->window();
        }
    }
    return nullptr;
}

void ColumnNavigator::updateNarrow()
{
    const QWidget *top = columnsWindow();
    if (!top || !sOneWhenNarrow) {
        mNarrow = false;
        return;
    }
    const int character = std::max(1, top->fontMetrics().averageCharWidth());
    // Two widths, so resizing near one does not switch back and forth.
    if (mNarrow) {
        mNarrow = top->width() <= narrowEndChars * character;
    } else {
        mNarrow = top->width() < narrowStartChars * character;
    }
}

int ColumnNavigator::shownColumn() const
{
    return showsOneColumn() ? mShownColumn : -1;
}

int ColumnNavigator::outerColumn(int index) const
{
    if (index < 0 || index >= mColumns.size() || !mColumns.at(index).widget) {
        return -1;
    }
    const QWidget *widget = mColumns.at(index).widget;
    int outer = index;
    for (int other = 0; other < mColumns.size(); ++other) {
        const QWidget *candidate = mColumns.at(other).widget;
        if (candidate && candidate != widget && candidate->isAncestorOf(widget) && (outer == index || candidate->isAncestorOf(mColumns.at(outer).widget))) {
            outer = other;
        }
    }
    return outer;
}

void ColumnNavigator::arrange(int index)
{
    if (!showsOneColumn()) {
        for (const QPointer<QWidget> &widget : std::as_const(mHiddenColumns)) {
            if (widget) {
                widget->show();
            }
        }
        mHiddenColumns.clear();
        mShownColumn = -1;
        updatePathBar();
        return;
    }
    if (index < 0) {
        return;
    }
    mShownColumn = index;
    const QScopedValueRollback arranging(mArranging, true);
    for (int other = 0; other < mColumns.size(); ++other) {
        QWidget *widget = mColumns.at(other).widget;
        if (!widget || outerColumn(other) != other) {
            continue;
        }
        if (other == index) {
            if (mHiddenColumns.removeAll(widget) > 0) {
                widget->show();
            }
        } else if (!hiddenOnPurpose(widget) && !mHiddenColumns.contains(widget)) {
            // Only columns shown now; one the feature hid stays its own.
            widget->hide();
            mHiddenColumns.append(widget);
        }
    }
    updatePathBar();
}

void ColumnNavigator::setColumnVisible(QWidget *widget, bool visible)
{
    if (!widget) {
        return;
    }
    int index = -1;
    for (int other = 0; other < mColumns.size(); ++other) {
        if (mColumns.at(other).widget == widget && outerColumn(other) == other) {
            index = other;
        }
    }
    if (!showsOneColumn() || index < 0) {
        widget->setVisible(visible);
        return;
    }
    if (!visible) {
        mHiddenColumns.removeAll(widget);
        widget->hide();
    } else if (index == mShownColumn) {
        widget->show();
    } else if (!mHiddenColumns.contains(widget)) {
        mHiddenColumns.append(widget);
    }
    updatePathBar();
}

QWidget *ColumnNavigator::pathBar(QWidget *parent)
{
    if (!mPathBar) {
        mPathBar = new QWidget(parent);
        mPathBar->setObjectName(QStringLiteral("columnPathBar"));
        auto layout = new QHBoxLayout(mPathBar);
        layout->setContentsMargins(2, 2, 2, 2);
        layout->setSpacing(0);
    }
    updatePathBar();
    return mPathBar;
}

void ColumnNavigator::updatePathBar()
{
    if (!mPathBar) {
        return;
    }
    auto layout = static_cast<QHBoxLayout *>(mPathBar->layout());
    while (QLayoutItem *item = layout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    mPathBar->setVisible(showsOneColumn());
    if (!showsOneColumn()) {
        return;
    }
    bool first = true;
    for (int index = 0; index < mColumns.size(); ++index) {
        const QWidget *widget = mColumns.at(index).widget;
        const QString title = mTitles.value(index);
        // Outer columns with a name that are shown or hidden only for one at a time.
        if (!widget || title.isEmpty() || outerColumn(index) != index || (hiddenOnPurpose(widget) && !mHiddenColumns.contains(widget))) {
            continue;
        }
        if (!first) {
            auto separator = new QLabel(mPathBar->isRightToLeft() ? QStringLiteral("\u2039") : QStringLiteral("\u203a"), mPathBar);
            separator->setEnabled(false);
            layout->addWidget(separator);
        }
        first = false;
        auto button = new QToolButton(mPathBar);
        button->setObjectName(QStringLiteral("columnPath_%1").arg(index));
        button->setText(title);
        button->setAutoRaise(true);
        button->setCheckable(true);
        button->setChecked(index == mShownColumn);
        button->setFocusPolicy(Qt::NoFocus);
        connect(button, &QToolButton::clicked, this, [this, index]() {
            arrange(index);
            focusColumn(index, 1);
            updatePathBar();
        });
        layout->addWidget(button);
    }
    layout->addStretch(1);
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
    const int shownBefore = mShownColumn;
    for (; index >= 0 && index < mColumns.size(); index += step) {
        const Column &column = mColumns.at(index);
        if (!column.widget || !column.widget->isEnabled()) {
            continue;
        }
        // One column at a time hid it: it slides in.
        const int outer = outerColumn(index);
        if (showsOneColumn() && outer >= 0 && mHiddenColumns.contains(mColumns.at(outer).widget)) {
            arrange(outer);
        }
        if (!column.widget->isVisible()) {
            continue;
        }
        if (column.focus) {
            column.focus();
        } else {
            column.widget->setFocus(Qt::OtherFocusReason);
        }
        return true;
    }
    // Nothing took focus: keep the column that was shown.
    if (showsOneColumn() && mShownColumn != shownBefore && shownBefore >= 0) {
        arrange(shownBefore);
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
    // The window's width decides one column when narrow (#581).
    if (event->type() == QEvent::Resize && sOneWhenNarrow && !mColumns.isEmpty() && watched == columnsWindow()) {
        const bool was = showsOneColumn();
        updateNarrow();
        if (showsOneColumn() != was) {
            rearrange();
        }
        return false;
    }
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
