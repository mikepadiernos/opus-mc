/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QIcon>
#include <QIconEngine>
#include <QImage>
#include <QPainter>
#include <QPixmap>

namespace TestIcon
{
inline const QColor FolderBlue(0x4d, 0xc9, 0xff);
inline const QColor Outline(0x15, 0x14, 0x1a);

/** A themed-icon stand-in that reports @p name and draws @p image in every mode. */
class NamedIconEngine final : public QIconEngine
{
public:
    NamedIconEngine(const QImage &image, const QString &name)
        : mImage(image)
        , mName(name)
    {
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode, QIcon::State) override
    {
        painter->drawImage(rect, mImage);
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize &size, QIcon::Mode, QIcon::State, qreal scale) override
    {
        auto pixmap = QPixmap::fromImage(mImage.scaled(size * scale));
        pixmap.setDevicePixelRatio(scale);
        return pixmap;
    }

    QString iconName() override
    {
        return mName;
    }

    QIconEngine *clone() const override
    {
        return new NamedIconEngine(mImage, mName);
    }

private:
    const QImage mImage;
    const QString mName;
};

/** A 16 px icon named @p name: a @p fill body with a dark outline and transparent corners. */
inline QIcon folder(const QString &name, const QColor &fill = FolderBlue)
{
    QImage image(16, 16, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    for (int y = 2; y < 14; ++y) {
        for (int x = 1; x < 15; ++x) {
            const bool edge = y == 2 || y == 13 || x == 1 || x == 14;
            image.setPixelColor(x, y, edge ? Outline : fill);
        }
    }
    return QIcon(new NamedIconEngine(image, name));
}
}
