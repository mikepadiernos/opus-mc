/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "statusfilteractions.h"

#include <Akonadi/MessageStatus>

#include <KActionCollection>
#include <KLocalizedString>

#include <QAbstractButton>
#include <QAction>
#include <QButtonGroup>
#include <QEvent>
#include <QIcon>
#include <QMetaObject>
#include <QWidget>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
// Object names inside messagelib's MessageList::Core::QuickSearchLine.
constexpr auto buttonsName = "mSearchStatusButtons"_L1;
constexpr auto groupName = "mButtonGroup"_L1;
constexpr auto searchFieldName = "quicksearch"_L1;
constexpr auto hiddenProperty = "opusInlineStatusButtonsHidden";
constexpr auto filterProperty = "opusInlineStatusButtonsWatched";

QString textFor(const char *name)
{
    const QLatin1StringView key(name);
    if (key == "messagelist_status_unread"_L1) {
        return i18nc("@action status filter", "Unread");
    }
    if (key == "messagelist_status_replied"_L1) {
        return i18nc("@action status filter", "Replied");
    }
    if (key == "messagelist_status_forwarded"_L1) {
        return i18nc("@action status filter", "Forwarded");
    }
    if (key == "messagelist_status_important"_L1) {
        return i18nc("@action status filter", "Important");
    }
    if (key == "messagelist_status_action_item"_L1) {
        return i18nc("@action status filter", "Action Item");
    }
    if (key == "messagelist_status_watched"_L1) {
        return i18nc("@action status filter", "Watched");
    }
    if (key == "messagelist_status_ignored"_L1) {
        return i18nc("@action status filter", "Ignored");
    }
    if (key == "messagelist_status_has_attachment"_L1) {
        return i18nc("@action status filter", "Has Attachment");
    }
    if (key == "messagelist_status_has_invitation"_L1) {
        return i18nc("@action status filter", "Has Invitation");
    }
    if (key == "messagelist_status_spam"_L1) {
        return i18nc("@action status filter", "Spam");
    }
    return i18nc("@action status filter", "Ham");
}

/** Keeps the row's buttons hidden when messagelib shows them again. */
class KeepHidden : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::Show && watched->property(hiddenProperty).toBool()) {
            QMetaObject::invokeMethod(
                watched,
                [widget = qobject_cast<QWidget *>(watched)]() {
                    if (widget && widget->property(hiddenProperty).toBool()) {
                        widget->hide();
                    }
                },
                Qt::QueuedConnection);
        }
        return false;
    }
};
}

QList<StatusFilterActions::Status> StatusFilterActions::statuses()
{
    return {
        {"messagelist_status_unread", Akonadi::MessageStatus::statusUnread().toQInt32(), "mail-unread"},
        {"messagelist_status_replied", Akonadi::MessageStatus::statusReplied().toQInt32(), "mail-replied"},
        {"messagelist_status_forwarded", Akonadi::MessageStatus::statusForwarded().toQInt32(), "mail-forwarded"},
        {"messagelist_status_important", Akonadi::MessageStatus::statusImportant().toQInt32(), "mail-mark-important"},
        {"messagelist_status_action_item", Akonadi::MessageStatus::statusToAct().toQInt32(), "mail-task"},
        {"messagelist_status_watched", Akonadi::MessageStatus::statusWatched().toQInt32(), "mail-thread-watch"},
        {"messagelist_status_ignored", Akonadi::MessageStatus::statusIgnored().toQInt32(), "mail-thread-ignored"},
        {"messagelist_status_has_attachment", Akonadi::MessageStatus::statusHasAttachment().toQInt32(), "mail-attachment"},
        {"messagelist_status_has_invitation", Akonadi::MessageStatus::statusHasInvitation().toQInt32(), "mail-invitation"},
        {"messagelist_status_spam", Akonadi::MessageStatus::statusSpam().toQInt32(), "mail-mark-junk"},
        {"messagelist_status_ham", Akonadi::MessageStatus::statusHam().toQInt32(), "mail-mark-notjunk"},
    };
}

