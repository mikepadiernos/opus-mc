/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messagelisttoolbar.h"
#include "messagelisttoolbareditor.h"

#include <KLocalizedString>

#include <QActionGroup>
#include <QContextMenuEvent>
#include <QMenu>
#include <QPointer>
#include <QSizePolicy>

#include <utility>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
MessageListToolBar::MessageListToolBar(const MessageListToolBarLayout &layout, ActionLookup lookup, QWidget *parent)
    : QToolBar(parent)
    , mLookup(std::move(lookup))
{
    const bool search = layout.kind() == MessageListToolBarLayout::Kind::Search;
    setObjectName(search ? u"searchToolBar"_s : u"statusFiltersToolBar"_s);
    setWindowTitle(search ? i18nc("@title:window toolbar name", "Search") : i18nc("@title:window toolbar name", "Status Filters"));
    setAccessibleName(windowTitle());
    setMovable(false);
    setFloatable(false);
    setContextMenuPolicy(Qt::DefaultContextMenu);
    applyLayout(layout);
}

MessageListToolBar::~MessageListToolBar() = default;

const MessageListToolBarLayout &MessageListToolBar::toolBarLayout() const
{
    return mLayout;
}

void MessageListToolBar::applyLayout(const MessageListToolBarLayout &layout)
{
    mLayout = layout;
    rebuild();
}

void MessageListToolBar::rebuild()
{
    clear();
    for (const MessageListToolBarLayout::Item &item : mLayout.items()) {
        switch (item.kind) {
        case MessageListToolBarLayout::ItemKind::Separator:
            addSeparator();
            break;
        case MessageListToolBarLayout::ItemKind::Spacer: {
            auto spacer = new QWidget(this);
            spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
            addWidget(spacer);
            break;
        }
        case MessageListToolBarLayout::ItemKind::Action:
            // An action that is not there, such as one of a feature turned off, shows nothing.
            if (QAction *action = mLookup ? mLookup(item.actionName) : nullptr) {
                addAction(action);
            }
            break;
        }
    }
    setIconSize(QSize(mLayout.iconSize(), mLayout.iconSize()));
    setToolButtonStyle(mLayout.showLabels() ? Qt::ToolButtonTextBesideIcon : Qt::ToolButtonIconOnly);
    setVisible(mLayout.visible());
}

void MessageListToolBar::change(const std::function<void(MessageListToolBarLayout &)> &edit)
{
    edit(mLayout);
    rebuild();
    Q_EMIT layoutChanged(mLayout);
}

void MessageListToolBar::fillMenu(QMenu *menu)
{
    using Placement = MessageListToolBarLayout::Placement;
    auto placement = new QActionGroup(menu);
    const auto addPlacement = [this, menu, placement](const QString &text, Placement value) {
        QAction *action = menu->addAction(text);
        action->setCheckable(true);
        action->setChecked(mLayout.placement() == value);
        placement->addAction(action);
        connect(action, &QAction::triggered, this, [this, value]() {
            change([value](MessageListToolBarLayout &layout) {
                layout.setPlacement(value);
            });
        });
    };
    addPlacement(i18nc("@action:inmenu toolbar position", "Above the Message List"), Placement::Above);
    addPlacement(i18nc("@action:inmenu toolbar position", "Below the Message List"), Placement::Below);
    menu->addSeparator();

    QMenu *sizes = menu->addMenu(i18nc("@title:menu", "Icon Size"));
    auto sizeGroup = new QActionGroup(sizes);
    const QList<int> iconSizes = MessageListToolBarLayout::iconSizes();
    for (const int size : iconSizes) {
        QAction *action = sizes->addAction(i18nc("@action:inmenu icon size in pixels", "%1 px", size));
        action->setCheckable(true);
        action->setChecked(mLayout.iconSize() == size);
        sizeGroup->addAction(action);
        connect(action, &QAction::triggered, this, [this, size]() {
            change([size](MessageListToolBarLayout &layout) {
                layout.setIconSize(size);
            });
        });
    }
    QAction *labels = menu->addAction(i18nc("@action:inmenu", "Show Labels"));
    labels->setCheckable(true);
    labels->setChecked(mLayout.showLabels());
    connect(labels, &QAction::toggled, this, [this](bool checked) {
        change([checked](MessageListToolBarLayout &layout) {
            layout.setShowLabels(checked);
        });
    });
    menu->addSeparator();
    menu->addAction(QIcon::fromTheme(u"configure-toolbars-symbolic"_s), i18nc("@action:inmenu", "Configure Toolbar…"), this, &MessageListToolBar::configure);
    menu->addAction(QIcon::fromTheme(u"edit-reset-symbolic"_s), i18nc("@action:inmenu", "Restore Default"), this, [this]() {
        // Back to its default buttons and place, still shown since it is being used.
        change([](MessageListToolBarLayout &layout) {
            layout.restoreDefault();
            layout.setVisible(true);
        });
    });
    const QString hide = mLayout.kind() == MessageListToolBarLayout::Kind::Search ? i18nc("@action:inmenu", "Hide Search Toolbar")
                                                                                  : i18nc("@action:inmenu", "Hide Status Filters Toolbar");
    menu->addAction(QIcon::fromTheme(u"view-hidden-symbolic"_s), hide, this, [this]() {
        change([](MessageListToolBarLayout &layout) {
            layout.setVisible(false);
        });
    });
}

void MessageListToolBar::setAvailableActions(ActionList available)
{
    mAvailable = std::move(available);
}

void MessageListToolBar::configure()
{
    QList<QAction *> available = mAvailable ? mAvailable() : QList<QAction *>();
    if (!mAvailable && mLookup) {
        for (const MessageListToolBarLayout::Item &item : mLayout.items()) {
            if (QAction *action = item.kind == MessageListToolBarLayout::ItemKind::Action ? mLookup(item.actionName) : nullptr) {
                available.append(action);
            }
        }
    }
    // One editor at a time; asking again brings it forward.
    const QList<MessageListToolBarEditor *> editors = findChildren<MessageListToolBarEditor *>(QString(), Qt::FindDirectChildrenOnly);
    for (MessageListToolBarEditor *open : editors) {
        if (open->isVisible()) {
            open->raise();
            open->activateWindow();
            return;
        }
    }
    QPointer<MessageListToolBarEditor> editor = new MessageListToolBarEditor(mLayout, available, this);
    editor->setAttribute(Qt::WA_DeleteOnClose);
    connect(editor, &QDialog::accepted, this, [this, editor]() {
        if (!editor) {
            return;
        }
        const MessageListToolBarLayout edited = editor->toolBarLayout();
        change([&edited](MessageListToolBarLayout &layout) {
            // Only the buttons were edited; the toolbar may have moved or changed size meanwhile.
            while (!layout.items().isEmpty()) {
                layout.removeItem(0);
            }
            for (const MessageListToolBarLayout::Item &item : edited.items()) {
                layout.insertItem(static_cast<int>(layout.items().size()), item);
            }
        });
    });
    editor->open();
}

void MessageListToolBar::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    fillMenu(&menu);
    menu.exec(event->globalPos());
}
} // namespace KMail

#include "moc_messagelisttoolbar.cpp"
