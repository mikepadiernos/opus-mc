/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/folderheadermenu.h"

#include <KConfig>
#include <KConfigGroup>

#include <QAction>
#include <QHeaderView>
#include <QMenu>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>

#include <memory>

using namespace Qt::Literals::StringLiterals;
using KMail::FolderHeaderMenu;

namespace
{
QStringList entries(const QMenu *menu)
{
    QStringList texts;
    for (const QAction *action : menu->actions()) {
        texts << (action->isSeparator() ? u"section:"_s + action->text() : action->text());
    }
    return texts;
}

QAction *entry(const QMenu *menu, const QString &text, int occurrence = 0)
{
    for (QAction *action : menu->actions()) {
        if (!action->isSeparator() && action->text() == text && occurrence-- == 0) {
            return action;
        }
    }
    return nullptr;
}
} // namespace

/** The folder list's header menu (#408): no Icon Size, which View > Folder Icon Size and Settings offer. */
class FolderHeaderMenuTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        const QString name = u"%1.rc"_s.arg(QString::fromLatin1(QTest::currentTestFunction()));
        mConfig = std::make_unique<KConfig>(mDir.filePath(name), KConfig::SimpleConfig);
        mModel = std::make_unique<QStandardItemModel>(1, 3);
        mModel->setHorizontalHeaderLabels({u"Folder"_s, u"Unread"_s, u"Total"_s});
        mView = std::make_unique<QTreeView>();
        mView->setModel(mModel.get());
    }

    void cleanup()
    {
        mView.reset();
        mModel.reset();
        mConfig.reset();
    }

    void offersColumnsTooltipsAndSortingWithoutIconSize()
    {
        mView->setColumnHidden(2, true);
        FolderHeaderMenu headerMenu(mView.get(), group());
        std::unique_ptr<QMenu> menu(headerMenu.createMenu(nullptr));
        const QStringList texts = entries(menu.get());
        QCOMPARE(texts,
                 (QStringList{u"section:Columns"_s,
                              u"Unread"_s,
                              u"Total"_s,
                              u"section:Folder Tooltips"_s,
                              u"Always"_s,
                              u"Never"_s,
                              u"section:Sort Folders"_s,
                              u"Automatically, by Current Column"_s,
                              u"Manually, by Drag and Drop"_s}));
        for (const QString &text : texts) {
            QVERIFY2(!text.contains(u"Icon"_s, Qt::CaseInsensitive), qPrintable(text));
            QVERIFY2(!text.contains(u"px"_s), qPrintable(text));
        }
        QVERIFY(entry(menu.get(), u"Unread"_s)->isChecked());
        QVERIFY(!entry(menu.get(), u"Total"_s)->isChecked());
        // Nothing saved: tooltips always, sorted by the current column.
        QVERIFY(entry(menu.get(), u"Always"_s)->isChecked());
        QVERIFY(entry(menu.get(), u"Automatically, by Current Column"_s)->isChecked());
    }

    void showsTheSavedChoices()
    {
        group().writeEntry("ToolTipDisplayPolicy", FolderHeaderMenu::toolTipsNever);
        group().writeEntry("SortingPolicy", FolderHeaderMenu::sortManually);
        FolderHeaderMenu headerMenu(mView.get(), group());
        std::unique_ptr<QMenu> menu(headerMenu.createMenu(nullptr));
        QVERIFY(entry(menu.get(), u"Never"_s)->isChecked());
        QVERIFY(!entry(menu.get(), u"Always"_s)->isChecked());
        QVERIFY(entry(menu.get(), u"Manually, by Drag and Drop"_s)->isChecked());
    }

    void choicesAskTheOwnerToSave()
    {
        FolderHeaderMenu headerMenu(mView.get(), group());
        QSignalSpy toolTips(&headerMenu, &FolderHeaderMenu::toolTipsPolicyRequested);
        QSignalSpy sorting(&headerMenu, &FolderHeaderMenu::sortingPolicyRequested);
        std::unique_ptr<QMenu> menu(headerMenu.createMenu(nullptr));
        entry(menu.get(), u"Never"_s)->trigger();
        entry(menu.get(), u"Manually, by Drag and Drop"_s)->trigger();
        QCOMPARE(toolTips.count(), 1);
        QCOMPARE(toolTips.at(0).at(0).toInt(), FolderHeaderMenu::toolTipsNever);
        QCOMPARE(sorting.count(), 1);
        QCOMPARE(sorting.at(0).at(0).toInt(), FolderHeaderMenu::sortManually);
    }

    void columnChoicesShowAndHideColumns()
    {
        FolderHeaderMenu headerMenu(mView.get(), group());
        std::unique_ptr<QMenu> menu(headerMenu.createMenu(nullptr));
        entry(menu.get(), u"Total"_s)->trigger();
        QVERIFY(mView->isColumnHidden(2));
        entry(menu.get(), u"Total"_s)->trigger();
        QVERIFY(!mView->isColumnHidden(2));
    }

    void replacesTheHeaderMenu()
    {
        // Another menu connected before, as the inherited folder view does, no longer opens.
        int inherited = 0;
        mView->header()->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(mView->header(), &QWidget::customContextMenuRequested, mView.get(), [&inherited]() {
            ++inherited;
        });
        auto headerMenu = new FolderHeaderMenu(mView.get(), group());
        QCOMPARE(headerMenu->parent(), mView.get());
        QCOMPARE(mView->header()->contextMenuPolicy(), Qt::CustomContextMenu);
        Q_EMIT mView->header()->customContextMenuRequested(QPoint(1, 1));
        QCOMPARE(inherited, 0);
        const auto menus = mView->findChildren<QMenu *>();
        QCOMPARE(menus.size(), 1);
        menus.first()->close();
    }

private:
    [[nodiscard]] KConfigGroup group() const
    {
        return KConfigGroup(mConfig.get(), u"MainFolderView"_s);
    }

    QTemporaryDir mDir;
    std::unique_ptr<KConfig> mConfig;
    std::unique_ptr<QStandardItemModel> mModel;
    std::unique_ptr<QTreeView> mView;
};

QTEST_MAIN(FolderHeaderMenuTest)
#include "folderheadermenutest.moc"
