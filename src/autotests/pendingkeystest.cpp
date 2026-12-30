/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/pendingkeys.h"

#include <QAction>
#include <QLineEdit>
#include <QListWidget>
#include <QSignalSpy>
#include <QTest>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;
using KMail::PendingKeys;

namespace
{
/** A window with a list and a text field, and actions with one- and two-key shortcuts. */
struct Window {
    QWidget window;
    QListWidget *list = new QListWidget(&window);
    QLineEdit *field = new QLineEdit(&window);
    QAction *goInbox = new QAction(u"Go to Inbox"_s, &window);
    QAction *deleteAction = new QAction(u"Delete"_s, &window);
    QAction *reply = new QAction(u"Reply"_s, &window);

    Window()
    {
        auto layout = new QVBoxLayout(&window);
        layout->addWidget(list);
        layout->addWidget(field);
        list->addItems({u"Alpha"_s, u"Gamma"_s});
        goInbox->setShortcut(QKeySequence(Qt::Key_G, Qt::Key_I));
        deleteAction->setShortcut(QKeySequence(QKeyCombination(Qt::CTRL, Qt::Key_K), QKeyCombination(Qt::CTRL, Qt::Key_D)));
        reply->setShortcut(QKeySequence(Qt::Key_R));
        window.addActions({goInbox, deleteAction, reply});
    }

    QList<QAction *> actions() const
    {
        return {goInbox, deleteAction, reply};
    }
};
} // namespace

class PendingKeysTest : public QObject
{
    Q_OBJECT

    static bool show(Window &w)
    {
        w.window.show();
        w.window.activateWindow();
        if (!QTest::qWaitForWindowActive(&w.window)) {
            return false;
        }
        w.list->setFocus();
        return w.list->hasFocus();
    }

private Q_SLOTS:
    void matchFollowsQt()
    {
        const QList<QKeySequence> shortcuts{QKeySequence(Qt::Key_G, Qt::Key_I), QKeySequence(Qt::Key_R)};
        QCOMPARE(PendingKeys::match({QKeyCombination(Qt::Key_G)}, shortcuts), QKeySequence::PartialMatch);
        QCOMPARE(PendingKeys::match({QKeyCombination(Qt::Key_G), QKeyCombination(Qt::Key_I)}, shortcuts), QKeySequence::ExactMatch);
        QCOMPARE(PendingKeys::match({QKeyCombination(Qt::Key_R)}, shortcuts), QKeySequence::ExactMatch);
        QCOMPARE(PendingKeys::match({QKeyCombination(Qt::Key_X)}, shortcuts), QKeySequence::NoMatch);
        QCOMPARE(PendingKeys::match({}, shortcuts), QKeySequence::NoMatch);
        // A shortcut that is complete wins over a longer one that starts the same way.
        const QList<QKeySequence> both{QKeySequence(Qt::Key_G), QKeySequence(Qt::Key_G, Qt::Key_I)};
        QCOMPARE(PendingKeys::match({QKeyCombination(Qt::Key_G)}, both), QKeySequence::ExactMatch);
        // A second key with no key, only a modifier, is not a sequence.
        const QList<QKeySequence> broken{QKeySequence(QKeyCombination(Qt::ALT, Qt::Key_Plus), QKeyCombination(Qt::KeypadModifier))};
        QCOMPARE(PendingKeys::match({QKeyCombination(Qt::ALT, Qt::Key_Plus)}, broken), QKeySequence::NoMatch);
    }

    void typedKeysShowUntilTheSequenceCompletes()
    {
        Window w;
        PendingKeys keys(&w.window, [&w]() {
            return w.actions();
        });
        QVERIFY(show(w));
        QSignalSpy pending(&keys, &PendingKeys::pendingChanged);
        QSignalSpy inbox(w.goInbox, &QAction::triggered);

        QTest::keyClick(w.list, Qt::Key_G);
        QCOMPARE(keys.pending(), QKeySequence(Qt::Key_G));
        QCOMPARE(pending.count(), 1);
        QCOMPARE(pending.constLast().constFirst().value<QKeySequence>(), QKeySequence(Qt::Key_G));
        // The key went to the sequence, not to the list's keyboard search.
        QCOMPARE(w.list->currentRow(), 0);

        QTest::keyClick(w.list, Qt::Key_I);
        QCOMPARE(inbox.count(), 1);
        QVERIFY(keys.pending().isEmpty());
        QCOMPARE(pending.count(), 2);
        QVERIFY(pending.constLast().constFirst().value<QKeySequence>().isEmpty());

        // With modifiers too.
        QSignalSpy deleted(w.deleteAction, &QAction::triggered);
        QTest::keyClick(w.list, Qt::Key_K, Qt::ControlModifier);
        QCOMPARE(keys.pending(), QKeySequence(QKeyCombination(Qt::CTRL, Qt::Key_K)));
        QTest::keyClick(w.list, Qt::Key_D, Qt::ControlModifier);
        QCOMPARE(deleted.count(), 1);
        QVERIFY(keys.pending().isEmpty());
    }

