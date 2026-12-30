/*
 * kmail: KDE mail client
 * SPDX-FileCopyrightText: 1996-1998 Stefan Taferner <taferner@kde.org>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#pragma once

#include "kmail_export.h"

#include <kxmlguiwindow.h>

#include <QByteArray>
#include <QPointer>

class KMMainWidget;
class KToggleAction;
class QLabel;
class KHamburgerMenu;
class KToggleFullScreenAction;
namespace KMail
{
class AccountsWindow;
class AccountSyncTracker;
class OperationLog;
class OperationsWindow;
class FeatureRegistry;
class FeatureSelector;
class FeatureWorkspaceStack;
class PendingKeys;
class StatusIndicators;
class MainToolBarActions;
}
namespace KPIM
{
class ProgressStatusBarWidget;
}

class KMAIL_EXPORT KMMainWin : public KXmlGuiWindow
{
    Q_OBJECT

public:
    // the main window needs to have a name since else restoring the window
    // settings by kwin doesn't work
    explicit KMMainWin(QWidget *parent = nullptr);
    ~KMMainWin() override;
    KMMainWidget *mainKMWidget() const;

    /// Same as KMMainWin::restore(), except that it also restores the docked state,
    /// which we have saved in saveProperties().
    bool restoreDockedState(int number);

    void showAndActivateWindow();
public Q_SLOTS:
    void displayStatusMessage(const QString &);
    void slotEditToolbars();
    void slotUpdateGui();
    void setupStatusBar();

protected:
    /// Reimplemented to save the docked state
    void saveProperties(KConfigGroup &) override;

    bool queryClose() override;
    /// Wraps a replaced widget style again, so icon normalization and line visibility survive a style change.
    void changeEvent(QEvent *event) override;

protected Q_SLOTS:
    void slotQuit();

private:
    KMAIL_NO_EXPORT void applyStyleOptions();
    KMAIL_NO_EXPORT void slotConfigureShortcuts();
    KMAIL_NO_EXPORT void slotToggleMenubar(bool dontShowWarning);
    KMAIL_NO_EXPORT void updateHamburgerMenu();
    KMAIL_NO_EXPORT void applyDefaultMainToolBarPlacement();
    KMAIL_NO_EXPORT void setupMainToolBarActions();
    KMAIL_NO_EXPORT void showAccountsWindow();
    KMAIL_NO_EXPORT void showOperationsWindow();
    KMAIL_NO_EXPORT void setupStatusIndicators();
    KMAIL_NO_EXPORT void showOutbox();
    /** Opens the feature selector from @p from, in this window; returns whether it opened. */
    KMAIL_NO_EXPORT bool openFeatureChoice(QWidget *from);
    KMAIL_NO_EXPORT void slotShortcutSaved();
    KMAIL_NO_EXPORT void slotFullScreen(bool t);
    KPIM::ProgressStatusBarWidget *mProgressBar = nullptr;
    KMMainWidget *mKMMainWidget = nullptr;
    KToggleAction *mShowMenuBarAction = nullptr;
    QLabel *const mMessageLabel;
    KHamburgerMenu *mHamburgerMenu = nullptr;
    KToggleFullScreenAction *mShowFullScreenAction = nullptr;
    KMail::MainToolBarActions *mMainToolBarActions = nullptr;
    KMail::FeatureWorkspaceStack *mWorkspaceStack = nullptr;
    KMail::FeatureRegistry *mFeatureRegistry = nullptr;
    KMail::FeatureSelector *mFeatureSelector = nullptr;
    QPointer<KMail::AccountsWindow> mAccountsWindow;
    KMail::OperationLog *mOperationLog = nullptr;
    QPointer<KMail::OperationsWindow> mOperationsWindow;
    int mActiveOperationCount = 0;
    KMail::StatusIndicators *mStatusIndicators = nullptr;
    /** Each account's sync, refused sign-in, and last successful sync, from startup. */
    KMail::AccountSyncTracker *mAccountSync = nullptr;
    KMail::PendingKeys *mPendingKeys = nullptr;
    /** The failed operations as last saved, so unchanged ones are not written again. */
    QByteArray mSavedOperationFailures;
    bool mReallyClose = false;
};
