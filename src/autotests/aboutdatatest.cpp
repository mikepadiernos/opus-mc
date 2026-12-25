/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "aboutdata.h"

#include <KLocalizedString>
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
};

QTEST_GUILESS_MAIN(AboutDataTest)
#include "aboutdatatest.moc"
