/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "senderavatar.h"

#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QSet>

#include <cmath>

using namespace Qt::Literals::StringLiterals;

namespace KMail::SenderAvatar
{
namespace
{
/** Legal forms of a company, such as "Inc". Compared in lower case without dots. */
const QSet<QString> &legalForms()
{
    static const QSet<QString> words{
        u"inc"_s,     u"incorporated"_s, u"llc"_s, u"llp"_s, u"lp"_s, u"ltd"_s, u"limited"_s, u"corp"_s, u"corporation"_s, u"co"_s,
        u"company"_s, u"gmbh"_s,         u"ag"_s,  u"kg"_s,  u"sa"_s, u"sas"_s, u"sarl"_s,    u"srl"_s,  u"spa"_s,         u"bv"_s,
        u"nv"_s,      u"plc"_s,          u"pty"_s, u"pvt"_s, u"oy"_s, u"ab"_s,  u"asa"_s,     u"kk"_s,
    };
    return words;
}

/** Words in a name that make it a role or a kind of sender rather than a person. */
const QSet<QString> &organizationWords()
{
    static const QSet<QString> words{
        u"team"_s,
        u"support"_s,
        u"service"_s,
        u"services"_s,
        u"newsletter"_s,
        u"news"_s,
        u"notifications"_s,
        u"notification"_s,
        u"alerts"_s,
        u"updates"_s,
        u"noreply"_s,
        u"no-reply"_s,
        u"foundation"_s,
        u"university"_s,
        u"bank"_s,
        u"store"_s,
        u"shop"_s,
        u"group"_s,
    };
    return words;
}

/** Local parts of an address that belong to a role, not a person. */
const QSet<QString> &roleAddresses()
{
    static const QSet<QString> roles{
        u"noreply"_s,       u"no-reply"_s,   u"donotreply"_s, u"do-not-reply"_s,  u"info"_s,         u"support"_s,  u"team"_s,
        u"hello"_s,         u"news"_s,       u"newsletter"_s, u"notifications"_s, u"notification"_s, u"alerts"_s,   u"updates"_s,
        u"mailer-daemon"_s, u"postmaster"_s, u"billing"_s,    u"sales"_s,         u"admin"_s,        u"contact"_s,  u"service"_s,
        u"marketing"_s,     u"jobs"_s,       u"help"_s,       u"office"_s,        u"accounts"_s,     u"security"_s, u"store"_s,
    };
    return roles;
}

/** Splits @p text into words, dropping a part in parentheses or brackets, such as "(via Google)". */
QStringList words(QString text)
{
    static const QRegularExpression aside(u"\\([^)]*\\)|\\[[^\\]]*\\]"_s);
    text.remove(aside);
    text.remove(u'"');
    return text.split(QRegularExpression(u"[\\s]+"_s), Qt::SkipEmptyParts);
}

/** Returns the first letter or digit of @p word in upper case, or an empty string. */
QString firstLetter(const QString &word)
{
    for (const QChar c : word) {
        if (c.isLetterOrNumber()) {
            return QString(c).toUpper();
        }
    }
    return {};
}

QString normalized(const QString &word)
{
    QString w = word.toLower();
    w.remove(u'.');
    w.remove(u',');
    return w;
}

/** Name suffixes that are not a last name, such as "Jr." or "III". */
bool isSuffix(const QString &word)
{
    static const QSet<QString> suffixes{u"jr"_s, u"sr"_s, u"ii"_s, u"iii"_s, u"iv"_s, u"phd"_s, u"md"_s};
    return suffixes.contains(normalized(word));
}

QString localPart(const QString &address)
{
    return address.section(u'@', 0, 0).toLower();
}

QString domainLetter(const QString &address)
{
    const QString domain = address.section(u'@', 1);
    QStringList labels = domain.split(u'.', Qt::SkipEmptyParts);
    // "mail.github.com" gives "G": skip the usual mail host labels.
    static const QSet<QString> hosts{u"mail"_s, u"email"_s, u"mx"_s, u"smtp"_s, u"news"_s, u"info"_s, u"e"_s, u"em"_s};
    while (labels.size() > 2 && hosts.contains(labels.constFirst().toLower())) {
        labels.removeFirst();
    }
    return labels.isEmpty() ? QString() : firstLetter(labels.constFirst());
}
}

bool looksLikeOrganization(const QString &name, const QString &address)
{
    const QStringList nameWords = words(name);
    for (qsizetype i = 0; i < nameWords.size(); ++i) {
        const QString word = normalized(nameWords.at(i));
        // A legal form follows the company name; first, "Sa" or "Co" may be a person's name.
        if (organizationWords().contains(word) || (i > 0 && legalForms().contains(word))) {
            return true;
        }
    }
    return !address.isEmpty() && roleAddresses().contains(localPart(address));
}

QString initials(const QString &name, const QString &address, bool organization)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed.contains(u'@')) {
        // No name: use the address.
        if (address.isEmpty()) {
            return {};
        }
        if (organization || roleAddresses().contains(localPart(address))) {
            return domainLetter(address);
        }
        const QStringList parts = localPart(address).split(QRegularExpression(u"[._-]+"_s), Qt::SkipEmptyParts);
        if (parts.size() >= 2) {
            return firstLetter(parts.constFirst()) + firstLetter(parts.constLast());
        }
        return parts.isEmpty() ? domainLetter(address) : firstLetter(parts.constFirst());
    }

    if (organization || looksLikeOrganization(trimmed, address)) {
        // "The GitHub Team" gives "G".
        QStringList parts = words(trimmed);
        if (parts.size() > 1 && normalized(parts.constFirst()) == "the"_L1) {
            parts.removeFirst();
        }
        return parts.isEmpty() ? firstLetter(trimmed) : firstLetter(parts.constFirst());
    }

    // "Lima, Ana" is the last name first.
    if (trimmed.count(u',') == 1) {
        const QStringList last = words(trimmed.section(u',', 0, 0));
        const QStringList first = words(trimmed.section(u',', 1));
        if (!last.isEmpty() && !first.isEmpty() && !isSuffix(first.constFirst())) {
            return firstLetter(first.constFirst()) + firstLetter(last.constFirst());
        }
    }

    QStringList parts = words(QString(trimmed).remove(u','));
    while (parts.size() > 1 && isSuffix(parts.constLast())) {
        parts.removeLast();
    }
    if (parts.isEmpty()) {
        return firstLetter(trimmed);
    }
    if (parts.size() == 1) {
        return firstLetter(parts.constFirst());
    }
    return firstLetter(parts.constFirst()) + firstLetter(parts.constLast());
}

