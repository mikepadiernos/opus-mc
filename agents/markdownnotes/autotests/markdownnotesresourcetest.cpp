/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notefiles.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ItemCreateJob>
#include <Akonadi/ItemDeleteJob>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <Akonadi/ServerManager>
#include <akonadi/qtest_akonadi.h>

#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr int timeoutMs = 30000;

bool writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.write(content);
    return true;
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
}

class MarkdownNotesResourceTest : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir mVault;
    Akonadi::AgentInstance mInstance;

    Akonadi::Collection::List collections()
    {
        auto job = new Akonadi::CollectionFetchJob(Akonadi::Collection::root(), Akonadi::CollectionFetchJob::Recursive, this);
        job->fetchScope().setResource(mInstance.identifier());
        return job->exec() ? job->collections() : Akonadi::Collection::List();
    }

    QString collectionNames()
    {
        QStringList names;
        const auto all = collections();
        for (const Akonadi::Collection &collection : all) {
            names.append(collection.name() + u'=' + collection.remoteId());
        }
        return names.join(u", "_s);
    }

    Akonadi::Collection collectionNamed(const QString &name)
    {
        const auto all = collections();
        for (const Akonadi::Collection &collection : all) {
            if (collection.name() == name) {
                return collection;
            }
        }
        return {};
    }

    /** The note whose content contains @p text, in any folder. */
    Akonadi::Item noteContaining(const QByteArray &text)
    {
        const auto all = collections();
        for (const Akonadi::Collection &collection : all) {
            auto job = new Akonadi::ItemFetchJob(collection, this);
            job->fetchScope().fetchFullPayload(true);
            if (!job->exec()) {
                continue;
            }
            const auto items = job->items();
            for (const Akonadi::Item &item : items) {
                if (item.hasPayload() && item.payloadData().contains(text)) {
                    return item;
                }
            }
        }
        return {};
    }

    int noteCount()
    {
        int count = 0;
        const auto all = collections();
        for (const Akonadi::Collection &collection : all) {
            auto job = new Akonadi::ItemFetchJob(collection, this);
            if (job->exec()) {
                count += job->items().size();
            }
        }
        return count;
    }

