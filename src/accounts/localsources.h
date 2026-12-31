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

namespace KMail
{
/**
 * Each feature's default source that needs no account (#373), as Mail has
 * Local Folders and News has Local Feeds: **Local Calendar**, an iCalendar
 * file in the profile that holds both events and tasks, and **Local Address
 * Book**, a folder of vCards.
 *
 * A source is made the first time a feature that uses it opens. An existing
 * resource of the same kind is adopted instead of making a second one; it is
 * renamed only while it still has its default name. The sources are
 * remembered by identifier, and the Accounts window keeps them from being
 * removed.
 */
class LocalSources : public QObject
{
    Q_OBJECT
public:
    enum class Kind {
        /** Events and tasks: KDE's single-file iCalendar resource cannot keep one without the other. */
        Calendar,
        AddressBook,
    };
    Q_ENUM(Kind)

    /** The one instance the workspaces share, so a source is made once. */
    static LocalSources *self();

    [[nodiscard]] static QString resourceType(Kind kind);
    [[nodiscard]] static QString defaultName(Kind kind);
    /** Where a new source keeps its data: a file for the calendar, a folder for the address book, in the profile. */
    [[nodiscard]] static QString defaultPath(Kind kind);
    /** Returns the identifier of the resource kept as the local source of @p kind, or an empty string. */
    [[nodiscard]] static QString identifier(Kind kind);
    /** Returns whether @p identifier is a local source, which cannot be removed. */
    [[nodiscard]] static bool isLocalSource(const QString &identifier);
    /**
     * What a workspace shows when the local source of @p kind can't be made:
     * the missing backend when @p backendInstalled is false, otherwise
     * @p error. Nothing is installed or started to fix it.
     */
    [[nodiscard]] static QString describeFailure(Kind kind, bool backendInstalled, const QString &error = {});

    /**
     * Makes sure the local source of @p kind exists: the one remembered, an
     * existing resource of its kind, or a new one. Reports ready() or
     * failed(), with a message from describeFailure(); does nothing more
     * while a source of that kind is being made.
     */
    void ensure(Kind kind);

Q_SIGNALS:
    void ready(KMail::LocalSources::Kind kind, const QString &identifier);
    void failed(KMail::LocalSources::Kind kind, const QString &message);

private:
    explicit LocalSources(QObject *parent = nullptr);
    void remember(Kind kind, const Akonadi::AgentInstance &instance);
    void configure(Kind kind, const QString &identifier, int attempt);

    /** The kinds being made, as ints. */
    QSet<int> mPending;
};
} // namespace KMail
