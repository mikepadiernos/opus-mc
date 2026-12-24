/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/messagelisttoolbarlayout.h"

#include <KConfig>
#include <KConfigGroup>
#include <QSet>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::MessageListToolBarLayout;
using Item = MessageListToolBarLayout::Item;
using ItemKind = MessageListToolBarLayout::ItemKind;
using Placement = MessageListToolBarLayout::Placement;

namespace
{
const QString groupName = u"MessageListToolBar"_s;
}

class MessageListToolBarLayoutTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void defaults();
    void defaultActionNamesAreUnique();
    void iconSizesAreOrdered();
    void roundTrip();
    void missingKeysUseDefaults();
    void invalidValuesFallBack();
    void emptyItemsKeyMeansNoItems();
    void insertItemRules();
    void removeAndMoveBounds();
    void iconSizeRejectsUnknownValues();
    void restoreDefaultResetsTheToolBar();
    void searchToolBarHasItsOwnDefaults();
    void quickSearchSettingMergesOnce_data();
    void quickSearchSettingMergesOnce();
};

void MessageListToolBarLayoutTest::defaults()
{
    const MessageListToolBarLayout layout;
    QVERIFY(!layout.visible());
    QCOMPARE(layout.placement(), Placement::Above);
    QCOMPARE(layout.iconSize(), 16);
    QVERIFY(!layout.showLabels());
    QVERIFY(layout.locked());

    const auto names = MessageListToolBarLayout::defaultActionNames();
    QCOMPARE(layout.items().size(), names.size());
    for (qsizetype i = 0; i < names.size(); ++i) {
        QCOMPARE(layout.items().at(i).kind, ItemKind::Action);
        QCOMPARE(layout.items().at(i).actionName, names.at(i));
    }
}

void MessageListToolBarLayoutTest::defaultActionNamesAreUnique()
{
    const auto names = MessageListToolBarLayout::defaultActionNames();
    QCOMPARE(names.size(), qsizetype(11));
    QCOMPARE(QSet<QString>(names.cbegin(), names.cend()).size(), names.size());
}

void MessageListToolBarLayoutTest::iconSizesAreOrdered()
{
    QCOMPARE(MessageListToolBarLayout::iconSizes(), (QList<int>{16, 22, 32}));
}

void MessageListToolBarLayoutTest::roundTrip()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(u"messagelist.rc"_s);

    MessageListToolBarLayout layout;
    layout.setVisible(true);
    layout.setPlacement(Placement::Below);
    QVERIFY(layout.removeItem(0));
    QVERIFY(layout.moveItem(0, 2));
    QVERIFY(layout.insertItem(1, {ItemKind::Separator, {}}));
    QVERIFY(layout.insertItem(1, {ItemKind::Action, u"messagelist_custom"_s}));
    QVERIFY(layout.setIconSize(32));
    layout.setShowLabels(true);
    layout.setLocked(false);

    {
        KConfig config(path, KConfig::SimpleConfig);
        KConfigGroup group(&config, groupName);
        layout.save(group);
        config.sync();
    }

    KConfig reopened(path, KConfig::SimpleConfig);
    KConfigGroup group(&reopened, groupName);
    MessageListToolBarLayout loaded;
    loaded.load(group);

    QVERIFY(loaded.visible());
    QCOMPARE(loaded.placement(), Placement::Below);
    QCOMPARE(loaded.iconSize(), 32);
    QVERIFY(loaded.showLabels());
    QVERIFY(!loaded.locked());
    QCOMPARE(loaded.items().size(), layout.items().size());
    QVERIFY(loaded.items() == layout.items());
}

void MessageListToolBarLayoutTest::missingKeysUseDefaults()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    KConfig config(dir.filePath(u"messagelist.rc"_s), KConfig::SimpleConfig);
    KConfigGroup group(&config, groupName);

    MessageListToolBarLayout loaded;
    loaded.setVisible(true);
    loaded.setLocked(false);
    loaded.load(group);

    const MessageListToolBarLayout defaults;
    QVERIFY(!loaded.visible());
    QCOMPARE(loaded.placement(), defaults.placement());
    QCOMPARE(loaded.iconSize(), defaults.iconSize());
    QVERIFY(loaded.showLabels() == defaults.showLabels());
    QVERIFY(loaded.locked());
    QVERIFY(loaded.items() == defaults.items());
}

