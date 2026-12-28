/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messagecontactsselector.h"
#include "columnnavigator.h"

#include <KLocalizedString>

#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
MessageContactsSelector::MessageContactsSelector(QWidget *parent)
    : QFrame(parent, Qt::Popup)
    , mList(new QListWidget(this))
    , mCount(new QLabel(this))
{
    setObjectName(u"messageContactsSelector"_s);
    setAccessibleName(i18nc("@info:whatsthis", "People on this message"));
    setFrameShape(QFrame::StyledPanel);
    auto title = new QLabel(i18nc("@title people on a message", "Write To"), this);
    QFont font = title->font();
    font.setBold(true);
    title->setFont(font);
    mList->setObjectName(u"messageContactsList"_s);
    mList->setAccessibleName(i18nc("@info:whatsthis", "People on this message"));
    mList->setFrameShape(QFrame::NoFrame);
    mList->installEventFilter(this);
    title->setBuddy(mList);
    mCount->setObjectName(u"messageContactsCount"_s);
    auto hint = new QLabel(i18nc("@info keys of the message contacts list", "Ctrl+Space to mark several, Enter to write, Escape to go back"), this);
    hint->setEnabled(false);
    connect(mList, &QListWidget::itemChanged, this, &MessageContactsSelector::updateCount);
    connect(mList, &QListWidget::currentRowChanged, this, &MessageContactsSelector::updateCount);
    connect(mList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        const int row = mList->row(item);
        if (row < 0 || row >= mParticipants.size()) {
            return;
        }
        hide();
        Q_EMIT composeRequested({MessageContacts::recipient(mParticipants.at(row))});
    });
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->addWidget(title);
    layout->addWidget(mList, 1);
    layout->addWidget(mCount);
    layout->addWidget(hint);
}

MessageContactsSelector::~MessageContactsSelector() = default;

void MessageContactsSelector::open(const QList<MessageContacts::Participant> &participants, const QPoint &position, QWidget *returnFocus)
{
    mParticipants = participants;
    mReturnFocus = returnFocus;
    const QSignalBlocker blocker(mList);
    mList->clear();
    for (const MessageContacts::Participant &participant : participants) {
        const QString name = participant.name.isEmpty() ? participant.email : participant.name;
        // The header roles and the actual address, so people with the same name stay apart.
        auto item = new QListWidgetItem(i18nc("@item %1 is a name, %2 an email address, %3 header roles such as From, Cc",
                                              "%1 <%2> (%3)",
                                              name,
                                              participant.email,
                                              MessageContacts::roleText(participant.roles)),
                                        mList);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
    mList->setCurrentRow(0);
    mList->setMinimumWidth(std::min(mList->sizeHintForColumn(0) + 32, 640));
    mList->setFixedHeight(std::max(1, mList->count()) * mList->sizeHintForRow(0) + 2 * mList->frameWidth() + 4);
    updateCount();
    adjustSize();
    move(position);
    show();
    raise();
    mList->setFocus(Qt::PopupFocusReason);
}

QStringList MessageContactsSelector::recipients() const
{
    QStringList marked;
    for (int row = 0; row < mList->count(); ++row) {
        if (mList->item(row)->checkState() == Qt::Checked) {
            marked.append(MessageContacts::recipient(mParticipants.at(row)));
        }
    }
    if (marked.isEmpty() && mList->currentRow() >= 0 && mList->currentRow() < mParticipants.size()) {
        marked.append(MessageContacts::recipient(mParticipants.at(mList->currentRow())));
    }
    return marked;
}

void MessageContactsSelector::toggleMark()
{
    if (QListWidgetItem *item = mList->currentItem()) {
        item->setCheckState(item->checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked);
    }
}

void MessageContactsSelector::updateCount()
{
    int marked = 0;
    for (int row = 0; row < mList->count(); ++row) {
        marked += mList->item(row)->checkState() == Qt::Checked ? 1 : 0;
    }
    mCount->setText(marked > 0 ? i18ncp("@info", "Writes to 1 marked person.", "Writes to %1 marked people.", marked)
                               : i18nc("@info", "Writes to the chosen person."));
    mList->setAccessibleDescription(mCount->text());
}

void MessageContactsSelector::hideEvent(QHideEvent *event)
{
    QFrame::hideEvent(event);
    if (mReturnFocus) {
        mReturnFocus->setFocus(Qt::PopupFocusReason);
    }
}

bool MessageContactsSelector::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != mList || (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride)) {
        return QFrame::eventFilter(watched, event);
    }
    const auto key = static_cast<QKeyEvent *>(event);
    const Qt::KeyboardModifiers modifiers = key->modifiers() & ~Qt::KeypadModifier;
    const bool plain = modifiers == Qt::NoModifier;
    const bool mark = key->key() == Qt::Key_Space && modifiers == Qt::ControlModifier;
    // The navigation letters for Down, Up, and Left, j, k, and h unless chosen otherwise (#560).
    const ColumnNavigator::Move move = ColumnNavigator::letterMove(key->key(), key->modifiers());
    const bool letter = move == ColumnNavigator::Move::Down || move == ColumnNavigator::Move::Up || move == ColumnNavigator::Move::Previous;
    if (event->type() == QEvent::ShortcutOverride) {
        // Ctrl+Space and the letters are the list's own here.
        if (mark || letter) {
            event->accept();
            return true;
        }
        return QFrame::eventFilter(watched, event);
    }
    if (mark) {
        toggleMark();
        return true;
    }
    if (!plain) {
        return QFrame::eventFilter(watched, event);
    }
    if (move == ColumnNavigator::Move::Down) {
        mList->setCurrentRow(std::min(mList->currentRow() + 1, mList->count() - 1));
        return true;
    }
    if (move == ColumnNavigator::Move::Up) {
        mList->setCurrentRow(std::max(mList->currentRow() - 1, 0));
        return true;
    }
    if (move == ColumnNavigator::Move::Previous) {
        hide();
        return true;
    }
    switch (key->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter: {
        const QStringList to = recipients();
        hide();
        if (!to.isEmpty()) {
            Q_EMIT composeRequested(to);
        }
        return true;
    }
    case Qt::Key_Escape:
    case Qt::Key_Left:
        hide();
        return true;
    case Qt::Key_Space:
        // Space alone would toggle the check box; marking is Ctrl+Space.
        return true;
    default:
        break;
    }
    return QFrame::eventFilter(watched, event);
}
} // namespace KMail

#include "moc_messagecontactsselector.cpp"
