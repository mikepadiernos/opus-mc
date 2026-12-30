/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accountcolors.h"

#include <KConfigGroup>
#include <KLocalizedString>

#include <QActionGroup>
#include <QGuiApplication>
#include <QStyleHints>
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#include <QAccessibilityHints>
#endif
#include <QColorDialog>
#include <QCoreApplication>
#include <QMenu>
#include <QPainter>
#include <QPixmap>

#include <algorithm>
#include <cmath>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
double relativeLuminance(const QColor &color)
{
    const auto channel = [](double value) {
        return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    const QColor rgb = color.toRgb();
    return 0.2126 * channel(rgb.redF()) + 0.7152 * channel(rgb.greenF()) + 0.0722 * channel(rgb.blueF());
}

} // namespace

QIcon AccountColors::swatch(const QColor &color)
{
    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QColor(0, 0, 0, 80));
    painter.setBrush(color);
    painter.drawRoundedRect(QRectF(1.5, 1.5, 13, 13), 3, 3);
    return QIcon(pixmap);
}

QList<AccountColors::NamedColor> AccountColors::palette()
{
    // Breeze accent colors, so the choices fit the Plasma palette.
    return {
        {i18nc("@item:inmenu account color", "Red"), QColor(0xda, 0x44, 0x53)},
        {i18nc("@item:inmenu account color", "Orange"), QColor(0xf6, 0x74, 0x00)},
        {i18nc("@item:inmenu account color", "Yellow"), QColor(0xfd, 0xbc, 0x4b)},
        {i18nc("@item:inmenu account color", "Green"), QColor(0x27, 0xae, 0x60)},
        {i18nc("@item:inmenu account color", "Teal"), QColor(0x1a, 0xbc, 0x9c)},
        {i18nc("@item:inmenu account color", "Blue"), QColor(0x3d, 0xae, 0xe9)},
        {i18nc("@item:inmenu account color", "Purple"), QColor(0x9b, 0x59, 0xb6)},
        {i18nc("@item:inmenu account color", "Pink"), QColor(0xe9, 0x3a, 0x9a)},
        {i18nc("@item:inmenu account color", "Gray"), QColor(0x7f, 0x8c, 0x8d)},
    };
}

double AccountColors::contrastRatio(const QColor &first, const QColor &second)
{
    const double a = relativeLuminance(first);
    const double b = relativeLuminance(second);
    return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}

QColor AccountColors::readableTextColor(const QColor &fill)
{
    const QColor black(Qt::black);
    const QColor white(Qt::white);
    return contrastRatio(fill, black) >= contrastRatio(fill, white) ? black : white;
}

AccountColors::AccountColors(KSharedConfig::Ptr config, QObject *parent)
    : QObject(parent)
    , mConfig(std::move(config))
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    if (qobject_cast<QGuiApplication *>(QCoreApplication::instance())) {
        connect(QGuiApplication::styleHints()->accessibility(), &QAccessibilityHints::contrastPreferenceChanged, this, [this]() {
            if (!mHighContrastOverride) {
                Q_EMIT highContrastChanged();
            }
        });
    }
#endif
}

bool AccountColors::highContrast() const
{
    if (mHighContrastOverride) {
        return *mHighContrastOverride;
    }
    return systemHighContrast();
}

bool AccountColors::systemHighContrast()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    if (qobject_cast<QGuiApplication *>(QCoreApplication::instance())) {
        return QGuiApplication::styleHints()->accessibility()->contrastPreference() == Qt::ContrastPreference::HighContrast;
    }
#endif
    return false;
}

void AccountColors::setHighContrastOverride(std::optional<bool> highContrast)
{
    const bool before = this->highContrast();
    mHighContrastOverride = highContrast;
    if (before != this->highContrast()) {
        Q_EMIT highContrastChanged();
    }
}

AccountColors::~AccountColors() = default;

QColor AccountColors::color(const QString &resource) const
{
    if (resource.isEmpty()) {
        return {};
    }
    // Saved as #rrggbb, which needs no KConfigGui color conversion.
    return QColor::fromString(mConfig->group(QLatin1StringView(configGroupName)).readEntry(resource, QString()));
}

void AccountColors::setColor(const QString &resource, const QColor &color)
{
    if (resource.isEmpty() || color == this->color(resource)) {
        return;
    }
    KConfigGroup group = mConfig->group(QLatin1StringView(configGroupName));
    if (color.isValid()) {
        group.writeEntry(resource, color.name(QColor::HexRgb));
    } else {
        group.deleteEntry(resource);
    }
    group.sync();
    Q_EMIT colorChanged(resource);
}

void AccountColors::addMenu(QMenu *menu, const QString &resource, QWidget *dialogParent)
{
    addChoices(menu->addMenu(QIcon::fromTheme(u"color-management-symbolic"_s), i18nc("@action:inmenu", "Account Color")), resource, dialogParent);
}

void AccountColors::addChoices(QMenu *colors, const QString &resource, QWidget *dialogParent)
{
    auto group = new QActionGroup(colors);
    const QColor current = color(resource);
    bool matched = !current.isValid();
    const auto choices = palette();
    for (const NamedColor &choice : choices) {
        QAction *action = colors->addAction(swatch(choice.color), choice.name, this, [this, resource, value = choice.color]() {
            setColor(resource, value);
        });
        action->setCheckable(true);
        action->setChecked(choice.color == current);
        matched = matched || choice.color == current;
        group->addAction(action);
    }
    colors->addSeparator();
    QAction *custom =
        colors->addAction(matched ? QIcon() : swatch(current), i18nc("@action:inmenu account color", "Custom…"), this, [this, resource, dialogParent]() {
            const QColor chosen = QColorDialog::getColor(color(resource), dialogParent, i18nc("@title:window", "Account Color"));
            if (chosen.isValid()) {
                setColor(resource, chosen);
            }
        });
    custom->setCheckable(true);
    custom->setChecked(!matched);
    group->addAction(custom);
    QAction *none = colors->addAction(i18nc("@action:inmenu account color: follow the theme", "None"), this, [this, resource]() {
        setColor(resource, QColor());
    });
    none->setCheckable(true);
    none->setChecked(!current.isValid());
    group->addAction(none);
}

#include "moc_accountcolors.cpp"
