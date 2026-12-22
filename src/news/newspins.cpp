/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "newspins.h"

#include <KConfigGroup>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
NewsPins::NewsPins(KSharedConfig::Ptr config)
    : mConfig(std::move(config))
{
}

QList<Akonadi::Collection::Id> NewsPins::feeds() const
{
    return mConfig->group(u"News"_s).readEntry("PinnedFeeds", QList<Akonadi::Collection::Id>());
}

bool NewsPins::isPinned(Akonadi::Collection::Id feed) const
{
    return feeds().contains(feed);
}

void NewsPins::setPinned(Akonadi::Collection::Id feed, bool pinned)
{
    QList<Akonadi::Collection::Id> pins = feeds();
    if (pinned == pins.contains(feed)) {
        return;
    }
    if (pinned) {
        pins.append(feed);
    } else {
        pins.removeAll(feed);
    }
    save(pins);
}

void NewsPins::save(const QList<Akonadi::Collection::Id> &feeds)
{
    KConfigGroup group = mConfig->group(u"News"_s);
    if (feeds.isEmpty()) {
        group.deleteEntry("PinnedFeeds");
    } else {
        group.writeEntry("PinnedFeeds", feeds);
    }
    group.sync();
}
} // namespace KMail
