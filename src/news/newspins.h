/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

#include <KSharedConfig>

#include <QList>

namespace KMail
{
/**
 * Feeds pinned to the top of the News workspace, under All Unread and Starred,
 * in the order they were pinned. Saved in the app's configuration by feed
 * collection, so they work the same for every news source.
 */
class NewsPins
{
public:
    explicit NewsPins(KSharedConfig::Ptr config);

    [[nodiscard]] QList<Akonadi::Collection::Id> feeds() const;
    [[nodiscard]] bool isPinned(Akonadi::Collection::Id feed) const;

    /** Pins @p feed at the end, or unpins it. */
    void setPinned(Akonadi::Collection::Id feed, bool pinned);

private:
    void save(const QList<Akonadi::Collection::Id> &feeds);

    KSharedConfig::Ptr mConfig;
};
} // namespace KMail
