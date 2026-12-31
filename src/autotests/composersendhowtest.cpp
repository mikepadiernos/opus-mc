/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../editor/composersendhow.h"

#include <QTest>

using KMail::ComposerSendHow::Method;
using KMail::ComposerSendHow::method;

class ComposerSendHowTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void sendNowStaysNow()
    {
        QCOMPARE(method(1, false), Method::Now);
        QCOMPARE(method(1, true), Method::Now);
    }

    void sendLaterStaysLater()
    {
        QCOMPARE(method(2, false), Method::Later);
        QCOMPARE(method(2, true), Method::Later);
    }

    void defaultFollowsSendImmediately()
    {
        QCOMPARE(method(0, true), Method::Now);
        QCOMPARE(method(0, false), Method::Later);
    }

    void unknownValueFollowsSendImmediately()
    {
        QCOMPARE(method(-1, true), Method::Now);
        QCOMPARE(method(3, true), Method::Now);
        QCOMPARE(method(3, false), Method::Later);
    }
};

QTEST_GUILESS_MAIN(ComposerSendHowTest)

#include "composersendhowtest.moc"
