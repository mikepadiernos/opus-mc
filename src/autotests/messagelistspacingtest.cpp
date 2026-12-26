/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/messagelistspacing.h"

#include <QMouseEvent>
#include <QPainter>
#include <QProxyStyle>
#include <QStandardItemModel>
#include <QStyleFactory>
#include <QStyleOption>
#include <QStyledItemDelegate>
#include <QTest>
#include <QTreeView>

using KMail::MessageListSpacing;

namespace
{
/** Stands in for messagelib's delegate: a fixed row height, and the rectangles it is asked to paint. */
class RecordingDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return {100, 20};
    }
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        painted.append(option.rect);
        QStyledItemDelegate::paint(painter, option, index);
    }
    mutable QList<QRect> painted;
};

/** Stands in for messagelib's view: where it is told the mouse was pressed. */
class RecordingView : public QTreeView
{
public:
    QList<QPoint> pressed;

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        pressed.append(event->position().toPoint());
        QTreeView::mousePressEvent(event);
    }
};

/** Shades alternate rows again with each item, under its selection, as Breeze and the styles based on it do. */
class ItemShadingStyle : public QProxyStyle
{
public:
    using QProxyStyle::QProxyStyle;
    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override
    {
        const auto item = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (element != PE_PanelItemViewItem || !item) {
            QProxyStyle::drawPrimitive(element, option, painter, widget);
            return;
        }
        if (item->features & QStyleOptionViewItem::Alternate) {
            painter->fillRect(item->rect, item->palette.brush(QPalette::AlternateBase));
        }
        if (item->state & State_Selected) {
            painter->fillRect(item->rect, item->palette.brush(QPalette::Highlight));
        }
    }
};
}

class MessageListSpacingTest : public QObject
{
    Q_OBJECT

    QStandardItemModel mModel;

private Q_SLOTS:
    void initTestCase()
    {
        for (int i = 0; i < 5; ++i) {
            mModel.appendRow(new QStandardItem(QStringLiteral("Message %1").arg(i)));
        }
    }

    void choices()
    {
        QCOMPARE(MessageListSpacing::extraHeight(MessageListSpacing::Choice::Classic), 0);
        QCOMPARE(MessageListSpacing::extraHeight(MessageListSpacing::Choice::Default), 2);
        QCOMPARE(MessageListSpacing::extraHeight(MessageListSpacing::Choice::Comfort), 5);
        // Split above and below the content, any odd pixel below.
        QCOMPARE(MessageListSpacing::spaceAbove(2), 1);
        QCOMPARE(MessageListSpacing::spaceAbove(5), 2);
        QCOMPARE(MessageListSpacing::spaceAbove(0), 0);
    }

    void addsSpaceToEachRow_data()
    {
        QTest::addColumn<bool>("uniform");
        QTest::newRow("one height for every row") << true;
        QTest::newRow("each row its own height") << false;
    }

