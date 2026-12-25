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

class QNetworkAccessManager;

namespace OpusMC::NextcloudNotes
{
/** A Nextcloud account as the Notes client needs it. */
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
        /** The server has no Notes app, or one without API v1. */
        NotesMissing,
        /** The server redirected the request; the account should use the new address. */
        Redirected,
        /** The note changed on the server since it was read; nothing was overwritten. */
        Conflict,
        /** The note is not on the server any more. */
        NotFound,
        /** The server refused the change, for example a read-only note. */
        Rejected,
        /** The server failed, or is in maintenance. */
        Server,
        /** The answer was not what API v1 describes. */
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

/** A note as the Notes app keeps it: a Markdown file in a category folder. */
struct Note {
    qint64 id = 0;
    /** Changes with every edit; sent back with an update so a newer server copy is never overwritten. */
    QString etag;
    bool readOnly = false;
    /** Markdown text; empty when the list was asked for without content. */
    QString content;
    QString title;
    /** Folder path below the notes folder, with "/" between levels; empty for the top. */
    QString category;
    bool favorite = false;
    /** Last change, in UTC. */
    QDateTime modified;
    /**
     * Whether the server sent only the id because the note did not change
     * since the time given to notes(); the other fields are then empty.
     */
    bool pruned = false;
};

/** Where and how the Notes app keeps notes. */
struct Settings {
    /** The notes folder in the user's files, such as "Notes". */
    QString notesPath;
    /** ".md" or ".txt". */
    QString fileSuffix;
};

/** Parsers for API v1 responses; nothing when the document does not match. */
[[nodiscard]] std::optional<Note> parseNote(const QByteArray &json);
[[nodiscard]] std::optional<QList<Note>> parseNotes(const QByteArray &json);
[[nodiscard]] std::optional<Settings> parseSettings(const QByteArray &json);

/**
 * Talks to the Nextcloud Notes app through its
 * [API v1](https://github.com/nextcloud/notes/blob/main/docs/api/v1.md).
 *
 * Every call is asynchronous and calls its callback exactly once. Requests go
 * only to https addresses, or plain http on this computer; the app password
 * travels in the Authorization header. Redirects are not followed, so the
 * password never reaches another address; they are reported as Redirected.
 * Updates carry the note's ETag, so a note edited elsewhere is reported as a
 * Conflict instead of being overwritten.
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

    /** Returns the API v1 base address for @p server. */
    [[nodiscard]] static QUrl apiBase(const QUrl &server);

    void setTimeoutSeconds(int seconds);

    using Done = std::function<void(const Error &)>;
    using NoteDone = std::function<void(const Error &, const Note &)>;

    /**
     * Lists every note. Notes unchanged since @p prunedBefore (when valid)
     * come back pruned, with only their id, so a sync downloads only changes;
     * with @p withContent false, no note has its content.
     */
    void notes(const QDateTime &prunedBefore, bool withContent, std::function<void(const Error &, const QList<Note> &)> done);
    void note(qint64 id, NoteDone done);
    /** Creates a note from @p note's content, category, and favorite; the server names it from its first line. */
    void createNote(const Note &note, NoteDone done);
    /**
     * Saves @p note's content and category; its favorite stays as set in
     * Nextcloud. With an ETag, a note changed on the server since then is a
     * Conflict and stays as it is.
     */
    void updateNote(const Note &note, NoteDone done);
    void deleteNote(qint64 id, Done done);
    void settings(std::function<void(const Error &, const Settings &)> done);

private:
    enum class Method {
        Get,
        Post,
        Put,
        Delete,
    };
    void send(Method method,
              const QString &path,
              const QList<std::pair<QString, QString>> &query,
              const QByteArray &body,
              const QByteArray &ifMatch,
              std::function<void(const Error &, const QByteArray &)> done);

    Account mAccount;
    QNetworkAccessManager *const mNetwork;
};
} // namespace OpusMC::NextcloudNotes
