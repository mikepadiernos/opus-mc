/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "folderheadermenu.h"

#include <Akonadi/CollectionStatisticsDelegate>
#include <KLocalizedString>
#include <QActionGroup>
#include <QHeaderView>
#include <QMenu>
#include <QPointer>
#include <QTreeView>

using namespace KMail;

namespace
{
constexpr auto toolTipsKey = "ToolTipDisplayPolicy";
constexpr auto sortingKey = "SortingPolicy";

/** Adds a checkable choice for @p value to @p group in @p menu, checked when it is @p current. */
QAction *addChoice(QMenu *menu, QActionGroup *group, const QString &text, int value, int current)
{
    QAction *action = menu->addAction(text);
    action->setCheckable(true);
    action->setChecked(value == current);
    group->addAction(action);
    return action;
}
} // namespace

FolderHeaderMenu::FolderHeaderMenu(QTreeView *view, const KConfigGroup &group)
    : QObject(view)
    , mView(view)
    , mGroup(group)
{
    QHeaderView *header = mView->header();
    // The inherited folder view connects its own menu, which also offers Icon Size.
    disconnect(header, &QWidget::customContextMenuRequested, mView, nullptr);
    header->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(header, &QWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        QMenu *menu = createMenu(mView);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        menu->popup(mView->header()->mapToGlobal(pos));
    });
}

FolderHeaderMenu::~FolderHeaderMenu() = default;

QMenu *FolderHeaderMenu::createMenu(QWidget *parent)
{
    auto menu = new QMenu(parent);
    const QHeaderView *header = mView->header();
    const QAbstractItemModel *model = mView->model();
    if (model && header->count() > 1) {
        menu->addSection(i18nc("@title:menu folder list columns", "Columns"));
        for (int column = 1; column < header->count(); ++column) {
            QAction *action = menu->addAction(model->headerData(column, Qt::Horizontal).toString());
            action->setCheckable(true);
            action->setChecked(!header->isSectionHidden(column));
            connect(action, &QAction::toggled, mView, [view = QPointer<QTreeView>(mView), column](bool shown) {
                if (!view) {
                    return;
                }
                // The unread count moves into the folder name while its column is hidden, as in the inherited menu.
                if (column == 1) {
                    if (auto delegate = qobject_cast<Akonadi::CollectionStatisticsDelegate *>(view->itemDelegate())) {
                        delegate->setUnreadCountShown(!shown);
                    }
                }
                view->setColumnHidden(column, !shown);
            });
        }
    }

    menu->addSection(i18nc("@title:menu", "Folder Tooltips"));
    auto toolTips = new QActionGroup(menu);
    const int currentToolTips = mGroup.readEntry(toolTipsKey, toolTipsAlways);
    const auto addToolTipsChoice = [&](const QString &text, int policy) {
        connect(addChoice(menu, toolTips, text, policy, currentToolTips), &QAction::triggered, this, [this, policy]() {
            Q_EMIT toolTipsPolicyRequested(policy);
        });
    };
    addToolTipsChoice(i18nc("@option:radio folder tooltips", "Always"), toolTipsAlways);
    addToolTipsChoice(i18nc("@option:radio folder tooltips", "Never"), toolTipsNever);

    menu->addSection(i18nc("@title:menu", "Sort Folders"));
    auto sorting = new QActionGroup(menu);
    const int currentSorting = mGroup.readEntry(sortingKey, sortByCurrentColumn);
    const auto addSortingChoice = [&](const QString &text, int policy) {
        connect(addChoice(menu, sorting, text, policy, currentSorting), &QAction::triggered, this, [this, policy]() {
            Q_EMIT sortingPolicyRequested(policy);
        });
    };
    addSortingChoice(i18nc("@action:inmenu", "Automatically, by Current Column"), sortByCurrentColumn);
    addSortingChoice(i18nc("@action:inmenu", "Manually, by Drag and Drop"), sortManually);
    return menu;
}