    void addsSpaceToEachRow()
    {
        QFETCH(bool, uniform);
        RecordingView view;
        view.setUniformRowHeights(uniform);
        view.setModel(&mModel);
        auto inner = new RecordingDelegate(&view);
        view.setItemDelegate(inner);
        view.resize(300, 300);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QCOMPARE(view.visualRect(mModel.index(1, 0)).height(), 20);

        // Comfort: 5 px more, 2 above the content and 3 below.
        MessageListSpacing::apply(&view, 5);
        QCOMPARE(MessageListSpacing::extraHeightOf(&view), 5);
        QTRY_COMPARE(view.visualRect(mModel.index(1, 0)).height(), 25);
        const QRect row = view.visualRect(mModel.index(1, 0));

        // messagelib draws its content in between, and once over the whole row for the background.
        inner->painted.clear();
        view.viewport()->repaint();
        QVERIFY(inner->painted.contains(row.adjusted(0, 2, 0, -3)));
        QVERIFY(std::any_of(inner->painted.cbegin(), inner->painted.cend(), [&row](const QRect &rect) {
            return rect.bottom() == row.bottom() && rect.top() < row.top();
        }));

        // Clicks reach messagelib where it drew them, within the same row.
        view.pressed.clear();
        QTest::mouseClick(view.viewport(), Qt::LeftButton, {}, QPoint(10, row.top() + 2 + 7));
        QCOMPARE(view.pressed.constLast(), QPoint(10, row.top() + 7));
        QTest::mouseClick(view.viewport(), Qt::LeftButton, {}, QPoint(10, row.top() + 1));
        QCOMPARE(view.pressed.constLast().y(), row.top());
        QCOMPARE(view.currentIndex(), mModel.index(1, 0));
        QTest::mouseClick(view.viewport(), Qt::LeftButton, {}, QPoint(10, row.bottom()));
        QCOMPARE(view.pressed.constLast().y(), row.bottom() - 2);
        QCOMPARE(view.currentIndex(), mModel.index(1, 0));

        // Back to messagelib's own spacing, with the same delegate in place.
        MessageListSpacing::apply(&view, 0);
        QTRY_COMPARE(view.visualRect(mModel.index(1, 0)).height(), 20);
        const QRect classic = view.visualRect(mModel.index(1, 0));
        QTest::mouseClick(view.viewport(), Qt::LeftButton, {}, QPoint(10, classic.top() + 7));
        QCOMPARE(view.pressed.constLast(), QPoint(10, classic.top() + 7));
        inner->painted.clear();
        view.viewport()->repaint();
        QVERIFY(inner->painted.contains(classic));

        // Default: 2 px more, one above and one below.
        MessageListSpacing::apply(&view, 2);
        QTRY_COMPARE(view.visualRect(mModel.index(1, 0)).height(), 22);
        inner->painted.clear();
        view.viewport()->repaint();
        QVERIFY(inner->painted.contains(view.visualRect(mModel.index(1, 0)).adjusted(0, 1, 0, -1)));
    }

    void selectionCoversTheStripe_data()
    {
        QTest::addColumn<int>("extraHeight");
        QTest::newRow("classic") << 0;
        QTest::newRow("default") << 2;
        QTest::newRow("comfort") << 5;
    }

    void selectionCoversTheStripe()
    {
        QFETCH(int, extraHeight);
        const QColor base(Qt::black);
        const QColor stripe(Qt::blue);
        const QColor selection(Qt::red);
        ItemShadingStyle style(QStyleFactory::create(QStringLiteral("Fusion")));
        QTreeView view;
        view.setStyle(&style);
        QPalette palette;
        for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive}) {
            palette.setColor(group, QPalette::Base, base);
            palette.setColor(group, QPalette::AlternateBase, stripe);
            palette.setColor(group, QPalette::Highlight, selection);
        }
        view.setPalette(palette);
        // No focus frame over the colors.
        view.setFocusPolicy(Qt::NoFocus);
        view.setAlternatingRowColors(true);
        view.setSelectionMode(QAbstractItemView::MultiSelection);
        view.setModel(&mModel);
        view.setItemDelegate(new RecordingDelegate(&view));
        MessageListSpacing::apply(&view, extraHeight);
        view.resize(300, 300);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));

        // Clear of the text, over the full height of the row.
        const auto rowColors = [&view, this](int row) {
            const QImage image = view.viewport()->grab().toImage();
            const QRect rect = view.visualRect(mModel.index(row, 0));
            QList<QColor> colors;
            for (int y = rect.top(); y <= rect.bottom(); ++y) {
                colors.append(image.pixelColor(rect.right() - 5, y));
            }
            return colors;
        };
        const int height = 20 + extraHeight;
        QCOMPARE(rowColors(0), QList<QColor>(height, base));
        QCOMPARE(rowColors(1), QList<QColor>(height, stripe));

        view.selectionModel()->select(mModel.index(0, 0), QItemSelectionModel::Select);
        view.selectionModel()->select(mModel.index(1, 0), QItemSelectionModel::Select);
        QCOMPARE(rowColors(0), QList<QColor>(height, selection));
        QCOMPARE(rowColors(1), QList<QColor>(height, selection));
        // Rows that are not selected keep their stripe.
        QCOMPARE(rowColors(2), QList<QColor>(height, base));
        QCOMPARE(rowColors(3), QList<QColor>(height, stripe));
    }
};

QTEST_MAIN(MessageListSpacingTest)

#include "messagelistspacingtest.moc"
