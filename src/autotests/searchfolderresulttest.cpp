/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../searchdialog/searchfolderresult.h"

#include <Akonadi/PersistentSearchAttribute>

#include <QTest>

using namespace Qt::Literals::StringLiterals;

namespace
{
Akonadi::Collection withSearch(Akonadi::Collection folder)
{
    auto search = folder.attribute<Akonadi::PersistentSearchAttribute>(Akonadi::Collection::AddIfMissing);
    search->setQueryString(u"{}"_s);
    return folder;
}
} // namespace

class SearchFolderResultTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void searchFolderIsUsable()
    {
        QVERIFY(KMail::SearchFolderResult::isUsable(withSearch(Akonadi::Collection(7))));
    }

    void invalidFolderIsNotUsable()
    {
        QVERIFY(!KMail::SearchFolderResult::isUsable(Akonadi::Collection()));
        QVERIFY(!KMail::SearchFolderResult::isUsable(withSearch(Akonadi::Collection())));
    }

    void folderWithoutSearchIsNotUsable()
    {
        QVERIFY(!KMail::SearchFolderResult::isUsable(Akonadi::Collection(7)));
    }
};

QTEST_GUILESS_MAIN(SearchFolderResultTest)

#include "searchfolderresulttest.moc"
