/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/statusmessagelabel.h"

#include <QLabel>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

class StatusMessageLabelTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void showsPlainText()
    {
        QLabel label;
        KMail::StatusMessageLabel::setUp(&label);
        QCOMPARE(label.textFormat(), Qt::PlainText);
        QVERIFY(label.alignment() == (Qt::AlignLeft | Qt::AlignVCenter));
    }

    void addressShowsAsTyped()
    {
        const QString address = u"<user@example.com>"_s;
        QLabel label;
        KMail::StatusMessageLabel::setUp(&label);
        KMail::StatusMessageLabel::showMessage(&label, address, 10000);
        QCOMPARE(label.text(), QString(u' ' + address));
        QCOMPARE(label.toolTip(), address);

        const int advance = label.fontMetrics().horizontalAdvance(address);
        if (advance <= 0) {
            QSKIP("No font to measure the text with");
        }
        // As rich text, the address would read as an unknown tag and take no room.
        QVERIFY(label.sizeHint().width() >= advance / 2);
    }

    void longMessageIsElided()
    {
        const QString message = u"Opening <someone.with.a.long.name@example.com> in a new window"_s;
        QLabel label;
        KMail::StatusMessageLabel::setUp(&label);
        const int advance = label.fontMetrics().horizontalAdvance(message);
        if (advance <= 0) {
            QSKIP("No font to measure the text with");
        }
        KMail::StatusMessageLabel::showMessage(&label, message, advance / 2);
        QVERIFY(label.text().startsWith(u" Opening <"_s));
        QVERIFY(label.text().size() < message.size());
        QCOMPARE(label.toolTip(), message);
    }
};

QTEST_MAIN(StatusMessageLabelTest)

#include "statusmessagelabeltest.moc"
