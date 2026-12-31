/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QPointer>
#include <QStyledItemDelegate>
#include <QTreeView>

namespace KMail
{
class OpusMessageModel;

/**
 * Draws the Opus MC message list's rows (#401) from OpusMessageModel's roles:
 * the sender and date on the first line, the subject on the second, unread in
 * bold, and flag and attachment marks. A thread's row has a badge at its
 * leading edge with the number of messages, and the unread count beside it
 * ("2/5"); replies have a bar along their leading edge. A row that starts a
 * date group draws the group's header above itself.
 */
class OpusMessageDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    [[nodiscard]] QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

    /** Where a thread row's badge is, in the view's coordinates; empty for other rows. */
    [[nodiscard]] static QRect badgeRect(const QStyleOptionViewItem &option, const QModelIndex &index);
    /** The badge's text: the number of messages, with the unread count before it when there is one. */
    [[nodiscard]] static QString badgeText(const QModelIndex &index);
};

/**
 * The Opus MC message list's view (#401): one column of rows drawn by
 * OpusMessageDelegate, extended selection, keyboard and pointer use as in any
 * Qt tree, and dragging messages to folders.
 *
 * Clicking a thread's badge opens or closes it. Opening a thread opens all of
 * it, and when its row was selected, selects the row of the message it showed,
 * so the preview stays; closing it selects the thread's row when a message
 * inside was current. Double click or Enter activates a row.
 */
class OpusMessageTree : public QTreeView
{
    Q_OBJECT
public:
    explicit OpusMessageTree(QWidget *parent = nullptr);
    ~OpusMessageTree() override;

    void setModel(QAbstractItemModel *model) override;

    /** Opens or closes the thread of @p index's top-level row. */
    void setThreadOpen(const QModelIndex &index, bool open);

    /** The drag actions the shown folder allows: Copy, plus Move when its messages can be deleted. */
    void setDragActions(Qt::DropActions actions);
    [[nodiscard]] Qt::DropActions dragActions() const;

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void startDrag(Qt::DropActions supportedActions) override;
    void rowsInserted(const QModelIndex &parent, int start, int end) override;

private:
    void threadExpanded(const QModelIndex &index);
    void threadCollapsed(const QModelIndex &index);

    QPointer<OpusMessageModel> mMessages;
    QList<QMetaObject::Connection> mModelConnections;
    Qt::DropActions mDragActions = Qt::CopyAction | Qt::MoveAction;
};
}
