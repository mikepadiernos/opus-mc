/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "meetinglinks.h"

#include <QRegularExpression>

using namespace Qt::Literals::StringLiterals;

namespace KMail::MeetingLinks
{
bool isMeeting(const QUrl &url)
{
    if (!url.isValid() || url.scheme() != "https"_L1) {
        return false;
    }
    const QString host = url.host().toLower();
    const QString path = url.path();
    const auto under = [&host](const QString &domain) {
        return host == domain || host.endsWith(u'.' + domain);
    };
    if (host == "meet.jit.si"_L1 || host.startsWith("jitsi."_L1) || host.startsWith("meet.jitsi."_L1)) {
        return path.size() > 1;
    }
    // Nextcloud Talk: https://cloud.example/index.php/call/token or /call/token.
    if (path.contains("/call/"_L1)) {
        return true;
    }
    if (under(u"zoom.us"_s)) {
        return path.startsWith("/j/"_L1) || path.startsWith("/my/"_L1) || path.startsWith("/w/"_L1);
    }
    if (host == "meet.google.com"_L1) {
        return path.size() > 1;
    }
    if (host == "teams.microsoft.com"_L1 || host == "teams.live.com"_L1) {
        return path.contains("meetup-join"_L1) || path.startsWith("/meet/"_L1) || path.startsWith("/l/meetup"_L1);
    }
    if (under(u"webex.com"_s)) {
        return path.size() > 1;
    }
    if (host.contains("bigbluebutton"_L1) || host.startsWith("bbb."_L1)) {
        return path.size() > 1;
    }
    return false;
}

QUrl find(const QStringList &texts)
{
    static const QRegularExpression links(u"https://[^\\s\"'<>]+"_s, QRegularExpression::CaseInsensitiveOption);
    for (const QString &text : texts) {
        for (auto it = links.globalMatch(text); it.hasNext();) {
            QString candidate = it.next().captured();
            // Punctuation after a link in a sentence is not part of it.
            while (!candidate.isEmpty() && QStringView(u".,;:!?)]}").contains(candidate.back())) {
                candidate.chop(1);
            }
            candidate.replace(u"&amp;"_s, u"&"_s);
            const QUrl url(candidate, QUrl::StrictMode);
            if (isMeeting(url)) {
                return url;
            }
        }
    }
    return {};
}
}
