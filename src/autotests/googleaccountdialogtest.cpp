/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../accounts/googleaccountdialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::GoogleAccountDialog;
using KMail::GoogleAccountSetup;
using Service = KMail::GoogleAccountSetup::Service;

class GoogleAccountDialogTest : public QObject
{
    Q_OBJECT

    static bool canAdd(const GoogleAccountDialog &dialog)
    {
        return dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok)->isEnabled();
    }

private Q_SLOTS:
    void normalizesTheAddress_data()
    {
        QTest::addColumn<QString>("entered");
        QTest::addColumn<QString>("address");
        QTest::newRow("full address") << u"ana@gmail.com"_s << u"ana@gmail.com"_s;
        QTest::newRow("user name") << u" ana.lima "_s << u"ana.lima@gmail.com"_s;
        QTest::newRow("own domain") << u"ana@example.org"_s << u"ana@example.org"_s;
        QTest::newRow("empty") << u"  "_s << QString();
        QTest::newRow("no user") << u"@gmail.com"_s << QString();
        QTest::newRow("no domain") << u"ana@"_s << QString();
        QTest::newRow("unfinished domain") << u"ana@gmail"_s << QString();
        QTest::newRow("two addresses") << u"ana@gmail.com, bo@gmail.com"_s << QString();
        QTest::newRow("spaces") << u"ana lima"_s << QString();
    }

    void normalizesTheAddress()
    {
        QFETCH(QString, entered);
        QFETCH(QString, address);
        QCOMPARE(GoogleAccountSetup::normalizedAddress(entered), address);
    }

    void offersEveryServiceOfANewAddress()
    {
        GoogleAccountDialog dialog({Service::Mail, Service::Groupware}, [](const QString &) {
            return QSet<Service>();
        });
        QVERIFY(!canAdd(dialog));
        dialog.findChild<QLineEdit *>(u"googleAddress"_s)->setText(u"ana"_s);
        QVERIFY(canAdd(dialog));
        QCOMPARE(dialog.address(), u"ana@gmail.com"_s);
        QCOMPARE(dialog.chosenServices(), (QSet<Service>{Service::Mail, Service::Groupware}));

        dialog.findChild<QCheckBox *>(u"googleGroupware"_s)->setChecked(false);
        QCOMPARE(dialog.chosenServices(), QSet<Service>{Service::Mail});
        QVERIFY(canAdd(dialog));
        dialog.findChild<QCheckBox *>(u"googleMail"_s)->setChecked(false);
        QVERIFY(!canAdd(dialog));
    }

    void keepsAServiceFromBeingAddedTwice()
    {
        GoogleAccountDialog dialog({Service::Mail, Service::Groupware}, [](const QString &address) {
            return address == u"ana@gmail.com"_s ? QSet<Service>{Service::Groupware} : QSet<Service>();
        });
        auto address = dialog.findChild<QLineEdit *>(u"googleAddress"_s);
        auto groupware = dialog.findChild<QCheckBox *>(u"googleGroupware"_s);
        auto status = dialog.findChild<QLabel *>(u"googleStatus"_s);
        address->setText(u"ana@gmail.com"_s);
        QVERIFY(!groupware->isEnabled());
        QVERIFY(!status->text().isEmpty());
        QCOMPARE(dialog.chosenServices(), QSet<Service>{Service::Mail});

        // Another address can have it, still chosen.
        address->setText(u"bo@gmail.com"_s);
        QVERIFY(groupware->isEnabled());
        QVERIFY(status->text().isEmpty());
        QCOMPARE(dialog.chosenServices(), (QSet<Service>{Service::Mail, Service::Groupware}));
    }

    void leavesOutAServiceThatIsNotInstalled()
    {
        GoogleAccountDialog dialog({Service::Groupware}, [](const QString &) {
            return QSet<Service>();
        });
        dialog.findChild<QLineEdit *>(u"googleAddress"_s)->setText(u"ana@gmail.com"_s);
        QVERIFY(!dialog.findChild<QCheckBox *>(u"googleMail"_s)->isEnabled());
        QVERIFY(!dialog.findChild<QLabel *>(u"googleStatus"_s)->text().isEmpty());
        QCOMPARE(dialog.chosenServices(), QSet<Service>{Service::Groupware});
    }
};

QTEST_MAIN(GoogleAccountDialogTest)

#include "googleaccountdialogtest.moc"
