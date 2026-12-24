/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "searchfilterssettingswidget.h"

#include <KLocalizedString>

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

using namespace KMail;
using namespace Qt::Literals::StringLiterals;

namespace
{
/** The position choices, worded as in the toolbars' and tabs' context menus; the index is the placement's value. */
QComboBox *placementBox(QWidget *parent, const QString &accessibleName)
{
    auto box = new QComboBox(parent);
    box->addItem(i18nc("@item:inlistbox toolbar position", "Above the message list"));
    box->addItem(i18nc("@item:inlistbox toolbar position", "Below the message list"));
    box->setAccessibleName(accessibleName);
    return box;
}

void setCheckedText(QCheckBox *box, const QAction *action)
{
    if (action) {
        box->setText(KLocalizedString::removeAcceleratorMarker(action->text()));
        box->setToolTip(action->toolTip() != KLocalizedString::removeAcceleratorMarker(action->text()) ? action->toolTip() : QString());
    }
}
} // namespace

SearchFiltersSettingsWidget::SearchFiltersSettingsWidget(QWidget *parent)
    : QWidget(parent)
    , mClassic(new QCheckBox(i18nc("@option:check", "Classic Search Row"), this))
    , mUnavailable(new QLabel(i18nc("@info", "Open a main window to choose how its search and filters are shown."), this))
    , mControls(new QWidget(this))
{
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins({});
    outer->addWidget(mControls);
    mUnavailable->setWordWrap(true);
    outer->addWidget(mUnavailable);

    auto form = new QFormLayout(mControls);
    form->setContentsMargins({});
    mClassic->setParent(mControls);
    form->addRow(QString(), mClassic);
    connect(mClassic, &QCheckBox::toggled, this, &SearchFiltersSettingsWidget::emitChanged);

    mSearch = addToolBarRows(form,
                             i18nc("@label", "Search toolbar:"),
                             i18nc("@label accessible name", "Search toolbar"),
                             i18nc("@option:check", "Show Search Toolbar"));
    mStatusFilters = addToolBarRows(form,
                                    i18nc("@label", "Status filters toolbar:"),
                                    i18nc("@label accessible name", "Status filters toolbar"),
                                    i18nc("@option:check", "Show Status Filters Toolbar"));

    mTabsShown = new QCheckBox(i18nc("@option:check", "Show Filter Tabs"), mControls);
    form->addRow(i18nc("@label", "Filter tabs:"), mTabsShown);
    auto tabsRow = new QHBoxLayout;
    mTabsPlacement = placementBox(mControls, i18nc("@label accessible name", "Filter tabs position"));
    mTabsLabels = new QCheckBox(i18nc("@option:check", "Show labels"), mControls);
    tabsRow->addWidget(mTabsPlacement);
    tabsRow->addWidget(mTabsLabels);
    tabsRow->addStretch(1);
    form->addRow(QString(), tabsRow);
    connect(mTabsShown, &QCheckBox::toggled, this, &SearchFiltersSettingsWidget::emitChanged);
    connect(mTabsPlacement, &QComboBox::activated, this, &SearchFiltersSettingsWidget::emitChanged);
    connect(mTabsLabels, &QCheckBox::toggled, this, &SearchFiltersSettingsWidget::emitChanged);

    setTargets({});
}

SearchFiltersSettingsWidget::~SearchFiltersSettingsWidget() = default;

SearchFiltersSettingsWidget::ToolBarControls
SearchFiltersSettingsWidget::addToolBarRows(QFormLayout *layout, const QString &label, const QString &name, const QString &shownText)
{
    ToolBarControls controls;
    controls.shown = new QCheckBox(shownText, mControls);
    layout->addRow(label, controls.shown);

    auto row = new QHBoxLayout;
    controls.placement = placementBox(mControls, i18nc("@label accessible name, %1 is a toolbar", "%1 position", name));
    controls.iconSize = new QComboBox(mControls);
    controls.iconSize->setAccessibleName(i18nc("@label accessible name, %1 is a toolbar", "%1 icon size", name));
    const QList<int> sizes = MessageListToolBarLayout::iconSizes();
    for (const int size : sizes) {
        controls.iconSize->addItem(i18nc("@item:inlistbox icon size in pixels", "%1 px", size), size);
    }
    controls.labels = new QCheckBox(i18nc("@option:check", "Show labels"), mControls);
    controls.configure = new QPushButton(QIcon::fromTheme(u"configure-toolbars-symbolic"_s), i18nc("@action:button", "Configure Toolbar…"), mControls);
    controls.configure->setAccessibleName(i18nc("@action:button accessible name, %1 is a toolbar", "Configure %1", name));
    row->addWidget(controls.placement);
    row->addWidget(controls.iconSize);
    row->addWidget(controls.labels);
    row->addStretch(1);
    row->addWidget(controls.configure);
    layout->addRow(QString(), row);

    connect(controls.shown, &QCheckBox::toggled, this, &SearchFiltersSettingsWidget::emitChanged);
    connect(controls.placement, &QComboBox::activated, this, &SearchFiltersSettingsWidget::emitChanged);
    connect(controls.iconSize, &QComboBox::activated, this, &SearchFiltersSettingsWidget::emitChanged);
    connect(controls.labels, &QCheckBox::toggled, this, &SearchFiltersSettingsWidget::emitChanged);
    return controls;
}

