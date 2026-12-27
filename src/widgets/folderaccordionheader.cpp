/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "folderaccordionheader_p.h"
#include "iconnormalizationstyle.h"

#include <KAcceleratorManager>
#include <QAccessibleWidget>
#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QKeyEvent>
#include <QMimeData>
#include <QPainter>
#include <QStyleOptionFocusRect>

using namespace KMail;
using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr auto accountMimeType = "application/x-opus-mc-account-section";

class AccessibleSectionButton final : public QAccessibleWidget
{
public:
    explicit AccessibleSectionButton(FolderAccordionButton *button)
        : QAccessibleWidget(button, QAccessible::Button)
    {
    }

    QAccessible::State state() const override
    {
        auto result = QAccessibleWidget::state();
        const auto button = static_cast<FolderAccordionButton *>(widget());
        result.expandable = true;
        result.expanded = button->isChecked();
        result.collapsed = !button->isChecked();
        return result;
    }

    QStringList actionNames() const override
    {
        return {QAccessibleActionInterface::pressAction(), QAccessibleActionInterface::setFocusAction()};
    }

    void doAction(const QString &action) override
    {
        if (action == QAccessibleActionInterface::pressAction()) {
            static_cast<FolderAccordionButton *>(widget())->click();
        } else {
            QAccessibleWidget::doAction(action);
        }
    }

    QStringList keyBindingsForAction(const QString &action) const override
    {
        return action == QAccessibleActionInterface::pressAction() ? QStringList{u"Space"_s, u"Enter"_s} : QAccessibleWidget::keyBindingsForAction(action);
    }
};

QAccessibleInterface *sectionAccessibility(const QString &, QObject *object)
{
    if (auto button = qobject_cast<FolderAccordionButton *>(object)) {
        return new AccessibleSectionButton(button);
    }
    return nullptr;
}
}

void FolderAccordionButton::installAccessibility()
{
    static const bool installed = []() {
        QAccessible::installFactory(sectionAccessibility);
        return true;
    }();
    Q_UNUSED(installed)
}

FolderAccordionButton::FolderAccordionButton(QWidget *parent)
    : QToolButton(parent)
{
    setObjectName(u"folderAccordionToggle"_s);
    setCheckable(true);
    setAutoRaise(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setContextMenuPolicy(Qt::CustomContextMenu);
    setAcceptDrops(true);
    KAcceleratorManager::setNoAccel(this);
}

QSize FolderAccordionButton::sizeHint() const
{
    return QSize(120, fontMetrics().height() * 2 + 12);
}

void FolderAccordionButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), palette().base());
    if (stripe.isValid()) {
        const int width = qMax(4, style()->pixelMetric(QStyle::PM_FocusFrameHMargin, nullptr, this));
        painter.fillRect(QStyle::visualRect(layoutDirection(), rect(), QRect(0, 0, width, height())), stripe);
    }
    const int padding = qMax(6, style()->pixelMetric(QStyle::PM_LayoutHorizontalSpacing, nullptr, this));
    const int arrowSize = style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, this);
    const int iconTop = 4 + qMax(0, (fontMetrics().height() - arrowSize) / 2);
    const int titlePadding = padding + (icon().isNull() ? 0 : arrowSize + padding);
    if (!icon().isNull()) {
        const auto iconRect = QStyle::visualRect(layoutDirection(), rect(), QRect(padding, iconTop, arrowSize, arrowSize));
        KMail::IconNormalizationStyle::iconFor(icon(), this)
            .paint(&painter, iconRect, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled, isChecked() ? QIcon::On : QIcon::Off);
    }
    QRect textRect = rect().adjusted(titlePadding, 4, -padding - arrowSize - padding, -4);
    textRect = QStyle::visualRect(layoutDirection(), rect(), textRect);
    const auto alignment = (isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter;
    painter.setPen(palette().color(QPalette::Text));
    QRect titleRect = textRect;
    titleRect.setHeight(fontMetrics().height());
    painter.drawText(titleRect, alignment, fontMetrics().elidedText(text(), Qt::ElideRight, titleRect.width()));
    titleRect.translate(0, fontMetrics().height());
    painter.setPen(palette().color(QPalette::PlaceholderText));
    painter.drawText(titleRect, alignment, fontMetrics().elidedText(counts, Qt::ElideRight, titleRect.width()));

    QStyleOption arrow;
    arrow.initFrom(this);
    arrow.rect = QStyle::visualRect(layoutDirection(), rect(), QRect(width() - padding - arrowSize, iconTop, arrowSize, arrowSize));
    const auto primitive = isChecked() ? QStyle::PE_IndicatorArrowDown : (isRightToLeft() ? QStyle::PE_IndicatorArrowLeft : QStyle::PE_IndicatorArrowRight);
    style()->drawPrimitive(primitive, &arrow, &painter, this);
    if (hasFocus()) {
        QStyleOptionFocusRect focus;
        focus.initFrom(this);
        focus.rect = rect().adjusted(1, 1, -1, -2);
        focus.backgroundColor = palette().color(QPalette::Base);
        style()->drawPrimitive(QStyle::PE_FrameFocusRect, &focus, &painter, this);
    }
}

