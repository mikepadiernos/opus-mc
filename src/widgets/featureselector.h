/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QFrame>
#include <QIcon>
#include <QPointer>

class QLabel;
class QListWidget;

namespace KMail
{
/**
 * The keyboard feature selector (roadmap M00 item 7, docs/development/layout.md
 * #keyboard-workflow): Left from a feature's first column lists the features
 * with the current one chosen. Up and Down, or j and k, move the choice without
 * switching; Enter switches to the chosen feature; Escape, Right, or l close it
 * and give focus back where it was. A feature that is not available stays
 * listed with the reason, and Enter on it does nothing.
 */
class FeatureSelector : public QFrame
{
    Q_OBJECT
public:
    struct Entry {
        int id = 0;
        QString name;
        QIcon icon;
        bool available = true;
        /** Why it is not available, shown when it is chosen. */
        QString reason;
    };

    explicit FeatureSelector(QWidget *parent = nullptr);
    ~FeatureSelector() override;

    /**
     * Lists @p entries with @p current chosen and shows the selector at
     * @p position, in global coordinates. Closing it gives focus back to
     * @p returnFocus unless another feature is chosen.
     */
    void open(const QList<Entry> &entries, int current, const QPoint &position, QWidget *returnFocus);

    /** The id of the entry the choice is on, or -1. */
    [[nodiscard]] int chosenId() const;

Q_SIGNALS:
    /** Enter was pressed on the available feature @p id. */
    void chosen(int id);
    /** The selector closed without a choice. */
    void dismissed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void activate();
    void dismiss();
    void updateReason();

    QListWidget *const mList;
    QLabel *const mReason;
    QPointer<QWidget> mReturnFocus;
    bool mChosen = false;
};
} // namespace KMail
