/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "statusmessagelabel.h"

#include <QLabel>

void KMail::StatusMessageLabel::setUp(QLabel *label)
{
    // Messages come from many places, including link and address hover text,
    // so rich text would hide "<user@example.com>" and could render markup.
    label->setTextFormat(Qt::PlainText);
    label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
}

void KMail::StatusMessageLabel::showMessage(QLabel *label, const QString &message, int width)
{
    label->setText(label->fontMetrics().elidedText(u' ' + message, Qt::ElideRight, width));
    label->setToolTip(message);
}
