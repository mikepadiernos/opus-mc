/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "iconnormalizationsettings.h"

#include "settings/kmailsettings.h"

using Area = KMail::IconNormalizer::Area;

namespace
{
KConfigSkeleton::ItemBool *itemFor(Area area)
{
    auto settings = KMailSettings::self();
    switch (area) {
    case Area::MainToolBar:
        return settings->normalizeMainToolBarIconsItem();
    case Area::ToolBars:
        return settings->normalizeToolBarIconsItem();
    case Area::StatusBar:
        return settings->normalizeStatusBarIconsItem();
    case Area::Menus:
        return settings->normalizeMenuIconsItem();
    case Area::FolderList:
        return settings->normalizeFolderListIconsItem();
    case Area::SettingsList:
        return settings->normalizeSettingsListIconsItem();
    case Area::Other:
        return settings->normalizeOtherIconsItem();
    }
    return nullptr;
}
}

namespace KMail::IconNormalizationSettings
{
IconNormalizationStyle::Options load()
{
    IconNormalizationStyle::Options options;
    options.enabled = KMailSettings::self()->normalizeIcons();
    for (const Area area : IconNormalizer::areas()) {
        if (const auto item = itemFor(area); item && item->value()) {
            options.areas.insert(area);
        }
    }
    return options;
}

void save(const IconNormalizationStyle::Options &options)
{
    KMailSettings::self()->setNormalizeIcons(options.enabled);
    for (const Area area : IconNormalizer::areas()) {
        if (const auto item = itemFor(area)) {
            item->setValue(options.areas.contains(area));
        }
    }
}
}
