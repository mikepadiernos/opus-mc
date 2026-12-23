/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "iconnormalizationstyle.h"

#include "stylechain.h"

#include <QApplication>
#include <QStyleOption>
#include <QWidget>

using namespace KMail;
using Area = IconNormalizer::Area;

namespace
{
IconNormalizationStyle::Options &currentOptions()
{
    static IconNormalizationStyle::Options options = IconNormalizationStyle::Options::defaults();
    return options;
}

bool anyAreaNormalized(const IconNormalizationStyle::Options &options)
{
    return options.enabled && !options.areas.isEmpty();
}

/** Replaces the icon member of a copy of @p option, if any area is affected, and draws it with @p draw. */
template<typename Option, typename Draw>
bool drawWithIcon(const QStyleOption *option, QIcon Option::*member, const QWidget *widget, Draw draw)
{
    const auto typed = qstyleoption_cast<const Option *>(option);
    if (!typed) {
        return false;
    }
    const QIcon icon = IconNormalizationStyle::iconFor(typed->*member, widget);
    if (icon.cacheKey() == (typed->*member).cacheKey()) {
        return false;
    }
    Option copy(*typed);
    copy.*member = icon;
    draw(&copy);
    return true;
}
}

IconNormalizationStyle::Options IconNormalizationStyle::Options::defaults()
{
    Options options;
    const auto all = IconNormalizer::areas();
    options.areas = QSet<Area>(all.cbegin(), all.cend());
    return options;
}

IconNormalizationStyle::IconNormalizationStyle(QStyle *base)
    : QProxyStyle(base)
{
}

void IconNormalizationStyle::apply(const Options &options)
{
    currentOptions() = options;
    auto style = StyleChain::find<IconNormalizationStyle>(QApplication::style());
    if (!style && anyAreaNormalized(options)) {
        // QProxyStyle takes the application style over, so QApplication does not delete it.
        QApplication::setStyle(new IconNormalizationStyle(QApplication::style()));
    }
    const auto widgets = QApplication::allWidgets();
    for (QWidget *widget : widgets) {
        widget->update();
    }
}

IconNormalizationStyle::Options IconNormalizationStyle::options()
{
    return currentOptions();
}

bool IconNormalizationStyle::normalizes(const Options &options, Area area)
{
    return options.enabled && options.areas.contains(area);
}

QIcon IconNormalizationStyle::iconFor(const QIcon &icon, const QWidget *widget)
{
    if (icon.isNull() || !StyleChain::find<IconNormalizationStyle>(QApplication::style()) || !normalizes(currentOptions(), IconNormalizer::areaOf(widget))) {
        return icon;
    }
    return IconNormalizer::normalized(icon);
}

void IconNormalizationStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const auto draw = [this, element, painter, widget](const QStyleOption *adjusted) {
        QProxyStyle::drawControl(element, adjusted, painter, widget);
    };
    bool drawn = false;
    switch (element) {
    case CE_ToolButtonLabel:
        drawn = drawWithIcon(option, &QStyleOptionToolButton::icon, widget, draw);
        break;
    case CE_MenuItem:
    case CE_MenuBarItem:
        drawn = drawWithIcon(option, &QStyleOptionMenuItem::icon, widget, draw);
        break;
    case CE_ItemViewItem:
        drawn = drawWithIcon(option, &QStyleOptionViewItem::icon, widget, draw);
        break;
    case CE_PushButton:
    case CE_PushButtonLabel:
    case CE_CheckBox:
    case CE_CheckBoxLabel:
    case CE_RadioButton:
    case CE_RadioButtonLabel:
        drawn = drawWithIcon(option, &QStyleOptionButton::icon, widget, draw);
        break;
    case CE_TabBarTab:
    case CE_TabBarTabLabel:
        drawn = drawWithIcon(option, &QStyleOptionTab::icon, widget, draw);
        break;
    case CE_Header:
    case CE_HeaderLabel:
        drawn = drawWithIcon(option, &QStyleOptionHeader::icon, widget, draw);
        break;
    case CE_ComboBoxLabel:
        drawn = drawWithIcon(option, &QStyleOptionComboBox::currentIcon, widget, draw);
        break;
    case CE_ToolBoxTab:
    case CE_ToolBoxTabLabel:
        drawn = drawWithIcon(option, &QStyleOptionToolBox::icon, widget, draw);
        break;
    default:
        break;
    }
    if (!drawn) {
        QProxyStyle::drawControl(element, option, painter, widget);
    }
}

void IconNormalizationStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    // Styles such as Breeze draw a tool button's label themselves, so the icon is replaced here as well as in drawControl().
    const auto draw = [this, control, painter, widget](const QStyleOption *adjusted) {
        QProxyStyle::drawComplexControl(control, static_cast<const QStyleOptionComplex *>(adjusted), painter, widget);
    };
    bool drawn = false;
    if (control == CC_ToolButton) {
        drawn = drawWithIcon(option, &QStyleOptionToolButton::icon, widget, draw);
    } else if (control == CC_ComboBox) {
        drawn = drawWithIcon(option, &QStyleOptionComboBox::currentIcon, widget, draw);
    }
    if (!drawn) {
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }
}
