/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "newsworkspace.h"
#include "widgets/featureaccordion.h"

#include "articlesync.h"
#include "features/featureregistry.h"
#include "feedattribute.h"
#include "feedcredentials.h"
#include "newsarticlebrowser.h"
#include "newsarticlefiltermodel.h"
#include "newsnavigation.h"
#include "newspins.h"
#include "newssources.h"
#include "newssubscribedialog.h"
#include "opml.h"
#include "widgets/columnnavigator.h"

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

#include <KActionCollection>
#include <KConfigGroup>
#include <KDescendantsProxyModel>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KSharedConfig>
#include <KShortcutsDialog>
#include <KStandardGuiItem>

#include <QActionGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIdentityProxyModel>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitter>
#include <QTimer>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>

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
        if (!index.parent().isValid() && (role == Qt::DisplayRole || role == Qt::DecorationRole || role == Qt::ToolTipRole)) {
            // A source: say when it is offline or needs attention.
            const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(collection.resource());
            const auto state = NewsSources::sourceState(!instance.isValid() || instance.isOnline(), instance.isValid() ? int(instance.status()) : 0);
            if (state != NewsSources::SourceState::Online) {
                switch (role) {
                case Qt::DisplayRole:
                    return state == NewsSources::SourceState::Offline
                        ? i18nc("@item source name, offline", "%1 (offline)", collection.displayName())
                        : i18nc("@item source name, needs attention", "%1 (needs attention)", collection.displayName());
                case Qt::DecorationRole:
                    return QIcon::fromTheme(state == NewsSources::SourceState::Offline ? u"network-offline-symbolic"_s : u"data-warning-symbolic"_s);
                default:
                    return NewsSources::sourceStateText(state, instance.statusMessage());
                }
            }
        }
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
    // News sources report changes they refuse, such as a duplicate subscription, as warnings.
    connect(Akonadi::AgentManager::self(),
            &Akonadi::AgentManager::instanceWarning,
            this,
            [this](const Akonadi::AgentInstance &instance, const QString &message) {
                if (isNewsSource(instance.type())) {
                    showError(message);
                }
            });
    ensureResourceInstance();
}

NewsWorkspace::~NewsWorkspace() = default;

bool NewsWorkspace::isNewsSource(const Akonadi::AgentType &type)
{
    return type.isValid() && type.mimeTypes().contains(QString(OpusMC::Feeds::articleMimeType));
}

bool NewsWorkspace::isBackendInstalled()
{
    // Local Feeds, or any other resource that follows the News source contract.
    const Akonadi::AgentType::List types = Akonadi::AgentManager::self()->types();
    return std::any_of(types.cbegin(), types.cend(), [](const Akonadi::AgentType &type) {
        return isNewsSource(type);
    });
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
    // A feed's own order can change while it is shown, from its settings or its server.
    connect(mEntities, &QAbstractItemModel::dataChanged, this, &NewsWorkspace::applyOrder);
    // A source accepts a new feed by giving it a remote ID, and refuses it by deleting it.
    connect(mMonitor, qOverload<const Akonadi::Collection &>(&Akonadi::Monitor::collectionChanged), this, &NewsWorkspace::finishMove);
    connect(mMonitor, &Akonadi::Monitor::collectionRemoved, this, [this](const Akonadi::Collection &collection) {
        mPendingMoves.remove(collection.id());
    });
}

