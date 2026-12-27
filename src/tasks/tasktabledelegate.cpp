/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "tasktabledelegate.h"
#include "taskquickentry.h"
#include "tasktablemodel.h"

#include <KLocalizedString>

#include <QAbstractItemView>
#include <QComboBox>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QLocale>
#include <QPersistentModelIndex>
#include <QSpinBox>

#include <algorithm>
#include <utility>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr const char *nearestProperty = "nearestRow";

bool isDate(int column)
{
    return column == TaskTableModel::DueColumn || column == TaskTableModel::StartColumn;
}
}

TaskTableDelegate::TaskTableDelegate(QAbstractItemView *view)
    : QStyledItemDelegate(view)
    , mView(view)
{
}

QWidget *TaskTableDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    switch (index.column()) {
    case TaskTableModel::StatusColumn: {
        auto box = new QComboBox(parent);
        box->addItem(i18nc("@item task status", "Needs action"), int(TaskTableModel::NeedsAction));
        box->addItem(i18nc("@item task status", "In progress"), int(TaskTableModel::InProgress));
        box->addItem(i18nc("@item task status", "Completed"), int(TaskTableModel::Completed));
        box->addItem(i18nc("@item task status", "Cancelled"), int(TaskTableModel::Cancelled));
        return box;
    }
    case TaskTableModel::PriorityColumn: {
        auto box = new QComboBox(parent);
        box->addItem(i18nc("@item task priority", "None"), 0);
        box->addItem(i18nc("@item task priority", "High"), 1);
        box->addItem(i18nc("@item task priority", "Medium"), 5);
        box->addItem(i18nc("@item task priority", "Low"), 9);
        return box;
    }
    case TaskTableModel::ProgressColumn: {
        auto spin = new QSpinBox(parent);
        spin->setRange(0, 100);
        spin->setSingleStep(10);
        spin->setSuffix(i18nc("@item:valuesuffix percent", "%"));
        return spin;
    }
    case TaskTableModel::DueColumn:
    case TaskTableModel::StartColumn: {
        auto line = new QLineEdit(parent);
        line->setPlaceholderText(i18nc("@info:placeholder", "None"));
        line->setToolTip(i18nc("@info:tooltip", "A date, or today, tomorrow, friday, or next week; empty for none"));
        return line;
    }
    case TaskTableModel::TagsColumn: {
        auto line = new QLineEdit(parent);
        line->setToolTip(i18nc("@info:tooltip", "Tags, separated by commas"));
        return line;
    }
    }
    return QStyledItemDelegate::createEditor(parent, option, index);
}

void TaskTableDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    const QVariant value = index.data(Qt::EditRole);
    if (auto box = qobject_cast<QComboBox *>(editor)) {
        int row = box->findData(value.toInt());
        box->setProperty(nearestProperty, -1);
        if (row < 0 && index.column() == TaskTableModel::PriorityColumn) {
            // Priorities set elsewhere, such as 3 or 7, show as the nearest choice.
            const int priority = value.toInt();
            row = priority < 5 ? 1 : 3;
            box->setProperty(nearestProperty, row);
        }
        box->setCurrentIndex(std::max(0, row));
    } else if (auto spin = qobject_cast<QSpinBox *>(editor)) {
        spin->setValue(value.toInt());
    } else if (auto line = qobject_cast<QLineEdit *>(editor); line && isDate(index.column())) {
        const QDate date = value.toDate();
        line->setText(date.isValid() ? QLocale().toString(date, QLocale::ShortFormat) : QString());
        line->selectAll();
    } else {
        QStyledItemDelegate::setEditorData(editor, index);
    }
}

void TaskTableDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{
    QVariant value;
    if (auto box = qobject_cast<QComboBox *>(editor)) {
        if (box->property(nearestProperty).toInt() == box->currentIndex()) {
            // A priority shown as the nearest choice stays as it was unless another is chosen.
            return;
        }
        value = box->currentData();
    } else if (auto spin = qobject_cast<QSpinBox *>(editor)) {
        spin->interpretText();
        value = spin->value();
    } else if (auto line = qobject_cast<QLineEdit *>(editor)) {
        if (isDate(index.column())) {
            const QString text = line->text().trimmed();
            const QDate date = TaskQuickEntry::parseDate(text, QDate::currentDate());
            if (!text.isEmpty() && !date.isValid()) {
                // Not a date: nothing changes.
                return;
            }
            value = date;
        } else {
            value = line->text();
        }
    } else {
        QStyledItemDelegate::setModelData(editor, model, index);
        return;
    }
    // Several chosen rows take the edit together; rows can move as each changes, so they are kept first.
    QList<QPersistentModelIndex> targets;
    const QItemSelectionModel *selection = mView->selectionModel();
    if (selection && selection->isRowSelected(index.row(), index.parent())) {
        const QModelIndexList rows = selection->selectedRows(index.column());
        for (const QModelIndex &row : rows) {
            targets.append(QPersistentModelIndex(row));
        }
    }
    if (targets.isEmpty()) {
        targets.append(QPersistentModelIndex(index));
    }
    for (const QPersistentModelIndex &target : std::as_const(targets)) {
        if (target.isValid()) {
            model->setData(target, value, Qt::EditRole);
        }
    }
}
} // namespace KMail

#include "moc_tasktabledelegate.cpp"
