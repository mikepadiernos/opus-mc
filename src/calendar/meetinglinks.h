/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QStringList>
#include <QUrl>

/** Finding the online meeting an event is held in (#357). */
namespace KMail::MeetingLinks
{
/**
 * Returns whether @p url is an https link to a meeting: Jitsi Meet, Nextcloud
 * Talk, Zoom, Google Meet, Microsoft Teams, Webex, or BigBlueButton.
 */
[[nodiscard]] bool isMeeting(const QUrl &url);

/** Returns the first meeting link in @p texts, searched in order, or an empty URL. Text may be plain or HTML. */
[[nodiscard]] QUrl find(const QStringList &texts);
}