    void singleKeyShortcutsAreLeftToQt()
    {
        Window w;
        PendingKeys keys(&w.window, [&w]() {
            return w.actions();
        });
        QVERIFY(show(w));
        QSignalSpy pending(&keys, &PendingKeys::pendingChanged);
        QSignalSpy replied(w.reply, &QAction::triggered);
        QTest::keyClick(w.list, Qt::Key_R);
        QCOMPARE(replied.count(), 1);
        QCOMPARE(pending.count(), 0);
    }

    void escapeOrAnotherKeyEndsTheSequence()
    {
        Window w;
        PendingKeys keys(&w.window, [&w]() {
            return w.actions();
        });
        QVERIFY(show(w));
        QSignalSpy inbox(w.goInbox, &QAction::triggered);
        QSignalSpy replied(w.reply, &QAction::triggered);

        QTest::keyClick(w.list, Qt::Key_G);
        QVERIFY(!keys.pending().isEmpty());
        QTest::keyClick(w.list, Qt::Key_Escape);
        QVERIFY(keys.pending().isEmpty());
        // The sequence is over: I alone does nothing.
        QTest::keyClick(w.list, Qt::Key_I);
        QCOMPARE(inbox.count(), 0);

        // A key that completes nothing ends it and is swallowed, as in Qt.
        QTest::keyClick(w.list, Qt::Key_G);
        QTest::keyClick(w.list, Qt::Key_R);
        QVERIFY(keys.pending().isEmpty());
        QCOMPARE(replied.count(), 0);
        QCOMPARE(inbox.count(), 0);
    }

    void aPauseEndsTheSequence()
    {
        Window w;
        PendingKeys keys(&w.window, [&w]() {
            return w.actions();
        });
        QCOMPARE(keys.timeout(), PendingKeys::defaultTimeout);
        keys.setTimeout(50ms);
        QVERIFY(show(w));
        QSignalSpy pending(&keys, &PendingKeys::pendingChanged);
        QSignalSpy inbox(w.goInbox, &QAction::triggered);

        QTest::keyClick(w.list, Qt::Key_G);
        QVERIFY(!keys.pending().isEmpty());
        QTRY_VERIFY(keys.pending().isEmpty());
        QCOMPARE(pending.count(), 2);
        QTest::keyClick(w.list, Qt::Key_I);
        QCOMPARE(inbox.count(), 0);
    }

    void textFieldsKeepTheirLetters()
    {
        Window w;
        PendingKeys keys(&w.window, [&w]() {
            return w.actions();
        });
        QVERIFY(show(w));
        w.field->setFocus();
        QVERIFY(w.field->hasFocus());
        QSignalSpy inbox(w.goInbox, &QAction::triggered);
        QTest::keyClicks(w.field, u"gi"_s);
        QCOMPARE(w.field->text(), u"gi"_s);
        QVERIFY(keys.pending().isEmpty());
        QCOMPARE(inbox.count(), 0);
    }

    void disabledOrUnlistedActionsDoNotStartSequences()
    {
        Window w;
        bool offer = true;
        PendingKeys keys(&w.window, [&w, &offer]() {
            return offer ? w.actions() : QList<QAction *>{};
        });
        QVERIFY(show(w));
        w.goInbox->setEnabled(false);
        QTest::keyClick(w.list, Qt::Key_G);
        QVERIFY(keys.pending().isEmpty());

        w.goInbox->setEnabled(true);
        offer = false;
        QSignalSpy inbox(w.goInbox, &QAction::triggered);
        QTest::keyClick(w.list, Qt::Key_G);
        QVERIFY(keys.pending().isEmpty());
        // Qt's shortcut map still completes sequences it is not told about.
        QTest::keyClick(w.list, Qt::Key_I);
        QCOMPARE(inbox.count(), 1);
    }

    void leavingTheWindowEndsTheSequence()
    {
        Window w;
        PendingKeys keys(&w.window, [&w]() {
            return w.actions();
        });
        QVERIFY(show(w));
        QTest::keyClick(w.list, Qt::Key_G);
        QVERIFY(!keys.pending().isEmpty());

        QWidget other;
        other.show();
        other.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&other));
        QTRY_VERIFY(keys.pending().isEmpty());
    }
};

QTEST_MAIN(PendingKeysTest)

#include "pendingkeystest.moc"
