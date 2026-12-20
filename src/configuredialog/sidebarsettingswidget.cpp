/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "sidebarsettingswidget.h"

#include "../widgets/sidebarpresentation.h"

#include <KLocalizedString>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
QString iconSizeText(int size)
{
    if (size == SidebarPresentation::defaultIconSize) {
        return i18nc("@item:inlistbox icon size in pixels", "%1 px (default)", size);
    }
    return i18nc("@item:inlistbox icon size in pixels", "%1 px", size);
}
} // namespace

SidebarSettingsWidget::SidebarSettingsWidget(QWidget *parent)
    : QWidget(parent)
    , mIconSize(new QComboBox(this))
    , mShowLabels(new QCheckBox(i18nc("@option:check", "Show labels beside icons"), this))
    , mRestoreDefault(new QPushButton(i18nc("@action:button", "Restore Default"), this))
    , mUnavailable(new QLabel(i18nc("@info", "Open the main window to change its sidebar."), this))
{
    auto layout = new QFormLayout(this);
    layout->setContentsMargins({});

    mUnavailable->setObjectName(u"sidebarUnavailable"_s);
    mUnavailable->setWordWrap(true);
    mUnavailable->hide();
    layout->addRow(mUnavailable);

    for (const int size : SidebarPresentation::iconSizes()) {
        mIconSize->addItem(iconSizeText(size), size);
    }
    mIconSize->setToolTip(i18nc("@info:tooltip", "Size of the icons on the main window sidebar"));
    layout->addRow(i18nc("@label:listbox", "Icon size:"), mIconSize);

    mShowLabels->setToolTip(i18nc("@info:tooltip", "Show each button's name beside its icon"));
    layout->addRow(nullptr, mShowLabels);

    mRestoreDefault->setToolTip(i18nc("@info:tooltip", "Use %1 px icons without labels", SidebarPresentation::defaultIconSize));
    layout->addRow(nullptr, mRestoreDefault);

    selectIconSize(SidebarPresentation::defaultIconSize);
    mShowLabels->setChecked(SidebarPresentation::defaultShowLabels);
    updateRestoreDefault();

    connect(mIconSize, &QComboBox::currentIndexChanged, this, [this]() {
        updateRestoreDefault();
        Q_EMIT changed();
    });
    connect(mShowLabels, &QCheckBox::toggled, this, [this]() {
        updateRestoreDefault();
        Q_EMIT changed();
    });
    connect(mRestoreDefault, &QPushButton::clicked, this, &SidebarSettingsWidget::restoreDefaults);
}

SidebarSettingsWidget::~SidebarSettingsWidget() = default;

void SidebarSettingsWidget::setValues(int size, bool showLabels)
{
    const QSignalBlocker blockSize(mIconSize);
    const QSignalBlocker blockLabels(mShowLabels);
    selectIconSize(size);
    mShowLabels->setChecked(showLabels);
    updateRestoreDefault();
}

int SidebarSettingsWidget::iconSize() const
{
    return mIconSize->currentData().toInt();
}

bool SidebarSettingsWidget::showLabels() const
{
    return mShowLabels->isChecked();
}

void SidebarSettingsWidget::restoreDefaults()
{
    if (iconSize() == SidebarPresentation::defaultIconSize && showLabels() == SidebarPresentation::defaultShowLabels) {
        return;
    }
    setValues(SidebarPresentation::defaultIconSize, SidebarPresentation::defaultShowLabels);
    Q_EMIT changed();
}

void SidebarSettingsWidget::setSidebarAvailable(bool available)
{
    mIconSize->setEnabled(available);
    mShowLabels->setEnabled(available);
    mUnavailable->setVisible(!available);
    updateRestoreDefault();
}

void SidebarSettingsWidget::selectIconSize(int size)
{
    int index = mIconSize->findData(size);
    if (index < 0) {
        // Keep a size chosen elsewhere, such as the toolbar context menu, in
        // ascending order with the offered sizes.
        index = 0;
        while (index < mIconSize->count() && mIconSize->itemData(index).toInt() < size) {
            ++index;
        }
        mIconSize->insertItem(index, iconSizeText(size), size);
    }
    mIconSize->setCurrentIndex(index);
}

void SidebarSettingsWidget::updateRestoreDefault()
{
    const bool atDefaults = iconSize() == SidebarPresentation::defaultIconSize && showLabels() == SidebarPresentation::defaultShowLabels;
    mRestoreDefault->setEnabled(mIconSize->isEnabled() && !atDefaults);
}
} // namespace KMail

#include "moc_sidebarsettingswidget.cpp"
