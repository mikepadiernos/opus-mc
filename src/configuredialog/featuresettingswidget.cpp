/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "featuresettingswidget.h"

#include <KLocalizedString>

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
std::size_t index(FeatureRegistry::Feature feature)
{
    return static_cast<std::size_t>(feature);
}

QString featureLabel(FeatureRegistry::Feature feature)
{
    switch (feature) {
    case FeatureRegistry::Feature::Mail:
        return i18nc("@option:check feature area", "Mail");
    case FeatureRegistry::Feature::Calendar:
        return i18nc("@option:check feature area", "Calendar");
    case FeatureRegistry::Feature::Contacts:
        return i18nc("@option:check feature area", "Contacts");
    case FeatureRegistry::Feature::News:
        return i18nc("@option:check feature area: RSS and Atom feeds", "News");
    case FeatureRegistry::Feature::Tasks:
        return i18nc("@option:check feature area", "Tasks");
    case FeatureRegistry::Feature::Notes:
        return i18nc("@option:check feature area", "Notes");
    }
    return {};
}

QString featureDescription(FeatureRegistry::Feature feature)
{
    switch (feature) {
    case FeatureRegistry::Feature::Contacts:
        return i18nc("@info", "Browse address books in the main window. Recipient completion and the separate Address Book application work either way.");
    case FeatureRegistry::Feature::News:
        return i18nc("@info", "Read RSS and Atom feeds in the main window.");
    case FeatureRegistry::Feature::Calendar:
        return i18nc("@info", "Show calendars in the main window.");
    case FeatureRegistry::Feature::Tasks:
        return i18nc("@info", "Show to-do lists in the main window.");
    case FeatureRegistry::Feature::Notes:
        return i18nc("@info", "Show notes in the main window.");
    case FeatureRegistry::Feature::Mail:
        break;
    }
    return {};
}
} // namespace

FeatureSettingsWidget::FeatureSettingsWidget(const QList<Feature> &features, QWidget *parent)
    : QWidget(parent)
{
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});

    auto intro = new QLabel(i18nc("@info", "Mail is always available. Turn on the other areas you want on the toolbar."), this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    for (const Feature feature : FeatureRegistry::allFeatures()) {
        if (feature == Feature::Mail || !features.contains(feature)) {
            continue;
        }
        mFeatures.append(feature);
        auto checkBox = new QCheckBox(featureLabel(feature), this);
        checkBox->setObjectName(u"feature"_s + FeatureRegistry::configKey(feature));
        const QString description = featureDescription(feature);
        checkBox->setAccessibleDescription(description);
        layout->addWidget(checkBox);

        auto descriptionLabel = new QLabel(description, this);
        descriptionLabel->setWordWrap(true);
        descriptionLabel->setEnabled(false);
        descriptionLabel->setBuddy(checkBox);
        auto descriptionRow = new QHBoxLayout;
        descriptionRow->addSpacing(style()->pixelMetric(QStyle::PM_IndicatorWidth) + style()->pixelMetric(QStyle::PM_CheckBoxLabelSpacing));
        descriptionRow->addWidget(descriptionLabel, 1);
        layout->addLayout(descriptionRow);

        mCheckBoxes[index(feature)] = checkBox;
        connect(checkBox, &QCheckBox::toggled, this, [this]() {
            updateRestoreDefault();
            Q_EMIT changed();
        });
    }

    auto empty = new QLabel(i18nc("@info", "This build has no optional areas."), this);
    empty->setObjectName(u"noOptionalFeatures"_s);
    empty->setWordWrap(true);
    empty->setVisible(mFeatures.isEmpty());
    layout->addWidget(empty);

    mRestoreDefault = new QPushButton(i18nc("@action:button", "Restore Default"), this);
    mRestoreDefault->setObjectName(u"restoreDefault"_s);
    connect(mRestoreDefault, &QPushButton::clicked, this, &FeatureSettingsWidget::restoreDefaults);
    auto accounts = new QPushButton(QIcon::fromTheme(u"system-users-symbolic"_s), i18nc("@action:button", "Accounts…"), this);
    accounts->setObjectName(u"accounts"_s);
    accounts->setToolTip(i18nc("@info:tooltip", "Add or check the accounts that serve these areas"));
    connect(accounts, &QPushButton::clicked, this, &FeatureSettingsWidget::accountsRequested);
    auto buttonRow = new QHBoxLayout;
    buttonRow->addWidget(accounts);
    buttonRow->addStretch(1);
    buttonRow->addWidget(mRestoreDefault);
    layout->addLayout(buttonRow);
    layout->addStretch(1);

    updateRestoreDefault();
}

FeatureSettingsWidget::~FeatureSettingsWidget() = default;

QList<FeatureSettingsWidget::Feature> FeatureSettingsWidget::features() const
{
    return mFeatures;
}

QCheckBox *FeatureSettingsWidget::checkBox(Feature feature) const
{
    return mCheckBoxes[index(feature)];
}

void FeatureSettingsWidget::load(const FeatureRegistry &registry)
{
    for (const Feature feature : std::as_const(mFeatures)) {
        QCheckBox *box = checkBox(feature);
        const QSignalBlocker blocker(box);
        box->setChecked(registry.isEnabled(feature));
    }
    updateRestoreDefault();
}

void FeatureSettingsWidget::save(FeatureRegistry &registry) const
{
    for (const Feature feature : std::as_const(mFeatures)) {
        registry.setEnabled(feature, checkBox(feature)->isChecked());
    }
}

void FeatureSettingsWidget::restoreDefaults()
{
    bool differs = false;
    for (const Feature feature : std::as_const(mFeatures)) {
        QCheckBox *box = checkBox(feature);
        const bool wanted = FeatureRegistry::defaultEnabled(feature);
        if (box->isChecked() != wanted) {
            differs = true;
            const QSignalBlocker blocker(box);
            box->setChecked(wanted);
        }
    }
    updateRestoreDefault();
    if (differs) {
        Q_EMIT changed();
    }
}

void FeatureSettingsWidget::updateRestoreDefault()
{
    bool atDefaults = true;
    for (const Feature feature : std::as_const(mFeatures)) {
        if (checkBox(feature)->isChecked() != FeatureRegistry::defaultEnabled(feature)) {
            atDefaults = false;
            break;
        }
    }
    mRestoreDefault->setEnabled(!atDefaults);
}
} // namespace KMail