QColor background(const QString &key)
{
    // A stable hue from the key; the same saturation and lightness for every key.
    const QByteArray bytes = key.toLower().toUtf8();
    quint32 hash = 2166136261u;
    for (const char byte : bytes) {
        hash = (hash ^ quint8(byte)) * 16777619u;
    }
    return QColor::fromHsl(int(hash % 360), 110, 120);
}

QColor foreground(const QColor &background)
{
    const auto channel = [](double c) {
        c /= 255.0;
        return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    };
    const double luminance = 0.2126 * channel(background.red()) + 0.7152 * channel(background.green()) + 0.0722 * channel(background.blue());
    // Pick the higher contrast of white (1.0) and black (0.0).
    return (1.05 / (luminance + 0.05)) >= ((luminance + 0.05) / 0.05) ? QColor(Qt::white) : QColor(Qt::black);
}

QPainterPath outline(Shape shape, const QRectF &rect)
{
    QPainterPath path;
    switch (shape) {
    case Shape::Circle:
        path.addEllipse(rect);
        break;
    case Shape::Square:
        path.addRect(rect);
        break;
    case Shape::Squircle: {
        // |x|^4 + |y|^4 = 1, traced with enough points to look smooth at any size.
        const QPointF center = rect.center();
        const double a = rect.width() / 2.0;
        const double b = rect.height() / 2.0;
        constexpr int steps = 72;
        for (int i = 0; i <= steps; ++i) {
            const double t = 2.0 * M_PI * i / steps;
            const double c = std::cos(t);
            const double s = std::sin(t);
            const QPointF point(center.x() + a * std::copysign(std::sqrt(std::abs(c)), c), center.y() + b * std::copysign(std::sqrt(std::abs(s)), s));
            if (i == 0) {
                path.moveTo(point);
            } else {
                path.lineTo(point);
            }
        }
        path.closeSubpath();
        break;
    }
    }
    return path;
}

void paint(QPainter *painter, const QRectF &rect, Shape shape, const QImage &photo, const QString &initials, const QColor &background, const QFont &font)
{
    const QPainterPath path = outline(shape, rect);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    if (!photo.isNull()) {
        painter->setClipPath(path);
        // Fill the shape, cropping the longer side of the photo.
        const QSizeF size = QSizeF(photo.size()).scaled(rect.size(), Qt::KeepAspectRatioByExpanding);
        const QRectF target(rect.center() - QPointF(size.width() / 2.0, size.height() / 2.0), size);
        painter->drawImage(target, photo);
    } else {
        painter->fillPath(path, background);
        if (!initials.isEmpty()) {
            QFont letters = font;
            letters.setBold(true);
            // Two letters fit across the shape; one is a little larger.
            letters.setPixelSize(std::max(6, int(rect.height() * (initials.size() > 1 ? 0.42 : 0.5))));
            painter->setFont(letters);
            painter->setPen(foreground(background));
            painter->drawText(rect, Qt::AlignCenter, initials);
        }
    }
    painter->restore();
}
}
