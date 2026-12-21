/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "newsworkspace.h"

#include "articlesync.h"
#include "features/featureregistry.h"
#include "feedattribute.h"
#include "newsarticlebrowser.h"
#include "newsarticlefiltermodel.h"
#include "newssubscribedialog.h"
#include "opml.h"

#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/AttributeFactory>
#include <Akonadi/CollectionCreateJob>
#include <Akonadi/CollectionDeleteJob>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/CollectionModifyJob>
#include <Akonadi/CollectionMoveJob>
#include <Akonadi/EntityMimeTypeFilterModel>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <Akonadi/Monitor>

#include <KDescendantsProxyModel>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KStandardGuiItem>

#include <QDesktopServices>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QIdentityProxyModel>
#include <QInputDialog>
#include <QLabel>
#include <QListView>
#include <QListWidget>
#include <QMenu>
#include <QSaveFile>
#include <QSplitter>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <memory>

using namespace Qt::Literals::StringLiterals;
using OpusMC::Feeds::FeedAttribute;

namespace KMail
{
namespace
{
/** Adds unread counts and update errors to the feed list. */
class FeedListModel final : public QIdentityProxyModel
{
public:
    using QIdentityProxyModel::QIdentityProxyModel;

    QVariant data(const QModelIndex &index, int role) const override
    {
        const auto collection = QIdentityProxyModel::data(index, Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        const auto *feed = collection.attribute<FeedAttribute>();
        const bool failing = feed && feed->status().errorCount > 0;
        switch (role) {
        case Qt::DisplayRole: {
            const QString name = collection.displayName();
            const qint64 unread = QIdentityProxyModel::data(index, Akonadi::EntityTreeModel::UnreadCountRole).toLongLong();
            return unread > 0 ? i18nc("@item feed name and unread article count", "%1 (%2)", name, unread) : name;
        }
        case Qt::DecorationRole:
            if (failing) {
                return QIcon::fromTheme(u"data-warning-symbolic"_s);
            }
            return QIcon::fromTheme(feed ? u"application-rss+xml-symbolic"_s : u"folder-symbolic"_s);
        case Qt::ToolTipRole:
            if (failing) {
                return i18nc("@info:tooltip %1 is the error message", "The last update failed: %1", feed->status().lastError);
            }
            if (feed) {
                return feed->address().toDisplayString();
            }
            break;
        default:
            break;
        }
        return QIdentityProxyModel::data(index, role);
    }
};

bool isFeed(const QModelIndex &index)
{
    return index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>().hasAttribute<FeedAttribute>();
}

/** Collects the feeds at and below @p index. */
void collectFeeds(const QAbstractItemModel *model, const QModelIndex &index, QSet<Akonadi::Collection::Id> &feeds)
{
    if (isFeed(index)) {
        feeds.insert(index.data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong());
    }
    for (int row = 0, count = model->rowCount(index); row < count; ++row) {
        collectFeeds(model, model->index(row, 0, index), feeds);
    }
}
} // namespace

NewsWorkspace::NewsWorkspace(QWidget *parent)
    : QWidget(parent)
{
    Akonadi::AttributeFactory::registerAttribute<FeedAttribute>();
    setupModels();
    setupWidgets();
    showShortcut(Shortcut::AllUnread);
    // The resource reports subscriptions it refuses, such as a duplicate, as warnings.
    connect(Akonadi::AgentManager::self(),
            &Akonadi::AgentManager::instanceWarning,
            this,
            [this](const Akonadi::AgentInstance &instance, const QString &message) {
                if (mInstance.isValid() && instance.identifier() == mInstance.identifier()) {
                    showError(message);
                }
            });
    ensureResourceInstance();
}

NewsWorkspace::~NewsWorkspace() = default;

bool NewsWorkspace::isBackendInstalled()
{
    return Akonadi::AgentManager::self()->type(QString(resourceType)).isValid();
}

void NewsWorkspace::trackBackend(FeatureRegistry *registry)
{
    const auto update = [registry]() {
        registry->setBackendAvailable(FeatureRegistry::Feature::News, isBackendInstalled());
    };
    update();
    auto manager = Akonadi::AgentManager::self();
    QObject::connect(manager, &Akonadi::AgentManager::typeAdded, registry, update);
    QObject::connect(manager, &Akonadi::AgentManager::typeRemoved, registry, update);
}

void NewsWorkspace::setupModels()
{
    mMonitor = new Akonadi::Monitor(this);
    mMonitor->setObjectName(u"NewsMonitor"_s);
    mMonitor->fetchCollection(true);
    mMonitor->setMimeTypeMonitored(QString(OpusMC::Feeds::articleMimeType), true);
    mMonitor->itemFetchScope().fetchFullPayload(true);
    mMonitor->collectionFetchScope().setIncludeStatistics(true);
    mMonitor->collectionFetchScope().fetchAttribute<FeedAttribute>();

    mEntities = new Akonadi::EntityTreeModel(mMonitor, this);
    // All Unread and Starred span every feed, so every article is loaded.
    mEntities->setItemPopulationStrategy(Akonadi::EntityTreeModel::ImmediatePopulation);

    mDescendants = new KDescendantsProxyModel(this);
    mDescendants->setSourceModel(mEntities);
    mArticles = new NewsArticleFilterModel(this);
    mArticles->setSourceModel(mDescendants);
}

void NewsWorkspace::setupWidgets()
{
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->setSpacing(0);

    mMessage = new KMessageWidget(this);
    mMessage->setMessageType(KMessageWidget::Error);
    mMessage->setWordWrap(true);
    mMessage->setCloseButtonVisible(true);
    mMessage->hide();
    layout->addWidget(mMessage);

    auto splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(u"newsSplitter"_s);
    splitter->setChildrenCollapsible(false);
    layout->addWidget(splitter, 1);

    // Sources: All Unread and Starred, then the feeds.
    auto sources = new QWidget(splitter);
    auto sourcesLayout = new QVBoxLayout(sources);
    sourcesLayout->setContentsMargins({});
    sourcesLayout->setSpacing(0);

    auto actions = new QHBoxLayout;
    auto addButton = new QToolButton(sources);
    addButton->setIcon(QIcon::fromTheme(u"list-add-symbolic"_s));
    addButton->setText(i18nc("@action:button", "Add Feed…"));
    addButton->setToolTip(i18nc("@info:tooltip", "Subscribe to an RSS or Atom feed by its address"));
    addButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    addButton->setAutoRaise(true);
    connect(addButton, &QToolButton::clicked, this, &NewsWorkspace::addFeed);
    auto updateButton = new QToolButton(sources);
    updateButton->setIcon(QIcon::fromTheme(u"view-refresh-symbolic"_s));
    updateButton->setText(i18nc("@action:button", "Update"));
    updateButton->setToolTip(i18nc("@info:tooltip", "Check every feed for new articles"));
    updateButton->setAutoRaise(true);
    connect(updateButton, &QToolButton::clicked, this, &NewsWorkspace::updateFeeds);
    auto moreButton = new QToolButton(sources);
    moreButton->setIcon(QIcon::fromTheme(u"overflow-menu-symbolic"_s));
    moreButton->setText(i18nc("@action:button", "More"));
    moreButton->setToolTip(i18nc("@info:tooltip", "Folders, and importing or exporting the feed list"));
    moreButton->setAutoRaise(true);
    moreButton->setPopupMode(QToolButton::InstantPopup);
    auto moreMenu = new QMenu(moreButton);
    moreMenu->addAction(QIcon::fromTheme(u"folder-new-symbolic"_s), i18nc("@action:inmenu", "New Folder…"), this, &NewsWorkspace::newFolder);
    moreMenu->addSeparator();
    moreMenu->addAction(QIcon::fromTheme(u"document-import-symbolic"_s), i18nc("@action:inmenu", "Import OPML…"), this, &NewsWorkspace::importOpml);
    moreMenu->addAction(QIcon::fromTheme(u"document-export-symbolic"_s), i18nc("@action:inmenu", "Export OPML…"), this, &NewsWorkspace::exportOpml);
    moreButton->setMenu(moreMenu);
    actions->addWidget(addButton);
    actions->addStretch(1);
    actions->addWidget(updateButton);
    actions->addWidget(moreButton);
    sourcesLayout->addLayout(actions);

    mShortcuts = new QListWidget(sources);
    mShortcuts->setObjectName(u"newsShortcuts"_s);
    mShortcuts->setAccessibleName(i18nc("@info accessible name", "Article views"));
    mShortcuts->setFrameShape(QFrame::NoFrame);
    auto allUnread = new QListWidgetItem(QIcon::fromTheme(u"mail-unread-symbolic"_s), i18nc("@item news source", "All Unread"), mShortcuts);
    allUnread->setData(Qt::UserRole, static_cast<int>(Shortcut::AllUnread));
    auto starred = new QListWidgetItem(QIcon::fromTheme(u"starred-symbolic"_s), i18nc("@item news source", "Starred"), mShortcuts);
    starred->setData(Qt::UserRole, static_cast<int>(Shortcut::Starred));
    mShortcuts->setFixedHeight(mShortcuts->sizeHintForRow(0) * mShortcuts->count() + 2 * mShortcuts->frameWidth());
    mShortcuts->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sourcesLayout->addWidget(mShortcuts);

    auto collections = new Akonadi::EntityMimeTypeFilterModel(this);
    collections->setSourceModel(mEntities);
    collections->addMimeTypeInclusionFilter(Akonadi::Collection::mimeType());
    collections->setHeaderGroup(Akonadi::EntityTreeModel::CollectionTreeHeaders);
    auto feedList = new FeedListModel(this);
    feedList->setSourceModel(collections);

    mFeedTree = new QTreeView(sources);
    mFeedTree->setObjectName(u"newsFeeds"_s);
    mFeedTree->setAccessibleName(i18nc("@info accessible name", "Feeds"));
    mFeedTree->setHeaderHidden(true);
    mFeedTree->setFrameShape(QFrame::NoFrame);
    mFeedTree->setModel(feedList);
    mFeedTree->setExpandsOnDoubleClick(true);
    connect(feedList, &QAbstractItemModel::rowsInserted, mFeedTree, [this](const QModelIndex &parent) {
        mFeedTree->expand(parent);
    });
    mFeedTree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mFeedTree, &QWidget::customContextMenuRequested, this, &NewsWorkspace::showFeedMenu);
    sourcesLayout->addWidget(mFeedTree, 1);

