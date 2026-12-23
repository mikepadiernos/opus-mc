/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/sourcelabelmodel.h"

#include <Akonadi/Collection>
#include <Akonadi/EntityTreeModel>

#include <QAbstractItemModelTester>
#include <QStandardItemModel>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::SourceLabelModel;

namespace
{
const QString eventType = u"application/x-vnd.akonadi.calendar.event"_s;

QStandardItem *row(const QString &name, const QStringList &mimeTypes, Akonadi::Collection::Rights rights)
{
    static Akonadi::Collection::Id nextId = 1;
    Akonadi::Collection collection(nextId++);
    collection.setName(name);
    collection.setResource(u"akonadi_davgroupware_resource_0"_s);
    collection.setContentMimeTypes(mimeTypes);
    collection.setRights(rights);
    auto item = new QStandardItem(name);
    item->setData(QVariant::fromValue(collection), Akonadi::EntityTreeModel::CollectionRole);
    item->setCheckable(true);
    item->setCheckState(Qt::Checked);
    return item;
}
}

class SourceLabelModelTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void labelsReadOnlyCalendars()
    {
        QStandardItemModel source;
        auto account = row(u"Nextcloud"_s, {Akonadi::Collection::mimeType()}, Akonadi::Collection::ReadOnly);
        account->appendRow(row(u"Personal"_s, {eventType}, Akonadi::Collection::AllRights));
        account->appendRow(row(u"Holidays"_s, {eventType}, Akonadi::Collection::ReadOnly));
        account->appendRow(row(u"Shared by Ada"_s, {eventType}, Akonadi::Collection::CanChangeItem));
        source.appendRow(account);

        SourceLabelModel model(eventType, [](const QString &resource) {
            return resource == "akonadi_davgroupware_resource_0"_L1 ? u"Nextcloud (Mike)"_s : QString();
        });
        model.setSourceModel(&source);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);

        const QModelIndex top = model.index(0, 0);
        // The account's own row keeps its name.
        QCOMPARE(top.data().toString(), u"Nextcloud"_s);
        QCOMPARE(model.index(0, 0, top).data().toString(), u"Personal"_s);
        QCOMPARE(model.index(1, 0, top).data().toString(), u"Holidays (read-only)"_s);
        // Changing without adding is not enough to take new entries.
        QCOMPARE(model.index(2, 0, top).data().toString(), u"Shared by Ada (read-only)"_s);

        QCOMPARE(model.index(0, 0, top).data(Qt::ToolTipRole).toString(), u"Personal\nAccount: Nextcloud (Mike)\nEntries can be added and changed here."_s);
        QVERIFY(model.index(1, 0, top).data(Qt::ToolTipRole).toString().endsWith(u"Read-only: entries can be seen here but not added or changed."_s));

        // Other roles, such as the checkbox, pass through.
        QCOMPARE(model.index(1, 0, top).data(Qt::CheckStateRole).toInt(), int(Qt::Checked));
        QVERIFY(model.setData(model.index(1, 0, top), Qt::Unchecked, Qt::CheckStateRole));
        QCOMPARE(source.item(0)->child(1)->checkState(), Qt::Unchecked);
    }
};

QTEST_GUILESS_MAIN(SourceLabelModelTest)

#include "sourcelabelmodeltest.moc"
