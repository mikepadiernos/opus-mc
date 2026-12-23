/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QAbstractItemDelegate>
#include <QPointer>

class QAbstractItemView;

namespace KMail
{
/**
 * Space above and below each row of the message list (#223).
 *
 * messagelib draws its rows with fixed margins. This delegate wraps
 * messagelib's own: rows are taller by the padding twice, the row's
 * background, selection, and any color it has fill the whole row, and the
 * content is drawn by messagelib in the middle. messagelib finds what was
 * clicked from the row's top, so mouse positions on the list are moved up by
 * the padding, within the same row, before it sees them: clicks on icons such
 * as the star and the thread toggle land where they are drawn.
 *
 * Only vertical space can be added: messagelib aligns some items to the
 * row's left and others to its right, so a horizontal shift cannot be mapped
 * back for both.
 */
class MessageListSpacing : public QAbstractItemDelegate
{
    Q_OBJECT
public:
    /** The choices in Settings, in this order. */
    enum class Choice {
        /** messagelib's own spacing. */
        Classic,
        /** 2 px more above and below each row. */
        Default,
        /** 4 px more above and below each row. */
        Comfort,
    };

    /** Returns the space added above and below each row for @p choice, in pixels. */
    [[nodiscard]] static int padding(Choice choice);

    /**
     * Adds @p padding pixels above and below each row of @p view, a list whose
     * delegate is messagelib's, or changes the padding it has. 0 shows the rows
     * as messagelib draws them.
     */
    static void apply(QAbstractItemView *view, int padding);
    /** Returns the padding apply() gave @p view, or 0. */
    [[nodiscard]] static int paddingOf(const QAbstractItemView *view);

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    [[nodiscard]] QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    bool helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index) override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    MessageListSpacing(QAbstractItemDelegate *inner, QAbstractItemView *view, int padding);

    QPointer<QAbstractItemDelegate> mInner;
    QAbstractItemView *const mView;
    int mPadding = 0;
    bool mResending = false;
};
} // namespace KMail
