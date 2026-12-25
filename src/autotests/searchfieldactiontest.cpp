/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/searchfieldaction.h"

#include <QLineEdit>
#include <QListView>
#include <QPointer>
#include <QTest>
#include <QToolBar>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;
using KMail::SearchFieldAction;

class SearchFieldActionTest : public QObject
{
    Q_OBJECT

    /** A tab laid out as messagelib's: the search row, then the list. */
    struct Tab {
        QWidget *widget;
        QWidget *row;
    };

    static Tab addTab(QWidget *parent)
    {
        auto widget = new QWidget(parent);
        auto layout = new QVBoxLayout(widget);
        auto row = new QWidget(widget);
        row->setObjectName(u"quicksearchline"_s);
        auto rowLayout = new QVBoxLayout(row);
        rowLayout->addWidget(new QLineEdit(row));
        layout->addWidget(row);
        layout->addWidget(new QListView(widget), 1);
        parent->layout()->addWidget(widget);
        return {widget, row};
    }

    static bool atHome(const Tab &tab)
    {
        return tab.row->parentWidget() == tab.widget && qobject_cast<QVBoxLayout *>(tab.widget->layout())->indexOf(tab.row) == 0;
    }

private Q_SLOTS:
    void followsTheToolBar()
    {
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        auto toolBar = new QToolBar(&window);
        layout->addWidget(toolBar);
        const Tab tab = addTab(&window);
        SearchFieldAction action;
        QCOMPARE(action.objectName(), u"messagelist_search_field"_s);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        // No toolbar holds it: it stays in its tab.
        action.setSearchRow(tab.row);
        QVERIFY(atHome(tab));
        QVERIFY(tab.row->isVisible());
        QCOMPARE(SearchFieldAction::searchRowOf(tab.widget), tab.row);

        toolBar->addAction(&action);
        QTRY_COMPARE(tab.row->parentWidget()->objectName(), u"searchFieldHost"_s);
        QVERIFY(tab.row->isVisible());
        // Still found from its tab while in the toolbar.
        QCOMPARE(SearchFieldAction::searchRowOf(tab.widget), tab.row);

        // Hiding the toolbar hides the field, back in its tab.
        toolBar->hide();
        QTRY_VERIFY(atHome(tab));
        QVERIFY(!tab.row->isVisible());
        toolBar->show();
        QTRY_COMPARE(tab.row->parentWidget()->objectName(), u"searchFieldHost"_s);
        QVERIFY(tab.row->isVisible());

        // Taken off the toolbar, it shows in its tab again.
        toolBar->removeAction(&action);
        QTRY_VERIFY(atHome(tab));
        QVERIFY(tab.row->isVisible());
    }

    void hidesAtHomeWhenAsked()
    {
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        auto toolBar = new QToolBar(&window);
        layout->addWidget(toolBar);
        const Tab tab = addTab(&window);
        SearchFieldAction action;
        QVERIFY(action.isShownAtHome());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        // No toolbar holds it: Show Search Toolbar still hides and shows it in its tab.
        action.setSearchRow(tab.row);
        QVERIFY(tab.row->isVisible());
        action.setShownAtHome(false);
        QTRY_VERIFY(!tab.row->isVisible());
        QVERIFY(atHome(tab));
        action.setShownAtHome(true);
        QTRY_VERIFY(tab.row->isVisible());

        // A visible toolbar holding it shows it regardless.
        action.setShownAtHome(false);
        toolBar->addAction(&action);
        QTRY_COMPARE(tab.row->parentWidget()->objectName(), u"searchFieldHost"_s);
        QVERIFY(tab.row->isVisible());

        // Taken off the toolbar, it stays hidden in its tab.
        toolBar->removeAction(&action);
        QTRY_VERIFY(atHome(tab));
        QVERIFY(!tab.row->isVisible());
    }

    void switchesRowsWithTheTab()
    {
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        auto toolBar = new QToolBar(&window);
        layout->addWidget(toolBar);
        const Tab first = addTab(&window);
        const Tab second = addTab(&window);
        SearchFieldAction action;
        toolBar->addAction(&action);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        action.setSearchRow(first.row);
        QTRY_COMPARE(first.row->parentWidget()->objectName(), u"searchFieldHost"_s);
        action.setSearchRow(second.row);
        QTRY_COMPARE(second.row->parentWidget()->objectName(), u"searchFieldHost"_s);
        // The other tab has its own row back, where messagelib put it.
        QVERIFY(atHome(first));
        QCOMPARE(action.searchRow(), second.row);
    }

    void survivesTabsAndToolBarsGoing()
    {
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        auto toolBar = new QToolBar(&window);
        layout->addWidget(toolBar);
        Tab tab = addTab(&window);
        SearchFieldAction action;
        toolBar->addAction(&action);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        action.setSearchRow(tab.row);
        QTRY_COMPARE(tab.row->parentWidget()->objectName(), u"searchFieldHost"_s);

        // The toolbar goes first: the row returns to its tab and is not deleted with it.
        delete toolBar;
        QVERIFY(atHome(tab));
        QVERIFY(tab.row->isVisibleTo(&window));

        // The tab goes while its row is in a toolbar: the row goes too.
        auto again = new QToolBar(&window);
        layout->insertWidget(0, again);
        again->addAction(&action);
        QTRY_COMPARE(tab.row->parentWidget()->objectName(), u"searchFieldHost"_s);
        QPointer<QWidget> row = tab.row;
        delete tab.widget;
        QTRY_VERIFY(row.isNull());
        QVERIFY(!action.searchRow());
        delete again;
    }
};

QTEST_MAIN(SearchFieldActionTest)

#include "searchfieldactiontest.moc"
