/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "iconnormalizationsettingswidget.h"

#include <KLocalizedString>
#include <QCheckBox>
#include <QSignalBlocker>
#include <QVBoxLayout>

using namespace KMail;
using Area = IconNormalizer::Area;

IconNormalizationSettingsWidget::IconNormalizationSettingsWidget(QWidget *parent)
    : QWidget(parent)
    , mEnabled(new QCheckBox(i18nc("@option:check", "Normalize icon sizes"), this))
{
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    mEnabled->setToolTip(i18nc("@info:tooltip",
                               "Draw icons of the same size at the same visible size, whichever icon theme draws them. "
                               "Turn this off to draw every icon at its native size."));
    layout->addWidget(mEnabled);
    connect(mEnabled, &QCheckBox::toggled, this, [this]() {
        updateEnabled();
        Q_EMIT changed();
    });

    auto areasLayout = new QVBoxLayout;
    // Indent the areas under the switch they depend on.
    areasLayout->setContentsMargins(style()->pixelMetric(QStyle::PM_IndicatorWidth) + style()->pixelMetric(QStyle::PM_CheckBoxLabelSpacing), 0, 0, 0);
    for (const Area area : IconNormalizer::areas()) {
        auto checkBox = new QCheckBox(areaName(area), this);
        areasLayout->addWidget(checkBox);
        mAreas.insert(area, checkBox);
        connect(checkBox, &QCheckBox::toggled, this, &IconNormalizationSettingsWidget::changed);
    }
    layout->addLayout(areasLayout);
    setOptions(IconNormalizationStyle::Options::defaults());
}

IconNormalizationSettingsWidget::~IconNormalizationSettingsWidget() = default;

QString IconNormalizationSettingsWidget::areaName(Area area)
{
    switch (area) {
    case Area::MainToolBar:
        return i18nc("@option:check icon normalization area", "Main toolbar and sidebar");
    case Area::ToolBars:
        return i18nc("@option:check icon normalization area", "Other toolbars");
    case Area::StatusBar:
        return i18nc("@option:check icon normalization area", "Status bar");
    case Area::Menus:
        return i18nc("@option:check icon normalization area", "Menus");
    case Area::FolderList:
        return i18nc("@option:check icon normalization area", "Folder list");
    case Area::SettingsList:
        return i18nc("@option:check icon normalization area", "Settings page list");
    case Area::Other:
        return i18nc("@option:check icon normalization area", "Everywhere else");
    }
    return {};
}

void IconNormalizationSettingsWidget::setOptions(const IconNormalizationStyle::Options &options)
{
    {
        const QSignalBlocker blocker(mEnabled);
        mEnabled->setChecked(options.enabled);
    }
    for (auto it = mAreas.cbegin(); it != mAreas.cend(); ++it) {
        const QSignalBlocker blocker(it.value());
        it.value()->setChecked(options.areas.contains(it.key()));
    }
    updateEnabled();
}

IconNormalizationStyle::Options IconNormalizationSettingsWidget::options() const
{
    IconNormalizationStyle::Options options;
    options.enabled = mEnabled->isChecked();
    for (auto it = mAreas.cbegin(); it != mAreas.cend(); ++it) {
        if (it.value()->isChecked()) {
            options.areas.insert(it.key());
        }
    }
    return options;
}

void IconNormalizationSettingsWidget::restoreDefaults()
{
    const auto defaults = IconNormalizationStyle::Options::defaults();
    if (options() != defaults) {
        setOptions(defaults);
        Q_EMIT changed();
    }
}

void IconNormalizationSettingsWidget::updateEnabled()
{
    for (QCheckBox *checkBox : std::as_const(mAreas)) {
        checkBox->setEnabled(mEnabled->isChecked());
    }
}
