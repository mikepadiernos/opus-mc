/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "opusmessagetree.h"
#include "opusmessagemodel.h"

#include <KLocalizedString>

#include <QApplication>
#include <QIcon>
#include <QItemSelectionModel>
#include <QMouseEvent>
#include <QPainter>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
/** Space around a row's content and its date group header. */
constexpr int margin = 4;
/** Space between the badge or bar, the text, and the marks. */
constexpr int spacing = 6;
constexpr int lineGap = 2;
constexpr int barWidth = 3;

int headerHeight(const QFontMetrics &metrics)
{
    return metrics.height() + 2 * margin;
}

struct RowLayout {
    QRect header;
    QRect row;
    QRect badge;
    QRect firstLine;
    QRect secondLine;
};

RowLayout layoutRow(const QStyleOptionViewItem &option, const QModelIndex &index)
{
    RowLayout layout;
    const QFontMetrics &metrics = option.fontMetrics;
    layout.row = option.rect;
    if (index.data(OpusMessageModel::StartsDateGroupRole).toBool()) {
        layout.header = QRect(option.rect.left(), option.rect.top(), option.rect.width(), headerHeight(metrics));
        layout.row.setTop(layout.header.bottom() + 1);
    }
    QRect content = layout.row.adjusted(margin, margin, -margin, -margin);
    if (!index.parent().isValid()) {
        // Every top-level row keeps the badge's place, so senders line up.
        const QString text = OpusMessageDelegate::badgeText(index);
        const int width = std::max(metrics.horizontalAdvance(u"00"_s), metrics.horizontalAdvance(text)) + 2 * margin;
        if (!text.isEmpty()) {
            layout.badge = QRect(content.left(), content.top(), width, metrics.height());
        }
        content.setLeft(content.left() + width + spacing);
    } else {
        content.setLeft(content.left() + barWidth + spacing);
    }
    layout.firstLine = QRect(content.left(), content.top(), content.width(), metrics.height());
    layout.secondLine = QRect(content.left(), layout.firstLine.bottom() + 1 + lineGap, content.width(), metrics.height());
    return layout;
}
}

void OpusMessageDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    const QWidget *widget = opt.widget;
    QStyle *style = widget ? widget->style() : QApplication::style();
    const RowLayout layout = layoutRow(opt, index);
    const QFontMetrics &metrics = opt.fontMetrics;

    const bool enabled = opt.state & QStyle::State_Enabled;
    const bool active = opt.state & QStyle::State_Active;
    const bool selected = opt.state & QStyle::State_Selected;
    const QPalette::ColorGroup group = !enabled ? QPalette::Disabled : (active ? QPalette::Normal : QPalette::Inactive);
    const QColor text = opt.palette.color(group, selected ? QPalette::HighlightedText : QPalette::Text);
    QColor secondary = text;
    secondary.setAlphaF(0.7f);

    painter->save();

    if (layout.header.isValid()) {
        painter->fillRect(layout.header, opt.palette.brush(QPalette::Window));
        QFont headerFont = opt.font;
        headerFont.setBold(true);
        painter->setFont(headerFont);
        painter->setPen(opt.palette.color(QPalette::WindowText));
        painter->drawText(layout.header.adjusted(margin, 0, -margin, 0),
                          Qt::AlignVCenter | Qt::AlignLeading,
                          index.data(OpusMessageModel::DateGroupNameRole).toString());
    }

    QStyleOptionViewItem rowOption = opt;
    rowOption.rect = layout.row;
    rowOption.text.clear();
    rowOption.icon = QIcon();
    style->drawPrimitive(QStyle::PE_PanelItemViewItem, &rowOption, painter, widget);

    if (index.parent().isValid()) {
        const QRect bar(layout.row.left() + margin, layout.row.top() + margin, barWidth, layout.row.height() - 2 * margin);
        painter->fillRect(bar, selected ? text : opt.palette.color(group, QPalette::Highlight));
    }

    if (layout.badge.isValid()) {
        // Filled while the thread is closed, outlined while it is open.
        const bool open = index.data(OpusMessageModel::ThreadOpenRole).toBool();
        const QColor badgeColor = opt.palette.color(group, selected ? QPalette::HighlightedText : QPalette::Highlight);
        const QColor badgeForeground = opt.palette.color(group, selected ? QPalette::Highlight : QPalette::HighlightedText);
        const qreal radius = layout.badge.height() / 2.0;
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(badgeColor, 1));
        painter->setBrush(open ? QBrush(Qt::NoBrush) : QBrush(badgeColor));
        painter->drawRoundedRect(QRectF(layout.badge).adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
        painter->setFont(opt.font);
        painter->setPen(open ? badgeColor : badgeForeground);
        painter->drawText(layout.badge, Qt::AlignCenter, OpusMessageDelegate::badgeText(index));
    }

    const bool unread = index.data(OpusMessageModel::UnreadRole).toBool();
    const int iconSize = metrics.height();

    // First line: sender (or recipients), the flag, and the date.
    const QString date = index.data(OpusMessageModel::DateTextRole).toString();
    painter->setFont(opt.font);
    painter->setPen(secondary);
    painter->drawText(layout.firstLine, Qt::AlignVCenter | Qt::AlignTrailing, date);
    int reserved = metrics.horizontalAdvance(date) + spacing;
    if (index.data(OpusMessageModel::ImportantRole).toBool()) {
        const QRect iconRect(layout.firstLine.right() - reserved - iconSize + 1, layout.firstLine.top(), iconSize, iconSize);
        QIcon::fromTheme(u"mail-flagged"_s).paint(painter, iconRect);
        reserved += iconSize + spacing;
    }
    QFont senderFont = opt.font;
    senderFont.setBold(unread);
    painter->setFont(senderFont);
    painter->setPen(text);
    const QRect sender = layout.firstLine.adjusted(0, 0, -reserved, 0);
    painter->drawText(sender,
                      Qt::AlignVCenter | Qt::AlignLeading,
                      QFontMetrics(senderFont).elidedText(index.data(OpusMessageModel::CorrespondentRole).toString(), Qt::ElideRight, sender.width()));

    // Second line: subject and the attachment mark.
    int subjectReserved = 0;
    if (index.data(OpusMessageModel::AttachmentRole).toBool()) {
        const QRect iconRect(layout.secondLine.right() - iconSize + 1, layout.secondLine.top(), iconSize, iconSize);
        QIcon::fromTheme(u"mail-attachment"_s).paint(painter, iconRect);
        subjectReserved = iconSize + spacing;
    }
    painter->setFont(opt.font);
    painter->setPen(unread ? text : secondary);
    const QRect subject = layout.secondLine.adjusted(0, 0, -subjectReserved, 0);
    painter->drawText(subject,
                      Qt::AlignVCenter | Qt::AlignLeading,
                      metrics.elidedText(index.data(OpusMessageModel::SubjectRole).toString(), Qt::ElideRight, subject.width()));

    if (opt.state & QStyle::State_HasFocus) {
        QStyleOptionFocusRect focus;
        focus.QStyleOption::operator=(rowOption);
        focus.state |= QStyle::State_KeyboardFocusChange;
        focus.backgroundColor = opt.palette.color(group, selected ? QPalette::Highlight : QPalette::Base);
        style->drawPrimitive(QStyle::PE_FrameFocusRect, &focus, painter, widget);
    }

    painter->restore();
}

QSize OpusMessageDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    const QFontMetrics &metrics = opt.fontMetrics;
    int height = 2 * margin + 2 * metrics.height() + lineGap;
    if (index.data(OpusMessageModel::StartsDateGroupRole).toBool()) {
        height += headerHeight(metrics);
    }
    return {std::max(opt.rect.width(), 1), height};
}

QRect OpusMessageDelegate::badgeRect(const QStyleOptionViewItem &option, const QModelIndex &index)
{
    return layoutRow(option, index).badge;
}

QString OpusMessageDelegate::badgeText(const QModelIndex &index)
{
    if (!index.isValid() || index.parent().isValid()) {
        return {};
    }
    const int size = index.data(OpusMessageModel::ThreadSizeRole).toInt();
    if (size < 2) {
        return {};
    }
    const int unread = index.data(OpusMessageModel::ThreadUnreadRole).toInt();
    return unread > 0 ? u"%1/%2"_s.arg(unread).arg(size) : QString::number(size);
}

OpusMessageTree::OpusMessageTree(QWidget *parent)
    : QTreeView(parent)
{
    setObjectName(u"OpusMessageList"_s);
    setAccessibleName(i18nc("@info accessible name of the message list", "Messages"));
    setHeaderHidden(true);
    setRootIsDecorated(false);
    setItemsExpandable(true);
    setExpandsOnDoubleClick(false);
    setUniformRowHeights(false);
    setAllColumnsShowFocus(true);
    setAnimated(false);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setDragEnabled(true);
    setDragDropMode(QAbstractItemView::DragOnly);
    setDefaultDropAction(Qt::MoveAction);
    setItemDelegate(new OpusMessageDelegate(this));

    connect(this, &QTreeView::expanded, this, &OpusMessageTree::threadExpanded);
    connect(this, &QTreeView::collapsed, this, &OpusMessageTree::threadCollapsed);
}

