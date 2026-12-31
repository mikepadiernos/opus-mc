/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../dialog/archivefoldernotice.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::ArchiveFolderNotice::Source;

class ArchiveFolderNoticeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void localFolderHasNoWarning()
    {
        QVERIFY(KMail::ArchiveFolderNotice::warning(Source{}).isEmpty());
        // Online alone does not matter: a local folder has no server to miss.
        QVERIFY(KMail::ArchiveFolderNotice::warning(Source{.onServer = false, .online = true}).isEmpty());
    }

    void onlineServerFolderSaysNewMailIsLeftOut()
    {
        const QString text = KMail::ArchiveFolderNotice::warning(Source{.onServer = true, .online = true});
        QVERIFY(text.contains(u"not archived"_s));
        QVERIFY(text.contains(u"check it for new mail first"_s));
        QVERIFY(text.contains(u"downloaded while archiving"_s));
        QVERIFY(!text.contains(u"offline"_s));
    }

    void offlineServerFolderSaysArchivingMayStop()
    {
        const QString text = KMail::ArchiveFolderNotice::warning(Source{.onServer = true, .online = false});
        QVERIFY(text.contains(u"offline"_s));
        QVERIFY(text.contains(u"not archived"_s));
        QVERIFY(text.contains(u"stops with an error and deletes nothing"_s));
        QVERIFY(!text.contains(u"downloaded"_s));
    }

    void deleteQuestionNamesTheFolder()
    {
        const QString local = KMail::ArchiveFolderNotice::deleteQuestion(u"Projects"_s, Source{});
        QVERIFY(local.contains(u"\"Projects\" and all its subfolders"_s));
        QVERIFY(local.contains(u"only in the archive"_s));
        QVERIFY(!local.contains(u"server"_s));
    }

    void deleteQuestionForServerFolderSaysTheServerCopyGoes()
    {
        const QString text = KMail::ArchiveFolderNotice::deleteQuestion(u"Projects"_s, Source{.onServer = true, .online = true});
        QVERIFY(text.contains(u"\"Projects\""_s));
        QVERIFY(text.contains(u"also deleted on the mail server"_s));
        QVERIFY(text.contains(u"not in the archive"_s));
    }
};

QTEST_GUILESS_MAIN(ArchiveFolderNoticeTest)

#include "archivefoldernoticetest.moc"
