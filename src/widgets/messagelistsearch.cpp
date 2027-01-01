/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messagelistsearch.h"

#include <KMime/Message>
#include <KStringHandler>

#include <QStringList>

#include <memory>
#include <optional>

using namespace KMail;

namespace
{
using SearchLineCommand = MessageList::Core::SearchLineCommand;
using SearchLineType = SearchLineCommand::SearchLineType;
using SearchTermKind = MessageListView::SearchTerm::Kind;
using SearchButtons = MessageList::Core::SearchMessageByButtons;

/** The kind of a messagelib search term, or nothing for its parser's states, which are not terms. */
std::optional<SearchTermKind> toSearchTermKind(SearchLineType type)
{
    switch (type) {
    case SearchLineType::Unknown:
    case SearchLineType::HasStateOrAttachment:
        return std::nullopt;
    case SearchLineType::Literal:
        return SearchTermKind::Text;
    case SearchLineType::To:
        return SearchTermKind::To;
    case SearchLineType::Bcc:
        return SearchTermKind::Bcc;
    case SearchLineType::Cc:
        return SearchTermKind::Cc;
    case SearchLineType::From:
        return SearchTermKind::From;
    case SearchLineType::Subject:
        return SearchTermKind::Subject;
    case SearchLineType::Body:
        return SearchTermKind::Body;
    case SearchLineType::Date:
        return SearchTermKind::Date;
    case SearchLineType::Size:
        return SearchTermKind::Size;
    case SearchLineType::HasAttachment:
        return SearchTermKind::HasAttachment;
    case SearchLineType::HasInvitation:
        return SearchTermKind::HasInvitation;
    case SearchLineType::IsImportant:
        return SearchTermKind::IsImportant;
    case SearchLineType::IsRead:
        return SearchTermKind::IsRead;
    case SearchLineType::IsUnRead:
        return SearchTermKind::IsUnread;
    case SearchLineType::IsIgnored:
        return SearchTermKind::IsIgnored;
    case SearchLineType::IsHam:
        return SearchTermKind::IsHam;
    case SearchLineType::IsSpam:
        return SearchTermKind::IsSpam;
    case SearchLineType::IsWatched:
        return SearchTermKind::IsWatched;
    case SearchLineType::IsReplied:
        return SearchTermKind::IsReplied;
    case SearchLineType::IsForwarded:
        return SearchTermKind::IsForwarded;
    case SearchLineType::IsEncrypted:
        return SearchTermKind::IsEncrypted;
    case SearchLineType::IsQueued:
        return SearchTermKind::IsQueued;
    case SearchLineType::IsSent:
        return SearchTermKind::IsSent;
    case SearchLineType::IsDeleted:
        return SearchTermKind::IsDeleted;
    case SearchLineType::IsAction:
        return SearchTermKind::IsToAct;
    case SearchLineType::Category:
        return SearchTermKind::Category;
    case SearchLineType::Larger:
        return SearchTermKind::Larger;
    case SearchLineType::Smaller:
        return SearchTermKind::Smaller;
    case SearchLineType::OlderThan:
        return SearchTermKind::OlderThan;
    case SearchLineType::NewerThan:
        return SearchTermKind::NewerThan;
    }
    return std::nullopt;
}

/** The status an is: or has: term asks for, or nothing for other terms. */
std::optional<Akonadi::MessageStatus> statusOf(SearchTermKind kind)
{
    Akonadi::MessageStatus status;
    switch (kind) {
    case SearchTermKind::HasAttachment:
        return Akonadi::MessageStatus::statusHasAttachment();
    case SearchTermKind::HasInvitation:
        status.setHasInvitation(true);
        return status;
    case SearchTermKind::IsImportant:
        return Akonadi::MessageStatus::statusImportant();
    case SearchTermKind::IsRead:
        status.setRead(true);
        return status;
    case SearchTermKind::IsUnread:
        // Unread is the absence of Read; this status matches it, as in messagelib.
        return Akonadi::MessageStatus::statusUnread();
    case SearchTermKind::IsIgnored:
        return Akonadi::MessageStatus::statusIgnored();
    case SearchTermKind::IsHam:
        return Akonadi::MessageStatus::statusHam();
    case SearchTermKind::IsSpam:
        return Akonadi::MessageStatus::statusSpam();
    case SearchTermKind::IsWatched:
        return Akonadi::MessageStatus::statusWatched();
    case SearchTermKind::IsReplied:
        return Akonadi::MessageStatus::statusReplied();
    case SearchTermKind::IsForwarded:
        return Akonadi::MessageStatus::statusForwarded();
    case SearchTermKind::IsEncrypted:
        status.setEncrypted(true);
        return status;
    case SearchTermKind::IsQueued:
        status.setQueued(true);
        return status;
    case SearchTermKind::IsSent:
        status.setSent(true);
        return status;
    case SearchTermKind::IsDeleted:
        status.setDeleted(true);
        return status;
    case SearchTermKind::IsToAct:
        return Akonadi::MessageStatus::statusToAct();
    case SearchTermKind::Text:
    case SearchTermKind::To:
    case SearchTermKind::Cc:
    case SearchTermKind::Bcc:
    case SearchTermKind::From:
    case SearchTermKind::Subject:
    case SearchTermKind::Body:
    case SearchTermKind::Date:
    case SearchTermKind::Size:
    case SearchTermKind::Larger:
    case SearchTermKind::Smaller:
    case SearchTermKind::OlderThan:
    case SearchTermKind::NewerThan:
    case SearchTermKind::Category:
        break;
    }
    return std::nullopt;
}

/** @p text folded for comparing: without accents, as messagelib compares. */
QString folded(const QString &text)
{
    QString result = text.normalized(QString::NormalizationForm_D);
    result.removeIf([](QChar ch) {
        return ch.category() == QChar::Mark_NonSpacing;
    });
    return result;
}

bool contains(const QString &text, const QString &part)
{
    return folded(text).contains(folded(part), Qt::CaseInsensitive);
}

/** The words of a plain search, as messagelib keeps them: three characters or more. */
QStringList wordsOf(const QString &text)
{
    QStringList words = text.split(u' ', Qt::SkipEmptyParts);
    words.removeIf([](const QString &word) {
        return word.size() < 3;
    });
    return words;
}

/** The headers a search looks in, read once per message. */
struct Headers {
    explicit Headers(const Akonadi::Item &item)
    {
        if (!item.hasPayload<std::shared_ptr<KMime::Message>>()) {
            return;
        }
        const std::shared_ptr<KMime::Message> message = item.payload<std::shared_ptr<KMime::Message>>();
        if (!message) {
            return;
        }
        if (const auto header = message->subject(KMime::CreatePolicy::DontCreate)) {
            subject = header->asUnicodeString();
        }
        if (const auto header = message->from(KMime::CreatePolicy::DontCreate)) {
            from = header->asUnicodeString();
        }
        if (const auto header = message->to(KMime::CreatePolicy::DontCreate)) {
            to = header->asUnicodeString();
        }
        if (const auto header = message->cc(KMime::CreatePolicy::DontCreate)) {
            cc = header->asUnicodeString();
        }
        if (const auto header = message->bcc(KMime::CreatePolicy::DontCreate)) {
            bcc = header->asUnicodeString();
        }
    }

