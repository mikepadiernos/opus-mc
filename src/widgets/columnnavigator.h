/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QWidget>

#include <functional>

namespace KMail
{
/**
 * Moves keyboard focus between the columns of a feature, such as folders,
 * messages, and preview (roadmap M00 item 7, docs/development/layout.md
 * #keyboard-workflow).
 *
 * Right advances to the next column once the focused entry has nothing to open
 * in place: an entry of a tree with children still expands or descends first.
 * Left returns to the previous column once the entry is a closed top-level one.
 * With letter keys on, h, j, k, and l act as Left, Down, Up, and Right, or the
 * letters chosen instead with setLetters() (#560). F6 and
 * Shift+F6 go to the next and previous column from anywhere inside them,
 * wrapping around, and Escape in a column after the list returns to the list
 * (#367). Enter and Space run a column's own actions where the feature
 * gives them, such as opening a message or starting a new one. Hidden or
 * disabled columns are skipped. Only focus moves, so each column keeps its
 * selection and scroll position. Text fields, editors, and item editors keep
 * every key.
 *
 * With one column at a time on (#562), only the column with focus shows; Left
 * and Right slide to the column before or after it, and a path bar names the
 * columns. Columns the feature hides itself stay hidden.
 */
class ColumnNavigator : public QObject
{
    Q_OBJECT
public:
    struct Column {
        Column() = default;
        Column(QWidget *widget,
               std::function<void()> focus = {},
               std::function<bool(QWidget *)> enter = {},
               std::function<bool(QWidget *)> space = {},
               std::function<bool(QWidget *)> next = {},
               std::function<bool(QWidget *, bool)> step = {})
            : widget(widget)
            , focus(std::move(focus))
            , enter(std::move(enter))
            , space(std::move(space))
            , next(std::move(next))
            , step(std::move(step))
        {
        }

        /** The column's widget; key presses anywhere inside it count. */
        QPointer<QWidget> widget;
        /** Gives the column focus; by default its widget takes it. */
        std::function<void()> focus;
        /**
         * The feature's action for Enter in this column, given the focused
         * widget; returns whether it acted, otherwise the key goes on as usual.
         */
        std::function<bool(QWidget *target)> enter;
        /** The feature's action for Space in this column, as for Enter. */
        std::function<bool(QWidget *target)> space;
        /**
         * Right in this column when no column after it can take focus, such
         * as opening a message's attachments; returns whether it did.
         */
        std::function<bool(QWidget *target)> next;
        /**
         * Left or Right (with @p forward) handled within the column first,
         * such as moving between the folder columns it holds; returns whether
         * it did, otherwise the usual moves apply.
         */
        std::function<bool(QWidget *target, bool forward)> step;
    };

    enum class Move {
        None,
        Previous,
        Next,
        Down,
        Up,
    };

    /** Watches key presses application-wide, acting only inside its columns. */
    explicit ColumnNavigator(QObject *parent = nullptr);
    ~ColumnNavigator() override;

    /** Sets the columns in navigation order, replacing earlier ones. */
    void setColumns(const QList<Column> &columns);

    /**
     * Names the columns, by their place in setColumns(), for the path bar;
     * a column inside another, or without a name, is not listed there.
     */
    void setTitles(const QStringList &titles);

    /** Whether only the column with focus shows, in every feature (#562). */
    [[nodiscard]] static bool oneAtATime();
    /** Turns one column at a time on or off for every navigator. */
    static void setOneAtATime(bool on);

    /** Whether one column at a time comes on by itself while a window is narrow (#581); one choice for every feature. */
    [[nodiscard]] static bool oneWhenNarrow();
    static void setOneWhenNarrow(bool on);

    /** Whether this navigator shows one column at a time now: turned on, or its window is narrow while that is on. */
    [[nodiscard]] bool showsOneColumn() const;

    /**
     * A bar naming the columns, with the one shown marked; choosing one goes
     * there. It shows only while one column at a time is on; the feature
     * places it above its columns.
     */
    [[nodiscard]] QWidget *pathBar(QWidget *parent);

    /** The column one column at a time shows, by its place in setColumns(); -1 when off. */
    [[nodiscard]] int shownColumn() const;

    /**
     * Shows or hides @p widget for the feature, such as View > Show Folder
     * List; with one column at a time on, a shown column waits until it is
     * the one shown, and a hidden one stays hidden when it is turned off.
     */
    void setColumnVisible(QWidget *widget, bool visible);

