/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../news/newsnavigation.h"

#include <QStandardItemModel>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace NewsNavigation = KMail::NewsNavigation;

class NewsNavigationTest : public QObject
{
    Q_OBJECT

    static bool isUnread(const QModelIndex &index)
    {
        return index.data(Qt::UserRole).toBool();
    }

    static bool isFeed(const QModelIndex &index)
    {
        return index.data().toString().startsWith(u"feed"_s);
    }

private Q_SLOTS:
    void stepsThroughRows()
    {
        QStandardItemModel model;
        // Rows 1 and 3 are unread.
        for (int row = 0; row < 5; ++row) {
            auto item = new QStandardItem(QString::number(row));
            item->setData(row == 1 || row == 3, Qt::UserRole);
            model.appendRow(item);
        }
        QCOMPARE(NewsNavigation::nextRow(&model, -1, 1), 0);
        QCOMPARE(NewsNavigation::nextRow(&model, -1, -1), 4);
        QCOMPARE(NewsNavigation::nextRow(&model, 2, 1), 3);
        QCOMPARE(NewsNavigation::nextRow(&model, 2, -1), 1);
        // No wrapping at either end.
        QCOMPARE(NewsNavigation::nextRow(&model, 4, 1), -1);
        QCOMPARE(NewsNavigation::nextRow(&model, 0, -1), -1);

        QCOMPARE(NewsNavigation::nextRow(&model, -1, 1, isUnread), 1);
        QCOMPARE(NewsNavigation::nextRow(&model, 1, 1, isUnread), 3);
        QCOMPARE(NewsNavigation::nextRow(&model, 3, 1, isUnread), -1);
        QCOMPARE(NewsNavigation::nextRow(&model, 4, -1, isUnread), 3);
        QCOMPARE(NewsNavigation::nextRow(&model, 1, -1, isUnread), -1);

        QStandardItemModel empty;
        QCOMPARE(NewsNavigation::nextRow(&empty, -1, 1), -1);
        QCOMPARE(NewsNavigation::nextRow(&empty, -1, -1), -1);
        QCOMPARE(NewsNavigation::nextRow(nullptr, -1, 1), -1);
    }

    void stepsThroughTheTreeInOrder()
    {
        // Local Feeds > feed a, Tech > (feed b, feed c); Nextcloud > feed d.
        QStandardItemModel model;
        auto local = new QStandardItem(u"Local Feeds"_s);
        local->appendRow(new QStandardItem(u"feed a"_s));
        auto tech = new QStandardItem(u"Tech"_s);
        tech->appendRow(new QStandardItem(u"feed b"_s));
        tech->appendRow(new QStandardItem(u"feed c"_s));
        local->appendRow(tech);
        auto nextcloud = new QStandardItem(u"Nextcloud"_s);
        nextcloud->appendRow(new QStandardItem(u"feed d"_s));
        model.appendRow(local);
        model.appendRow(nextcloud);

        const auto name = [](const QModelIndex &index) {
            return index.data().toString();
        };
        QModelIndex index = NewsNavigation::nextInTree(&model, {}, 1, isFeed);
        QCOMPARE(name(index), u"feed a"_s);
        index = NewsNavigation::nextInTree(&model, index, 1, isFeed);
        QCOMPARE(name(index), u"feed b"_s);
        index = NewsNavigation::nextInTree(&model, index, 1, isFeed);
        QCOMPARE(name(index), u"feed c"_s);
        index = NewsNavigation::nextInTree(&model, index, 1, isFeed);
        QCOMPARE(name(index), u"feed d"_s);
        QVERIFY(!NewsNavigation::nextInTree(&model, index, 1, isFeed).isValid());

        QCOMPARE(name(NewsNavigation::nextInTree(&model, {}, -1, isFeed)), u"feed d"_s);
        QCOMPARE(name(NewsNavigation::nextInTree(&model, index, -1, isFeed)), u"feed c"_s);
        // From a folder, the next feed is its first one.
        QCOMPARE(name(NewsNavigation::nextInTree(&model, tech->index(), 1, isFeed)), u"feed b"_s);
        QCOMPARE(name(NewsNavigation::nextInTree(&model, tech->index(), -1, isFeed)), u"feed a"_s);
        // Without a condition, every row counts.
        QCOMPARE(name(NewsNavigation::nextInTree(&model, local->index(), 1)), u"feed a"_s);
        QCOMPARE(name(NewsNavigation::nextInTree(&model, nextcloud->index(), -1)), u"feed c"_s);
    }

    void findsRowsScrolledPast()
    {
        QCOMPARE(NewsNavigation::scrolledPast(0, 3), (QList<int>{0, 1, 2}));
        QCOMPARE(NewsNavigation::scrolledPast(5, 6), QList<int>{5});
        QVERIFY(NewsNavigation::scrolledPast(4, 4).isEmpty());
        // Scrolling back up marks nothing.
        QVERIFY(NewsNavigation::scrolledPast(6, 2).isEmpty());
        QVERIFY(NewsNavigation::scrolledPast(-1, 3).isEmpty());
        QVERIFY(NewsNavigation::scrolledPast(2, -1).isEmpty());
    }
};

QTEST_GUILESS_MAIN(NewsNavigationTest)

#include "newsnavigationtest.moc"
