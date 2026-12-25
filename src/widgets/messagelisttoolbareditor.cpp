/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messagelisttoolbareditor.h"

#include <KLocalizedString>

#include <QAction>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr int nameRole = Qt::UserRole + 1;

QString plainText(const QAction *action)
{
    return KLocalizedString::removeAcceleratorMarker(action->text());
}
} // namespace

MessageListToolBarEditor::MessageListToolBarEditor(const MessageListToolBarLayout &layout, const QList<QAction *> &available, QWidget *parent)
    : QDialog(parent)
    , mLayout(layout)
    , mAvailable(available)
    , mFilter(new QLineEdit(this))
    , mAvailableList(new QListWidget(this))
    , mCurrentList(new QListWidget(this))
    , mAdd(new QPushButton(QIcon::fromTheme(u"go-next-symbolic"_s), i18nc("@action:button", "&Add"), this))
    , mRemove(new QPushButton(QIcon::fromTheme(u"go-previous-symbolic"_s), i18nc("@action:button", "&Remove"), this))
    , mUp(new QPushButton(QIcon::fromTheme(u"go-up-symbolic"_s), i18nc("@action:button", "Move &Up"), this))
    , mDown(new QPushButton(QIcon::fromTheme(u"go-down-symbolic"_s), i18nc("@action:button", "Move &Down"), this))
{
    setObjectName(u"messageListToolBarEditor"_s);
    const bool search = layout.kind() == MessageListToolBarLayout::Kind::Search;
    setWindowTitle(search ? i18nc("@title:window", "Configure Search Toolbar") : i18nc("@title:window", "Configure Status Filters Toolbar"));

    auto layoutBox = new QVBoxLayout(this);
    auto grid = new QGridLayout;
    layoutBox->addLayout(grid);

    auto availableLabel = new QLabel(i18nc("@label", "A&vailable actions:"), this);
    availableLabel->setBuddy(mAvailableList);
    grid->addWidget(availableLabel, 0, 0);
    mFilter->setObjectName(u"availableFilter"_s);
    mFilter->setPlaceholderText(i18nc("@info:placeholder", "Search actions…"));
    mFilter->setClearButtonEnabled(true);
    grid->addWidget(mFilter, 1, 0);
    mAvailableList->setObjectName(u"availableActions"_s);
    grid->addWidget(mAvailableList, 2, 0);

    auto middle = new QVBoxLayout;
    middle->addStretch();
    mAdd->setObjectName(u"addAction"_s);
    mRemove->setObjectName(u"removeItem"_s);
    middle->addWidget(mAdd);
    middle->addWidget(mRemove);
    middle->addStretch();
    grid->addLayout(middle, 2, 1);

    auto currentLabel = new QLabel(i18nc("@label", "&Toolbar:"), this);
    currentLabel->setBuddy(mCurrentList);
    grid->addWidget(currentLabel, 0, 2);
    mCurrentList->setObjectName(u"toolBarItems"_s);
    grid->addWidget(mCurrentList, 1, 2, 2, 1);

    auto side = new QVBoxLayout;
    mUp->setObjectName(u"moveUp"_s);
    mDown->setObjectName(u"moveDown"_s);
    side->addWidget(mUp);
    side->addWidget(mDown);
    auto separator = new QPushButton(i18nc("@action:button", "Add &Separator"), this);
    separator->setObjectName(u"addSeparator"_s);
    auto spacer = new QPushButton(i18nc("@action:button", "Add S&pacer"), this);
    spacer->setObjectName(u"addSpacer"_s);
    spacer->setToolTip(i18nc("@info:tooltip", "Fills the remaining width, so the buttons after it sit at the far end"));
    side->addWidget(separator);
    side->addWidget(spacer);
    side->addStretch();
    auto restore = new QPushButton(QIcon::fromTheme(u"edit-reset-symbolic"_s), i18nc("@action:button", "Restore &Default"), this);
    restore->setObjectName(u"restoreDefault"_s);
    restore->setToolTip(search ? i18nc("@info:tooltip", "Put back the search field alone")
                               : i18nc("@info:tooltip", "Put back the status filters in their usual order"));
    side->addWidget(restore);
    grid->addLayout(side, 1, 3, 2, 1);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layoutBox->addWidget(buttons);

    connect(mFilter, &QLineEdit::textChanged, this, [this]() {
        refresh(mCurrentList->currentRow());
    });
    connect(mAdd, &QPushButton::clicked, this, &MessageListToolBarEditor::addSelected);
    connect(mAvailableList, &QListWidget::itemActivated, this, &MessageListToolBarEditor::addSelected);
    connect(mRemove, &QPushButton::clicked, this, &MessageListToolBarEditor::removeSelected);
    connect(mCurrentList, &QListWidget::itemActivated, this, &MessageListToolBarEditor::removeSelected);
    connect(mUp, &QPushButton::clicked, this, [this]() {
        moveSelected(-1);
    });
    connect(mDown, &QPushButton::clicked, this, [this]() {
        moveSelected(1);
    });
    connect(separator, &QPushButton::clicked, this, [this]() {
        addItem(MessageListToolBarLayout::ItemKind::Separator);
    });
    connect(spacer, &QPushButton::clicked, this, [this]() {
        addItem(MessageListToolBarLayout::ItemKind::Spacer);
    });
    connect(restore, &QPushButton::clicked, this, &MessageListToolBarEditor::restoreDefaultItems);
    connect(mAvailableList, &QListWidget::currentRowChanged, this, &MessageListToolBarEditor::updateButtons);
    connect(mCurrentList, &QListWidget::currentRowChanged, this, &MessageListToolBarEditor::updateButtons);

    refresh(0);
    resize(640, 440);
}

