/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../searchdialog/searchfolderkind.h"
#include "../searchdialog/searchdescriptionattribute.h"

#include <Akonadi/PersistentSearchAttribute>

#include <QTest>

using KMail::SearchFolderKind::Kind;

class SearchFolderKindTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void plainFolderStartsANewSearch()
    {
        QCOMPARE(KMail::SearchFolderKind::of(Akonadi::Collection(7)), Kind::NotSearchFolder);
    }

    void searchFolderSavedHereIsEditable()
    {
        Akonadi::Collection collection(7);
        collection.attribute<Akonadi::PersistentSearchAttribute>(Akonadi::Collection::AddIfMissing);
        collection.attribute<Akonadi::SearchDescriptionAttribute>(Akonadi::Collection::AddIfMissing)->setDescription("rules");
        QCOMPARE(KMail::SearchFolderKind::of(collection), Kind::Editable);
    }

    void searchFolderWithoutStoredRulesIsForeign()
    {
        Akonadi::Collection collection(7);
        collection.attribute<Akonadi::PersistentSearchAttribute>(Akonadi::Collection::AddIfMissing)->setQueryString(QStringLiteral("{}"));
        QCOMPARE(KMail::SearchFolderKind::of(collection), Kind::Foreign);
    }

    void storedRulesWithoutAPersistentSearchAreNotASearchFolder()
    {
        Akonadi::Collection collection(7);
        collection.attribute<Akonadi::SearchDescriptionAttribute>(Akonadi::Collection::AddIfMissing)->setDescription("rules");
        QCOMPARE(KMail::SearchFolderKind::of(collection), Kind::NotSearchFolder);
    }
};

QTEST_GUILESS_MAIN(SearchFolderKindTest)

#include "searchfolderkindtest.moc"