bool FolderAccordionButton::event(QEvent *event)
{
    if (event->type() == QEvent::ShortcutOverride && reorderable) {
        const auto key = static_cast<QKeyEvent *>(event);
        if (key->modifiers() == Qt::AltModifier && (key->key() == Qt::Key_Up || key->key() == Qt::Key_Down)) {
            event->accept();
            return true;
        }
    }
    return QToolButton::event(event);
}

void FolderAccordionButton::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        click();
    } else if (event->key() == Qt::Key_F2 && event->modifiers() == Qt::NoModifier && reorderable) {
        Q_EMIT renameRequested();
    } else if (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) {
        const int direction = event->key() == Qt::Key_Up ? -1 : 1;
        if (event->modifiers() == Qt::AltModifier && reorderable) {
            Q_EMIT moveAccount(direction);
        } else if (event->modifiers() == Qt::NoModifier) {
            Q_EMIT navigate(direction);
        } else {
            QToolButton::keyPressEvent(event);
        }
    } else {
        QToolButton::keyPressEvent(event);
    }
}

void FolderAccordionButton::mousePressEvent(QMouseEvent *event)
{
    mDragStart = event->position().toPoint();
    QToolButton::mousePressEvent(event);
}

void FolderAccordionButton::mouseMoveEvent(QMouseEvent *event)
{
    if (reorderable && event->buttons().testFlag(Qt::LeftButton)
        && (event->position().toPoint() - mDragStart).manhattanLength() >= QApplication::startDragDistance()) {
        QDrag drag(this);
        auto mime = new QMimeData;
        mime->setData(QLatin1StringView(accountMimeType), key.toUtf8());
        drag.setMimeData(mime);
        setDown(false);
        drag.exec(Qt::MoveAction);
        return;
    }
    QToolButton::mouseMoveEvent(event);
}

void FolderAccordionButton::dragEnterEvent(QDragEnterEvent *event)
{
    if (reorderable && event->mimeData()->hasFormat(QLatin1StringView(accountMimeType))) {
        event->acceptProposedAction();
    }
}

void FolderAccordionButton::dragMoveEvent(QDragMoveEvent *event)
{
    if (reorderable && event->mimeData()->hasFormat(QLatin1StringView(accountMimeType))) {
        event->acceptProposedAction();
    }
}

void FolderAccordionButton::dropEvent(QDropEvent *event)
{
    if (reorderable && event->mimeData()->hasFormat(QLatin1StringView(accountMimeType))) {
        Q_EMIT accountDropped(QString::fromUtf8(event->mimeData()->data(QLatin1StringView(accountMimeType))));
        event->acceptProposedAction();
    }
}
