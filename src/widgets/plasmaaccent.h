/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KConfigWatcher>
#include <KSharedConfig>

#include <QColor>
#include <QObject>
#include <QString>

class KConfigBase;
class QMenu;

namespace KMail
{
/**
 * The Plasma accent color over a color scheme the user chose for the app (#430).
 *
 * Plasma's color settings write the accent into the system color scheme, so an
 * app that follows Plasma gets it for free. A scheme chosen in
 * Settings > Window Color Scheme is read from its own file and loses it.
 * These functions apply the accent to a copy of that file the way Plasma's
 * settings do: focus, hover, active text, and links in every color set, and a
 * selection blended from the accent.
 */
namespace PlasmaAccent
{
/** Returns the accent from Plasma's settings, @p globals being kdeglobals, or an invalid color when the accent comes from the scheme. */
[[nodiscard]] QColor accentColor(const KConfigBase &globals);

/** Returns the selection background: the accent blended over @p viewBackground, as Plasma does. */
[[nodiscard]] QColor selectionBackground(const QColor &accent, const QColor &viewBackground);

/** Returns black or white, whichever reads at least as well on @p background. */
[[nodiscard]] QColor selectionForeground(const QColor &background);

/** Returns the accent for links on @p background, lightened or darkened when it is hard to read. */
[[nodiscard]] QColor readableLink(const QColor &accent, const QColor &background);

/** Writes @p schemePath with @p accent applied to @p outputPath, replacing it; returns false when it cannot. */
bool writeAccentedScheme(const QString &schemePath, const QColor &accent, const QString &outputPath);

/** Checks the item of the Window Color Scheme @p menu for @p schemePath; an empty path is the automatic scheme. */
void checkActiveScheme(QMenu *menu, const QString &schemePath);

/** Returns whether the session is Plasma, where the automatic scheme already carries the accent. */
[[nodiscard]] bool isPlasmaSession();
}

/**
 * Keeps the Plasma accent over the scheme the app shows (#430).
 *
 * Whenever the application palette comes from a color scheme file, the
 * follower swaps in an accented copy of that file, both as the palette and as
 * the scheme KColorScheme reads. It does the same again when the Plasma accent
 * changes, and puts the plain scheme back when the accent is turned off or
 * Plasma takes its accent from the scheme. The automatic scheme on Plasma
 * comes from the platform and is left alone: it carries the accent already.
 */
class PlasmaAccentFollower : public QObject
{
    Q_OBJECT
public:
    /** Follows @p globals (kdeglobals) and writes accented copies in @p cacheDirectory. */
    PlasmaAccentFollower(KSharedConfigPtr globals, const QString &cacheDirectory, QObject *parent = nullptr);
    ~PlasmaAccentFollower() override;

    /** Returns the follower of the application, reading kdeglobals, created on first use. */
    static PlasmaAccentFollower *instance();

    [[nodiscard]] bool isEnabled() const;
    void setEnabled(bool enabled);

    /** Reads the accent again and applies it, or puts the plain scheme back. */
    void refresh();

    /** Returns the accented copy shown now, or an empty string. */
    [[nodiscard]] QString accentedPath() const;
    /** Returns the scheme the accented copy was made from, or an empty string. */
    [[nodiscard]] QString sourcePath() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void apply();
    void restore();
    void show(const QString &schemePath);

    KSharedConfigPtr mGlobals;
    KConfigWatcher::Ptr mWatcher;
    QString mCacheDirectory;
    QString mSourcePath;
    QString mAccentedPath;
    QColor mAccent;
    bool mEnabled = false;
    bool mPending = false;
};
}
