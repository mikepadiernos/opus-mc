/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentType>
#include <Akonadi/Collection>
#include <Akonadi/Item>

#include <QHash>
#include <QWidget>

#include <memory>

#include <functional>

class KActionCollection;
class KDescendantsProxyModel;
class KMessageWidget;
class QItemSelection;
class QListView;
class QListWidget;
class QModelIndex;
class QToolButton;
class QTreeView;

namespace Akonadi
{
class EntityTreeModel;
class Monitor;
}

namespace KMail
{
class FolderAccordion;
class NewsPins;
class FeatureRegistry;
class NewsArticleBrowser;
class NewsArticleFilterModel;
struct OpmlDocument;

/**
 * The News workspace: RSS and Atom feeds from the local feed resource, read in
 * the main window, laid out like Nextcloud News.
 *
 * The left column lists All Unread and Starred, then the feeds with their
 * unread counts; a feed whose last update failed shows the error. The middle
 * column lists the chosen source's articles, newest first, and the right
 * column shows the selected article. Selecting an article marks it read;
 * Keep Unread and Star change its state, and links open in the default
 * browser. Keyboard shortcuts step through articles and feeds (#323); More >
 * Configure Shortcuts… changes them.
 *
 * Nothing here runs at application startup. The workspace is created the first
 * time News is shown, and only then creates the local feed resource if the
 * profile has none.
 */
class NewsWorkspace final : public QWidget
{
    Q_OBJECT
public:
    /** Akonadi agent type of the local feed resource. */
    static constexpr QLatin1StringView resourceType{"akonadi_opusmc_feed_resource"};

    explicit NewsWorkspace(QWidget *parent = nullptr);
    ~NewsWorkspace() override;

    /** Moves keyboard focus to the source list. */
    void focusPrimaryColumn();

    /**
     * Returns whether @p type is a News source: a resource that declares the
     * article type and follows docs/development/news-sources.md.
     */
    [[nodiscard]] static bool isNewsSource(const Akonadi::AgentType &type);

    /** Returns whether any News source, such as Local Feeds, is installed. */
    [[nodiscard]] static bool isBackendInstalled();

    /**
     * Reports to @p registry whether the feed resource is installed, now and
     * whenever Akonadi's agent types change.
     */
    static void trackBackend(FeatureRegistry *registry);

    /** The workspace's keyboard actions, such as Next Unread Article, with the shortcuts in use. */
    [[nodiscard]] KActionCollection *actionCollection() const;

private:
    enum class Shortcut {
        AllUnread,
        Starred,
    };

