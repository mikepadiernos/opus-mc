/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "notefilter.h"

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
    /** Shows only notes that carry @p tag or a tag nested below it (#327); an empty tag shows every note. */
    void setTag(const QString &tag);
    [[nodiscard]] QString tag() const;
    /** Shows only notes @p filter accepts (#521), as well as the search and tag. */
    void setFilter(const NoteFilter &filter);
    [[nodiscard]] NoteFilter filter() const;
    /**
     * Keeps the note with item id @p id listed while it is edited, even when
     * an edit removes what the search or tag matched. Choosing another search
     * or tag ends it.
     */
    void keepVisible(qint64 id);

    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    [[nodiscard]] bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    QString mSearch;
    QString mTag;
    NoteFilter mFilter;
    qint64 mKept = -1;
};
} // namespace KMail
