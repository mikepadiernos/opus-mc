/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "senderavatarstrip.h"

#include <QHash>
#include <QSet>
#include <QStringList>

class KJob;

namespace KMail
{
/**
 * Sender pictures from the local address book (#425): the photo stored in
 * the contact found by the sender's address. Remote photo links are never
 * followed. Contacts are looked up a few at a time and remembered, including
 * addresses without a contact, until the address book changes.
 */
class AddressBookPhotos : public SenderPhotoProvider
{
    Q_OBJECT
public:
    explicit AddressBookPhotos(QObject *parent = nullptr);
    ~AddressBookPhotos() override;

    [[nodiscard]] QImage photo(const QString &address) override;
    [[nodiscard]] bool isOrganization(const QString &address) override;

private:
    struct Entry {
        QImage photo;
        bool organization = false;
    };
    void lookUp(const QString &address);
    void startNext();
    void lookedUp(KJob *job);

    QHash<QString, Entry> mKnown;
    QSet<QString> mPending;
    QStringList mQueue;
    int mRunning = 0;
};
} // namespace KMail
