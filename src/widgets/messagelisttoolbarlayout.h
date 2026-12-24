/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QString>

class KConfigGroup;

namespace KMail
{
/**
 * The saved layout of one message-list toolbar: whether it shows, whether it
 * sits above or below the message list, which actions it holds in which order,
 * and how its buttons look.
 *
 * This class has no widgets and does not touch the actions it names. Each item
 * refers to an action by its object name; the toolbar looks the action up when
 * it builds, so a missing name simply shows nothing. Keeping the model free of
 * widgets lets it be tested without a display.
 *
 * Each toolbar is of a kind with its own defaults (#237). Status filters:
 * hidden, above the list, the inherited status toggles in their usual order.
 * Search: shown, above the list, with the search field. Both have 16 px icons,
 * labels off, and are locked against editing.
 */
class MessageListToolBarLayout
{
public:
    /** Which toolbar this is, which decides its defaults. */
    enum class Kind {
        StatusFilters,
        Search,
    };

    enum class Placement {
        Above,
        Below,
    };

    enum class ItemKind {
        Action,
        Separator,
        Spacer,
    };

    struct Item {
        ItemKind kind = ItemKind::Action;
        /** Object name of the action. Empty for separators and spacers. */
        QString actionName;

        friend bool operator==(const Item &, const Item &) = default;
    };

    static constexpr int defaultIconSize = 16;

    explicit MessageListToolBarLayout(Kind kind = Kind::StatusFilters);

    /** The object name of the action that stands for the message list's search field. */
    [[nodiscard]] static QString searchFieldActionName();

    [[nodiscard]] Kind kind() const;

    /**
     * Returns the object names of the status filters the Status filters
     * toolbar shows by default (#237), Unread through Ham, in messagelib's
     * order. Lock search and the saved filters are in neither default toolbar.
     */
    [[nodiscard]] static QList<QString> defaultActionNames();
    /** Returns the object names a toolbar of @p kind shows by default. */
    [[nodiscard]] static QList<QString> defaultActionNames(Kind kind);

    /** Returns the icon sizes the editor offers, in ascending order. */
    [[nodiscard]] static QList<int> iconSizes();

    [[nodiscard]] bool visible() const;
    void setVisible(bool visible);

    [[nodiscard]] Placement placement() const;
    void setPlacement(Placement placement);

    [[nodiscard]] const QList<Item> &items() const;

    /**
     * Inserts @p item before @p index. The index is clamped to the list, so
     * any value adds the item somewhere.
     *
     * An action item needs a non-empty name that no other action item uses;
     * otherwise nothing changes and false is returned. A separator or spacer
     * never has a name, so any name it was given is dropped.
     */
    bool insertItem(int index, Item item);

    /** Removes the item at @p index. Returns false when the index is invalid. */
    bool removeItem(int index);

    /** Moves the item at @p from so it ends up at @p to. Returns false when either index is invalid. */
    bool moveItem(int from, int to);

    [[nodiscard]] int iconSize() const;

    /** Sets the icon size. Returns false, and keeps the old size, unless @p size is in iconSizes(). */
    bool setIconSize(int size);

    [[nodiscard]] bool showLabels() const;
    void setShowLabels(bool showLabels);

    [[nodiscard]] bool locked() const;
    void setLocked(bool locked);

    /**
     * Resets every setting of this toolbar to its kind's default. It does not
     * change the search field or the status toggles themselves.
     */
    void restoreDefault();

    /**
     * Reads the layout from @p group. A missing key keeps its default. An
     * unknown placement or icon size falls back to its default. An unknown item
     * token, an empty action name, or a repeated action is skipped. A present
     * but empty Items key means the user removed every item.
     */
    void load(const KConfigGroup &group);

    /** Writes every setting of this toolbar to @p group. */
    void save(KConfigGroup &group) const;

    /**
     * Folds messagelib's Show Quick Search Bar into Show Search Toolbar, the one
     * setting for the search field. Runs once per @p searchGroup, the Search
     * toolbar's group: when @p quickSearchShown is false, the Search toolbar is
     * saved as hidden, so a hidden search field stays hidden. Only the Visible
     * key is written, so the other settings keep their defaults. Returns whether
     * it ran.
     */
    static bool mergeQuickSearchSetting(KConfigGroup &searchGroup, bool quickSearchShown);

private:
    [[nodiscard]] bool hasAction(const QString &actionName) const;

    Kind m_kind = Kind::StatusFilters;
    bool m_visible = false;
    Placement m_placement = Placement::Above;
    QList<Item> m_items;
    int m_iconSize = defaultIconSize;
    bool m_showLabels = false;
    bool m_locked = true;
};
} // namespace KMail
