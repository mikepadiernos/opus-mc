/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QStyledItemDelegate>

class QAbstractItemView;

namespace KMail
{
/**
 * Edits the Tasks table's cells in place (#514): a list for the status and
 * the priority, a number for the progress, and text for the title, the tags,
 * and the dates, which take the same words as quick entry. An edit to a cell
 * in a chosen row is made to each chosen row.
 */
class TaskTableDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit TaskTableDelegate(QAbstractItemView *view);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const override;

private:
    QAbstractItemView *const mView;
};
} // namespace KMail