void MessageListToolBarLayoutTest::invalidValuesFallBack()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(u"messagelist.rc"_s);
    {
        KConfig config(path, KConfig::SimpleConfig);
        KConfigGroup group(&config, groupName);
        group.writeEntry(u"Placement"_s, u"Sideways"_s);
        group.writeEntry(u"IconSize"_s, 17);
        group.writeEntry(u"Items"_s,
                         QStringList{
                             u"action:messagelist_spam"_s,
                             u"action:messagelist_spam"_s,
                             u"action:"_s,
                             u"bogus"_s,
                             u"separator"_s,
                             u"spacer"_s,
                         });
        config.sync();
    }

    KConfig config(path, KConfig::SimpleConfig);
    KConfigGroup group(&config, groupName);
    MessageListToolBarLayout loaded;
    loaded.load(group);

    QCOMPARE(loaded.placement(), Placement::Above);
    QCOMPARE(loaded.iconSize(), MessageListToolBarLayout::defaultIconSize);
    QCOMPARE(loaded.items().size(), qsizetype(3));
    QCOMPARE(loaded.items().at(0), (Item{ItemKind::Action, u"messagelist_spam"_s}));
    QCOMPARE(loaded.items().at(1), (Item{ItemKind::Separator, {}}));
    QCOMPARE(loaded.items().at(2), (Item{ItemKind::Spacer, {}}));
}

void MessageListToolBarLayoutTest::emptyItemsKeyMeansNoItems()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(u"messagelist.rc"_s);
    {
        KConfig config(path, KConfig::SimpleConfig);
        KConfigGroup group(&config, groupName);
        group.writeEntry(u"Items"_s, QStringList{});
        config.sync();
    }

    KConfig config(path, KConfig::SimpleConfig);
    KConfigGroup group(&config, groupName);
    MessageListToolBarLayout loaded;
    loaded.load(group);

    QVERIFY(loaded.items().isEmpty());
}

void MessageListToolBarLayoutTest::insertItemRules()
{
    MessageListToolBarLayout layout;
    const qsizetype initial = layout.items().size();

    QVERIFY(layout.insertItem(1000, {ItemKind::Action, u"messagelist_custom"_s}));
    QCOMPARE(layout.items().size(), initial + 1);
    QCOMPARE(layout.items().last().actionName, u"messagelist_custom"_s);

    QVERIFY(layout.insertItem(-5, {ItemKind::Spacer, {}}));
    QCOMPARE(layout.items().size(), initial + 2);
    QCOMPARE(layout.items().first().kind, ItemKind::Spacer);

    QVERIFY(!layout.insertItem(0, {ItemKind::Action, u"messagelist_status_spam"_s}));
    QVERIFY(!layout.insertItem(0, {ItemKind::Action, {}}));
    QCOMPARE(layout.items().size(), initial + 2);

    QVERIFY(layout.insertItem(0, {ItemKind::Separator, u"ignored"_s}));
    QVERIFY(layout.items().first().actionName.isEmpty());
}

void MessageListToolBarLayoutTest::removeAndMoveBounds()
{
    MessageListToolBarLayout layout;
    const qsizetype count = layout.items().size();
    const int last = static_cast<int>(count);

    QVERIFY(!layout.removeItem(-1));
    QVERIFY(!layout.removeItem(last));
    QCOMPARE(layout.items().size(), count);

    QVERIFY(!layout.moveItem(-1, 0));
    QVERIFY(!layout.moveItem(0, last));
    QCOMPARE(layout.items().size(), count);

    const Item first = layout.items().first();
    QVERIFY(layout.moveItem(0, 1));
    QVERIFY(layout.items().at(1) == first);

    QVERIFY(layout.removeItem(0));
    QCOMPARE(layout.items().size(), count - 1);
}

void MessageListToolBarLayoutTest::iconSizeRejectsUnknownValues()
{
    MessageListToolBarLayout layout;
    QVERIFY(!layout.setIconSize(17));
    QCOMPARE(layout.iconSize(), 16);
    QVERIFY(layout.setIconSize(22));
    QCOMPARE(layout.iconSize(), 22);
}

