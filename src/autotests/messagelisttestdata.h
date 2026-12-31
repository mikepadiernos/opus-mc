/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/Item>
#include <Akonadi/MessageFlags>
#include <KMime/Message>

#include <QDateTime>
#include <QStandardItemModel>

#include <memory>

/**
 * Real messages in an in-memory stand-in for Akonadi's entity tree model, for
 * the message list tests (#401): folders at the top, their messages below,
 * answering the roles Akonadi's model does.
 */
namespace MessageListTestData
{
/** Akonadi's entity tree model also answers the column count, which messagelib's storage asks for. */
class EntityModel : public QStandardItemModel
{
public:
    using QStandardItemModel::QStandardItemModel;

    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override
    {
        if (role >= Akonadi::EntityTreeModel::ColumnCountRole
            && role % Akonadi::EntityTreeModel::TerminalUserRole == Akonadi::EntityTreeModel::ColumnCountRole) {
            return 1;
        }
        return QStandardItemModel::data(index, role);
    }
};

inline Akonadi::Collection folder(Akonadi::Collection::Id id)
{
    Akonadi::Collection collection(id);
    collection.setName(QStringLiteral("Folder %1").arg(id));
    collection.setContentMimeTypes({QStringLiteral("message/rfc822")});
    collection.setRights(Akonadi::Collection::AllRights);
    return collection;
}

inline QStandardItem *appendFolder(QStandardItemModel *model, const Akonadi::Collection &collection)
{
    auto row = new QStandardItem(collection.name());
    row->setData(QVariant::fromValue(collection), Akonadi::EntityTreeModel::CollectionRole);
    row->setData(collection.id(), Akonadi::EntityTreeModel::CollectionIdRole);
    row->setData(Akonadi::Collection::mimeType(), Akonadi::EntityTreeModel::MimeTypeRole);
    model->invisibleRootItem()->appendRow(row);
    return row;
}

/** A message as the tests describe it. */
struct Message {
    Akonadi::Item::Id id = -1;
    QString from;
    QString subject;
    QDateTime date;
    /** The Message-ID, without angle brackets. */
    QByteArray messageId;
    /** The Message-ID this one answers, or empty. */
    QByteArray inReplyTo;
    bool read = false;
    bool important = false;
};

inline Akonadi::Item item(const Message &message, Akonadi::Collection::Id folderId)
{
    QByteArray raw = "From: " + message.from.toUtf8() + " <" + message.from.toLower().toUtf8() + "@example.org>\n" + "To: Me <me@example.org>\n" + "Subject: "
        + message.subject.toUtf8() + "\n" + "Date: " + message.date.toString(Qt::RFC2822Date).toLatin1() + "\n" + "Message-ID: <" + message.messageId + ">\n";
    if (!message.inReplyTo.isEmpty()) {
        raw += "In-Reply-To: <" + message.inReplyTo + ">\n" + "References: <" + message.inReplyTo + ">\n";
    }
    raw += "\nHello.\n";

    auto mail = std::make_shared<KMime::Message>();
    mail->setContent(raw);
    mail->parse();

    Akonadi::Item result(message.id);
    result.setMimeType(QStringLiteral("message/rfc822"));
    result.setPayload<std::shared_ptr<KMime::Message>>(mail);
    result.setParentCollection(Akonadi::Collection(folderId));
    if (message.read) {
        result.setFlag(Akonadi::MessageFlags::Seen);
    }
    if (message.important) {
        result.setFlag(Akonadi::MessageFlags::Flagged);
    }
    return result;
}

inline QStandardItem *appendItem(QStandardItem *parent, const Akonadi::Item &item)
{
    auto row = new QStandardItem;
    row->setData(QVariant::fromValue(item), Akonadi::EntityTreeModel::ItemRole);
    row->setData(item.id(), Akonadi::EntityTreeModel::ItemIdRole);
    row->setData(QStringLiteral("message/rfc822"), Akonadi::EntityTreeModel::MimeTypeRole);
    parent->appendRow(row);
    return row;
}

/**
 * The folder the full list tests show, relative to today:
 * - 1, Anna, "Plans", 40 days ago, read;
 * - 2, Ben, "Re: Plans", yesterday at noon, unread, answering 1;
 * - 3, Cleo, "Lunch", today just after midnight, unread;
 * - 4, Dan, "Report", 10 days ago, read and flagged.
 * Threaded and newest first: 3, the thread of 1 showing 2, then 4.
 */
inline QList<Message> standardMessages()
{
    const QDate today = QDate::currentDate();
    const auto at = [](const QDate &date, int hour, int minute) {
        return QDateTime(date, QTime(hour, minute));
    };
    return {
        {1, QStringLiteral("Anna"), QStringLiteral("Plans"), at(today.addDays(-40), 9, 0), "plans@example.org", {}, true, false},
        {2, QStringLiteral("Ben"), QStringLiteral("Re: Plans"), at(today.addDays(-1), 12, 0), "re-plans@example.org", "plans@example.org", false, false},
        {3, QStringLiteral("Cleo"), QStringLiteral("Lunch"), at(today, 0, 1), "lunch@example.org", {}, false, false},
        {4, QStringLiteral("Dan"), QStringLiteral("Report"), at(today.addDays(-10), 15, 30), "report@example.org", {}, true, true},
    };
}
}
