/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/searchfieldactions.h"
#include "../widgets/searchfieldaction.h"

#include <MessageList/QuickSearchLine>

#include <QAction>
#include <QLineEdit>
#include <QMenu>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QToolBar>
#include <QVBoxLayout>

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

    void reportsLockChangesFromEveryWay()
    {
        QuickSearchLine row;
        row.show();
        SearchFieldActions actions(nullptr);
        QSignalSpy lockChanged(&actions, &SearchFieldActions::lockSearchChanged);
        // Following a row is no change.
        actions.setSearchRow(&row);
        actions.setSearchRow(&row);
        QVERIFY(lockChanged.isEmpty());

        // Lock Search.
        actions.lockSearch()->trigger();
        QCOMPARE(lockChanged.count(), 1);
        QCOMPARE(lockChanged.last().first().toBool(), true);
        // The field's own shortcut, which Lock Search only mirrors.
        auto field = row.findChild<QLineEdit *>(u"quicksearch"_s);
        field->setEnabled(true);
        QTest::keyClick(field, Qt::Key_Q, Qt::ShiftModifier | Qt::AltModifier);
        QCOMPARE(lockChanged.count(), 2);
        QCOMPARE(lockChanged.last().first().toBool(), false);
        // The field's own button.
        fieldButtons(row).constFirst()->trigger();
        QCOMPARE(lockChanged.count(), 3);
        QCOMPARE(lockChanged.last().first().toBool(), true);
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
    void workFromTheSearchToolBar()
    {
        // messagelib's real row, moved from its tab into a toolbar, keeps working.
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        auto toolBar = new QToolBar(&window);
        layout->addWidget(toolBar);
        auto tab = new QWidget(&window);
        auto tabLayout = new QVBoxLayout(tab);
        auto row = new QuickSearchLine(tab);
        tabLayout->addWidget(row);
        layout->addWidget(tab);
        KMail::SearchFieldAction field;
        toolBar->addAction(&field);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        field.setSearchRow(row);
        QTRY_COMPARE(row->parentWidget()->objectName(), u"searchFieldHost"_s);
        SearchFieldActions actions(nullptr);
        actions.setSearchRow(row);
        actions.lockSearch()->trigger();
        QVERIFY(actions.lockSearch()->isChecked());
        auto edit = row->findChild<QLineEdit *>(u"quicksearch"_s);
        edit->setEnabled(true);
        QSignalSpy edited(row, &QuickSearchLine::searchEditTextEdited);
        QTest::keyClicks(edit, u"invoice"_s);
        QVERIFY(!edited.isEmpty());
        QCOMPARE(edited.constLast().at(0).toString(), u"invoice"_s);
        Q_EMIT actions.savedFilters()->menu()->aboutToShow();
        QVERIFY(!actions.savedFilters()->menu()->actions().isEmpty());
        toolBar->hide();
        QTRY_COMPARE(row->parentWidget(), tab);
    }
    void categoryButtonsLeaveNoGaps()
    {
        // The wrapping category buttons need less height the wider the column is.
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        layout->setContentsMargins({});
        layout->setSpacing(0);
        auto toolBar = new QToolBar(&window);
        layout->addWidget(toolBar);
        auto tab = new QWidget(&window);
        auto tabLayout = new QVBoxLayout(tab);
        auto row = new QuickSearchLine(tab);
        // As StatusFilterActions does, which lets the row get much narrower than the column.
        auto statusButtons = row->findChild<QWidget *>(u"mSearchStatusButtons"_s);
        QVERIFY(statusButtons);
        statusButtons->hide();
        tabLayout->addWidget(row);
        layout->addWidget(tab, 1);
        KMail::SearchFieldAction field;
        toolBar->addAction(&field);
        window.resize(450, 900);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        field.setSearchRow(row);
        QTRY_COMPARE(row->parentWidget()->objectName(), u"searchFieldHost"_s);
        QTRY_VERIFY(row->width() > 400);
        const int closedHeight = toolBar->height();

        QWidget *buttons = nullptr;
        const QList<QWidget *> children = row->findChildren<QWidget *>(Qt::FindDirectChildrenOnly);
        for (QWidget *child : children) {
            if (child->inherits("MessageList::Core::SearchLineCommandWidget")) {
                buttons = child;
            }
        }
        QVERIFY(buttons);
        buttons->show();
        const auto fits = [row]() {
            return row->height() == row->heightForWidth(row->width());
        };
        QTRY_VERIFY(toolBar->height() > closedHeight);
        QTRY_VERIFY2(fits(), qPrintable(u"%1 px high, needs %2"_s.arg(row->height()).arg(row->heightForWidth(row->width()))));
        const int mediumHeight = row->height();

        window.resize(900, 900);
        QTRY_VERIFY(row->width() > 800);
        QTRY_VERIFY(fits());
        QVERIFY(row->height() < mediumHeight);

        window.resize(450, 900);
        QTRY_COMPARE(row->height(), mediumHeight);
        QVERIFY(fits());

        buttons->hide();
        QTRY_COMPARE(toolBar->height(), closedHeight);
    }
};

QTEST_MAIN(SearchFieldActionsTest)

#include "searchfieldactionstest.moc"
