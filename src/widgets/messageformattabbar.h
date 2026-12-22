/*
    SPDX-FileCopyrightText: 2026 Michael Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QTabBar>

/** Tabs for selecting a message representation without changing its default. */
class MessageFormatTabBar : public QTabBar
{
    Q_OBJECT

public:
    enum Format {
        PlainText,
        Html,
        Calendar,
    };
    Q_ENUM(Format)

    explicit MessageFormatTabBar(QWidget *parent = nullptr);

    /** Order tabs by the effective default and select the current format without emitting a request. */
    void setFormats(bool preferHtml, Format currentFormat, bool hasCalendar = false, bool hasHtml = true);

Q_SIGNALS:
    void formatRequested(MessageFormatTabBar::Format format);

protected:
    void paintEvent(QPaintEvent *event) override;
};
