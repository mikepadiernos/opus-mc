/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Folder columns as Mail has them: an Akonadi folder view under the folder
// accordion, the columns beside the messages, and the navigator's steps (#546).

#include "../widgets/columnnavigator.h"
#include "../widgets/folderaccordion.h"
#include "../widgets/foldercolumns.h"

#include <Akonadi/Collection>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/EntityTreeView>
#include <KConfig>
#include <KConfigGroup>
#include <QApplication>
#include <QHBoxLayout>
#include <QListView>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStringListModel>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;
using KMail::ColumnNavigator;
using KMail::FolderColumns;

namespace
{
class CollectionItem final : public QStandardItem
{
public:
    CollectionItem(const QString &name, qint64 id, const QString &resource)
        : QStandardItem(name)
    {
        mCollection = Akonadi::Collection(id);
        mCollection.setResource(resource);
        mCollection.setParentCollection(Akonadi::Collection::root());
        mCollection.setContentMimeTypes({u"message/rfc822"_s});
    }

    QVariant data(int role) const override
    {
        if (role == Akonadi::EntityTreeModel::CollectionRole) {
            return QVariant::fromValue(mCollection);
        }
        if (role == Akonadi::EntityTreeModel::CollectionIdRole) {
            return mCollection.id();
        }
        return QStandardItem::data(role);
    }

private:
    Akonadi::Collection mCollection;
};

CollectionItem *folder(const QString &name, qint64 id, const QList<QStandardItem *> &children = {})
{
    auto item = new CollectionItem(name, id, u"akonadi_imap_resource_1"_s);
    for (QStandardItem *child : children) {
        item->appendRow(child);
    }
    return item;
}

QModelIndex find(const QAbstractItemModel *model, const QString &name, const QModelIndex &parent = {})
{
    for (int row = 0; row < model->rowCount(parent); ++row) {
        const QModelIndex index = model->index(row, 0, parent);
        if (index.data().toString() == name) {
            return index;
        }
        if (const QModelIndex found = find(model, name, index); found.isValid()) {
            return found;
        }
    }
    return {};
}
}