private Q_SLOTS:
    void initTestCase()
    {
        AkonadiTest::checkTestIsIsolated();
        QVERIFY(mVault.isValid());
        QVERIFY(writeFile(mVault.filePath(u"Welcome.md"_s), "# Welcome\nHello from the folder.\n"));
        QVERIFY(QDir(mVault.path()).mkpath(u"Projects"_s));
        QVERIFY(writeFile(mVault.filePath(u"Projects/Plan.md"_s), "# Plan\nFirst draft.\n"));
        QVERIFY(QDir(mVault.path()).mkpath(u".obsidian"_s));
        QVERIFY(writeFile(mVault.filePath(u".obsidian/workspace.md"_s), "not a note"));
        QVERIFY(writeFile(mVault.filePath(u"picture.png"_s), "not a note"));

        auto create = new Akonadi::AgentInstanceCreateJob(u"akonadi_opusmc_markdown_notes_resource"_s, this);
        AKVERIFYEXEC(create);
        mInstance = create->instance();
        const QString service = Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, mInstance.identifier());
        QDBusInterface notes(service, u"/MarkdownNotes"_s, u"org.kde.opusmc.MarkdownNotes"_s);
        QTRY_VERIFY_WITH_TIMEOUT(notes.isValid(), timeoutMs);
        const QDBusReply<void> reply = notes.call(u"setVaultPath"_s, mVault.path());
        QVERIFY2(reply.isValid(), qPrintable(reply.error().message()));
        const QDBusReply<QString> path = notes.call(u"vaultPath"_s);
        QCOMPARE(path.value(), QDir::cleanPath(mVault.path()));
    }

    void listsTheFolder()
    {
        QTRY_VERIFY2_WITH_TIMEOUT(collectionNamed(u"Projects"_s).isValid(), qPrintable(collectionNames()), timeoutMs);
        QTRY_COMPARE_WITH_TIMEOUT(collectionNamed(QFileInfo(mVault.path()).fileName()).remoteId(), u"/"_s, timeoutMs);
        QVERIFY(!collectionNamed(u".obsidian"_s).isValid());
        QTRY_VERIFY_WITH_TIMEOUT(noteContaining("Hello from the folder").isValid(), timeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(noteContaining("First draft").isValid(), timeoutMs);
        QCOMPARE(noteCount(), 2);
        QCOMPARE(noteContaining("First draft").remoteId(), u"Projects/Plan.md"_s);
    }

    void addsEditsAndDeletesNotes()
    {
        Akonadi::Collection root;
        const auto all = collections();
        for (const Akonadi::Collection &collection : all) {
            if (collection.remoteId() == u"/"_s) {
                root = collection;
            }
        }
        QVERIFY(root.isValid());
        Akonadi::Item note{QString(OpusMC::Notes::noteMimeType)};
        note.setPayloadFromData("# Shopping\nMilk\n");
        auto create = new Akonadi::ItemCreateJob(note, root, this);
        AKVERIFYEXEC(create);
        const QString file = mVault.filePath(u"Shopping.md"_s);
        QTRY_COMPARE_WITH_TIMEOUT(readFile(file), QByteArray("# Shopping\nMilk\n"), timeoutMs);

        Akonadi::Item added = noteContaining("Milk");
        QVERIFY(added.isValid());
        QTRY_VERIFY_WITH_TIMEOUT(!(added = noteContaining("Milk")).remoteRevision().isEmpty(), timeoutMs);
        added.setPayloadFromData("# Shopping\nMilk\nBread\n");
        auto modify = new Akonadi::ItemModifyJob(added, this);
        AKVERIFYEXEC(modify);
        QTRY_COMPARE_WITH_TIMEOUT(readFile(file), QByteArray("# Shopping\nMilk\nBread\n"), timeoutMs);

        auto remove = new Akonadi::ItemDeleteJob(noteContaining("Bread"), this);
        AKVERIFYEXEC(remove);
        QTRY_VERIFY_WITH_TIMEOUT(!QFileInfo::exists(file), timeoutMs);
    }

    void followsOtherPrograms()
    {
        QVERIFY(writeFile(mVault.filePath(u"Welcome.md"_s), "# Welcome\nEdited in another editor.\n"));
        QTRY_VERIFY_WITH_TIMEOUT(noteContaining("Edited in another editor").isValid(), timeoutMs);
        QVERIFY(writeFile(mVault.filePath(u"Projects/New from outside.md"_s), "# Outside\nAdded elsewhere.\n"));
        QTRY_VERIFY_WITH_TIMEOUT(noteContaining("Added elsewhere").isValid(), timeoutMs);
    }

    void conflictingChangesKeepBothVersions()
    {
        Akonadi::Item plan = noteContaining("First draft");
        QVERIFY(plan.isValid());

        // Offline, the change waits; meanwhile another program edits the file.
        mInstance.setIsOnline(false);
        QTRY_VERIFY_WITH_TIMEOUT(!Akonadi::AgentManager::self()->instance(mInstance.identifier()).isOnline(), timeoutMs);
        plan.setPayloadFromData("# Plan\nEdited here.\n");
        auto modify = new Akonadi::ItemModifyJob(plan, this);
        AKVERIFYEXEC(modify);
        QVERIFY(writeFile(mVault.filePath(u"Projects/Plan.md"_s), "# Plan\nEdited by another program, longer.\n"));

        mInstance.setIsOnline(true);
        const QString copy = mVault.filePath(u"Projects/Plan (conflict copy).md"_s);
        QTRY_COMPARE_WITH_TIMEOUT(readFile(copy), QByteArray("# Plan\nEdited here.\n"), timeoutMs);
        QCOMPARE(readFile(mVault.filePath(u"Projects/Plan.md"_s)), QByteArray("# Plan\nEdited by another program, longer.\n"));
        QTRY_VERIFY_WITH_TIMEOUT(noteContaining("Edited by another program").isValid(), timeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(noteContaining("Edited here.").isValid(), timeoutMs);
        QVERIFY(noteContaining("Edited here.").id() != noteContaining("Edited by another program").id());
    }
};

QTEST_AKONADIMAIN(MarkdownNotesResourceTest)

#include "markdownnotesresourcetest.moc"
