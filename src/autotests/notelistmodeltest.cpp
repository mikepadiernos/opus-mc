/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../notes/notelistmodel.h"
#include "notefiles.h"

#include <Akonadi/Collection>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/Item>

#include <QAbstractItemModelTester>
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using KMail::NoteListModel;

class NoteListModelTest : public QObject
{
    Q_OBJECT
private:
    static QStandardItem *note(const QString &remoteId, const QByteArray &content, int minutes)
    {
        static Akonadi::Item::Id nextId = 1;
        Akonadi::Item item{QString(OpusMC::Notes::noteMimeType)};
        item.setId(nextId++);
        item.setRemoteId(remoteId);
        item.setPayloadFromData(content);
        item.setModificationTime(QDateTime(QDate(2026, 12, 22), QTime(9, 0), QTimeZone::UTC).addSecs(minutes * 60));
        auto row = new QStandardItem(remoteId);
        row->setData(QVariant::fromValue(item), Akonadi::EntityTreeModel::ItemRole);
        return row;
    }

    static QStringList titles(const QAbstractItemModel &model)
    {
        QStringList found;
        for (int row = 0; row < model.rowCount(); ++row) {
            found.append(model.index(row, 0).data().toString());
        }
        return found;
    }

private Q_SLOTS:
    void pinnedViewsListFavoritesAndRecentNotes()
    {
        QStandardItemModel source;
        source.appendRow(note(u"Old.md"_s, "# Old\nLong ago", -60 * 24 * 30));
        source.appendRow(note(u"Fresh.md"_s, "# Fresh\nThis week", 0));
        source.appendRow(note(u"Starred.md"_s, "# Starred\nKept", -60 * 24 * 20));
        const auto idOf = [&source](int row) {
            return source.item(row)->data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>().id();
        };
        using Pinned = NoteListModel::Pinned;
        const QDate today(2026, 12, 24);

        NoteListModel model;
        model.setSourceModel(&source);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setToday(today);
        QCOMPARE(model.pinned(), Pinned::None);
        QCOMPARE(model.rowCount(), 3);

        // Favorites show a star.
        model.setFavorites({idOf(2)});
        QCOMPARE(model.favorites(), QSet<qint64>{idOf(2)});
        for (int row = 0; row < model.rowCount(); ++row) {
            const bool starred = model.index(row, 0).data().toString() == u"Starred"_s;
            QCOMPARE(model.index(row, 0).data(Qt::DecorationRole).isValid(), starred);
        }

        model.setPinned(Pinned::Favorites);
        QCOMPARE(titles(model), QStringList{u"Starred"_s});
        model.setPinned(Pinned::Recent);
        QCOMPARE(titles(model), QStringList{u"Fresh"_s});
        // The search still applies.
        model.setSearchText(u"nothing like it"_s);
        QCOMPARE(model.rowCount(), 0);
        model.setSearchText(QString());
        model.setPinned(Pinned::None);
        QCOMPARE(model.rowCount(), 3);

        QCOMPARE(NoteListModel::count(&source, Pinned::None, {idOf(2)}, today), 3);
        QCOMPARE(NoteListModel::count(&source, Pinned::Favorites, {idOf(2), 999}, today), 1);
        QCOMPARE(NoteListModel::count(&source, Pinned::Recent, {}, today), 1);
        QCOMPARE(NoteListModel::count(nullptr, Pinned::None, {}, today), 0);
    }

    void journalListsDailyNotesByDay()
    {
        QStandardItemModel source;
        // Changed in another order than their days.
        source.appendRow(note(u"Journal/2026-12-20.md"_s, "# 2026-12-20\nSunday", 50));
        source.appendRow(note(u"Journal/2026-12-22.md"_s, "# 2026-12-22\nTuesday", 10));
        source.appendRow(note(u"Journal/2026-12-21.md"_s, "# 2026-12-21\nMonday", 30));
        source.appendRow(note(u"Plan.md"_s, "# Plan\nNot a day", 60));
        source.appendRow(note(u"Notes from 2026-12-21.md"_s, "# 2026-12-21 meeting\nNot a daily note", 70));

        NoteListModel model;
        model.setSourceModel(&source);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setPinned(NoteListModel::Pinned::Journal);
        QCOMPARE(titles(model), (QStringList{u"2026-12-22"_s, u"2026-12-21"_s, u"2026-12-20"_s}));
        QCOMPARE(NoteListModel::count(&source, NoteListModel::Pinned::Journal, {}, QDate(2026, 12, 24)), 3);
        model.setPinned(NoteListModel::Pinned::None);
        QCOMPARE(model.rowCount(), 5);
        QCOMPARE(titles(model).constFirst(), u"2026-12-21 meeting"_s);
    }

