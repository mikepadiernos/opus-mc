/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/messagecontacts.h"
#include "../widgets/columnnavigator.h"
#include "../widgets/messagecontactsselector.h"

#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace KMail::MessageContacts;
using KMail::MessageContactsSelector;

class MessageContactsTest : public QObject
{
    Q_OBJECT
private:
    static QList<Participant> sample()
    {
        return participants({
            {u"Ada Lovelace"_s, u"ada@example.org"_s, From},
            {QString(), u"replies@example.org"_s, ReplyTo},
            {u"Me"_s, u"me@example.org"_s, To},
            {u"Ada L."_s, u"ADA@example.org"_s, Cc},
            {u"Ada Lovelace"_s, u"ada@work.example"_s, Cc},
            {u"Nobody"_s, QString(), Cc},
        });
    }

    static void press(Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        QTest::keyClick(QApplication::focusWidget(), key, modifiers);
    }

private Q_SLOTS:
    void listsEachAddressOnceWithItsRoles()
    {
        const QList<Participant> people = sample();
        QCOMPARE(people.size(), 4);
        QCOMPARE(people.at(0).email, u"ada@example.org"_s);
        QCOMPARE(people.at(0).name, u"Ada Lovelace"_s);
        QCOMPARE(people.at(0).roles, From | Cc);
        QCOMPARE(roleText(people.at(0).roles), u"From, Cc"_s);
        // The same name at another address is someone else here.
        QCOMPARE(people.at(3).email, u"ada@work.example"_s);
        QCOMPARE(roleText(people.at(1).roles), u"Reply-To"_s);
    }

    void writesRecipients()
    {
        QCOMPARE(recipient({u"Ada Lovelace"_s, u"ada@example.org"_s, From}), u"Ada Lovelace <ada@example.org>"_s);
        QCOMPARE(recipient({QString(), u"ada@example.org"_s, From}), u"ada@example.org"_s);
        QCOMPARE(recipient({u"Lovelace, Ada"_s, u"ada@example.org"_s, From}), u"\"Lovelace, Ada\" <ada@example.org>"_s);
        QCOMPARE(recipient({u"Ada \"The Countess\""_s, u"ada@example.org"_s, From}), u"\"Ada \\\"The Countess\\\"\" <ada@example.org>"_s);
    }

    void selectorMarksAndWrites()
    {
        QWidget window;
        auto message = new QLineEdit(&window);
        window.show();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        message->setFocus();

        MessageContactsSelector selector(&window);
        QSignalSpy compose(&selector, &MessageContactsSelector::composeRequested);
        selector.open(sample(), window.mapToGlobal(QPoint(0, 0)), message);
        auto list = selector.findChild<QListWidget *>(u"messageContactsList"_s);
        QTRY_COMPARE(QApplication::focusWidget(), list);
        QCOMPARE(list->count(), 4);
        QCOMPARE(list->item(0)->text(), u"Ada Lovelace <ada@example.org> (From, Cc)"_s);
        // Nothing marked: the focused person.
        QCOMPARE(selector.recipients(), QStringList{u"Ada Lovelace <ada@example.org>"_s});

        // Ctrl+Space marks several; moving keeps the marks.
        press(Qt::Key_Space, Qt::ControlModifier);
        press(Qt::Key_J);
        press(Qt::Key_J);
        press(Qt::Key_Space, Qt::ControlModifier);
        press(Qt::Key_K);
        // Space alone does not mark.
        press(Qt::Key_Space);
        auto count = selector.findChild<QLabel *>(u"messageContactsCount"_s);
        QCOMPARE(count->text(), u"Writes to 2 marked people."_s);
        press(Qt::Key_Return);
        QCOMPARE(compose.count(), 1);
        QCOMPARE(compose.constFirst().at(0).toStringList(), (QStringList{u"Ada Lovelace <ada@example.org>"_s, u"Me <me@example.org>"_s}));
        QVERIFY(!selector.isVisible());
        QTRY_COMPARE(QApplication::focusWidget(), message);

        // Opening again starts without marks; Escape, Left, and h close without writing.
        for (const Qt::Key key : {Qt::Key_Escape, Qt::Key_Left, Qt::Key_H}) {
            selector.open(sample(), window.mapToGlobal(QPoint(0, 0)), message);
            QTRY_COMPARE(QApplication::focusWidget(), list);
            QCOMPARE(count->text(), u"Writes to the chosen person."_s);
            press(key);
            QVERIFY(!selector.isVisible());
            QTRY_COMPARE(QApplication::focusWidget(), message);
        }
        QCOMPARE(compose.count(), 1);
    }

    void selectorFollowsChosenLetters()
    {
        QWidget window;
        auto message = new QLineEdit(&window);
        window.show();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        message->setFocus();
        QVERIFY(KMail::ColumnNavigator::setLetters(u"asdf"_s));

        MessageContactsSelector selector(&window);
        selector.open(sample(), window.mapToGlobal(QPoint(0, 0)), message);
        auto list = selector.findChild<QListWidget *>(u"messageContactsList"_s);
        QTRY_COMPARE(QApplication::focusWidget(), list);
        press(Qt::Key_S);
        QCOMPARE(list->currentRow(), 1);
        press(Qt::Key_J);
        QCOMPARE(list->currentRow(), 1);
        press(Qt::Key_D);
        QCOMPARE(list->currentRow(), 0);
        // h no longer closes; the chosen Left does.
        press(Qt::Key_H);
        QVERIFY(selector.isVisible());
        press(Qt::Key_A);
        QVERIFY(!selector.isVisible());
        QVERIFY(KMail::ColumnNavigator::setLetters(KMail::ColumnNavigator::defaultLetters()));
    }
};

QTEST_MAIN(MessageContactsTest)
#include "messagecontactstest.moc"
