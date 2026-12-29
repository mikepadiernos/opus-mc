/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/columnnavigator.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListView>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStringListModel>
#include <QTest>
#include <QTextBrowser>
#include <QToolButton>
#include <QTreeView>

using namespace Qt::Literals::StringLiterals;
using KMail::ColumnNavigator;

class ColumnNavigatorTest : public QObject
{
    Q_OBJECT
private:
    QWidget mWindow;
    QStandardItemModel mFolders;
    QStringListModel mMessages{{u"First"_s, u"Second"_s, u"Third"_s}};
    QTreeView *mTree = nullptr;
    QListView *mList = nullptr;
    QTextBrowser *mPreview = nullptr;
    QLineEdit *mSearch = nullptr;

    void press(Qt::Key key)
    {
        QTest::keyClick(QApplication::focusWidget(), key);
    }

private Q_SLOTS:
    void initTestCase()
    {
        auto inbox = new QStandardItem(u"Inbox"_s);
        inbox->appendRow(new QStandardItem(u"Lists"_s));
        mFolders.appendRow(inbox);
        mFolders.appendRow(new QStandardItem(u"Sent"_s));

        auto layout = new QHBoxLayout(&mWindow);
        mTree = new QTreeView(&mWindow);
        mTree->setModel(&mFolders);
        mList = new QListView(&mWindow);
        mList->setModel(&mMessages);
        auto messagesColumn = new QWidget(&mWindow);
        auto messagesLayout = new QVBoxLayout(messagesColumn);
        mSearch = new QLineEdit(messagesColumn);
        messagesLayout->addWidget(mSearch);
        messagesLayout->addWidget(mList);
        mPreview = new QTextBrowser(&mWindow);
        mPreview->setPlainText(u"Body"_s);
        layout->addWidget(mTree);
        layout->addWidget(messagesColumn);
        layout->addWidget(mPreview);
        mWindow.show();
        QVERIFY(QTest::qWaitForWindowActive(&mWindow));
    }