    connect(mShortcuts, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *current) {
        if (current) {
            mFeedTree->clearSelection();
            showShortcut(static_cast<Shortcut>(current->data(Qt::UserRole).toInt()));
        }
    });
    connect(mFeedTree->selectionModel(), &QItemSelectionModel::currentChanged, this, [this](const QModelIndex &current) {
        if (current.isValid()) {
            mShortcuts->clearSelection();
            mShortcuts->setCurrentItem(nullptr);
            showCollection(current);
        }
    });

    // Articles of the chosen source.
    auto articlePane = new QWidget(splitter);
    auto articleLayout = new QVBoxLayout(articlePane);
    articleLayout->setContentsMargins({});
    articleLayout->setSpacing(0);
    auto listActions = new QHBoxLayout;
    mMarkAllReadButton = new QToolButton(articlePane);
    mMarkAllReadButton->setIcon(QIcon::fromTheme(u"mail-mark-read-symbolic"_s));
    mMarkAllReadButton->setText(i18nc("@action:button", "Mark All Read"));
    mMarkAllReadButton->setToolTip(i18nc("@info:tooltip", "Mark every article in this list read"));
    mMarkAllReadButton->setAutoRaise(true);
    mMarkAllReadButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    connect(mMarkAllReadButton, &QToolButton::clicked, this, &NewsWorkspace::markShownRead);
    listActions->addStretch(1);
    listActions->addWidget(mMarkAllReadButton);
    articleLayout->addLayout(listActions);
    mArticleList = new QListView(articlePane);
    articleLayout->addWidget(mArticleList, 1);
    mArticleList->setObjectName(u"newsArticles"_s);
    mArticleList->setAccessibleName(i18nc("@info accessible name", "Articles"));
    mArticleList->setModel(mArticles);
    mArticleList->setUniformItemSizes(false);
    mArticleList->setWordWrap(true);
    mArticleList->setFrameShape(QFrame::NoFrame);
    connect(mArticleList->selectionModel(), &QItemSelectionModel::currentChanged, this, &NewsWorkspace::showCurrentArticle);
    connect(mArticles, &QAbstractItemModel::dataChanged, this, &NewsWorkspace::updateArticleActions);
    connect(mArticles, &QAbstractItemModel::rowsInserted, this, &NewsWorkspace::updateArticleActions);
    connect(mArticles, &QAbstractItemModel::rowsRemoved, this, &NewsWorkspace::updateArticleActions);
    connect(mArticles, &QAbstractItemModel::modelReset, this, &NewsWorkspace::updateArticleActions);

