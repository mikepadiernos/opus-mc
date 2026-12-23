/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "conflicttracker.h"

#include <Akonadi/AgentBase>
#include <Akonadi/Collection>
#include <Akonadi/Item>

#include <QHash>
#include <QJsonArray>
#include <QQueue>
#include <QSet>

/**
 * Keeps both versions when a calendar or contact change made on this computer
 * meets a different change on the server (#281).
 *
 * KDE's DAV groupware resource settles such a conflict by taking the server's
 * version, which drops the local change without a word. This agent follows the
 * items of every DAV groupware account, notices when the server's version
 * replaces a change that waited to be sent, and stores the local version as a
 * new item next to it, with "(conflict copy)" added to its title. The resource
 * then uploads the copy like any other new item, and a notification says what
 * happened. Changes that wait are saved, so this holds across restarts while
 * offline.
 *
 * Its file, opus-mc/conflictguard/<identifier>.json in the generic data
 * location, holds "pending", the changes that wait, and "conflicts", the most
 * recent conflicts with "account" (the resource identifier), "title", "time"
 * (ISO 8601, UTC), and "kept" (whether the copy was stored). The Accounts
 * window reads the conflicts (#255).
 */
class ConflictGuardAgent : public Akonadi::AgentBase, public Akonadi::AgentBase::Observer
{
    Q_OBJECT
public:
    explicit ConflictGuardAgent(const QString &id);
    ~ConflictGuardAgent() override;

protected:
    void itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection) override;
    void itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &partIdentifiers) override;
    void itemRemoved(const Akonadi::Item &item) override;

private:
    struct Event {
        bool removed = false;
        Akonadi::Item item;
        Akonadi::Collection::Id collection = -1;
    };

    void seed();
    void seedItems(const Akonadi::Collection::List &collections);
    void seedFinished();
    void enqueue(const Event &event);
    void processQueue();
    void classify(Akonadi::Collection::Id collection);
    void apply(const Event &event);
    void keepCopy(const Akonadi::Item &item, const QByteArray &lost);
    void report(const QString &account, const QString &title, bool copied);
    void load();
    void save() const;
    [[nodiscard]] QString storePath() const;

    OpusMC::ConflictGuard::ConflictTracker mTracker;
    /** The guarded collections and the accounts they belong to. */
    QHash<Akonadi::Collection::Id, QString> mGuarded;
    QSet<Akonadi::Collection::Id> mIgnored;
    QQueue<Event> mQueue;
    QJsonArray mConflicts;
    int mSeedJobs = 0;
    bool mSeeded = false;
    bool mClassifying = false;
};
