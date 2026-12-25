/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QPointer>
#include <QTimer>
#include <QWidgetAction>

namespace KMail
{
class SearchFieldHost;

/**
 * The message list's search field as a toolbar item (#237), named
 * "messagelist_search_field".
 *
 * messagelib builds a search row, with the field, its clear and search
 * command line buttons, and its search options, at the top of each tab. This
 * action shows the current tab's row in the first visible toolbar that holds
 * it, so the field can sit in the Search toolbar above or below the list, or
 * in any other toolbar. messagelib keeps using the row as before, so typing,
 * Escape, completion, and clearing behave the same.
 *
 * When every toolbar holding it is hidden, the row goes back to its tab,
 * hidden. When no toolbar holds it, it goes back to its tab and shows there,
 * as in the inherited layout, unless setShownAtHome() hides it. The row always
 * returns to its tab before a toolbar holding it is destroyed, and is deleted
 * if its tab goes first.
 */
class SearchFieldAction : public QWidgetAction
{
    Q_OBJECT
public:
    explicit SearchFieldAction(QObject *parent = nullptr);
    ~SearchFieldAction() override;

    /** Shows @p row, the current tab's search row, or none. The previous row goes back to its tab. */
    void setSearchRow(QWidget *row);
    [[nodiscard]] QWidget *searchRow() const;

    /** Returns the search row of @p tab that setSearchRow() has seen, also while it is in a toolbar, or nullptr. */
    [[nodiscard]] static QWidget *searchRowOf(const QWidget *tab);

    /** Places the row again, such as after a toolbar holding it was shown or hidden. */
    void updatePlacement();
    /** Places the row now rather than on the next event loop pass, such as before focusing it. */
    void placeNow();

    /**
     * Whether the row shows in its tab when no toolbar holds it; true by
     * default. Show Search Toolbar sets it, so the one setting hides the field
     * wherever it falls back to.
     */
    void setShownAtHome(bool shown);
    [[nodiscard]] bool isShownAtHome() const;

protected:
    QWidget *createWidget(QWidget *parent) override;
    void deleteWidget(QWidget *widget) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    friend class SearchFieldHost;
    void release(SearchFieldHost *host);
    void place();
    /** Puts @p row back where messagelib had it in its tab. */
    static void returnHome(QWidget *row);

    QPointer<QWidget> mRow;
    QList<QPointer<SearchFieldHost>> mHosts;
    QTimer mPlaceTimer;
    bool mShownAtHome = true;
};
} // namespace KMail