    /** Whether h, j, k, and l navigate; one choice for every feature. */
    [[nodiscard]] static bool letterKeys();
    static void setLetterKeys(bool enabled);

    /** Why letters cannot navigate. */
    enum class LettersProblem {
        None,
        /** Not exactly four. */
        Count,
        /** One is not an unshifted letter, digit, or punctuation key. */
        Unsupported,
        /** The same key twice. */
        Repeated,
    };

    /** The navigation letters for Left, Down, Up, and Right, in that order: "hjkl". */
    [[nodiscard]] static QString defaultLetters();
    /** The navigation letters in use, lowercase, in the order of defaultLetters(). */
    [[nodiscard]] static QString letters();
    /**
     * Uses @p letters for Left, Down, Up, and Right in every feature, in either
     * case; returns false and keeps the current ones when they cannot be used.
     */
    static bool setLetters(const QString &letters);
    /** Returns why @p letters cannot navigate, or LettersProblem::None. */
    [[nodiscard]] static LettersProblem lettersProblem(const QString &letters);

    /**
     * Returns the move a navigation letter makes, whether or not letter keys
     * are on, for lists that always take them such as Go To; Move::None for
     * any other key or with modifiers.
     */
    [[nodiscard]] static Move letterMove(int key, Qt::KeyboardModifiers modifiers);

    /** Returns what @p key with @p modifiers does; arrows Up and Down are left to the columns. */
    [[nodiscard]] static Move moveFor(int key, Qt::KeyboardModifiers modifiers, bool letterKeys);

    /** Returns whether keys typed in @p widget are text, which navigation never takes. */
    [[nodiscard]] static bool isTextEntry(const QWidget *widget);

    /**
     * Returns whether @p widget uses @p key (Enter or Space) itself, as a
     * button, box, or slider does, or a list whose entry Space ticks; column
     * actions leave it the key.
     */
    [[nodiscard]] static bool keepsActivationKeys(const QWidget *widget, int key);

    /** Returns the innermost column that contains @p widget, or -1; a column may sit inside another. */
    [[nodiscard]] int columnOf(const QWidget *widget) const;

    /** Focuses the first usable column from @p index in @p step direction; returns whether one took focus. */
    bool focusColumn(int index, int step = 1);

    /** Focuses the next usable column after @p from in @p step direction, wrapping around; returns whether one took focus. */
    bool cycleColumn(int from, int step);

    /** Sends @p key to @p target as if typed, past navigation, such as an Enter a column's action passes on. */
    void pass(QWidget *target, int key);

    /** The column Escape returns to from the ones after it, such as the message list; 1 by default, -1 for none. */
    void setListColumn(int column);

    /**
     * Opens feature choice for Left in a first column with nothing left to
     * close, for every feature's navigator; @p open gets the focused widget and
     * returns whether it opened. A navigator whose leftFirstColumn() signal is
     * connected reports it there instead.
     */
    static void setFeatureChoice(const std::function<bool(QWidget *from)> &open);

Q_SIGNALS:
    /** Left was pressed in the first column with nothing left to close; feature choice can open. */
    void leftFirstColumn();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** Returns whether the key belongs to the focused entry itself, such as expanding a tree entry. */
    [[nodiscard]] bool entryTakesKey(QWidget *target, Move move) const;
    void forward(QWidget *target, int key);
    /** Returns the column, not inside another, that holds column @p index. */
    [[nodiscard]] int outerColumn(int index) const;
    /** Shows the outer column @p index alone while one column at a time is on, or every column when off. */
    void arrange(int index);
    void updatePathBar();
    /** Arranges the columns again for the focused or shown column, after one column at a time changes. */
    void rearrange();
    /** Works out again whether the columns' window is narrow. */
    void updateNarrow();
    /** The window the columns are in. */
    [[nodiscard]] QWidget *columnsWindow() const;

    QList<Column> mColumns;
    QStringList mTitles;
    /** Columns hidden for one column at a time, shown again when it is off. */
    QList<QPointer<QWidget>> mHiddenColumns;
    int mShownColumn = -1;
    bool mArranging = false;
    /** Whether the columns' window is narrow, while one column when narrow is on. */
    bool mNarrow = false;
    QPointer<QWidget> mPathBar;
    int mListColumn = 1;
    bool mForwarding = false;
};
} // namespace KMail
