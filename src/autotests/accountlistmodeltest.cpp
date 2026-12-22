/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accounts/accountlistmodel.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::AccountListModel;
using KMail::AccountRecord;
using Feature = AccountListModel::Feature;

namespace
{
AccountRecord account(const QString &identifier, const QString &name, const QStringList &mimeTypes)
{
    AccountRecord record;
    record.identifier = identifier;
    record.name = name;
    record.typeName = u"Test account"_s;
    record.mimeTypes = mimeTypes;
    return record;
}

QString display(const AccountListModel &model, int row, int column)
{
    return model.data(model.index(row, column)).toString();
}
} // namespace

class AccountListModelTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void areasFollowTheContentTypes()
    {
        QCOMPARE(AccountListModel::areasFor({u"message/rfc822"_s, u"inode/directory"_s}), (QList<Feature>{Feature::Mail}));
        // DAV and iCalendar file resources declare text/calendar for events and tasks alike.
        QCOMPARE(AccountListModel::areasFor({u"text/calendar"_s, u"text/directory"_s}), (QList<Feature>{Feature::Calendar, Feature::Contacts, Feature::Tasks}));
        QCOMPARE(AccountListModel::areasFor({u"application/x-vnd.akonadi.calendar.todo"_s}), (QList<Feature>{Feature::Tasks}));
        QCOMPARE(AccountListModel::areasFor({u"application/x-vnd.opus-mc.feed-article"_s}), (QList<Feature>{Feature::News}));
        QCOMPARE(AccountListModel::areasFor({u"text/x-vnd.akonadi.note"_s}), (QList<Feature>{Feature::Notes}));
        QVERIFY(AccountListModel::areasFor({u"inode/directory"_s}).isEmpty());
    }

    void onlyResourcesThatServeAnAreaAreAccounts()
    {
        QVERIFY(AccountListModel::isAccount({u"Resource"_s}, {u"message/rfc822"_s}));
        QVERIFY(!AccountListModel::isAccount({u"Resource"_s, u"Virtual"_s}, {u"message/rfc822"_s}));
        QVERIFY(!AccountListModel::isAccount({u"Unique"_s, u"Autostart"_s}, {u"message/rfc822"_s}));
        QVERIFY(!AccountListModel::isAccount({u"Resource"_s}, {u"inode/directory"_s}));
    }

    void stateShowsProblemsBeforeBeingOffline()
    {
        AccountRecord record = account(u"a"_s, u"A"_s, {u"message/rfc822"_s});
        QCOMPARE(AccountListModel::stateText(record), u"Ready"_s);
        record.status = AccountRecord::Status::Syncing;
        QCOMPARE(AccountListModel::stateText(record), u"Syncing"_s);
        record.online = false;
        QCOMPARE(AccountListModel::stateText(record), u"Offline"_s);
        record.status = AccountRecord::Status::NeedsAttention;
        QCOMPARE(AccountListModel::stateText(record), u"Needs attention"_s);
        record.status = AccountRecord::Status::NotSetUp;
        QCOMPARE(AccountListModel::stateText(record), u"Not set up"_s);
    }

    void rowsShowNameAreasAndState()
    {
        AccountListModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        AccountRecord dav = account(u"akonadi_davgroupware_resource_0"_s, u"Radicale"_s, {u"text/calendar"_s, u"text/directory"_s});
        dav.online = false;
        dav.statusMessage = u"Server unreachable"_s;
        model.setAccounts({account(u"akonadi_imap_resource_0"_s, u"Work mail"_s, {u"message/rfc822"_s}), dav});

        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.columnCount(), int(AccountListModel::ColumnCount));
        QCOMPARE(display(model, 0, AccountListModel::NameColumn), u"Work mail"_s);
        QCOMPARE(model.data(model.index(0, AccountListModel::NameColumn), Qt::ToolTipRole).toString(), u"Test account"_s);
        QCOMPARE(display(model, 0, AccountListModel::AreasColumn), u"Mail"_s);
        QCOMPARE(display(model, 0, AccountListModel::StateColumn), u"Ready"_s);
        QCOMPARE(display(model, 1, AccountListModel::AreasColumn), u"Calendar, Contacts, Tasks"_s);
        QCOMPARE(display(model, 1, AccountListModel::StateColumn), u"Offline"_s);
        QCOMPARE(model.data(model.index(1, AccountListModel::StateColumn), Qt::ToolTipRole).toString(), u"Server unreachable"_s);
        QCOMPARE(model.data(model.index(1, 0), AccountListModel::IdentifierRole).toString(), u"akonadi_davgroupware_resource_0"_s);
        QCOMPARE(model.data(model.index(1, 0), AccountListModel::AreasRole).toList().size(), 3);
        QCOMPARE(model.headerData(AccountListModel::StateColumn, Qt::Horizontal).toString(), u"State"_s);
    }

    void areasThatAreOffStayListedAndMarked()
    {
        AccountListModel model;
        model.setAccounts({account(u"dav"_s, u"Radicale"_s, {u"text/calendar"_s, u"text/directory"_s})});
        QVERIFY(model.data(model.index(0, AccountListModel::AreasColumn), Qt::ToolTipRole).isNull());
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setInactiveAreas({Feature::Calendar, Feature::Tasks, Feature::Notes});
        QCOMPARE(changed.count(), 1);
        QCOMPARE(display(model, 0, AccountListModel::AreasColumn), u"Calendar (off), Contacts, Tasks (off)"_s);
        QVERIFY(!model.data(model.index(0, AccountListModel::AreasColumn), Qt::ToolTipRole).toString().isEmpty());
        model.setInactiveAreas({Feature::Calendar, Feature::Tasks, Feature::Notes});
        QCOMPARE(changed.count(), 1);
    }

    void updatesFollowAccountChanges()
    {
        AccountListModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setAccounts({account(u"a"_s, u"A"_s, {u"message/rfc822"_s})});

        AccountRecord syncing = account(u"a"_s, u"Renamed"_s, {u"message/rfc822"_s});
        syncing.status = AccountRecord::Status::Syncing;
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.updateAccount(syncing);
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(display(model, 0, AccountListModel::NameColumn), u"Renamed"_s);
        QCOMPARE(display(model, 0, AccountListModel::StateColumn), u"Syncing"_s);

        model.updateAccount(account(u"b"_s, u"B"_s, {u"application/x-vnd.opus-mc.feed-article"_s}));
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.rowOf(u"b"_s), 1);

        model.removeAccount(u"a"_s);
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.rowOf(u"a"_s), -1);
        model.removeAccount(u"missing"_s);
        QCOMPARE(model.rowCount(), 1);
    }
};

QTEST_MAIN(AccountListModelTest)

#include "accountlistmodeltest.moc"
