/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

/*
 * Opt-in check against a real Nextcloud Notes server. It is skipped unless
 * OPUS_MC_NEXTCLOUD_URL, OPUS_MC_NEXTCLOUD_USER, and OPUS_MC_NEXTCLOUD_PASSWORD
 * (an app password) are set, so CI never runs it. Reading is all it does
 * unless OPUS_MC_NEXTCLOUD_ALLOW_WRITES=1; then it creates one note in an
 * "Opus MC test" category, changes it, and deletes it afterwards, also when a
 * check fails. Credentials and note contents are never printed.
 */

#include "../nextcloudnotesclient.h"

#include <QDateTime>
#include <QSet>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::NextcloudNotes;

namespace
{
constexpr int waitMs = 120000;

template<typename Call>
bool run(Call call)
{
    bool called = false;
    call([&called]() {
        called = true;
    });
    return QTest::qWaitFor(
        [&called]() {
            return called;
        },
        waitMs);
}
} // namespace

class NextcloudNotesLiveTest : public QObject
{
    Q_OBJECT
private:
    std::unique_ptr<Client> mClient;
    bool mWrites = false;
    QList<Note> mNotes;
    qint64 mTestNote = 0;

    std::pair<Error, QList<Note>> list(const QDateTime &prunedBefore, bool withContent)
    {
        std::pair<Error, QList<Note>> result{{Error::Kind::Unreachable, 0, u"no answer"_s}, {}};
        run([&](auto finished) {
            mClient->notes(prunedBefore, withContent, [&result, finished](const Error &error, const QList<Note> &notes) {
                result = {error, notes};
                finished();
            });
        });
        return result;
    }

    std::pair<Error, Note> noteCall(const std::function<void(Client::NoteDone)> &call)
    {
        std::pair<Error, Note> result{{Error::Kind::Unreachable, 0, u"no answer"_s}, {}};
        run([&](auto finished) {
            call([&result, finished](const Error &error, const Note &note) {
                result = {error, note};
                finished();
            });
        });
        return result;
    }

private Q_SLOTS:
    void initTestCase()
    {
        const QString url = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_URL");
        const QString user = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_USER");
        const QString password = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_PASSWORD");
        if (url.isEmpty() || user.isEmpty() || password.isEmpty()) {
            QSKIP("Set OPUS_MC_NEXTCLOUD_URL, OPUS_MC_NEXTCLOUD_USER, and OPUS_MC_NEXTCLOUD_PASSWORD to check a real server.");
        }
        mWrites = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_ALLOW_WRITES") == "1"_L1;
        mClient = std::make_unique<Client>(Account{QUrl(url), user, password});
        mClient->setTimeoutSeconds(waitMs / 1000);
    }

    void settingsNameTheNotesFolder()
    {
        Settings settings;
        Error result{Error::Kind::Unreachable, 0, u"no answer"_s};
        QVERIFY(run([&](auto finished) {
            mClient->settings([&, finished](const Error &error, const Settings &value) {
                result = error;
                settings = value;
                finished();
            });
        }));
        QVERIFY2(!result, qPrintable(result.message));
        QVERIFY(!settings.notesPath.isEmpty());
        qInfo() << "Notes suffix" << settings.fileSuffix;
    }

    void notesListWithoutContent()
    {
        const auto [error, notes] = list({}, false);
        QVERIFY2(!error, qPrintable(error.message));
        mNotes = notes;
        QSet<qint64> ids;
        for (const Note &note : notes) {
            QVERIFY(note.id > 0);
            QVERIFY(!note.etag.isEmpty());
            QVERIFY(note.modified.isValid());
            QVERIFY(note.content.isEmpty());
            QVERIFY(!ids.contains(note.id));
            ids.insert(note.id);
        }
        qInfo() << "Notes" << notes.size();
    }

    void oneNoteDownloadsWithItsContent()
    {
        if (mNotes.isEmpty()) {
            QSKIP("The account has no notes.");
        }
        const Note listed = mNotes.constFirst();
        const auto [error, note] = noteCall([&](Client::NoteDone done) {
            mClient->note(listed.id, done);
        });
        QVERIFY2(!error, qPrintable(error.message));
        QCOMPARE(note.id, listed.id);
        QCOMPARE(note.etag, listed.etag);
        QCOMPARE(note.category, listed.category);
    }

    void unchangedNotesArePruned()
    {
        QDateTime newest;
        for (const Note &note : std::as_const(mNotes)) {
            newest = std::max(newest, note.modified);
        }
        if (!newest.isValid()) {
            QSKIP("The account has no notes.");
        }
        const auto [error, notes] = list(newest.addSecs(60), false);
        QVERIFY2(!error, qPrintable(error.message));
        QCOMPARE(notes.size(), mNotes.size());
        for (const Note &note : notes) {
            QVERIFY(note.pruned);
        }
    }

    void writesKeepNewerServerCopies()
    {
        if (!mWrites) {
            QSKIP("Set OPUS_MC_NEXTCLOUD_ALLOW_WRITES=1 to create, change, and delete a test note.");
        }
        Note draft;
        draft.content = u"# Opus MC test\n\nCreated by the live check."_s;
        draft.category = u"Opus MC test"_s;
        const auto [created, note] = noteCall([&](Client::NoteDone done) {
            mClient->createNote(draft, done);
        });
        QVERIFY2(!created, qPrintable(created.message));
        mTestNote = note.id;
        QCOMPARE(note.category, draft.category);

        Note changed = note;
        changed.content = draft.content + u"\n\nChanged."_s;
        const auto [updated, after] = noteCall([&](Client::NoteDone done) {
            mClient->updateNote(changed, done);
        });
        QVERIFY2(!updated, qPrintable(updated.message));
        QVERIFY(after.etag != note.etag);

        // The first version's ETag is stale now, so the server copy stays.
        Note stale = note;
        stale.content = u"# Overwritten"_s;
        const auto [conflict, ignored] = noteCall([&](Client::NoteDone done) {
            mClient->updateNote(stale, done);
        });
        Q_UNUSED(ignored)
        QCOMPARE(conflict.kind, Error::Kind::Conflict);
        const auto [read, current] = noteCall([&](Client::NoteDone done) {
            mClient->note(mTestNote, done);
        });
        QVERIFY2(!read, qPrintable(read.message));
        QCOMPARE(current.content, changed.content);
    }

    void cleanupTestCase()
    {
        if (!mClient || mTestNote <= 0) {
            return;
        }
        bool deleted = false;
        run([&](auto finished) {
            mClient->deleteNote(mTestNote, [&deleted, finished](const Error &error) {
                deleted = !error;
                finished();
            });
        });
        QVERIFY(deleted);
    }
};

QTEST_GUILESS_MAIN(NextcloudNotesLiveTest)
#include "nextcloudnoteslivetest.moc"
