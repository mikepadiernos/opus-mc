/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>
#include <QSet>
#include <QString>

namespace Akonadi
{
class AgentInstance;
}

namespace KIdentityManagementCore
{
class IdentityManager;
}

namespace KMail
{
/**
 * Creates the accounts behind one Google address (#500): KDE's IMAP resource
 * with an SMTP transport and an identity for Gmail, and KDE's Google resource
 * for calendars, contacts, and tasks. The two sign in separately, since each
 * is registered with Google for its own services.
 */
class GoogleAccountSetup : public QObject
{
    Q_OBJECT
public:
    enum class Service {
        Mail,
        /** Calendars, contacts, and tasks: KDE's Google resource keeps them in one account. */
        Groupware,
    };
    Q_ENUM(Service)

    explicit GoogleAccountSetup(KIdentityManagementCore::IdentityManager *identities, QObject *parent = nullptr);

    /** Returns @p text as a full address, with gmail.com when only a user name was entered, or an empty string when it is not one. */
    [[nodiscard]] static QString normalizedAddress(const QString &text);
    /** Returns the identifier of the resource type behind @p service. */
    [[nodiscard]] static QString resourceType(Service service);
    /** Returns whether the resource behind @p service is installed. */
    [[nodiscard]] static bool isInstalled(Service service);
    /** Returns the address of @p instance when it is a Gmail account, or an empty string. */
    [[nodiscard]] static QString mailAddress(const Akonadi::AgentInstance &instance);
    /** Returns the services that already have an account for @p address. */
    [[nodiscard]] static QSet<Service> existingServices(const QString &address);

    /**
     * Adds Gmail for @p address, which GoogleMailSignIn signed in before. A
     * transport or identity the address already has is kept. Reports
     * mailReady() once the account has its settings, or failed().
     */
    void addMail(const QString &address);
    /** Adds an account for calendars, contacts, and tasks. Reports groupwareCreated() or failed(); its own settings hold the sign-in. */
    void addGroupware(const QString &address);

Q_SIGNALS:
    void mailReady(const QString &identifier);
    void groupwareCreated(const QString &identifier);
    void failed(KMail::GoogleAccountSetup::Service service, const QString &message);

private:
    /** Returns the ID of the transport that sends through Gmail as @p address, made if there is none. */
    [[nodiscard]] int ensureTransport(const QString &address);
    /** Returns the ID of the identity of @p address, made if there is none, sending through @p transport unless it has its own. */
    [[nodiscard]] uint ensureIdentity(const QString &address, int transport);
    /** Sends the settings to the new resource @p identifier, trying again while it starts. */
    void configureMail(const QString &identifier, const QString &address, uint identity, int attempt);

    KIdentityManagementCore::IdentityManager *const mIdentities;
};
} // namespace KMail
