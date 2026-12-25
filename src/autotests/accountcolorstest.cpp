/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accounts/accountcolors.h"

#include <KConfigGroup>

#include <QMenu>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::AccountColors;

class AccountColorsTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void contrastFollowsTheWcagFormula()
    {
        QCOMPARE(qRound(AccountColors::contrastRatio(Qt::black, Qt::white) * 100), 2100);
        QCOMPARE(AccountColors::contrastRatio(Qt::white, Qt::white), 1.0);
        QCOMPARE(AccountColors::contrastRatio(Qt::red, Qt::black), AccountColors::contrastRatio(Qt::black, Qt::red));
    }

    void textIsBlackOrWhiteAndAlwaysReadable_data()
    {
        QTest::addColumn<QColor>("fill");
        const auto choices = AccountColors::palette();
        for (const auto &choice : choices) {
            QTest::newRow(qPrintable(choice.name)) << choice.color;
        }
        // The hardest custom colors: mid grays and saturated mid tones.
        QTest::newRow("mid gray") << QColor(0x76, 0x76, 0x76);
        QTest::newRow("gray at the crossover") << QColor(0x77, 0x77, 0x77);
        QTest::newRow("pure red") << QColor(Qt::red);
        QTest::newRow("pure blue") << QColor(Qt::blue);
        QTest::newRow("pure green") << QColor(Qt::green);
        QTest::newRow("magenta") << QColor(Qt::magenta);
    }

    void textIsBlackOrWhiteAndAlwaysReadable()
    {
        QFETCH(QColor, fill);
        const QColor text = AccountColors::readableTextColor(fill);
        QVERIFY(text == QColor(Qt::black) || text == QColor(Qt::white));
        QVERIFY2(AccountColors::contrastRatio(fill, text) >= 4.5, qPrintable(fill.name()));
    }

    void paletteHasDistinctNamedColors()
    {
        const auto choices = AccountColors::palette();
        QVERIFY(choices.size() >= 6);
        QStringList names;
        QList<QRgb> colors;
        for (const auto &choice : choices) {
            QVERIFY(choice.color.isValid());
            QVERIFY(!choice.name.isEmpty());
            QVERIFY(!names.contains(choice.name));
            QVERIFY(!colors.contains(choice.color.rgb()));
            names.append(choice.name);
            colors.append(choice.color.rgb());
        }
    }

    void colorsAreSavedPerAccountAndNoneIsTheDefault()
    {
        QTemporaryDir directory;
        const QString path = directory.filePath(u"kmail2rc"_s);
        {
            AccountColors colors(KSharedConfig::openConfig(path, KConfig::SimpleConfig));
            QVERIFY(!colors.color(u"akonadi_imap_resource_0"_s).isValid());
            QSignalSpy changed(&colors, &AccountColors::colorChanged);
            colors.setColor(u"akonadi_imap_resource_0"_s, QColor(0x3d, 0xae, 0xe9));
            QCOMPARE(changed.count(), 1);
            QCOMPARE(changed.at(0).at(0).toString(), u"akonadi_imap_resource_0"_s);
            colors.setColor(u"akonadi_imap_resource_0"_s, QColor(0x3d, 0xae, 0xe9));
            QCOMPARE(changed.count(), 1);
            colors.setColor(u"akonadi_davgroupware_resource_0"_s, QColor(0x27, 0xae, 0x60));
            colors.setColor(QString(), QColor(Qt::red));
            QCOMPARE(changed.count(), 2);
        }
        AccountColors reopened(KSharedConfig::openConfig(path, KConfig::SimpleConfig));
        QCOMPARE(reopened.color(u"akonadi_imap_resource_0"_s), QColor(0x3d, 0xae, 0xe9));
        QCOMPARE(reopened.color(u"akonadi_davgroupware_resource_0"_s), QColor(0x27, 0xae, 0x60));

        // None removes the entry instead of storing an empty value.
        reopened.setColor(u"akonadi_imap_resource_0"_s, QColor());
        QVERIFY(!reopened.color(u"akonadi_imap_resource_0"_s).isValid());
        KConfig file(path, KConfig::SimpleConfig);
        QVERIFY(!file.group(QLatin1StringView(AccountColors::configGroupName)).hasKey(u"akonadi_imap_resource_0"_s));
    }

    void highContrastCanBeOverridden()
    {
        QTemporaryDir directory;
        AccountColors colors(KSharedConfig::openConfig(directory.filePath(u"kmail2rc"_s), KConfig::SimpleConfig));
        QSignalSpy changed(&colors, &AccountColors::highContrastChanged);
        const bool system = colors.highContrast();
        colors.setHighContrastOverride(!system);
        QCOMPARE(colors.highContrast(), !system);
        QCOMPARE(changed.count(), 1);
        colors.setHighContrastOverride(!system);
        QCOMPARE(changed.count(), 1);
        colors.setHighContrastOverride(std::nullopt);
        QCOMPARE(colors.highContrast(), system);
        QCOMPARE(changed.count(), 2);
    }

    void menuOffersThePaletteCustomAndNone()
    {
        QTemporaryDir directory;
        AccountColors colors(KSharedConfig::openConfig(directory.filePath(u"kmail2rc"_s), KConfig::SimpleConfig));
        QMenu menu;
        colors.addMenu(&menu, u"akonadi_imap_resource_0"_s, nullptr);
        QCOMPARE(menu.actions().size(), 1);
        QMenu *submenu = menu.actions().constFirst()->menu();
        QVERIFY(submenu);
        QList<QAction *> entries;
        const auto actions = submenu->actions();
        for (QAction *action : actions) {
            if (!action->isSeparator()) {
                entries.append(action);
            }
        }
        const auto choices = AccountColors::palette();
        QCOMPARE(entries.size(), choices.size() + 2);
        // No color yet: None is checked.
        QVERIFY(entries.constLast()->isChecked());

        entries.at(1)->trigger();
        QCOMPARE(colors.color(u"akonadi_imap_resource_0"_s), choices.at(1).color);

        QMenu again;
        colors.addMenu(&again, u"akonadi_imap_resource_0"_s, nullptr);
        QList<QAction *> checked;
        const auto againActions = again.actions().constFirst()->menu()->actions();
        for (QAction *action : againActions) {
            if (action->isChecked()) {
                checked.append(action);
            }
        }
        QCOMPARE(checked.size(), 1);
        QCOMPARE(checked.constFirst()->text(), choices.at(1).name);

        again.actions().constFirst()->menu()->actions().constLast()->trigger();
        QVERIFY(!colors.color(u"akonadi_imap_resource_0"_s).isValid());
    }
};

QTEST_MAIN(AccountColorsTest)

#include "accountcolorstest.moc"