void NewsWorkspace::setupListOptions(QMenu *menu)
{
    // Saved for every list; each choice applies at once.
    KConfigGroup config(KSharedConfig::openConfig(), u"News"_s);
    mArticles->setRowStyle(config.readEntry("CompactRows", false) ? NewsArticleFilterModel::RowStyle::Compact : NewsArticleFilterModel::RowStyle::Default);
    mDefaultNewestFirst = !config.readEntry("OldestFirst", false);
    mArticles->setNewestFirst(mDefaultNewestFirst);
    mArticles->setUnreadOnly(config.readEntry("UnreadOnly", false));
    const auto save = [](const char *key, bool value) {
        KConfigGroup group(KSharedConfig::openConfig(), u"News"_s);
        group.writeEntry(key, value);
        group.sync();
    };

    const auto addChoice = [menu](QActionGroup *group, const QString &text, bool checked) {
        QAction *action = menu->addAction(text);
        action->setCheckable(true);
        action->setChecked(checked);
        group->addAction(action);
        return action;
    };
    auto rows = new QActionGroup(menu);
    const bool compact = mArticles->rowStyle() == NewsArticleFilterModel::RowStyle::Compact;
    addChoice(rows, i18nc("@action:inmenu article rows with title and preview", "Default Rows"), !compact);
    QAction *compactRows = addChoice(rows, i18nc("@action:inmenu article rows with the title only", "Compact Rows"), compact);
    connect(rows, &QActionGroup::triggered, this, [this, compactRows, save](QAction *chosen) {
        const bool isCompact = chosen == compactRows;
        mArticles->setRowStyle(isCompact ? NewsArticleFilterModel::RowStyle::Compact : NewsArticleFilterModel::RowStyle::Default);
        // Compact rows stay on one line and elide; wrapping also lays the rows out again.
        mArticleList->setWordWrap(!isCompact);
        save("CompactRows", isCompact);
    });

    menu->addSeparator();
    auto order = new QActionGroup(menu);
    mNewestFirstAction = addChoice(order, i18nc("@action:inmenu sort order", "Newest First"), mDefaultNewestFirst);
    mOldestFirstAction = addChoice(order, i18nc("@action:inmenu sort order", "Oldest First"), !mDefaultNewestFirst);
    connect(order, &QActionGroup::triggered, this, [this, save](QAction *chosen) {
        const bool oldest = chosen == mOldestFirstAction;
        mDefaultNewestFirst = !oldest;
        save("OldestFirst", oldest);
        applyOrder();
    });

    menu->addSeparator();
    QAction *unreadOnly = menu->addAction(i18nc("@action:inmenu", "Unread Only"));
    unreadOnly->setCheckable(true);
    unreadOnly->setChecked(mArticles->unreadOnly());
    unreadOnly->setToolTip(i18nc("@info:tooltip", "Hide read articles in feeds, folders, and Starred"));
    connect(unreadOnly, &QAction::toggled, this, [this, save](bool checked) {
        mArticles->setUnreadOnly(checked);
        save("UnreadOnly", checked);
    });

    QAction *readOnScroll = menu->addAction(i18nc("@action:inmenu", "Mark Read When Scrolled Past"));
    readOnScroll->setCheckable(true);
    mMarkReadOnScroll = config.readEntry("MarkReadOnScroll", false);
    readOnScroll->setChecked(mMarkReadOnScroll);
    readOnScroll->setToolTip(i18nc("@info:tooltip", "Mark unread articles read as they scroll above the top of the list"));
    connect(readOnScroll, &QAction::toggled, this, [this, save](bool checked) {
        mMarkReadOnScroll = checked;
        save("MarkReadOnScroll", checked);
    });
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
    moreMenu->addAction(QIcon::fromTheme(u"folder-new-symbolic"_s), i18nc("@action:inmenu", "New Folder…"), this, [this]() {
        chooseSource(i18nc("@title:window", "New Folder"), true, [this](const Akonadi::Collection &root) {
            newFolder(root);
        });
    });
    moreMenu->addSeparator();
    moreMenu->addAction(QIcon::fromTheme(u"document-import-symbolic"_s), i18nc("@action:inmenu", "Import OPML…"), this, &NewsWorkspace::importOpml);
    moreMenu->addAction(QIcon::fromTheme(u"document-export-symbolic"_s), i18nc("@action:inmenu", "Export OPML…"), this, &NewsWorkspace::exportOpml);
    moreMenu->addSeparator();
    QAction *shortcutsAction = moreMenu->addAction(QIcon::fromTheme(u"configure-shortcuts-symbolic"_s),
                                                   i18nc("@action:inmenu", "Configure Shortcuts…"),
                                                   this,
                                                   &NewsWorkspace::configureShortcuts);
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
    mShortcuts->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mShortcuts, &QWidget::customContextMenuRequested, this, &NewsWorkspace::showPinnedFeedMenu);
    sourcesLayout->addWidget(mShortcuts);

    auto collections = new Akonadi::EntityMimeTypeFilterModel(this);
    collections->setSourceModel(mEntities);
    collections->addMimeTypeInclusionFilter(Akonadi::Collection::mimeType());
    collections->setHeaderGroup(Akonadi::EntityTreeModel::CollectionTreeHeaders);
    auto feedList = new FeedListModel(this);
    // Refresh the source rows when a resource goes offline, comes back, or changes status.
    const auto refreshSources = [feedList]() {
        if (const int rows = feedList->rowCount(); rows > 0) {
            Q_EMIT feedList->dataChanged(feedList->index(0, 0), feedList->index(rows - 1, 0));
        }
    };
    connect(Akonadi::AgentManager::self(), &Akonadi::AgentManager::instanceOnline, feedList, refreshSources);
    connect(Akonadi::AgentManager::self(), &Akonadi::AgentManager::instanceStatusChanged, feedList, refreshSources);
    feedList->setSourceModel(collections);

    mFeedTree = new QTreeView(sources);
    mFeedTree->setObjectName(u"newsFeeds"_s);
    mFeedTree->setAccessibleName(i18nc("@info accessible name", "Feeds"));
    mFeedTree->setHeaderHidden(true);
    mFeedTree->setFrameShape(QFrame::NoFrame);
    mFeedTree->setModel(feedList);
    mFeedTree->setExpandsOnDoubleClick(true);
    mFeedTree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mFeedTree, &QWidget::customContextMenuRequested, this, &NewsWorkspace::showFeedMenu);
    sourcesLayout->addWidget(mFeedTree, 1);
    // One source at a time under its header, as in Mail (#556).
    mAccordion = FeatureAccordion::install(mFeedTree, FeatureAccordion::Kind::Feeds, u"FeedAccordion"_s);
    moreMenu->insertAction(shortcutsAction, FeatureAccordion::toggleAction(mAccordion, FeatureAccordion::Kind::Feeds, this));
    moreMenu->insertSeparator(shortcutsAction);
    // The view's own model, which the accordion presents the feeds through.
    connect(mFeedTree->model(), &QAbstractItemModel::rowsInserted, mFeedTree, [this](const QModelIndex &parent) {
        mFeedTree->expand(parent);
    });
    // Pinned feeds follow renames, removals, and feeds appearing as the sources load.
    mPins = std::make_unique<NewsPins>(KSharedConfig::openConfig());
    connect(feedList, &QAbstractItemModel::rowsInserted, this, &NewsWorkspace::schedulePinnedFeedsUpdate);
    connect(feedList, &QAbstractItemModel::rowsRemoved, this, &NewsWorkspace::schedulePinnedFeedsUpdate);
    connect(feedList, &QAbstractItemModel::dataChanged, this, &NewsWorkspace::schedulePinnedFeedsUpdate);
    connect(feedList, &QAbstractItemModel::modelReset, this, &NewsWorkspace::schedulePinnedFeedsUpdate);

    connect(mShortcuts, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *current) {
        if (!current) {
            return;
        }
        mFeedTree->clearSelection();
        if (const int shortcut = current->data(Qt::UserRole).toInt(); shortcut >= 0) {
            showShortcut(static_cast<Shortcut>(shortcut));
            return;
        }
        // A pinned feed.
        mShownFeed = current->data(Qt::UserRole + 1).value<Akonadi::Collection::Id>();
        mArticles->setFeeds({mShownFeed});
        applyOrder();
        showCurrentArticle();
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
    mListOptionsButton = new QToolButton(articlePane);
    mListOptionsButton->setObjectName(u"newsListOptions"_s);
    mListOptionsButton->setIcon(QIcon::fromTheme(u"view-sort-symbolic"_s));
    mListOptionsButton->setText(i18nc("@action:button", "View"));
    mListOptionsButton->setToolTip(i18nc("@info:tooltip", "Row style, sort order, and unread articles only"));
    mListOptionsButton->setAutoRaise(true);
    mListOptionsButton->setPopupMode(QToolButton::InstantPopup);
    auto listOptions = new QMenu(mListOptionsButton);
    setupListOptions(listOptions);
    mListOptionsButton->setMenu(listOptions);
    listActions->addStretch(1);
    listActions->addWidget(mListOptionsButton);
    listActions->addWidget(mMarkAllReadButton);
    articleLayout->addLayout(listActions);
    mArticleList = new QListView(articlePane);
    articleLayout->addWidget(mArticleList, 1);
    mArticleList->setObjectName(u"newsArticles"_s);
    mArticleList->setAccessibleName(i18nc("@info accessible name", "Articles"));
    mArticleList->setModel(mArticles);
    mArticleList->setUniformItemSizes(false);
    mArticleList->setWordWrap(mArticles->rowStyle() == NewsArticleFilterModel::RowStyle::Default);
    mArticleList->setFrameShape(QFrame::NoFrame);
    connect(mArticleList->selectionModel(), &QItemSelectionModel::currentChanged, this, &NewsWorkspace::showCurrentArticle);
    connect(mArticleList->verticalScrollBar(), &QScrollBar::valueChanged, this, &NewsWorkspace::markScrolledPastRead);
    // Rows that come, go, or change order move under the list; only scrolling marks articles read.
    const auto takeListTop = [this]() {
        QTimer::singleShot(0, this, [this]() {
            const QModelIndex top = mArticleList->indexAt(QPoint(0, 0));
            mListTop = top.isValid() ? top.row() : -1;
        });
    };
    connect(mArticles, &QAbstractItemModel::modelReset, this, takeListTop);
    connect(mArticles, &QAbstractItemModel::rowsInserted, this, takeListTop);
    connect(mArticles, &QAbstractItemModel::rowsRemoved, this, takeListTop);
    connect(mArticles, &QAbstractItemModel::layoutChanged, this, takeListTop);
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

    // Sources > articles > reader, for Left and Right (roadmap M00 item 7).
    auto navigator = new KMail::ColumnNavigator(this);
    navigator->setColumns({
        {sources,
         [this]() {
             focusPrimaryColumn();
         }},
        // Enter on an article moves to the reader (#540); Space stays Read On.
        {articlePane,
         [this]() {
             mArticleList->setFocus(Qt::OtherFocusReason);
         },
         [this](QWidget *target) {
             if (target != mArticleList || !mArticleList->currentIndex().isValid()) {
                 return false;
             }
             mReader->setFocus(Qt::OtherFocusReason);
             return true;
         }},
        {readerPane,
         [this]() {
             mReader->setFocus(Qt::OtherFocusReason);
         }},
    });
    // Names for one column at a time, above the columns (#562).
    navigator->setTitles({i18nc("@title:column", "Feeds"), i18nc("@title:column", "Articles"), i18nc("@title:column", "Article")});
    layout->insertWidget(layout->indexOf(splitter), navigator->pathBar(this));

    setupActions();
    updateArticleActions();
}

