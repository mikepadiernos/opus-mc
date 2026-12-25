/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../accounts/changejournal.h"

#include <QBuffer>
#include <QDataStream>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

namespace
{
/** A journal header as Akonadi writes it: the count and format version, then how many were replayed. */
QByteArray header(quint64 count, quint64 version, std::optional<quint64> replayed)
{
    QByteArray data;
    QDataStream stream(&data, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_4_6);
    stream << (count | (version << 32));
    if (replayed) {
        stream << *replayed;
    }
    // A change record follows; its content does not matter here.
    stream << QByteArray("session") << 1;
    return data;
}

std::optional<qint64> read(const QByteArray &data)
{
    QBuffer buffer;
    buffer.setData(data);
    buffer.open(QIODevice::ReadOnly);
    return KMail::ChangeJournal::pendingChanges(buffer);
}
} // namespace

class ChangeJournalTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void countsChangesNotReplayedYet()
    {
        QCOMPARE(read(header(5, 10, 2)), std::optional<qint64>(3));
        QCOMPARE(read(header(5, 10, 5)), std::optional<qint64>(0));
        QCOMPARE(read(header(0, 10, 0)), std::optional<qint64>(0));
        // The first format had no replayed count.
        QCOMPARE(read(header(4, 0, std::nullopt)), std::optional<qint64>(4));
    }

    void unreadableHeadersAreUnknown()
    {
        QCOMPARE(read(QByteArray("abc")), std::nullopt);
        QCOMPARE(read(header(2, 10, 7)), std::nullopt);
    }

    void missingOrEmptyFilesHaveNothingWaiting()
    {
        QTemporaryDir directory;
        QCOMPARE(KMail::ChangeJournal::pendingChanges(directory.filePath(u"missing_changes.dat"_s)), std::optional<qint64>(0));
        QFile empty(directory.filePath(u"empty_changes.dat"_s));
        QVERIFY(empty.open(QIODevice::WriteOnly));
        empty.close();
        QCOMPARE(KMail::ChangeJournal::pendingChanges(empty.fileName()), std::optional<qint64>(0));
        QFile journal(directory.filePath(u"resource_changes.dat"_s));
        QVERIFY(journal.open(QIODevice::WriteOnly));
        journal.write(header(3, 10, 1));
        journal.close();
        QCOMPARE(KMail::ChangeJournal::pendingChanges(journal.fileName()), std::optional<qint64>(2));
    }
};

QTEST_GUILESS_MAIN(ChangeJournalTest)

#include "changejournaltest.moc"
