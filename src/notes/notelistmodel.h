/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QSortFilterProxyModel>

namespace KMail
{
/**
 * The notes of a folder for the Notes workspace (#307): each row of the source
 * model that holds a note item, titled by its first heading or file name,
 * newest first, and filtered by the search text in its title or text.
 */
class NoteListModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit NoteListModel(QObject *parent = nullptr);
    ~NoteListModel() override;

    /** Shows only notes whose title or text contains @p text, ignoring case. */
    void setSearchText(const QString &text);

    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    [[nodiscard]] bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    QString mSearch;
};
} // namespace KMail
