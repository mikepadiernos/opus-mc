/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "nextclouddeckclient.h"

#include <KLocalizedString>

#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimeZone>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::NextcloudDeck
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

bool hasId(const QJsonObject &json)
{
    const QJsonValue id = json.value("id"_L1);
    return id.isDouble() && id.toInteger() > 0;
}

QDateTime dateFrom(const QJsonValue &value)
{
    if (!value.isString() || value.toString().isEmpty()) {
        return {};
    }
    const QDateTime parsed = QDateTime::fromString(value.toString(), Qt::ISODate);
    return parsed.isValid() ? parsed.toUTC() : QDateTime();
}

QJsonValue dateValue(const QDateTime &date)
{
    return date.isValid() ? QJsonValue(date.toUTC().toString(Qt::ISODate)) : QJsonValue(QJsonValue::Null);
}

std::optional<Label> labelFrom(const QJsonObject &json)
{
    if (!hasId(json)) {
        return std::nullopt;
    }
    return Label{json.value("id"_L1).toInteger(), json.value("title"_L1).toString(), json.value("color"_L1).toString()};
}

QList<Label> labelsFrom(const QJsonValue &value)
{
    QList<Label> labels;
    const QJsonArray array = value.toArray();
    for (const QJsonValue &each : array) {
        if (const auto label = labelFrom(each.toObject())) {
            labels.append(*label);
        }
    }
    return labels;
}

std::optional<Card> cardFrom(const QJsonObject &json)
{
    if (!hasId(json)) {
        return std::nullopt;
    }
    Card card;
    card.id = json.value("id"_L1).toInteger();
    card.stackId = json.value("stackId"_L1).toInteger();
    card.title = json.value("title"_L1).toString();
    card.description = json.value("description"_L1).toString();
    card.type = json.value("type"_L1).toString(u"plain"_s);
    // The owner is an object in listings, and a user id in older answers.
    const QJsonValue owner = json.value("owner"_L1);
    card.owner = owner.isObject() ? owner.toObject().value("uid"_L1).toString() : owner.toString();
    card.order = json.value("order"_L1).toInt();
    card.archived = json.value("archived"_L1).toBool();
    card.due = dateFrom(json.value("duedate"_L1));
    card.hasDone = json.contains("done"_L1);
    card.done = dateFrom(json.value("done"_L1));
    card.labels = labelsFrom(json.value("labels"_L1));
    const qint64 created = json.value("createdAt"_L1).toInteger();
    if (created > 0) {
        card.created = QDateTime::fromSecsSinceEpoch(created, QTimeZone::UTC);
    }
    card.lastModified = json.value("lastModified"_L1).toInteger();
    card.etag = json.value("ETag"_L1).toString();
    return card;
}

std::optional<Stack> stackFrom(const QJsonObject &json)
{
    if (!hasId(json)) {
        return std::nullopt;
    }
    Stack stack;
    stack.id = json.value("id"_L1).toInteger();
    stack.boardId = json.value("boardId"_L1).toInteger();
    stack.title = json.value("title"_L1).toString();
    stack.order = json.value("order"_L1).toInt();
    stack.etag = json.value("ETag"_L1).toString();
    const QJsonArray cards = json.value("cards"_L1).toArray();
    for (const QJsonValue &value : cards) {
        const auto card = value.isObject() ? cardFrom(value.toObject()) : std::nullopt;
        if (!card) {
            return std::nullopt;
        }
        stack.cards.append(*card);
    }
    return stack;
}

std::optional<Board> boardFrom(const QJsonObject &json)
{
    if (!hasId(json)) {
        return std::nullopt;
    }
    Board board;
    board.id = json.value("id"_L1).toInteger();
    board.title = json.value("title"_L1).toString();
    board.color = json.value("color"_L1).toString();
    board.archived = json.value("archived"_L1).toBool();
    board.deleted = json.value("deletedAt"_L1).toInteger() > 0;
    const QJsonObject permissions = json.value("permissions"_L1).toObject();
    board.canEdit = permissions.value("PERMISSION_EDIT"_L1).toBool();
    board.canManage = permissions.value("PERMISSION_MANAGE"_L1).toBool();
    board.labels = labelsFrom(json.value("labels"_L1));
    board.lastModified = json.value("lastModified"_L1).toInteger();
    board.etag = json.value("ETag"_L1).toString();
    return board;
}

template<typename T>
std::optional<T> parseOne(const QByteArray &json, std::optional<T> (*from)(const QJsonObject &))
{
    const auto parsed = document(json);
    if (!parsed || !parsed->isObject()) {
        return std::nullopt;
    }
    return from(parsed->object());
}