void SearchFiltersSettingsWidget::emitChanged()
{
    updateEnabled();
    if (!mLoading) {
        Q_EMIT changed();
    }
}

void SearchFiltersSettingsWidget::loadToolBar(const ToolBarControls &controls, const QAction *toggle, const QPointer<MessageListToolBar> &toolBar)
{
    setCheckedText(controls.shown, toggle);
    const MessageListToolBarLayout layout = toolBar ? toolBar->toolBarLayout() : MessageListToolBarLayout();
    controls.shown->setChecked(toggle ? toggle->isChecked() : layout.visible());
    controls.placement->setCurrentIndex(layout.placement() == MessageListToolBarLayout::Placement::Below ? 1 : 0);
    controls.iconSize->setCurrentIndex(std::max<int>(0, controls.iconSize->findData(layout.iconSize())));
    controls.labels->setChecked(layout.showLabels());
    controls.configure->disconnect(this);
    if (toolBar) {
        // The toolbar's own editor, as Configure Toolbar… in its context menu; it applies its items itself.
        connect(controls.configure, &QPushButton::clicked, this, [toolBar]() {
            if (toolBar) {
                toolBar->configure();
            }
        });
    }
}

void SearchFiltersSettingsWidget::setTargets(const Targets &targets)
{
    mLoading = true;
    mTargets = targets;
    const bool available = targets.classicSearch || targets.showSearchToolBar || targets.showStatusFiltersToolBar || targets.showFilterTabs;
    mControls->setVisible(available);
    mUnavailable->setVisible(!available);

    setCheckedText(mClassic, targets.classicSearch);
    mClassic->setChecked(targets.classicSearch && targets.classicSearch->isChecked());
    loadToolBar(mSearch, targets.showSearchToolBar, targets.searchToolBar);
    loadToolBar(mStatusFilters, targets.showStatusFiltersToolBar, targets.statusFiltersToolBar);

    setCheckedText(mTabsShown, targets.showFilterTabs);
    mTabsShown->setChecked(targets.showFilterTabs ? targets.showFilterTabs->isChecked() : targets.filterTabs && targets.filterTabs->isOn());
    const auto tabsPlacement = targets.filterTabs ? targets.filterTabs->placement() : FilterTabBar::defaultPlacement;
    mTabsPlacement->setCurrentIndex(tabsPlacement == FilterTabBar::Placement::Below ? 1 : 0);
    mTabsLabels->setChecked(targets.filterTabs ? targets.filterTabs->showLabels() : FilterTabBar::defaultShowLabels);
    updateEnabled();
    mLoading = false;
}

void SearchFiltersSettingsWidget::updateEnabled()
{
    // As in the View menu: the Classic row replaces the toolbars and tabs, but Show Search Toolbar still shows and hides it,
    // and the filter tabs replace the Status Filters toolbar while they are on.
    const bool classic = mClassic->isChecked();
    mClassic->setEnabled(!mTargets.classicSearch.isNull());
    mSearch.shown->setEnabled(!mTargets.showSearchToolBar.isNull());
    for (QWidget *control : {static_cast<QWidget *>(mSearch.placement), static_cast<QWidget *>(mSearch.iconSize), static_cast<QWidget *>(mSearch.labels)}) {
        control->setEnabled(mTargets.searchToolBar && !classic);
    }
    mSearch.configure->setEnabled(mTargets.searchToolBar && !classic);
    mStatusFilters.shown->setEnabled(mTargets.showStatusFiltersToolBar && !classic && !mTabsShown->isChecked());
    for (QWidget *control : {static_cast<QWidget *>(mStatusFilters.placement),
                             static_cast<QWidget *>(mStatusFilters.iconSize),
                             static_cast<QWidget *>(mStatusFilters.labels),
                             static_cast<QWidget *>(mStatusFilters.configure)}) {
        control->setEnabled(mTargets.statusFiltersToolBar && !classic);
    }
    mTabsShown->setEnabled(mTargets.showFilterTabs && !classic);
    mTabsPlacement->setEnabled(mTargets.filterTabs && !classic);
    mTabsLabels->setEnabled(mTargets.filterTabs && !classic);
}

