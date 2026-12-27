/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QColor>
#include <QToolButton>

namespace KMail
{
class FolderAccordionButton final : public QToolButton
{
    Q_OBJECT
public:
    explicit FolderAccordionButton(QWidget *parent);
    static void installAccessibility();
    [[nodiscard]] QSize sizeHint() const override;

    QString key;
    QString counts;
    bool reorderable = false;
    /** The account color as a stripe at the leading edge, used instead of a fill in high contrast; invalid for none. */
    QColor stripe;

Q_SIGNALS:
    void navigate(int direction);
    void moveAccount(int direction);
    void accountDropped(const QString &source);
    /** F2 was pressed on an account's header. */
    void renameRequested();

protected:
    void paintEvent(QPaintEvent *) override;
    void keyPressEvent(QKeyEvent *event) override;
    /** Keeps Alt+Up/Down for reordering while a reorderable header has focus, ahead of window shortcuts. */
    bool event(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QPoint mDragStart;
};
}
