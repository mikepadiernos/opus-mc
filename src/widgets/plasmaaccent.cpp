/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "plasmaaccent.h"

#include <KColorScheme>
#include <KColorUtils>
#include <KConfig>
#include <KConfigGroup>

#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMenu>
#include <QPointer>
#include <QStandardPaths>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
/** The property through which KColorSchemeManager, KColorScheme, and Plasma's platform theme share the scheme shown. */
constexpr auto schemePathProperty = "KDE_COLOR_SCHEME_PATH";

/** The share of the accent in the selection background, as in Plasma's color settings. */
constexpr double selectionAccentShare = 0.7;

QString currentSchemePath()
{
    return qApp ? qApp->property(schemePathProperty).toString() : QString();
}
}

QColor PlasmaAccent::accentColor(const KConfigBase &globals)
{
    const KConfigGroup general = globals.group(u"General"_s);
    // Without the key, Plasma takes the accent from the scheme.
    if (!general.hasKey("AccentColor")) {
        return {};
    }
    const QColor accent = general.readEntry("AccentColor", QColor());
    return accent.isValid() && accent.alpha() > 0 ? accent : QColor();
}

QColor PlasmaAccent::selectionBackground(const QColor &accent, const QColor &viewBackground)
{
    if (!viewBackground.isValid()) {
        return accent;
    }
    const auto mix = [](double a, double b) {
        return a * selectionAccentShare + b * (1.0 - selectionAccentShare);
    };
    return QColor::fromRgbF(mix(accent.redF(), viewBackground.redF()),
                            mix(accent.greenF(), viewBackground.greenF()),
                            mix(accent.blueF(), viewBackground.blueF()))
        .toRgb();
}

QColor PlasmaAccent::selectionForeground(const QColor &background)
{
    // WCAG's minimum contrast for text.
    return KColorUtils::contrastRatio(background, Qt::white) < 4.5 ? QColor(Qt::black) : QColor(Qt::white);
}

QColor PlasmaAccent::readableLink(const QColor &accent, const QColor &background)
{
    if (!background.isValid() || KColorUtils::contrastRatio(background, accent) >= 5.0) {
        return accent;
    }
    return KColorUtils::luma(accent) > KColorUtils::luma(background) ? KColorUtils::lighten(accent) : KColorUtils::darken(accent);
}

bool PlasmaAccent::writeAccentedScheme(const QString &schemePath, const QColor &accent, const QString &outputPath)
{
    if (!accent.isValid() || !QFileInfo::exists(schemePath)) {
        return false;
    }
    QDir().mkpath(QFileInfo(outputPath).absolutePath());
    QFile::remove(outputPath);
    if (!QFile::copy(schemePath, outputPath)) {
        return false;
    }
    // Installed schemes are read-only, and so is their copy.
    QFile::setPermissions(outputPath, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);

    KConfig scheme(outputPath, KConfig::SimpleConfig);
    const QColor viewBackground = scheme.group(u"Colors:View"_s).readEntry("BackgroundNormal", QColor());
    static const QStringList colorSets{u"Colors:View"_s,
                                       u"Colors:Window"_s,
                                       u"Colors:Button"_s,
                                       u"Colors:Selection"_s,
                                       u"Colors:Tooltip"_s,
                                       u"Colors:Complementary"_s,
                                       u"Colors:Header"_s};
    for (const QString &name : colorSets) {
        // A scheme without header colors would look as if it had some.
        if (name == "Colors:Header"_L1 && !scheme.hasGroup(name)) {
            continue;
        }
        KConfigGroup set = scheme.group(name);
        const QColor background = set.readEntry("BackgroundNormal", viewBackground);
        set.writeEntry("ForegroundActive", accent);
        set.writeEntry("DecorationFocus", accent);
        set.writeEntry("DecorationHover", accent);
        set.writeEntry("ForegroundLink", readableLink(accent, background));
        if (name == "Colors:Selection"_L1) {
            const QColor selection = selectionBackground(accent, viewBackground);
            set.writeEntry("BackgroundNormal", selection);
            set.writeEntry("BackgroundAlternate", selection);
            set.writeEntry("ForegroundNormal", selectionForeground(selection));
            set.writeEntry("ForegroundInactive", selectionForeground(selection));
        } else if (name == "Colors:Button"_L1) {
            set.writeEntry("BackgroundAlternate", selectionBackground(accent, background));
        }
    }
    return scheme.sync();
}

void PlasmaAccent::checkActiveScheme(QMenu *menu, const QString &schemePath)
{
    if (!menu) {
        return;
    }
    const auto actions = menu->actions();
    for (QAction *action : actions) {
        if (action->isCheckable() && action->data().toString() == schemePath) {
            action->setChecked(true);
            return;
        }
    }
}

