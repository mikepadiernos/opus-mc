/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../news/nextcloudnewsaccountdialog.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::NextcloudNewsAccountDialog;

class NextcloudNewsAccountDialogTest : public QObject
{
    Q_OBJECT
private:
    static QPushButton *acceptButton(const NextcloudNewsAccountDialog &dialog)
    {
        const auto buttons = dialog.findChildren<QPushButton *>();
        for (QPushButton *button : buttons) {
            if (button->text() == u"Add Account"_s || button->text() == u"Save"_s) {
                return button;
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    void addressesWithoutSchemeAreHttps()
    {
        QCOMPARE(NextcloudNewsAccountDialog::serverUrl(u"  cloud.example.com "_s), QUrl(u"https://cloud.example.com"_s));
        QCOMPARE(NextcloudNewsAccountDialog::serverUrl(u"https://cloud.example.com/nextcloud"_s), QUrl(u"https://cloud.example.com/nextcloud"_s));
        QVERIFY(NextcloudNewsAccountDialog::serverUrl(u"   "_s).isEmpty());
    }

    void problemsAreNamed()
    {
        QVERIFY(NextcloudNewsAccountDialog::problem(QString(), u"alice"_s, u"secret"_s, false).contains(u"address"_s));
        QVERIFY(NextcloudNewsAccountDialog::problem(u"http://cloud.example.com"_s, u"alice"_s, u"secret"_s, false).contains(u"https"_s));
        QVERIFY(NextcloudNewsAccountDialog::problem(u"cloud.example.com"_s, u" "_s, u"secret"_s, false).contains(u"user name"_s));
        QVERIFY(NextcloudNewsAccountDialog::problem(u"cloud.example.com"_s, u"alice"_s, QString(), false).contains(u"app password"_s));
        QVERIFY(NextcloudNewsAccountDialog::problem(u"cloud.example.com"_s, u"alice"_s, u"secret"_s, false).isEmpty());
        // This computer may use http, as the resource allows.
        QVERIFY(NextcloudNewsAccountDialog::problem(u"http://localhost:8080"_s, u"alice"_s, u"secret"_s, false).isEmpty());
        // Editing keeps the stored password when none is given.
        QVERIFY(NextcloudNewsAccountDialog::problem(u"cloud.example.com"_s, u"alice"_s, QString(), true).isEmpty());
    }

    void newAccountNeedsEveryEntry()
    {
        NextcloudNewsAccountDialog dialog;
        QPushButton *accept = acceptButton(dialog);
        QVERIFY(accept);
        QVERIFY(!accept->isEnabled());
        dialog.findChild<QLineEdit *>(u"nextcloudServer"_s)->setText(u"cloud.example.com"_s);
        dialog.findChild<QLineEdit *>(u"nextcloudUser"_s)->setText(u" alice "_s);
        QVERIFY(!accept->isEnabled());
        auto password = dialog.findChild<QLineEdit *>(u"nextcloudAppPassword"_s);
        QCOMPARE(password->echoMode(), QLineEdit::Password);
        password->setText(u"app-password"_s);
        QVERIFY(accept->isEnabled());
        QCOMPARE(dialog.server(), QUrl(u"https://cloud.example.com"_s));
        QCOMPARE(dialog.user(), u"alice"_s);
        QCOMPARE(dialog.appPassword(), u"app-password"_s);
    }

    void editingStartsFromTheAccount()
    {
        NextcloudNewsAccountDialog dialog(nullptr, QUrl(u"https://cloud.example.com"_s), u"alice"_s);
        QCOMPARE(dialog.findChild<QLineEdit *>(u"nextcloudServer"_s)->text(), u"https://cloud.example.com"_s);
        QCOMPARE(dialog.user(), u"alice"_s);
        QPushButton *accept = acceptButton(dialog);
        QVERIFY(accept);
        QVERIFY(accept->isEnabled());
        QVERIFY(dialog.appPassword().isEmpty());
    }
};

QTEST_MAIN(NextcloudNewsAccountDialogTest)

#include "nextcloudnewsaccountdialogtest.moc"
