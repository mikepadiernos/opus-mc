/*
    SPDX-FileCopyrightText: 2026 Michael Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/messageformattabbar.h"

#include <QSignalSpy>
#include <QTest>

class MessageFormatTabBarTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void defaults_data();
    void defaults();
    void switchingKeepsDefaultFirst();
    void programmaticUpdateDoesNotRequestFormat();
    void keyboardSwitchesFormat();
    void calendarRemainsAvailable();
    void defaultChangeReordersTabs();
    void darkAccentIsFlatAndTracksSelection();
    void rightToLeftKeepsDefaultAtLeadingEdge();
    void hiddenHtmlTabLeavesPlainTextOnly();
    void hiddenHtmlTabKeepsCalendar();
    void showingHtmlTabRestoresIt();
};

void MessageFormatTabBarTest::defaults_data()
{
    QTest::addColumn<bool>("preferHtml");
    QTest::addColumn<MessageFormatTabBar::Format>("first");
    QTest::addColumn<MessageFormatTabBar::Format>("second");
    QTest::newRow("html") << true << MessageFormatTabBar::Html << MessageFormatTabBar::PlainText;
    QTest::newRow("plain") << false << MessageFormatTabBar::PlainText << MessageFormatTabBar::Html;
}

void MessageFormatTabBarTest::defaults()
{
    QFETCH(bool, preferHtml);
    QFETCH(MessageFormatTabBar::Format, first);
    QFETCH(MessageFormatTabBar::Format, second);
    MessageFormatTabBar tabs;
    tabs.setFormats(preferHtml, first);
    QCOMPARE(tabs.count(), 2);
    QCOMPARE(tabs.tabData(0).value<MessageFormatTabBar::Format>(), first);
    QCOMPARE(tabs.tabData(1).value<MessageFormatTabBar::Format>(), second);
    QCOMPARE(tabs.currentIndex(), 0);
    QVERIFY(!tabs.accessibleName().isEmpty());
    QVERIFY(!tabs.tabsClosable());
}

void MessageFormatTabBarTest::switchingKeepsDefaultFirst()
{
    MessageFormatTabBar tabs;
    tabs.setFormats(true, MessageFormatTabBar::Html);
    tabs.resize(400, 40);
    tabs.show();
    QSignalSpy spy(&tabs, &MessageFormatTabBar::formatRequested);
    QTest::mouseClick(&tabs, Qt::LeftButton, Qt::NoModifier, tabs.tabRect(1).center());
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::PlainText);
    tabs.setFormats(true, MessageFormatTabBar::PlainText);
    QCOMPARE(tabs.currentIndex(), 1);
    QCOMPARE(tabs.tabData(0).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::Html);
    QCOMPARE(spy.count(), 1);
}

void MessageFormatTabBarTest::programmaticUpdateDoesNotRequestFormat()
{
    MessageFormatTabBar tabs;
    QSignalSpy spy(&tabs, &MessageFormatTabBar::formatRequested);
    tabs.setFormats(false, MessageFormatTabBar::PlainText);
    tabs.setFormats(false, MessageFormatTabBar::Html);
    QCOMPARE(tabs.currentIndex(), 1);
    QCOMPARE(spy.count(), 0);
}

void MessageFormatTabBarTest::keyboardSwitchesFormat()
{
    MessageFormatTabBar tabs;
    tabs.setFormats(false, MessageFormatTabBar::PlainText);
    tabs.show();
    tabs.setFocus();
    QSignalSpy spy(&tabs, &MessageFormatTabBar::formatRequested);
    QTest::keyClick(&tabs, Qt::Key_Right);
    QCOMPARE(tabs.currentIndex(), 1);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::Html);
}

void MessageFormatTabBarTest::calendarRemainsAvailable()
{
    MessageFormatTabBar tabs;
    tabs.setFormats(false, MessageFormatTabBar::Calendar, true);
    QCOMPARE(tabs.count(), 3);
    QCOMPARE(tabs.currentIndex(), 2);
    QCOMPARE(tabs.tabData(2).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::Calendar);
    tabs.setFormats(false, MessageFormatTabBar::PlainText);
    QCOMPARE(tabs.count(), 2);
    QCOMPARE(tabs.currentIndex(), 0);
}

void MessageFormatTabBarTest::defaultChangeReordersTabs()
{
    MessageFormatTabBar tabs;
    tabs.setFormats(true, MessageFormatTabBar::PlainText);
    tabs.setFormats(false, MessageFormatTabBar::PlainText);
    QCOMPARE(tabs.currentIndex(), 0);
    QCOMPARE(tabs.tabData(0).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::PlainText);
}

void MessageFormatTabBarTest::darkAccentIsFlatAndTracksSelection()
{
    MessageFormatTabBar tabs;
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(20, 20, 20));
    palette.setColor(QPalette::Base, Qt::black);
    palette.setColor(QPalette::Text, Qt::white);
    palette.setColor(QPalette::Highlight, QColor(60, 170, 230));
    tabs.setPalette(palette);
    tabs.setFormats(true, MessageFormatTabBar::Html);
    tabs.resize(400, 40);
    tabs.show();
    tabs.clearFocus();
    const QPoint first = tabs.tabRect(0).topLeft() + QPoint(8, 8);
    const QPoint second = tabs.tabRect(1).topLeft() + QPoint(8, 8);
    auto image = tabs.grab().toImage();
    QVERIFY(image.pixelColor(first) != image.pixelColor(second));
    QCOMPARE(image.pixelColor(second), QColor(Qt::black));
    const QColor active = image.pixelColor(first);
    tabs.setFormats(true, MessageFormatTabBar::PlainText);
    image = tabs.grab().toImage();
    QCOMPARE(image.pixelColor(first), QColor(Qt::black));
    QCOMPARE(image.pixelColor(second), active);
}

void MessageFormatTabBarTest::rightToLeftKeepsDefaultAtLeadingEdge()
{
    MessageFormatTabBar tabs;
    tabs.setLayoutDirection(Qt::RightToLeft);
    tabs.setFormats(true, MessageFormatTabBar::Html);
    tabs.resize(400, 40);
    tabs.show();
    QCOMPARE(tabs.currentIndex(), 0);
    QVERIFY(tabs.tabRect(0).center().x() > tabs.tabRect(1).center().x());
    QSignalSpy spy(&tabs, &MessageFormatTabBar::formatRequested);
    tabs.setFocus();
    QTest::keyClick(&tabs, Qt::Key_Left);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::PlainText);
}

void MessageFormatTabBarTest::hiddenHtmlTabLeavesPlainTextOnly()
{
    MessageFormatTabBar tabs;
    tabs.setFormats(false, MessageFormatTabBar::PlainText, false, false);
    QCOMPARE(tabs.count(), 1);
    QCOMPARE(tabs.tabData(0).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::PlainText);
    QCOMPARE(tabs.currentIndex(), 0);
    tabs.setFormats(true, MessageFormatTabBar::PlainText, false, false);
    QCOMPARE(tabs.count(), 1);
    QCOMPARE(tabs.tabData(0).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::PlainText);
    QCOMPARE(tabs.currentIndex(), 0);
}

void MessageFormatTabBarTest::hiddenHtmlTabKeepsCalendar()
{
    MessageFormatTabBar tabs;
    tabs.setFormats(false, MessageFormatTabBar::Calendar, true, false);
    QCOMPARE(tabs.count(), 2);
    QCOMPARE(tabs.tabData(0).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::PlainText);
    QCOMPARE(tabs.tabData(1).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::Calendar);
    QCOMPARE(tabs.currentIndex(), 1);
}

void MessageFormatTabBarTest::showingHtmlTabRestoresIt()
{
    MessageFormatTabBar tabs;
    tabs.setFormats(false, MessageFormatTabBar::PlainText, false, false);
    QCOMPARE(tabs.count(), 1);
    tabs.setFormats(false, MessageFormatTabBar::Html);
    QCOMPARE(tabs.count(), 2);
    QCOMPARE(tabs.tabData(1).value<MessageFormatTabBar::Format>(), MessageFormatTabBar::Html);
    QCOMPARE(tabs.currentIndex(), 1);
}

QTEST_MAIN(MessageFormatTabBarTest)

#include "messageformattabbartest.moc"
