/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QString>

namespace OpusMC::ConflictGuard
{
/**
 * Makes the version of an event, task, journal, or contact that the server
 * replaced into a separate item, so both versions are kept (#281): every UID
 * gets @p uidSuffix, so the server stores the copy apart from the original,
 * and the title (SUMMARY, or FN for a contact) gets @p titleSuffix, so the
 * copy is told apart in lists. Folded lines come back unfolded, which readers
 * accept. Returns an empty array for content that is neither iCalendar nor
 * vCard.
 */
[[nodiscard]] QByteArray conflictCopy(const QByteArray &content, const QString &titleSuffix, const QString &uidSuffix);

/** The title of an event, task, or journal (SUMMARY), or the name of a contact (FN). */
[[nodiscard]] QString conflictTitle(const QByteArray &content);
}
