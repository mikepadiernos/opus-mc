/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/messagelisttoolbar.h"
#include "../widgets/messagelisttoolbareditor.h"

#include <QAction>
#include <QHash>
#include <QMenu>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::MessageListToolBar;
using KMail::MessageListToolBarLayout;

class MessageListToolBarTest : public QObject
{
    Q_OBJECT

    QHash<QString, QAction *> mActions;
    int mTriggered = 0;

    MessageListToolBar::ActionLookup lookup()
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
        MessageListToolBar toolBar(MessageListToolBarLayout(), lookup());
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
        MessageListToolBar toolBar(layout, lookup());
        QVERIFY(!toolBar.isHidden());
        // 11 actions and the separator; a name without an action shows nothing.
        QCOMPARE(toolBar.actions().size(), 12);
        QVERIFY(toolBar.actions().at(1)->isSeparator());
    }

    void menuChangesTheLayoutOnly()
    {
        MessageListToolBarLayout layout;
        layout.setVisible(true);
        MessageListToolBar toolBar(layout, lookup());
        QSignalSpy changed(&toolBar, &MessageListToolBar::layoutChanged);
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
        // Showing and hiding is only in the View menu and Settings.
        QVERIFY(!menuAction(menu, u"Hide Status Filters Toolbar"_s));

        // Settings changes the layout as the menu does, reported so it is saved.
        MessageListToolBarLayout hidden = toolBar.toolBarLayout();
        hidden.setVisible(false);
        toolBar.changeLayout(hidden);
        QVERIFY(toolBar.isHidden());
        QVERIFY(!toolBar.toolBarLayout().visible());
        QVERIFY(!changed.last().at(0).value<MessageListToolBarLayout>().visible());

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
    void configureEditsTheButtonsOnly()
    {
        MessageListToolBarLayout layout;
        layout.setPlacement(MessageListToolBarLayout::Placement::Below);
        MessageListToolBar toolBar(layout, lookup());
        // Any named action can be added, as with the main window's action collection.
        auto extra = new QAction(u"Mark All as Read"_s, &toolBar);
        extra->setObjectName(u"mark_all_as_read"_s);
        mActions.insert(extra->objectName(), extra);
        toolBar.setAvailableActions([this, extra]() {
            return QList<QAction *>{mActions.value(u"messagelist_status_unread"_s), extra};
        });
        QSignalSpy changed(&toolBar, &MessageListToolBar::layoutChanged);

        // From the menu, also while the toolbar is hidden.
        QVERIFY(toolBar.isHidden());
        QMenu menu;
        toolBar.fillMenu(&menu);
        menuAction(menu, u"Configure Toolbar…"_s)->trigger();
        auto editor = toolBar.findChild<KMail::MessageListToolBarEditor *>();
        QVERIFY(editor);
        editor->reject();
        QCOMPARE(changed.count(), 0);
        QTRY_VERIFY(!toolBar.findChild<KMail::MessageListToolBarEditor *>());

        toolBar.configure();
        editor = toolBar.findChild<KMail::MessageListToolBarEditor *>();
        QVERIFY(editor);
        editor->restoreDefaultItems();
        editor->addSelected();
        editor->accept();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(toolBar.toolBarLayout().items().constFirst().actionName, u"mark_all_as_read"_s);
        QCOMPARE(toolBar.actions().constFirst(), extra);
        QCOMPARE(toolBar.toolBarLayout().placement(), MessageListToolBarLayout::Placement::Below);
        QVERIFY(toolBar.isHidden());
        mActions.remove(extra->objectName());
    }
    void searchToolBarIsShownWithItsOwnNames()
    {
        auto field = new QAction(u"Search Field"_s, this);
        field->setObjectName(MessageListToolBarLayout::searchFieldActionName());
        mActions.insert(field->objectName(), field);
        MessageListToolBar toolBar(MessageListToolBarLayout(MessageListToolBarLayout::Kind::Search), lookup());
        QCOMPARE(toolBar.objectName(), u"searchToolBar"_s);
        QCOMPARE(toolBar.windowTitle(), u"Search"_s);
        QVERIFY(!toolBar.isHidden());
        QCOMPARE(toolBar.actions(), QList<QAction *>{field});

        QMenu menu;
        toolBar.fillMenu(&menu);
        QVERIFY(!menuAction(menu, u"Hide Search Toolbar"_s));
        QVERIFY(!menuAction(menu, u"Hide Status Filters Toolbar"_s));
        // Its editor restores the search field, not the status filters.
        toolBar.configure();
        auto editor = toolBar.findChild<KMail::MessageListToolBarEditor *>();
        QVERIFY(editor);
        QCOMPARE(editor->windowTitle(), u"Configure Search Toolbar"_s);
        editor->restoreDefaultItems();
        QCOMPARE(editor->toolBarLayout().items(), MessageListToolBarLayout(MessageListToolBarLayout::Kind::Search).items());
        editor->reject();
        mActions.remove(field->objectName());
    }
};

QTEST_MAIN(MessageListToolBarTest)

#include "messagelisttoolbartest.moc"
