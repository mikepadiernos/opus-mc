/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "contactduplicates.h"

#include <QHash>

#include <algorithm>
#include <numeric>

using namespace Qt::Literals::StringLiterals;

namespace KMail::ContactDuplicates
{
namespace
{
QString phoneKey(const QString &number)
{
    QString digits;
    for (const QChar c : number) {
        if (c.isDigit()) {
            digits.append(c);
        }
    }
    // Short numbers, such as extensions, say too little; the last nine digits leave out country and trunk prefixes.
    return digits.size() < 7 ? QString() : digits.right(9);
}

QString nameKey(const KContacts::Addressee &contact)
{
    QString name = contact.formattedName();
    if (name.trimmed().isEmpty()) {
        name = contact.assembledName();
    }
    QString cleaned;
    for (const QChar c : name.toLower()) {
        cleaned.append(c.isLetterOrNumber() ? c : u' ');
    }
    QStringList words = cleaned.split(u' ', Qt::SkipEmptyParts);
    std::sort(words.begin(), words.end());
    return words.join(u' ');
}

QString addressKey(const KContacts::Address &address)
{
    return QStringList{address.street(), address.locality(), address.postalCode(), address.country()}.join(u'\n').toLower().simplified();
}

int find(QList<int> &parents, int index)
{
    while (parents.at(index) != index) {
        parents[index] = parents.at(parents.at(index));
        index = parents.at(index);
    }
    return index;
}

bool isBlank(const QString &text)
{
    return text.trimmed().isEmpty();
}
}

QList<Group> find(const KContacts::Addressee::List &contacts)
{
    struct Match {
        int first;
        int second;
        Reason reason;
    };
    QList<Match> matches;
    QHash<QString, int> emails;
    QHash<QString, int> phones;
    QHash<QString, int> names;
    const auto note = [&matches](QHash<QString, int> &seen, const QString &key, int index, Reason reason) {
        if (key.isEmpty()) {
            return;
        }
        const auto found = seen.constFind(key);
        if (found == seen.cend()) {
            seen.insert(key, index);
        } else if (found.value() != index) {
            matches.append({found.value(), index, reason});
        }
    };
    for (int i = 0; i < contacts.size(); ++i) {
        const KContacts::Addressee &contact = contacts.at(i);
        const QStringList addresses = contact.emails();
        for (const QString &email : addresses) {
            note(emails, email.trimmed().toLower(), i, SameEmail);
        }
        const KContacts::PhoneNumber::List numbers = contact.phoneNumbers();
        for (const KContacts::PhoneNumber &number : numbers) {
            note(phones, phoneKey(number.number()), i, SamePhone);
        }
        note(names, nameKey(contact), i, SameName);
    }

    QList<int> parents(contacts.size());
    std::iota(parents.begin(), parents.end(), 0);
    for (const Match &match : std::as_const(matches)) {
        const int a = find(parents, match.first);
        const int b = find(parents, match.second);
        if (a != b) {
            parents[std::max(a, b)] = std::min(a, b);
        }
    }
    QHash<int, int> groupOfRoot;
    QList<Group> groups;
    for (int i = 0; i < contacts.size(); ++i) {
        const int root = find(parents, i);
        auto found = groupOfRoot.constFind(root);
        if (found == groupOfRoot.cend()) {
            found = groupOfRoot.insert(root, int(groups.size()));
            groups.append(Group{});
        }
        groups[found.value()].members.append(i);
    }
    for (const Match &match : std::as_const(matches)) {
        groups[groupOfRoot.value(find(parents, match.first))].reasons |= match.reason;
    }
    groups.removeIf([](const Group &group) {
        return group.members.size() < 2;
    });
    return groups;
}

int mostComplete(const KContacts::Addressee::List &contacts, const QList<int> &members)
{
    const auto score = [](const KContacts::Addressee &contact) {
        int count = int(contact.emails().size() + contact.phoneNumbers().size() + contact.addresses().size() + contact.extraUrlList().size()
                        + contact.categories().size());
        for (const QString &field : {contact.formattedName(),
                                     contact.givenName(),
                                     contact.familyName(),
                                     contact.nickName(),
                                     contact.organization(),
                                     contact.title(),
                                     contact.note()}) {
            count += field.trimmed().isEmpty() ? 0 : 1;
        }
        count += contact.birthday().isValid() ? 1 : 0;
        count += contact.photo().isEmpty() ? 0 : 1;
        return count;
    };
    int best = members.isEmpty() ? -1 : members.constFirst();
    for (const int member : members) {
        if (score(contacts.at(member)) > score(contacts.at(best))) {
            best = member;
        }
    }
    return best;
}

KContacts::Addressee merged(const KContacts::Addressee &kept, const KContacts::Addressee::List &others)
{
    KContacts::Addressee result = kept;
    KContacts::Email::List emails = result.emailList();
    QStringList notes;
    if (!kept.note().trimmed().isEmpty()) {
        notes.append(kept.note().trimmed());
    }
    for (const KContacts::Addressee &other : others) {
        const KContacts::Email::List otherEmails = other.emailList();
        for (const KContacts::Email &email : otherEmails) {
            const bool known = std::any_of(emails.cbegin(), emails.cend(), [&email](const KContacts::Email &existing) {
                return existing.mail().compare(email.mail(), Qt::CaseInsensitive) == 0;
            });
            if (!known && !email.mail().trimmed().isEmpty()) {
                emails.append(email);
            }
        }

        const KContacts::PhoneNumber::List numbers = other.phoneNumbers();
        for (const KContacts::PhoneNumber &number : numbers) {
            const QString key = phoneKey(number.number());
            const KContacts::PhoneNumber::List existing = result.phoneNumbers();
            const bool known = std::any_of(existing.cbegin(), existing.cend(), [&](const KContacts::PhoneNumber &candidate) {
                return key.isEmpty() ? candidate.number().simplified() == number.number().simplified() : phoneKey(candidate.number()) == key;
            });
            if (!known) {
                result.insertPhoneNumber(number);
            }
        }

        const KContacts::Address::List addresses = other.addresses();
        for (const KContacts::Address &address : addresses) {
            const KContacts::Address::List existing = result.addresses();
            const bool known = std::any_of(existing.cbegin(), existing.cend(), [&address](const KContacts::Address &candidate) {
                return addressKey(candidate) == addressKey(address);
            });
            if (!known && !address.isEmpty()) {
                result.insertAddress(address);
            }
        }

        const KContacts::ResourceLocatorUrl::List urls = other.extraUrlList();
        for (const KContacts::ResourceLocatorUrl &url : urls) {
            const KContacts::ResourceLocatorUrl::List existing = result.extraUrlList();
            const bool known = std::any_of(existing.cbegin(), existing.cend(), [&url](const KContacts::ResourceLocatorUrl &candidate) {
                return candidate.url() == url.url();
            });
            if (!known) {
                result.insertExtraUrl(url);
            }
        }

        const QStringList categories = other.categories();
        for (const QString &category : categories) {
            if (!result.categories().contains(category, Qt::CaseInsensitive)) {
                result.insertCategory(category);
            }
        }

        // Empty fields take the first value another contact has.
        if (isBlank(result.givenName()) && !isBlank(other.givenName())) {
            result.setGivenName(other.givenName());
        }
        if (isBlank(result.familyName()) && !isBlank(other.familyName())) {
            result.setFamilyName(other.familyName());
        }
        if (isBlank(result.formattedName()) && !isBlank(other.formattedName())) {
            result.setFormattedName(other.formattedName());
        }
        if (isBlank(result.nickName()) && !isBlank(other.nickName())) {
            result.setNickName(other.nickName());
        }
        if (isBlank(result.organization()) && !isBlank(other.organization())) {
            result.setOrganization(other.organization());
        }
        if (isBlank(result.department()) && !isBlank(other.department())) {
            result.setDepartment(other.department());
        }
        if (isBlank(result.title()) && !isBlank(other.title())) {
            result.setTitle(other.title());
        }
        if (isBlank(result.role()) && !isBlank(other.role())) {
            result.setRole(other.role());
        }
        if (!result.birthday().isValid() && other.birthday().isValid()) {
            result.setBirthday(other.birthday(), other.birthdayHasTime());
        }
        if (result.photo().isEmpty() && !other.photo().isEmpty()) {
            result.setPhoto(other.photo());
        }
        if (result.url().url().isEmpty() && !other.url().url().isEmpty()) {
            result.setUrl(other.url());
        }
        const QString otherNote = other.note().trimmed();
        if (!otherNote.isEmpty() && !notes.contains(otherNote)) {
            notes.append(otherNote);
        }
    }
    result.setEmailList(emails);
    result.setNote(notes.join(u"\n\n"_s));
    return result;
}

bool redirect(KContacts::ContactGroup &group, const QList<Reference> &removed, const Reference &kept)
{
    const auto isRemoved = [&removed](const KContacts::ContactGroup::ContactReference &reference) {
        return std::any_of(removed.cbegin(), removed.cend(), [&reference](const Reference &candidate) {
            return (!reference.uid().isEmpty() && reference.uid() == candidate.id) || (!reference.gid().isEmpty() && reference.gid() == candidate.uid);
        });
    };
    const auto isKept = [&kept](const KContacts::ContactGroup::ContactReference &reference) {
        return (!reference.uid().isEmpty() && reference.uid() == kept.id) || (!reference.gid().isEmpty() && reference.gid() == kept.uid);
    };
    bool changed = false;
    bool hasKept = false;
    QList<KContacts::ContactGroup::ContactReference> references;
    for (int i = 0; i < group.contactReferenceCount(); ++i) {
        KContacts::ContactGroup::ContactReference reference = group.contactReference(i);
        if (isRemoved(reference)) {
            changed = true;
            reference.setUid(kept.id);
            reference.setGid(kept.uid);
        }
        if (isKept(reference)) {
            if (hasKept) {
                changed = true;
                continue;
            }
            hasKept = true;
        }
        references.append(reference);
    }
    if (changed) {
        group.removeAllContactReferences();
        for (const KContacts::ContactGroup::ContactReference &reference : std::as_const(references)) {
            group.append(reference);
        }
    }
    return changed;
}
}
