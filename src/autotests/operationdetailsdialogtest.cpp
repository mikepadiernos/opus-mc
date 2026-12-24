/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../operations/operationdetailsdialog.h"
#include "../operations/operationlog.h"

#include <QApplication>
#include <QClipboard>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using KMail::Operation;
using KMail::OperationDetailsDialog;
using KMail::OperationLog;

namespace
{
const QDateTime start = QDateTime(QDate(2026, 12, 24), QTime(9, 0), QTimeZone::UTC);

QString valueOf(const OperationDetailsDialog &dialog, const QString &label)
{
    const auto form = dialog.findChild<QFormLayout *>(u"operationDetailsForm"_s);
    for (int row = 0; form && row < form->rowCount(); ++row) {
        auto name = qobject_cast<QLabel *>(form->itemAt(row, QFormLayout::LabelRole)->widget());
        auto value = qobject_cast<QLabel *>(form->itemAt(row, QFormLayout::FieldRole)->widget());
        if (name && value && name->text() == label) {
            return value->text();
        }
    }
    return {};
}
}

/** The details window of one background job (#417). */
class OperationDetailsDialogTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void showsTheSelectedJob()
    {
        OperationLog log;
        log.started(u"imap_0"_s, u"Work"_s, u"imap_0"_s, Operation::Kind::Sync, start);
        log.started(u"Sender"_s, u"Sending messages"_s, u"dispatcher"_s, Operation::Kind::Send, start.addSecs(5));
        // The newest job is the first row, so row 1 is the sync.
        OperationDetailsDialog dialog(&log, 1, [](const QString &account) {
            return account == u"imap_0"_s ? u"Work account"_s : QString();
        });
        QCOMPARE(valueOf(dialog, u"Operation:"_s), u"Work"_s);
        QCOMPARE(valueOf(dialog, u"Account:"_s), u"Work account"_s);
        QVERIFY(dialog.isListed());
    }

    void followsTheJob()
    {
        OperationLog log;
        log.started(u"imap_0"_s, u"Work"_s, u"imap_0"_s, Operation::Kind::Sync, start);
        OperationDetailsDialog dialog(&log, 0, {});
        // A newer job moves the sync down a row; the window keeps showing the sync.
        log.started(u"Sender"_s, u"Sending messages"_s, u"dispatcher"_s, Operation::Kind::Send, start.addSecs(5));
        log.failed(u"imap_0"_s, u"Work"_s, u"Authentication failed"_s, start.addSecs(10));
        QCOMPARE(valueOf(dialog, u"Operation:"_s), u"Work"_s);
        QCOMPARE(valueOf(dialog, u"Error:"_s), u"Authentication failed"_s);
        QCOMPARE(valueOf(dialog, u"State:"_s), OperationLog::stateText(Operation::State::Failed));
    }

    void keepsTheLastDetailsOnceRemoved()
    {
        OperationLog log;
        log.started(u"imap_0"_s, u"Work"_s, u"imap_0"_s, Operation::Kind::Sync, start);
        log.failed(u"imap_0"_s, u"Work"_s, u"Authentication failed"_s, start.addSecs(10));
        OperationDetailsDialog dialog(&log, 0, {});
        auto gone = dialog.findChild<QLabel *>(u"operationGone"_s);
        QVERIFY(gone);
        QVERIFY(gone->isHidden());
        log.dismiss(0);
        QVERIFY(!dialog.isListed());
        QVERIFY(!gone->isHidden());
        QCOMPARE(valueOf(dialog, u"Error:"_s), u"Authentication failed"_s);
    }

    void copiesTheDetails()
    {
        OperationLog log;
        log.started(u"imap_0"_s, u"Work"_s, u"imap_0"_s, Operation::Kind::Sync, start);
        log.failed(u"imap_0"_s, u"Work"_s, u"Authentication failed"_s, start.addSecs(10));
        OperationDetailsDialog dialog(&log, 0, {});
        QVERIFY(dialog.text().contains(u"Operation: Work"_s));
        QVERIFY(dialog.text().contains(u"Error: Authentication failed"_s));
        auto copy = dialog.findChild<QPushButton *>(u"copyDetails"_s);
        QVERIFY(copy);
        copy->click();
        QCOMPARE(QApplication::clipboard()->text(), dialog.text());
    }

    void noRowShowsNothing()
    {
        OperationLog log;
        OperationDetailsDialog dialog(&log, -1, {});
        QVERIFY(!dialog.isListed());
        QVERIFY(dialog.text().isEmpty());
    }
};

QTEST_MAIN(OperationDetailsDialogTest)
#include "operationdetailsdialogtest.moc"
