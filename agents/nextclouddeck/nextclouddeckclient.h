/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>

#include <functional>
#include <optional>

class QJsonObject;
class QNetworkAccessManager;

namespace OpusMC::NextcloudDeck
{
/** A Nextcloud account as the Deck client needs it. */
struct Account {
    /** The server address, such as https://cloud.example.org; a subdirectory install is kept. */
    QUrl server;
    QString user;
    /** An app password; never put in URLs or logs. */
    QString appPassword;
};

/** Why a request failed; None when it did not. */
struct Error {
    enum class Kind {
        None,
        /** The address is not https, and not a server on this computer; nothing was sent. */
        Insecure,
        /** The server could not be reached, or did not answer in time. */
        Unreachable,
        /** The server rejected the user name or app password. */
        Unauthorized,
        /** The server has no Deck app, or one without API v1.0. */
        DeckMissing,
        /** The server redirected the request; the account should use the new address. */
        Redirected,
        /** The card changed on the server since it was read; nothing was overwritten. */
        Conflict,
        /** The board, stack, or card is not on the server any more. */
        NotFound,
        /** The server refused the change, for example on a board shared read-only. */
        Rejected,
        /** The server failed, or is in maintenance. */
        Server,
        /** The answer was not what the Deck API describes. */
        InvalidResponse,
    };
    Kind kind = Kind::None;
    /** HTTP status, or 0 when there was none. */
    int httpStatus = 0;
    /** User-facing explanation. */
    QString message;

    [[nodiscard]] explicit operator bool() const
    {
        return kind != Kind::None;
    }
};

/** A board's label; cards carry the labels assigned to them. */
struct Label {
    qint64 id = 0;
    QString title;
    /** Hex color without "#", such as "31CC7C". */
    QString color;
};

/** A card: a task in one of a board's stacks. */
struct Card {
    qint64 id = 0;
    qint64 stackId = 0;
    QString title;
    /** Markdown. */
    QString description;
    /** "plain" for every card made in Deck's interface. */
    QString type = QStringLiteral("plain");
    /** The user id of the card's owner; an update must send it back. */
    QString owner;
    int order = 0;
    bool archived = false;
    /** The due date, or invalid for none. */
    QDateTime due;
    /** When the card was marked done, or invalid while it is not. */
    QDateTime done;
    /** Whether the server has the done field (Deck 1.12 and later); older ones use a "Done" stack. */
    bool hasDone = false;
    QList<Label> labels;
    QDateTime created;
    /** Seconds since the epoch of the last change to the card itself. */
    qint64 lastModified = 0;
    /** Changes with the card, or with anything below it. */
    QString etag;
};

/** A column of a board, with its cards in order. */
struct Stack {
    qint64 id = 0;
    qint64 boardId = 0;
    QString title;
    int order = 0;
    QString etag;
    QList<Card> cards;
};

/** A board the user can see, with its labels and what the user may do on it. */
struct Board {
    qint64 id = 0;
    QString title;
    /** Hex color without "#". */
    QString color;
    bool archived = false;
    /** Deleted boards stay listed until Deck removes them for good. */
    bool deleted = false;
    bool canEdit = false;
    bool canManage = false;
    QList<Label> labels;
    qint64 lastModified = 0;
    QString etag;
};

/** Parsers for Deck API responses; nothing when the document does not match. */
[[nodiscard]] std::optional<Board> parseBoard(const QByteArray &json);
[[nodiscard]] std::optional<QList<Board>> parseBoards(const QByteArray &json);
[[nodiscard]] std::optional<Stack> parseStack(const QByteArray &json);
[[nodiscard]] std::optional<QList<Stack>> parseStacks(const QByteArray &json);
[[nodiscard]] std::optional<Card> parseCard(const QByteArray &json);
[[nodiscard]] std::optional<Label> parseLabel(const QByteArray &json);

/**
 * Talks to the Nextcloud Deck app through its
 * [REST API v1.0](https://deck.readthedocs.io/en/latest/API/).
 *
 * Every call is asynchronous and calls its callback exactly once. Requests go
 * only to https addresses, or plain http on this computer; the app password
 * travels in the Authorization header. Redirects are not followed, so the
 * password never reaches another address; they are reported as Redirected.
 * Deck does not check versions on updates, so the caller compares a card's
 * lastModified before changing it; see the resource.
 */
class Client : public QObject
{
    Q_OBJECT
public:
    /** Seconds without network progress before a request fails. */
    static constexpr int defaultTimeoutSeconds = 60;

    explicit Client(const Account &account, QObject *parent = nullptr);
    ~Client() override;

    /** Returns whether requests to @p server may be sent: https, or http on this computer. */
    [[nodiscard]] static bool isSecure(const QUrl &server);

    /** Returns the API v1.0 base address for @p server. */
    [[nodiscard]] static QUrl apiBase(const QUrl &server);

    void setTimeoutSeconds(int seconds);

    using Done = std::function<void(const Error &)>;
    using BoardDone = std::function<void(const Error &, const Board &)>;
    using StackDone = std::function<void(const Error &, const Stack &)>;
    using CardDone = std::function<void(const Error &, const Card &)>;
    using LabelDone = std::function<void(const Error &, const Label &)>;

    /** Every board the user can see, with labels and permissions. */
    void boards(std::function<void(const Error &, const QList<Board> &)> done);
    void board(qint64 boardId, BoardDone done);
    void createBoard(const QString &title, const QString &color, BoardDone done);
    /** Saves @p board's title, color, and archived state. */
    void updateBoard(const Board &board, BoardDone done);
    void deleteBoard(qint64 boardId, Done done);

    /** The board's stacks in order, each with its cards that are not archived. */
    void stacks(qint64 boardId, std::function<void(const Error &, const QList<Stack> &)> done);
    void createStack(qint64 boardId, const QString &title, int order, StackDone done);

    void card(qint64 boardId, qint64 stackId, qint64 cardId, CardDone done);
    /** Creates a card from @p card's title, description, order, and due date in @p stackId. */
    void createCard(qint64 boardId, qint64 stackId, const Card &card, CardDone done);
    /**
     * Saves @p card's title, description, due date, and done state, in its
     * stack; type, owner, and order are sent back as given.
     */
    void updateCard(qint64 boardId, const Card &card, CardDone done);
    /** Moves the card from @p fromStackId to @p toStackId, at @p order. */
    void moveCard(qint64 boardId, qint64 fromStackId, qint64 cardId, qint64 toStackId, int order, Done done);
    void deleteCard(qint64 boardId, qint64 stackId, qint64 cardId, Done done);
    void assignLabel(qint64 boardId, qint64 stackId, qint64 cardId, qint64 labelId, Done done);
    void removeLabel(qint64 boardId, qint64 stackId, qint64 cardId, qint64 labelId, Done done);
    void createLabel(qint64 boardId, const QString &title, const QString &color, LabelDone done);

private:
    enum class Method {
        Get,
        Post,
        Put,
        Delete,
    };
    void send(Method method, const QString &path, const QJsonObject &body, std::function<void(const Error &, const QByteArray &)> done);

    Account mAccount;
    QNetworkAccessManager *const mNetwork;
};
} // namespace OpusMC::NextcloudDeck
