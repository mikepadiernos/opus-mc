/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "messagelistview.h"

#include <QPointer>

namespace MessageList
{
class Pane;
}

namespace KMail
{
/**
 * The Classic message list: the inherited messagelib list behind the
 * MessageListView interface (#401).
 *
 * Every call goes to the wrapped MessageList::Pane, and the pane's signals
 * are passed on, so the list behaves exactly as before. Features only the
 * Classic list has, such as tabs, themes, and aggregations, are reached
 * through pane(). When the pane is gone, every call does nothing and returns
 * an empty result.
 */
class ClassicMessageList final : public MessageListView
{
    Q_OBJECT
public:
    explicit ClassicMessageList(MessageList::Pane *pane, QObject *parent = nullptr);
    ~ClassicMessageList() override;

    [[nodiscard]] MessageList::Pane *pane() const;

    [[nodiscard]] QWidget *widget() const override;

    [[nodiscard]] Akonadi::Collection currentFolder() const override;
    void setCurrentFolder(const Akonadi::Collection &folder, const QModelIndex &folderIndex, PreSelection preSelection) override;
    void resetModelStorage() override;
    void reloadGlobalConfiguration() override;
    void saveCurrentSelection() override;

    [[nodiscard]] Akonadi::Item currentItem() const override;
    [[nodiscard]] std::shared_ptr<KMime::Message> currentMessage() const override;
    [[nodiscard]] Akonadi::Item::List selectedItems(bool includeCollapsedChildren = true) const override;
    [[nodiscard]] QList<Akonadi::Item::Id> selectedItemIds(bool includeCollapsedChildren = true) const override;
    [[nodiscard]] Akonadi::Item::List currentThreadItems() const override;
    [[nodiscard]] std::optional<SelectionStats> selectionStats(bool includeCollapsedChildren = true) const override;
    [[nodiscard]] QItemSelectionModel *itemSelectionModel() const override;
    void selectAll() override;
    void invertSelection() override;
    void selectSimilar() override;
    bool selectItems(const QList<Akonadi::Item::Id> &ids, Akonadi::Item::Id current, bool requireAll) override;
    [[nodiscard]] bool isThreaded() const override;

    [[nodiscard]] MessageSet selectionAsMessageSet(bool includeCollapsedChildren = true) const override;
    [[nodiscard]] MessageSet currentThreadAsMessageSet() const override;
    [[nodiscard]] Akonadi::Item::List itemsOf(MessageSet set) const override;
    void markAboutToBeRemoved(MessageSet set, bool mark) override;
    void deleteMessageSet(MessageSet set) override;

    bool selectNext(Messages messages, ExistingSelection existing, bool centerItem, bool loop) override;
    bool selectPrevious(Messages messages, ExistingSelection existing, bool centerItem, bool loop) override;
    bool focusNext(Messages messages, bool centerItem, bool loop) override;
    bool focusPrevious(Messages messages, bool centerItem, bool loop) override;
    void selectFocused(bool centerItem) override;
    bool selectFirst(Messages messages, bool centerItem) override;
    bool selectLast(Messages messages, bool centerItem) override;
    void focusView() override;

    void setCurrentThreadExpanded(bool expand) override;
    void setAllThreadsExpanded(bool expand) override;
    void selectCurrentThread() override;
    void selectAdjacentThread(bool forward) override;

    void focusSearch(const QString &selectedText = QString()) override;
    [[nodiscard]] bool searchHasFocus() const override;
    [[nodiscard]] QList<SearchTerm> searchTerms() const override;
    void setSearchPlaceholder(const QString &text) override;
    [[nodiscard]] QWidget *searchRow() const override;
    [[nodiscard]] QList<QWidget *> searchRows() const override;

    void reloadStatusFilters() override;
    void reloadTags() override;

private:
    /** Whether the shown tab's current row is selected. */
    [[nodiscard]] bool currentIsSelected() const;

    QPointer<MessageList::Pane> mPane;
};
}
