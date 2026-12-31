/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "quicksearchtofullsearch.h"

#include <Akonadi/MessageStatus>
#include <KLocalizedString>
#include <MailCommon/SearchRuleStatus>

#include <QDateTime>
#include <QRegularExpression>

#include <limits>
#include <optional>

using namespace Qt::Literals::StringLiterals;
using MailCommon::SearchRule;
using Kind = KMail::MessageListView::SearchTerm::Kind;

namespace
{
/** Bytes for a size such as 500, 20K, 2M, or 1GB, in steps of 1024; nothing if it is not one or is past 2G. */
std::optional<int> sizeInBytes(const QString &text)
{
    static const QRegularExpression pattern(u"^\\s*(\\d+)\\s*([kmg]?)i?b?\\s*$"_s, QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = pattern.match(text);
    if (!match.hasMatch()) {
        return std::nullopt;
    }
    bool ok = false;
    qint64 bytes = match.captured(1).toLongLong(&ok);
    if (!ok) {
        return std::nullopt;
    }
    const QString unit = match.captured(2).toLower();
    const int steps = unit == "k"_L1 ? 1 : unit == "m"_L1 ? 2 : unit == "g"_L1 ? 3 : 0;
    for (int i = 0; i < steps; ++i) {
        bytes *= 1024;
        if (bytes > std::numeric_limits<int>::max()) {
            return std::nullopt;
        }
    }
    // The full search reads the size as an int.
    if (bytes > std::numeric_limits<int>::max()) {
        return std::nullopt;
    }
    return static_cast<int>(bytes);
}

/** The day @p text before @p today, for a period such as 3, 3d, 2w, 6m, or 1y; nothing if it is not one. */
std::optional<QDate> periodStart(const QString &text, QDate today)
{
    static const QRegularExpression pattern(u"^\\s*(\\d+)\\s*([dwmy]?)\\s*$"_s, QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = pattern.match(text);
    if (!match.hasMatch()) {
        return std::nullopt;
    }
    bool ok = false;
    const int count = match.captured(1).toInt(&ok);
    if (!ok) {
        return std::nullopt;
    }
    const QString unit = match.captured(2).toLower();
    QDate start;
    if (unit == "w"_L1) {
        start = today.addDays(-7LL * count);
    } else if (unit == "m"_L1) {
        start = today.addMonths(-count);
    } else if (unit == "y"_L1) {
        start = today.addYears(-count);
    } else {
        start = today.addDays(-qint64(count));
    }
    return start.isValid() ? std::optional<QDate>(start) : std::nullopt;
}

/** The date in @p text, as an ISO date or in the form messagelib checks dates with; nothing if it is not one. */
std::optional<QDate> dateOf(const QString &text)
{
    QDate date = QDate::fromString(text.trimmed(), Qt::ISODate);
    if (!date.isValid()) {
        date = QDateTime::fromString(text.trimmed()).date();
    }
    return date.isValid() ? std::optional<QDate>(date) : std::nullopt;
}

/** @p term as the search field shows it, for the terms that can be left out. */
QString typed(const KMail::MessageListView::SearchTerm &term)
{
    QString keyword;
    switch (term.kind) {
    case Kind::Date:
        keyword = u"date"_s;
        break;
    case Kind::Size:
        keyword = u"size"_s;
        break;
    case Kind::Larger:
        keyword = u"larger"_s;
        break;
    case Kind::Smaller:
        keyword = u"smaller"_s;
        break;
    case Kind::OlderThan:
        keyword = u"older_than"_s;
        break;
    case Kind::NewerThan:
        keyword = u"newer_than"_s;
        break;
    case Kind::Category:
        keyword = u"category"_s;
        break;
    case Kind::IsEncrypted:
        return u"is:encrypted"_s;
    default:
        return term.argument;
    }
    return keyword + u':' + term.argument;
}

QString leftOut(const KMail::MessageListView::SearchTerm &term, const QString &why)
{
    return i18nc("@info a search term left out of the full search: %1 the term as typed, %2 why", "%1 (%2)", typed(term), why);
}

SearchRule::Ptr statusRule(void (Akonadi::MessageStatus::*set)(bool))
{
    Akonadi::MessageStatus status;
    (status.*set)(true);
    return SearchRule::Ptr(new MailCommon::SearchRuleStatus(status));
}
}

KMail::FullSearchFromQuickSearch KMail::fullSearchFromQuickSearch(const QList<MessageListView::SearchTerm> &terms, QDate today)
{
    FullSearchFromQuickSearch result;
    MailCommon::SearchPattern &pattern = result.pattern;
    const auto contains = [&pattern](const QByteArray &field, const QString &argument) {
        pattern.append(SearchRule::createInstance(field, SearchRule::FuncContains, argument));
    };
    for (const MessageListView::SearchTerm &term : terms) {
        switch (term.kind) {
        case Kind::Text:
            contains("<message>"_ba, term.argument);
            break;
        case Kind::To:
            contains("to"_ba, term.argument);
            break;
        case Kind::Bcc:
            contains("bcc"_ba, term.argument);
            break;
        case Kind::Cc:
            contains("cc"_ba, term.argument);
            break;
        case Kind::From:
            contains("from"_ba, term.argument);
            break;
        case Kind::Subject:
            contains("subject"_ba, term.argument);
            break;
        case Kind::Body:
            contains("<body>"_ba, term.argument);
            break;
        case Kind::Date:
            if (const std::optional<QDate> date = dateOf(term.argument)) {
                pattern.append(SearchRule::createInstance("<date>"_ba, SearchRule::FuncEquals, date->toString(Qt::ISODate)));
            } else {
                result.leftOut.append(leftOut(term, i18nc("@info why a search term was left out", "not a date such as 2026-12-30")));
            }
            break;
        case Kind::Size:
        case Kind::Larger:
        case Kind::Smaller:
            if (const std::optional<int> bytes = sizeInBytes(term.argument)) {
                const SearchRule::Function function = term.kind == Kind::Larger ? SearchRule::FuncIsGreater
                    : term.kind == Kind::Smaller                                ? SearchRule::FuncIsLess
                                                                                : SearchRule::FuncEquals;
                pattern.append(SearchRule::createInstance("<size>"_ba, function, QString::number(*bytes)));
            } else {
                result.leftOut.append(leftOut(term, i18nc("@info why a search term was left out", "not a size such as 500K or 20M, up to 2G")));
            }
            break;
        case Kind::OlderThan:
        case Kind::NewerThan:
            // A date rather than an age in days: the full search turns ages into dates counting forward from today.
            if (const std::optional<QDate> start = periodStart(term.argument, today)) {
                const SearchRule::Function function = term.kind == Kind::OlderThan ? SearchRule::FuncIsLess : SearchRule::FuncIsGreaterOrEqual;
                pattern.append(SearchRule::createInstance("<date>"_ba, function, start->toString(Qt::ISODate)));
            } else {
                result.leftOut.append(leftOut(term, i18nc("@info why a search term was left out", "not a period such as 3d, 2w, 6m, or 1y")));
            }
            break;
        case Kind::Category:
            result.leftOut.append(leftOut(term, i18nc("@info why a search term was left out", "the full search cannot search tags")));
            break;
        case Kind::HasAttachment:
            pattern.append(SearchRule::createInstance("<attachment>"_ba, SearchRule::FuncHasAttachment, term.argument));
            break;
        case Kind::HasInvitation:
            pattern.append(SearchRule::createInstance("<invitation>"_ba, SearchRule::FuncHasInvitation, term.argument));
            break;
        case Kind::IsImportant:
            pattern.append(statusRule(&Akonadi::MessageStatus::setImportant));
            break;
        case Kind::IsRead:
            pattern.append(statusRule(&Akonadi::MessageStatus::setRead));
            break;
        case Kind::IsUnread:
            // Unread is its own status: a status with Read cleared has no name, so its condition would be empty.
            pattern.append(SearchRule::Ptr(new MailCommon::SearchRuleStatus(Akonadi::MessageStatus::statusUnread())));
            break;
        case Kind::IsIgnored:
            pattern.append(statusRule(&Akonadi::MessageStatus::setIgnored));
            break;
        case Kind::IsHam:
            pattern.append(statusRule(&Akonadi::MessageStatus::setHam));
            break;
        case Kind::IsSpam:
            pattern.append(statusRule(&Akonadi::MessageStatus::setSpam));
            break;
        case Kind::IsWatched:
            pattern.append(statusRule(&Akonadi::MessageStatus::setWatched));
            break;
        case Kind::IsReplied:
            pattern.append(statusRule(&Akonadi::MessageStatus::setReplied));
            break;
        case Kind::IsForwarded:
            pattern.append(statusRule(&Akonadi::MessageStatus::setForwarded));
            break;
        case Kind::IsEncrypted:
            // The full search has no status name for it, and its Encryption condition adds nothing to the query.
            result.leftOut.append(leftOut(term, i18nc("@info why a search term was left out", "the full search cannot find encrypted messages")));
            break;
        case Kind::IsQueued:
            pattern.append(statusRule(&Akonadi::MessageStatus::setQueued));
            break;
        case Kind::IsSent:
            pattern.append(statusRule(&Akonadi::MessageStatus::setSent));
            break;
        case Kind::IsDeleted:
            pattern.append(statusRule(&Akonadi::MessageStatus::setDeleted));
            break;
        case Kind::IsToAct:
            pattern.append(statusRule(&Akonadi::MessageStatus::setToAct));
            break;
        }
    }
    return result;
}

QString KMail::leftOutTermsNotice(const QStringList &leftOut)
{
    if (leftOut.isEmpty()) {
        return {};
    }
    QStringList escaped;
    escaped.reserve(leftOut.size());
    for (const QString &term : leftOut) {
        escaped.append(term.toHtmlEscaped());
    }
    const QString items = escaped.join(u"</li><li>"_s);
    if (leftOut.size() == 1) {
        return i18nc("@info", "This search term was left out of the full search:<ul><li>%1</li></ul>", items);
    }
    return i18nc("@info", "These search terms were left out of the full search:<ul><li>%1</li></ul>", items);
}