StatusFilterActions::StatusFilterActions(KActionCollection *collection, QObject *parent)
    : QObject(parent)
{
    const QList<Status> all = statuses();
    for (const Status &status : all) {
        auto action = new QAction(QIcon::fromTheme(QLatin1StringView(status.iconName)), textFor(status.name), this);
        action->setObjectName(QLatin1StringView(status.name));
        action->setCheckable(true);
        action->setToolTip(i18nc("@info:tooltip %1 is a message status", "Show only %1 messages", action->text()));
        action->setEnabled(false);
        const int value = status.value;
        connect(action, &QAction::triggered, this, [this, value](bool checked) {
            // The row's own button filters the list, as when it is clicked.
            QAbstractButton *button = mGroup ? mGroup->button(value) : nullptr;
            if (button && button->isChecked() != checked) {
                button->click();
            }
            updateFromButtons();
        });
        if (collection) {
            collection->addAction(action->objectName(), action);
        }
        mActions.append(action);
    }
}

StatusFilterActions::~StatusFilterActions() = default;

QList<QAction *> StatusFilterActions::actions() const
{
    return mActions;
}

void StatusFilterActions::setSearchRow(QWidget *searchRow)
{
    for (const QMetaObject::Connection &connection : std::as_const(mConnections)) {
        disconnect(connection);
    }
    mConnections.clear();
    // The search options have a group of the same name; only the status buttons' one counts.
    const auto buttons = searchRow ? searchRow->findChild<QWidget *>(buttonsName) : nullptr;
    mGroup = buttons ? buttons->findChild<QButtonGroup *>(groupName, Qt::FindDirectChildrenOnly) : nullptr;
    if (mGroup) {
        mConnections.append(connect(mGroup, &QButtonGroup::idToggled, this, [this]() {
            updateFromButtons();
            Q_EMIT checkedChanged();
        }));
        mConnections.append(connect(mGroup, &QObject::destroyed, this, [this]() {
            setSearchRow(nullptr);
        }));
    }
    updateFromButtons();
}

void StatusFilterActions::updateFromButtons()
{
    for (int i = 0; i < mActions.size(); ++i) {
        QAction *action = mActions.at(i);
        QAbstractButton *button = mGroup ? mGroup->button(statuses().at(i).value) : nullptr;
        action->setEnabled(button && button->isEnabled());
        if (action->isChecked() != (button && button->isChecked())) {
            const QSignalBlocker blocker(action);
            action->setChecked(button && button->isChecked());
        }
    }
    Q_EMIT changed();
}

QStringList StatusFilterActions::checkedNames() const
{
    QStringList names;
    for (const QAction *action : mActions) {
        if (action->isChecked()) {
            names.append(action->objectName());
        }
    }
    return names;
}

void StatusFilterActions::setCheckedNames(const QStringList &names)
{
    for (QAction *action : std::as_const(mActions)) {
        const bool wanted = names.contains(action->objectName());
        if (action->isEnabled() && action->isChecked() != wanted) {
            // Triggering clicks the row's button, which filters the list as a click does.
            action->trigger();
        }
    }
}

void StatusFilterActions::setInlineButtonsVisible(QWidget *searchRow, bool visible)
{
    auto buttons = searchRow ? searchRow->findChild<QWidget *>(buttonsName) : nullptr;
    if (!buttons) {
        return;
    }
    if (!buttons->property(filterProperty).toBool()) {
        buttons->installEventFilter(new KeepHidden(buttons));
        buttons->setProperty(filterProperty, true);
    }
    buttons->setProperty(hiddenProperty, !visible);
    // Shown again only while messagelib shows its search field.
    const auto field = searchRow->findChild<QWidget *>(searchFieldName);
    buttons->setVisible(visible && (!field || !field->isHidden()));
}
} // namespace KMail

#include "moc_statusfilteractions.cpp"