class FolderColumnsNavigationTest : public QObject
{
    Q_OBJECT
private:
    static void press(Qt::Key key)
    {
        QTest::keyClick(QApplication::focusWidget(), key);
    }

private Q_SLOTS:
    void rightAndLeftGoThroughTheColumns()
    {
        QStandardItemModel source;
        source.appendRow(folder(u"ada@example.org"_s,
                                4,
                                {folder(u"Inbox"_s, 41),
                                 folder(u"Projects"_s, 42, {folder(u"Client A"_s, 421, {folder(u"2026"_s, 4211)}), folder(u"Client B"_s, 422)}),
                                 folder(u"Sent"_s, 43)}));

        QWidget window;
        auto row = new QHBoxLayout(&window);
        // The folder pane, as MailCommon's folder widget holds its view.
        auto folderPane = new QWidget(&window);
        auto folderLayout = new QVBoxLayout(folderPane);
        auto view = new Akonadi::EntityTreeView(folderPane);
        folderLayout->addWidget(view);
        view->setModel(&source);
        QTemporaryDir directory;
        KConfig config(directory.filePath(u"settings"_s), KConfig::SimpleConfig);
        KMail::FolderAccordion accordion(view, KConfigGroup(&config, u"FolderAccordion"_s));
        accordion.refresh();
        // The message column, with the folder columns beside the list.
        auto messageColumn = new QWidget(&window);
        auto messageLayout = new QHBoxLayout(messageColumn);
        auto columns = new FolderColumns(view, messageColumn);
        QStringListModel messages({u"Hello"_s});
        auto messageList = new QListView(messageColumn);
        messageList->setModel(&messages);
        messageLayout->addWidget(columns);
        messageLayout->addWidget(messageList, 1);
        row->addWidget(folderPane);
        row->addWidget(messageColumn, 1);

        ColumnNavigator navigator;
        navigator.setColumns({{folderPane,
                               [view]() {
                                   view->setFocus();
                               },
                               {},
                               {},
                               {},
                               [view, columns](QWidget *target, bool forward) {
                                   return forward && target == view && columns->enter();
                               }},
                              {columns,
                               [columns]() {
                                   columns->focusChosen();
                               },
                               {},
                               {},
                               {},
                               [columns](QWidget *target, bool forward) {
                                   return columns->step(target, forward);
                               }},
                              {messageColumn, [messageList]() {
                                   messageList->setFocus();
                               }}});
        window.resize(1000, 500);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        QSignalSpy folderChanged(view, qOverload<const Akonadi::Collection &>(&Akonadi::EntityTreeView::currentChanged));
        columns->setOn(true);
        const QAbstractItemModel *model = view->model();
        // The accordion lays its rows out again later, so only persistent indexes stay right.
        const QPersistentModelIndex projects = find(model, u"Projects"_s);
        QVERIFY(projects.isValid());
        // Akonadi's view disables itself without a running Akonadi; Mail's folder list is enabled.
        view->setEnabled(true);
        view->setFocus();
        view->setCurrentIndex(projects);
        QCOMPARE(folderChanged.constLast().at(0).value<Akonadi::Collection>().id(), 42);
        QCOMPARE(columns->levels(), 1);
        QVERIFY(columns->isVisible());
        QTRY_VERIFY(!view->isExpanded(projects));

        // Right moves into the subfolders instead of opening them in the folder list.
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), columns->column(0));
        QVERIFY(!view->isExpanded(projects));
        QCOMPARE(folderChanged.constLast().at(0).value<Akonadi::Collection>().id(), 421);
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), columns->column(1));
        QCOMPARE(folderChanged.constLast().at(0).value<Akonadi::Collection>().id(), 4211);
        // No subfolders: the messages.
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), messageList);
        // Left comes back the same way, choosing each folder again.
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), columns->column(1));
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), columns->column(0));
        QCOMPARE(folderChanged.constLast().at(0).value<Akonadi::Collection>().id(), 421);
        press(Qt::Key_Down);
        QCOMPARE(folderChanged.constLast().at(0).value<Akonadi::Collection>().id(), 422);
        QCOMPARE(columns->levels(), 1);
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), view);
        QCOMPARE(QPersistentModelIndex(view->currentIndex()), projects);
        QCOMPARE(folderChanged.constLast().at(0).value<Akonadi::Collection>().id(), 42);
        QVERIFY(!view->isExpanded(projects));

        // Off: Right opens the folder in the folder list again, as before.
        columns->setOn(false);
        press(Qt::Key_Right);
        QVERIFY(view->isExpanded(projects));
        QCOMPARE(QApplication::focusWidget(), view);
    }

    // One column at a time (#562): the folder columns sit inside the message column, which shows with them.
    void oneColumnAtATimeShowsTheOuterColumn()
    {
        QStandardItemModel source;
        source.appendRow(folder(u"ada@example.org"_s, 4, {folder(u"Inbox"_s, 41), folder(u"Projects"_s, 42, {folder(u"Client A"_s, 421)})}));
        QWidget window;
        auto row = new QHBoxLayout(&window);
        auto folderPane = new QWidget(&window);
        auto folderLayout = new QVBoxLayout(folderPane);
        auto view = new Akonadi::EntityTreeView(folderPane);
        folderLayout->addWidget(view);
        view->setModel(&source);
        QTemporaryDir directory;
        KConfig config(directory.filePath(u"settings"_s), KConfig::SimpleConfig);
        KMail::FolderAccordion accordion(view, KConfigGroup(&config, u"FolderAccordion"_s));
        accordion.refresh();
        auto messageColumn = new QWidget(&window);
        auto messageLayout = new QHBoxLayout(messageColumn);
        auto columns = new FolderColumns(view, messageColumn);
        QStringListModel messages({u"Hello"_s});
        auto messageList = new QListView(messageColumn);
        messageList->setModel(&messages);
        messageLayout->addWidget(columns);
        messageLayout->addWidget(messageList, 1);
        row->addWidget(folderPane);
        row->addWidget(messageColumn, 1);

        ColumnNavigator navigator;
        navigator.setColumns({{folderPane,
                               [view]() {
                                   view->setFocus();
                               },
                               {},
                               {},
                               {},
                               [view, columns](QWidget *target, bool forward) {
                                   return forward && target == view && columns->enter();
                               }},
                              {columns,
                               [columns]() {
                                   columns->focusChosen();
                               },
                               {},
                               {},
                               {},
                               [columns](QWidget *target, bool forward) {
                                   return columns->step(target, forward);
                               }},
                              {messageColumn, [messageList]() {
                                   messageList->setFocus();
                               }}});
        navigator.setTitles({u"Folders"_s, QString(), u"Messages"_s});
        QWidget *bar = navigator.pathBar(&window);
        row->insertWidget(0, bar);
        window.resize(1000, 500);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        columns->setOn(true);
        const QPersistentModelIndex projects = find(view->model(), u"Projects"_s);
        view->setEnabled(true);
        view->setFocus();
        view->setCurrentIndex(projects);
        ColumnNavigator::setOneAtATime(true);
        QCOMPARE(navigator.shownColumn(), 0);
        QVERIFY(folderPane->isVisible());
        QVERIFY(!messageColumn->isVisible());
        // The folder columns are listed with the messages, not on their own.
        QVERIFY(bar->findChild<QToolButton *>(u"columnPath_0"_s));
        QVERIFY(!bar->findChild<QToolButton *>(u"columnPath_1"_s));
        QVERIFY(bar->findChild<QToolButton *>(u"columnPath_2"_s));

        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), columns->column(0));
        QCOMPARE(navigator.shownColumn(), 2);
        QVERIFY(messageColumn->isVisible());
        QVERIFY(!folderPane->isVisible());
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), messageList);
        QVERIFY(!folderPane->isVisible());
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), columns->column(0));
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), view);
        QVERIFY(folderPane->isVisible());
        QVERIFY(!messageColumn->isVisible());
        QCOMPARE(QPersistentModelIndex(view->currentIndex()), projects);

        ColumnNavigator::setOneAtATime(false);
        QVERIFY(folderPane->isVisible());
        QVERIFY(messageColumn->isVisible());
        QVERIFY(!bar->isVisible());
    }
};

QTEST_MAIN(FolderColumnsNavigationTest)
#include "foldercolumnsnavigationtest.moc"
