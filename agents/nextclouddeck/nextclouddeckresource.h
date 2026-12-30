/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "deckmapping.h"
#include "nextclouddeckclient.h"

#include <Akonadi/ResourceBase>

#include <memory>

namespace OpusMC::NextcloudDeck
{
/**
 * Akonadi resource for the Nextcloud Deck boards of an account (#455), so
 * they show in the Tasks workspace beside other task lists and stay usable
 * offline.
 *
 * The account is the root collection and each board a task list below it,
 * with the board's color. Cards are to-dos
 * (application/x-vnd.akonadi.calendar.todo): the title, Markdown
 * description, due date, done state, and labels as categories; the stack is
 * kept as a custom property, and changing it moves the card. The remote id
 * is the card's id; the remote revision is a CardRevision.
 *
 * A sync lists each board's stacks with their cards, one request per board,
 * and stores only the cards whose revision changed, keeping what Deck has no
 * place for, such as a task's priority. Changes made offline are recorded by
 * Akonadi and sent in order when the connection returns. Deck
 * does not check versions itself, so before a change the card is read again:
 * when it changed on the server since this version was based on it, this
 * version is saved as a separate card and the server's comes back, so
 * nothing is overwritten. Archived cards are not shown.
 *
 * The account is set with configureAccount() on the
 * org.kde.opusmc.NextcloudDeck D-Bus interface at /NextcloudDeck; the app
 * password is kept in the system keychain.
 */
class NextcloudDeckResource : public Akonadi::ResourceBase, public Akonadi::AgentBase::ObserverV2
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.opusmc.NextcloudDeck")

public:
    explicit NextcloudDeckResource(const QString &id);
    ~NextcloudDeckResource() override;

    /** Remote id of the root collection, which holds the boards. */
    static constexpr QLatin1StringView rootRemoteId{"/"};
    static constexpr QLatin1StringView keychainService{"opus-mc-nextcloud-deck"};

public Q_SLOTS:
    /**
     * Uses the Nextcloud account at @p server as @p user. A non-empty
     * @p appPassword replaces the stored one. Then syncs.
     */
    Q_SCRIPTABLE void configureAccount(const QString &server, const QString &user, const QString &appPassword);

protected:
    void retrieveCollections() override;
    void retrieveItems(const Akonadi::Collection &collection) override;
    bool retrieveItems(const Akonadi::Item::List &items, const QSet<QByteArray> &parts) override;

    void itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection) override;
    void itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &parts) override;
    void itemRemoved(const Akonadi::Item &item) override;
    void itemMoved(const Akonadi::Item &item, const Akonadi::Collection &source, const Akonadi::Collection &destination) override;
    void collectionAdded(const Akonadi::Collection &collection, const Akonadi::Collection &parent) override;
    void collectionChanged(const Akonadi::Collection &collection) override;
    void collectionRemoved(const Akonadi::Collection &collection) override;

private:
    using CardDone = std::function<void(const Error &, const Card &)>;

    void loadPassword();
    /** The client for the configured account, or nullptr after cancelling the task. */
    Client *client();
    /**
     * Handles an error that may pass: waits offline and retries, or marks the
     * account broken until the user fixes it. @return false for other errors.
     */
    bool handleTransientError(const Error &error);
    /** Reports @p error for a change that cannot be sent, unless it may pass, and lets the next change go. */
    void changeFailed(const Error &error, const QString &message);
    [[nodiscard]] QString host();
    [[nodiscard]] Akonadi::Collection rootCollection();
    [[nodiscard]] Akonadi::Collection boardCollection(const Board &board) const;
    /** Creates a card for @p todo on @p boardId, in its stack or the first one, with its labels and done state. */
    void createCard(qint64 boardId, const KCalendarCore::Todo::Ptr &todo, const CardDone &done);
    /**
     * Saves @p todo onto @p current, the card as the server has it now: its
     * fields, its labels, and its stack, when the to-do's stack differs from
     * @p seenStackId, the one it was last synced in. Calls @p done with the
     * card as saved.
     */
    void saveCard(qint64 boardId, const Card &current, const KCalendarCore::Todo::Ptr &todo, qint64 seenStackId, const CardDone &done);
    /** Gives the card the labels named @p titles, creating missing ones on the board. */
    void setLabels(qint64 boardId, const Card &card, const QStringList &titles, const Client::Done &done);
    /** Saves @p todo as a separate card on @p boardId, so a change the server would lose is kept. */
    void keepAsCopy(qint64 boardId, const KCalendarCore::Todo::Ptr &todo);
    /** Commits @p item as card @p card on @p boardId; its payload is refreshed with the next sync. */
    void commitCard(const Akonadi::Item &item, qint64 boardId, const Card &card);

    std::unique_ptr<Client> mClient;
    QString mPassword;
    bool mPasswordLoaded = false;
};
} // namespace OpusMC::NextcloudDeck
