/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../temporaryattachmentcleanup.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <sys/time.h>

using namespace Qt::Literals::StringLiterals;

namespace
{
/** Creates @p name in @p dir, a directory with a file inside when @p directory, last changed at @p when. */
QString make(const QDir &dir, const QString &name, bool directory, const QDateTime &when)
{
    const QString path = dir.filePath(name);
    QString file = path;
    if (directory) {
        dir.mkdir(name);
        file = path + u"/attachment.pdf"_s;
    }
    QFile out(file);
    if (out.open(QIODevice::WriteOnly)) {
        out.write("copy");
        out.close();
    }
    // The file first, since writing it changes its directory too.
    const timeval times[2] = {{static_cast<time_t>(when.toSecsSinceEpoch()), 0}, {static_cast<time_t>(when.toSecsSinceEpoch()), 0}};
    for (const QString &touched : {file, path}) {
        ::utimes(QFile::encodeName(touched).constData(), times);
    }
    return path;
}
} // namespace

class TemporaryAttachmentCleanupTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void removesOnlyOldCopiesOfThisApp()
    {
        QTemporaryDir temp;
        const QDir dir(temp.path());
        const QDateTime now = QDateTime::currentDateTime();
        const QDateTime old = now.addDays(-2);
        const QString oldDirectory = make(dir, u"kmail_messageviewer_AbC123.index.2:1"_s, true, old);
        const QString oldFile = make(dir, u"kmail_messageviewer_XyZ789"_s, false, old);
        const QString recent = make(dir, u"kmail_messageviewer_Recent.index.1"_s, true, now);
        const QString unrelated = make(dir, u"other_app_cache"_s, true, old);

        QCOMPARE(KMail::TemporaryAttachmentCleanup::removeStale(dir.path(), now.addDays(-1)), 2);
        QVERIFY(!QFileInfo::exists(oldDirectory));
        QVERIFY(!QFileInfo::exists(oldFile));
        QVERIFY(QFileInfo::exists(recent));
        QVERIFY(QFileInfo::exists(unrelated));

        // Nothing left to remove the second time.
        QCOMPARE(KMail::TemporaryAttachmentCleanup::removeStale(dir.path(), now.addDays(-1)), 0);
    }

    void missingDirectoryIsFine()
    {
        QCOMPARE(KMail::TemporaryAttachmentCleanup::removeStale(u"/nonexistent/opus-mc-test"_s, QDateTime::currentDateTime()), 0);
    }
};

QTEST_GUILESS_MAIN(TemporaryAttachmentCleanupTest)

#include "temporaryattachmentcleanuptest.moc"
