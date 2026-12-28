/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/foldercolumns.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QStandardItemModel>
#include <QTest>
#include <QTreeView>

using namespace Qt::Literals::StringLiterals;
using KMail::FolderColumns;

class FolderColumnsTest : public QObject
{
    Q_OBJECT
private:
    QStandardItemModel mModel;
    QStandardItem *mWork = nullptr;
    QStandardItem *mProjects = nullptr;
    QStandardItem *mHome = nullptr;

    static QStandardItem *folder(const QString &name, const QList<QStandardItem *> &children = {})
    {
        auto item = new QStandardItem(name);
        for (QStandardItem *child : children) {
            item->appendRow(child);
        }
        return item;
    }

    static QString names(const QListView *view)
    {
        QStringList result;
        for (int row = 0; row < view->model()->rowCount(view->rootIndex()); ++row) {
            result.append(view->model()->index(row, 0, view->rootIndex()).data().toString());
        }
        return result.join(u", "_s);
    }

private Q_SLOTS:
    void init()
    {
        mModel.clear();
        mProjects = folder(u"Projects"_s, {folder(u"Client A"_s, {folder(u"2026"_s, {folder(u"December"_s)})}), folder(u"Client B"_s)});
        mWork = folder(u"Work"_s, {folder(u"Inbox"_s), mProjects, folder(u"Sent"_s)});
        mHome = folder(u"Home"_s);
        mModel.appendRow(mWork);
        mModel.appendRow(mHome);
    }

    void opensSubfoldersInColumns()
    {
        QWidget window;
        auto layout = new QHBoxLayout(&window);
        auto tree = new QTreeView(&window);
        tree->setModel(&mModel);
        auto columns = new FolderColumns(tree, &window);
        layout->addWidget(tree);
        layout->addWidget(columns);
        window.resize(900, 400);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QModelIndex projects = mProjects->index();
        const QModelIndex clientA = mProjects->child(0)->index();
        const QModelIndex year = mProjects->child(0)->child(0)->index();
        const QModelIndex december = mProjects->child(0)->child(0)->child(0)->index();

        // Off: the folder list is a tree as before, and nothing opens.
        tree->expand(mWork->index());
        tree->expand(projects);
        tree->setCurrentIndex(projects);
        QCOMPARE(columns->levels(), 0);
        QVERIFY(columns->isHidden());

        // On: the folder list is flat below the accounts, and the subfolders open in a column.
        columns->setOn(true);
        QVERIFY(columns->isOn());
        QVERIFY(tree->isExpanded(mWork->index()));
        QVERIFY(!tree->isExpanded(projects));
        QCOMPARE(columns->levels(), 1);
        QVERIFY(columns->isVisible());
        QCOMPARE(names(columns->column(0)), u"Client A, Client B"_s);
        QCOMPARE(columns->path(), u"Work › Projects"_s);

        // An account's folders are in the folder list: no column for them.
        tree->setCurrentIndex(mWork->index());
        QCOMPARE(columns->levels(), 0);
        tree->setCurrentIndex(projects);
        QCOMPARE(columns->levels(), 1);

        // Into the first column: its first folder is chosen through the folder list, which stays flat.
        QVERIFY(columns->enter());
        QCOMPARE(QApplication::focusWidget(), columns->column(0));
        QCOMPARE(tree->currentIndex(), clientA);
        QVERIFY(!tree->isExpanded(projects));
        QCOMPARE(columns->levels(), 2);
        QCOMPARE(names(columns->column(1)), u"2026"_s);

        // Deeper, to any depth; a folder without subfolders leads to the messages.
        QVERIFY(columns->step(columns->column(0), true));
        QCOMPARE(tree->currentIndex(), year);
        QVERIFY(columns->step(columns->column(1), true));
        QCOMPARE(columns->levels(), 3);
        QCOMPARE(tree->currentIndex(), december);
        QCOMPARE(columns->path(), u"Work › Projects › Client A › 2026 › December"_s);
        QVERIFY(!columns->step(columns->column(2), true));

        // Back one column: its folder is chosen again, and the column after it stays.
        QVERIFY(columns->step(columns->column(2), false));
        QCOMPARE(QApplication::focusWidget(), columns->column(1));
        QCOMPARE(tree->currentIndex(), year);
        QCOMPARE(columns->levels(), 3);
        QCOMPARE(columns->column(2)->currentIndex(), december);

        // Coming back from the messages lands on the chosen folder's column.
        tree->setFocus();
        columns->focusChosen();
        QCOMPARE(QApplication::focusWidget(), columns->column(1));

        // Another branch higher up replaces the columns after it.
        columns->column(0)->setCurrentIndex(mProjects->child(1)->index());
        QCOMPARE(columns->levels(), 1);
        QCOMPARE(columns->path(), u"Work › Projects › Client B"_s);

        // Before the first column, the folder list takes over on the folder the columns start from.
        QVERIFY(!columns->step(columns->column(0), false));
        QCOMPARE(tree->currentIndex(), projects);

        // A folder chosen another way, such as Go to Folder, opens the columns along its path.
        tree->setCurrentIndex(december);
        QCOMPARE(columns->levels(), 3);
        QCOMPARE(columns->column(0)->currentIndex(), clientA);
        QCOMPARE(columns->column(1)->currentIndex(), year);
        QCOMPARE(columns->column(2)->currentIndex(), december);
        QCOMPARE(columns->path(), u"Work › Projects › Client A › 2026 › December"_s);

        // The folder list stays flat when something opens a folder in it.
        tree->expand(projects);
        QTRY_VERIFY(!tree->isExpanded(projects));

        // A folder that goes away closes its columns.
        mProjects->removeRow(0);
        QCOMPARE(columns->levels(), 1);

        // Subfolders made later open their column.
        const QModelIndex sent = mWork->child(2)->index();
        tree->setCurrentIndex(sent);
        QCOMPARE(columns->levels(), 0);
        mWork->child(2)->appendRow(folder(u"Archive"_s));
        QCOMPARE(columns->levels(), 1);
        QCOMPARE(names(columns->column(0)), u"Archive"_s);

        // A top entry without folders: nothing to show.
        tree->setCurrentIndex(mHome->index());
        QCOMPARE(columns->levels(), 0);
        QVERIFY(columns->isHidden());
        QVERIFY(!columns->enter());

        // Off: the folders closed for the columns open again.
        columns->setOn(false);
        QCOMPARE(columns->levels(), 0);
        QVERIFY(columns->isHidden());
        QVERIFY(tree->isExpanded(projects));
        QVERIFY(tree->isExpanded(mWork->index()));
    }
};

QTEST_MAIN(FolderColumnsTest)
#include "foldercolumnstest.moc"
