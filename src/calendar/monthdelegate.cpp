/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "monthdelegate.h"
#include "monthmodel.h"

#include <KLocalizedString>

#include <QApplication>
#include <QPainter>

#include <algorithm>

namespace KMail
{
void MonthDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    // Background, selection, and focus as the style draws them; the text is drawn below.
    opt.text.clear();
    const QStyle *style = opt.widget ? opt.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

    const bool selected = opt.state & QStyle::State_Selected;
    const bool inMonth = index.data(MonthModel::InMonthRole).toBool();
    const bool today = index.data(MonthModel::IsTodayRole).toBool();
    QPalette::ColorGroup group = inMonth ? QPalette::Normal : QPalette::Disabled;
    const QColor text = opt.palette.color(group, selected ? QPalette::HighlightedText : QPalette::Text);

    painter->save();
    const QRect area = opt.rect.adjusted(4, 2, -4, -2);
    QFont dayFont = opt.font;
    dayFont.setBold(today);
    painter->setFont(dayFont);
    const QFontMetrics dayMetrics(dayFont);
    QRect dayRect(area.topLeft(), QSize(area.width(), dayMetrics.height()));
    if (today && !selected) {
        // Today in the accent color, readable without relying on color alone thanks to the bold date.
        painter->setPen(opt.palette.color(QPalette::Normal, QPalette::Highlight));
    } else {
        painter->setPen(text);
    }
    painter->drawText(dayRect, Qt::AlignLeft | Qt::AlignVCenter, index.data(Qt::DisplayRole).toString());

    painter->setFont(opt.font);
    painter->setPen(text);
    const QFontMetrics metrics(opt.font);
    const QStringList lines = index.data(MonthModel::EventLinesRole).toStringList();
    int y = dayRect.bottom() + 2;
    const int lineHeight = metrics.height();
    const int room = std::max(0, (area.bottom() - y + 1) / lineHeight);
    const int shown = int(lines.size()) <= room ? int(lines.size()) : std::max(0, room - 1);
    for (int i = 0; i < shown; ++i) {
        painter->drawText(QRect(area.left(), y, area.width(), lineHeight),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          metrics.elidedText(lines.at(i), Qt::ElideRight, area.width()));
        y += lineHeight;
    }
    if (shown < lines.size() && room > 0) {
        painter->drawText(QRect(area.left(), y, area.width(), lineHeight),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          i18ncp("@item month view, events that do not fit", "+%1 more", "+%1 more", lines.size() - shown));
    }
    painter->restore();
}

QSize MonthDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    Q_UNUSED(index)
    const QFontMetrics metrics(option.font);
    return {metrics.averageCharWidth() * 12, metrics.height() * 4};
}
} // namespace KMail

#include "moc_monthdelegate.cpp"
