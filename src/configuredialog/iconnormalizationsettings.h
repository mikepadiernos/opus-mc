/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "widgets/iconnormalizationstyle.h"

/** Reads and writes icon normalization choices in the application settings. */
namespace KMail::IconNormalizationSettings
{
/** Returns the saved options: the UserInterface group's Normalize*Icons entries. */
[[nodiscard]] IconNormalizationStyle::Options load();

/** Saves @p options to the UserInterface group, without applying them. */
void save(const IconNormalizationStyle::Options &options);
}
