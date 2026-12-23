/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/statusfilterstoolbar.h"

#include <QAction>
#include <QHash>
#include <QMenu>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::MessageListToolBarLayout;
using KMail::StatusFiltersToolBar;

class StatusFiltersToolBarTest : public QObject
{
    Q_OBJECT

    QHash<QString, QAction *> mActions;
    int mTriggered = 0;

    StatusFiltersToolBar::ActionLookup lookup()
    {
        return [this](const QString &name) {
            return mActions.value(name);
        };
    }

    static QAction *menuAction(QMenu &menu, const QString &text)
    {
        const QList<QAction *> actions = menu.findChildren<QAction *>();
        for (QAction *action : actions) {
            if (action->text() == text) {
                return action;
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    void initTestCase()
    {
        const QList<QString> names = MessageListToolBarLayout::defaultActionNames();
        for (const QString &name : names) {
            auto action = new QAction(name, this);
            action->setCheckable(true);
            connect(action, &QAction::triggered, this, [this]() {
                ++mTriggered;
            });
            mActions.insert(name, action);
        }
    }

    void offByDefault()
    {
        StatusFiltersToolBar toolBar(MessageListToolBarLayout(), lookup());
        QVERIFY(toolBar.isHidden());
        QCOMPARE(toolBar.actions().size(), 11);
        QCOMPARE(toolBar.actions().constFirst(), mActions.value(u"messagelist_status_unread"_s));
        QCOMPARE(toolBar.iconSize(), QSize(16, 16));
        QCOMPARE(toolBar.toolButtonStyle(), Qt::ToolButtonIconOnly);
    }

    void buildsItsItems()
    {
        MessageListToolBarLayout layout;
        layout.setVisible(true);
        layout.insertItem(1, {MessageListToolBarLayout::ItemKind::Separator, {}});
        layout.insertItem(99, {MessageListToolBarLayout::ItemKind::Action, u"not_an_action"_s});
        StatusFiltersToolBar toolBar(layout, lookup());
        QVERIFY(!toolBar.isHidden());
        // 11 actions and the separator; a name without an action shows nothing.
        QCOMPARE(toolBar.actions().size(), 12);
        QVERIFY(toolBar.actions().at(1)->isSeparator());
    }

    void menuChangesTheLayoutOnly()
    {
        MessageListToolBarLayout layout;
        layout.setVisible(true);
        StatusFiltersToolBar toolBar(layout, lookup());
        QSignalSpy changed(&toolBar, &StatusFiltersToolBar::layoutChanged);
        const int triggered = mTriggered;
        mActions.value(u"messagelist_status_unread"_s)->setChecked(true);

        QMenu menu;
        toolBar.fillMenu(&menu);
        menuAction(menu, u"Below the Message List"_s)->trigger();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(changed.last().at(0).value<MessageListToolBarLayout>().placement(), MessageListToolBarLayout::Placement::Below);
        menuAction(menu, u"22 px"_s)->trigger();
        QCOMPARE(toolBar.iconSize(), QSize(22, 22));
        menuAction(menu, u"Show Labels"_s)->trigger();
        QCOMPARE(toolBar.toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
        menuAction(menu, u"Hide Status Filters Toolbar"_s)->trigger();
        QVERIFY(toolBar.isHidden());
        QVERIFY(!toolBar.toolBarLayout().visible());

        // Restore Default brings back its buttons and place, shown.
        QMenu again;
        toolBar.fillMenu(&again);
        menuAction(again, u"Restore Default"_s)->trigger();
        QVERIFY(!toolBar.isHidden());
        QCOMPARE(toolBar.toolBarLayout().placement(), MessageListToolBarLayout::Placement::Above);
        QCOMPARE(toolBar.iconSize(), QSize(16, 16));
        QCOMPARE(changed.count(), 5);

        // None of this pressed a filter or changed one.
        QCOMPARE(mTriggered, triggered);
        QVERIFY(mActions.value(u"messagelist_status_unread"_s)->isChecked());
    }
};

QTEST_MAIN(StatusFiltersToolBarTest)

#include "statusfilterstoolbartest.moc"
