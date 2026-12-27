/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../accounts/googlesignindialog.h"
#include "../accounts/googlemailsignin.h"

#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::GoogleMailSignIn;
using KMail::GoogleSignInDialog;

/** Stands in for Google: records what the dialog asks for and lets the test answer. */
class FakeSignIn : public GoogleMailSignIn
{
public:
    void start(const QString &address, bool renew) override
    {
        starts.append({address, renew});
    }
    void openPageAgain() override
    {
        ++reopened;
    }
    QList<std::pair<QString, bool>> starts;
    int reopened = 0;
};

class GoogleSignInDialogTest : public QObject
{
    Q_OBJECT

    const QString mAddress = u"ana@gmail.com"_s;

    static QPushButton *openButton(const GoogleSignInDialog &dialog)
    {
        return dialog.findChild<QPushButton *>(u"openSignInPage"_s);
    }
    static QString status(const GoogleSignInDialog &dialog)
    {
        auto label = dialog.findChild<QLabel *>(u"signInStatus"_s);
        return label->isHidden() ? QString() : label->text();
    }
    static bool waits(const GoogleSignInDialog &dialog)
    {
        return !dialog.findChild<QProgressBar *>(u"signInProgress"_s)->isHidden();
    }

private Q_SLOTS:
    void opensNothingByItself()
    {
        auto signIn = new FakeSignIn;
        GoogleSignInDialog dialog(mAddress, false, signIn);
        dialog.show();
        QVERIFY(signIn->starts.isEmpty());
        QVERIFY(status(dialog).isEmpty());
        QVERIFY(!waits(dialog));
    }

    void waitsAndOpensThePageAgain()
    {
        auto signIn = new FakeSignIn;
        GoogleSignInDialog dialog(mAddress, false, signIn);
        dialog.show();
        openButton(dialog)->click();
        QCOMPARE(signIn->starts.size(), 1);
        QCOMPARE(signIn->starts.constFirst().first, mAddress);
        QCOMPARE(signIn->starts.constFirst().second, false);
        // A second click cannot start a second request before the page is there.
        QVERIFY(!openButton(dialog)->isEnabled());

        Q_EMIT signIn->pageOpened();
        QVERIFY(waits(dialog));
        QVERIFY(!status(dialog).isEmpty());
        // The window grows, so no text is cut off.
        const QList<QLabel *> labels = dialog.findChildren<QLabel *>();
        for (const QLabel *label : labels) {
            QTRY_VERIFY(label->height() >= label->heightForWidth(label->width()));
        }
        openButton(dialog)->click();
        openButton(dialog)->click();
        QCOMPARE(signIn->reopened, 2);
        QCOMPARE(signIn->starts.size(), 1);
    }

    void acceptsOnlyAConfirmedSignIn()
    {
        auto signIn = new FakeSignIn;
        GoogleSignInDialog dialog(mAddress, false, signIn);
        QSignalSpy accepted(&dialog, &QDialog::accepted);
        dialog.show();
        openButton(dialog)->click();
        Q_EMIT signIn->pageOpened();
        QVERIFY(accepted.isEmpty());
        QVERIFY(dialog.signedInAddress().isEmpty());
        Q_EMIT signIn->signedIn(u"Ana@gmail.com"_s);
        QCOMPARE(accepted.size(), 1);
        QCOMPARE(dialog.signedInAddress(), u"Ana@gmail.com"_s);
    }

    void failureCanBeTriedAgain()
    {
        auto signIn = new FakeSignIn;
        GoogleSignInDialog dialog(mAddress, true, signIn);
        QSignalSpy finished(&dialog, &QDialog::finished);
        dialog.show();
        openButton(dialog)->click();
        Q_EMIT signIn->pageOpened();
        Q_EMIT signIn->failed(u"No network"_s);
        QCOMPARE(status(dialog), u"No network"_s);
        QVERIFY(!waits(dialog));
        QVERIFY(finished.isEmpty());
        openButton(dialog)->click();
        QCOMPARE(signIn->starts.size(), 2);
        QCOMPARE(signIn->starts.constLast().second, true);
        QCOMPARE(signIn->reopened, 0);
    }

    void recognizesTheSignInPage()
    {
        QVERIFY(GoogleMailSignIn::isSignInPage(QUrl(u"https://accounts.google.com/o/oauth2/auth?client_id=1"_s)));
        QVERIFY(!GoogleMailSignIn::isSignInPage(QUrl(u"https://accounts.google.com/"_s)));
        QVERIFY(!GoogleMailSignIn::isSignInPage(QUrl(u"https://example.org/o/oauth2/auth"_s)));
    }
};

QTEST_MAIN(GoogleSignInDialogTest)

#include "googlesignindialogtest.moc"
