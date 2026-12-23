/*
  SPDX-FileCopyrightText: 2013-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "configuremiscpage.h"
#include "configuredialog/featuresettingswidget.h"
#include <PimCommon/ConfigureImmutableWidgetUtils>
using namespace PimCommon::ConfigureImmutableWidgetUtils;
#include "kmkernel.h"
#include "kmmainwidget.h"
#include "settings/kmailsettings.h"
#include "ui_miscpagemaintab.h"
#include "widgets/maintoolbaractions.h"
#include <MailCommon/FolderRequester>
#include <MessageViewer/InvitationSettings>
#include <MessageViewer/MessageViewerSettings>
#include <MessageViewer/PrintingSettings>

#include <KLocalizedString>
#include <QAction>
#include <QHBoxLayout>
#include <QVBoxLayout>

#if KMAIL_WITH_KUSERFEEDBACK
#include <KUserFeedback/FeedbackConfigWidget>
#endif

using namespace MailCommon;
using namespace Qt::Literals::StringLiterals;

QString MiscPage::helpAnchor() const
{
    return u"configure-misc"_s;
}

MiscPage::MiscPage(QObject *parent, const KPluginMetaData &data)
    : ConfigModuleWithTabs(parent, data)
{
    auto folderTab = new MiscPageFolderTab();
    addTab(folderTab, i18n("Folders"));

    auto inviteTab = new MiscPageInviteTab();
    addTab(inviteTab, i18n("Invitations"));

    auto printingTab = new MiscPagePrintingTab();
    addTab(printingTab, i18n("Printing"));

    auto featuresTab = new MiscPageFeaturesTab();
    addTab(featuresTab, i18nc("@title:tab optional areas such as Contacts", "Features"));
#if KMAIL_WITH_KUSERFEEDBACK
    auto userFeedBackTab = new KuserFeedBackPageTab();
    addTab(userFeedBackTab, i18n("User Feedback"));
#endif
}

QString MiscPageFolderTab::helpAnchor() const
{
    return u"configure-misc-folders"_s;
}

MiscPageFolderTab::MiscPageFolderTab(QWidget *parent)
    : ConfigModuleTab(parent)
    , mMMTab(std::make_unique<Ui_MiscMainTab>())
{
    mMMTab->setupUi(this);
    // replace QWidget with FolderRequester. Promote to doesn't work due to the custom constructor
    auto layout = new QHBoxLayout;
    layout->setContentsMargins({});
    mMMTab->mOnStartupOpenFolder->setLayout(layout);
    mOnStartupOpenFolder = new FolderRequester(mMMTab->mOnStartupOpenFolder);
    layout->addWidget(mOnStartupOpenFolder);

    connect(mMMTab->mDelayedMarkTime, &QSpinBox::valueChanged, this, &MiscPageFolderTab::slotEmitChanged);
    connect(mMMTab->mDelayedMarkAsRead, &QAbstractButton::toggled, mMMTab->mDelayedMarkTime, &QWidget::setEnabled);
    connect(mMMTab->mDelayedMarkAsRead, &QAbstractButton::toggled, this, &ConfigModuleTab::slotEmitChanged);
    connect(mOnStartupOpenFolder, &MailCommon::FolderRequester::folderChanged, this, &MiscPageFolderTab::slotEmitChanged);
    connect(mMMTab->kcfg_StartSpecificFolderAtStartup, &QCheckBox::toggled, mOnStartupOpenFolder, &MailCommon::FolderRequester::setEnabled);
}

MiscPageFolderTab::~MiscPageFolderTab() = default;

void MiscPageFolderTab::doLoadFromGlobalSettings()
{
    loadWidget(mMMTab->mDelayedMarkAsRead, MessageViewer::MessageViewerSettings::self()->delayedMarkAsReadItem());
    loadWidget(mMMTab->mDelayedMarkTime, MessageViewer::MessageViewerSettings::self()->delayedMarkTimeItem());
    mOnStartupOpenFolder->setEnabled(KMailSettings::self()->startSpecificFolderAtStartup());

    doLoadOther();
}

void MiscPageFolderTab::doResetToDefaultsOther()
{
    const bool bUseDefaultsKMail = KMailSettings::self()->useDefaults(true);
    const bool bUseDefaults = MessageViewer::MessageViewerSettings::self()->useDefaults(true);
    doLoadFromGlobalSettings();
    KMailSettings::self()->useDefaults(bUseDefaultsKMail);
    MessageViewer::MessageViewerSettings::self()->useDefaults(bUseDefaults);
}

void MiscPageFolderTab::doLoadOther()
{
    mOnStartupOpenFolder->setCollection(Akonadi::Collection(KMailSettings::self()->startupFolder()));
}

void MiscPageFolderTab::save()
{
    KMailSettings::self()->setStartupFolder(mOnStartupOpenFolder->collection().id());

    saveCheckBox(mMMTab->mDelayedMarkAsRead, MessageViewer::MessageViewerSettings::self()->delayedMarkAsReadItem());
    saveSpinBox(mMMTab->mDelayedMarkTime, MessageViewer::MessageViewerSettings::self()->delayedMarkTimeItem());
}

MiscPageInviteTab::MiscPageInviteTab(QWidget *parent)
    : ConfigModuleTab(parent)
    , mInvitationUi(new MessageViewer::InvitationSettings(this))
{
    auto l = new QHBoxLayout(this);
    l->setContentsMargins({});
    l->addWidget(mInvitationUi);
    connect(mInvitationUi, &MessageViewer::InvitationSettings::changed, this, &MiscPageInviteTab::slotEmitChanged);
}

void MiscPageInviteTab::doLoadFromGlobalSettings()
{
    mInvitationUi->doLoadFromGlobalSettings();
}

void MiscPageInviteTab::save()
{
    mInvitationUi->save();
}

void MiscPageInviteTab::doResetToDefaultsOther()
{
    mInvitationUi->doResetToDefaultsOther();
}

MiscPagePrintingTab::MiscPagePrintingTab(QWidget *parent)
    : ConfigModuleTab(parent)
    , mPrintingUi(new MessageViewer::PrintingSettings(this))
{
    auto l = new QHBoxLayout(this);
    l->setContentsMargins({});
    l->addWidget(mPrintingUi);
    connect(mPrintingUi, &MessageViewer::PrintingSettings::changed, this, &MiscPagePrintingTab::slotEmitChanged);
}

void MiscPagePrintingTab::doLoadFromGlobalSettings()
{
    mPrintingUi->doLoadFromGlobalSettings();
}

void MiscPagePrintingTab::doResetToDefaultsOther()
{
    mPrintingUi->doResetToDefaultsOther();
}

void MiscPagePrintingTab::save()
{
    mPrintingUi->save();
}

MiscPageFeaturesTab::MiscPageFeaturesTab(QWidget *parent)
    : ConfigModuleTab(parent)
    , mFeatureSettings(new KMail::FeatureSettingsWidget(KMail::FeatureRegistry::compiledFeatures(), this))
{
    auto layout = new QVBoxLayout(this);
    layout->addWidget(mFeatureSettings);
    connect(mFeatureSettings, &KMail::FeatureSettingsWidget::changed, this, &ConfigModuleTab::slotEmitChanged);
    connect(mFeatureSettings, &KMail::FeatureSettingsWidget::accountsRequested, this, []() {
        // The main window owns the Accounts window; its action opens or raises it.
        KMMainWidget *mainWidget = KMKernel::self() ? KMKernel::self()->getKMMainWidget() : nullptr;
        if (!mainWidget) {
            return;
        }
        if (auto action = mainWidget->window()->findChild<QAction *>(QLatin1StringView(KMail::MainToolBarActions::accountsActionName))) {
            action->trigger();
        }
    });
}

namespace
{
KSharedConfig::Ptr featureConfig()
{
    return KMKernel::self() ? KMKernel::self()->config() : KSharedConfig::openConfig(u"kmail2rc"_s);
}
}

void MiscPageFeaturesTab::doLoadOther()
{
    mFeatureSettings->load(KMail::FeatureRegistry(featureConfig()));
}

void MiscPageFeaturesTab::doResetToDefaultsOther()
{
    mFeatureSettings->restoreDefaults();
}

void MiscPageFeaturesTab::save()
{
    // The main window re-reads the choices when the configuration changes.
    KMail::FeatureRegistry registry(featureConfig());
    mFeatureSettings->save(registry);
}

#if KMAIL_WITH_KUSERFEEDBACK
KuserFeedBackPageTab::KuserFeedBackPageTab(QWidget *parent)
    : ConfigModuleTab(parent)
    , mUserFeedbackWidget(new KUserFeedback::FeedbackConfigWidget(this))
{
    auto l = new QHBoxLayout(this);
    l->setContentsMargins({});
    l->addWidget(mUserFeedbackWidget);
    connect(mUserFeedbackWidget, &KUserFeedback::FeedbackConfigWidget::configurationChanged, this, &KuserFeedBackPageTab::slotEmitChanged);

    if (KMKernel::self()) {
        mUserFeedbackWidget->setFeedbackProvider(KMKernel::self()->userFeedbackProvider());
    }
}

void KuserFeedBackPageTab::save()
{
    if (KMKernel::self()) {
        // set current active mode + write back the config for future starts
        KMKernel::self()->userFeedbackProvider()->setTelemetryMode(mUserFeedbackWidget->telemetryMode());
        KMKernel::self()->userFeedbackProvider()->setSurveyInterval(mUserFeedbackWidget->surveyInterval());
    }
}

void KuserFeedBackPageTab::doResetToDefaultsOther()
{
    if (KMKernel::self()) {
        mUserFeedbackWidget->setFeedbackProvider(KMKernel::self()->userFeedbackProvider());
    }
}

void KuserFeedBackPageTab::doLoadFromGlobalSettings()
{
    if (KMKernel::self()) {
        mUserFeedbackWidget->setFeedbackProvider(KMKernel::self()->userFeedbackProvider());
    }
}

#endif

#include "moc_configuremiscpage.cpp"
