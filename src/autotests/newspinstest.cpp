/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../news/newspins.h"

#include <KConfigGroup>

#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::NewsPins;

class NewsPinsTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void pinsKeepTheirOrderAndSurviveARestart()
    {
        QTemporaryDir directory;
        const QString path = directory.filePath(u"kmail2rc"_s);
        {
            NewsPins pins(KSharedConfig::openConfig(path, KConfig::SimpleConfig));
            QVERIFY(pins.feeds().isEmpty());
            pins.setPinned(42, true);
            pins.setPinned(7, true);
            pins.setPinned(42, true);
            QCOMPARE(pins.feeds(), (QList<Akonadi::Collection::Id>{42, 7}));
            QVERIFY(pins.isPinned(7));
            QVERIFY(!pins.isPinned(8));
        }
        NewsPins reopened(KSharedConfig::openConfig(path, KConfig::SimpleConfig));
        QCOMPARE(reopened.feeds(), (QList<Akonadi::Collection::Id>{42, 7}));
        reopened.setPinned(42, false);
        reopened.setPinned(99, false);
        QCOMPARE(reopened.feeds(), (QList<Akonadi::Collection::Id>{7}));

        // Unpinning the last one leaves no empty entry behind.
        reopened.setPinned(7, false);
        KConfig file(path, KConfig::SimpleConfig);
        QVERIFY(!file.group(u"News"_s).hasKey("PinnedFeeds"));
    }
};

QTEST_GUILESS_MAIN(NewsPinsTest)

#include "newspinstest.moc"