    // The reader.
    auto readerPane = new QWidget(splitter);
    auto readerLayout = new QVBoxLayout(readerPane);
    readerLayout->setContentsMargins({});
    readerLayout->setSpacing(0);
    auto articleActions = new QHBoxLayout;
    mStarButton = new QToolButton(readerPane);
    mStarButton->setIcon(QIcon::fromTheme(u"starred-symbolic"_s));
    mStarButton->setText(i18nc("@action:button", "Star"));
    mStarButton->setToolTip(i18nc("@info:tooltip", "Keep this article in Starred"));
    mStarButton->setCheckable(true);
    mStarButton->setAutoRaise(true);
    mStarButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    connect(mStarButton, &QToolButton::clicked, this, [this](bool checked) {
        setFlag(mArticles->item(mArticleList->currentIndex()), NewsArticleFilterModel::starredFlag, checked);
    });
    mKeepUnreadButton = new QToolButton(readerPane);
    mKeepUnreadButton->setIcon(QIcon::fromTheme(u"mail-mark-unread-symbolic"_s));
    mKeepUnreadButton->setText(i18nc("@action:button", "Keep Unread"));
    mKeepUnreadButton->setToolTip(i18nc("@info:tooltip", "Leave this article unread"));
    mKeepUnreadButton->setCheckable(true);
    mKeepUnreadButton->setAutoRaise(true);
    mKeepUnreadButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    connect(mKeepUnreadButton, &QToolButton::clicked, this, [this](bool checked) {
        setFlag(mArticles->item(mArticleList->currentIndex()), NewsArticleFilterModel::readFlag, !checked);
    });
    mOpenButton = new QToolButton(readerPane);
    mOpenButton->setIcon(QIcon::fromTheme(u"internet-services-symbolic"_s));
    mOpenButton->setText(i18nc("@action:button", "Open in Browser"));
    mOpenButton->setToolTip(i18nc("@info:tooltip", "Open the article's web page in the default browser"));
    mOpenButton->setAutoRaise(true);
    mOpenButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    connect(mOpenButton, &QToolButton::clicked, this, &NewsWorkspace::openCurrentInBrowser);
    articleActions->addWidget(mStarButton);
    articleActions->addWidget(mKeepUnreadButton);
    articleActions->addStretch(1);
    articleActions->addWidget(mOpenButton);
    readerLayout->addLayout(articleActions);