OpusMessageTree::~OpusMessageTree() = default;

void OpusMessageTree::setModel(QAbstractItemModel *model)
{
    for (const QMetaObject::Connection &connection : std::as_const(mModelConnections)) {
        disconnect(connection);
    }
    mModelConnections.clear();
    QTreeView::setModel(model);
    mMessages = qobject_cast<OpusMessageModel *>(model);
    if (model) {
        // Whether a row starts a date group, and so its height, depends on the rows around it.
        mModelConnections.append(connect(model, &QAbstractItemModel::rowsRemoved, this, [this]() {
            scheduleDelayedItemsLayout();
        }));
    }
}

void OpusMessageTree::setThreadOpen(const QModelIndex &index, bool open)
{
    const QModelIndex top = OpusMessageModel::topOf(index);
    if (!top.isValid() || !model()->hasChildren(top)) {
        return;
    }
    if (open) {
        expand(top);
    } else {
        collapse(top);
    }
}

void OpusMessageTree::setDragActions(Qt::DropActions actions)
{
    mDragActions = actions;
}

Qt::DropActions OpusMessageTree::dragActions() const
{
    return mDragActions;
}

void OpusMessageTree::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && model()) {
        const QPoint position = event->position().toPoint();
        const QModelIndex index = indexAt(position);
        if (index.isValid() && !index.parent().isValid() && model()->hasChildren(index)) {
            QStyleOptionViewItem option;
            initViewItemOption(&option);
            option.rect = visualRect(index);
            if (OpusMessageDelegate::badgeRect(option, index).contains(position)) {
                // The badge opens and closes the thread without changing the selection.
                setThreadOpen(index, !isExpanded(index));
                event->accept();
                return;
            }
        }
    }
    QTreeView::mousePressEvent(event);
}

void OpusMessageTree::startDrag(Qt::DropActions supportedActions)
{
    const Qt::DropActions allowed = supportedActions & mDragActions;
    if (allowed) {
        QTreeView::startDrag(allowed);
    }
}

void OpusMessageTree::rowsInserted(const QModelIndex &parent, int start, int end)
{
    QTreeView::rowsInserted(parent, start, end);
    if (!parent.isValid()) {
        // The row below a new one may no longer start a date group.
        scheduleDelayedItemsLayout();
    }
}

void OpusMessageTree::threadExpanded(const QModelIndex &index)
{
    if (!mMessages) {
        return;
    }
    const Akonadi::Item::Id shownBefore = mMessages->shownItem(index).id();
    mMessages->setThreadOpen(index, true);
    if (index.parent().isValid()) {
        return;
    }
    // An open thread shows every message as a row of its own.
    QModelIndexList pending{index};
    while (!pending.isEmpty()) {
        const QModelIndex parent = pending.takeFirst();
        for (int row = 0, count = mMessages->rowCount(parent); row < count; ++row) {
            const QModelIndex child = mMessages->index(row, 0, parent);
            if (mMessages->hasChildren(child)) {
                expand(child);
                pending.append(child);
            }
        }
    }
    // The preview keeps the message the closed row showed.
    QItemSelectionModel *selection = selectionModel();
    if (selection && selection->currentIndex().siblingAtColumn(0) == index && selection->isSelected(index)) {
        const QModelIndex shown = mMessages->indexOf(shownBefore);
        if (shown.isValid() && shown != index) {
            selection->setCurrentIndex(shown, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
            scrollTo(shown);
        }
    }
}

void OpusMessageTree::threadCollapsed(const QModelIndex &index)
{
    if (!mMessages) {
        return;
    }
    mMessages->setThreadOpen(index, false);
    if (index.parent().isValid()) {
        return;
    }
    // A message hidden in the closed thread gives way to the thread's row.
    QItemSelectionModel *selection = selectionModel();
    const QModelIndex current = selection ? selection->currentIndex() : QModelIndex();
    if (current.isValid() && current.parent().isValid() && OpusMessageModel::topOf(current) == index) {
        selection->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    }
}

#include "moc_opusmessagetree.cpp"