template<typename T>
std::optional<QList<T>> parseMany(const QByteArray &json, std::optional<T> (*from)(const QJsonObject &))
{
    const auto parsed = document(json);
    if (!parsed || !parsed->isArray()) {
        return std::nullopt;
    }
    QList<T> result;
    const QJsonArray array = parsed->array();
    for (const QJsonValue &value : array) {
        const auto each = value.isObject() ? from(value.toObject()) : std::nullopt;
        if (!each) {
            return std::nullopt;
        }
        result.append(*each);
    }
    return result;
}

QString serverMessage(const QByteArray &body)
{
    if (const auto parsed = document(body); parsed && parsed->isObject()) {
        return parsed->object().value("message"_L1).toString();
    }
    return {};
}

Error invalid()
{
    return {Error::Kind::InvalidResponse, 200, i18nc("@info", "The Nextcloud Deck app sent an answer Opus MC does not understand.")};
}

/** Turns a raw answer into @p T with @p parse, or reports it as invalid. */
template<typename T>
std::function<void(const Error &, const QByteArray &)> expect(std::optional<T> (*parse)(const QByteArray &), std::function<void(const Error &, const T &)> done)
{
    return [parse, done = std::move(done)](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto value = parse(body);
        if (!value) {
            done(invalid(), {});
            return;
        }
        done({}, *value);
    };
}

std::function<void(const Error &, const QByteArray &)> ignoreBody(Client::Done done)
{
    return [done = std::move(done)](const Error &error, const QByteArray &) {
        done(error);
    };
}

QString cardPath(qint64 boardId, qint64 stackId, qint64 cardId)
{
    return u"/boards/%1/stacks/%2/cards/%3"_s.arg(boardId).arg(stackId).arg(cardId);
}
} // namespace

std::optional<Board> parseBoard(const QByteArray &json)
{
    return parseOne<Board>(json, &boardFrom);
}

std::optional<QList<Board>> parseBoards(const QByteArray &json)
{
    return parseMany<Board>(json, &boardFrom);
}

std::optional<Stack> parseStack(const QByteArray &json)
{
    return parseOne<Stack>(json, &stackFrom);
}

std::optional<QList<Stack>> parseStacks(const QByteArray &json)
{
    auto stacks = parseMany<Stack>(json, &stackFrom);
    if (stacks) {
        std::stable_sort(stacks->begin(), stacks->end(), [](const Stack &left, const Stack &right) {
            return left.order < right.order;
        });
    }
    return stacks;
}

std::optional<Card> parseCard(const QByteArray &json)
{
    return parseOne<Card>(json, &cardFrom);
}

std::optional<Label> parseLabel(const QByteArray &json)
{
    return parseOne<Label>(json, &labelFrom);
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
    base.setPath(base.path() + u"/index.php/apps/deck/api/v1.0"_s);
    return base;
}

void Client::setTimeoutSeconds(int seconds)
{
    mNetwork->setTransferTimeout(std::max(1, seconds) * 1000);
}