void NewsWorkspace::setupActions()
{
    // The shortcuts work while News has focus, so they never reach Mail or another area.
    mActions = new KActionCollection(this, u"opus-mc-news"_s);
    mActions->setComponentDisplayName(i18nc("@title shortcut group", "News"));
    mActions->setConfigGroup(u"News Shortcuts"_s);
    const auto add = [this](const QString &name, const QString &text, const QString &icon, const QList<QKeySequence> &keys, auto slot) {
        QAction *action = mActions->addAction(name);
        action->setText(text);
        action->setIcon(QIcon::fromTheme(icon));
        action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        mActions->setDefaultShortcuts(action, keys);
        connect(action, &QAction::triggered, this, slot);
        addAction(action);
        return action;
    };
    add(u"news_next_article"_s, i18nc("@action", "Next Article"), u"go-down-symbolic"_s, {QKeySequence(Qt::Key_N)}, [this]() {
        stepArticle(1, false);
    });
    add(u"news_previous_article"_s, i18nc("@action", "Previous Article"), u"go-up-symbolic"_s, {QKeySequence(Qt::Key_P)}, [this]() {
        stepArticle(-1, false);
    });
    add(u"news_next_unread_article"_s,
        i18nc("@action", "Next Unread Article"),
        u"go-down-search-symbolic"_s,
        {QKeySequence(Qt::Key_Plus), QKeySequence(Qt::KeypadModifier | Qt::Key_Plus)},
        [this]() {
            stepArticle(1, true);
        });
    add(u"news_previous_unread_article"_s,
        i18nc("@action", "Previous Unread Article"),
        u"go-up-search-symbolic"_s,
        {QKeySequence(Qt::Key_Minus), QKeySequence(Qt::KeypadModifier | Qt::Key_Minus)},
        [this]() {
            stepArticle(-1, true);
        });
    add(u"news_next_feed"_s, i18nc("@action", "Next Feed"), u"go-next-symbolic"_s, {QKeySequence(Qt::Key_F)}, [this]() {
        stepFeed(1);
    });
    add(u"news_previous_feed"_s, i18nc("@action", "Previous Feed"), u"go-previous-symbolic"_s, {QKeySequence(Qt::Key_D)}, [this]() {
        stepFeed(-1);
    });
    add(u"news_star"_s, i18nc("@action", "Star"), u"starred-symbolic"_s, {QKeySequence(Qt::Key_S)}, [this]() {
        if (mStarButton->isEnabled()) {
            mStarButton->click();
        }
    });
    add(u"news_keep_unread"_s, i18nc("@action", "Keep Unread"), u"mail-mark-unread-symbolic"_s, {QKeySequence(Qt::Key_U)}, [this]() {
        if (mKeepUnreadButton->isEnabled()) {
            mKeepUnreadButton->click();
        }
    });
    add(u"news_open_in_browser"_s, i18nc("@action", "Open in Browser"), u"internet-services-symbolic"_s, {QKeySequence(Qt::Key_O)}, [this]() {
        if (mOpenButton->isEnabled()) {
            openCurrentInBrowser();
        }
    });
    add(u"news_mark_all_read"_s, i18nc("@action", "Mark All Read"), u"mail-mark-read-symbolic"_s, {QKeySequence(Qt::SHIFT | Qt::Key_A)}, [this]() {
        if (mMarkAllReadButton->isEnabled()) {
            markShownRead();
        }
    });
    add(u"news_update"_s, i18nc("@action", "Update Feeds"), u"view-refresh-symbolic"_s, {QKeySequence(Qt::Key_F5)}, [this]() {
        updateFeeds();
    });
    // Space reads on only in the article list and the reader, so it still presses a focused button.
    QAction *readOnAction = add(u"news_read_on"_s, i18nc("@action", "Read On"), u"go-down-skip-symbolic"_s, {QKeySequence(Qt::Key_Space)}, [this]() {
        readOn();
    });
    removeAction(readOnAction);
    readOnAction->setShortcutContext(Qt::WidgetShortcut);
    mArticleList->addAction(readOnAction);
    mReader->addAction(readOnAction);
    mActions->readSettings();
}