bool PlasmaAccent::isPlasmaSession()
{
    const QStringList desktops = qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(u':', Qt::SkipEmptyParts);
    return desktops.contains(u"KDE"_s, Qt::CaseInsensitive);
}

PlasmaAccentFollower::PlasmaAccentFollower(KSharedConfigPtr globals, const QString &cacheDirectory, QObject *parent)
    : QObject(parent)
    , mGlobals(std::move(globals))
    , mWatcher(KConfigWatcher::create(mGlobals))
    , mCacheDirectory(cacheDirectory)
{
    // Plasma's color settings tell running apps when the accent changes.
    connect(mWatcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group, const QByteArrayList &names) {
        if (group.name() == "General"_L1 && names.contains("AccentColor")) {
            refresh();
        }
    });
    // A scheme chosen in the menu or the settings replaces the palette.
    qApp->installEventFilter(this);
}

PlasmaAccentFollower::~PlasmaAccentFollower() = default;

PlasmaAccentFollower *PlasmaAccentFollower::instance()
{
    static QPointer<PlasmaAccentFollower> follower;
    if (!follower) {
        const QString cache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + u"/color-schemes"_s;
        follower = new PlasmaAccentFollower(KSharedConfig::openConfig(u"kdeglobals"_s), cache, qApp);
    }
    return follower;
}

bool PlasmaAccentFollower::isEnabled() const
{
    return mEnabled;
}

void PlasmaAccentFollower::setEnabled(bool enabled)
{
    if (mEnabled == enabled) {
        return;
    }
    mEnabled = enabled;
    if (mEnabled) {
        apply();
    } else {
        restore();
    }
}

void PlasmaAccentFollower::refresh()
{
    mGlobals->reparseConfiguration();
    if (mEnabled) {
        apply();
    }
}

QString PlasmaAccentFollower::accentedPath() const
{
    return mAccentedPath;
}

QString PlasmaAccentFollower::sourcePath() const
{
    return mSourcePath;
}

bool PlasmaAccentFollower::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == qApp && event->type() == QEvent::ApplicationPaletteChange && mEnabled && !mPending) {
        const QString current = currentSchemePath();
        if (current.isEmpty()) {
            // The platform's scheme, such as Plasma's, which carries the accent already.
            mSourcePath.clear();
            mAccentedPath.clear();
        } else if (current != mAccentedPath) {
            // Not while the palette is being changed: once it has settled.
            mPending = true;
            QMetaObject::invokeMethod(this, &PlasmaAccentFollower::apply, Qt::QueuedConnection);
        }
    }
    return QObject::eventFilter(watched, event);
}

void PlasmaAccentFollower::apply()
{
    mPending = false;
    if (!mEnabled) {
        return;
    }
    const QString current = currentSchemePath();
    if (current.isEmpty()) {
        return;
    }
    const bool showingAccent = !mAccentedPath.isEmpty() && current == mAccentedPath;
    const QString source = showingAccent ? mSourcePath : current;
    const QColor accent = PlasmaAccent::accentColor(*mGlobals);
    if (!accent.isValid()) {
        // Plasma takes the accent from the scheme now.
        restore();
        return;
    }
    if (showingAccent && accent == mAccent) {
        return;
    }
    const QString output = mCacheDirectory + u'/' + QFileInfo(source).completeBaseName() + u"-accent.colors"_s;
    if (!PlasmaAccent::writeAccentedScheme(source, accent, output)) {
        return;
    }
    mSourcePath = source;
    mAccentedPath = output;
    mAccent = accent;
    show(output);
}

void PlasmaAccentFollower::restore()
{
    const QString current = currentSchemePath();
    const QString source = mSourcePath;
    const bool showingAccent = !mAccentedPath.isEmpty() && current == mAccentedPath;
    mAccentedPath.clear();
    mAccent = QColor();
    if (showingAccent && !source.isEmpty()) {
        show(source);
    }
}

void PlasmaAccentFollower::show(const QString &schemePath)
{
    // The copy is rewritten in place when the accent changes; KColorScheme must not keep the old one.
    KSharedConfigPtr scheme = KSharedConfig::openConfig(schemePath);
    scheme->reparseConfiguration();
    // As KColorSchemeManager does: the property first, since the platform theme reads it on the palette change.
    qApp->setProperty(schemePathProperty, schemePath);
    qApp->setPalette(KColorScheme::createApplicationPalette(scheme));
}
} // namespace KMail

#include "moc_plasmaaccent.cpp"
