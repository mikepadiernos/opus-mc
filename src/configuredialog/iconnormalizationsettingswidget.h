/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "../widgets/iconnormalizationstyle.h"

#include <QHash>
#include <QWidget>

class QCheckBox;

namespace KMail
{
/**
 * Settings controls for icon normalization: Normalize icon sizes, and one
 * check box per area, which are disabled while normalization is off.
 *
 * The widget only holds the chosen values; the settings page saves them and
 * applies them with IconNormalizationStyle::apply().
 */
class IconNormalizationSettingsWidget final : public QWidget
{
    Q_OBJECT
public:
    explicit IconNormalizationSettingsWidget(QWidget *parent = nullptr);
    ~IconNormalizationSettingsWidget() override;

    /** Shows @p options without emitting changed(). */
    void setOptions(const IconNormalizationStyle::Options &options);

    /** Returns the chosen options. */
    [[nodiscard]] IconNormalizationStyle::Options options() const;

    /** Selects the defaults; emits changed() when they differ from the current choice. */
    void restoreDefaults();

    /** Returns the user-visible name of @p area, as the check boxes show it. */
    [[nodiscard]] static QString areaName(IconNormalizer::Area area);

Q_SIGNALS:
    /** Emitted when the user changes a value. */
    void changed();

private:
    void updateEnabled();

    QCheckBox *const mEnabled;
    QHash<IconNormalizer::Area, QCheckBox *> mAreas;
};
} // namespace KMail
