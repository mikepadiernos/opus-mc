/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>
#include <QString>

class QWidget;

namespace Akonadi
{
class AgentInstance;
}

namespace KMail
{
/**
 * Renames accounts without their settings dialogs (#509). A name changes at
 * once and only on this computer. Many resources take their name from their own
 * settings when they start, so it is saved there as well; KDE's Google resource
 * has no such setting and names itself, so its name is kept here and given back.
 */
class AccountNames : public QObject
{
    Q_OBJECT
public:
    [[nodiscard]] static AccountNames *self();

    /** Returns the name of the account @p identifier, or an empty string when there is no such account. */
    [[nodiscard]] static QString name(const QString &identifier);
    /** Renames the account @p identifier. Surrounding spaces are dropped; an empty or unchanged name changes nothing. */
    void rename(const QString &identifier, const QString &name);
    /** Asks for a new name of the account @p identifier, then renames it. */
    void askAndRename(const QString &identifier, QWidget *parent);

Q_SIGNALS:
    void nameChanged(const QString &identifier);

private:
    explicit AccountNames(QObject *parent);
    /** Gives @p instance the name kept for it when it named itself. */
    void restoreName(const Akonadi::AgentInstance &instance);
};
} // namespace KMail
