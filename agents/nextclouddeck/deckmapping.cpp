/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "deckmapping.h"

#include <KCalendarCore/ICalFormat>
#include <KLocalizedString>

#include <QTimeZone>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::NextcloudDeck
{
namespace
{
/** Deck allows titles of up to 255 characters. */
constexpr int maxTitleLength = 255;

QDateTime fromSeconds(qint64 seconds)
{
    return seconds > 0 ? QDateTime::fromSecsSinceEpoch(seconds, QTimeZone::UTC) : QDateTime();
}
} // namespace

bool isDoneStack(const QString &title)
{
    const QString trimmed = title.trimmed();
    // Deck names its default stacks in the user's language.
    return trimmed.compare("Done"_L1, Qt::CaseInsensitive) == 0
        || trimmed.compare(i18nc("@item the Nextcloud Deck stack of finished cards", "Done"), Qt::CaseInsensitive) == 0;
}

QString cardUid(const QString &host, qint64 cardId)
{
    return u"nextcloud-deck-card-%1@%2"_s.arg(cardId).arg(host.isEmpty() ? u"localhost"_s : host);
}

QString CardRevision::toString() const
{
    return u"%1:%2:%3:%4"_s.arg(boardId).arg(stackId).arg(lastModified).arg(etag);
}

CardRevision CardRevision::fromString(const QString &revision)
{
    return {revision.section(u':', 0, 0).toLongLong(),
            revision.section(u':', 1, 1).toLongLong(),
            revision.section(u':', 2, 2).toLongLong(),
            revision.section(u':', 3)};
}

CardRevision CardRevision::of(qint64 boardId, const Card &card)
{
    return {boardId, card.stackId, card.lastModified, card.etag};
}

KCalendarCore::Todo::Ptr todoFromCard(const Card &card, const Stack &stack, const QString &uid)
{
    KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
    todo->setUid(uid);
    applyCard(todo, card, stack);
    return todo;
}

void applyCard(const KCalendarCore::Todo::Ptr &todo, const Card &card, const Stack &stack)
{
    todo->setSummary(card.title);
    todo->setDescription(card.description);
    todo->setDtDue(card.due);
    if (card.due.isValid()) {
        todo->setAllDay(false);
    }
    QDateTime completed;
    if (card.hasDone) {
        completed = card.done;
    } else if (isDoneStack(stack.title)) {
        const QDateTime changed = fromSeconds(card.lastModified);
        completed = changed.isValid() ? changed : card.created;
    }
    if (completed.isValid()) {
        todo->setCompleted(completed);
    } else if (todo->isCompleted()) {
        todo->setCompleted(false);
    }
    QStringList categories;
    for (const Label &label : card.labels) {
        categories.append(label.title);
    }
    todo->setCategories(categories);
    todo->setCustomProperty(propertyApp, stackIdKey, QString::number(stack.id));
    todo->setCustomProperty(propertyApp, stackTitleKey, stack.title);
    if (card.created.isValid()) {
        todo->setCreated(card.created);
    }
    if (const QDateTime changed = fromSeconds(card.lastModified); changed.isValid()) {
        todo->setLastModified(changed);
    }
}

Card cardFromTodo(const KCalendarCore::Todo::Ptr &todo, const Card &base)
{
    Card card = base;
    QString title = todo->summary().simplified();
    if (title.isEmpty()) {
        const QStringList lines = todo->description().split(u'\n', Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            if (!line.trimmed().isEmpty()) {
                title = line.simplified();
                break;
            }
        }
    }
    if (title.isEmpty()) {
        title = i18nc("@item a task without a title", "Untitled task");
    }
    card.title = title.left(maxTitleLength);
    card.description = todo->description();
    card.due = todo->hasDueDate() ? todo->dtDue().toUTC() : QDateTime();
    if (todo->isCompleted()) {
        card.done = todo->completed().isValid() ? todo->completed().toUTC() : QDateTime::currentDateTimeUtc();
    } else {
        card.done = {};
    }
    return card;
}

qint64 stackIdOf(const KCalendarCore::Todo::Ptr &todo)
{
    return todo->customProperty(propertyApp, stackIdKey).toLongLong();
}

qint64 targetStack(bool completed, const QList<Stack> &stacks, qint64 preferred, bool hasDone)
{
    if (stacks.isEmpty()) {
        return 0;
    }
    auto target = std::find_if(stacks.cbegin(), stacks.cend(), [preferred](const Stack &stack) {
        return stack.id == preferred;
    });
    if (target == stacks.cend()) {
        target = stacks.cbegin();
    }
    if (hasDone) {
        return target->id;
    }
    // Without a done field, the stack says whether the card is finished.
    if (completed == isDoneStack(target->title)) {
        return target->id;
    }
    const auto other = std::find_if(stacks.cbegin(), stacks.cend(), [completed](const Stack &stack) {
        return isDoneStack(stack.title) == completed;
    });
    return other != stacks.cend() ? other->id : target->id;
}

KCalendarCore::Todo::Ptr todoFromICal(const QByteArray &data)
{
    KCalendarCore::ICalFormat format;
    KCalendarCore::Incidence::Ptr incidence = format.readIncidence(data);
    if (!incidence) {
        incidence = format.fromString(QString::fromUtf8(data));
    }
    return incidence.dynamicCast<KCalendarCore::Todo>();
}

QByteArray toICal(const KCalendarCore::Todo::Ptr &todo)
{
    KCalendarCore::ICalFormat format;
    // A whole VCALENDAR, as Akonadi's calendar serializer reads and writes it.
    return format.toICalString(todo).toUtf8();
}
} // namespace OpusMC::NextcloudDeck