    QString subject;
    QString from;
    QString to;
    QString cc;
    QString bcc;
};
}

QList<MessageListView::SearchTerm> KMail::searchTermsFromCommands(const QList<SearchLineCommand::SearchLineInfo> &commands)
{
    QList<MessageListView::SearchTerm> terms;
    for (const SearchLineCommand::SearchLineInfo &command : commands) {
        if (const std::optional<SearchTermKind> kind = toSearchTermKind(command.type)) {
            terms.append(MessageListView::SearchTerm{*kind, command.argument});
        }
    }
    return terms;
}

QList<MessageListView::SearchTerm> KMail::searchTermsFromText(const QString &text, SearchOptions options)
{
    // As messagelib's QuickSearchLine: shorter texts clear the search.
    const int minimumLength = text.startsWith(u'"') && text.endsWith(u'"') ? 5 : 3;
    if (text.trimmed().isEmpty() || KStringHandler::logicalLength(text) < minimumLength) {
        return {};
    }
    SearchLineCommand command;
    command.parseSearchLineCommand(text);
    QList<SearchLineCommand::SearchLineInfo> commands = command.searchLineInfo();
    // As messagelib's Widget: a lone plain text goes where the "Search in" buttons say.
    if (command.hasOnlyOneLiteralCommand() && !(options & SearchButtons::SearchEveryWhere)) {
        SearchLineCommand::SearchLineInfo info = commands.constFirst();
        if (options & SearchButtons::SearchAgainstSubject) {
            info.type = SearchLineType::Subject;
        } else if (options & SearchButtons::SearchAgainstBody) {
            info.type = SearchLineType::Body;
        } else if (options & SearchButtons::SearchAgainstFrom) {
            info.type = SearchLineType::From;
        } else if (options & SearchButtons::SearchAgainstBcc) {
            info.type = SearchLineType::Bcc;
        } else if (options & SearchButtons::SearchAgainstCc) {
            info.type = SearchLineType::Cc;
        } else if (options & SearchButtons::SearchAgainstTo) {
            info.type = SearchLineType::To;
        }
        commands = {info};
    }
    return searchTermsFromCommands(commands);
}