    void keysMapToMoves()
    {
        using Move = ColumnNavigator::Move;
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_Right, Qt::NoModifier, false), Move::Next);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_Left, Qt::KeypadModifier, false), Move::Previous);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_Left, Qt::AltModifier, false), Move::None);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_Down, Qt::NoModifier, true), Move::None);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_L, Qt::NoModifier, false), Move::None);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_L, Qt::NoModifier, true), Move::Next);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_H, Qt::NoModifier, true), Move::Previous);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_J, Qt::NoModifier, true), Move::Down);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_K, Qt::NoModifier, true), Move::Up);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_J, Qt::ShiftModifier, true), Move::None);
    }

    void lettersCanBeChosen()
    {
        using Move = ColumnNavigator::Move;
        using Problem = ColumnNavigator::LettersProblem;
        QCOMPARE(ColumnNavigator::defaultLetters(), u"hjkl"_s);
        QCOMPARE(ColumnNavigator::letters(), u"hjkl"_s);
        QCOMPARE(ColumnNavigator::lettersProblem(u"hjkl"_s), Problem::None);
        QCOMPARE(ColumnNavigator::lettersProblem(u"JKL;"_s), Problem::None);
        QCOMPARE(ColumnNavigator::lettersProblem(u"hjk"_s), Problem::Count);
        QCOMPARE(ColumnNavigator::lettersProblem(u"hjklm"_s), Problem::Count);
        QCOMPARE(ColumnNavigator::lettersProblem(u"hj k"_s), Problem::Unsupported);
        QCOMPARE(ColumnNavigator::lettersProblem(u"hj:k"_s), Problem::Unsupported);
        QCOMPARE(ColumnNavigator::lettersProblem(u"hjék"_s), Problem::Unsupported);
        QCOMPARE(ColumnNavigator::lettersProblem(u"hjhk"_s), Problem::Repeated);
        QCOMPARE(ColumnNavigator::lettersProblem(u"hjHk"_s), Problem::Repeated);

        // Invalid letters keep the ones in use.
        QVERIFY(!ColumnNavigator::setLetters(u"hhhh"_s));
        QCOMPARE(ColumnNavigator::letters(), u"hjkl"_s);

        QVERIFY(ColumnNavigator::setLetters(u"JKL;"_s));
        QCOMPARE(ColumnNavigator::letters(), u"jkl;"_s);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_J, Qt::NoModifier, true), Move::Previous);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_K, Qt::NoModifier, true), Move::Down);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_L, Qt::NoModifier, true), Move::Up);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_Semicolon, Qt::NoModifier, true), Move::Next);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_H, Qt::NoModifier, true), Move::None);
        QCOMPARE(ColumnNavigator::moveFor(Qt::Key_Semicolon, Qt::NoModifier, false), Move::None);
        // Lists that always take the letters, such as Go To, ask without the setting.
        QCOMPARE(ColumnNavigator::letterMove(Qt::Key_Semicolon, Qt::NoModifier), Move::Next);
        QCOMPARE(ColumnNavigator::letterMove(Qt::Key_Semicolon, Qt::ControlModifier), Move::None);
        QCOMPARE(ColumnNavigator::letterMove(Qt::Key_Left, Qt::NoModifier), Move::None);

        QVERIFY(ColumnNavigator::setLetters(u"[]\\`"_s));
        QCOMPARE(ColumnNavigator::letterMove(Qt::Key_BracketLeft, Qt::NoModifier), Move::Previous);
        QCOMPARE(ColumnNavigator::letterMove(Qt::Key_Backslash, Qt::NoModifier), Move::Up);
        QCOMPARE(ColumnNavigator::letterMove(Qt::Key_QuoteLeft, Qt::NoModifier), Move::Next);
        QVERIFY(ColumnNavigator::setLetters(ColumnNavigator::defaultLetters()));
    }

    void textEntryKeepsItsKeys()
    {
        QLineEdit edit;
        QVERIFY(ColumnNavigator::isTextEntry(&edit));
        QTextBrowser browser;
        QVERIFY(!ColumnNavigator::isTextEntry(&browser));
        QTextEdit editor;
        QVERIFY(ColumnNavigator::isTextEntry(&editor));
        QVERIFY(!ColumnNavigator::isTextEntry(mList));
        QVERIFY(!ColumnNavigator::isTextEntry(nullptr));
    }

    void arrowsMoveBetweenColumns()
    {
        ColumnNavigator navigator;
        navigator.setColumns({{mTree, {}},
                              {mList->parentWidget(),
                               [this]() {
                                   mList->setFocus();
                               }},
                              {mPreview, {}}});
        QCOMPARE(navigator.columnOf(mSearch), 1);
        QCOMPARE(navigator.columnOf(&mWindow), -1);

        mTree->setFocus();
        mTree->setCurrentIndex(mFolders.index(1, 0));
        mList->setCurrentIndex(mMessages.index(2, 0));
        // A leaf folder advances to the messages, keeping their selection.
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), mList);
        QCOMPARE(mList->currentIndex().row(), 2);
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), mPreview);
        // Nothing further: Right keeps its meaning in the preview.
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), mPreview);
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), mList);
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), mTree);
        QCOMPARE(mTree->currentIndex().row(), 1);

        // No feature selector yet: Left in the first column stays.
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), mTree);
        QSignalSpy left(&navigator, &ColumnNavigator::leftFirstColumn);
        press(Qt::Key_Left);
        QCOMPARE(left.count(), 1);
    }

    void leftFromTheFirstColumnOpensFeatureChoice()
    {
        ColumnNavigator navigator;
        navigator.setColumns({{mTree, {}}, {mList->parentWidget(), {}}});
        QWidget *openedFrom = nullptr;
        ColumnNavigator::setFeatureChoice([&openedFrom](QWidget *from) {
            openedFrom = from;
            return true;
        });
        mList->setFocus();
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), mTree);
        QVERIFY(!openedFrom);
        // A tree entry closes or climbs first.
        mTree->setCurrentIndex(mFolders.index(0, 0, mFolders.index(0, 0)));
        press(Qt::Key_Left);
        QVERIFY(!openedFrom);
        QCOMPARE(mTree->currentIndex(), mFolders.index(0, 0));
        mTree->collapse(mTree->currentIndex());
        press(Qt::Key_Left);
        QCOMPARE(openedFrom, mTree);
        // Text keeps its keys.
        openedFrom = nullptr;
        mSearch->setFocus();
        press(Qt::Key_Left);
        QVERIFY(!openedFrom);
        ColumnNavigator::setFeatureChoice({});
    }

    void enterAndSpaceRunColumnActions()
    {
        ColumnNavigator navigator;
        int composed = 0;
        int opened = 0;
        QWidget *openedFrom = nullptr;
        bool openTakes = true;
        navigator.setColumns({{mTree,
                               {},
                               {},
                               [&composed](QWidget *) {
                                   ++composed;
                                   return true;
                               }},
                              {mList->parentWidget(),
                               {},
                               [&](QWidget *target) {
                                   ++opened;
                                   openedFrom = target;
                                   return openTakes;
                               },
                               {}},
                              {mPreview, {}}});
        // Space is the column's action, not a window shortcut.
        QAction readOn(u"Read On"_s, &mWindow);
        readOn.setShortcut(QKeySequence(Qt::Key_Space));
        mWindow.addAction(&readOn);
        QSignalSpy readOnTriggered(&readOn, &QAction::triggered);

        mTree->setFocus();
        press(Qt::Key_Space);
        QCOMPARE(composed, 1);
        QCOMPARE(readOnTriggered.count(), 0);
        // Enter has no action in the folders here, so the view keeps it.
        press(Qt::Key_Return);
        QCOMPARE(opened, 0);

        mList->setFocus();
        press(Qt::Key_Return);
        QCOMPARE(opened, 1);
        QCOMPARE(openedFrom, mList);
        // No Space action in the messages: the window shortcut still works.
        press(Qt::Key_Space);
        QCOMPARE(composed, 1);
        QCOMPARE(readOnTriggered.count(), 1);
        // An action that does not act lets the key through.
        openTakes = false;
        QSignalSpy activated(mList, &QAbstractItemView::activated);
        mList->setCurrentIndex(mMessages.index(0, 0));
        press(Qt::Key_Return);
        QCOMPARE(opened, 2);
        QCOMPARE(activated.count(), 1);

        // Text keeps both keys; modified keys are not the actions.
        mSearch->setFocus();
        press(Qt::Key_Return);
        QTest::keyClick(mSearch, Qt::Key_Space);
        QCOMPARE(opened, 2);
        QCOMPARE(mSearch->text(), u" "_s);
        mSearch->clear();
        mTree->setFocus();
        QTest::keyClick(mTree, Qt::Key_Space, Qt::ShiftModifier);
        QCOMPARE(composed, 1);
        mWindow.removeAction(&readOn);
    }

    void controlsAndCheckBoxesKeepTheirKeys()
    {
        QPushButton button(u"Add"_s);
        QComboBox combo;
        QCheckBox check(u"Shown"_s);
        QVERIFY(ColumnNavigator::keepsActivationKeys(&button, Qt::Key_Return));
        QVERIFY(ColumnNavigator::keepsActivationKeys(&combo, Qt::Key_Space));
        QVERIFY(ColumnNavigator::keepsActivationKeys(&check, Qt::Key_Space));
        QVERIFY(!ColumnNavigator::keepsActivationKeys(mList, Qt::Key_Space));

        // A list whose entries tick keeps Space, and still gives Enter to its column.
        QStandardItemModel calendars;
        auto work = new QStandardItem(u"Work"_s);
        work->setCheckable(true);
        work->setCheckState(Qt::Checked);
        calendars.appendRow(work);
        QListView list(&mWindow);
        list.setModel(&calendars);
        list.show();
        ColumnNavigator navigator;
        int spaced = 0;
        int entered = 0;
        navigator.setColumns({{&list,
                               {},
                               [&entered](QWidget *) {
                                   ++entered;
                                   return true;
                               },
                               [&spaced](QWidget *) {
                                   ++spaced;
                                   return true;
                               }}});
        list.setFocus();
        list.setCurrentIndex(calendars.index(0, 0));
        QVERIFY(ColumnNavigator::keepsActivationKeys(&list, Qt::Key_Space));
        press(Qt::Key_Space);
        QCOMPARE(spaced, 0);
        QCOMPARE(work->checkState(), Qt::Unchecked);
        press(Qt::Key_Return);
        QCOMPARE(entered, 1);
    }

    void passedKeysSkipNavigation()
    {
        ColumnNavigator navigator;
        int opened = 0;
        navigator.setColumns({{mTree, {}},
                              {mList->parentWidget(),
                               {},
                               [&opened](QWidget *) {
                                   ++opened;
                                   return true;
                               },
                               {}}});
        QSignalSpy activated(mList, &QAbstractItemView::activated);
        mList->setFocus();
        mList->setCurrentIndex(mMessages.index(1, 0));
        navigator.pass(mList, Qt::Key_Return);
        QCOMPARE(opened, 0);
        QCOMPARE(activated.count(), 1);
    }

    void nestedColumnsAndRightActions()
    {
        // Attachments inside the preview, hidden until Right opens them.
        auto attachments = new QListView(mPreview);
        attachments->setModel(&mMessages);
        attachments->hide();
        ColumnNavigator navigator;
        int opened = 0;
        navigator.setColumns({{mTree, {}},
                              {mList->parentWidget(), {}},
                              {mPreview,
                               {},
                               {},
                               {},
                               [&](QWidget *) {
                                   ++opened;
                                   attachments->show();
                                   attachments->setFocus();
                                   return true;
                               }},
                              {attachments, {}}});
        QCOMPARE(navigator.columnOf(attachments), 3);
        QCOMPARE(navigator.columnOf(mPreview), 2);
        mPreview->setFocus();
        press(Qt::Key_Right);
        QCOMPARE(opened, 1);
        QCOMPARE(QApplication::focusWidget(), attachments);
        // Left goes back to the message around it.
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), mPreview);
        // Shown, it is the next column; the action is not needed.
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), attachments);
        QCOMPARE(opened, 1);
        delete attachments;
    }

    void columnStepsComeFirst()
    {
        // A folder with subfolders steps into its columns instead of expanding in the tree.
        ColumnNavigator navigator;
        int forward = 0;
        int back = 0;
        navigator.setColumns({{mTree,
                               {},
                               {},
                               {},
                               {},
                               [&](QWidget *, bool next) {
                                   (next ? forward : back) += 1;
                                   return next;
                               }},
                              {mList->parentWidget(), {}}});
        mTree->setFocus();
        mTree->setCurrentIndex(mFolders.index(0, 0));
        mTree->collapse(mFolders.index(0, 0));
        press(Qt::Key_Right);
        QCOMPARE(forward, 1);
        QVERIFY(!mTree->isExpanded(mFolders.index(0, 0)));
        QCOMPARE(QApplication::focusWidget(), mTree);
        // Not taken: the usual moves apply.
        mTree->setCurrentIndex(mFolders.index(1, 0));
        press(Qt::Key_Left);
        QCOMPARE(back, 1);
    }

    void treeEntriesOpenBeforeMoving()
    {
        ColumnNavigator navigator;
        navigator.setColumns({{mTree, {}}, {mList, {}}});
        mTree->collapseAll();
        mTree->setFocus();
        const QModelIndex inbox = mFolders.index(0, 0);
        mTree->setCurrentIndex(inbox);
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), mTree);
        QVERIFY(mTree->isExpanded(inbox));
        press(Qt::Key_Right);
        QCOMPARE(mTree->currentIndex(), mFolders.index(0, 0, inbox));
        // A leaf advances.
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), mList);
        // Back, then Left climbs and closes before leaving the column.
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), mTree);
        press(Qt::Key_Left);
        QCOMPARE(mTree->currentIndex(), inbox);
        press(Qt::Key_Left);
        QVERIFY(!mTree->isExpanded(inbox));
        QCOMPARE(QApplication::focusWidget(), mTree);
    }

    void hiddenColumnsAreSkipped()
    {
        ColumnNavigator navigator;
        navigator.setColumns({{mTree, {}}, {mList->parentWidget(), {}}, {mPreview, {}}});
        mList->parentWidget()->hide();
        mTree->setFocus();
        mTree->setCurrentIndex(mFolders.index(1, 0));
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), mPreview);
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), mTree);
        mList->parentWidget()->show();
    }

    void f6CyclesTheColumns()
    {
        ColumnNavigator navigator;
        navigator.setColumns({{mTree, {}},
                              {mList->parentWidget(),
                               [this]() {
                                   mList->setFocus(Qt::OtherFocusReason);
                               }},
                              {mPreview, {}}});
        mTree->setFocus();
        press(Qt::Key_F6);
        QCOMPARE(QApplication::focusWidget(), mList);
        press(Qt::Key_F6);
        QCOMPARE(QApplication::focusWidget(), mPreview);
        // From the last column back to the first.
        press(Qt::Key_F6);
        QCOMPARE(QApplication::focusWidget(), mTree);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_F6, Qt::ShiftModifier);
        QCOMPARE(QApplication::focusWidget(), mPreview);

        // From a text field too, and past a hidden column.
        mSearch->setFocus();
        press(Qt::Key_F6);
        QCOMPARE(QApplication::focusWidget(), mPreview);
        mList->parentWidget()->hide();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_F6, Qt::ShiftModifier);
        QCOMPARE(QApplication::focusWidget(), mTree);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_F6, Qt::ShiftModifier);
        QCOMPARE(QApplication::focusWidget(), mPreview);
        mList->parentWidget()->show();
        // Other modifiers are other shortcuts.
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_F6, Qt::ControlModifier);
        QCOMPARE(QApplication::focusWidget(), mPreview);
    }

    void escapeReturnsToTheList()
    {
        ColumnNavigator navigator;
        navigator.setColumns({{mTree, {}},
                              {mList->parentWidget(),
                               [this]() {
                                   mList->setFocus(Qt::OtherFocusReason);
                               }},
                              {mPreview, {}}});
        mPreview->setFocus();
        press(Qt::Key_Escape);
        QCOMPARE(QApplication::focusWidget(), mList);
        // The list and the columns before it keep Escape, as do text fields.
        press(Qt::Key_Escape);
        QCOMPARE(QApplication::focusWidget(), mList);
        mSearch->setFocus();
        press(Qt::Key_Escape);
        QCOMPARE(QApplication::focusWidget(), mSearch);
        mTree->setFocus();
        press(Qt::Key_Escape);
        QCOMPARE(QApplication::focusWidget(), mTree);
        navigator.setListColumn(-1);
        mPreview->setFocus();
        press(Qt::Key_Escape);
        QCOMPARE(QApplication::focusWidget(), mPreview);
    }

    void letterKeysOnlyWhenTurnedOn()
    {
        ColumnNavigator navigator;
        navigator.setColumns({{mTree, {}}, {mList->parentWidget(), [this]() {
                                                mList->setFocus();
                                            }}});
        mTree->setFocus();
        mTree->setCurrentIndex(mFolders.index(1, 0));
        press(Qt::Key_L);
        QCOMPARE(QApplication::focusWidget(), mTree);

        ColumnNavigator::setLetterKeys(true);
        press(Qt::Key_L);
        QCOMPARE(QApplication::focusWidget(), mList);
        mList->setCurrentIndex(mMessages.index(0, 0));
        press(Qt::Key_J);
        QCOMPARE(mList->currentIndex().row(), 1);
        press(Qt::Key_K);
        QCOMPARE(mList->currentIndex().row(), 0);
        press(Qt::Key_H);
        QCOMPARE(QApplication::focusWidget(), mTree);

        // Typing in a text field is never navigation.
        mSearch->setFocus();
        press(Qt::Key_H);
        press(Qt::Key_L);
        QCOMPARE(mSearch->text(), u"hl"_s);
        QCOMPARE(QApplication::focusWidget(), mSearch);
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), mSearch);
        ColumnNavigator::setLetterKeys(false);
    }

    void oneColumnAtATime()
    {
        ColumnNavigator navigator;
        QWidget *messages = mList->parentWidget();
        navigator.setColumns({{mTree, {}},
                              {messages,
                               [this]() {
                                   mList->setFocus();
                               }},
                              {mPreview, {}}});
        navigator.setTitles({u"Folders"_s, u"Messages"_s, u"Preview"_s});
        QWidget *bar = navigator.pathBar(&mWindow);
        QVERIFY(!bar->isVisible());
        QCOMPARE(navigator.shownColumn(), -1);
        mTree->setFocus();
        mTree->setCurrentIndex(mFolders.index(1, 0));

        ColumnNavigator::setOneAtATime(true);
        QVERIFY(mTree->isVisible());
        QVERIFY(!messages->isVisible());
        QVERIFY(!mPreview->isVisible());
        QCOMPARE(navigator.shownColumn(), 0);
        QVERIFY(bar->isVisible());
        const auto path = [bar](int index) {
            return bar->findChild<QToolButton *>(u"columnPath_%1"_s.arg(index));
        };
        QVERIFY(path(0) && path(1) && path(2));
        QCOMPARE(path(1)->text(), u"Messages"_s);
        QVERIFY(path(0)->isChecked());

        // Right and Left slide to the next and previous column, keeping each one's place.
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), mList);
        QVERIFY(messages->isVisible());
        QVERIFY(!mTree->isVisible());
        QCOMPARE(navigator.shownColumn(), 1);
        QVERIFY(path(1)->isChecked());
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), mPreview);
        QVERIFY(!messages->isVisible());
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), mList);
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), mTree);
        QCOMPARE(mTree->currentIndex(), mFolders.index(1, 0));

        // The path bar goes straight to a column.
        path(2)->click();
        QCOMPARE(QApplication::focusWidget(), mPreview);
        QCOMPARE(navigator.shownColumn(), 2);
        QVERIFY(!mTree->isVisible());

        // A column the feature hides stays hidden, unlisted, and skipped.
        ColumnNavigator::setOneAtATime(false);
        QVERIFY(mTree->isVisible() && messages->isVisible() && mPreview->isVisible());
        QVERIFY(!bar->isVisible());
        mPreview->hide();
        mList->setFocus();
        ColumnNavigator::setOneAtATime(true);
        QCOMPARE(navigator.shownColumn(), 1);
        QVERIFY(!path(2));
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), mList);
        QVERIFY(!mPreview->isVisible());
        QVERIFY(messages->isVisible());
        ColumnNavigator::setOneAtATime(false);
        QVERIFY(mTree->isVisible());
        QVERIFY(!mPreview->isVisible());
        mPreview->show();

        // The feature's own show and hide go through the navigator while it is on.
        mList->setFocus();
        ColumnNavigator::setOneAtATime(true);
        navigator.setColumnVisible(mTree, false);
        QVERIFY(!path(0));
        navigator.setColumnVisible(mTree, true);
        QVERIFY(!mTree->isVisible());
        QVERIFY(path(0));
        navigator.setColumnVisible(mPreview, false);
        ColumnNavigator::setOneAtATime(false);
        QVERIFY(mTree->isVisible());
        QVERIFY(!mPreview->isVisible());
        navigator.setColumnVisible(mPreview, true);
        QVERIFY(mPreview->isVisible());
    }

    void oneColumnWhenNarrow()
    {
        ColumnNavigator navigator;
        QWidget *messages = mList->parentWidget();
        navigator.setColumns({{mTree, {}},
                              {messages,
                               [this]() {
                                   mList->setFocus();
                               }},
                              {mPreview, {}}});
        const int character = mWindow.fontMetrics().averageCharWidth();
        const QSize wide(160 * character, mWindow.height());
        mWindow.resize(wide);
        QTRY_COMPARE(mWindow.width(), wide.width());
        mTree->setFocus();
        ColumnNavigator::setOneWhenNarrow(true);
        QVERIFY(ColumnNavigator::oneWhenNarrow());
        QVERIFY(!ColumnNavigator::oneAtATime());
        QVERIFY(!navigator.showsOneColumn());
        QVERIFY(messages->isVisible());

        // Narrow: only the focused column.
        mWindow.resize(60 * character, mWindow.height());
        QTRY_VERIFY(navigator.showsOneColumn());
        QVERIFY(mTree->isVisible());
        QVERIFY(!messages->isVisible());
        QVERIFY(!mPreview->isVisible());
        // A little wider is still narrow, so resizing near the edge does not flicker.
        mWindow.resize(105 * character, mWindow.height());
        QTRY_COMPARE(mWindow.width(), 105 * character);
        QVERIFY(navigator.showsOneColumn());
        // Wide again: every column.
        mWindow.resize(wide);
        QTRY_VERIFY(!navigator.showsOneColumn());
        QVERIFY(messages->isVisible());
        QVERIFY(mPreview->isVisible());
        // From wide, the same width is not narrow.
        mWindow.resize(105 * character, mWindow.height());
        QTRY_COMPARE(mWindow.width(), 105 * character);
        QVERIFY(!navigator.showsOneColumn());

        // Off: narrow windows keep every column.
        ColumnNavigator::setOneWhenNarrow(false);
        mWindow.resize(60 * character, mWindow.height());
        QTRY_COMPARE(mWindow.width(), 60 * character);
        QVERIFY(!navigator.showsOneColumn());
        QVERIFY(messages->isVisible());
        mWindow.resize(wide);
        QTRY_COMPARE(mWindow.width(), wide.width());
    }

    void chosenLettersNavigate()
    {
        ColumnNavigator navigator;
        navigator.setColumns({{mTree, {}}, {mList->parentWidget(), [this]() {
                                                mList->setFocus();
                                            }}});
        ColumnNavigator::setLetterKeys(true);
        QVERIFY(ColumnNavigator::setLetters(u"asdf"_s));
        mTree->setFocus();
        mTree->setCurrentIndex(mFolders.index(1, 0));
        // The old letters are typed keys again; the chosen ones navigate.
        press(Qt::Key_L);
        QCOMPARE(QApplication::focusWidget(), mTree);
        press(Qt::Key_F);
        QCOMPARE(QApplication::focusWidget(), mList);
        mList->setCurrentIndex(mMessages.index(0, 0));
        press(Qt::Key_S);
        QCOMPARE(mList->currentIndex().row(), 1);
        press(Qt::Key_D);
        QCOMPARE(mList->currentIndex().row(), 0);
        press(Qt::Key_A);
        QCOMPARE(QApplication::focusWidget(), mTree);
        QVERIFY(ColumnNavigator::setLetters(ColumnNavigator::defaultLetters()));
        ColumnNavigator::setLetterKeys(false);
    }
};

QTEST_MAIN(ColumnNavigatorTest)

#include "columnnavigatortest.moc"
