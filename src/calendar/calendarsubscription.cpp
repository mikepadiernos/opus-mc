/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "calendarsubscription.h"
#include "icstransfer.h"

#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/ServerManager>

#include <KCalendarCore/Event>
#include <KLocalizedString>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
QDBusMessage subscriptionSettingsCall(const QString &identifier, const QString &method, const QVariantList &arguments = {})
{
    QDBusMessage message = QDBusMessage::createMethodCall(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier),
                                                          u"/Settings"_s,
                                                          u"org.kde.Akonadi.ICal.Settings"_s,
                                                          method);
    message.setArguments(arguments);
    return message;
}
}

CalendarSubscription::CalendarSubscription(QObject *parent)
    : QObject(parent)
{
}

CalendarSubscription::~CalendarSubscription() = default;

QUrl CalendarSubscription::normalized(const QString &text)
{
    QString address = text.trimmed();
    if (address.isEmpty() || address.contains(u' ')) {
        return {};
    }
    if (address.startsWith("webcal://"_L1, Qt::CaseInsensitive)) {
        address = u"https://"_s + address.mid(9);
    } else if (address.startsWith("webcals://"_L1, Qt::CaseInsensitive)) {
        address = u"https://"_s + address.mid(10);
    } else if (!address.contains(u"://"_s)) {
        address = u"https://"_s + address;
    }
    const QUrl url(address, QUrl::StrictMode);
    const QString scheme = url.scheme().toLower();
    if (!url.isValid() || url.host().isEmpty() || (scheme != "https"_L1 && scheme != "http"_L1)) {
        return {};
    }
    return url;
}

QString CalendarSubscription::suggestedName(const QUrl &url)
{
    QString host = url.host();
    if (host.startsWith("www."_L1, Qt::CaseInsensitive)) {
        host = host.mid(4);
    }
    return host;
}

void CalendarSubscription::check(const QUrl &url)
{
    if (!mNetwork) {
        mNetwork = new QNetworkAccessManager(this);
    }
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    QNetworkReply *reply = mNetwork->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, url]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            Q_EMIT failed(i18nc("@info %1 is a web address, %2 the error", "%1 could not be fetched: %2", url.toDisplayString(), reply->errorString()));
            return;
        }
        const IcsTransfer::Reading reading = IcsTransfer::read(reply->readAll());
        if (!reading.valid) {
            Q_EMIT failed(i18nc("@info %1 is a web address", "%1 is not a calendar: it did not return an iCalendar (.ics) file.", url.toDisplayString()));
            return;
        }
        int events = 0;
        for (const auto &incidence : reading.incidences) {
            events += incidence->type() == KCalendarCore::IncidenceBase::TypeEvent ? 1 : 0;
        }
        Q_EMIT checked(url, events);
    });
}

void CalendarSubscription::subscribe(const QUrl &url, const QString &name, int minutes)
{
    if (!Akonadi::AgentManager::self()->type(QString::fromLatin1(resourceType)).isValid()) {
        Q_EMIT failed(i18nc("@info", "The service that keeps calendar files is not installed."));
        return;
    }
    auto create = new Akonadi::AgentInstanceCreateJob(QString::fromLatin1(resourceType), this);
    connect(create, &KJob::result, this, [this, create, url, name, minutes]() {
        if (create->error()) {
            Q_EMIT failed(create->errorString());
            return;
        }
        Akonadi::AgentInstance instance = create->instance();
        instance.setName(name);
        configure(instance.identifier(), url, name, minutes, 0);
    });
    create->start();
}

void CalendarSubscription::configure(const QString &identifier, const QUrl &url, const QString &name, int minutes, int attempt)
{
    auto watcher =
        new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(subscriptionSettingsCall(identifier, u"setDisplayName"_s, {name})), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, identifier, url, name, minutes, attempt](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        if (call->isError()) {
            // A new resource may still be starting.
            if (attempt < 20) {
                QTimer::singleShot(500, this, [this, identifier, url, name, minutes, attempt]() {
                    configure(identifier, url, name, minutes, attempt + 1);
                });
                return;
            }
            Q_EMIT failed(call->error().message());
            return;
        }
        // Calls arrive in order; save comes last. The published calendar cannot take changes from here.
        QDBusConnection::sessionBus().asyncCall(subscriptionSettingsCall(identifier, u"setPath"_s, {url.toString()}));
        QDBusConnection::sessionBus().asyncCall(subscriptionSettingsCall(identifier, u"setReadOnly"_s, {true}));
        QDBusConnection::sessionBus().asyncCall(subscriptionSettingsCall(identifier, u"setMonitorFile"_s, {false}));
        QDBusConnection::sessionBus().asyncCall(subscriptionSettingsCall(identifier, u"setPeriodicUpdate"_s, {true}));
        QDBusConnection::sessionBus().asyncCall(subscriptionSettingsCall(identifier, u"setUpdatePeriod"_s, {minutes}));
        auto saved = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(subscriptionSettingsCall(identifier, u"save"_s)), this);
        connect(saved, &QDBusPendingCallWatcher::finished, this, [this, identifier, name](QDBusPendingCallWatcher *saveCall) {
            saveCall->deleteLater();
            if (saveCall->isError()) {
                Q_EMIT failed(saveCall->error().message());
                return;
            }
            Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(identifier);
            instance.reconfigure();
            instance.synchronize();
            Q_EMIT subscribed(name, identifier);
        });
    });
}
} // namespace KMail

#include "moc_calendarsubscription.cpp"
