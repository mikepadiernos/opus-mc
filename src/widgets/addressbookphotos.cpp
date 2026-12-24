/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "addressbookphotos.h"

#include <Akonadi/ContactSearchJob>
#include <Akonadi/Monitor>
#include <KContacts/Addressee>

namespace KMail
{
namespace
{
/** How many lookups run at once. */
constexpr int parallel = 4;
/** Photos are kept at this size; pictures in the list are smaller. */
constexpr int keptSize = 96;
}

AddressBookPhotos::AddressBookPhotos(QObject *parent)
    : SenderPhotoProvider(parent)
{
    // A changed address book may change any photo, so everything is looked up again.
    auto monitor = new Akonadi::Monitor(this);
    monitor->setMimeTypeMonitored(KContacts::Addressee::mimeType());
    const auto forget = [this]() {
        mKnown.clear();
        Q_EMIT changed();
    };
    connect(monitor, &Akonadi::Monitor::itemAdded, this, forget);
    connect(monitor, &Akonadi::Monitor::itemChanged, this, forget);
    connect(monitor, &Akonadi::Monitor::itemRemoved, this, forget);
}

AddressBookPhotos::~AddressBookPhotos() = default;

QImage AddressBookPhotos::photo(const QString &address)
{
    const QString key = address.toLower();
    if (const auto it = mKnown.constFind(key); it != mKnown.constEnd()) {
        return it->photo;
    }
    lookUp(key);
    return {};
}

bool AddressBookPhotos::isOrganization(const QString &address)
{
    const QString key = address.toLower();
    if (const auto it = mKnown.constFind(key); it != mKnown.constEnd()) {
        return it->organization;
    }
    lookUp(key);
    return false;
}

void AddressBookPhotos::lookUp(const QString &address)
{
    if (address.isEmpty() || mPending.contains(address)) {
        return;
    }
    mPending.insert(address);
    mQueue.append(address);
    startNext();
}

void AddressBookPhotos::startNext()
{
    while (mRunning < parallel && !mQueue.isEmpty()) {
        const QString address = mQueue.takeFirst();
        auto job = new Akonadi::ContactSearchJob(this);
        job->setLimit(1);
        job->setQuery(Akonadi::ContactSearchJob::Email, address, Akonadi::ContactSearchJob::ExactMatch);
        job->setProperty("address", address);
        connect(job, &KJob::result, this, &AddressBookPhotos::lookedUp);
        ++mRunning;
    }
}

void AddressBookPhotos::lookedUp(KJob *job)
{
    --mRunning;
    const QString address = job->property("address").toString();
    mPending.remove(address);
    Entry entry;
    if (!job->error()) {
        const KContacts::Addressee::List contacts = static_cast<Akonadi::ContactSearchJob *>(job)->contacts();
        if (!contacts.isEmpty()) {
            const KContacts::Addressee &contact = contacts.constFirst();
            const KContacts::Picture picture = contact.photo();
            // Only a photo stored in the contact; a link would need the network.
            if (picture.isIntern() && !picture.data().isNull()) {
                entry.photo = picture.data().scaled(keptSize, keptSize, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            }
            entry.organization = contact.kind().compare(QLatin1StringView("org"), Qt::CaseInsensitive) == 0
                || (!contact.organization().isEmpty() && contact.givenName().isEmpty() && contact.familyName().isEmpty());
        }
    }
    mKnown.insert(address, entry);
    if (!entry.photo.isNull() || entry.organization) {
        Q_EMIT changed();
    }
    startNext();
}
} // namespace KMail

#include "moc_addressbookphotos.cpp"