MessageListToolBarEditor::~MessageListToolBarEditor() = default;

MessageListToolBarLayout MessageListToolBarEditor::toolBarLayout() const
{
    return mLayout;
}

QAction *MessageListToolBarEditor::actionNamed(const QString &name) const
{
    for (QAction *action : mAvailable) {
        if (action && action->objectName() == name) {
            return action;
        }
    }
    return nullptr;
}

void MessageListToolBarEditor::refresh(int currentRow)
{
    QStringList onToolBar;
    {
        const QSignalBlocker blocker(mCurrentList);
        mCurrentList->clear();
        for (const MessageListToolBarLayout::Item &item : mLayout.items()) {
            auto row = new QListWidgetItem(mCurrentList);
            switch (item.kind) {
            case MessageListToolBarLayout::ItemKind::Separator:
                row->setText(i18nc("@item toolbar item", "Separator"));
                row->setIcon(QIcon::fromTheme(u"distribute-vertical-center-symbolic"_s));
                break;
            case MessageListToolBarLayout::ItemKind::Spacer:
                row->setText(i18nc("@item toolbar item", "Spacer"));
                row->setIcon(QIcon::fromTheme(u"distribute-horizontal-x-symbolic"_s));
                break;
            case MessageListToolBarLayout::ItemKind::Action:
                onToolBar.append(item.actionName);
                if (const QAction *action = actionNamed(item.actionName)) {
                    row->setText(plainText(action));
                    row->setIcon(action->icon());
                } else {
                    // Kept for when it comes back, such as an action of a feature that is off.
                    row->setText(i18nc("@item %1 is an action's internal name", "%1 (not available now)", item.actionName));
                }
                break;
            }
        }
        mCurrentList->setCurrentRow(std::min(currentRow, mCurrentList->count() - 1));
    }

    const QString filter = mFilter->text().trimmed();
    const QString selected = mAvailableList->currentItem() ? mAvailableList->currentItem()->data(nameRole).toString() : QString();
    {
        const QSignalBlocker blocker(mAvailableList);
        mAvailableList->clear();
        for (const QAction *action : mAvailable) {
            if (!action || action->objectName().isEmpty() || plainText(action).isEmpty() || onToolBar.contains(action->objectName())) {
                continue;
            }
            if (!filter.isEmpty() && !plainText(action).contains(filter, Qt::CaseInsensitive)) {
                continue;
            }
            auto row = new QListWidgetItem(action->icon(), plainText(action), mAvailableList);
            row->setData(nameRole, action->objectName());
            row->setToolTip(action->toolTip());
            if (row->data(nameRole).toString() == selected) {
                mAvailableList->setCurrentItem(row);
            }
        }
        if (!mAvailableList->currentItem() && mAvailableList->count() > 0) {
            mAvailableList->setCurrentRow(0);
        }
    }
    updateButtons();
}

void MessageListToolBarEditor::updateButtons()
{
    const int row = mCurrentList->currentRow();
    mAdd->setEnabled(mAvailableList->currentItem() != nullptr);
    mRemove->setEnabled(row >= 0);
    mUp->setEnabled(row > 0);
    mDown->setEnabled(row >= 0 && row < mCurrentList->count() - 1);
}

void MessageListToolBarEditor::addSelected()
{
    const QListWidgetItem *selected = mAvailableList->currentItem();
    if (!selected) {
        return;
    }
    const int row = mCurrentList->currentRow() < 0 ? static_cast<int>(mLayout.items().size()) : mCurrentList->currentRow();
    if (mLayout.insertItem(row, {MessageListToolBarLayout::ItemKind::Action, selected->data(nameRole).toString()})) {
        refresh(row);
    }
}

void MessageListToolBarEditor::addItem(MessageListToolBarLayout::ItemKind kind)
{
    const int row = mCurrentList->currentRow() < 0 ? static_cast<int>(mLayout.items().size()) : mCurrentList->currentRow();
    mLayout.insertItem(row, {kind, {}});
    refresh(row);
}

void MessageListToolBarEditor::removeSelected()
{
    const int row = mCurrentList->currentRow();
    if (mLayout.removeItem(row)) {
        refresh(row);
    }
}

void MessageListToolBarEditor::moveSelected(int step)
{
    const int row = mCurrentList->currentRow();
    if (mLayout.moveItem(row, row + step)) {
        refresh(row + step);
    }
}

void MessageListToolBarEditor::restoreDefaultItems()
{
    while (!mLayout.items().isEmpty()) {
        mLayout.removeItem(0);
    }
    const MessageListToolBarLayout defaults(mLayout.kind());
    for (const MessageListToolBarLayout::Item &item : defaults.items()) {
        mLayout.insertItem(static_cast<int>(mLayout.items().size()), item);
    }
    refresh(0);
}
} // namespace KMail

#include "moc_messagelisttoolbareditor.cpp"
