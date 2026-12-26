/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messagelistspacing.h"

#include <QAbstractItemView>
#include <QCoreApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>

#include <algorithm>

namespace KMail
{
int MessageListSpacing::extraHeight(Choice choice)
{
    switch (choice) {
    case Choice::Classic:
        return 0;
    case Choice::Default:
        return 2;
    case Choice::Comfort:
        return 5;
    }
    return 0;
}

int MessageListSpacing::spaceAbove(int extraHeight)
{
    return std::max(0, extraHeight) / 2;
}

MessageListSpacing::MessageListSpacing(QAbstractItemDelegate *inner, QAbstractItemView *view, int extraHeight)
    : QAbstractItemDelegate(view)
    , mInner(inner)
    , mView(view)
    , mExtraHeight(extraHeight)
{
    if (mInner) {
        connect(mInner, &QAbstractItemDelegate::sizeHintChanged, this, &QAbstractItemDelegate::sizeHintChanged);
    }
    view->viewport()->installEventFilter(this);
}

void MessageListSpacing::apply(QAbstractItemView *view, int extraHeight)
{
    if (!view) {
        return;
    }
    extraHeight = std::max(0, extraHeight);
    if (auto spacing = qobject_cast<MessageListSpacing *>(view->itemDelegate())) {
        if (spacing->mExtraHeight == extraHeight) {
            return;
        }
        spacing->mExtraHeight = extraHeight;
    } else if (extraHeight > 0) {
        view->setItemDelegate(new MessageListSpacing(view->itemDelegate(), view, extraHeight));
    } else {
        return;
    }
    // Row heights are cached, also as one height for every row.
    view->doItemsLayout();
    view->viewport()->update();
}

int MessageListSpacing::extraHeightOf(const QAbstractItemView *view)
{
    const auto spacing = view ? qobject_cast<const MessageListSpacing *>(view->itemDelegate()) : nullptr;
    return spacing ? spacing->mExtraHeight : 0;
}

void MessageListSpacing::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    if (!mInner) {
        return;
    }
    if (mExtraHeight <= 0) {
        mInner->paint(painter, option, index);
        return;
    }
    // The focus frame is drawn once, around the whole row.
    QStyleOptionViewItem background = option;
    background.state &= ~QStyle::State_HasFocus;
    // messagelib fills the row's background, selection, and color, then lays out its content from the top. Taller upwards and
    // clipped to the row, the fill covers the whole row while the content lands above it, out of sight.
    background.rect.setTop(option.rect.top() - 2 * option.rect.height());
    painter->save();
    painter->setClipRect(option.rect, Qt::IntersectClip);
    mInner->paint(painter, background, index);
    painter->restore();

    // The content in the middle, without a second selection drawn over the first, or a second stripe, which some styles
    // draw with the item, over the selection.
    QStyleOptionViewItem content = option;
    content.state &= ~QStyle::State_HasFocus;
    content.features &= ~QStyleOptionViewItem::Alternate;
    const int above = spaceAbove(mExtraHeight);
    content.rect.adjust(0, above, 0, -(mExtraHeight - above));
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        content.palette.setBrush(group, QPalette::Highlight, Qt::transparent);
    }
    mInner->paint(painter, content, index);

    if (option.state & QStyle::State_HasFocus) {
        QStyleOptionFocusRect focus;
        focus.QStyleOption::operator=(option);
        focus.rect = option.rect;
        focus.backgroundColor = option.palette.color((option.state & QStyle::State_Selected) ? QPalette::Highlight : QPalette::Base);
        const QStyle *style = option.widget ? option.widget->style() : mView->style();
        style->drawPrimitive(QStyle::PE_FrameFocusRect, &focus, painter, option.widget);
    }
}

QSize MessageListSpacing::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    if (!mInner) {
        return {};
    }
    return mInner->sizeHint(option, index) + QSize(0, mExtraHeight);
}

bool MessageListSpacing::helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    return mInner ? mInner->helpEvent(event, view, option, index) : false;
}

bool MessageListSpacing::eventFilter(QObject *watched, QEvent *event)
{
    if (mResending || mExtraHeight <= 0 || watched != mView->viewport()) {
        return false;
    }
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
    case QEvent::MouseMove:
        break;
    default:
        return false;
    }
    auto mouse = static_cast<QMouseEvent *>(event);
    const QPoint position = mouse->position().toPoint();
    const QModelIndex index = mView->indexAt(position);
    if (!index.isValid()) {
        return false;
    }
    // Where messagelib draws the content of this row, the same row as before.
    const QRect row = mView->visualRect(index);
    const int y = std::clamp(position.y() - spaceAbove(mExtraHeight), row.top(), row.bottom());
    if (y == position.y()) {
        return false;
    }
    const QPointF delta(0, y - position.y());
    QMouseEvent mapped(mouse->type(),
                       mouse->position() + delta,
                       mouse->scenePosition() + delta,
                       mouse->globalPosition(),
                       mouse->button(),
                       mouse->buttons(),
                       mouse->modifiers(),
                       mouse->pointingDevice());
    mapped.setTimestamp(mouse->timestamp());
    mResending = true;
    QCoreApplication::sendEvent(watched, &mapped);
    mResending = false;
    event->setAccepted(mapped.isAccepted());
    return true;
}
} // namespace KMail

#include "moc_messagelistspacing.cpp"