    void setupModels();
    void setupWidgets();
    void setupActions();
    /** Chooses the next (@p step 1) or previous (-1) article, or unread article. */
    void stepArticle(int step, bool unreadOnly);
    /** Chooses the next or previous feed in the feed tree. */
    void stepFeed(int step);
    /** Scrolls the article a page, and at its end goes to the next unread article. */
    void readOn();
    /** Marks the unread articles that scrolled above the list read, when chosen in View (#341). */
    void markScrolledPastRead();
    void configureShortcuts();
    /** Lists the pinned feeds under All Unread and Starred, keeping the current choice. */
    void updatePinnedFeeds();
    void schedulePinnedFeedsUpdate();
    void showPinnedFeedMenu(const QPoint &position);
    /** Adds the article list's display options to @p menu and applies the saved choices. */
    void setupListOptions(QMenu *menu);
    void ensureResourceInstance();
    /** Finds the resource's Local Feeds collection, then runs @p then if it was found. */
    void fetchRootCollection(const std::function<void()> &then = {});
    void showShortcut(Shortcut shortcut);
    void showCollection(const QModelIndex &index);
    /** Sorts the list by the shown feed's own order, or else by the View menu's. */
    void applyOrder();
    void showCurrentArticle();
    void updateArticleActions();
    void setFlag(const Akonadi::Item &item, QByteArrayView flag, bool set);
    void addFeed();
    void subscribe();
    void showFeedMenu(const QPoint &position);
    /**
     * Runs @p then with the news source to act on: the only one, or the one
     * the user picks. With @p forChanges, only sources that accept new folders
     * and feeds are offered. Falls back to Local Feeds before it shows.
     */
    void chooseSource(const QString &title, bool forChanges, const std::function<void(const Akonadi::Collection &)> &then);
    void newFolder(const Akonadi::Collection &source);
    void renameCollection(const Akonadi::Collection &collection);
    void deleteCollection(const Akonadi::Collection &collection);
    /** Sets, changes, or removes the user name and password of a Local Feeds feed. */
    void editCredentials(const Akonadi::Collection &collection);
    /** Changes whether a Local Feeds feed updates, how its articles arrive, and its filters. */
    void editFeedSettings(const Akonadi::Collection &collection);
    /** Saves @p user in the feed's settings; the resource then updates it again. */
    void setFeedUser(const Akonadi::Collection &collection, const QString &user);
    void moveFeed(const Akonadi::Collection &feed, const Akonadi::Collection &destination);
    /**
     * Subscribes to @p feed's address in @p destination, another source named
     * @p destinationName. With @p move, the original is unsubscribed once the
     * destination accepts the feed; if it refuses, the original stays.
     */
    void transferFeed(const Akonadi::Collection &feed, const Akonadi::Collection &destination, const QString &destinationName, bool move);
    /** Unsubscribes the original of a moved feed once @p added has been accepted. */
    void finishMove(const Akonadi::Collection &added);
    /** Marks every unread article of @p feeds read. */
    void markFeedsRead(const QSet<Akonadi::Collection::Id> &feeds);
    /** Marks every unread article in the article list read. */
    void markShownRead();
    void markRead(Akonadi::Item::List items);
    void importOpml();
    /** Creates the folders @p document needs, then subscribes to its feeds that are new. */
    void importDocument(const OpmlDocument &document, const Akonadi::Collection &root);
    void exportOpml();
    void exportSource(const Akonadi::Collection &source);
    void updateFeeds();
    void openCurrentInBrowser();
    void showError(const QString &message);

    Akonadi::Monitor *mMonitor = nullptr;
    /** Feeds moved to another source, by the new feed, until it is accepted. */
    QHash<Akonadi::Collection::Id, Akonadi::Collection> mPendingMoves;
    Akonadi::EntityTreeModel *mEntities = nullptr;
    KDescendantsProxyModel *mDescendants = nullptr;
    NewsArticleFilterModel *mArticles = nullptr;

    KMessageWidget *mMessage = nullptr;
    QListWidget *mShortcuts = nullptr;
    std::unique_ptr<NewsPins> mPins;
    bool mPinnedFeedsUpdateScheduled = false;
    QTreeView *mFeedTree = nullptr;
    FolderAccordion *mAccordion = nullptr;
    QListView *mArticleList = nullptr;
    NewsArticleBrowser *mReader = nullptr;
    QToolButton *mStarButton = nullptr;
    QToolButton *mKeepUnreadButton = nullptr;
    QToolButton *mOpenButton = nullptr;
    QToolButton *mMarkAllReadButton = nullptr;
    QToolButton *mListOptionsButton = nullptr;
    QAction *mNewestFirstAction = nullptr;
    KActionCollection *mActions = nullptr;
    bool mMarkReadOnScroll = false;
    /** The article list's first visible row when it was last looked at, or -1. */
    int mListTop = -1;
    QAction *mOldestFirstAction = nullptr;
    /** The View menu's order, which feeds without their own follow. */
    bool mDefaultNewestFirst = true;
    /** The feed whose articles are listed, or -1 for a folder, a source, or a shortcut. */
    Akonadi::Collection::Id mShownFeed = -1;

    Akonadi::AgentInstance mInstance;
    Akonadi::Collection mRoot;
    Akonadi::Item::Id mShownItem = -1;
};
} // namespace KMail
