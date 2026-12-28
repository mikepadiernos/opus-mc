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

        // Off: nothing opens.
        tree->setCurrentIndex(mWork->index());
        QCOMPARE(columns->levels(), 0);
        QVERIFY(columns->isHidden());
        columns->setOn(true);
        QVERIFY(columns->isOn());
        QCOMPARE(columns->levels(), 1);
        QVERIFY(columns->isVisible());
        QCOMPARE(names(columns->column(0)), u"Inbox, Projects, Sent"_s);
        QCOMPARE(columns->path(), u"Work"_s);

        // Into the first column: its first folder is chosen, through the folder list.
        QVERIFY(columns->enter());
        QCOMPARE(QApplication::focusWidget(), columns->column(0));
        QCOMPARE(tree->currentIndex().data().toString(), u"Inbox"_s);
        QCOMPARE(columns->levels(), 1);
        columns->column(0)->setCurrentIndex(mProjects->index());
        QCOMPARE(tree->currentIndex(), mProjects->index());
        QCOMPARE(columns->levels(), 2);
        QCOMPARE(names(columns->column(1)), u"Client A, Client B"_s);
        QCOMPARE(columns->path(), u"Work › Projects"_s);

        // Deeper, to any depth.
        QVERIFY(columns->step(columns->column(0), true));
        QCOMPARE(QApplication::focusWidget(), columns->column(1));
        QCOMPARE(tree->currentIndex().data().toString(), u"Client A"_s);
        QVERIFY(columns->step(columns->column(1), true));
        QVERIFY(columns->step(columns->column(2), true));
        QCOMPARE(columns->levels(), 4);
        QCOMPARE(tree->currentIndex().data().toString(), u"December"_s);
        QCOMPARE(columns->path(), u"Work › Projects › Client A › 2026 › December"_s);
        // A folder without subfolders: the messages come next.
        QVERIFY(!columns->step(columns->column(3), true));

        // Back one column: its folder is chosen again, and its column after it stays.
        QVERIFY(columns->step(columns->column(3), false));
        QCOMPARE(QApplication::focusWidget(), columns->column(2));
        QCOMPARE(tree->currentIndex().data().toString(), u"2026"_s);
        QCOMPARE(columns->levels(), 4);
        QCOMPARE(columns->column(3)->currentIndex().data().toString(), u"December"_s);

        // Coming back from the messages lands on the chosen folder's column.
        tree->setFocus();
        columns->focusChosen();
        QCOMPARE(QApplication::focusWidget(), columns->column(2));
        QCOMPARE(tree->currentIndex().data().toString(), u"2026"_s);

        // Another branch higher up replaces the columns after it.
        columns->column(1)->setCurrentIndex(mProjects->child(1)->index());
        QCOMPARE(columns->levels(), 2);
        QCOMPARE(columns->path(), u"Work › Projects › Client B"_s);

        // Before the first column, the folder list takes over on the folder the columns start from.
        QVERIFY(!columns->step(columns->column(0), false));
        QCOMPARE(tree->currentIndex(), mWork->index());
        QCOMPARE(columns->levels(), 2);

        // Choosing in the folder list itself starts again.
        tree->setCurrentIndex(mHome->index());
        QCOMPARE(columns->levels(), 0);
        QVERIFY(columns->isHidden());
        QVERIFY(!columns->enter());
        tree->setCurrentIndex(mWork->index());
        QCOMPARE(columns->levels(), 1);
        QVERIFY(columns->column(0)->currentIndex() == QModelIndex() || columns->column(0)->currentIndex().isValid());

        // A folder that goes away closes its columns.
        columns->column(0)->setCurrentIndex(mProjects->index());
        QVERIFY(columns->step(columns->column(0), true));
        QCOMPARE(columns->levels(), 3);
        mWork->removeRow(mProjects->row());
        QCOMPARE(columns->levels(), 1);

        // Subfolders made later open their column.
        tree->setCurrentIndex(mHome->index());
        QCOMPARE(columns->levels(), 0);
        mHome->appendRow(folder(u"Family"_s));
        QCOMPARE(columns->levels(), 1);
        QCOMPARE(names(columns->column(0)), u"Family"_s);

        columns->setOn(false);
        QCOMPARE(columns->levels(), 0);
        QVERIFY(columns->isHidden());
    }
};

QTEST_MAIN(FolderColumnsTest)
#include "foldercolumnstest.moc"
