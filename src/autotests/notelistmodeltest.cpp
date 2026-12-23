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
};

QTEST_GUILESS_MAIN(NoteListModelTest)

#include "notelistmodeltest.moc"
