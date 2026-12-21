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

#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/AttributeFactory>
#include <Akonadi/CollectionCreateJob>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/EntityMimeTypeFilterModel>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <Akonadi/Monitor>

#include <KDescendantsProxyModel>
#include <KLocalizedString>
#include <KMessageWidget>

#include <QDesktopServices>
#include <QHBoxLayout>
#include <QIdentityProxyModel>
#include <QInputDialog>
#include <QLabel>
#include <QListView>
#include <QListWidget>
#include <QSplitter>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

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

    auto descendants = new KDescendantsProxyModel(this);
    descendants->setSourceModel(mEntities);
    mArticles = new NewsArticleFilterModel(this);
    mArticles->setSourceModel(descendants);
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
    actions->addWidget(addButton);
    actions->addStretch(1);
    actions->addWidget(updateButton);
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
    mArticleList = new QListView(splitter);
    mArticleList->setObjectName(u"newsArticles"_s);
    mArticleList->setAccessibleName(i18nc("@info accessible name", "Articles"));
    mArticleList->setModel(mArticles);
    mArticleList->setUniformItemSizes(false);
    mArticleList->setWordWrap(true);
    mArticleList->setFrameShape(QFrame::NoFrame);
    connect(mArticleList->selectionModel(), &QItemSelectionModel::currentChanged, this, &NewsWorkspace::showCurrentArticle);
    connect(mArticles, &QAbstractItemModel::dataChanged, this, &NewsWorkspace::updateArticleActions);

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
    bool accepted = false;
    const QString text =
        QInputDialog::getText(this, i18nc("@title:window", "Add Feed"), i18nc("@label:textbox", "Feed address:"), QLineEdit::Normal, {}, &accepted);
    if (!accepted || text.trimmed().isEmpty()) {
        return;
    }
    const QUrl address = QUrl::fromUserInput(text.trimmed());
    if (!address.isValid() || (address.scheme() != "http"_L1 && address.scheme() != "https"_L1)) {
        showError(i18nc("@info", "Enter the http or https address of an RSS or Atom feed."));
        return;
    }
    Akonadi::Collection feed;
    feed.setParentCollection(mRoot);
    // The resource replaces the address with the feed's title after the first update.
    feed.setName(address.toString());
    feed.setContentMimeTypes({QString(OpusMC::Feeds::articleMimeType)});
    feed.addAttribute(new FeedAttribute(address));
    auto job = new Akonadi::CollectionCreateJob(feed, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot add the feed: %1", job->errorString()));
        }
    });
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