MessageSearchFilter::MessageSearchFilter(const QList<MessageListView::SearchTerm> &terms, const QList<Akonadi::MessageStatus> &statuses)
    : mTerms(terms)
    , mStatuses(statuses)
{
}

bool MessageSearchFilter::isEmpty() const
{
    return mTerms.isEmpty() && mStatuses.isEmpty();
}

QList<MessageListView::SearchTerm> MessageSearchFilter::terms() const
{
    return mTerms;
}

QList<Akonadi::MessageStatus> MessageSearchFilter::statuses() const
{
    return mStatuses;
}

bool MessageSearchFilter::matches(const Akonadi::Item &item) const
{
    if (isEmpty()) {
        return true;
    }
    Akonadi::MessageStatus status;
    status.setStatusFromFlags(item.flags());
    for (const Akonadi::MessageStatus &wanted : mStatuses) {
        if (!(wanted & status)) {
            return false;
        }
    }
    std::optional<Headers> headers;
    const auto read = [&headers, &item]() -> const Headers & {
        if (!headers) {
            headers.emplace(item);
        }
        return *headers;
    };
    for (const MessageListView::SearchTerm &term : mTerms) {
        if (const std::optional<Akonadi::MessageStatus> wanted = statusOf(term.kind)) {
            if (!(*wanted & status)) {
                return false;
            }
            continue;
        }
        switch (term.kind) {
        case SearchTermKind::Text: {
            const QStringList words = wordsOf(term.argument);
            if (words.isEmpty()) {
                break;
            }
            const Headers &fields = read();
            const auto hasAll = [&words](const QString &field) {
                for (const QString &word : words) {
                    if (!contains(field, word)) {
                        return false;
                    }
                }
                return true;
            };
            if (!hasAll(fields.subject) && !hasAll(fields.from) && !hasAll(fields.to)) {
                return false;
            }
            break;
        }
        case SearchTermKind::Subject:
            if (!contains(read().subject, term.argument)) {
                return false;
            }
            break;
        case SearchTermKind::From:
            if (!contains(read().from, term.argument)) {
                return false;
            }
            break;
        case SearchTermKind::To:
            if (!contains(read().to, term.argument)) {
                return false;
            }
            break;
        case SearchTermKind::Cc:
            if (!contains(read().cc, term.argument)) {
                return false;
            }
            break;
        case SearchTermKind::Bcc:
            if (!contains(read().bcc, term.argument)) {
                return false;
            }
            break;
        default:
            // body:, category:, and the size and date terms do not narrow the list.
            break;
        }
    }
    return true;
}
