/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "featureregistry.h"

#include "config-kmail.h"
#include "widgets/featureworkspacestack.h"

#include <KConfigGroup>
#include <KLocalizedString>

#include <QMetaEnum>
#include <QPointer>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
QString displayName(FeatureRegistry::Feature feature)
{
    switch (feature) {
    case FeatureRegistry::Feature::Mail:
        return i18nc("@info feature area", "Mail");
    case FeatureRegistry::Feature::Calendar:
        return i18nc("@info feature area", "Calendar");
    case FeatureRegistry::Feature::Contacts:
        return i18nc("@info feature area", "Contacts");
    case FeatureRegistry::Feature::News:
        return i18nc("@info feature area: RSS and Atom feeds", "News");
    case FeatureRegistry::Feature::Tasks:
        return i18nc("@info feature area", "Tasks");
    case FeatureRegistry::Feature::Notes:
        return i18nc("@info feature area", "Notes");
    }
    return {};
}
} // namespace

QList<FeatureRegistry::Feature> FeatureRegistry::compiledFeatures()
{
    QList<Feature> features{Feature::Mail};
#if OPUS_MC_WITH_CALENDAR
    features.append(Feature::Calendar);
#endif
#if OPUS_MC_WITH_CONTACTS_WORKSPACE
    features.append(Feature::Contacts);
#endif
#if OPUS_MC_WITH_NEWS
    features.append(Feature::News);
#endif
#if OPUS_MC_WITH_TASKS
    features.append(Feature::Tasks);
#endif
#if OPUS_MC_WITH_NOTES
    features.append(Feature::Notes);
#endif
    return features;
}

QList<FeatureRegistry::Feature> FeatureRegistry::allFeatures()
{
    return {Feature::Mail, Feature::Calendar, Feature::Contacts, Feature::News, Feature::Tasks, Feature::Notes};
}

QString FeatureRegistry::configKey(Feature feature)
{
    return QString::fromLatin1(QMetaEnum::fromType<Feature>().valueToKey(static_cast<int>(feature)));
}

bool FeatureRegistry::defaultEnabled(Feature feature)
{
    Q_UNUSED(feature)
    // Areas are on once they are available; whether they are built and their
    // services are present decides the rest.
    return true;
}

FeatureRegistry::FeatureRegistry(KSharedConfig::Ptr config, const QList<Feature> &built, QObject *parent)
    : QObject(parent)
    , mConfig(std::move(config))
{
    for (const Feature feature : built) {
        mBuilt[index(feature)] = true;
    }
    mBuilt[index(Feature::Mail)] = true;
    mBackendAvailable.fill(true);
    readConfig();
}

FeatureRegistry::~FeatureRegistry() = default;

void FeatureRegistry::readConfig()
{
    const KConfigGroup group = mConfig->group(QLatin1StringView(configGroupName));
    for (const Feature feature : allFeatures()) {
        mEnabled[index(feature)] = group.readEntry(configKey(feature), defaultEnabled(feature));
    }
    mEnabled[index(Feature::Mail)] = true;
}

bool FeatureRegistry::isBuilt(Feature feature) const
{
    return mBuilt[index(feature)];
}

bool FeatureRegistry::isEnabled(Feature feature) const
{
    return mEnabled[index(feature)];
}

bool FeatureRegistry::isBackendAvailable(Feature feature) const
{
    return mBackendAvailable[index(feature)];
}

FeatureRegistry::State FeatureRegistry::state(Feature feature) const
{
    if (!isBuilt(feature)) {
        return State::NotBuilt;
    }
    if (!isEnabled(feature)) {
        return State::Disabled;
    }
    if (!isBackendAvailable(feature)) {
        return State::BackendUnavailable;
    }
    return State::Available;
}

bool FeatureRegistry::isActive(Feature feature) const
{
    return state(feature) == State::Available;
}

QString FeatureRegistry::unavailableReason(Feature feature) const
{
    const QString name = displayName(feature);
    switch (state(feature)) {
    case State::NotBuilt:
        return i18nc("@info:tooltip %1 is a feature area such as News", "%1 is not included in this build", name);
    case State::Disabled:
        return i18nc("@info:tooltip %1 is a feature area such as News", "%1 is turned off", name);
    case State::BackendUnavailable:
        return i18nc("@info:tooltip %1 is a feature area such as News", "%1 is unavailable because the service it needs is not running", name);
    case State::Available:
        break;
    }
    return {};
}

std::array<FeatureRegistry::State, FeatureRegistry::featureCount> FeatureRegistry::states() const
{
    std::array<State, featureCount> result = {};
    for (const Feature feature : allFeatures()) {
        result[index(feature)] = state(feature);
    }
    return result;
}

void FeatureRegistry::announceChanges(const std::array<State, featureCount> &before)
{
    for (const Feature feature : allFeatures()) {
        const State now = state(feature);
        if (now != before[index(feature)]) {
            Q_EMIT stateChanged(feature, now);
        }
    }
}

void FeatureRegistry::setEnabled(Feature feature, bool enabled)
{
    if (feature == Feature::Mail) {
        return;
    }
    const auto before = states();
    KConfigGroup group = mConfig->group(QLatin1StringView(configGroupName));
    if (enabled == defaultEnabled(feature)) {
        group.deleteEntry(configKey(feature));
    } else {
        group.writeEntry(configKey(feature), enabled);
    }
    mConfig->sync();
    mEnabled[index(feature)] = enabled;
    announceChanges(before);
}

void FeatureRegistry::setBackendAvailable(Feature feature, bool available)
{
    if (feature == Feature::Mail) {
        return;
    }
    const auto before = states();
    mBackendAvailable[index(feature)] = available;
    announceChanges(before);
}

void FeatureRegistry::reload()
{
    const auto before = states();
    mConfig->reparseConfiguration();
    readConfig();
    announceChanges(before);
}

void bindFeatureShell(FeatureRegistry *registry, MainToolBarActions *toolBar, FeatureWorkspaceStack *stack)
{
    const QPointer<FeatureRegistry> guardedRegistry(registry);
    const QPointer<FeatureWorkspaceStack> guardedStack(stack);
    const QPointer<MainToolBarActions> guardedToolBar(toolBar);
    const auto apply = [guardedRegistry, guardedToolBar, guardedStack](FeatureRegistry::Feature feature) {
        if (feature == FeatureRegistry::Feature::Mail || !guardedRegistry || !guardedToolBar || !guardedStack) {
            return;
        }
        const bool active = guardedRegistry->isActive(feature);
        guardedToolBar->setFeatureAvailable(feature,
                                            active && guardedStack->hasWorkspace(feature),
                                            active ? QString() : guardedRegistry->unavailableReason(feature));
        if (!active && guardedStack->currentFeature() == feature) {
            // Hide, do not destroy: the workspace keeps any unsaved edits.
            guardedStack->showFeature(FeatureRegistry::Feature::Mail);
        }
    };
    for (const FeatureRegistry::Feature feature : FeatureRegistry::allFeatures()) {
        apply(feature);
    }
    QObject::connect(registry, &FeatureRegistry::stateChanged, toolBar, apply);
}
} // namespace KMail
