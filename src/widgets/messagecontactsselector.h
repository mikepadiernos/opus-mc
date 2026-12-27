/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "messagecontacts.h"

#include <QFrame>
#include <QPointer>

class QLabel;
class QListWidget;

namespace KMail
{
/**
 * The message's people, for writing to them (#534): Space in the preview
 * opens it. Up and Down, or j and k, move; Ctrl+Space marks or unmarks the
 * focused person; Enter writes to the marked people, or to the focused one
 * when none is marked; Escape, Left, or h close it. Opening a composer never
 * sends, and marks start empty each time it opens.
 */
class MessageContactsSelector : public QFrame
{
    Q_OBJECT
public:
    explicit MessageContactsSelector(QWidget *parent = nullptr);
    ~MessageContactsSelector() override;

    /** Lists @p participants at @p position, in global coordinates; closing gives focus back to @p returnFocus. */
    void open(const QList<MessageContacts::Participant> &participants, const QPoint &position, QWidget *returnFocus);

    /** The recipients Enter writes to now. */
    [[nodiscard]] QStringList recipients() const;

Q_SIGNALS:
    /** Enter was pressed: open a composer to @p recipients. */
    void composeRequested(const QStringList &recipients);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void toggleMark();
    void updateCount();

    QListWidget *const mList;
    QLabel *const mCount;
    QList<MessageContacts::Participant> mParticipants;
    QPointer<QWidget> mReturnFocus;
};
} // namespace KMail