    mReader = new NewsArticleBrowser(readerPane);
    mReader->setObjectName(u"newsReader"_s);
    mReader->setAccessibleName(i18nc("@info accessible name", "Article"));
    mReader->setFrameShape(QFrame::NoFrame);
    connect(mReader, &NewsArticleBrowser::linkActivated, this, [](const QUrl &url) {
        QDesktopServices::openUrl(url);
    });
    readerLayout->addWidget(mReader, 1);

    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    splitter->setStretchFactor(2, 4);

    updateArticleActions();
}

void NewsWorkspace::focusPrimaryColumn()
{
    if (mFeedTree->currentIndex().isValid()) {
        mFeedTree->setFocus(Qt::ShortcutFocusReason);
    } else {
        mShortcuts->setFocus(Qt::ShortcutFocusReason);
    }
}

void NewsWorkspace::ensureResourceInstance()
{
    const auto instances = Akonadi::AgentManager::self()->instances();
    for (const Akonadi::AgentInstance &instance : instances) {
        if (instance.type().identifier() == resourceType) {
            mInstance = instance;
            fetchRootCollection();
            return;
        }
    }
    if (!isBackendInstalled()) {
        showError(i18nc("@info", "The local feed service is not installed, so feeds cannot be added or updated."));
        return;
    }
    auto job = new Akonadi::AgentInstanceCreateJob(QString(resourceType), this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot start the local feed service: %1", job->errorString()));
            return;
        }
        mInstance = job->instance();
        mInstance.synchronizeCollectionTree();
    });
    job->start();
}

void NewsWorkspace::fetchRootCollection(const std::function<void()> &then)
{
    if (!mInstance.isValid()) {
        return;
    }
    auto job = new Akonadi::CollectionFetchJob(Akonadi::Collection::root(), Akonadi::CollectionFetchJob::FirstLevel, this);
    job->fetchScope().setResource(mInstance.identifier());
    connect(job, &KJob::result, this, [this, job, then]() {
        if (!job->error() && !job->collections().isEmpty()) {
            mRoot = job->collections().constFirst();
            if (then) {
                then();
            }
        } else if (then) {
            showError(i18nc("@info", "The local feed service is still starting. Try again in a moment."));
        }
    });
}

void NewsWorkspace::showShortcut(Shortcut shortcut)
{
    mArticles->setSource(shortcut == Shortcut::Starred ? NewsArticleFilterModel::Source::Starred : NewsArticleFilterModel::Source::AllUnread);
    if (!mShortcuts->currentItem() || mShortcuts->currentItem()->data(Qt::UserRole).toInt() != static_cast<int>(shortcut)) {
        const QSignalBlocker blocker(mShortcuts);
        mShortcuts->setCurrentRow(static_cast<int>(shortcut));
    }
    showCurrentArticle();
}

void NewsWorkspace::showCollection(const QModelIndex &index)
{
    QSet<Akonadi::Collection::Id> feeds;
    collectFeeds(index.model(), index, feeds);
    mArticles->setFeeds(feeds);
    showCurrentArticle();
}

