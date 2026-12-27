/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

namespace KMail
{
/**
 * Calendar subscriptions: a calendar published at a web address, such as a
 * school's .ics feed, kept by KDE's iCalendar resource as a read-only
 * calendar. The resource keeps its last copy on this computer, so the events
 * stay readable offline, and fetches it again every so often while online.
 */
class CalendarSubscription : public QObject
{
    Q_OBJECT
public:
    /** The resource type that keeps subscriptions. */
    static constexpr auto resourceType = "akonadi_ical_resource";

    explicit CalendarSubscription(QObject *parent = nullptr);
    ~CalendarSubscription() override;

    /**
     * Returns @p text as a web address to subscribe to: webcal:// and
     * webcals:// become https://, and an address without a scheme gets
     * https://. Returns an invalid URL for anything else.
     */
    [[nodiscard]] static QUrl normalized(const QString &text);
    /** Suggests a name for the calendar at @p url, from its host without "www.". */
    [[nodiscard]] static QString suggestedName(const QUrl &url);

    /** Fetches @p url once and reports whether it is an iCalendar file, and how many events it has. */
    void check(const QUrl &url);
    /** Sets up a read-only calendar named @p name for @p url, fetched again every @p minutes. */
    void subscribe(const QUrl &url, const QString &name, int minutes);

Q_SIGNALS:
    void checked(const QUrl &url, int events);
    void subscribed(const QString &name, const QString &identifier);
    void failed(const QString &message);

private:
    void configure(const QString &identifier, const QUrl &url, const QString &name, int minutes, int attempt);

    QNetworkAccessManager *mNetwork = nullptr;
};
} // namespace KMail
