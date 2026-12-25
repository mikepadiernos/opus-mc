/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messagelisttoolbarlayout.h"

#include <KConfigGroup>
#include <QStringList>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
const QString visibleKey = u"Visible"_s;
const QString quickSearchMergedKey = u"QuickSearchMerged"_s;
const QString placementKey = u"Placement"_s;
const QString itemsKey = u"Items"_s;
const QString iconSizeKey = u"IconSize"_s;
const QString showLabelsKey = u"ShowLabels"_s;
const QString lockedKey = u"Locked"_s;

const QString actionPrefix = u"action:"_s;
const QString separatorToken = u"separator"_s;
const QString spacerToken = u"spacer"_s;
const QString aboveValue = u"Above"_s;
const QString belowValue = u"Below"_s;

QString tokenFor(const MessageListToolBarLayout::Item &item)
{
    switch (item.kind) {
    case MessageListToolBarLayout::ItemKind::Action:
        return actionPrefix + item.actionName;
    case MessageListToolBarLayout::ItemKind::Separator:
        return separatorToken;
    case MessageListToolBarLayout::ItemKind::Spacer:
        return spacerToken;
    }
    return {};
}
} // namespace

MessageListToolBarLayout::MessageListToolBarLayout(Kind kind)
    : m_kind(kind)
    // The search field is shown as it always was; the status filters toolbar is opt-in.
    , m_visible(kind == Kind::Search)
{
    for (const QString &name : defaultActionNames(kind)) {
        m_items.append({ItemKind::Action, name});
    }
}

QString MessageListToolBarLayout::searchFieldActionName()
{
    return u"messagelist_search_field"_s;
}

MessageListToolBarLayout::Kind MessageListToolBarLayout::kind() const
{
    return m_kind;
}

QList<QString> MessageListToolBarLayout::defaultActionNames(Kind kind)
{
    return kind == Kind::Search ? QList<QString>{searchFieldActionName()} : defaultActionNames();
}

QList<QString> MessageListToolBarLayout::defaultActionNames()
{
    return {
        u"messagelist_status_unread"_s,
        u"messagelist_status_replied"_s,
        u"messagelist_status_forwarded"_s,
        u"messagelist_status_important"_s,
        u"messagelist_status_action_item"_s,
        u"messagelist_status_watched"_s,
        u"messagelist_status_ignored"_s,
        u"messagelist_status_has_attachment"_s,
        u"messagelist_status_has_invitation"_s,
        u"messagelist_status_spam"_s,
        u"messagelist_status_ham"_s,
    };
}

QList<int> MessageListToolBarLayout::iconSizes()
{
    return {16, 22, 32};
}

bool MessageListToolBarLayout::visible() const
{
    return m_visible;
}

void MessageListToolBarLayout::setVisible(bool visible)
{
    m_visible = visible;
}

MessageListToolBarLayout::Placement MessageListToolBarLayout::placement() const
{
    return m_placement;
}

void MessageListToolBarLayout::setPlacement(Placement placement)
{
    m_placement = placement;
}

const QList<MessageListToolBarLayout::Item> &MessageListToolBarLayout::items() const
{
    return m_items;
}

bool MessageListToolBarLayout::insertItem(int index, Item item)
{
    if (item.kind == ItemKind::Action) {
        if (item.actionName.isEmpty() || hasAction(item.actionName)) {
            return false;
        }
    } else {
        item.actionName.clear();
    }
    const int clamped = std::clamp(index, 0, static_cast<int>(m_items.size()));
    m_items.insert(clamped, item);
    return true;
}

bool MessageListToolBarLayout::removeItem(int index)
{
    if (index < 0 || index >= static_cast<int>(m_items.size())) {
        return false;
    }
    m_items.removeAt(index);
    return true;
}

bool MessageListToolBarLayout::moveItem(int from, int to)
{
    const int count = static_cast<int>(m_items.size());
    if (from < 0 || from >= count || to < 0 || to >= count) {
        return false;
    }
    m_items.move(from, to);
    return true;
}

int MessageListToolBarLayout::iconSize() const
{
    return m_iconSize;
}

bool MessageListToolBarLayout::setIconSize(int size)
{
    if (!iconSizes().contains(size)) {
        return false;
    }
    m_iconSize = size;
    return true;
}

bool MessageListToolBarLayout::showLabels() const
{
    return m_showLabels;
}

void MessageListToolBarLayout::setShowLabels(bool showLabels)
{
    m_showLabels = showLabels;
}

bool MessageListToolBarLayout::locked() const
{
    return m_locked;
}

void MessageListToolBarLayout::setLocked(bool locked)
{
    m_locked = locked;
}

void MessageListToolBarLayout::restoreDefault()
{
    *this = MessageListToolBarLayout(m_kind);
}

void MessageListToolBarLayout::load(const KConfigGroup &group)
{
    restoreDefault();

    m_visible = group.readEntry(visibleKey, m_visible);
    m_placement = group.readEntry(placementKey, QString()) == belowValue ? Placement::Below : Placement::Above;
    m_iconSize = group.readEntry(iconSizeKey, defaultIconSize);
    if (!iconSizes().contains(m_iconSize)) {
        m_iconSize = defaultIconSize;
    }
    m_showLabels = group.readEntry(showLabelsKey, false);
    m_locked = group.readEntry(lockedKey, true);

    if (group.hasKey(itemsKey)) {
        m_items.clear();
        const QStringList tokens = group.readEntry(itemsKey, QStringList());
        for (const QString &token : tokens) {
            if (token == separatorToken) {
                m_items.append({ItemKind::Separator, {}});
            } else if (token == spacerToken) {
                m_items.append({ItemKind::Spacer, {}});
            } else if (token.startsWith(actionPrefix)) {
                const QString name = token.mid(actionPrefix.size());
                if (!name.isEmpty() && !hasAction(name)) {
                    m_items.append({ItemKind::Action, name});
                }
            }
        }
    }
}

void MessageListToolBarLayout::save(KConfigGroup &group) const
{
    group.writeEntry(visibleKey, m_visible);
    group.writeEntry(placementKey, m_placement == Placement::Below ? belowValue : aboveValue);

    QStringList tokens;
    tokens.reserve(static_cast<qsizetype>(m_items.size()));
    for (const Item &item : m_items) {
        tokens.append(tokenFor(item));
    }
    group.writeEntry(itemsKey, tokens);

    group.writeEntry(iconSizeKey, m_iconSize);
    group.writeEntry(showLabelsKey, m_showLabels);
    group.writeEntry(lockedKey, m_locked);
}

bool MessageListToolBarLayout::mergeQuickSearchSetting(KConfigGroup &searchGroup, bool quickSearchShown)
{
    if (searchGroup.readEntry(quickSearchMergedKey, false)) {
        return false;
    }
    if (!quickSearchShown) {
        searchGroup.writeEntry(visibleKey, false);
    }
    searchGroup.writeEntry(quickSearchMergedKey, true);
    return true;
}

bool MessageListToolBarLayout::hasAction(const QString &actionName) const
{
    return std::ranges::any_of(m_items, [&actionName](const Item &item) {
        return item.kind == ItemKind::Action && item.actionName == actionName;
    });
}
} // namespace KMail
