/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/accentfoldericon.h"
#include "namedtesticon.h"

#include <QApplication>
#include <QPainter>
#include <QPalette>
#include <QTest>

namespace
{
const QColor Accent(181, 20, 19);
const QColor HighlightedText(Qt::white);

void setAccent(const QColor &accent)
{
    QPalette palette = QApplication::palette();
    palette.setColor(QPalette::Accent, accent);
    palette.setColor(QPalette::HighlightedText, HighlightedText);
    QApplication::setPalette(palette);
}

bool near(const QColor &actual, const QColor &expected, int tolerance = 1)
{
    return qAbs(actual.red() - expected.red()) <= tolerance && qAbs(actual.green() - expected.green()) <= tolerance
        && qAbs(actual.blue() - expected.blue()) <= tolerance && actual.alpha() == expected.alpha();
}

QImage render(const QIcon &icon, QIcon::Mode mode = QIcon::Normal)
{
    return icon.pixmap(QSize(16, 16), 1.0, mode).toImage();
}
}

class AccentFolderIconTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void init()
    {
        setAccent(Accent);
    }

    void folderIconsUseAccent_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("folder") << QStringLiteral("folder");
        QTest::newRow("folder variant") << QStringLiteral("folder-documents");
        QTest::newRow("mail folder") << QStringLiteral("mail-folder-sent");
        QTest::newRow("directory") << QStringLiteral("inode-directory");
    }

    void folderIconsUseAccent()
    {
        QFETCH(QString, name);
        const QIcon icon = KMail::AccentFolderIcon::followAccent(TestIcon::folder(name));
        QCOMPARE(icon.name(), name);
        const QImage image = render(icon);
        QVERIFY2(near(image.pixelColor(7, 7), Accent), qPrintable(image.pixelColor(7, 7).name()));
        QCOMPARE(image.pixelColor(1, 2), TestIcon::Outline);
        QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
    }

    void followsAccentChanges()
    {
        const QIcon icon = KMail::AccentFolderIcon::followAccent(TestIcon::folder(QStringLiteral("folder")));
        QVERIFY(near(render(icon).pixelColor(7, 7), Accent));
        const QColor green(40, 160, 60);
        setAccent(green);
        QVERIFY(near(render(icon).pixelColor(7, 7), green));
    }

    void scaledAndPaintedIconsUseAccent()
    {
        const QIcon icon = KMail::AccentFolderIcon::followAccent(TestIcon::folder(QStringLiteral("folder")));
        const QPixmap scaled = icon.pixmap(QSize(16, 16), 2.0);
        QCOMPARE(scaled.size(), QSize(32, 32));
        QCOMPARE(scaled.devicePixelRatio(), 2.0);
        QVERIFY(near(scaled.toImage().pixelColor(15, 15), Accent));

        QImage canvas(16, 16, QImage::Format_ARGB32);
        canvas.fill(Qt::transparent);
        {
            QPainter painter(&canvas);
            icon.paint(&painter, canvas.rect());
        }
        QVERIFY(near(canvas.pixelColor(7, 7), Accent));
    }

    void selectedBlendsHighlightedText()
    {
        const QIcon icon = KMail::AccentFolderIcon::followAccent(TestIcon::folder(QStringLiteral("folder")));
        QColor expected;
        expected.setRgbF(Accent.redF() * 0.85f + HighlightedText.redF() * 0.15f,
                         Accent.greenF() * 0.85f + HighlightedText.greenF() * 0.15f,
                         Accent.blueF() * 0.85f + HighlightedText.blueF() * 0.15f);
        const QColor actual = render(icon, QIcon::Selected).pixelColor(7, 7);
        QVERIFY2(near(actual, expected), qPrintable(actual.name() + QStringLiteral(" != ") + expected.name()));
    }

    void disabledKeepsSource()
    {
        const QIcon icon = KMail::AccentFolderIcon::followAccent(TestIcon::folder(QStringLiteral("folder")));
        QCOMPARE(render(icon, QIcon::Disabled).pixelColor(7, 7), TestIcon::FolderBlue);
    }

    void shadingAndOtherHuesKept()
    {
        QImage image = TestIcon::folder(QStringLiteral("folder")).pixmap(16).toImage().convertToFormat(QImage::Format_ARGB32);
        const QColor lighter = TestIcon::FolderBlue.lighter(130);
        for (int x = 2; x < 14; ++x) {
            image.setPixelColor(x, 3, lighter);
        }
        image.setPixelColor(12, 11, Qt::red);
        const QIcon icon = KMail::AccentFolderIcon::followAccent(QIcon(new TestIcon::NamedIconEngine(image, QStringLiteral("folder"))));
        const QImage tinted = render(icon);
        QVERIFY(near(tinted.pixelColor(7, 7), Accent));
        const QColor top = tinted.pixelColor(7, 3);
        QVERIFY(qAbs(top.hslHue() - Accent.hslHue()) <= 2);
        QVERIFY(top.lightness() > Accent.lightness());
        QCOMPARE(tinted.pixelColor(12, 11), QColor(Qt::red));
        QCOMPARE(tinted.pixelColor(1, 2), TestIcon::Outline);
    }

    void monochromeFolderUnchanged()
    {
        const QColor grey(0xfc, 0xfc, 0xfc);
        const QIcon icon = KMail::AccentFolderIcon::followAccent(TestIcon::folder(QStringLiteral("folder"), grey));
        QCOMPARE(render(icon).pixelColor(7, 7), grey);
    }

    void otherIconsUnchanged()
    {
        const QIcon brand = TestIcon::folder(QStringLiteral("google"));
        QCOMPARE(KMail::AccentFolderIcon::followAccent(brand).cacheKey(), brand.cacheKey());
        QPixmap pixels(16, 16);
        pixels.fill(TestIcon::FolderBlue);
        const QIcon unnamed(pixels);
        QCOMPARE(KMail::AccentFolderIcon::followAccent(unnamed).cacheKey(), unnamed.cacheKey());
        QVERIFY(KMail::AccentFolderIcon::followAccent(QIcon()).isNull());
    }
};

QTEST_MAIN(AccentFolderIconTest)

#include "accentfoldericontest.moc"