KActionCollection *NewsWorkspace::actionCollection() const
{
    return mActions;
}

void NewsWorkspace::stepArticle(int step, bool unreadOnly)
{
    const QModelIndex current = mArticleList->currentIndex();
    const int row = NewsNavigation::nextRow(mArticles, current.isValid() ? current.row() : -1, step, [this, unreadOnly](const QModelIndex &index) {
        return !unreadOnly || !NewsArticleFilterModel::isRead(mArticles->item(index));
    });
    if (row < 0) {
        return;
    }
    const QModelIndex next = mArticles->index(row, 0);
    mArticleList->setCurrentIndex(next);
    mArticleList->scrollTo(next);
}

void NewsWorkspace::stepFeed(int step)
{
    const QModelIndex next = NewsNavigation::nextInTree(mFeedTree->model(), mFeedTree->currentIndex(), step, isFeed);
    if (!next.isValid()) {
        return;
    }
    mFeedTree->setCurrentIndex(next);
    mFeedTree->scrollTo(next);
}

void NewsWorkspace::readOn()
{
    QScrollBar *bar = mReader->verticalScrollBar();
    if (mShownItem >= 0 && bar->value() < bar->maximum()) {
        bar->triggerAction(QAbstractSlider::SliderPageStepAdd);
        return;
    }
    stepArticle(1, true);
}

void NewsWorkspace::markScrolledPastRead()
{
    const QModelIndex top = mArticleList->indexAt(QPoint(0, 0));
    const int row = top.isValid() ? top.row() : -1;
    const int previous = std::exchange(mListTop, row);
    if (!mMarkReadOnScroll) {
        return;
    }
    Akonadi::Item::List unread;
    const QList<int> rows = NewsNavigation::scrolledPast(previous, row);
    for (const int passed : rows) {
        const Akonadi::Item item = mArticles->item(mArticles->index(passed, 0));
        if (item.isValid() && !NewsArticleFilterModel::isRead(item)) {
            // Listed until another list is chosen, so the rows do not move under the reader.
            mArticles->keepVisible(item.id());
            unread.append(item);
        }
    }
    markRead(unread);
}

