/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "newsnavigation.h"

#include <QAbstractItemModel>
#include <QList>

namespace KMail::NewsNavigation
{
namespace
{
void flatten(const QAbstractItemModel *model, const QModelIndex &parent, QList<QModelIndex> &indexes)
{
    for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
        const QModelIndex index = model->index(row, 0, parent);
        indexes.append(index);
        flatten(model, index, indexes);
    }
}
}

int nextRow(const QAbstractItemModel *model, int from, int step, const Accept &accept)
{
    if (!model || step == 0) {
        return -1;
    }
    const int count = model->rowCount();
    int row = from < 0 ? (step > 0 ? 0 : count - 1) : from + step;
    for (; row >= 0 && row < count; row += step) {
        if (!accept || accept(model->index(row, 0))) {
            return row;
        }
    }
    return -1;
}

QList<int> scrolledPast(int previousTop, int top)
{
    QList<int> rows;
    if (previousTop < 0 || top <= previousTop) {
        return rows;
    }
    for (int row = previousTop; row < top; ++row) {
        rows.append(row);
    }
    return rows;
}

QModelIndex nextInTree(const QAbstractItemModel *model, const QModelIndex &from, int step, const Accept &accept)
{
    if (!model || step == 0) {
        return {};
    }
    // News trees hold sources, folders, and feeds: few enough to walk in full.
    QList<QModelIndex> indexes;
    flatten(model, {}, indexes);
    const QModelIndex start = from.isValid() ? from.siblingAtColumn(0) : QModelIndex();
    const qsizetype position = start.isValid() ? indexes.indexOf(start) : -1;
    const qsizetype count = indexes.size();
    qsizetype i = position < 0 ? (step > 0 ? 0 : count - 1) : position + step;
    for (; i >= 0 && i < count; i += step) {
        if (!accept || accept(indexes.at(i))) {
            return indexes.at(i);
        }
    }
    return {};
}
}
