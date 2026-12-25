/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../accounts/localfirstproxymodel.h"

#include <Akonadi/EntityTreeModel>

#include <QStandardItemModel>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::LocalFirstProxyModel;

namespace
{
QStandardItem *source(Akonadi::Collection::Id id, const QString &name, const QString &resource)
{
    Akonadi::Collection collection(id);
    collection.setName(name);
    collection.setResource(resource);
    auto item = new QStandardItem(name);
    item->setData(QVariant::fromValue(collection), Akonadi::EntityTreeModel::CollectionRole);
    return item;
}

QStringList names(const QAbstractItemModel &model, const QModelIndex &parent = {})
{
    QStringList result;
    for (int row = 0; row < model.rowCount(parent); ++row) {
        result.append(model.index(row, 0, parent).data().toString());
    }
    return result;
}
} // namespace

class LocalFirstProxyModelTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void localSourceComesFirst()
    {
        QStandardItemModel model;
        model.appendRow(source(1, u"Work"_s, u"akonadi_davgroupware_resource_0"_s));
        auto local = source(2, u"Local Calendar"_s, u"akonadi_ical_resource_0"_s);
        local->appendRow(source(5, u"Zeta"_s, u"akonadi_ical_resource_0"_s));
        local->appendRow(source(6, u"Alpha"_s, u"akonadi_ical_resource_0"_s));
        model.appendRow(local);
        model.appendRow(source(3, u"Birthdays"_s, u"akonadi_birthdays_resource"_s));

        LocalFirstProxyModel proxy;
        proxy.setSourceModel(&model);
        // Without a local source, the order stays.
        QCOMPARE(names(proxy), (QStringList{u"Work"_s, u"Local Calendar"_s, u"Birthdays"_s}));

        proxy.setLocalResource(u"akonadi_ical_resource_0"_s);
        QCOMPARE(proxy.localResource(), u"akonadi_ical_resource_0"_s);
        QCOMPARE(names(proxy), (QStringList{u"Local Calendar"_s, u"Work"_s, u"Birthdays"_s}));
        // Below the top level, nothing moves.
        QCOMPARE(names(proxy, proxy.index(0, 0)), (QStringList{u"Zeta"_s, u"Alpha"_s}));

        // A source added later goes after the local one, in source order.
        model.insertRow(0, source(4, u"Family"_s, u"akonadi_davgroupware_resource_1"_s));
        QCOMPARE(names(proxy), (QStringList{u"Local Calendar"_s, u"Family"_s, u"Work"_s, u"Birthdays"_s}));

        proxy.setLocalResource(QString());
        QCOMPARE(names(proxy), (QStringList{u"Family"_s, u"Work"_s, u"Local Calendar"_s, u"Birthdays"_s}));
    }
};

QTEST_GUILESS_MAIN(LocalFirstProxyModelTest)
#include "localfirstproxymodeltest.moc"