void NewsWorkspace::configureShortcuts()
{
    auto dialog = new KShortcutsDialog(KShortcutsEditor::AllActions, KShortcutsEditor::LetterShortcutsAllowed, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->addCollection(mActions, i18nc("@title shortcut group", "News"));
    // Saves to the collection's group when accepted.
    dialog->configure(true);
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

void NewsWorkspace::schedulePinnedFeedsUpdate()
{
    if (!mPinnedFeedsUpdateScheduled) {
        mPinnedFeedsUpdateScheduled = true;
        QTimer::singleShot(0, this, &NewsWorkspace::updatePinnedFeeds);
    }
}

void NewsWorkspace::updatePinnedFeeds()
{
    mPinnedFeedsUpdateScheduled = false;
    QListWidgetItem *current = mShortcuts->currentItem();
    const QVariant currentFeed = current && current->data(Qt::UserRole).toInt() < 0 ? current->data(Qt::UserRole + 1) : QVariant();
    const QSignalBlocker blocker(mShortcuts);
    // All Unread and Starred stay; the pinned feeds follow them.
    while (mShortcuts->count() > 2) {
        delete mShortcuts->takeItem(2);
    }
    const QList<Akonadi::Collection::Id> pinned = mPins->feeds();
    for (const Akonadi::Collection::Id id : pinned) {
        // A feed that is not listed yet, for example while its source loads, keeps its pin.
        const QModelIndex index = NewsSources::indexOf(mFeedTree->model(), id);
        if (!index.isValid()) {
            continue;
        }
        auto item = new QListWidgetItem(QIcon::fromTheme(u"pin-symbolic"_s), NewsSources::collectionAt(index).displayName(), mShortcuts);
        item->setData(Qt::UserRole, -1);
        item->setData(Qt::UserRole + 1, QVariant::fromValue(id));
        item->setToolTip(i18nc("@info:tooltip", "Pinned feed"));
        if (currentFeed.isValid() && currentFeed.value<Akonadi::Collection::Id>() == id) {
            mShortcuts->setCurrentItem(item);
        }
    }
    mShortcuts->setFixedHeight(mShortcuts->sizeHintForRow(0) * mShortcuts->count() + 2 * mShortcuts->frameWidth());
}

void NewsWorkspace::showPinnedFeedMenu(const QPoint &position)
{
    QListWidgetItem *item = mShortcuts->itemAt(position);
    if (!item || item->data(Qt::UserRole).toInt() >= 0) {
        return;
    }
    const auto id = item->data(Qt::UserRole + 1).value<Akonadi::Collection::Id>();
    QMenu menu(this);
    menu.addAction(QIcon::fromTheme(u"window-unpin-symbolic"_s), i18nc("@action:inmenu", "Unpin"), this, [this, id]() {
        mPins->setPinned(id, false);
        updatePinnedFeeds();
    });
    menu.exec(mShortcuts->viewport()->mapToGlobal(position));
}

void NewsWorkspace::showShortcut(Shortcut shortcut)
{
    mShownFeed = -1;
    applyOrder();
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
    const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    mShownFeed = collection.hasAttribute<FeedAttribute>() ? collection.id() : -1;
    mArticles->setFeeds(feeds);
    applyOrder();
    showCurrentArticle();
}

void NewsWorkspace::applyOrder()
{
    std::optional<bool> own;
    if (mShownFeed >= 0 && mEntities) {
        const QModelIndex index = Akonadi::EntityTreeModel::modelIndexForCollection(mEntities, Akonadi::Collection(mShownFeed));
        const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        if (const auto *attribute = collection.attribute<FeedAttribute>()) {
            switch (attribute->settings().order) {
            case OpusMC::Feeds::FeedOrder::NewestFirst:
                own = true;
                break;
            case OpusMC::Feeds::FeedOrder::OldestFirst:
                own = false;
                break;
            case OpusMC::Feeds::FeedOrder::Default:
                break;
            }
        }
    }
    const bool newest = own.value_or(mDefaultNewestFirst);
    if (mArticles->newestFirst() != newest) {
        mArticles->setNewestFirst(newest);
    }
    if (mNewestFirstAction && mOldestFirstAction) {
        const QString why = own ? i18nc("@info:tooltip", "This feed has its own order; change it in its Feed Settings") : QString();
        for (QAction *action : {mNewestFirstAction, mOldestFirstAction}) {
            action->setEnabled(!own);
            action->setToolTip(why);
        }
        (newest ? mNewestFirstAction : mOldestFirstAction)->setChecked(true);
    }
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
        // The feed's own setting decides whether its downloaded pages are shown (#460).
        const Akonadi::Collection feed = NewsSources::collectionAt(NewsSources::indexOf(mFeedTree->model(), item.parentCollection().id()));
        const auto *attribute = feed.attribute<FeedAttribute>();
        mReader->showArticle(*article, current.data(NewsArticleFilterModel::FeedTitleRole).toString(), attribute && attribute->settings().fullText);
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
    if (!NewsSources::subscribeDestinations(mFeedTree->model()).isEmpty() || mRoot.isValid()) {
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
    QList<NewsSources::Destination> destinations = NewsSources::subscribeDestinations(mFeedTree->model());
    if (destinations.isEmpty() && mRoot.isValid()) {
        // Local Feeds before its first update, when the tree does not show it yet.
        destinations.append({mRoot, mRoot.displayName()});
    }
    if (destinations.isEmpty()) {
        showError(i18nc("@info", "No news source accepts new feeds."));
        return;
    }
    QStringList labels;
    for (const NewsSources::Destination &destination : std::as_const(destinations)) {
        labels.append(destination.label);
    }
    NewsSubscribeDialog dialog(labels, {}, this);
    // Start in the source or folder chosen in the tree, when it accepts feeds.
    const Akonadi::Collection::Id selected = NewsSources::collectionAt(mFeedTree->currentIndex()).id();
    for (qsizetype i = 0; i < destinations.size(); ++i) {
        if (destinations.at(i).collection.id() == selected) {
            dialog.findChild<QComboBox *>()->setCurrentIndex(int(i));
        }
    }
    if (dialog.exec() != QDialog::Accepted || !dialog.feedAddress().isValid() || dialog.location() < 0) {
        return;
    }
    Akonadi::Collection feed;
    feed.setParentCollection(destinations.at(dialog.location()).collection);
    feed.setName(dialog.feedName());
    feed.setContentMimeTypes({QString(OpusMC::Feeds::articleMimeType)});
    const OpusMC::Feeds::Credentials credentials = dialog.credentials();
    feed.addAttribute(new FeedAttribute(dialog.feedAddress(), {}, credentials.user));
    const auto create = [this, feed]() {
        auto job = new Akonadi::CollectionCreateJob(feed, this);
        connect(job, &KJob::result, this, [this, job]() {
            if (job->error()) {
                showError(i18nc("@info %1 is the error message", "Cannot add the feed: %1", job->errorString()));
            }
        });
    };
    if (credentials.isEmpty()) {
        create();
        return;
    }
    // The password goes to the keychain first, so the first update finds it.
    OpusMC::Feeds::FeedCredentials::writePassword(dialog.feedAddress(), credentials.password, this, [this, create](bool stored, const QString &error) {
        if (!stored) {
            showError(
                i18nc("@info %1 is the keychain's reason", "The feed was not added, because its password cannot be kept in the system keychain: %1", error));
            return;
        }
        create();
    });
}

void NewsWorkspace::setFeedUser(const Akonadi::Collection &collection, const QString &user)
{
    const auto *attribute = collection.attribute<FeedAttribute>();
    if (!attribute) {
        return;
    }
    if (user == attribute->user()) {
        // Same user name, new password: nothing to save, just try again.
        Akonadi::AgentManager::self()->synchronizeCollection(collection);
        return;
    }
    Akonadi::Collection changed(collection.id());
    changed.addAttribute(new FeedAttribute(attribute->address(), attribute->status(), user, attribute->settings()));
    auto job = new Akonadi::CollectionModifyJob(changed, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot save the feed's user name: %1", job->errorString()));
        }
    });
}

void NewsWorkspace::editFeedSettings(const Akonadi::Collection &collection)
{
    const auto *attribute = collection.attribute<FeedAttribute>();
    if (!attribute) {
        return;
    }
    const OpusMC::Feeds::FeedSettings current = attribute->settings();

    QDialog dialog(this);
    dialog.setWindowTitle(i18nc("@title:window %1 is a feed name", "Settings for %1", collection.displayName()));
    auto layout = new QVBoxLayout(&dialog);
    auto updates = new QCheckBox(i18nc("@option:check", "&Update this feed"), &dialog);
    updates->setObjectName(u"feedUpdates"_s);
    updates->setChecked(current.updates);
    updates->setToolTip(i18nc("@info:tooltip", "When off, the feed keeps its articles but is not downloaded"));
    layout->addWidget(updates);
    auto fullText = new QCheckBox(i18nc("@option:check", "Show the &full article from its web page"), &dialog);
    fullText->setObjectName(u"feedFullText"_s);
    fullText->setChecked(current.fullText);
    fullText->setToolTip(i18nc("@info:tooltip",
                               "Each update downloads the pages of new articles and keeps their main text for reading offline. Remote images "
                               "and other content stay blocked."));
    layout->addWidget(fullText);
    auto unreadAgain = new QCheckBox(i18nc("@option:check", "Mark changed articles &unread again"), &dialog);
    unreadAgain->setObjectName(u"feedUpdatedUnread"_s);
    unreadAgain->setChecked(current.updatedBecomesUnread);
    layout->addWidget(unreadAgain);
    auto ageRow = new QHBoxLayout;
    auto age = new QSpinBox(&dialog);
    age->setObjectName(u"feedMarkReadAfterDays"_s);
    age->setRange(0, 3650);
    age->setValue(current.markReadAfterDays);
    age->setSpecialValueText(i18nc("@item:inrange no age limit", "Never"));
    age->setSuffix(i18nc("@item:inrange spin box suffix", " days"));
    auto ageLabel = new QLabel(i18nc("@label:spinbox", "Mark new articles read when older than:"), &dialog);
    ageLabel->setBuddy(age);
    ageRow->addWidget(ageLabel);
    ageRow->addWidget(age);
    ageRow->addStretch(1);
    layout->addLayout(ageRow);
    auto orderRow = new QHBoxLayout;
    auto order = new QComboBox(&dialog);
    order->setObjectName(u"feedOrder"_s);
    order->addItem(i18nc("@item:inlistbox article order", "As in the View menu"), int(OpusMC::Feeds::FeedOrder::Default));
    order->addItem(i18nc("@item:inlistbox article order", "Newest first"), int(OpusMC::Feeds::FeedOrder::NewestFirst));
    order->addItem(i18nc("@item:inlistbox article order", "Oldest first"), int(OpusMC::Feeds::FeedOrder::OldestFirst));
    order->setCurrentIndex(order->findData(int(current.order)));
    auto orderLabel = new QLabel(i18nc("@label:listbox", "Article &order:"), &dialog);
    orderLabel->setBuddy(order);
    orderRow->addWidget(orderLabel);
    orderRow->addWidget(order);
    orderRow->addStretch(1);
    layout->addLayout(orderRow);
    auto filtersLabel = new QLabel(
        i18nc("@label:textbox", "&Filters, one per line. New articles whose title, text, or address contains one arrive read and are shown as filtered:"),
        &dialog);
    filtersLabel->setWordWrap(true);
    auto filters = new QPlainTextEdit(current.filters.join(u'\n'), &dialog);
    filters->setObjectName(u"feedFilters"_s);
    filtersLabel->setBuddy(filters);
    layout->addWidget(filtersLabel);
    layout->addWidget(filters, 1);
    auto note =
        new QLabel(i18nc("@info", "The order applies at once. Other changes apply to the next updates; articles already here keep their state."), &dialog);
    note->setWordWrap(true);
    layout->addWidget(note);
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    OpusMC::Feeds::FeedSettings chosen;
    chosen.updates = updates->isChecked();
    chosen.updatedBecomesUnread = unreadAgain->isChecked();
    chosen.markReadAfterDays = age->value();
    chosen.order = static_cast<OpusMC::Feeds::FeedOrder>(order->currentData().toInt());
    chosen.fullText = fullText->isChecked();
    const QStringList lines = filters->toPlainText().split(u'\n');
    for (const QString &line : lines) {
        if (const QString word = line.trimmed(); !word.isEmpty() && !chosen.filters.contains(word)) {
            chosen.filters.append(word);
        }
    }
    if (chosen == current) {
        return;
    }
    Akonadi::Collection changed(collection.id());
    changed.addAttribute(new FeedAttribute(attribute->address(), attribute->status(), attribute->user(), chosen));
    auto job = new Akonadi::CollectionModifyJob(changed, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot save the feed's settings: %1", job->errorString()));
        }
    });
}