    void listsNotesNewestFirstByTitle()
    {
        QStandardItemModel source;
        source.appendRow(note(u"Shopping.md"_s, "# Shopping\nMilk and bread", 10));
        source.appendRow(note(u"Projects/Plan.md"_s, "No heading here", 30));
        source.appendRow(note(u"Ideas.md"_s, "---\ntags: x\n---\n# Ideas\nA search engine", 20));
        // Rows that are not notes, such as folders, are left out.
        auto folder = new QStandardItem(u"Folder"_s);
        folder->setData(QVariant::fromValue(Akonadi::Collection(7)), Akonadi::EntityTreeModel::CollectionRole);
        source.appendRow(folder);

        NoteListModel model;
        model.setSourceModel(&source);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QCOMPARE(titles(model), (QStringList{u"Plan"_s, u"Ideas"_s, u"Shopping"_s}));
        QVERIFY(model.index(0, 0).data(Qt::ToolTipRole).toString().startsWith(u"Plan\n"_s));

        model.setSearchText(u"BREAD"_s);
        QCOMPARE(titles(model), QStringList{u"Shopping"_s});
        model.setSearchText(u"idea"_s);
        QCOMPARE(titles(model), QStringList{u"Ideas"_s});
        model.setSearchText(u"  "_s);
        QCOMPARE(model.rowCount(), 3);
    }

    void filtersByTag()
    {
        QStandardItemModel source;
        source.appendRow(note(u"Plan.md"_s, "# Plan\n#project/opus and #home", 10));
        source.appendRow(note(u"Fm.md"_s, "---\ntags: [project/fm]\n---\n# Files\nA search", 20));
        source.appendRow(note(u"Untagged.md"_s, "# Untagged\nA search", 30));

        NoteListModel model;
        model.setSourceModel(&source);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setTag(u"project"_s);
        QCOMPARE(model.tag(), u"project"_s);
        QCOMPARE(titles(model), (QStringList{u"Files"_s, u"Plan"_s}));
        model.setTag(u"Project/Opus"_s);
        QCOMPARE(titles(model), QStringList{u"Plan"_s});
        // Search narrows the tag's notes.
        model.setTag(u"project"_s);
        model.setSearchText(u"search"_s);
        QCOMPARE(titles(model), QStringList{u"Files"_s});
        model.setTag(QString());
        QCOMPARE(titles(model), (QStringList{u"Untagged"_s, u"Files"_s}));

        // The note being edited stays while an edit removes its tag.
        model.setSearchText(QString());
        model.setTag(u"home"_s);
        QCOMPARE(titles(model), QStringList{u"Plan"_s});
        const QModelIndex plan = model.mapToSource(model.index(0, 0));
        const auto original = plan.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
        model.keepVisible(original.id());
        Akonadi::Item edited{QString(OpusMC::Notes::noteMimeType)};
        edited.setId(original.id());
        edited.setRemoteId(original.remoteId());
        edited.setModificationTime(original.modificationTime());
        edited.setPayloadFromData("# Plan\nNo tags now");
        // Items compare by id, so the old one goes first, unannounced, as the model would replace it.
        QStandardItem *row = source.itemFromIndex(plan);
        {
            const QSignalBlocker blocker(&source);
            row->setData(QVariant(), Akonadi::EntityTreeModel::ItemRole);
        }
        row->setData(QVariant::fromValue(edited), Akonadi::EntityTreeModel::ItemRole);
        QCOMPARE(titles(model), QStringList{u"Plan"_s});
        model.setTag(u"project"_s);
        model.setTag(u"home"_s);
        QCOMPARE(model.rowCount(), 0);
    }

    void filtersWithTheFilter()
    {
        QStandardItemModel source;
        source.appendRow(note(u"Plan.md"_s, "# Plan\n#project/opus #home\n- [ ] Call Ada", 10));
        source.appendRow(note(u"Home.md"_s, "# Home\n#home\nSee [[Plan]]", 20));
        source.appendRow(note(u"Done.md"_s, "# Done\n#project\n- [x] Called", 30));

        NoteListModel model;
        model.setSourceModel(&source);
        KMail::NoteFilter filter;
        filter.tags = {u"project"_s, u"home"_s};
        model.setFilter(filter);
        QCOMPARE(model.filter(), filter);
        QCOMPARE(titles(model), QStringList{u"Plan"_s});
        filter.matchAll = false;
        model.setFilter(filter);
        QCOMPARE(titles(model), (QStringList{u"Done"_s, u"Home"_s, u"Plan"_s}));
        // With the Tags list's tag and the search too.
        model.setTag(u"home"_s);
        QCOMPARE(titles(model), (QStringList{u"Home"_s, u"Plan"_s}));
        model.setSearchText(u"Ada"_s);
        QCOMPARE(titles(model), QStringList{u"Plan"_s});
        model.setSearchText(QString());
        model.setTag(QString());
        filter = {};
        filter.openTasks = true;
        model.setFilter(filter);
        QCOMPARE(titles(model), QStringList{u"Plan"_s});
        filter.openTasks = false;
        filter.links = true;
        model.setFilter(filter);
        QCOMPARE(titles(model), QStringList{u"Home"_s});
        model.setFilter({});
        QCOMPARE(model.rowCount(), 3);
    }
};

QTEST_GUILESS_MAIN(NoteListModelTest)

#include "notelistmodeltest.moc"