void NewsWorkspace::showCurrentArticle()
{
    const QModelIndex current = mArticleList->currentIndex();
    const auto article = mArticles->article(current);
    if (!article) {
        mShownItem = -1;
        mReader->showPlaceholder(mArticles->rowCount() > 0 ? i18nc("@info", "Choose an article to read it.") : i18nc("@info", "There are no articles here."));
        updateArticleActions();
        return;
    }
    const Akonadi::Item item = mArticles->item(current);
    if (item.id() != mShownItem) {
        mShownItem = item.id();
        mReader->showArticle(*article, current.data(NewsArticleFilterModel::FeedTitleRole).toString());
        if (!NewsArticleFilterModel::isRead(item)) {
            setFlag(item, NewsArticleFilterModel::readFlag, true);
        }
    }
    updateArticleActions();
}

void NewsWorkspace::updateArticleActions()
{
    const QModelIndex current = mArticleList->currentIndex();
    const Akonadi::Item item = mArticles->item(current);
    const bool hasArticle = item.isValid();
    mStarButton->setEnabled(hasArticle);
    mKeepUnreadButton->setEnabled(hasArticle);
    mStarButton->setChecked(hasArticle && NewsArticleFilterModel::isStarred(item));
    mKeepUnreadButton->setChecked(hasArticle && !NewsArticleFilterModel::isRead(item));
    mOpenButton->setEnabled(hasArticle && current.data(NewsArticleFilterModel::LinkRole).toUrl().isValid());
    mMarkAllReadButton->setEnabled(mArticles->rowCount() > 0);
}

void NewsWorkspace::setFlag(const Akonadi::Item &item, QByteArrayView flag, bool set)
{
    if (!item.isValid() || item.hasFlag(flag.toByteArray()) == set) {
        return;
    }
    // Keep the article in All Unread until another source is chosen.
    mArticles->keepVisible(item.id());
    Akonadi::Item changed = item;
    if (set) {
        changed.setFlag(flag.toByteArray());
    } else {
        changed.clearFlag(flag.toByteArray());
    }
    auto job = new Akonadi::ItemModifyJob(changed, this);
    job->setIgnorePayload(true);
    job->disableRevisionCheck();
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot change the article: %1", job->errorString()));
            updateArticleActions();
        }
    });
}

void NewsWorkspace::addFeed()
{
    if (mRoot.isValid()) {
        subscribe();
    } else if (mInstance.isValid()) {
        fetchRootCollection([this]() {
            subscribe();
        });
    } else {
        showError(i18nc("@info", "The local feed service is not running, so feeds cannot be added."));
    }
}

void NewsWorkspace::subscribe()
{
    const Akonadi::Collection::List folderList = folders();
    QStringList folderNames;
    for (const Akonadi::Collection &folder : folderList) {
        folderNames.append(folder.name());
    }
    NewsSubscribeDialog dialog(folderNames, {}, this);
    if (dialog.exec() != QDialog::Accepted || !dialog.feedAddress().isValid()) {
        return;
    }
    Akonadi::Collection parent = mRoot;
    for (const Akonadi::Collection &folder : folderList) {
        if (folder.name() == dialog.folder()) {
            parent = folder;
        }
    }
    Akonadi::Collection feed;
    feed.setParentCollection(parent);
    feed.setName(dialog.feedName());
    feed.setContentMimeTypes({QString(OpusMC::Feeds::articleMimeType)});
    feed.addAttribute(new FeedAttribute(dialog.feedAddress()));
    auto job = new Akonadi::CollectionCreateJob(feed, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot add the feed: %1", job->errorString()));
        }
    });
}

QModelIndex NewsWorkspace::rootIndex() const
{
    const QAbstractItemModel *model = mFeedTree->model();
    for (int row = 0, count = model->rowCount(); row < count; ++row) {
        const QModelIndex index = model->index(row, 0);
        const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        if ((mRoot.isValid() && collection.id() == mRoot.id()) || collection.remoteId() == "opus-mc-local-feeds"_L1) {
            return index;
        }
    }
    return {};
}

Akonadi::Collection::List NewsWorkspace::folders() const
{
    Akonadi::Collection::List result;
    const QModelIndex root = rootIndex();
    if (!root.isValid()) {
        return result;
    }
    const QAbstractItemModel *model = mFeedTree->model();
    for (int row = 0, count = model->rowCount(root); row < count; ++row) {
        const QModelIndex index = model->index(row, 0, root);
        if (!isFeed(index)) {
            result.append(index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>());
        }
    }
    return result;
}

