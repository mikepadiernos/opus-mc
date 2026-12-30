/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "areavisibilitysettingswidget.h"

#include <KLocalizedString>
#include <QAction>
#include <QCheckBox>
#include <QLabel>
#include <QSignalBlocker>
#include <QVBoxLayout>

using namespace KMail;

namespace
{
/** Explains a folder section check box that is off because the accordion is off. */
void updateSectionToolTip(QCheckBox *checkBox)
{
    checkBox->setToolTip(checkBox->isEnabled() ? QString() : i18nc("@info:tooltip", "Turn on Accordion Folder List to show or hide folder sections."));
}
} // namespace

AreaVisibilitySettingsWidget::AreaVisibilitySettingsWidget(QWidget *parent)
    : QWidget(parent)
    , mAreas(new QVBoxLayout)
    , mSectionsTitle(new QLabel(i18nc("@label", "Folder sections:"), this))
    , mSections(new QVBoxLayout)
    , mUnavailable(new QLabel(i18nc("@info", "Open a main window to choose which of its areas are shown."), this))
{
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addLayout(mAreas);
    layout->addWidget(mSectionsTitle);
    layout->addLayout(mSections);
    mUnavailable->setWordWrap(true);
    layout->addWidget(mUnavailable);
    setActions({}, {});
}

AreaVisibilitySettingsWidget::~AreaVisibilitySettingsWidget() = default;

void AreaVisibilitySettingsWidget::clear()
{
    for (const Entry &entry : std::as_const(mEntries)) {
        delete entry.checkBox;
    }
    mEntries.clear();
}

void AreaVisibilitySettingsWidget::addEntries(const QList<QAction *> &actions, QVBoxLayout *layout, Kind kind)
{
    for (QAction *action : actions) {
        if (!action) {
            continue;
        }
        auto checkBox = new QCheckBox(KLocalizedString::removeAcceleratorMarker(action->text()), this);
        checkBox->setChecked(action->isChecked());
        checkBox->setEnabled(action->isEnabled());
        if (kind == Kind::Section) {
            updateSectionToolTip(checkBox);
        }
        connect(checkBox, &QCheckBox::toggled, this, &AreaVisibilitySettingsWidget::changed);
        if (kind == Kind::Accordion) {
            connect(checkBox, &QCheckBox::toggled, this, &AreaVisibilitySettingsWidget::updateSectionsEnabled);
        }
        layout->addWidget(checkBox);
        mEntries.append({action, checkBox, kind});
    }
}

void AreaVisibilitySettingsWidget::updateSectionsEnabled()
{
    const QCheckBox *accordion = nullptr;
    for (const Entry &entry : std::as_const(mEntries)) {
        if (entry.kind == Kind::Accordion) {
            accordion = entry.checkBox;
        }
    }
    if (!accordion) {
        return;
    }
    for (const Entry &entry : std::as_const(mEntries)) {
        if (entry.kind == Kind::Section) {
            entry.checkBox->setEnabled(accordion->isEnabled() && accordion->isChecked());
            updateSectionToolTip(entry.checkBox);
        }
    }
}

void AreaVisibilitySettingsWidget::setActions(const QList<QAction *> &windowAreas, const QList<QAction *> &folderSections, QAction *accordion)
{
    clear();
    addEntries(windowAreas, mAreas, Kind::Area);
    addEntries({accordion}, mAreas, Kind::Accordion);
    const auto sectionsStart = mEntries.size();
    addEntries(folderSections, mSections, Kind::Section);
    updateSectionsEnabled();
    mSectionsTitle->setVisible(mEntries.size() > sectionsStart);
    mUnavailable->setVisible(mEntries.isEmpty());
}

void AreaVisibilitySettingsWidget::setUnavailableText(const QString &text)
{
    mUnavailable->setText(text);
}

bool AreaVisibilitySettingsWidget::isShown(const QAction *action) const
{
    for (const Entry &entry : mEntries) {
        if (entry.action == action) {
            return entry.checkBox->isChecked();
        }
    }
    return false;
}

bool AreaVisibilitySettingsWidget::apply()
{
    bool changedAny = false;
    for (const Entry &entry : std::as_const(mEntries)) {
        if (entry.action && entry.action->isEnabled() && entry.action->isChecked() != entry.checkBox->isChecked()) {
            // Trigger as the menu does: some actions, such as Show Menubar, act only on triggered().
            entry.action->trigger();
            changedAny = true;
        }
    }
    return changedAny;
}

void AreaVisibilitySettingsWidget::restoreDefaults()
{
    bool changedAny = false;
    for (const Entry &entry : std::as_const(mEntries)) {
        if (entry.checkBox->isEnabled() && !entry.checkBox->isChecked()) {
            const QSignalBlocker blocker(entry.checkBox);
            entry.checkBox->setChecked(true);
            changedAny = true;
        }
        if (entry.kind == Kind::Accordion) {
            // The accordion is on by default, so its sections can be shown again too.
            updateSectionsEnabled();
        }
    }
    if (changedAny) {
        Q_EMIT changed();
    }
}
