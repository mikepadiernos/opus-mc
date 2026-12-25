/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "nextcloudnotesclient.h"

#include <KLocalizedString>

#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimeZone>
#include <QUrlQuery>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::NextcloudNotes
{
namespace
{
std::optional<QJsonDocument> document(const QByteArray &json)
{
    QJsonParseError error;
    const QJsonDocument parsed = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError) {
        return std::nullopt;
    }
    return parsed;
}

std::optional<Note> noteFrom(const QJsonObject &json)
{
    const QJsonValue id = json.value("id"_L1);
    if (!id.isDouble() || id.toInteger() <= 0) {
        return std::nullopt;
    }
    Note note;
    note.id = id.toInteger();
    // A pruned note is only its id.
    note.pruned = json.size() == 1;
    note.etag = json.value("etag"_L1).toString();
    note.readOnly = json.value("readonly"_L1).toBool();
    note.content = json.value("content"_L1).toString();
    note.title = json.value("title"_L1).toString();
    note.category = json.value("category"_L1).toString();
    note.favorite = json.value("favorite"_L1).toBool();
    const qint64 modified = json.value("modified"_L1).toInteger();
    if (modified > 0) {
        note.modified = QDateTime::fromSecsSinceEpoch(modified, QTimeZone::UTC);
    }
    return note;
}

QString serverMessage(const QByteArray &body)
{
    if (const auto parsed = document(body); parsed && parsed->isObject()) {
        return parsed->object().value("message"_L1).toString();
    }
    return {};
}

QByteArray noteBody(const Note &note, bool withFavorite)
{
    QJsonObject json{
        {u"content"_s, note.content},
        {u"category"_s, note.category},
    };
    // Favorites are chosen in Nextcloud; an update leaves them alone.
    if (withFavorite) {
        json.insert(u"favorite"_s, note.favorite);
    }
    return QJsonDocument(json).toJson(QJsonDocument::Compact);
}

Error invalid()
{
    return {Error::Kind::InvalidResponse, 200, i18nc("@info", "The Nextcloud Notes app sent an answer Opus MC does not understand.")};
}
} // namespace

std::optional<Note> parseNote(const QByteArray &json)
{
    const auto parsed = document(json);
    if (!parsed || !parsed->isObject()) {
        return std::nullopt;
    }
    return noteFrom(parsed->object());
}

std::optional<QList<Note>> parseNotes(const QByteArray &json)
{
    const auto parsed = document(json);
    if (!parsed || !parsed->isArray()) {
        return std::nullopt;
    }
    QList<Note> notes;
    const QJsonArray array = parsed->array();
    for (const QJsonValue &value : array) {
        const auto note = value.isObject() ? noteFrom(value.toObject()) : std::nullopt;
        if (!note) {
            return std::nullopt;
        }
        notes.append(*note);
    }
    return notes;
}

std::optional<Settings> parseSettings(const QByteArray &json)
{
    const auto parsed = document(json);
    if (!parsed || !parsed->isObject()) {
        return std::nullopt;
    }
    const QJsonObject object = parsed->object();
    if (!object.value("notesPath"_L1).isString()) {
        return std::nullopt;
    }
    return Settings{object.value("notesPath"_L1).toString(), object.value("fileSuffix"_L1).toString()};
}

Client::Client(const Account &account, QObject *parent)
    : QObject(parent)
    , mAccount(account)
    , mNetwork(new QNetworkAccessManager(this))
{
    // The password is only for this server, so redirects are reported, not followed.
    mNetwork->setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
    mNetwork->setTransferTimeout(defaultTimeoutSeconds * 1000);
}

Client::~Client() = default;

bool Client::isSecure(const QUrl &server)
{
    if (!server.isValid() || server.host().isEmpty()) {
        return false;
    }
    const QString scheme = server.scheme().toLower();
    if (scheme == "https"_L1) {
        return true;
    }
    if (scheme != "http"_L1) {
        return false;
    }
    if (server.host().compare("localhost"_L1, Qt::CaseInsensitive) == 0) {
        return true;
    }
    const QHostAddress address(server.host());
    return !address.isNull() && address.isLoopback();
}

QUrl Client::apiBase(const QUrl &server)
{
    QUrl base = server.adjusted(QUrl::StripTrailingSlash | QUrl::RemoveQuery | QUrl::RemoveFragment | QUrl::RemoveUserInfo);
    base.setPath(base.path() + u"/index.php/apps/notes/api/v1"_s);
    return base;
}

void Client::setTimeoutSeconds(int seconds)
{
    mNetwork->setTransferTimeout(std::max(1, seconds) * 1000);
}