void NewsWorkspace::showFeedMenu(const QPoint &position)
{
    const QModelIndex index = mFeedTree->indexAt(position);
    const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    const bool feed = collection.hasAttribute<FeedAttribute>();
    const bool root = index.isValid() && index == rootIndex();
    const bool folder = index.isValid() && !feed && !root;

    QMenu menu(this);
    if (index.isValid()) {
        menu.addAction(QIcon::fromTheme(u"mail-mark-read-symbolic"_s), i18nc("@action:inmenu", "Mark All Read"), this, [this, index]() {
            QSet<Akonadi::Collection::Id> feeds;
            collectFeeds(index.model(), index, feeds);
            markFeedsRead(feeds);
        });
    }
    if (feed) {
        menu.addAction(QIcon::fromTheme(u"view-refresh-symbolic"_s), i18nc("@action:inmenu", "Update"), this, [collection]() {
            Akonadi::AgentManager::self()->synchronizeCollection(collection);
        });
    }
    menu.addSeparator();
    menu.addAction(QIcon::fromTheme(u"list-add-symbolic"_s), i18nc("@action:inmenu", "Add Feed…"), this, &NewsWorkspace::addFeed);
    menu.addAction(QIcon::fromTheme(u"folder-new-symbolic"_s), i18nc("@action:inmenu", "New Folder…"), this, &NewsWorkspace::newFolder);
    if (feed || folder) {
        menu.addSeparator();
        menu.addAction(QIcon::fromTheme(u"edit-rename-symbolic"_s), i18nc("@action:inmenu", "Rename…"), this, [this, collection]() {
            renameCollection(collection);
        });
    }
    if (feed) {
        QMenu *move = menu.addMenu(QIcon::fromTheme(u"go-jump-symbolic"_s), i18nc("@action:inmenu", "Move To"));
        const Akonadi::Collection rootCollection = rootIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        const Akonadi::Collection::Id current = collection.parentCollection().id();
        QList<Akonadi::Collection> destinations{rootCollection};
        destinations.append(folders());
        for (const Akonadi::Collection &destination : std::as_const(destinations)) {
            const QString label = destination.id() == rootCollection.id() ? i18nc("@action:inmenu no folder", "Top Level") : destination.name();
            QAction *action = move->addAction(QIcon::fromTheme(u"folder-symbolic"_s), label, this, [this, collection, destination]() {
                moveFeed(collection, destination);
            });
            action->setEnabled(destination.isValid() && destination.id() != current);
        }
    }
    if (feed || folder) {
        menu.addAction(QIcon::fromTheme(u"edit-delete-symbolic"_s), i18nc("@action:inmenu", "Delete…"), this, [this, collection]() {
            deleteCollection(collection);
        });
    }
    menu.exec(mFeedTree->viewport()->mapToGlobal(position));
}

void NewsWorkspace::newFolder()
{
    if (!mRoot.isValid()) {
        fetchRootCollection([this]() {
            newFolder();
        });
        return;
    }
    bool accepted = false;
    const QString name =
        QInputDialog::getText(this, i18nc("@title:window", "New Folder"), i18nc("@label:textbox", "Folder name:"), QLineEdit::Normal, {}, &accepted).trimmed();
    if (!accepted || name.isEmpty()) {
        return;
    }
    Akonadi::Collection folder;
    folder.setParentCollection(mRoot);
    folder.setName(name);
    auto job = new Akonadi::CollectionCreateJob(folder, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot create the folder: %1", job->errorString()));
        }
    });
}

void NewsWorkspace::renameCollection(const Akonadi::Collection &collection)
{
    bool accepted = false;
    const QString name = QInputDialog::getText(this,
                                               i18nc("@title:window", "Rename"),
                                               i18nc("@label:textbox", "New name:"),
                                               QLineEdit::Normal,
                                               collection.displayName(),
                                               &accepted)
                             .trimmed();
    if (!accepted || name.isEmpty() || name == collection.name()) {
        return;
    }
    Akonadi::Collection renamed(collection.id());
    renamed.setName(name);
    auto job = new Akonadi::CollectionModifyJob(renamed, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot rename: %1", job->errorString()));
        }
    });
}

void NewsWorkspace::deleteCollection(const Akonadi::Collection &collection)
{
    const bool feed = collection.hasAttribute<FeedAttribute>();
    const QString question = feed
        ? i18nc("@info %1 is a feed name", "Unsubscribe from %1? Its articles, including starred ones, are deleted.", collection.displayName())
        : i18nc("@info %1 is a folder name",
                "Delete the folder %1? The feeds in it are unsubscribed and their articles, including starred ones, are deleted.",
                collection.displayName());
    if (KMessageBox::warningContinueCancel(this,
                                           question,
                                           feed ? i18nc("@title:window", "Unsubscribe") : i18nc("@title:window", "Delete Folder"),
                                           KStandardGuiItem::del())
        != KMessageBox::Continue) {
        return;
    }
    auto job = new Akonadi::CollectionDeleteJob(collection, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot delete: %1", job->errorString()));
        }
    });
}

