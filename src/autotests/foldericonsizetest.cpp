/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/foldericonsize.h"

#include <KConfig>
#include <KConfigGroup>

#include <QSize>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>

#include <memory>

using namespace Qt::Literals::StringLiterals;
namespace FolderIconSize = KMail::FolderIconSize;

class FolderIconSizeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        // A file per test, because KConfig writes its dirty state when destroyed.
        const QString name = u"%1.rc"_s.arg(QString::fromLatin1(QTest::currentTestFunction()));
        mConfig = std::make_unique<KConfig>(mDir.filePath(name), KConfig::SimpleConfig);
    }

    void cleanup()
    {
        mConfig.reset();
    }

    void offersThreeSizes()
    {
        QCOMPARE(FolderIconSize::iconSizes(), (QList<int>{16, 22, 32}));
    }

    void defaultsToSixteenWhenAbsent()
    {
        QCOMPARE(FolderIconSize::savedIconSize(group()), 16);
    }

    void keepsSavedSize()
    {
        FolderIconSize::save(group(), 22);
        QCOMPARE(FolderIconSize::savedIconSize(group()), 22);
    }

    void fallsBackWhenSavedSizeIsNotOffered()
    {
        group().writeEntry("IconSize", 48);
        QCOMPARE(FolderIconSize::savedIconSize(group()), 16);
    }

    void savingDefaultRemovesKey()
    {
        FolderIconSize::save(group(), 32);
        FolderIconSize::save(group(), FolderIconSize::defaultIconSize);
        QVERIFY(!group().hasKey("IconSize"));
        QCOMPARE(FolderIconSize::savedIconSize(group()), 16);
    }

    void applySetsViewIconSize()
    {
        FolderIconSize::save(group(), 32);
        QTreeView view;
        FolderIconSize::apply(&view, group());
        QCOMPARE(view.iconSize(), QSize(32, 32));
    }

    void applyUsesDefaultWhenAbsent()
    {
        QTreeView view;
        FolderIconSize::apply(&view, group());
        QCOMPARE(view.iconSize(), QSize(16, 16));
    }

private:
    KConfigGroup group() const
    {
        return KConfigGroup(mConfig.get(), u"MainFolderView"_s);
    }

    QTemporaryDir mDir;
    std::unique_ptr<KConfig> mConfig;
};

QTEST_MAIN(FolderIconSizeTest)
#include "foldericonsizetest.moc"
