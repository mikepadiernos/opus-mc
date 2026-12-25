/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/senderavatar.h"

#include <QPainter>
#include <QPainterPath>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace SenderAvatar = KMail::SenderAvatar;

class SenderAvatarTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initials_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("address");
        QTest::addColumn<bool>("organization");
        QTest::addColumn<QString>("expected");

        QTest::newRow("first last") << u"Ana Lima"_s << u"ana@example.org"_s << false << u"AL"_s;
        QTest::newRow("middle name") << u"Ana Maria Lima"_s << u"ana@example.org"_s << false << u"AL"_s;
        QTest::newRow("last, first") << u"Lima, Ana"_s << u"ana@example.org"_s << false << u"AL"_s;
        QTest::newRow("last, first middle") << u"Lima, Ana Maria"_s << u"ana@example.org"_s << false << u"AL"_s;
        QTest::newRow("quoted") << u"\"Lima, Ana\""_s << u"ana@example.org"_s << false << u"AL"_s;
        QTest::newRow("suffix") << u"Ana Lima Jr."_s << u"ana@example.org"_s << false << u"AL"_s;
        QTest::newRow("comma suffix") << u"Ana Lima, Jr."_s << u"ana@example.org"_s << false << u"AL"_s;
        QTest::newRow("aside") << u"Ana Lima (via Google Docs)"_s << u"ana@example.org"_s << false << u"AL"_s;
        QTest::newRow("lower case") << u"ana lima"_s << u"ana@example.org"_s << false << u"AL"_s;
        QTest::newRow("accents") << u"Élodie Øster"_s << u"e@example.org"_s << false << u"ÉØ"_s;
        QTest::newRow("one word") << u"Ana"_s << u"ana@example.org"_s << false << u"A"_s;
        QTest::newRow("company") << u"Acme Inc."_s << u"billing@acme.com"_s << false << u"A"_s;
        QTest::newRow("gmbh") << u"Muster Bau GmbH"_s << u"post@muster.de"_s << false << u"M"_s;
        QTest::newRow("team") << u"The GitHub Team"_s << u"x@github.com"_s << false << u"G"_s;
        QTest::newRow("known company") << u"Lima Partners"_s << u"hi@lima.example"_s << true << u"L"_s;
        QTest::newRow("legal form first is a name") << u"Co Lima"_s << u"co@example.org"_s << false << u"CL"_s;
        QTest::newRow("address only") << QString() << u"ana.lima@example.org"_s << false << u"AL"_s;
        QTest::newRow("name is address") << u"ana_lima@example.org"_s << u"ana_lima@example.org"_s << false << u"AL"_s;
        QTest::newRow("one-part address") << QString() << u"ana@example.org"_s << false << u"A"_s;
        QTest::newRow("role address") << QString() << u"noreply@github.com"_s << false << u"G"_s;
        QTest::newRow("role address mail host") << QString() << u"info@mail.example.org"_s << false << u"E"_s;
        QTest::newRow("company address") << QString() << u"ana.lima@acme.com"_s << true << u"A"_s;
        QTest::newRow("nothing") << QString() << QString() << false << QString();
    }

    void initials()
    {
        QFETCH(QString, name);
        QFETCH(QString, address);
        QFETCH(bool, organization);
        QFETCH(QString, expected);
        QCOMPARE(SenderAvatar::initials(name, address, organization), expected);
    }

    void organization()
    {
        QVERIFY(SenderAvatar::looksLikeOrganization(u"Acme Inc"_s, QString()));
        QVERIFY(SenderAvatar::looksLikeOrganization(u"Acme S.A."_s, QString()));
        QVERIFY(SenderAvatar::looksLikeOrganization(u"KDE Support"_s, QString()));
        QVERIFY(SenderAvatar::looksLikeOrganization(QString(), u"no-reply@example.org"_s));
        QVERIFY(SenderAvatar::looksLikeOrganization(u"Ana Lima"_s, u"Info@example.org"_s));
        QVERIFY(!SenderAvatar::looksLikeOrganization(u"Ana Lima"_s, u"ana@example.org"_s));
        QVERIFY(!SenderAvatar::looksLikeOrganization(u"Sa Lima"_s, u"sa@example.org"_s));
        QVERIFY(!SenderAvatar::looksLikeOrganization(QString(), QString()));
    }

    void shapes()
    {
        const QRectF rect(0, 0, 100, 100);
        const QPointF corner(2, 2);
        const QPointF nearCorner(12, 12);
        const QPointF center(50, 50);

        const QPainterPath square = SenderAvatar::outline(SenderAvatar::Shape::Square, rect);
        const QPainterPath circle = SenderAvatar::outline(SenderAvatar::Shape::Circle, rect);
        const QPainterPath squircle = SenderAvatar::outline(SenderAvatar::Shape::Squircle, rect);
        for (const QPainterPath &path : {square, circle, squircle}) {
            QVERIFY(path.contains(center));
            const QRectF bounds = path.boundingRect();
            QVERIFY(qAbs(bounds.left()) < 0.01 && qAbs(bounds.top()) < 0.01);
            QVERIFY(qAbs(bounds.right() - 100) < 0.01 && qAbs(bounds.bottom() - 100) < 0.01);
        }
        // The square fills its corners, the circle leaves them, and the squircle is between.
        QVERIFY(square.contains(corner));
        QVERIFY(!circle.contains(corner));
        QVERIFY(!squircle.contains(corner));
        QVERIFY(square.contains(nearCorner));
        QVERIFY(!circle.contains(nearCorner));
        QVERIFY(squircle.contains(nearCorner));
        // The middle of each side reaches the edge.
        QVERIFY(squircle.contains(QPointF(50, 0.5)));
        QVERIFY(squircle.contains(QPointF(0.5, 50)));
    }

    void colors()
    {
        // The same sender always gets the same color, whatever the case of the address.
        QCOMPARE(SenderAvatar::background(u"ana@example.org"_s), SenderAvatar::background(u"Ana@Example.org"_s));
        QVERIFY(SenderAvatar::background(u"ana@example.org"_s) != SenderAvatar::background(u"bob@example.org"_s));

        QCOMPARE(SenderAvatar::foreground(Qt::black), QColor(Qt::white));
        QCOMPARE(SenderAvatar::foreground(Qt::white), QColor(Qt::black));
        QCOMPARE(SenderAvatar::foreground(QColor(255, 235, 59)), QColor(Qt::black));
        QCOMPARE(SenderAvatar::foreground(QColor(13, 71, 161)), QColor(Qt::white));
    }

    void paintPhotoAndInitials()
    {
        QImage canvas(40, 40, QImage::Format_ARGB32_Premultiplied);
        QImage photo(10, 20, QImage::Format_ARGB32);
        photo.fill(Qt::red);

        canvas.fill(Qt::transparent);
        {
            QPainter painter(&canvas);
            SenderAvatar::paint(&painter, QRectF(0, 0, 40, 40), SenderAvatar::Shape::Circle, photo, u"AL"_s, Qt::blue, QFont());
        }
        // The photo fills the shape, cropped; outside the circle stays clear.
        QCOMPARE(canvas.pixelColor(20, 20), QColor(Qt::red));
        QCOMPARE(canvas.pixelColor(20, 2), QColor(Qt::red));
        QCOMPARE(canvas.pixelColor(0, 0).alpha(), 0);

        canvas.fill(Qt::transparent);
        {
            QPainter painter(&canvas);
            SenderAvatar::paint(&painter, QRectF(0, 0, 40, 40), SenderAvatar::Shape::Square, QImage(), QString(), Qt::blue, QFont());
        }
        QCOMPARE(canvas.pixelColor(1, 1), QColor(Qt::blue));
    }
};

QTEST_MAIN(SenderAvatarTest)

#include "senderavatartest.moc"
