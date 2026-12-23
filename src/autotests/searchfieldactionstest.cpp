/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/searchfieldactions.h"

#include <MessageList/QuickSearchLine>

#include <QAction>
#include <QLineEdit>
#include <QMenu>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::SearchFieldActions;
using MessageList::Core::QuickSearchLine;

class SearchFieldActionsTest : public QObject
{
    Q_OBJECT

    /** Returns the field's own lock and saved-filters buttons: the one with a menu, and the one just before it. */
    static QList<QAction *> fieldButtons(const QuickSearchLine &row)
    {
        const QList<QAction *> actions = row.findChild<QLineEdit *>(u"quicksearch"_s)->actions();
        for (qsizetype i = 1; i < actions.size(); ++i) {
            if (actions.at(i)->menu()) {
                return {actions.at(i - 1), actions.at(i)};
            }
        }
        return {};
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void disabledWithoutASearchRow()
    {
        SearchFieldActions actions(nullptr);
        QCOMPARE(actions.lockSearch()->objectName(), u"messagelist_lock_search"_s);
        QCOMPARE(actions.savedFilters()->objectName(), u"messagelist_saved_filters"_s);
        QVERIFY(actions.lockSearch()->isCheckable());
        QVERIFY(!actions.lockSearch()->isEnabled());
        QVERIFY(!actions.savedFilters()->isEnabled());
    }

    void lockFollowsTheFieldBothWays()
    {
        QuickSearchLine row;
        row.show();
        SearchFieldActions actions(nullptr);
        actions.setSearchRow(&row);
        // messagelib's lock and saved-filters buttons are found.
        QCOMPARE(fieldButtons(row).size(), 2);
        QAction *lock = actions.lockSearch();
        QVERIFY(lock->isEnabled());
        QVERIFY(actions.savedFilters()->isEnabled());
        QVERIFY(!lock->isChecked());

        lock->trigger();
        QVERIFY(lock->isChecked());
        // Resetting the row unlocks it, and the action follows.
        row.resetFilter();
        QVERIFY(!lock->isChecked());
        // messagelib's own shortcut locks it again, once a folder enables the field.
        auto field = row.findChild<QLineEdit *>(u"quicksearch"_s);
        field->setEnabled(true);
        QTest::keyClick(field, Qt::Key_Q, Qt::ShiftModifier | Qt::AltModifier);
        QVERIFY(lock->isChecked());
        lock->trigger();
        QVERIFY(!lock->isChecked());
        row.resetFilter();
        QVERIFY(!lock->isChecked());
    }

    void savedFiltersShowTheFieldsMenu()
    {
        QuickSearchLine row;
        SearchFieldActions actions(nullptr);
        actions.setSearchRow(&row);
        QMenu *menu = actions.savedFilters()->menu();
        QVERIFY(menu);
        Q_EMIT menu->aboutToShow();
        // With no saved filters: Save Filter, a separator, and Configure, the field's own actions.
        QList<QAction *> entries;
        const QList<QAction *> all = menu->actions();
        for (QAction *entry : all) {
            if (!entry->isSeparator()) {
                entries.append(entry);
            }
        }
        QCOMPARE(entries.size(), 2);
        QMenu *fieldMenu = nullptr;
        for (QAction *button : fieldButtons(row)) {
            if (button->menu()) {
                fieldMenu = button->menu();
            }
        }
        QVERIFY(fieldMenu);
        QVERIFY(fieldMenu->actions().contains(entries.constFirst()));
        // Opening it again does not add entries twice.
        Q_EMIT menu->aboutToShow();
        QCOMPARE(menu->actions().size(), all.size());
    }

    void hidesAndFollowsAnotherRow()
    {
        QuickSearchLine first;
        QuickSearchLine second;
        SearchFieldActions actions(nullptr);
        const QList<QAction *> buttons = fieldButtons(first);
        QCOMPARE(buttons.size(), 2);
        auto field = first.findChild<QLineEdit *>(u"quicksearch"_s);
        field->setEnabled(true);
        SearchFieldActions::setInlineButtonsVisible(&first, false);
        QVERIFY(!field->actions().contains(buttons.at(0)));
        QVERIFY(!field->actions().contains(buttons.at(1)));
        // Out of the field, they still work: from the actions and from messagelib's shortcut.
        actions.setSearchRow(&first);
        QVERIFY(actions.lockSearch()->isEnabled());
        QVERIFY(actions.savedFilters()->isEnabled());
        actions.lockSearch()->trigger();
        QVERIFY(actions.lockSearch()->isChecked());
        QTest::keyClick(field, Qt::Key_Q, Qt::ShiftModifier | Qt::AltModifier);
        QVERIFY(!actions.lockSearch()->isChecked());
        actions.lockSearch()->trigger();
        QVERIFY(actions.lockSearch()->isChecked());
        // Hiding twice changes nothing; showing puts both back.
        SearchFieldActions::setInlineButtonsVisible(&first, false);
        SearchFieldActions::setInlineButtonsVisible(&first, true);
        QVERIFY(field->actions().contains(buttons.at(0)));
        QVERIFY(field->actions().contains(buttons.at(1)));
        SearchFieldActions::setInlineButtonsVisible(&first, true);
        QCOMPARE(fieldButtons(first), buttons);
        // Each row has its own lock.
        actions.setSearchRow(&second);
        QVERIFY(!actions.lockSearch()->isChecked());
        actions.setSearchRow(nullptr);
        QVERIFY(!actions.lockSearch()->isEnabled());
    }
};

QTEST_MAIN(SearchFieldActionsTest)

#include "searchfieldactionstest.moc"