void Client::send(Method method, const QString &path, const QJsonObject &body, std::function<void(const Error &, const QByteArray &)> done)
{
    if (!isSecure(mAccount.server)) {
        done({Error::Kind::Insecure, 0, i18nc("@info", "Nextcloud accounts need an https address, so the app password is never sent unencrypted.")}, {});
        return;
    }
    QUrl url = apiBase(mAccount.server);
    url.setPath(url.path() + path.section(u'?', 0, 0));
    if (path.contains(u'?')) {
        url.setQuery(path.section(u'?', 1));
    }

    QNetworkRequest request(url);
    request.setRawHeader("Authorization", "Basic " + (mAccount.user + u':' + mAccount.appPassword).toUtf8().toBase64());
    request.setRawHeader("OCS-APIRequest", "true");
    request.setRawHeader("Accept", "application/json");
    const QByteArray data = body.isEmpty() ? QByteArray() : QJsonDocument(body).toJson(QJsonDocument::Compact);
    if (!data.isEmpty()) {
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json"_ba);
    }

    QNetworkReply *reply = nullptr;
    switch (method) {
    case Method::Get:
        reply = mNetwork->get(request);
        break;
    case Method::Post:
        reply = mNetwork->post(request, data);
        break;
    case Method::Put:
        reply = mNetwork->put(request, data);
        break;
    case Method::Delete:
        reply = mNetwork->deleteResource(request);
        break;
    }

    // A missing board list means a missing app; anything else missing is gone.
    const bool listing = path.section(u'?', 0, 0) == "/boards"_L1;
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
            done(listing ? Error{Error::Kind::DeckMissing, status, i18nc("@info", "This Nextcloud server has no Deck app, or one too old for Opus MC.")}
                         : Error{Error::Kind::NotFound, status, i18nc("@info", "The board or card is not on the Nextcloud server any more.")},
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

void Client::boards(std::function<void(const Error &, const QList<Board> &)> done)
{
    // details=true adds each board's labels and the user's permissions.
    send(Method::Get, u"/boards?details=true"_s, {}, [done = std::move(done)](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto boards = parseBoards(body);
        if (!boards) {
            done(invalid(), {});
            return;
        }
        done({}, *boards);
    });
}

void Client::board(qint64 boardId, BoardDone done)
{
    send(Method::Get, u"/boards/"_s + QString::number(boardId), {}, expect<Board>(&parseBoard, std::move(done)));
}

void Client::createBoard(const QString &title, const QString &color, BoardDone done)
{
    send(Method::Post, u"/boards"_s, {{u"title"_s, title}, {u"color"_s, color}}, expect<Board>(&parseBoard, std::move(done)));
}

void Client::updateBoard(const Board &board, BoardDone done)
{
    send(Method::Put,
         u"/boards/"_s + QString::number(board.id),
         {{u"title"_s, board.title}, {u"color"_s, board.color}, {u"archived"_s, board.archived}},
         expect<Board>(&parseBoard, std::move(done)));
}

void Client::deleteBoard(qint64 boardId, Done done)
{
    send(Method::Delete, u"/boards/"_s + QString::number(boardId), {}, ignoreBody(std::move(done)));
}

void Client::stacks(qint64 boardId, std::function<void(const Error &, const QList<Stack> &)> done)
{
    send(Method::Get, u"/boards/%1/stacks"_s.arg(boardId), {}, [done = std::move(done)](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto stacks = parseStacks(body);
        if (!stacks) {
            done(invalid(), {});
            return;
        }
        done({}, *stacks);
    });
}

void Client::createStack(qint64 boardId, const QString &title, int order, StackDone done)
{
    send(Method::Post, u"/boards/%1/stacks"_s.arg(boardId), {{u"title"_s, title}, {u"order"_s, order}}, expect<Stack>(&parseStack, std::move(done)));
}

void Client::card(qint64 boardId, qint64 stackId, qint64 cardId, CardDone done)
{
    send(Method::Get, cardPath(boardId, stackId, cardId), {}, expect<Card>(&parseCard, std::move(done)));
}

void Client::createCard(qint64 boardId, qint64 stackId, const Card &card, CardDone done)
{
    QJsonObject body{
        {u"title"_s, card.title},
        {u"type"_s, card.type.isEmpty() ? u"plain"_s : card.type},
        {u"order"_s, card.order},
        {u"description"_s, card.description},
    };
    if (card.due.isValid()) {
        body.insert(u"duedate"_s, dateValue(card.due));
    }
    send(Method::Post, u"/boards/%1/stacks/%2/cards"_s.arg(boardId).arg(stackId), body, expect<Card>(&parseCard, std::move(done)));
}

void Client::updateCard(qint64 boardId, const Card &card, CardDone done)
{
    const QJsonObject body{
        {u"title"_s, card.title},
        {u"type"_s, card.type.isEmpty() ? u"plain"_s : card.type},
        {u"owner"_s, card.owner},
        {u"order"_s, card.order},
        {u"description"_s, card.description},
        {u"duedate"_s, dateValue(card.due)},
        // Servers before Deck 1.12 ignore it; the resource uses a "Done" stack there.
        {u"done"_s, dateValue(card.done)},
    };
    send(Method::Put, cardPath(boardId, card.stackId, card.id), body, expect<Card>(&parseCard, std::move(done)));
}

void Client::moveCard(qint64 boardId, qint64 fromStackId, qint64 cardId, qint64 toStackId, int order, Done done)
{
    send(Method::Put, cardPath(boardId, fromStackId, cardId) + u"/reorder"_s, {{u"order"_s, order}, {u"stackId"_s, toStackId}}, ignoreBody(std::move(done)));
}

void Client::deleteCard(qint64 boardId, qint64 stackId, qint64 cardId, Done done)
{
    send(Method::Delete, cardPath(boardId, stackId, cardId), {}, ignoreBody(std::move(done)));
}

void Client::assignLabel(qint64 boardId, qint64 stackId, qint64 cardId, qint64 labelId, Done done)
{
    send(Method::Put, cardPath(boardId, stackId, cardId) + u"/assignLabel"_s, {{u"labelId"_s, labelId}}, ignoreBody(std::move(done)));
}

void Client::removeLabel(qint64 boardId, qint64 stackId, qint64 cardId, qint64 labelId, Done done)
{
    send(Method::Put, cardPath(boardId, stackId, cardId) + u"/removeLabel"_s, {{u"labelId"_s, labelId}}, ignoreBody(std::move(done)));
}

void Client::createLabel(qint64 boardId, const QString &title, const QString &color, LabelDone done)
{
    send(Method::Post, u"/boards/%1/labels"_s.arg(boardId), {{u"title"_s, title}, {u"color"_s, color}}, expect<Label>(&parseLabel, std::move(done)));
}
} // namespace OpusMC::NextcloudDeck

#include "moc_nextclouddeckclient.cpp"
