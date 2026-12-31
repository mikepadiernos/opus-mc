/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "aboutdata.h"

#include <KConfig>
#include <KConfigGroup>
#include <KLocalizedString>
#include <QFileInfo>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

class AboutDataTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        KLocalizedString::setApplicationDomain("kmail"_ba);
    }

    void crashReporterSeesOpusMC()
    {
        // KCrash reads these from the application data when it starts DrKonqi.
        KAboutData::setApplicationData(KMail::AboutData());
        const KAboutData about = KAboutData::applicationData();

        QCOMPARE(about.bugAddress(), u"https://github.com/mikepadiernos/opus-mc/issues"_s);
        QCOMPARE(QByteArray(about.internalBugAddress()), "https://github.com/mikepadiernos/opus-mc/issues"_ba);
        QCOMPARE(QByteArray(about.internalProductName()), "opus-mc"_ba);
        QCOMPARE(about.productName(), u"opus-mc"_s);
        QCOMPARE(about.desktopFileName(), u"io.github.mikepadiernos.opus-mc"_s);
        QVERIFY(!about.bugAddress().contains(u"kde.org"_s));
    }

    void keepsCompatibleComponentName()
    {
        // Configuration, data, and XMLGUI paths derive from the component name.
        const KMail::AboutData about;
        QCOMPARE(about.componentName(), u"kmail2"_s);
    }

    void notificationsNameOpusMC()
    {
        // KNotification finds the events by component name; Plasma names and
        // groups them by the desktop entry (#612).
        const KMail::AboutData about;
        const QString path = QStringLiteral(NOTIFYRC_DIR) + u'/' + about.componentName() + u".notifyrc"_s;
        QVERIFY2(QFileInfo::exists(path), qPrintable(path));
        const KConfig config(path, KConfig::SimpleConfig);
        const KConfigGroup global = config.group(u"Global"_s);
        QCOMPARE(global.readEntry("DesktopEntry"), about.desktopFileName());
        QCOMPARE(global.readEntry("IconName"), about.desktopFileName());
        QCOMPARE(global.readEntry("Name"), u"Plasma Opus Mail Client"_s);
        QCOMPARE(global.readEntry("Comment"), u"Plasma Opus Mail Client"_s);
        for (const QString &key : global.keyList()) {
            QVERIFY2(!global.readEntry(key).contains(u"kmail"_s, Qt::CaseInsensitive), qPrintable(key));
        }
    }
};

QTEST_GUILESS_MAIN(AboutDataTest)
#include "aboutdatatest.moc"
