/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messagelistselection.h"

#include <QItemSelectionModel>
#include <QRegularExpression>
#include <QTreeView>

using namespace Qt::Literals::StringLiterals;

namespace KMail::MessageListSelection
{
namespace
{
/** Appends @p parent's descendants that are messages, in model order. */
void appendMessagesBelow(const QModelIndex &parent, QModelIndexList &out)
{
    const QAbstractItemModel *model = parent.model();
    for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
        const QModelIndex child = model->index(row, 0, parent);
        if (isMessage(child)) {
            out.append(child);
        }
        appendMessagesBelow(child, out);
    }
}

/** Appends every thread root below @p parent, in model order. */
void appendThreadRoots(const QAbstractItemModel *model, const QModelIndex &parent, QModelIndexList &out)
{
    for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
        const QModelIndex child = model->index(row, 0, parent);
        if (isMessage(child)) {
            // Messages below a message belong to its thread.
            out.append(child);
        } else {
            appendThreadRoots(model, child, out);
        }
    }
}

void appendAllMessages(const QAbstractItemModel *model, const QModelIndex &parent, QModelIndexList &out)
{
    for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
        const QModelIndex child = model->index(row, 0, parent);
        if (isMessage(child)) {
            out.append(child);
        }
        appendAllMessages(model, child, out);
    }
}

void appendVisibleMessages(const QTreeView *view, const QModelIndex &parent, QModelIndexList &out)
{
    const QAbstractItemModel *model = view->model();
    for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
        const QModelIndex child = model->index(row, 0, parent);
        if (isMessage(child)) {
            out.append(child);
        }
        if (view->isExpanded(child)) {
            appendVisibleMessages(view, child, out);
        }
    }
}
} // namespace

bool isMessage(const QModelIndex &index)
{
    return index.isValid() && index.data(itemIdRole).isValid();
}

QModelIndex threadRoot(const QModelIndex &message)
{
    if (!isMessage(message)) {
        return {};
    }
    QModelIndex root = message.siblingAtColumn(0);
    while (isMessage(root.parent())) {
        root = root.parent();
    }
    return root;
}

QModelIndexList threadMessages(const QModelIndex &root)
{
    QModelIndexList result;
    if (!isMessage(root)) {
        return result;
    }
    result.append(root);
    appendMessagesBelow(root, result);
    return result;
}

QModelIndex adjacentThread(const QModelIndex &current, bool forward)
{
    const QModelIndex root = threadRoot(current);
    if (!root.isValid()) {
        return {};
    }
    QModelIndexList roots;
    appendThreadRoots(root.model(), QModelIndex(), roots);
    const qsizetype position = roots.indexOf(root);
    if (position < 0) {
        return {};
    }
    const qsizetype target = forward ? position + 1 : position - 1;
    return target >= 0 && target < roots.size() ? roots.at(target) : QModelIndex();
}

QString normalizedSubject(const QString &subject)
{
    static const QRegularExpression prefix(uR"re(^\s*(re|fwd?|aw|wg|sv|vs)\s*(\[\d+\])?\s*:\s*(\[\d+\]\s*)?)re"_s, QRegularExpression::CaseInsensitiveOption);
    QString result = subject;
    QRegularExpressionMatch match;
    while ((match = prefix.match(result)).hasMatch()) {
        result.remove(0, match.capturedLength());
    }
    return result.simplified().toCaseFolded();
}

QModelIndexList similarMessages(const QModelIndex &message, const std::function<QString(const QModelIndex &)> &subjectOf)
{
    QModelIndexList result;
    if (!isMessage(message)) {
        return result;
    }
    const QString wanted = normalizedSubject(subjectOf(message));
    if (wanted.isEmpty()) {
        return {message};
    }
    QModelIndexList all;
    appendAllMessages(message.model(), QModelIndex(), all);
    for (const QModelIndex &candidate : std::as_const(all)) {
        if (normalizedSubject(subjectOf(candidate)) == wanted) {
            result.append(candidate);
        }
    }
    return result;
}

QModelIndexList visibleMessages(const QTreeView *view)
{
    QModelIndexList result;
    if (view->model()) {
        appendVisibleMessages(view, view->rootIndex(), result);
    }
    return result;
}

void select(QTreeView *view, const QModelIndexList &messages, const QModelIndex &current)
{
    QItemSelectionModel *selection = view->selectionModel();
    if (!selection) {
        return;
    }
    QItemSelection rows;
    for (const QModelIndex &index : messages) {
        rows.select(index, index);
    }
    selection->select(rows, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    if (current.isValid()) {
        selection->setCurrentIndex(current, QItemSelectionModel::NoUpdate);
        view->scrollTo(current);
    }
}

void invertSelection(QTreeView *view)
{
    QItemSelectionModel *selection = view->selectionModel();
    if (!selection) {
        return;
    }
    // Build the result explicitly rather than toggling, so the outcome does not
    // depend on how the selection model merges toggled ranges across parents.
    QItemSelection rows;
    const QModelIndexList visible = visibleMessages(view);
    for (const QModelIndex &index : visible) {
        if (!selection->isSelected(index)) {
            rows.select(index, index);
        }
    }
    selection->select(rows, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
}
} // namespace KMail::MessageListSelection
