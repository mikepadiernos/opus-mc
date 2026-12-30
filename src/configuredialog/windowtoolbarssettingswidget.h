/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QPointer>
#include <QStringList>
#include <QWidget>

class KXmlGuiWindow;
class QPushButton;

namespace KMail
{
class AreaVisibilitySettingsWidget;

/**
 * Settings controls for the toolbars of a secondary window, such as the
 * composer or a message opened in its own window (#408).
 *
 * The check boxes mirror the window's View menu toolbar actions, as
 * AreaVisibilitySettingsWidget does for the main window, and Configure
 * Toolbars… opens the window's toolbar editor. Toolbars are part of a
 * window's saved state, so the controls act on the most recently opened
 * window of the class; with none open, they explain how to open one.
 */
class WindowToolBarsSettingsWidget final : public QWidget
{
    Q_OBJECT
public:
    /**
     * @p windowClass is the class name of the windows, such as KMComposerWin,
     * @p actionNames their View menu actions that show toolbars, and
     * @p unavailableText the explanation shown when none is open.
     */
    WindowToolBarsSettingsWidget(const QByteArray &windowClass, const QStringList &actionNames, const QString &unavailableText, QWidget *parent = nullptr);
    ~WindowToolBarsSettingsWidget() override;

    /** Returns the most recently opened window of class @p windowClass, or nullptr. */
    [[nodiscard]] static KXmlGuiWindow *lastWindow(const QByteArray &windowClass);

    /** Shows the toolbars of the most recently opened window, without emitting changed(). */
    void load();

    /** Sets the window's toolbars to the check boxes; returns whether any changed. */
    bool apply();

Q_SIGNALS:
    /** Emitted when the user changes a value. */
    void changed();

private:
    const QByteArray mWindowClass;
    const QStringList mActionNames;
    AreaVisibilitySettingsWidget *const mToolBars;
    QPushButton *const mConfigureToolBars;
    QPointer<KXmlGuiWindow> mWindow;
};
} // namespace KMail
