/*
    SPDX-FileCopyrightText: 2026 Michael Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messageformattabbar.h"

#include <KLocalizedString>
#include <QAccessibilityHints>
#include <QGuiApplication>
#include <QPainter>
#include <QSignalBlocker>
#include <QStyle>
#include <QStyleHints>
#include <QStyleOptionFocusRect>
#include <QStyleOptionTab>

MessageFormatTabBar::MessageFormatTabBar(QWidget *parent)
    : QTabBar(parent)
{
    setObjectName(QStringLiteral("messageFormatTabs"));
    setAccessibleName(i18nc("@info:accessibility", "Message format"));
    setShape(QTabBar::RoundedNorth);
    setDrawBase(false);
    setExpanding(true);
    setMovable(false);
    setElideMode(Qt::ElideRight);
    setMouseTracking(true);
    connect(this, &QTabBar::currentChanged, this, [this](int index) {
        if (index >= 0) {
            Q_EMIT formatRequested(tabData(index).value<Format>());
        }
    });
}

void MessageFormatTabBar::setFormats(bool preferHtml, Format currentFormat, bool hasCalendar)
{
    const QSignalBlocker blocker(this);
    const QList<Format> formats = hasCalendar ? QList<Format>{preferHtml ? Html : PlainText, preferHtml ? PlainText : Html, Calendar}
                                              : QList<Format>{preferHtml ? Html : PlainText, preferHtml ? PlainText : Html};
    while (count() > formats.size()) {
        removeTab(count() - 1);
    }
    for (int index = 0; index < formats.size(); ++index) {
        const Format format = formats.at(index);
        const QString label = format == Html ? i18nc("@title:tab", "HTML")
            : format == PlainText            ? i18nc("@title:tab", "Plain Text")
                                             : i18nc("@title:tab", "Calendar");
        if (index >= count()) {
            addTab(label);
        } else {
            setTabText(index, label);
        }
        setTabData(index, QVariant::fromValue(format));
        setTabToolTip(index, label);
    }
    setCurrentIndex(formats.indexOf(currentFormat));
}

void MessageFormatTabBar::paintEvent(QPaintEvent *event)
{
    if (palette().color(QPalette::Window).lightness() >= 128
        || QGuiApplication::styleHints()->accessibility()->contrastPreference() == Qt::ContrastPreference::HighContrast || !styleSheet().isEmpty()) {
        QTabBar::paintEvent(event);
        return;
    }

    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::Window));
    for (int index = 0; index < count(); ++index) {
        QStyleOptionTab option;
        initStyleOption(&option, index);
        const bool selected = option.state & QStyle::State_Selected;
        const bool hovered = option.state & QStyle::State_MouseOver;
        painter.fillRect(option.rect, palette().color(QPalette::Base));
        if (selected || hovered) {
            QColor accent = palette().color(QPalette::Highlight);
            accent.setAlphaF(selected ? 0.22 : 0.12);
            painter.fillRect(option.rect, accent);
        }
        option.palette.setColor(QPalette::WindowText, palette().color(QPalette::Text));
        option.palette.setColor(QPalette::ButtonText, palette().color(QPalette::Text));
        style()->drawControl(QStyle::CE_TabBarTabLabel, &option, &painter, this);
        if (selected) {
            painter.fillRect(QRect(option.rect.left(), option.rect.bottom() - 1, option.rect.width(), 2), palette().color(QPalette::Highlight));
            if (hasFocus()) {
                QStyleOptionFocusRect focus;
                focus.initFrom(this);
                focus.rect = option.rect.adjusted(4, 4, -4, -4);
                style()->drawPrimitive(QStyle::PE_FrameFocusRect, &focus, &painter, this);
            }
        }
    }
}

#include "moc_messageformattabbar.cpp"