void NewsWorkspace::moveFeed(const Akonadi::Collection &feed, const Akonadi::Collection &destination)
{
    auto job = new Akonadi::CollectionMoveJob(feed, destination, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot move the feed: %1", job->errorString()));
        }
    });
}

void NewsWorkspace::markFeedsRead(const QSet<Akonadi::Collection::Id> &feeds)
{
    Akonadi::Item::List unread;
    for (int row = 0, count = mDescendants->rowCount(); row < count; ++row) {
        const QModelIndex index = mDescendants->index(row, 0);
        const auto item = index.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
        if (item.isValid() && !NewsArticleFilterModel::isRead(item)
            && feeds.contains(index.data(Akonadi::EntityTreeModel::ParentCollectionRole).value<Akonadi::Collection>().id())) {
            unread.append(item);
        }
    }
    markRead(unread);
}

void NewsWorkspace::markShownRead()
{
    Akonadi::Item::List unread;
    for (int row = 0, count = mArticles->rowCount(); row < count; ++row) {
        const Akonadi::Item item = mArticles->item(mArticles->index(row, 0));
        if (item.isValid() && !NewsArticleFilterModel::isRead(item)) {
            unread.append(item);
        }
    }
    markRead(unread);
}

void NewsWorkspace::markRead(Akonadi::Item::List items)
{
    if (items.isEmpty()) {
        return;
    }
    for (Akonadi::Item &item : items) {
        item.setFlag(NewsArticleFilterModel::readFlag.toByteArray());
    }
    auto job = new Akonadi::ItemModifyJob(items, this);
    job->setIgnorePayload(true);
    job->disableRevisionCheck();
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot mark the articles read: %1", job->errorString()));
        }
    });
}

void NewsWorkspace::importOpml()
{
    const QString path = QFileDialog::getOpenFileName(this,
                                                      i18nc("@title:window", "Import Feeds"),
                                                      {},
                                                      i18nc("@item:inlistbox file filter", "OPML files (*.opml *.xml);;All files (*)"));
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        showError(i18nc("@info %1 is the error message", "Cannot read the file: %1", file.errorString()));
        return;
    }
    QString error;
    const auto document = parseOpml(file.readAll(), &error);
    if (!document) {
        showError(error);
        return;
    }
    if (mRoot.isValid()) {
        importDocument(*document);
    } else if (mInstance.isValid()) {
        fetchRootCollection([this, document]() {
            importDocument(*document);
        });
    } else {
        showError(i18nc("@info", "The local feed service is not running, so feeds cannot be imported."));
    }
}

