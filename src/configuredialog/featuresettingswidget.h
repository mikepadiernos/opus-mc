/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "features/featureregistry.h"

#include <QWidget>

#include <array>

class QCheckBox;
class QPushButton;

namespace KMail
{
/**
 * Settings controls that turn optional feature areas on or off.
 *
 * Only features compiled into this build are offered; Mail is always on and is
 * not listed. Each choice has a short description of what it adds and what
 * keeps working without it. Restore Default returns every choice to
 * FeatureRegistry::defaultEnabled().
 *
 * The widget only holds the choices; the settings page saves them with save(),
 * and the main window applies them when the configuration changes.
 */
class FeatureSettingsWidget final : public QWidget
{
    Q_OBJECT
public:
    using Feature = FeatureRegistry::Feature;

    /** Offers a choice for each feature in @p features other than Mail. */
    explicit FeatureSettingsWidget(const QList<Feature> &features = FeatureRegistry::compiledFeatures(), QWidget *parent = nullptr);
    ~FeatureSettingsWidget() override;

    /** Returns the features offered, in toolbar order. */
    [[nodiscard]] QList<Feature> features() const;

    /** Returns the check box for @p feature, or nullptr when it is not offered. */
    [[nodiscard]] QCheckBox *checkBox(Feature feature) const;

    /** Shows the choices saved in @p registry without emitting changed(). */
    void load(const FeatureRegistry &registry);

    /** Saves the shown choices to @p registry. */
    void save(FeatureRegistry &registry) const;

    /** Shows the default choices. Emits changed() when this differs from the current choices. */
    void restoreDefaults();

Q_SIGNALS:
    /** Emitted when the user changes a choice. */
    void changed();

    /** Asks for the Accounts window, where the accounts that serve the areas are set up. */
    void accountsRequested();

private:
    void updateRestoreDefault();

    QList<Feature> mFeatures;
    std::array<QCheckBox *, 6> mCheckBoxes = {};
    QPushButton *mRestoreDefault = nullptr;
};
} // namespace KMail
