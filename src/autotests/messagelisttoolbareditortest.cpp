/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/messagelisttoolbareditor.h"

#include <QAction>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::MessageListToolBarEditor;
using KMail::MessageListToolBarLayout;
using Kind = MessageListToolBarLayout::ItemKind;

class MessageListToolBarEditorTest : public QObject
{
    Q_OBJECT

    QList<QAction *> mAvailable;

    QAction *action(const QString &name, const QString &text)
    {
        auto created = new QAction(text, this);
        created->setObjectName(name);
        return created;
    }

    static QStringList texts(const QListWidget *list)
    {
        QStringList result;
        for (int row = 0; row < list->count(); ++row) {
            result.append(list->item(row)->text());
        }
        return result;
    }

    /** A layout with two status filters, so the lists stay short. */
    static MessageListToolBarLayout twoFilters()
    {
        MessageListToolBarLayout layout;
        while (layout.items().size() > 2) {
            layout.removeItem(2);
        }
        return layout;
    }

private Q_SLOTS:
    void initTestCase()
    {
        mAvailable = {
            action(u"messagelist_status_unread"_s, u"&Unread"_s),
            action(u"messagelist_status_replied"_s, u"Replied"_s),
            action(u"mark_all_as_read"_s, u"Mark All as &Read"_s),
            action(u"check_mail"_s, u"Check Mail"_s),
            action(QString(), u"No name"_s),
            action(u"no_text"_s, QString()),
        };
    }

    void listsTheToolBarAndWhatCanBeAdded()
    {
        MessageListToolBarLayout layout = twoFilters();
        layout.insertItem(1, {Kind::Separator, {}});
        layout.insertItem(99, {Kind::Action, u"gone_feature_action"_s});
        MessageListToolBarEditor editor(layout, mAvailable);
        auto current = editor.findChild<QListWidget *>(u"toolBarItems"_s);
        auto available = editor.findChild<QListWidget *>(u"availableActions"_s);
        QCOMPARE(texts(current), (QStringList{u"Unread"_s, u"Separator"_s, u"Replied"_s, u"gone_feature_action (not available now)"_s}));
        // Those already on the toolbar, and those without a name or text, are not offered.
        QCOMPARE(texts(available), (QStringList{u"Mark All as Read"_s, u"Check Mail"_s}));

        editor.findChild<QLineEdit *>(u"availableFilter"_s)->setText(u"check"_s);
        QCOMPARE(texts(available), QStringList{u"Check Mail"_s});
    }

    void addsRemovesAndMoves()
    {
        MessageListToolBarLayout layout = twoFilters();
        layout.setIconSize(22);
        layout.setPlacement(MessageListToolBarLayout::Placement::Below);
        MessageListToolBarEditor editor(layout, mAvailable);
        auto current = editor.findChild<QListWidget *>(u"toolBarItems"_s);
        auto available = editor.findChild<QListWidget *>(u"availableActions"_s);
        auto up = editor.findChild<QPushButton *>(u"moveUp"_s);
        auto down = editor.findChild<QPushButton *>(u"moveDown"_s);

        // Adds before the selected item; the added action leaves the available list.
        current->setCurrentRow(1);
        available->setCurrentRow(1);
        editor.findChild<QPushButton *>(u"addAction"_s)->click();
        QCOMPARE(texts(current), (QStringList{u"Unread"_s, u"Check Mail"_s, u"Replied"_s}));
        QCOMPARE(texts(available), QStringList{u"Mark All as Read"_s});
        QCOMPARE(current->currentRow(), 1);

        editor.findChild<QPushButton *>(u"addSpacer"_s)->click();
        QCOMPARE(editor.toolBarLayout().items().at(1).kind, Kind::Spacer);

        current->setCurrentRow(0);
        QVERIFY(!up->isEnabled());
        QVERIFY(down->isEnabled());
        down->click();
        QCOMPARE(texts(current).first(), u"Spacer"_s);
        QCOMPARE(current->currentRow(), 1);
        current->setCurrentRow(current->count() - 1);
        QVERIFY(!down->isEnabled());
        up->click();
        QCOMPARE(texts(current), (QStringList{u"Spacer"_s, u"Unread"_s, u"Replied"_s, u"Check Mail"_s}));

        // Removing puts the action back on offer.
        current->setCurrentRow(1);
        editor.findChild<QPushButton *>(u"removeItem"_s)->click();
        QCOMPARE(texts(current), (QStringList{u"Spacer"_s, u"Replied"_s, u"Check Mail"_s}));
        QVERIFY(texts(available).contains(u"Unread"_s));

        // Only the buttons change.
        QCOMPARE(editor.toolBarLayout().iconSize(), 22);
        QCOMPARE(editor.toolBarLayout().placement(), MessageListToolBarLayout::Placement::Below);
    }

    void restoresTheDefaultButtons()
    {
        MessageListToolBarLayout layout = twoFilters();
        layout.insertItem(0, {Kind::Action, u"check_mail"_s});
        MessageListToolBarEditor editor(layout, mAvailable);
        editor.restoreDefaultItems();
        QCOMPARE(editor.toolBarLayout().items(), MessageListToolBarLayout().items());

        // Every item removed is a valid toolbar too.
        while (!editor.toolBarLayout().items().isEmpty()) {
            editor.findChild<QListWidget *>(u"toolBarItems"_s)->setCurrentRow(0);
            editor.removeSelected();
        }
        QVERIFY(!editor.findChild<QPushButton *>(u"removeItem"_s)->isEnabled());
        editor.addItem(Kind::Separator);
        QCOMPARE(editor.toolBarLayout().items().size(), 1);
    }
};

QTEST_MAIN(MessageListToolBarEditorTest)

#include "messagelisttoolbareditortest.moc"
