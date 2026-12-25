/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "feedstore.h"

#include <Akonadi/Attribute>

namespace OpusMC::Feeds
{
/**
 * Marks a collection as a feed and carries its address and update status, so
 * the News workspace can show errors without asking the resource.
 *
 * A client subscribes by creating a collection with this attribute and only
 * the address set; the resource maintains the status.
 */
class FeedAttribute : public Akonadi::Attribute
{
public:
    FeedAttribute();
    explicit FeedAttribute(const QUrl &address, const FeedStatus &status = {}, const QString &user = {}, const FeedSettings &settings = {});

    [[nodiscard]] QUrl address() const;
    [[nodiscard]] FeedStatus status() const;
    /** User name of a protected feed, or empty. The password is never part of the attribute. */
    [[nodiscard]] QString user() const;
    [[nodiscard]] FeedSettings settings() const;

    [[nodiscard]] QByteArray type() const override;
    [[nodiscard]] Akonadi::Attribute *clone() const override;
    [[nodiscard]] QByteArray serialized() const override;
    void deserialize(const QByteArray &data) override;

private:
    QUrl mAddress;
    FeedStatus mStatus;
    QString mUser;
    FeedSettings mSettings;
};
}
