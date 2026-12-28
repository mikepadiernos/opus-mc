/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Go > Navigation Letters… (#560): four keys, all different, each one a
// letter, digit, or punctuation key typed without Shift.

#include "../widgets/navigationlettersdialog.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::NavigationLettersDialog;

namespace
{
QLineEdit *edit(NavigationLettersDialog &dialog, const QString &name)
{
    return dialog.findChild<QLineEdit *>(name);
}

QPushButton *button(NavigationLettersDialog &dialog, QDialogButtonBox::StandardButton which)
{
    return dialog.findChild<QDialogButtonBox *>()->button(which);
}
}

class NavigationLettersDialogTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void showsTheLettersInUse()
    {
        NavigationLettersDialog dialog(u"ASDF"_s);
        QCOMPARE(edit(dialog, u"letterLeft"_s)->text(), u"a"_s);
        QCOMPARE(edit(dialog, u"letterDown"_s)->text(), u"s"_s);
        QCOMPARE(edit(dialog, u"letterUp"_s)->text(), u"d"_s);
        QCOMPARE(edit(dialog, u"letterRight"_s)->text(), u"f"_s);
        QCOMPARE(dialog.letters(), u"asdf"_s);
        QVERIFY(button(dialog, QDialogButtonBox::Ok)->isEnabled());

        // Letters that cannot be used show the defaults.
        NavigationLettersDialog fallback(u"aaaa"_s);
        QCOMPARE(fallback.letters(), u"hjkl"_s);
    }

    void typingMovesOnAndSaysWhatIsWrong()
    {
        NavigationLettersDialog dialog(u"hjkl"_s);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        auto problem = dialog.findChild<QLabel *>(u"lettersProblem"_s);
        QVERIFY(!problem->isVisible());

        QLineEdit *left = edit(dialog, u"letterLeft"_s);
        left->setFocus();
        left->selectAll();
        QTest::keyClick(left, Qt::Key_J);
        // The same key twice: OK waits.
        QCOMPARE(dialog.letters(), u"jjkl"_s);
        QVERIFY(problem->isVisible());
        QCOMPARE(problem->text(), u"Each direction needs a different key."_s);
        QVERIFY(!button(dialog, QDialogButtonBox::Ok)->isEnabled());
        // Typing moved on to Down, ready to replace it.
        QCOMPARE(QApplication::focusWidget(), edit(dialog, u"letterDown"_s));
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_K);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_L);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Semicolon);
        QCOMPARE(dialog.letters(), u"jkl;"_s);
        QVERIFY(!problem->isVisible());
        QVERIFY(button(dialog, QDialogButtonBox::Ok)->isEnabled());

        edit(dialog, u"letterUp"_s)->clear();
        QTest::keyClick(edit(dialog, u"letterUp"_s), Qt::Key_Colon, Qt::ShiftModifier);
        QCOMPARE(problem->text(), u"Use letters, digits, or punctuation typed without Shift."_s);
        QVERIFY(!button(dialog, QDialogButtonBox::Ok)->isEnabled());

        edit(dialog, u"letterUp"_s)->clear();
        QTest::keyClick(edit(dialog, u"letterUp"_s), Qt::Key_Backspace);
        QCOMPARE(problem->text(), u"Choose a key for each direction."_s);

        button(dialog, QDialogButtonBox::RestoreDefaults)->click();
        QCOMPARE(dialog.letters(), u"hjkl"_s);
        QVERIFY(!problem->isVisible());
        QVERIFY(button(dialog, QDialogButtonBox::Ok)->isEnabled());
    }
};

QTEST_MAIN(NavigationLettersDialogTest)
#include "navigationlettersdialogtest.moc"