void NewsWorkspace::editCredentials(const Akonadi::Collection &collection)
{
    const auto *attribute = collection.attribute<FeedAttribute>();
    if (!attribute) {
        return;
    }
    const QUrl address = attribute->address();
    const QString currentUser = attribute->user();

    QDialog dialog(this);
    dialog.setWindowTitle(i18nc("@title:window %1 is a feed name", "Credentials for %1", collection.displayName()));
    auto layout = new QVBoxLayout(&dialog);
    auto note = new QLabel(i18nc("@info", "The password is kept in the system keychain and only sent over a secure connection."), &dialog);
    note->setWordWrap(true);
    layout->addWidget(note);
    auto form = new QFormLayout;
    auto user = new QLineEdit(currentUser, &dialog);
    user->setObjectName(u"credentialsUser"_s);
    auto password = new QLineEdit(&dialog);
    password->setObjectName(u"credentialsPassword"_s);
    password->setEchoMode(QLineEdit::Password);
    if (!currentUser.isEmpty()) {
        password->setPlaceholderText(i18nc("@info:placeholder", "Unchanged"));
    }
    form->addRow(i18nc("@label:textbox", "&User name:"), user);
    form->addRow(i18nc("@label:textbox", "&Password:"), password);
    layout->addLayout(form);
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    QPushButton *remove = buttons->addButton(i18nc("@action:button", "Remove Credentials"), QDialogButtonBox::DestructiveRole);
    remove->setEnabled(!currentUser.isEmpty());
    bool removing = false;
    connect(remove, &QPushButton::clicked, &dialog, [&dialog, &removing]() {
        removing = true;
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QString newUser = user->text().trimmed();
    if (removing || newUser.isEmpty()) {
        OpusMC::Feeds::FeedCredentials::removePassword(address);
        setFeedUser(collection, QString());
        return;
    }
    if (password->text().isEmpty()) {
        if (newUser != currentUser) {
            // A new user name needs its own password.
            showError(i18nc("@info", "Enter the password for %1.", newUser));
        }
        return;
    }
    OpusMC::Feeds::FeedCredentials::writePassword(address, password->text(), this, [this, collection, newUser](bool stored, const QString &error) {
        if (!stored) {
            showError(i18nc("@info %1 is the keychain's reason", "The password cannot be kept in the system keychain: %1", error));
            return;
        }
        setFeedUser(collection, newUser);
    });
}

void NewsWorkspace::chooseSource(const QString &title, bool forChanges, const std::function<void(const Akonadi::Collection &)> &then)
{
    Akonadi::Collection::List roots;
    const Akonadi::Collection::List all = NewsSources::sources(mFeedTree->model());
    for (const Akonadi::Collection &root : all) {
        if (!forChanges || NewsSources::canCreateIn(root)) {
            roots.append(root);
        }
    }
    if (roots.isEmpty()) {
        if (mRoot.isValid()) {
            then(mRoot);
        } else if (mInstance.isValid()) {
            fetchRootCollection([this, then]() {
                then(mRoot);
            });
        } else {
            showError(i18nc("@info", "There is no news source yet."));
        }
        return;
    }
    if (roots.size() == 1) {
        then(roots.constFirst());
        return;
    }
    QStringList names;
    for (const Akonadi::Collection &root : std::as_const(roots)) {
        names.append(root.displayName());
    }
    bool accepted = false;
    const QString chosen = QInputDialog::getItem(this, title, i18nc("@label:listbox", "News source:"), names, 0, false, &accepted);
    if (accepted) {
        then(roots.at(names.indexOf(chosen)));
    }
}

void NewsWorkspace::showFeedMenu(const QPoint &position)
{
    const QModelIndex index = mFeedTree->indexAt(position);
    const Akonadi::Collection collection = NewsSources::collectionAt(index);
    const bool feed = NewsSources::isFeed(collection);
    const Akonadi::Collection source = NewsSources::collectionAt(NewsSources::sourceOf(index));

    QMenu menu(this);
    if (index.isValid()) {
        menu.addAction(QIcon::fromTheme(u"mail-mark-read-symbolic"_s), i18nc("@action:inmenu", "Mark All Read"), this, [this, index]() {
            QSet<Akonadi::Collection::Id> feeds;
            collectFeeds(index.model(), index, feeds);
            markFeedsRead(feeds);
        });
        menu.addAction(QIcon::fromTheme(u"view-refresh-symbolic"_s), i18nc("@action:inmenu", "Update"), this, [collection, feed]() {
            if (feed) {
                Akonadi::AgentManager::self()->synchronizeCollection(collection);
            } else {
                Akonadi::AgentManager::self()->instance(collection.resource()).synchronize();
            }
        });
    }
    menu.addSeparator();
    menu.addAction(QIcon::fromTheme(u"list-add-symbolic"_s), i18nc("@action:inmenu", "Add Feed…"), this, &NewsWorkspace::addFeed);
    if (!index.isValid() || NewsSources::canCreateIn(source)) {
        menu.addAction(QIcon::fromTheme(u"folder-new-symbolic"_s), i18nc("@action:inmenu", "New Folder…"), this, [this, index, source]() {
            if (index.isValid()) {
                newFolder(source);
            } else {
                chooseSource(i18nc("@title:window", "New Folder"), true, [this](const Akonadi::Collection &root) {
                    newFolder(root);
                });
            }
        });
    }
    if (const auto *attribute = collection.attribute<FeedAttribute>()) {
        // Only web addresses are handed to the browser.
        const auto isWeb = [](const QUrl &url) {
            return url.isValid() && (url.scheme() == "https"_L1 || url.scheme() == "http"_L1);
        };
        const QUrl site = attribute->status().site;
        if (isWeb(site)) {
            menu.addAction(QIcon::fromTheme(u"internet-services-symbolic"_s), i18nc("@action:inmenu", "Open Website"), this, [site]() {
                QDesktopServices::openUrl(site);
            });
        }
        const QUrl address = attribute->address();
        if (isWeb(address)) {
            menu.addAction(QIcon::fromTheme(u"application-rss+xml-symbolic"_s), i18nc("@action:inmenu", "Open Feed Address"), this, [address]() {
                QDesktopServices::openUrl(address);
            });
        }
    }
    if (feed) {
        const bool pinned = mPins->isPinned(collection.id());
        menu.addAction(QIcon::fromTheme(pinned ? u"window-unpin-symbolic"_s : u"pin-symbolic"_s),
                       pinned ? i18nc("@action:inmenu", "Unpin") : i18nc("@action:inmenu", "Pin to Top"),
                       this,
                       [this, collection, pinned]() {
                           mPins->setPinned(collection.id(), !pinned);
                           updatePinnedFeeds();
                       });
    }
    if (feed && mRoot.isValid() && collection.resource() == mRoot.resource()) {
        // Server accounts such as Nextcloud News fetch feeds themselves.
        menu.addAction(QIcon::fromTheme(u"lock-symbolic"_s), i18nc("@action:inmenu", "Credentials…"), this, [this, collection]() {
            editCredentials(collection);
        });
        menu.addAction(QIcon::fromTheme(u"configure-symbolic"_s), i18nc("@action:inmenu", "Feed Settings…"), this, [this, collection]() {
            editFeedSettings(collection);
        });
    }
    if (NewsSources::canRename(collection)) {
        menu.addSeparator();
        menu.addAction(QIcon::fromTheme(u"edit-rename-symbolic"_s), i18nc("@action:inmenu", "Rename…"), this, [this, collection]() {
            renameCollection(collection);
        });
    }
    const QList<NewsSources::Destination> destinations = NewsSources::moveDestinations(index);
    const QList<NewsSources::Destination> elsewhere = NewsSources::transferDestinations(index);
    // Leaving a source unsubscribes there, so it needs the right to delete the feed.
    const bool canLeave = NewsSources::canDelete(collection);
    if (!destinations.isEmpty() || (canLeave && !elsewhere.isEmpty())) {
        QMenu *move = menu.addMenu(QIcon::fromTheme(u"go-jump-symbolic"_s), i18nc("@action:inmenu", "Move To"));
        for (const NewsSources::Destination &destination : destinations) {
            const Akonadi::Collection target = destination.collection;
            move->addAction(QIcon::fromTheme(u"folder-symbolic"_s), destination.label, this, [this, collection, target]() {
                moveFeed(collection, target);
            });
        }
        if (canLeave) {
            move->addSeparator();
            for (const NewsSources::Destination &destination : elsewhere) {
                const Akonadi::Collection target = destination.collection;
                const QString label = destination.label;
                move->addAction(QIcon::fromTheme(u"folder-cloud-symbolic"_s), label, this, [this, collection, target, label]() {
                    transferFeed(collection, target, label, true);
                });
            }
        }
    }
    if (!elsewhere.isEmpty()) {
        QMenu *copy = menu.addMenu(QIcon::fromTheme(u"edit-copy-symbolic"_s), i18nc("@action:inmenu", "Copy To"));
        for (const NewsSources::Destination &destination : elsewhere) {
            const Akonadi::Collection target = destination.collection;
            const QString label = destination.label;
            copy->addAction(QIcon::fromTheme(u"folder-cloud-symbolic"_s), label, this, [this, collection, target, label]() {
                transferFeed(collection, target, label, false);
            });
        }
    }
    if (NewsSources::canDelete(collection)) {
        menu.addAction(QIcon::fromTheme(u"edit-delete-symbolic"_s), i18nc("@action:inmenu", "Delete…"), this, [this, collection]() {
            deleteCollection(collection);
        });
    }
    menu.exec(mFeedTree->viewport()->mapToGlobal(position));
}

void NewsWorkspace::newFolder(const Akonadi::Collection &source)
{
    bool accepted = false;
    const QString name =
        QInputDialog::getText(this, i18nc("@title:window", "New Folder"), i18nc("@label:textbox", "Folder name:"), QLineEdit::Normal, {}, &accepted).trimmed();
    if (!accepted || name.isEmpty()) {
        return;
    }
    Akonadi::Collection folder;
    folder.setParentCollection(source);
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

void NewsWorkspace::transferFeed(const Akonadi::Collection &feed, const Akonadi::Collection &destination, const QString &destinationName, bool move)
{
    const auto *attribute = feed.attribute<FeedAttribute>();
    if (!attribute) {
        return;
    }
    QString question = move ? i18nc("@info %1 is a feed name, %2 a news source",
                                    "Move %1 to %2? %2 subscribes to the feed and downloads its articles. Once it accepts the feed, %1 is "
                                    "unsubscribed here, and its articles here, including starred ones, are deleted.",
                                    feed.displayName(),
                                    destinationName)
                            : i18nc("@info %1 is a feed name, %2 a news source",
                                    "Copy %1 to %2? %2 subscribes to the same feed and downloads its own articles; read and starred articles here "
                                    "are not copied.",
                                    feed.displayName(),
                                    destinationName);
    if (!attribute->user().isEmpty()) {
        question += u' ' + i18nc("@info", "The feed's user name and password stay here, so the other source may not be able to read the feed.");
    }
    const KGuiItem confirm =
        move ? KGuiItem(i18nc("@action:button", "Move"), u"go-jump-symbolic"_s) : KGuiItem(i18nc("@action:button", "Copy"), u"edit-copy-symbolic"_s);
    if (KMessageBox::warningContinueCancel(this, question, move ? i18nc("@title:window", "Move Feed") : i18nc("@title:window", "Copy Feed"), confirm)
        != KMessageBox::Continue) {
        return;
    }

    // Sibling collections need different names.
    QSet<QString> taken;
    const QModelIndex parent = NewsSources::indexOf(mFeedTree->model(), destination.id());
    for (int row = 0, count = mFeedTree->model()->rowCount(parent); row < count; ++row) {
        taken.insert(NewsSources::collectionAt(mFeedTree->model()->index(row, 0, parent)).name());
    }
    Akonadi::Collection added;
    added.setParentCollection(destination);
    added.setName(uniqueName(feed.name(), taken));
    added.setContentMimeTypes({QString(OpusMC::Feeds::articleMimeType)});
    added.addAttribute(new FeedAttribute(attribute->address()));
    auto job = new Akonadi::CollectionCreateJob(added, this);
    connect(job, &KJob::result, this, [this, job, feed, move]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot subscribe to the feed there: %1", job->errorString()));
            return;
        }
        if (!move) {
            return;
        }
        // Offline, the move finishes when the destination is back and accepts the feed.
        const Akonadi::Collection created = job->collection();
        mPendingMoves.insert(created.id(), feed);
        // The destination may have accepted it before this was recorded.
        auto fetch = new Akonadi::CollectionFetchJob(created, Akonadi::CollectionFetchJob::Base, this);
        connect(fetch, &KJob::result, this, [this, fetch]() {
            if (!fetch->error() && !fetch->collections().isEmpty()) {
                finishMove(fetch->collections().constFirst());
            }
        });
    });
}

void NewsWorkspace::finishMove(const Akonadi::Collection &added)
{
    if (added.remoteId().isEmpty() || !mPendingMoves.contains(added.id())) {
        return;
    }
    auto job = new Akonadi::CollectionDeleteJob(mPendingMoves.take(added.id()), this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "The feed was added, but cannot be unsubscribed here: %1", job->errorString()));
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
    chooseSource(i18nc("@title:window", "Import Feeds"), true, [this, document](const Akonadi::Collection &root) {
        importDocument(*document, root);
    });
}

