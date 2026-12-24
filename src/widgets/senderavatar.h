/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QColor>
#include <QImage>
#include <QString>

class QFont;
class QPainter;
class QPainterPath;
class QRectF;

namespace KMail::SenderAvatar
{
/** The outline of a picture (#425). */
enum class Shape {
    Circle,
    Square,
    /** A superellipse: a square with smoothly rounded sides. */
    Squircle,
};

/**
 * Returns whether @p name or @p address looks like a company or a role rather
 * than a person: a legal form such as "Inc" or "GmbH" after the first word, a
 * word such as "Team" or "Support" in the name, or a role address such as
 * noreply@ or info@.
 */
[[nodiscard]] bool looksLikeOrganization(const QString &name, const QString &address);

/**
 * Returns the letters shown when there is no picture.
 *
 * A person gets the first letters of the first and last names, "Ana Lima"
 * gives "AL", and a name written "Lima, Ana" is read last name first, so it
 * gives "AL" too. A company or role sender (@p organization, or one
 * looksLikeOrganization() finds) and a one-word name get one letter. Without a
 * name the address is used: "ana.lima@" gives "AL", and a role address gives
 * the first letter of its domain. Letters are upper case.
 */
[[nodiscard]] QString initials(const QString &name, const QString &address, bool organization = false);

/** Returns a background color for @p key, such as an address: the same key always gets the same color. */
[[nodiscard]] QColor background(const QString &key);

/** Returns black or white, whichever reads better on @p background. */
[[nodiscard]] QColor foreground(const QColor &background);

/** Returns the outline of @p shape filling @p rect. */
[[nodiscard]] QPainterPath outline(Shape shape, const QRectF &rect);

/**
 * Draws a picture in @p rect: @p photo clipped to @p shape when there is one,
 * or else @p initials on @p background in @p font.
 */
void paint(QPainter *painter, const QRectF &rect, Shape shape, const QImage &photo, const QString &initials, const QColor &background, const QFont &font);
}