bool SearchFiltersSettingsWidget::applyToolBar(const ToolBarControls &controls, MessageListToolBar *toolBar)
{
    if (!toolBar) {
        return false;
    }
    MessageListToolBarLayout layout = toolBar->toolBarLayout();
    const auto placement = controls.placement->currentIndex() == 1 ? MessageListToolBarLayout::Placement::Below : MessageListToolBarLayout::Placement::Above;
    const int iconSize = controls.iconSize->currentData().toInt();
    const bool labels = controls.labels->isChecked();
    if (layout.placement() == placement && layout.iconSize() == iconSize && layout.showLabels() == labels) {
        return false;
    }
    layout.setPlacement(placement);
    layout.setIconSize(iconSize);
    layout.setShowLabels(labels);
    toolBar->changeLayout(layout);
    return true;
}

bool SearchFiltersSettingsWidget::apply()
{
    bool changedAny = false;
    // Trigger as the menu does. The Classic row and the tabs go first, since they enable the toolbars' entries.
    const auto setAction = [&changedAny](QAction *action, bool checked) {
        if (action && action->isEnabled() && action->isChecked() != checked) {
            action->trigger();
            changedAny = true;
        }
    };
    setAction(mTargets.classicSearch, mClassic->isChecked());
    setAction(mTargets.showFilterTabs, mTabsShown->isChecked());
    setAction(mTargets.showSearchToolBar, mSearch.shown->isChecked());
    setAction(mTargets.showStatusFiltersToolBar, mStatusFilters.shown->isChecked());
    changedAny |= applyToolBar(mSearch, mTargets.searchToolBar);
    changedAny |= applyToolBar(mStatusFilters, mTargets.statusFiltersToolBar);
    if (mTargets.filterTabs) {
        const auto placement = mTabsPlacement->currentIndex() == 1 ? FilterTabBar::Placement::Below : FilterTabBar::Placement::Above;
        if (placement != mTargets.filterTabs->placement() || mTabsLabels->isChecked() != mTargets.filterTabs->showLabels()) {
            mTargets.filterTabs->changeAppearance(placement, mTabsLabels->isChecked());
            changedAny = true;
        }
    }
    return changedAny;
}

void SearchFiltersSettingsWidget::restoreDefaults()
{
    bool changedAny = false;
    const auto setChecked = [&changedAny](QCheckBox *box, bool checked) {
        if (box->isChecked() != checked) {
            box->setChecked(checked);
            changedAny = true;
        }
    };
    const auto setIndex = [&changedAny](QComboBox *box, int index) {
        if (box->currentIndex() != index) {
            box->setCurrentIndex(index);
            changedAny = true;
        }
    };
    mLoading = true;
    setChecked(mClassic, false);
    const auto restoreToolBar = [&](const ToolBarControls &controls, MessageListToolBarLayout::Kind kind) {
        const MessageListToolBarLayout defaults(kind);
        setChecked(controls.shown, defaults.visible());
        setIndex(controls.placement, defaults.placement() == MessageListToolBarLayout::Placement::Below ? 1 : 0);
        setIndex(controls.iconSize, controls.iconSize->findData(defaults.iconSize()));
        setChecked(controls.labels, defaults.showLabels());
    };
    restoreToolBar(mSearch, MessageListToolBarLayout::Kind::Search);
    restoreToolBar(mStatusFilters, MessageListToolBarLayout::Kind::StatusFilters);
    setChecked(mTabsShown, false);
    setIndex(mTabsPlacement, FilterTabBar::defaultPlacement == FilterTabBar::Placement::Below ? 1 : 0);
    setChecked(mTabsLabels, FilterTabBar::defaultShowLabels);
    mLoading = false;
    updateEnabled();
    if (changedAny) {
        Q_EMIT changed();
    }
}
