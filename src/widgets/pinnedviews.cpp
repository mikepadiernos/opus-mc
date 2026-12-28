/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "pinnedviews.h"
#include "folderaccordion.h"

#include <QKeyEvent>
#include <QLocale>
#include <QPainter>
#include <QPointer>
#include <QScopedValueRollback>
#include <QStyledItemDelegate>

namespace KMail
{
namespace
{
constexpr int sViewIdRole = Qt::UserRole + 40;
constexpr int sViewCountRole = Qt::UserRole + 41;

/** Paints a view's count at the row's trailing edge, dimmed, as the accordion headers do. */
class PinnedViewDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const int count = index.data(sViewCountRole).toInt();
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        QString countText;
        int countWidth = 0;
        if (count >= 0 && index.data(sViewCountRole).isValid()) {
            countText = QLocale().toString(count);
            countWidth = opt.fontMetrics.horizontalAdvance(countText) + 2 * opt.fontMetrics.averageCharWidth();
            opt.rect.adjust(opt.direction == Qt::RightToLeft ? countWidth : 0, 0, opt.direction == Qt::RightToLeft ? 0 : -countWidth, 0);
        }
        QStyledItemDelegate::paint(painter, opt, index);
        if (countText.isEmpty()) {
            return;
        }
        QRect countRect = option.rect;
        if (option.direction == Qt::RightToLeft) {
            countRect.setRight(countRect.left() + countWidth);
        } else {
            countRect.setLeft(countRect.right() - countWidth);
        }
        painter->save();
        const bool selected = option.state & QStyle::State_Selected;
        QColor color = option.palette.color(selected ? QPalette::HighlightedText : QPalette::Text);
        if (!selected) {
            color.setAlphaF(0.6);
        }
        painter->setPen(color);
        painter->drawText(countRect, Qt::AlignCenter, countText);
        painter->restore();
    }
};
} // namespace

PinnedViews::PinnedViews(QWidget *parent)
    : QListWidget(parent)
{
    setObjectName(QStringLiteral("pinnedViews"));
    setFrameShape(QFrame::NoFrame);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setUniformItemSizes(true);
    setItemDelegate(new PinnedViewDelegate(this));
    // A click, the keyboard, or choose() moves the current row; only the user's choices are reported.
    connect(this, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
        Q_EMIT chosen(item->data(sViewIdRole).toInt());
    });
    connect(this, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *current) {
        if (current && !signalsBlocked() && !mQuiet) {
            Q_EMIT chosen(current->data(sViewIdRole).toInt());
        }
    });
}

void PinnedViews::addView(int id, const QIcon &icon, const QString &name, const QString &toolTip)
{
    auto item = new QListWidgetItem(icon, name, this);
    item->setData(sViewIdRole, id);
    item->setToolTip(toolTip.isEmpty() ? name : toolTip);
    fitHeight();
}

void PinnedViews::setCount(int id, int count)
{
    if (QListWidgetItem *item = itemFor(id)) {
        item->setData(sViewCountRole, count >= 0 ? QVariant(count) : QVariant());
        // Screen readers hear the count with the name.
        item->setData(Qt::AccessibleTextRole, count >= 0 ? item->text() + QLatin1Char(' ') + QLocale().toString(count) : item->text());
    }
}

int PinnedViews::viewCount(int id) const
{
    const QListWidgetItem *item = itemFor(id);
    return item && item->data(sViewCountRole).isValid() ? item->data(sViewCountRole).toInt() : -1;
}

int PinnedViews::chosenView() const
{
    const QListWidgetItem *item = currentItem();
    return item ? item->data(sViewIdRole).toInt() : -1;
}

void PinnedViews::choose(int id)
{
    const QSignalBlocker blocker(this);
    setCurrentItem(itemFor(id));
}

void PinnedViews::continueInto(FolderAccordion *accordion, QWidget *view)
{
    const QPointer<FolderAccordion> guarded(accordion);
    const QPointer<QWidget> guardedView(view);
    connect(this, &PinnedViews::leftBottom, this, [guarded, guardedView]() {
        if (guarded && guarded->isEnabled() && guarded->focusFirstSection()) {
            return;
        }
        if (guardedView) {
            guardedView->setFocus(Qt::TabFocusReason);
        }
    });
    if (accordion) {
        connect(accordion, &FolderAccordion::leftTop, this, &PinnedViews::focusFromBelow);
    }
}

void PinnedViews::focusFromBelow()
{
    const QScopedValueRollback quiet(mQuiet, true);
    // Before focus arrives, which would make the first row current.
    if (currentRow() < 0 && count() > 0) {
        selectionModel()->setCurrentIndex(model()->index(count() - 1, 0), QItemSelectionModel::NoUpdate);
    }
    setFocus(Qt::BacktabFocusReason);
}

void PinnedViews::focusInEvent(QFocusEvent *event)
{
    // Tabbing in makes the first row current; Up, Down, or Enter choose.
    const QScopedValueRollback quiet(mQuiet, true);
    QListWidget::focusInEvent(event);
}

void PinnedViews::keyPressEvent(QKeyEvent *event)
{
    // Down past the last view goes on to the sources; the navigator sends its letter for Down as Down.
    const bool plain = (event->modifiers() & ~Qt::KeypadModifier) == Qt::NoModifier;
    if (plain && event->key() == Qt::Key_Down && currentRow() == count() - 1) {
        Q_EMIT leftBottom();
        return;
    }
    QListWidget::keyPressEvent(event);
}

QListWidgetItem *PinnedViews::itemFor(int id) const
{
    for (int row = 0; row < count(); ++row) {
        if (item(row)->data(sViewIdRole).toInt() == id) {
            return item(row);
        }
    }
    return nullptr;
}

void PinnedViews::fitHeight()
{
    const int rows = count();
    setFixedHeight(rows > 0 ? sizeHintForRow(0) * rows + 2 * frameWidth() : 0);
}
} // namespace KMail

#include "moc_pinnedviews.cpp"
