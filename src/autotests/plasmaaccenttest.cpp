/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/plasmaaccent.h"

#include <KColorScheme>
#include <KColorUtils>
#include <KConfig>
#include <KConfigGroup>

#include <QActionGroup>
#include <QApplication>
#include <QFile>
#include <QMenu>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
const QColor viewBackground(252, 252, 252);
const QColor red(218, 68, 83);
const QColor green(39, 174, 96);

/** Writes a small scheme with its own blue selection, and no header colors. */
QString writeScheme(const QString &path, const QColor &selection)
{
    KConfig scheme(path, KConfig::SimpleConfig);
    scheme.group(u"General"_s).writeEntry("Name", QFileInfo(path).completeBaseName());
    KConfigGroup view = scheme.group(u"Colors:View"_s);
    view.writeEntry("BackgroundNormal", viewBackground);
    view.writeEntry("ForegroundNormal", QColor(35, 38, 41));
    view.writeEntry("ForegroundLink", QColor(41, 128, 185));
    view.writeEntry("DecorationFocus", QColor(61, 174, 233));
    KConfigGroup window = scheme.group(u"Colors:Window"_s);
    window.writeEntry("BackgroundNormal", QColor(239, 240, 241));
    window.writeEntry("ForegroundNormal", QColor(35, 38, 41));
    KConfigGroup button = scheme.group(u"Colors:Button"_s);
    button.writeEntry("BackgroundNormal", QColor(239, 240, 241));
    KConfigGroup selectionGroup = scheme.group(u"Colors:Selection"_s);
    selectionGroup.writeEntry("BackgroundNormal", selection);
    selectionGroup.writeEntry("ForegroundNormal", QColor(Qt::white));
    scheme.sync();
    return path;
}

QColor entry(const QString &path, const QString &group, const char *key)
{
    KConfig scheme(path, KConfig::SimpleConfig);
    return scheme.group(group).readEntry(key, QColor());
}

QString shownScheme()
{
    return qApp->property("KDE_COLOR_SCHEME_PATH").toString();
}

QColor highlight()
{
    return QGuiApplication::palette().color(QPalette::Active, QPalette::Highlight);
}

/** Shows @p path as KColorSchemeManager does. */
void showScheme(const QString &path)
{
    qApp->setProperty("KDE_COLOR_SCHEME_PATH", path);
    qApp->setPalette(path.isEmpty() ? QPalette() : KColorScheme::createApplicationPalette(KSharedConfig::openConfig(path)));
}

void setAccent(const KSharedConfigPtr &globals, const QColor &accent)
{
    KConfigGroup general = globals->group(u"General"_s);
    if (accent.isValid()) {
        general.writeEntry("AccentColor", accent);
    } else {
        general.deleteEntry("AccentColor");
    }
    globals->sync();
}
}