void NewsWorkspace::importDocument(const OpmlDocument &document, const Akonadi::Collection &root)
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
    const auto subscribeFeeds = [this, state, document, showSummary, root]() {
        auto fetch = new Akonadi::CollectionFetchJob(root, Akonadi::CollectionFetchJob::Recursive, this);
        fetch->fetchScope().fetchAttribute<FeedAttribute>();
        connect(fetch, &KJob::result, this, [this, fetch, state, document, showSummary, root]() {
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
                } else if (collection.parentCollection().id() == root.id()) {
                    folderByName.insert(collection.name(), collection);
                }
            }
            for (const OpmlFeed &entry : document.feeds) {
                if (subscribed.contains(entry.address)) {
                    ++state->existing;
                    continue;
                }
                const Akonadi::Collection parent = entry.folder.isEmpty() ? root : folderByName.value(entry.folder, root);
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
    const Akonadi::Collection::List current = NewsSources::folders(NewsSources::indexOf(mFeedTree->model(), root.id()));
    for (const Akonadi::Collection &folder : current) {
        existingFolders.insert(folder.name());
    }
    auto folderJobs = std::make_shared<int>(0);
    for (const QString &name : document.folders) {
        if (existingFolders.contains(name)) {
            continue;
        }
        Akonadi::Collection folder;
        folder.setParentCollection(root);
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
    chooseSource(i18nc("@title:window", "Export Feeds"), false, [this](const Akonadi::Collection &source) {
        exportSource(source);
    });
}

void NewsWorkspace::exportSource(const Akonadi::Collection &source)
{
    OpmlDocument document;
    document.title = source.displayName();
    const QAbstractItemModel *model = mFeedTree->model();
    const QModelIndex root = NewsSources::indexOf(model, source.id());
    const auto addFeeds = [&document, model](const QModelIndex &parent, const QString &folder) {
        for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
            const Akonadi::Collection collection = NewsSources::collectionAt(model->index(row, 0, parent));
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
                const QString folder = NewsSources::collectionAt(index).name();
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
    // Every source the tree shows, such as Local Feeds and a Nextcloud News account.
    QSet<QString> resources;
    const Akonadi::Collection::List roots = NewsSources::sources(mFeedTree->model());
    for (const Akonadi::Collection &root : roots) {
        resources.insert(root.resource());
    }
    if (mInstance.isValid()) {
        resources.insert(mInstance.identifier());
    }
    for (const QString &resource : std::as_const(resources)) {
        Akonadi::AgentManager::self()->instance(resource).synchronize();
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