void MessageListToolBarLayoutTest::restoreDefaultResetsTheToolBar()
{
    MessageListToolBarLayout layout;
    layout.setVisible(true);
    layout.setPlacement(Placement::Below);
    layout.setShowLabels(true);
    layout.setLocked(false);
    QVERIFY(layout.setIconSize(32));
    QVERIFY(layout.removeItem(0));

    layout.restoreDefault();

    const MessageListToolBarLayout defaults;
    QVERIFY(!layout.visible());
    QCOMPARE(layout.placement(), Placement::Above);
    QCOMPARE(layout.iconSize(), 16);
    QVERIFY(!layout.showLabels());
    QVERIFY(layout.locked());
    QVERIFY(layout.items() == defaults.items());
}

void MessageListToolBarLayoutTest::searchToolBarHasItsOwnDefaults()
{
    MessageListToolBarLayout layout(MessageListToolBarLayout::Kind::Search);
    QCOMPARE(layout.kind(), MessageListToolBarLayout::Kind::Search);
    // Shown above the list with the search field, as the search row always was.
    QVERIFY(layout.visible());
    QCOMPARE(layout.placement(), Placement::Above);
    QCOMPARE(layout.items().size(), 1);
    QCOMPARE(layout.items().constFirst().actionName, MessageListToolBarLayout::searchFieldActionName());
    QVERIFY(!MessageListToolBarLayout::defaultActionNames().contains(MessageListToolBarLayout::searchFieldActionName()));

    // Missing keys keep the search defaults; restoring keeps the kind.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    KConfig config(dir.filePath(u"search.rc"_s), KConfig::SimpleConfig);
    KConfigGroup group(&config, u"SearchToolBar"_s);
    MessageListToolBarLayout loaded(MessageListToolBarLayout::Kind::Search);
    loaded.load(group);
    QVERIFY(loaded.visible());
    QVERIFY(loaded.items() == layout.items());
    loaded.setVisible(false);
    loaded.setPlacement(Placement::Below);
    loaded.removeItem(0);
    loaded.save(group);
    MessageListToolBarLayout again(MessageListToolBarLayout::Kind::Search);
    again.load(group);
    QVERIFY(!again.visible());
    QCOMPARE(again.placement(), Placement::Below);
    QVERIFY(again.items().isEmpty());
    again.restoreDefault();
    QCOMPARE(again.kind(), MessageListToolBarLayout::Kind::Search);
    QVERIFY(again.visible());
    QVERIFY(again.items() == layout.items());
}

void MessageListToolBarLayoutTest::quickSearchSettingMergesOnce_data()
{
    QTest::addColumn<bool>("quickSearchShown");
    QTest::addColumn<bool>("savedVisible");
    QTest::addColumn<bool>("hasSavedVisible");
    QTest::addColumn<bool>("expectedVisible");

    QTest::newRow("shown, default toolbar") << true << false << false << true;
    QTest::newRow("hidden, default toolbar") << false << false << false << false;
    QTest::newRow("shown, toolbar hidden") << true << false << true << false;
    QTest::newRow("hidden, toolbar shown") << false << true << true << false;
}

void MessageListToolBarLayoutTest::quickSearchSettingMergesOnce()
{
    QFETCH(bool, quickSearchShown);
    QFETCH(bool, savedVisible);
    QFETCH(bool, hasSavedVisible);
    QFETCH(bool, expectedVisible);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    KConfig config(dir.filePath(u"search.rc"_s), KConfig::SimpleConfig);
    KConfigGroup group(&config, u"SearchToolBar"_s);
    if (hasSavedVisible) {
        group.writeEntry("Visible", savedVisible);
    }

    QVERIFY(MessageListToolBarLayout::mergeQuickSearchSetting(group, quickSearchShown));
    MessageListToolBarLayout merged(MessageListToolBarLayout::Kind::Search);
    merged.load(group);
    QCOMPARE(merged.visible(), expectedVisible);
    // Only the visibility carries over; the other settings keep their defaults.
    QVERIFY(!group.hasKey("Items"));
    QVERIFY(!group.hasKey("Placement"));

    // Once merged, the old setting no longer decides: showing the toolbar again sticks.
    merged.setVisible(true);
    merged.save(group);
    QVERIFY(!MessageListToolBarLayout::mergeQuickSearchSetting(group, false));
    MessageListToolBarLayout again(MessageListToolBarLayout::Kind::Search);
    again.load(group);
    QVERIFY(again.visible());
}

QTEST_MAIN(MessageListToolBarLayoutTest)
#include "messagelisttoolbarlayouttest.moc"
