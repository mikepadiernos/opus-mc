/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "windowtoolbarssettingswidget.h"
#include "areavisibilitysettingswidget.h"

#include <KActionCollection>
#include <KLocalizedString>
#include <KXmlGuiWindow>
#include <QAction>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
constexpr auto configureToolBarsName = "options_configure_toolbars"_L1;
} // namespace

WindowToolBarsSettingsWidget::WindowToolBarsSettingsWidget(const QByteArray &windowClass,
                                                           const QStringList &actionNames,
                                                           const QString &unavailableText,
                                                           QWidget *parent)
    : QWidget(parent)
    , mWindowClass(windowClass)
    , mActionNames(actionNames)
    , mToolBars(new AreaVisibilitySettingsWidget(this))
    , mConfigureToolBars(new QPushButton(i18nc("@action:button", "Configure Toolbars…"), this))
{
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    mToolBars->setUnavailableText(unavailableText);
    layout->addWidget(mToolBars);
    layout->addWidget(mConfigureToolBars, 0, Qt::AlignLeading);
    connect(mToolBars, &AreaVisibilitySettingsWidget::changed, this, &WindowToolBarsSettingsWidget::changed);
    // The window's own Configure Toolbars, which its toolbars' context menu also offers.
    connect(mConfigureToolBars, &QPushButton::clicked, this, [this]() {
        if (QAction *action = mWindow ? mWindow->actionCollection()->action(configureToolBarsName) : nullptr) {
            action->trigger();
        }
    });
    load();
}

WindowToolBarsSettingsWidget::~WindowToolBarsSettingsWidget() = default;

KXmlGuiWindow *WindowToolBarsSettingsWidget::lastWindow(const QByteArray &windowClass)
{
    const QList<KMainWindow *> windows = KMainWindow::memberList();
    for (auto it = windows.crbegin(); it != windows.crend(); ++it) {
        if ((*it)->inherits(windowClass.constData())) {
            if (auto window = qobject_cast<KXmlGuiWindow *>(*it)) {
                return window;
            }
        }
    }
    return nullptr;
}

void WindowToolBarsSettingsWidget::load()
{
    mWindow = lastWindow(mWindowClass);
    QList<QAction *> actions;
    QAction *configure = nullptr;
    if (mWindow) {
        for (const QString &name : mActionNames) {
            actions.append(mWindow->actionCollection()->action(name));
        }
        configure = mWindow->actionCollection()->action(configureToolBarsName);
    }
    mToolBars->setActions(actions, {});
    mConfigureToolBars->setEnabled(configure != nullptr);
    if (configure) {
        mConfigureToolBars->setText(KLocalizedString::removeAcceleratorMarker(configure->text()));
    }
}

bool WindowToolBarsSettingsWidget::apply()
{
    return mToolBars->apply();
}