class PlasmaAccentTest : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir mDir;

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(mDir.isValid());
    }

    void readsTheAccent()
    {
        KConfig globals(mDir.filePath(u"accent-globals"_s), KConfig::SimpleConfig);
        QVERIFY(!PlasmaAccent::accentColor(globals).isValid());
        globals.group(u"General"_s).writeEntry("AccentColor", red);
        QCOMPARE(PlasmaAccent::accentColor(globals), red);
        globals.group(u"General"_s).writeEntry("AccentColor", QColor(Qt::transparent));
        QVERIFY(!PlasmaAccent::accentColor(globals).isValid());
    }

    void derivedColors()
    {
        const QColor selection = PlasmaAccent::selectionBackground(QColor(255, 0, 0), QColor(255, 255, 255));
        QCOMPARE(selection.red(), 255);
        QVERIFY(qAbs(selection.green() - 77) <= 1);
        QVERIFY(qAbs(selection.blue() - 77) <= 1);
        QCOMPARE(PlasmaAccent::selectionBackground(red, QColor()), red);

        QCOMPARE(PlasmaAccent::selectionForeground(QColor(20, 20, 20)), QColor(Qt::white));
        QCOMPARE(PlasmaAccent::selectionForeground(QColor(250, 240, 120)), QColor(Qt::black));

        // A readable accent is kept; a pale one is darkened on a light background.
        QCOMPARE(PlasmaAccent::readableLink(QColor(20, 60, 160), viewBackground), QColor(20, 60, 160));
        const QColor yellow(246, 230, 80);
        const QColor link = PlasmaAccent::readableLink(yellow, viewBackground);
        QVERIFY(link != yellow);
        QVERIFY(KColorUtils::contrastRatio(viewBackground, link) > KColorUtils::contrastRatio(viewBackground, yellow));
    }

    void writesAnAccentedCopy()
    {
        const QString source = writeScheme(mDir.filePath(u"Plain.colors"_s), QColor(61, 174, 233));
        // Installed schemes are read-only.
        QFile::setPermissions(source, QFile::ReadOwner | QFile::ReadGroup | QFile::ReadOther);
        const QString output = mDir.filePath(u"cache/Plain-accent.colors"_s);
        QVERIFY(PlasmaAccent::writeAccentedScheme(source, red, output));

        for (const QString &group : {u"Colors:View"_s, u"Colors:Window"_s, u"Colors:Button"_s, u"Colors:Selection"_s}) {
            QCOMPARE(entry(output, group, "DecorationFocus"), red);
            QCOMPARE(entry(output, group, "DecorationHover"), red);
            QCOMPARE(entry(output, group, "ForegroundActive"), red);
        }
        const QColor selection = entry(output, u"Colors:Selection"_s, "BackgroundNormal");
        const QColor expected = PlasmaAccent::selectionBackground(red, viewBackground);
        QVERIFY(qAbs(selection.red() - expected.red()) <= 1 && qAbs(selection.green() - expected.green()) <= 1
                && qAbs(selection.blue() - expected.blue()) <= 1);
        QCOMPARE(entry(output, u"Colors:Selection"_s, "ForegroundNormal"), PlasmaAccent::selectionForeground(selection));
        QVERIFY(entry(output, u"Colors:Button"_s, "BackgroundAlternate").isValid());
        // The rest of the scheme is kept, the source is untouched, and no header colors appear.
        QCOMPARE(entry(output, u"Colors:View"_s, "ForegroundNormal"), QColor(35, 38, 41));
        QCOMPARE(entry(source, u"Colors:View"_s, "DecorationFocus"), QColor(61, 174, 233));
        QVERIFY(!KConfig(output, KConfig::SimpleConfig).hasGroup(u"Colors:Header"_s));

        // Written again in place, for a new accent.
        QVERIFY(PlasmaAccent::writeAccentedScheme(source, green, output));
        QCOMPARE(entry(output, u"Colors:View"_s, "DecorationFocus"), green);

        QVERIFY(!PlasmaAccent::writeAccentedScheme(mDir.filePath(u"missing.colors"_s), red, output));
        QVERIFY(!PlasmaAccent::writeAccentedScheme(source, QColor(), output));
    }

    void checksTheMenuItem()
    {
        QMenu menu;
        auto group = new QActionGroup(&menu);
        const auto add = [&](const QString &path) {
            auto action = menu.addAction(path);
            action->setData(path);
            action->setCheckable(true);
            action->setActionGroup(group);
            return action;
        };
        auto automatic = add(QString());
        add(u"/schemes/a.colors"_s);
        auto b = add(u"/schemes/b.colors"_s);
        automatic->setChecked(true);
        PlasmaAccent::checkActiveScheme(&menu, u"/schemes/b.colors"_s);
        QVERIFY(b->isChecked());
        QVERIFY(!automatic->isChecked());
        PlasmaAccent::checkActiveScheme(&menu, QString());
        QVERIFY(automatic->isChecked());
        PlasmaAccent::checkActiveScheme(nullptr, QString());
    }

    void followsSchemesAndAccent()
    {
        const QString first = writeScheme(mDir.filePath(u"First.colors"_s), QColor(61, 174, 233));
        const QString second = writeScheme(mDir.filePath(u"Second.colors"_s), QColor(100, 60, 200));
        const QString cache = mDir.filePath(u"follower"_s);
        KSharedConfigPtr globals = KSharedConfig::openConfig(mDir.filePath(u"kdeglobals"_s), KConfig::SimpleConfig);
        setAccent(globals, red);

        showScheme(first);
        PlasmaAccentFollower follower(globals, cache);
        QVERIFY(!follower.isEnabled());
        QCOMPARE(shownScheme(), first);

        // Turned on: the accented copy replaces the scheme, as palette and as KColorScheme's scheme.
        follower.setEnabled(true);
        QCOMPARE(follower.sourcePath(), first);
        QCOMPARE(shownScheme(), cache + u"/First-accent.colors"_s);
        QCOMPARE(follower.accentedPath(), shownScheme());
        QCOMPARE(highlight(), entry(shownScheme(), u"Colors:Selection"_s, "BackgroundNormal"));
        QCOMPARE(KColorScheme(QPalette::Active, KColorScheme::View).decoration(KColorScheme::FocusColor).color(), red);

        // Another scheme from the menu gets the accent too.
        showScheme(second);
        QTRY_COMPARE(shownScheme(), cache + u"/Second-accent.colors"_s);
        QCOMPARE(follower.sourcePath(), second);
        QCOMPARE(highlight(), entry(shownScheme(), u"Colors:Selection"_s, "BackgroundNormal"));

        // A new accent in Plasma.
        setAccent(globals, green);
        follower.refresh();
        QCOMPARE(shownScheme(), cache + u"/Second-accent.colors"_s);
        QCOMPARE(KColorScheme(QPalette::Active, KColorScheme::View).decoration(KColorScheme::FocusColor).color(), green);
        QCOMPARE(highlight(), entry(shownScheme(), u"Colors:Selection"_s, "BackgroundNormal"));

        // Plasma takes the accent from the scheme: the plain scheme comes back.
        setAccent(globals, QColor());
        follower.refresh();
        QTRY_COMPARE(shownScheme(), second);
        QCOMPARE(highlight(), QColor(100, 60, 200));
        QVERIFY(follower.accentedPath().isEmpty());

        setAccent(globals, red);
        follower.refresh();
        QCOMPARE(shownScheme(), cache + u"/Second-accent.colors"_s);

        // Turned off: the plain scheme again.
        follower.setEnabled(false);
        QCOMPARE(shownScheme(), second);
        QCOMPARE(highlight(), QColor(100, 60, 200));
        showScheme(first);
        QTest::qWait(10);
        QCOMPARE(shownScheme(), first);

        // The platform's own scheme, as on Plasma, is left alone.
        follower.setEnabled(true);
        showScheme(QString());
        QTest::qWait(10);
        QVERIFY(shownScheme().isEmpty());
        QVERIFY(follower.accentedPath().isEmpty());
    }
};

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QApplication app(argc, argv);
    PlasmaAccentTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "plasmaaccenttest.moc"
