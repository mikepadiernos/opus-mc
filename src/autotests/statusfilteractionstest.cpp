/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/statusfilteractions.h"
#include "../widgets/messagelisttoolbarlayout.h"

#include <Akonadi/MessageStatus>
#include <MessageList/QuickSearchLine>

#include <QAction>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::StatusFilterActions;
using MessageList::Core::QuickSearchLine;

class StatusFilterActionsTest : public QObject
{
    Q_OBJECT

    static QAction *action(const StatusFilterActions &filters, const char *name)
    {
        const QList<QAction *> actions = filters.actions();
        for (QAction *candidate : actions) {
            if (candidate->objectName() == QLatin1StringView(name)) {
                return candidate;
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    void namesMatchTheToolbarDefaults()
    {
        QStringList names;
        const QList<StatusFilterActions::Status> statuses = StatusFilterActions::statuses();
        for (const StatusFilterActions::Status &status : statuses) {
            names.append(QLatin1StringView(status.name));
        }
        QCOMPARE(names, KMail::MessageListToolBarLayout::defaultActionNames());
        StatusFilterActions filters(nullptr);
        QCOMPARE(filters.actions().size(), 11);
        // Without a search row there is nothing to filter.
        QVERIFY(!action(filters, "messagelist_status_unread")->isEnabled());
    }

    void actionsDriveMessagelibsButtons()
    {
        QuickSearchLine row;
        row.show();
        StatusFilterActions filters(nullptr);
        filters.setSearchRow(&row);
        QAction *unread = action(filters, "messagelist_status_unread");
        QAction *important = action(filters, "messagelist_status_important");
        QVERIFY(unread->isEnabled());
        QVERIFY(!unread->isChecked());

        // An action filters the list as the row's own button does.
        QSignalSpy clicked(&row, &QuickSearchLine::statusButtonsClicked);
        unread->trigger();
        QVERIFY(unread->isChecked());
        QCOMPARE(clicked.count(), 1);
        QCOMPARE(row.status().size(), 1);
        QCOMPARE(row.status().constFirst().toQInt32(), Akonadi::MessageStatus::statusUnread().toQInt32());
        important->trigger();
        QCOMPARE(row.status().size(), 2);
        unread->trigger();
        QVERIFY(!unread->isChecked());
        QCOMPARE(row.status().size(), 1);

        // The actions follow the row, such as when its filter is cleared.
        row.resetFilter();
        QVERIFY(!important->isChecked());
        row.setFilterMessageStatus({Akonadi::MessageStatus::statusSpam()});
        QVERIFY(action(filters, "messagelist_status_spam")->isChecked());

        filters.setSearchRow(nullptr);
        QVERIFY(!unread->isEnabled());
        QVERIFY(!action(filters, "messagelist_status_spam")->isChecked());
    }

    void setsAndReportsTheCheckedFilters()
    {
        QuickSearchLine row;
        row.show();
        StatusFilterActions filters(nullptr);
        filters.setSearchRow(&row);
        QSignalSpy changed(&filters, &StatusFilterActions::changed);
        filters.setCheckedNames({u"messagelist_status_important"_s, u"messagelist_status_unread"_s});
        QCOMPARE(filters.checkedNames(), (QStringList{u"messagelist_status_unread"_s, u"messagelist_status_important"_s}));
        QCOMPARE(row.status().size(), 2);
        QVERIFY(changed.count() >= 2);
        filters.setCheckedNames({u"messagelist_status_has_attachment"_s});
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_has_attachment"_s});
        QCOMPARE(row.status().size(), 1);
        filters.setCheckedNames({});
        QVERIFY(filters.checkedNames().isEmpty());
        QVERIFY(row.status().isEmpty());
        // Changes from the row are reported too.
        changed.clear();
        row.setFilterMessageStatus({Akonadi::MessageStatus::statusSpam()});
        QVERIFY(!changed.isEmpty());
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_spam"_s});
    }

    void reportsEditsButNotRebinding()
    {
        QuickSearchLine row;
        row.show();
        StatusFilterActions filters(nullptr);
        QSignalSpy edited(&filters, &StatusFilterActions::checkedChanged);
        QSignalSpy changed(&filters, &StatusFilterActions::changed);

        // Following a row, also the same one again as when a toolbar is shown, is no edit.
        filters.setSearchRow(&row);
        filters.setSearchRow(&row);
        QVERIFY(!changed.isEmpty());
        QVERIFY(edited.isEmpty());

        // Checking and clearing filters, from an action or the row, is.
        action(filters, "messagelist_status_unread")->trigger();
        QVERIFY(!edited.isEmpty());
        edited.clear();
        row.resetFilter();
        QVERIFY(!edited.isEmpty());
    }

    void inlineButtonsStayHidden()
    {
        QuickSearchLine row;
        row.show();
        auto buttons = row.findChild<QWidget *>(u"mSearchStatusButtons"_s);
        QVERIFY2(buttons, "messagelib's status buttons are not where Opus MC looks for them");
        QVERIFY(buttons->isVisible());
        StatusFilterActions::setInlineButtonsVisible(&row, false);
        QVERIFY(buttons->isHidden());
        // messagelib shows them again with its quick search; they stay hidden.
        row.changeQuicksearchVisibility(false);
        row.changeQuicksearchVisibility(true);
        QTRY_VERIFY(buttons->isHidden());
        StatusFilterActions::setInlineButtonsVisible(&row, true);
        QVERIFY(buttons->isVisible());
        // Not while messagelib hides its search field.
        row.changeQuicksearchVisibility(false);
        StatusFilterActions::setInlineButtonsVisible(&row, true);
        QVERIFY(buttons->isHidden());
    }
};

QTEST_MAIN(StatusFilterActionsTest)

#include "statusfilteractionstest.moc"