void NewsWorkspace::importDocument(const OpmlDocument &document)
{
    struct Import {
        int pending = 0;
        int added = 0;
        int existing = 0;
        QStringList failed;
    };
    const auto state = std::make_shared<Import>();
    state->failed = document.skipped;

    const auto showSummary = [this, state]() {
        QString text = i18ncp("@info", "Imported %1 feed.", "Imported %1 feeds.", state->added);
        if (state->existing > 0) {
            text += u' ' + i18ncp("@info", "%1 was already subscribed.", "%1 were already subscribed.", state->existing);
        }
        if (!state->failed.isEmpty()) {
            text += u' '
                + i18ncp("@info %2 lists addresses",
                         "%1 could not be added: %2",
                         "%1 could not be added: %2",
                         state->failed.size(),
                         state->failed.join(u", "_s));
        }
        mMessage->setMessageType(state->failed.isEmpty() ? KMessageWidget::Positive : KMessageWidget::Warning);
        mMessage->setText(text);
        mMessage->animatedShow();
    };

    // Subscribes once every folder exists, so feeds can be placed in them.
    const auto subscribeFeeds = [this, state, document, showSummary]() {
        auto fetch = new Akonadi::CollectionFetchJob(mRoot, Akonadi::CollectionFetchJob::Recursive, this);
        fetch->fetchScope().fetchAttribute<FeedAttribute>();
        connect(fetch, &KJob::result, this, [this, fetch, state, document, showSummary]() {
            if (fetch->error()) {
                showError(i18nc("@info %1 is the error message", "Cannot import the feeds: %1", fetch->errorString()));
                return;
            }
            QHash<QString, Akonadi::Collection> folderByName;
            QHash<Akonadi::Collection::Id, QSet<QString>> taken;
            QSet<QUrl> subscribed;
            const Akonadi::Collection::List collections = fetch->collections();
            for (const Akonadi::Collection &collection : collections) {
                taken[collection.parentCollection().id()].insert(collection.name());
                if (const auto *feed = collection.attribute<FeedAttribute>()) {
                    subscribed.insert(feed->address());
                } else if (collection.parentCollection().id() == mRoot.id()) {
                    folderByName.insert(collection.name(), collection);
                }
            }
            for (const OpmlFeed &entry : document.feeds) {
                if (subscribed.contains(entry.address)) {
                    ++state->existing;
                    continue;
                }
                const Akonadi::Collection parent = entry.folder.isEmpty() ? mRoot : folderByName.value(entry.folder, mRoot);
                // An untitled feed is named by its address and takes its own title on the first update.
                const QString name = uniqueName(entry.title.isEmpty() ? entry.address.toString() : entry.title, taken.value(parent.id()));
                taken[parent.id()].insert(name);
                Akonadi::Collection feed;
                feed.setParentCollection(parent);
                feed.setName(name);
                feed.setContentMimeTypes({QString(OpusMC::Feeds::articleMimeType)});
                feed.addAttribute(new FeedAttribute(entry.address));
                auto create = new Akonadi::CollectionCreateJob(feed, this);
                ++state->pending;
                connect(create, &KJob::result, this, [create, state, entry, showSummary]() {
                    if (create->error()) {
                        state->failed.append(entry.address.toDisplayString());
                    } else {
                        ++state->added;
                    }
                    if (--state->pending == 0) {
                        showSummary();
                    }
                });
            }
            if (state->pending == 0) {
                showSummary();
            }
        });
    };

    QSet<QString> existingFolders;
    const Akonadi::Collection::List current = folders();
    for (const Akonadi::Collection &folder : current) {
        existingFolders.insert(folder.name());
    }
    auto folderJobs = std::make_shared<int>(0);
    for (const QString &name : document.folders) {
        if (existingFolders.contains(name)) {
            continue;
        }
        Akonadi::Collection folder;
        folder.setParentCollection(mRoot);
        folder.setName(name);
        auto create = new Akonadi::CollectionCreateJob(folder, this);
        ++*folderJobs;
        connect(create, &KJob::result, this, [folderJobs, subscribeFeeds]() {
            // A folder that cannot be created leaves its feeds at the top level.
            if (--*folderJobs == 0) {
                subscribeFeeds();
            }
        });
    }
    if (*folderJobs == 0) {
        subscribeFeeds();
    }
}

void NewsWorkspace::exportOpml()
{
    OpmlDocument document;
    document.title = i18nc("@title OPML document title", "Opus MC News feeds");
    const QModelIndex root = rootIndex();
    const QAbstractItemModel *model = mFeedTree->model();
    const auto addFeeds = [&document, model](const QModelIndex &parent, const QString &folder) {
        for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
            const auto collection = model->index(row, 0, parent).data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
            if (const auto *feed = collection.attribute<FeedAttribute>()) {
                document.feeds.append({feed->address(), collection.displayName(), {}, folder});
            }
        }
    };
    if (root.isValid()) {
        addFeeds(root, {});
        for (int row = 0, count = model->rowCount(root); row < count; ++row) {
            const QModelIndex index = model->index(row, 0, root);
            if (!isFeed(index)) {
                const QString folder = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>().name();
                document.folders.append(folder);
                addFeeds(index, folder);
            }
        }
    }
    const QString path = QFileDialog::getSaveFileName(this,
                                                      i18nc("@title:window", "Export Feeds"),
                                                      i18nc("@item default file name", "feeds.opml"),
                                                      i18nc("@item:inlistbox file filter", "OPML files (*.opml)"));
    if (path.isEmpty()) {
        return;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(writeOpml(document)) < 0 || !file.commit()) {
        showError(i18nc("@info %1 is the error message", "Cannot write the file: %1", file.errorString()));
        return;
    }
    mMessage->setMessageType(KMessageWidget::Positive);
    mMessage->setText(i18ncp("@info", "Exported %1 feed.", "Exported %1 feeds.", document.feeds.size()));
    mMessage->animatedShow();
}

void NewsWorkspace::updateFeeds()
{
    if (mInstance.isValid()) {
        mInstance.synchronize();
    }
}

void NewsWorkspace::openCurrentInBrowser()
{
    const QUrl link = NewsArticleBrowser::externalLink(mArticleList->currentIndex().data(NewsArticleFilterModel::LinkRole).toUrl(), {});
    if (!link.isEmpty()) {
        QDesktopServices::openUrl(link);
    }
}

void NewsWorkspace::showError(const QString &message)
{
    mMessage->setText(message);
    mMessage->animatedShow();
}
} // namespace KMail