void Client::send(Method method,
                  const QString &path,
                  const QList<std::pair<QString, QString>> &query,
                  const QByteArray &body,
                  const QByteArray &ifMatch,
                  std::function<void(const Error &, const QByteArray &)> done)
{
    if (!isSecure(mAccount.server)) {
        done({Error::Kind::Insecure, 0, i18nc("@info", "Nextcloud accounts need an https address, so the app password is never sent unencrypted.")}, {});
        return;
    }
    QUrl url = apiBase(mAccount.server);
    url.setPath(url.path() + path);
    if (!query.isEmpty()) {
        QUrlQuery urlQuery;
        for (const auto &[name, value] : query) {
            urlQuery.addQueryItem(name, value);
        }
        url.setQuery(urlQuery);
    }

    QNetworkRequest request(url);
    request.setRawHeader("Authorization", "Basic " + (mAccount.user + u':' + mAccount.appPassword).toUtf8().toBase64());
    request.setRawHeader("OCS-APIRequest", "true");
    request.setRawHeader("Accept", "application/json");
    if (!body.isEmpty()) {
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json"_ba);
    }
    if (!ifMatch.isEmpty()) {
        request.setRawHeader("If-Match", '"' + ifMatch + '"');
    }

    QNetworkReply *reply = nullptr;
    switch (method) {
    case Method::Get:
        reply = mNetwork->get(request);
        break;
    case Method::Post:
        reply = mNetwork->post(request, body);
        break;
    case Method::Put:
        reply = mNetwork->put(request, body);
        break;
    case Method::Delete:
        reply = mNetwork->deleteResource(request);
        break;
    }

    // A missing list means a missing app; a missing note means the note is gone.
    const bool listing = path == "/notes"_L1 || path == "/settings"_L1;
    connect(reply, &QNetworkReply::finished, this, [reply, listing, done = std::move(done)]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray content = reply->readAll();
        if (status == 0) {
            const bool timedOut = reply->error() == QNetworkReply::OperationCanceledError || reply->error() == QNetworkReply::TimeoutError;
            done({Error::Kind::Unreachable,
                  0,
                  timedOut ? i18nc("@info", "The Nextcloud server did not answer in time.")
                           : i18nc("@info %1 is the network error", "The Nextcloud server cannot be reached: %1", reply->errorString())},
                 {});
            return;
        }
        if (status >= 300 && status < 400 && status != 304) {
            const QUrl target = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
            done({Error::Kind::Redirected,
                  status,
                  i18nc("@info %1 is a web address", "The server moved to %1. Update the account's address.", target.toDisplayString())},
                 {});
            return;
        }
        if (status == 401) {
            done({Error::Kind::Unauthorized, status, i18nc("@info", "Nextcloud rejected the user name or app password. Sign in again.")}, {});
            return;
        }
        if (status == 404) {
            done(listing ? Error{Error::Kind::NotesMissing, status, i18nc("@info", "This Nextcloud server has no Notes app, or one too old for Opus MC.")}
                         : Error{Error::Kind::NotFound, status, i18nc("@info", "The note is not on the Nextcloud server any more.")},
                 {});
            return;
        }
        if (status == 412) {
            done({Error::Kind::Conflict, status, i18nc("@info", "The note was changed on the server since it was last downloaded, so it was not overwritten.")},
                 {});
            return;
        }
        if (status >= 500) {
            const QString message = serverMessage(content);
            done({Error::Kind::Server,
                  status,
                  message.isEmpty() ? i18nc("@info %1 is an HTTP status", "The Nextcloud server failed (HTTP %1). Try again later.", status)
                                    : i18nc("@info %1 is the server's message", "The Nextcloud server failed: %1", message)},
                 {});
            return;
        }
        if (status >= 400) {
            const QString message = serverMessage(content);
            done({Error::Kind::Rejected,
                  status,
                  message.isEmpty() ? i18nc("@info %1 is an HTTP status", "Nextcloud refused the change (HTTP %1).", status)
                                    : i18nc("@info %1 is the server's message", "Nextcloud refused the change: %1", message)},
                 {});
            return;
        }
        done({}, content);
    });
}

void Client::notes(const QDateTime &prunedBefore, bool withContent, std::function<void(const Error &, const QList<Note> &)> done)
{
    QList<std::pair<QString, QString>> query;
    if (!withContent) {
        query.append({u"exclude"_s, u"content"_s});
    }
    if (prunedBefore.isValid()) {
        query.append({u"pruneBefore"_s, QString::number(prunedBefore.toSecsSinceEpoch())});
    }
    send(Method::Get, u"/notes"_s, query, {}, {}, [done = std::move(done)](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto notes = parseNotes(body);
        if (!notes) {
            done(invalid(), {});
            return;
        }
        done({}, *notes);
    });
}

namespace
{
std::function<void(const Error &, const QByteArray &)> expectNote(Client::NoteDone done)
{
    return [done = std::move(done)](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto note = parseNote(body);
        if (!note) {
            done(invalid(), {});
            return;
        }
        done({}, *note);
    };
}
}

void Client::note(qint64 id, NoteDone done)
{
    send(Method::Get, u"/notes/"_s + QString::number(id), {}, {}, {}, expectNote(std::move(done)));
}

void Client::createNote(const Note &note, NoteDone done)
{
    send(Method::Post, u"/notes"_s, {}, noteBody(note, note.favorite), {}, expectNote(std::move(done)));
}

void Client::updateNote(const Note &note, NoteDone done)
{
    send(Method::Put, u"/notes/"_s + QString::number(note.id), {}, noteBody(note, false), note.etag.toUtf8(), expectNote(std::move(done)));
}

void Client::deleteNote(qint64 id, Done done)
{
    send(Method::Delete, u"/notes/"_s + QString::number(id), {}, {}, {}, [done = std::move(done)](const Error &error, const QByteArray &) {
        done(error);
    });
}

void Client::settings(std::function<void(const Error &, const Settings &)> done)
{
    send(Method::Get, u"/settings"_s, {}, {}, {}, [done = std::move(done)](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto settings = parseSettings(body);
        if (!settings) {
            done(invalid(), {});
            return;
        }
        done({}, *settings);
    });
}
} // namespace OpusMC::NextcloudNotes

#include "moc_nextcloudnotesclient.cpp"
