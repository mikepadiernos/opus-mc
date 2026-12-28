/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QListWidget>

namespace KMail
{
class FolderAccordion;

/**
 * The pinned views at the top of a feature's first column (#564), such as
 * Tasks' Today and Overdue: smart views across every source, above the
 * accordion of sources. Each row has an icon, a name, and a count. Down on the
 * last row goes on to the first accordion header, and Up on the first header
 * comes back, so the two act as one column.
 */
class PinnedViews : public QListWidget
{
    Q_OBJECT
public:
    explicit PinnedViews(QWidget *parent = nullptr);

    /** Adds a view with the identifier @p id, which chosen() reports. */
    void addView(int id, const QIcon &icon, const QString &name, const QString &toolTip = {});
    /** Shows @p count beside the view @p id; a negative count shows none. */
    void setCount(int id, int count);
    /** The count shown beside the view @p id, or -1. */
    [[nodiscard]] int viewCount(int id) const;

    /** The chosen view's identifier, or -1. */
    [[nodiscard]] int chosenView() const;
    /** Chooses the view @p id without emitting chosen(). */
    void choose(int id);

    /**
     * Continues the column into @p accordion: Down on the last view focuses
     * its first header, and Up on that header comes back here. Without the
     * accordion turned on, Down focuses @p accordion's view instead.
     */
    void continueInto(FolderAccordion *accordion, QWidget *view);

Q_SIGNALS:
    /** The user chose the view @p id. */
    void chosen(int id);
    /** Down on the last view, with nothing set by continueInto(). */
    void leftBottom();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;

private:
    /** Focuses the list from below, on the chosen view or else the last, choosing nothing. */
    void focusFromBelow();
    [[nodiscard]] QListWidgetItem *itemFor(int id) const;
    void fitHeight();

    /** While focus arrives, the row Qt makes current is not a choice. */
    bool mQuiet = false;
};
} // namespace KMail
