/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QString>

class QLabel;

/**
 * The main window's status bar message, on the left of the status bar. It
 * shows status and hover text, such as a link or an address, as typed.
 */
namespace KMail::StatusMessageLabel
{
/** Makes @p label show its text as plain text, left aligned. */
void setUp(QLabel *label);

/**
 * Shows @p message in @p label, elided to @p width pixels, and the whole
 * message as its tooltip.
 */
void showMessage(QLabel *label, const QString &message, int width);
}
