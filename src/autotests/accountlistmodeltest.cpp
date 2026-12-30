/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accounts/accountlistmodel.h"

#include <QAbstractItemModelTester>
#include <QDateTime>
#include <QLocale>
#include <QSignalSpy>
#include <QSortFilterProxyModel>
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
        QCOMPARE(AccountListModel::areasFor({u"text/markdown"_s}), (QList<Feature>{Feature::Notes}));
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

    void eventRangeTextNamesTheLimit()
    {
        QCOMPARE(AccountListModel::eventRangeText(3, u"M"_s), u"Events older than 3 months are not kept on this computer."_s);
        QCOMPARE(AccountListModel::eventRangeText(1, u"Y"_s), u"Events older than one year are not kept on this computer."_s);
        QCOMPARE(AccountListModel::eventRangeText(10, u"D"_s), u"Events older than 10 days are not kept on this computer."_s);
        // The resource treats any other unit as no limit.
        QVERIFY(AccountListModel::eventRangeText(3, u"X"_s).isEmpty());
        QVERIFY(AccountListModel::eventRangeText(-1, u"M"_s).isEmpty());
    }

    void offlineLimitsSurviveUpdatesAndShowInTheState()
    {
        AccountListModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        AccountRecord dav = account(u"dav"_s, u"Radicale"_s, {u"text/calendar"_s});
        dav.statusMessage = u"Ready"_s;
        model.setAccounts({dav});
        const QModelIndex state = model.index(0, AccountListModel::StateColumn);
        QVERIFY(model.data(state, Qt::DecorationRole).isNull());

        const QString limit = AccountListModel::eventRangeText(3, u"M"_s);
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setOfflineLimit(u"dav"_s, limit);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(model.data(model.index(0, 0), AccountListModel::OfflineLimitRole).toString(), limit);
        QCOMPARE(model.data(state, Qt::ToolTipRole).toString(), u"Ready\n"_s + limit);
        QVERIFY(!model.data(state, Qt::DecorationRole).isNull());
        model.setOfflineLimit(u"dav"_s, limit);
        QCOMPARE(changed.count(), 1);

        dav.status = AccountRecord::Status::Syncing;
        model.updateAccount(dav);
        QCOMPARE(model.offlineLimit(u"dav"_s), limit);

        model.setOfflineLimit(u"dav"_s, QString());
        QVERIFY(model.data(model.index(0, 0), AccountListModel::OfflineLimitRole).toString().isEmpty());
        QCOMPARE(model.data(state, Qt::ToolTipRole).toString(), u"Ready"_s);

        model.setOfflineLimit(u"dav"_s, limit);
        model.removeAccount(u"dav"_s);
        QVERIFY(model.offlineLimit(u"dav"_s).isEmpty());
    }

    void actionsFollowTheAccountState()
    {
        using Action = AccountListModel::Action;
        AccountRecord record = account(u"a"_s, u"A"_s, {u"message/rfc822"_s});
        QCOMPARE(AccountListModel::availableActions(record), Action::Sync | Action::ToggleOnline | Action::Configure | Action::Remove | Action::Rename);
        QCOMPARE(AccountListModel::toggleOnlineText(record), u"Work Offline"_s);

        // Offline: no sync, but it can go online again.
        record.online = false;
        QCOMPARE(AccountListModel::availableActions(record), Action::ToggleOnline | Action::Configure | Action::Remove | Action::Rename);
        QCOMPARE(AccountListModel::toggleOnlineText(record), u"Work Online"_s);

        // A problem leaves every action available, so it can be retried or fixed.
        record.online = true;
        record.status = AccountRecord::Status::NeedsAttention;
        QCOMPARE(AccountListModel::availableActions(record), Action::Sync | Action::ToggleOnline | Action::Configure | Action::Remove | Action::Rename);

        // Not set up yet: its settings, or removing it.
        record.status = AccountRecord::Status::NotSetUp;
        QCOMPARE(AccountListModel::availableActions(record), Action::Configure | Action::Remove | Action::Rename);

        record.configurable = false;
        QCOMPARE(AccountListModel::availableActions(record), AccountListModel::Actions(Action::Remove | Action::Rename));

        // An account the app needs, such as Local Folders, cannot be removed.
        record.essential = true;
        QCOMPARE(AccountListModel::availableActions(record), AccountListModel::Actions());
    }

    void removalQuestionNamesTheAccountAndWhatIsLost()
    {
        const AccountRecord record = account(u"dav"_s, u"Radicale"_s, {u"text/calendar"_s, u"text/directory"_s});
        const QString question = AccountListModel::removalQuestion(record);
        QVERIFY(question.contains(u"Radicale"_s));
        QVERIFY(question.contains(u"Calendar, Contacts, Tasks"_s));
        QVERIFY(question.contains(u"not been sent"_s));
        QVERIFY(question.contains(u"Nothing on the server"_s));
    }

    void accountColorsShowAsTheNameIcon()
    {
        AccountListModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        AccountRecord record = account(u"imap"_s, u"Work"_s, {u"message/rfc822"_s});
        model.setAccounts({record});
        const QModelIndex name = model.index(0, AccountListModel::NameColumn);
        QVERIFY(!name.data(AccountListModel::AccountColorRole).value<QColor>().isValid());

        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setAccountColor(u"imap"_s, QColor(0x27, 0xae, 0x60));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(name.data(AccountListModel::AccountColorRole).value<QColor>(), QColor(0x27, 0xae, 0x60));
        QVERIFY(!name.data(Qt::DecorationRole).value<QIcon>().isNull());
        model.setAccountColor(u"imap"_s, QColor(0x27, 0xae, 0x60));
        QCOMPARE(changed.count(), 1);

        // Survives updates of the account's details, and None clears it.
        record.status = AccountRecord::Status::Syncing;
        model.updateAccount(record);
        QCOMPARE(name.data(AccountListModel::AccountColorRole).value<QColor>(), QColor(0x27, 0xae, 0x60));
        model.setAccountColor(u"imap"_s, QColor());
        QVERIFY(!name.data(AccountListModel::AccountColorRole).value<QColor>().isValid());
    }

    void waitingChangesShowInTheState()
    {
        AccountListModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        AccountRecord record = account(u"imap"_s, u"Work"_s, {u"message/rfc822"_s});
        record.online = false;
        model.setAccounts({record});
        const QModelIndex state = model.index(0, AccountListModel::StateColumn);
        QCOMPARE(state.data().toString(), u"Offline"_s);
        QVERIFY(AccountListModel::pendingChangesText(0).isEmpty());

        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setPendingChanges(u"imap"_s, 3);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(state.data().toString(), u"Offline · 3 changes waiting"_s);
        QCOMPARE(state.data(AccountListModel::PendingChangesRole).toLongLong(), 3);
        QVERIFY(state.data(Qt::ToolTipRole).toString().contains(u"sent in order"_s));
        model.setPendingChanges(u"imap"_s, 3);
        QCOMPARE(changed.count(), 1);

        model.setPendingChanges(u"imap"_s, 1);
        QCOMPARE(state.data().toString(), u"Offline · 1 change waiting"_s);
        model.setPendingChanges(u"imap"_s, 0);
        QCOMPARE(state.data().toString(), u"Offline"_s);
    }

    void conflictsShowInTheState()
    {
        AccountListModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        AccountRecord record = account(u"dav"_s, u"Home"_s, {u"text/calendar"_s});
        record.online = false;
        model.setAccounts({record});
        const QModelIndex state = model.index(0, AccountListModel::StateColumn);
        QVERIFY(AccountListModel::conflictsText(0).isEmpty());
        QVERIFY(AccountListModel::conflictsReport({}).isEmpty());

        const QDateTime nine(QDate(2026, 12, 22), QTime(9, 0), QTimeZone::UTC);
        const QList<KMail::ConflictReport::Conflict> conflicts = {
            {u"dav"_s, u"Lunch"_s, nine, true},
            {u"dav"_s, u"Lunch"_s, nine.addSecs(60), true},
            {u"dav"_s, QString(), nine.addSecs(120), true},
        };
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setConflicts(u"dav"_s, conflicts);
        QCOMPARE(changed.count(), 1);
        model.setConflicts(u"dav"_s, conflicts);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(model.conflicts(u"dav"_s), conflicts);
        QCOMPARE(state.data(AccountListModel::ConflictsRole).toInt(), 3);
        QCOMPARE(state.data().toString(), u"Offline · 3 conflicts"_s);
        model.setPendingChanges(u"dav"_s, 2);
        QCOMPARE(state.data().toString(), u"Offline · 2 changes waiting · 3 conflicts"_s);
        // Each title once, and both versions kept.
        const QString report = state.data(Qt::ToolTipRole).toString();
        QVERIFY(report.contains(u"Changed here and on the server: “Lunch”, an item without a title."_s));
        QVERIFY(report.contains(u"kept as conflict copies"_s));

        QVERIFY(AccountListModel::conflictsReport({{u"dav"_s, u"Call"_s, nine, false}}).contains(u"could not be kept"_s));

        model.setConflicts(u"dav"_s, {});
        QCOMPARE(state.data(AccountListModel::ConflictsRole).toInt(), 0);
        QCOMPARE(state.data().toString(), u"Offline · 2 changes waiting"_s);
    }

    void accountAtReturnsTheRecord()
    {
        AccountListModel model;
        model.setAccounts({account(u"a"_s, u"A"_s, {u"message/rfc822"_s}), account(u"b"_s, u"B"_s, {u"text/directory"_s})});
        QCOMPARE(model.accountAt(1).identifier, u"b"_s);
        QCOMPARE(model.accountAt(model.rowOf(u"a"_s)).name, u"A"_s);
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

    void stateShowsProgressAndRefusedSignIn()
    {
        AccountRecord record = account(u"a"_s, u"A"_s, {u"message/rfc822"_s});
        record.status = AccountRecord::Status::Syncing;
        record.progress = 45;
        QCOMPARE(AccountListModel::stateText(record), u"Syncing 45%"_s);
        record.progress = -1;
        QCOMPARE(AccountListModel::stateText(record), u"Syncing"_s);

        // A refused sign-in comes first, also while offline.
        record.status = AccountRecord::Status::NeedsAttention;
        record.online = false;
        record.signInNeeded = true;
        QCOMPARE(AccountListModel::stateText(record), u"Needs sign-in"_s);

        AccountListModel model;
        model.setAccounts({record});
        QVERIFY(model.data(model.index(0, AccountListModel::StateColumn), Qt::ToolTipRole).toString().contains(u"did not accept"_s));
    }

    void lastSyncedHasItsColumn()
    {
        AccountListModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setAccounts({account(u"a"_s, u"A"_s, {u"message/rfc822"_s}), account(u"b"_s, u"B"_s, {u"text/directory"_s})});
        QCOMPARE(model.headerData(AccountListModel::LastSyncedColumn, Qt::Horizontal).toString(), u"Last Synced"_s);
        QVERIFY(display(model, 0, AccountListModel::LastSyncedColumn).isEmpty());
        QVERIFY(!model.data(model.index(0, AccountListModel::LastSyncedColumn), Qt::ToolTipRole).isValid());

        const QDateTime earlier = QDateTime::currentDateTime().addDays(-3);
        const QDateTime later = QDateTime::currentDateTime();
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setLastSynced(u"a"_s, later);
        model.setLastSynced(u"b"_s, earlier);
        QCOMPARE(changed.count(), 2);
        model.setLastSynced(u"a"_s, later);
        QCOMPARE(changed.count(), 2);

        QCOMPARE(display(model, 0, AccountListModel::LastSyncedColumn), QLocale().toString(later.time(), QLocale::ShortFormat));
        QCOMPARE(display(model, 1, AccountListModel::LastSyncedColumn), QLocale().toString(earlier.date(), QLocale::ShortFormat));
        QVERIFY(model.data(model.index(0, AccountListModel::LastSyncedColumn), Qt::ToolTipRole).toString().startsWith(u"Last synced "_s));
        QCOMPARE(model.data(model.index(1, AccountListModel::NameColumn), AccountListModel::LastSyncedRole).toDateTime(), earlier);

        // The column sorts by time; the others by their text.
        QCOMPARE(model.data(model.index(1, AccountListModel::LastSyncedColumn), AccountListModel::SortRole).toDateTime(), earlier);
        QCOMPARE(model.data(model.index(1, AccountListModel::NameColumn), AccountListModel::SortRole).toString(), u"B"_s);
        QSortFilterProxyModel sorted;
        sorted.setSourceModel(&model);
        sorted.setSortRole(AccountListModel::SortRole);
        sorted.sort(AccountListModel::LastSyncedColumn, Qt::AscendingOrder);
        QCOMPARE(sorted.index(0, AccountListModel::NameColumn).data().toString(), u"B"_s);

        model.setLastSynced(u"a"_s, {});
        QVERIFY(display(model, 0, AccountListModel::LastSyncedColumn).isEmpty());
        model.removeAccount(u"b"_s);
        model.updateAccount(account(u"b"_s, u"B"_s, {u"text/directory"_s}));
        QVERIFY(display(model, 1, AccountListModel::LastSyncedColumn).isEmpty());
    }
};

QTEST_MAIN(AccountListModelTest)

#include "accountlistmodeltest.moc"
