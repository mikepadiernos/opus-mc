/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messagecontacts.h"

#include <KLocalizedString>

#include <QStringList>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail::MessageContacts
{
QList<Participant> participants(const QList<Address> &addresses)
{
    QList<Participant> result;
    for (const Address &address : addresses) {
        const QString email = address.email.trimmed();
        if (email.isEmpty()) {
            continue;
        }
        auto found = std::find_if(result.begin(), result.end(), [&email](const Participant &participant) {
            return participant.email.compare(email, Qt::CaseInsensitive) == 0;
        });
        if (found == result.end()) {
            result.append({address.name.trimmed(), email, address.role});
            continue;
        }
        found->roles |= address.role;
        if (found->name.isEmpty()) {
            found->name = address.name.trimmed();
        }
    }
    return result;
}

QString roleText(int roles)
{
    QStringList names;
    if (roles & From) {
        names.append(i18nc("@item a message header", "From"));
    }
    if (roles & ReplyTo) {
        names.append(i18nc("@item a message header", "Reply-To"));
    }
    if (roles & To) {
        names.append(i18nc("@item a message header", "To"));
    }
    if (roles & Cc) {
        names.append(i18nc("@item a message header", "Cc"));
    }
    return names.join(u", "_s);
}

QString recipient(const Participant &participant)
{
    if (participant.name.isEmpty()) {
        return participant.email;
    }
    QString name = participant.name;
    // Characters with a meaning in addresses need the name in quotes.
    static const QString special = u"()<>[]:;@\\,.\""_s;
    const bool quote = std::any_of(name.cbegin(), name.cend(), [](QChar c) {
        return special.contains(c);
    });
    if (quote) {
        name.replace(u'\\', u"\\\\"_s);
        name.replace(u'"', u"\\\""_s);
        name = u'"' + name + u'"';
    }
    return name + u" <"_s + participant.email + u'>';
}
}
