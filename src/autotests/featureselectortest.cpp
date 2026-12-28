/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/featureselector.h"
#include "../widgets/columnnavigator.h"

#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::FeatureSelector;

class FeatureSelectorTest : public QObject
{
    Q_OBJECT
private:
    QWidget mWindow;
    QLineEdit *mFolders = nullptr;

    static QList<FeatureSelector::Entry> entries()
    {
        return {{0, u"Mail"_s, {}, true, {}},
                {1, u"Calendar"_s, {}, true, {}},
                {2, u"Contacts"_s, {}, false, u"Contacts needs an address book service."_s},
                {3, u"News"_s, {}, true, {}}};
    }

    static QListWidget *list(FeatureSelector &selector)
    {
        return selector.findChild<QListWidget *>(u"featureSelectorList"_s);
    }

    static void press(Qt::Key key)
    {
        QTest::keyClick(QApplication::focusWidget(), key);
    }

private Q_SLOTS:
    void initTestCase()
    {
        mFolders = new QLineEdit(&mWindow);
        mWindow.show();
        QVERIFY(QTest::qWaitForWindowActive(&mWindow));
    }

    void choosesWithoutSwitchingUntilEnter()
    {
        FeatureSelector selector(&mWindow);
        QSignalSpy chosen(&selector, &FeatureSelector::chosen);
        mFolders->setFocus();
        selector.open(entries(), 1, mWindow.mapToGlobal(QPoint(0, 0)), mFolders);
        QVERIFY(selector.isVisible());
        QTRY_COMPARE(QApplication::focusWidget(), list(selector));
        // The current feature is chosen first.
        QCOMPARE(selector.chosenId(), 1);
        press(Qt::Key_Down);
        press(Qt::Key_J);
        QCOMPARE(selector.chosenId(), 3);
        press(Qt::Key_K);
        QCOMPARE(selector.chosenId(), 2);
        // Unavailable: Enter says why and stays.
        press(Qt::Key_Return);
        QVERIFY(selector.isVisible());
        QCOMPARE(chosen.count(), 0);
        auto reason = selector.findChild<QLabel *>(u"featureSelectorReason"_s);
        QVERIFY(reason->isVisible());
        QCOMPARE(reason->text(), u"Contacts needs an address book service."_s);
        press(Qt::Key_Up);
        QVERIFY(!reason->isVisible());
        press(Qt::Key_Up);
        QCOMPARE(selector.chosenId(), 0);
        press(Qt::Key_Return);
        QCOMPARE(chosen.count(), 1);
        QCOMPARE(chosen.constFirst().at(0).toInt(), 0);
        QVERIFY(!selector.isVisible());
    }

    void chosenLettersMoveAndReturn()
    {
        QVERIFY(KMail::ColumnNavigator::setLetters(u"asdf"_s));
        FeatureSelector selector(&mWindow);
        QSignalSpy dismissed(&selector, &FeatureSelector::dismissed);
        mFolders->setFocus();
        selector.open(entries(), 0, mWindow.mapToGlobal(QPoint(0, 0)), mFolders);
        QTRY_COMPARE(QApplication::focusWidget(), list(selector));
        press(Qt::Key_S);
        QCOMPARE(selector.chosenId(), 1);
        // j is no longer a navigation letter.
        press(Qt::Key_J);
        QCOMPARE(selector.chosenId(), 1);
        press(Qt::Key_D);
        QCOMPARE(selector.chosenId(), 0);
        press(Qt::Key_A);
        QVERIFY(selector.isVisible());
        press(Qt::Key_F);
        QVERIFY(!selector.isVisible());
        QCOMPARE(dismissed.count(), 1);
        QVERIFY(KMail::ColumnNavigator::setLetters(KMail::ColumnNavigator::defaultLetters()));
    }

    void escapeOrRightReturnsWithoutSwitching()
    {
        for (const Qt::Key key : {Qt::Key_Escape, Qt::Key_Right, Qt::Key_L}) {
            FeatureSelector selector(&mWindow);
            QSignalSpy chosen(&selector, &FeatureSelector::chosen);
            QSignalSpy dismissed(&selector, &FeatureSelector::dismissed);
            mFolders->setFocus();
            selector.open(entries(), 0, mWindow.mapToGlobal(QPoint(0, 0)), mFolders);
            QTRY_COMPARE(QApplication::focusWidget(), list(selector));
            press(Qt::Key_Down);
            press(Qt::Key_Left);
            QVERIFY(selector.isVisible());
            press(key);
            QVERIFY(!selector.isVisible());
            QCOMPARE(chosen.count(), 0);
            QCOMPARE(dismissed.count(), 1);
            QTRY_COMPARE(QApplication::focusWidget(), mFolders);
        }
    }
};

QTEST_MAIN(FeatureSelectorTest)
#include "featureselectortest.moc"
