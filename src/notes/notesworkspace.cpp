/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notesworkspace.h"
#include "accounts/accountnames.h"
#include "accounts/localfirstproxymodel.h"
#include "features/featureregistry.h"
#include "noteattachments.h"
#include "notefiles.h"
#include "notejournal.h"
#include "notelinks.h"
#include "notelistmodel.h"
#include "notepreview.h"
#include "notetags.h"
#include "widgets/columnnavigator.h"
#include "widgets/featureaccordion.h"
#include "widgets/pinnedviews.h"

#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/EntityMimeTypeFilterModel>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/ItemCreateJob>
#include <Akonadi/ItemDeleteJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <Akonadi/Monitor>
#include <Akonadi/SelectionProxyModel>
#include <Akonadi/ServerManager>

#include <KConfigGroup>
#include <KDescendantsProxyModel>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KSharedConfig>
#include <KStandardGuiItem>

#include <QActionGroup>
#include <QApplication>
#include <QButtonGroup>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDesktopServices>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSet>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QTextBlock>
#include <QTextCursor>
#include <QToolButton>
#include <QTreeView>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>
#include <utility>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
/** The pinned views above the note folders (#568). */
constexpr int notesPinnedAll = 0;
constexpr int notesPinnedFavorites = 1;
constexpr int notesPinnedRecent = 2;
constexpr int notesPinnedJournal = 3;
constexpr auto resourceType = "akonadi_opusmc_markdown_notes_resource"_L1;

QDBusMessage notesCall(const QString &identifier, const QString &method)
{
    return QDBusMessage::createMethodCall(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier),
                                          u"/MarkdownNotes"_s,
                                          u"org.kde.opusmc.MarkdownNotes"_s,
                                          method);
}

/** Paints a note's source at the row's trailing edge, dimmed, after its title (#613). */
class NoteSourceDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const QString source = index.data(NoteListModel::SourceRole).toString();
        if (source.isEmpty()) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        const QWidget *widget = opt.widget;
        QStyle *style = widget ? widget->style() : QApplication::style();
        const QRect textRect = style->subElementRect(QStyle::SE_ItemViewItemText, &opt, widget);
        const int gap = 2 * opt.fontMetrics.averageCharWidth();
        const int sourceWidth = std::min(opt.fontMetrics.horizontalAdvance(source) + gap, textRect.width() / 2);
        // The title gives way to the source.
        opt.text = opt.fontMetrics.elidedText(opt.text, opt.textElideMode, textRect.width() - sourceWidth);
        style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, widget);

        QRect sourceRect = textRect;
        if (opt.direction == Qt::RightToLeft) {
            sourceRect.setRight(sourceRect.left() + sourceWidth - gap / 2);
        } else {
            sourceRect.setLeft(sourceRect.right() - sourceWidth + gap / 2);
        }
        painter->save();
        const bool selected = opt.state & QStyle::State_Selected;
        QColor color = opt.palette.color(selected ? QPalette::HighlightedText : QPalette::Text);
        color.setAlphaF(0.6);
        painter->setPen(color);
        painter->setFont(opt.font);
        painter->drawText(sourceRect, Qt::AlignVCenter | Qt::AlignTrailing, opt.fontMetrics.elidedText(source, Qt::ElideRight, sourceRect.width()));
        painter->restore();
    }
};

/** The name of the account a note folder belongs to, such as Local Notes. */
QString sourceName(const Akonadi::Collection &folder)
{
    return folder.resource().isEmpty() ? QString() : AccountNames::name(folder.resource());
}
}

NotesWorkspace::NotesWorkspace(QWidget *parent)
    : QWidget(parent)
    , mMonitor(new Akonadi::Monitor(this))
    , mFolderView(new QTreeView(this))
    , mSearch(new QLineEdit(this))
    , mNoteView(new QListView(this))
    , mEditor(new QPlainTextEdit(this))
    , mPreview(new NotePreview(this))
    , mModes(new QButtonGroup(this))
    , mStatus(new QLabel(this))
    , mNewButton(new QPushButton(QIcon::fromTheme(u"document-new-symbolic"_s), i18nc("@action:button", "New Note"), this))
    , mDeleteButton(new QPushButton(QIcon::fromTheme(u"edit-delete-symbolic"_s), i18nc("@action:button", "Delete…"), this))
    , mFolderButton(new QPushButton(QIcon::fromTheme(u"folder-open-symbolic"_s), i18nc("@action:button", "Folder…"), this))
    , mMessage(new KMessageWidget(this))
{
    setObjectName(u"notesWorkspace"_s);
    mMonitor->setObjectName(u"notesWorkspaceMonitor"_s);
    mMonitor->setMimeTypeMonitored(QString(OpusMC::Notes::noteMimeType));
    mMonitor->fetchCollection(true);
    mMonitor->itemFetchScope().fetchFullPayload(true);
    connect(mMonitor, &Akonadi::Monitor::itemChanged, this, &NotesWorkspace::noteChanged);
    mEntities = new Akonadi::EntityTreeModel(mMonitor, this);

    auto folders = new Akonadi::EntityMimeTypeFilterModel(this);
    folders->setSourceModel(mEntities);
    folders->addMimeTypeInclusionFilter(Akonadi::Collection::mimeType());
    folders->setHeaderGroup(Akonadi::EntityTreeModel::CollectionTreeHeaders);
    mFolders = new LocalFirstProxyModel(this);
    mFolders->setSourceModel(folders);
    mFolderView->setObjectName(u"noteFolders"_s);
    mFolderView->setAccessibleName(i18nc("@info:whatsthis", "Note folders"));
    mFolderView->setModel(mFolders);
    mFolderView->header()->setVisible(false);
    // One account at a time under its header, as in Mail (#556); before the notes follow its selection.
    mFolderColumn = FeatureAccordion::column(mFolderView, this);
    mAccordion = FeatureAccordion::install(mFolderView, FeatureAccordion::Kind::NoteFolders, u"NoteFolderAccordion"_s);
    mFolderView->setContextMenuPolicy(Qt::CustomContextMenu);
    auto accordionAction = FeatureAccordion::toggleAction(mAccordion, FeatureAccordion::Kind::NoteFolders, this);
    connect(mFolderView, &QWidget::customContextMenuRequested, this, [this, accordionAction](const QPoint &position) {
        QMenu menu(this);
        menu.addAction(mNewButton->icon(), mNewButton->text(), this, &NotesWorkspace::newNote)->setEnabled(mNewButton->isEnabled());
        menu.addSeparator();
        menu.addAction(accordionAction);
        menu.exec(mFolderView->viewport()->mapToGlobal(position));
    });
    connect(mFolders, &QAbstractItemModel::rowsInserted, this, [this]() {
        mFolderView->expandAll();
        // Start in the notes folder itself.
        if (!mFolderView->currentIndex().isValid() && mFolderView->model()->rowCount() > 0) {
            mFolderView->setCurrentIndex(mFolderView->model()->index(0, 0));
        }
    });

    // The chosen folder's notes.
    auto selection = new Akonadi::SelectionProxyModel(mFolderView->selectionModel(), this);
    selection->setSourceModel(mEntities);
    selection->setFilterBehavior(KSelectionProxyModel::ChildrenOfExactSelection);
    mNotes = new NoteListModel(this);
    mNotes->setSourceModel(selection);
    // Lists that span folders name each note's source (#613).
    mNotes->setSourceName(sourceName);
    connect(Akonadi::AgentManager::self(), &Akonadi::AgentManager::instanceNameChanged, this, [this]() {
        mNotes->setSourceName(sourceName);
    });
    mFolderNotes = selection;
    connect(mFolderView->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this](const QItemSelection &selected) {
        if (!selected.isEmpty()) {
            showFolderNotes();
        }
    });

    // Tags from every note, whatever its folder (#327).
    mAllNotes = new KDescendantsProxyModel(this);
    mAllNotes->setSourceModel(mEntities);

    // Pinned views above the folders (#568): every note, the favorites, and the ones changed this week.
    {
        const QList<qint64> favorites = KSharedConfig::openConfig()->group(u"Notes"_s).readEntry("Favorites", QList<qint64>());
        mNotes->setFavorites(QSet<qint64>(favorites.cbegin(), favorites.cend()));
    }
    mPinned = new PinnedViews(mFolderColumn);
    mPinned->setObjectName(u"notePinnedViews"_s);
    mPinned->setAccessibleName(i18nc("@info:whatsthis", "Note views"));
    mPinned->addView(notesPinnedAll,
                     QIcon::fromTheme(u"view-pim-notes-symbolic"_s),
                     i18nc("@item pinned notes view", "All Notes"),
                     i18nc("@info:tooltip", "Every note, from every folder"));
    mPinned->addView(notesPinnedFavorites,
                     QIcon::fromTheme(u"starred-symbolic"_s),
                     i18nc("@item pinned notes view", "Favorites"),
                     i18nc("@info:tooltip", "The notes you marked as favorites"));
    mPinned->addView(notesPinnedRecent,
                     QIcon::fromTheme(u"document-open-recent-symbolic"_s),
                     i18nc("@item pinned notes view", "Recent"),
                     i18nc("@info:tooltip", "The notes changed in the past week"));
    // The daily notes; choosing it starts none, as Today does (#580).
    mPinned->addView(notesPinnedJournal,
                     QIcon::fromTheme(u"view-calendar-journal-symbolic"_s),
                     i18nc("@item pinned notes view", "Journal"),
                     i18nc("@info:tooltip", "The daily notes, newest day first"));
    static_cast<QBoxLayout *>(mFolderColumn->layout())->insertWidget(0, mPinned);
    mPinned->continueInto(mAccordion, mFolderView);
    connect(mPinned, &PinnedViews::chosen, this, &NotesWorkspace::showPinned);
    mPinnedCountTimer.setSingleShot(true);
    mPinnedCountTimer.setInterval(200);
    connect(&mPinnedCountTimer, &QTimer::timeout, this, &NotesWorkspace::updatePinnedCounts);
    connect(mAllNotes, &QAbstractItemModel::rowsInserted, &mPinnedCountTimer, qOverload<>(&QTimer::start));
    connect(mAllNotes, &QAbstractItemModel::rowsRemoved, &mPinnedCountTimer, qOverload<>(&QTimer::start));
    connect(mAllNotes, &QAbstractItemModel::dataChanged, &mPinnedCountTimer, qOverload<>(&QTimer::start));
    connect(mAllNotes, &QAbstractItemModel::modelReset, &mPinnedCountTimer, qOverload<>(&QTimer::start));
    mTagView = new QTreeWidget(this);
    mTagView->setObjectName(u"noteTags"_s);
    mTagView->setAccessibleName(i18nc("@info:whatsthis", "Tags"));
    mTagView->setHeaderHidden(true);
    mTagView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mTagView, &QWidget::customContextMenuRequested, this, [this](const QPoint &position) {
        const QTreeWidgetItem *item = mTagView->itemAt(position);
        if (!item) {
            return;
        }
        const QString tag = item->data(0, Qt::UserRole).toString();
        QMenu menu(this);
        menu.addAction(QIcon::fromTheme(u"edit-rename-symbolic"_s), i18nc("@action:inmenu", "Rename Tag…"), this, [this, tag]() {
            renameTag(tag);
        });
        menu.exec(mTagView->viewport()->mapToGlobal(position));
    });
    connect(mTagView, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem *current) {
        if (current) {
            showTag(current->data(0, Qt::UserRole).toString());
        }
    });
    mTagTimer.setSingleShot(true);
    mTagTimer.setInterval(500);
    connect(&mTagTimer, &QTimer::timeout, this, &NotesWorkspace::updateTags);
    connect(&mTagTimer, &QTimer::timeout, this, &NotesWorkspace::updateBacklinks);
    connect(mEntities, &QAbstractItemModel::rowsInserted, &mTagTimer, qOverload<>(&QTimer::start));
    connect(mEntities, &QAbstractItemModel::rowsRemoved, &mTagTimer, qOverload<>(&QTimer::start));
    connect(mEntities, &QAbstractItemModel::dataChanged, &mTagTimer, qOverload<>(&QTimer::start));
    connect(mEntities, &QAbstractItemModel::modelReset, &mTagTimer, qOverload<>(&QTimer::start));
    mNoteView->setObjectName(u"noteList"_s);
    mNoteView->setAccessibleName(i18nc("@info:whatsthis", "Notes"));
    mNoteView->setModel(mNotes);
    mNoteView->setUniformItemSizes(true);
    mNoteView->setItemDelegate(new NoteSourceDelegate(mNoteView));
    connect(mNoteView->selectionModel(), &QItemSelectionModel::currentChanged, this, &NotesWorkspace::showNote);
    // Add to or Remove from Favorites (#568), also from the Menu key.
    mNoteView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mNoteView, &QWidget::customContextMenuRequested, this, [this](const QPoint &position) {
        QModelIndex index = mNoteView->indexAt(position);
        if (!index.isValid()) {
            index = mNoteView->currentIndex();
        }
        QMenu menu(this);
        const auto item = index.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
        if (item.isValid()) {
            const bool favorite = mNotes->favorites().contains(item.id());
            QAction *action = favorite ? menu.addAction(QIcon::fromTheme(u"non-starred-symbolic"_s), i18nc("@action:inmenu", "Remove from Favorites"))
                                       : menu.addAction(QIcon::fromTheme(u"starred-symbolic"_s), i18nc("@action:inmenu", "Add to Favorites"));
            action->setObjectName(u"noteFavorite"_s);
            const qint64 id = item.id();
            connect(action, &QAction::triggered, this, [this, id, favorite]() {
                setFavorite(id, !favorite);
            });
            menu.addSeparator();
        }
        menu.addAction(mNewButton->icon(), mNewButton->text(), this, &NotesWorkspace::newNote)->setEnabled(mNewButton->isEnabled());
        menu.exec(mNoteView->viewport()->mapToGlobal(position));
    });
    mSearch->setObjectName(u"noteSearch"_s);
    mSearch->setPlaceholderText(i18nc("@info:placeholder", "Search notes…"));
    mSearch->setClearButtonEnabled(true);
    connect(mSearch, &QLineEdit::textChanged, mNotes, &NoteListModel::setSearchText);

    // Filters combine with the search and the chosen tag (#521).
    mFilterButton = new QToolButton(this);
    mFilterButton->setObjectName(u"noteFilter"_s);
    mFilterButton->setIcon(QIcon::fromTheme(u"view-filter-symbolic"_s));
    mFilterButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    mFilterButton->setAutoRaise(true);
    mFilterButton->setPopupMode(QToolButton::InstantPopup);
    auto filterMenu = new QMenu(mFilterButton);
    connect(filterMenu, &QMenu::aboutToShow, this, [this, filterMenu]() {
        fillFilterMenu(filterMenu);
    });
    mFilterButton->setMenu(filterMenu);
    {
        const KConfigGroup group = KSharedConfig::openConfig()->group(u"Notes"_s);
        NoteFilter filter;
        filter.tags = group.readEntry("FilterTags", QStringList());
        filter.matchAll = group.readEntry("FilterMatchAll", true);
        filter.openTasks = group.readEntry("FilterOpenTasks", false);
        filter.links = group.readEntry("FilterLinks", false);
        filter.changed = static_cast<NoteFilter::Changed>(std::clamp(group.readEntry("FilterChanged", 0), 0, int(NoteFilter::Changed::PastMonth)));
        mNotes->setFilter(filter);
    }
    connect(mNotes, &QAbstractItemModel::rowsInserted, this, &NotesWorkspace::updateFilterButton);
    connect(mNotes, &QAbstractItemModel::rowsRemoved, this, &NotesWorkspace::updateFilterButton);
    connect(mNotes, &QAbstractItemModel::modelReset, this, &NotesWorkspace::updateFilterButton);
    connect(mNotes, &QAbstractItemModel::layoutChanged, this, &NotesWorkspace::updateFilterButton);
    updateFilterButton();

    mEditor->setObjectName(u"noteEditor"_s);
    mEditor->setAccessibleName(i18nc("@info:whatsthis", "Note text in Markdown"));
    mEditor->setPlaceholderText(i18nc("@info:placeholder", "Choose a note, or start a new one."));
    mEditor->setEnabled(false);
    mSaveTimer.setSingleShot(true);
    mSaveTimer.setInterval(saveDelayMs);
    connect(&mSaveTimer, &QTimer::timeout, this, &NotesWorkspace::save);
    connect(mEditor, &QPlainTextEdit::textChanged, this, [this]() {
        if (mLoading || !mCurrent.isValid()) {
            return;
        }
        mDirty = true;
        setStatus(i18nc("@info:status", "Not saved yet"));
        mSaveTimer.start();
    });
    // The preview follows typing a moment later.
    mPreview->setObjectName(u"notePreview"_s);
    mPreview->setAccessibleName(i18nc("@info:whatsthis", "Formatted note"));
    mPreviewTimer.setSingleShot(true);
    mPreviewTimer.setInterval(300);
    connect(&mPreviewTimer, &QTimer::timeout, this, &NotesWorkspace::updatePreview);
    connect(&mPreviewTimer, &QTimer::timeout, this, &NotesWorkspace::updateOutgoingLinks);
    connect(mEditor, &QPlainTextEdit::textChanged, &mPreviewTimer, qOverload<>(&QTimer::start));

    mNewButton->setObjectName(u"noteNew"_s);
    mDeleteButton->setObjectName(u"noteDelete"_s);
    mFolderButton->setObjectName(u"noteFolder"_s);
    mFolderButton->setToolTip(i18nc("@info:tooltip", "Choose the folder of Markdown files the notes are kept in"));
    connect(mNewButton, &QPushButton::clicked, this, &NotesWorkspace::newNote);
    connect(mDeleteButton, &QPushButton::clicked, this, &NotesWorkspace::deleteNote);
    connect(mFolderButton, &QPushButton::clicked, this, &NotesWorkspace::chooseFolder);
    mDeleteButton->setEnabled(false);
    mStatus->setObjectName(u"noteStatus"_s);

    auto folderColumn = new QWidget(this);
    auto folderLayout = new QVBoxLayout(folderColumn);
    folderLayout->setContentsMargins({});
    folderLayout->addWidget(mFolderColumn, 2);
    auto tagsLabel = new QLabel(i18nc("@title:group", "Tags"), folderColumn);
    tagsLabel->setToolTip(i18nc("@info:tooltip", "Tags written in the notes, such as #idea or #project/opus, or in their tags: line"));
    tagsLabel->setBuddy(mTagView);
    folderLayout->addWidget(tagsLabel);
    folderLayout->addWidget(mTagView, 1);
    folderLayout->addWidget(mFolderButton);

    auto noteColumn = new QWidget(this);
    auto noteLayout = new QVBoxLayout(noteColumn);
    noteLayout->setContentsMargins({});
    auto searchRow = new QHBoxLayout;
    searchRow->addWidget(mSearch, 1);
    searchRow->addWidget(mFilterButton);
    noteLayout->addLayout(searchRow);
    noteLayout->addWidget(mNoteView, 1);
    mTodayButton = new QPushButton(QIcon::fromTheme(u"view-calendar-day-symbolic"_s), i18nc("@action:button today's journal note", "Today"), this);
    mTodayButton->setObjectName(u"noteToday"_s);
    mTodayButton->setToolTip(i18nc("@info:tooltip", "Open today's journal note, or start it"));
    connect(mTodayButton, &QPushButton::clicked, this, &NotesWorkspace::openToday);
    auto newRow = new QHBoxLayout;
    newRow->addWidget(mNewButton, 1);
    newRow->addWidget(mTodayButton);
    noteLayout->addLayout(newRow);

    auto editorColumn = new QWidget(this);
    auto editorLayout = new QVBoxLayout(editorColumn);
    editorLayout->setContentsMargins({});
    auto modeRow = new QHBoxLayout;
    const auto addMode = [this, modeRow](Mode mode, const QString &text, const QString &icon) {
        auto button = new QToolButton(this);
        button->setText(text);
        button->setIcon(QIcon::fromTheme(icon));
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setCheckable(true);
        button->setAutoRaise(true);
        mModes->addButton(button, static_cast<int>(mode));
        modeRow->addWidget(button);
    };
    addMode(Mode::Source, i18nc("@option:radio note view", "Source"), u"text-x-generic-symbolic"_s);
    addMode(Mode::Preview, i18nc("@option:radio note view", "Preview"), u"document-preview-symbolic"_s);
    addMode(Mode::Split, i18nc("@option:radio note view, source and preview side by side", "Split"), u"view-split-left-right-symbolic"_s);
    modeRow->addStretch(1);
    // Attachments are files next to the note (#29); dropping files on the editor attaches them too.
    mAttachButton = new QToolButton(this);
    mAttachButton->setObjectName(u"noteAttach"_s);
    mAttachButton->setText(i18nc("@action:button", "Attach File…"));
    mAttachButton->setIcon(QIcon::fromTheme(u"mail-attachment-symbolic"_s));
    mAttachButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    mAttachButton->setAutoRaise(true);
    mAttachButton->setToolTip(i18nc("@info:tooltip", "Copy files next to this note and link them where the cursor is"));
    mAttachButton->setEnabled(false);
    connect(mAttachButton, &QToolButton::clicked, this, [this]() {
        const QStringList paths = QFileDialog::getOpenFileNames(this, i18nc("@title:window", "Attach Files"));
        if (!paths.isEmpty()) {
            attachFiles(paths);
        }
    });
    modeRow->addWidget(mAttachButton);
    mEditor->viewport()->installEventFilter(this);
    editorLayout->addLayout(modeRow);
    auto editorSplitter = new QSplitter(Qt::Horizontal, editorColumn);
    editorSplitter->setObjectName(u"noteEditorSplitter"_s);
    editorSplitter->addWidget(mEditor);
    editorSplitter->addWidget(mPreview);
    editorLayout->addWidget(editorSplitter, 1);
    // Notes that link to this one (#329), shown while there are any.
    mBacklinksLabel = new QLabel(i18nc("@title:group notes that link to the open note", "Linked from"), editorColumn);
    mBacklinks = new QListWidget(editorColumn);
    mBacklinks->setObjectName(u"noteBacklinks"_s);
    mBacklinks->setAccessibleName(i18nc("@info:whatsthis", "Notes that link to this note"));
    mBacklinks->setMaximumHeight(mBacklinks->fontMetrics().height() * 6);
    mBacklinksLabel->setBuddy(mBacklinks);
    mBacklinksLabel->hide();
    mBacklinks->hide();
    connect(mBacklinks, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
        openNote(item->data(Qt::UserRole).toLongLong());
    });
    mOutgoingLabel = new QLabel(i18nc("@title:group notes the open note links to", "Links to"), editorColumn);
    mOutgoing = new QListWidget(editorColumn);
    mOutgoing->setObjectName(u"noteOutgoingLinks"_s);
    mOutgoing->setAccessibleName(i18nc("@info:whatsthis", "Notes this note links to"));
    mOutgoing->setMaximumHeight(mOutgoing->fontMetrics().height() * 6);
    mOutgoingLabel->setBuddy(mOutgoing);
    mOutgoingLabel->hide();
    mOutgoing->hide();
    connect(mOutgoing, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
        openLink(item->data(Qt::UserRole).toString(), item->data(Qt::UserRole + 1).toString());
    });
    // Side by side, as they are short lists.
    auto linkLists = new QHBoxLayout;
    auto incoming = new QVBoxLayout;
    incoming->addWidget(mBacklinksLabel);
    incoming->addWidget(mBacklinks);
    auto outgoing = new QVBoxLayout;
    outgoing->addWidget(mOutgoingLabel);
    outgoing->addWidget(mOutgoing);
    linkLists->addLayout(incoming, 1);
    linkLists->addLayout(outgoing, 1);
    editorLayout->addLayout(linkLists);
    connect(mPreview, &NotePreview::noteLinkActivated, this, &NotesWorkspace::openLink);
    // ![[Note]] and ![[Note#Heading]] show that note's text in place (#30).
    mPreview->setEmbedText([this](const NoteLinks::Link &link) -> std::optional<QString> {
        const Akonadi::Item item = noteFor(link);
        if (!item.isValid() || !item.hasPayload() || item.id() == mCurrent.id()) {
            return std::nullopt;
        }
        return NoteLinks::section(QString::fromUtf8(item.payloadData()), link.heading);
    });
    connect(mPreview, &NotePreview::fileLinkActivated, this, [](const QString &path) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });
    connect(mModes, &QButtonGroup::idClicked, this, [this](int id) {
        setMode(static_cast<Mode>(id));
        KConfigGroup group(KSharedConfig::openConfig(), u"Notes"_s);
        group.writeEntry("Mode", id);
        group.sync();
    });
    setMode(static_cast<Mode>(std::clamp(KSharedConfig::openConfig()->group(u"Notes"_s).readEntry("Mode", 0), 0, 2)));
    auto editorRow = new QHBoxLayout;
    editorRow->addWidget(mStatus, 1);
    editorRow->addWidget(mDeleteButton);
    editorLayout->addLayout(editorRow);

    auto splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(u"notesSplitter"_s);
    splitter->addWidget(folderColumn);
    splitter->addWidget(noteColumn);
    splitter->addWidget(editorColumn);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    splitter->setStretchFactor(2, 4);

    mMessage->setObjectName(u"notesMessage"_s);
    mMessage->setWordWrap(true);
    mMessage->hide();
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(mMessage);
    layout->addWidget(splitter, 1);

    // Folders > notes > editor, for Left and Right (roadmap M00 item 7).
    auto navigator = new ColumnNavigator(this);
    navigator->setColumns({
        // Space in the folders starts a note; Enter on a note moves to the editor (#540).
        {folderColumn,
         [this]() {
             mFolderView->setFocus(Qt::OtherFocusReason);
         },
         {},
         [this](QWidget *target) {
             if (target != mFolderView || !mNewButton->isEnabled()) {
                 return false;
             }
             newNote();
             return true;
         }},
        {noteColumn,
         [this]() {
             mNoteView->setFocus(Qt::OtherFocusReason);
         },
         [this](QWidget *target) {
             if (target != mNoteView || !mNoteView->currentIndex().isValid() || !mEditor->isEnabled()) {
                 return false;
             }
             mEditor->setFocus(Qt::OtherFocusReason);
             return true;
         }},
        {editorColumn,
         [this]() {
             mEditor->setFocus(Qt::OtherFocusReason);
         }},
    });
    // Names for one column at a time, above the columns (#562).
    navigator->setTitles({i18nc("@title:column", "Folders"), i18nc("@title:column", "Notes"), i18nc("@title:column", "Note")});
    layout->insertWidget(layout->indexOf(splitter), navigator->pathBar(this));

    ensureResourceInstance();
}

NotesWorkspace::~NotesWorkspace()
{
    // Nothing typed is lost when the window closes.
    if (mDirty) {
        save();
    }
}

void NotesWorkspace::focusPrimaryColumn()
{
    mFolderView->setFocus(Qt::ShortcutFocusReason);
}

bool NotesWorkspace::isBackendInstalled()
{
    return Akonadi::AgentManager::self()->type(QString(resourceType)).isValid();
}

void NotesWorkspace::trackBackend(FeatureRegistry *registry)
{
    const auto update = [registry]() {
        registry->setBackendAvailable(FeatureRegistry::Feature::Notes, isBackendInstalled());
    };
    update();
    auto manager = Akonadi::AgentManager::self();
    QObject::connect(manager, &Akonadi::AgentManager::typeAdded, registry, update);
    QObject::connect(manager, &Akonadi::AgentManager::typeRemoved, registry, update);
}

void NotesWorkspace::hideEvent(QHideEvent *event)
{
    if (mDirty) {
        save();
    }
    QWidget::hideEvent(event);
}

void NotesWorkspace::ensureResourceInstance()
{
    const auto instances = Akonadi::AgentManager::self()->instances();
    for (const Akonadi::AgentInstance &instance : instances) {
        if (instance.type().identifier() == resourceType) {
            mInstance = instance;
            // Local Notes (#373), unless the user named it.
            const QString name = mInstance.name();
            if (name.isEmpty() || name == mInstance.type().name() || name == mInstance.identifier() || name == i18nc("@item account name", "Notes")) {
                mInstance.setName(i18nc("@item account name", "Local Notes"));
            }
            mFolders->setLocalResource(mInstance.identifier());
            readVaultPath();
            return;
        }
    }
    if (!isBackendInstalled()) {
        showError(i18nc("@info", "The notes folder service is not installed, so notes cannot be shown."));
        return;
    }
    auto job = new Akonadi::AgentInstanceCreateJob(QString(resourceType), this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "Cannot start the notes folder service: %1", job->errorString()));
            return;
        }
        mInstance = job->instance();
        mInstance.setName(i18nc("@item account name", "Local Notes"));
        mFolders->setLocalResource(mInstance.identifier());
        mInstance.synchronize();
        readVaultPath();
    });
    job->start();
}

void NotesWorkspace::readVaultPath()
{
    if (!mInstance.isValid()) {
        return;
    }
    auto call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(notesCall(mInstance.identifier(), u"vaultPath"_s)), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();
        const QDBusPendingReply<QString> reply = *watcher;
        if (!reply.isError()) {
            mVaultPath = reply.value();
            mAttachButton->setEnabled(!currentNoteFolder().isEmpty());
            updatePreview();
        }
    });
}

void NotesWorkspace::setMode(Mode mode)
{
    if (QAbstractButton *button = mModes->button(static_cast<int>(mode))) {
        button->setChecked(true);
    }
    mEditor->setVisible(mode != Mode::Preview);
    mPreview->setVisible(mode != Mode::Source);
    updatePreview();
}

void NotesWorkspace::updatePreview()
{
    if (mPreview->isHidden()) {
        return;
    }
    // Images are looked up next to the note, inside the notes folder.
    mPreview->setNote(mEditor->toPlainText(), currentNoteFolder());
}

QString NotesWorkspace::currentNoteFolder() const
{
    if (mVaultPath.isEmpty() || !mCurrent.isValid() || !mInstance.isValid()) {
        return {};
    }
    // Other sources, such as a Nextcloud account, have no folder on this computer.
    const Akonadi::Collection::Id parentId = mCurrent.parentCollection().isValid() ? mCurrent.parentCollection().id() : mCurrent.storageCollectionId();
    const QModelIndex parent = Akonadi::EntityTreeModel::modelIndexForCollection(mEntities, Akonadi::Collection(parentId));
    if (parent.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>().resource() != mInstance.identifier()) {
        return {};
    }
    return mCurrent.remoteId().contains(u'/') ? mVaultPath + u'/' + mCurrent.remoteId().section(u'/', 0, -2) : mVaultPath;
}

void NotesWorkspace::attachFiles(const QStringList &paths)
{
    const QString folder = currentNoteFolder();
    if (folder.isEmpty()) {
        showError(i18nc("@info", "Files can be attached only to notes in the notes folder on this computer."));
        return;
    }
    QStringList links;
    QStringList failed;
    for (const QString &path : paths) {
        QString error;
        const QString name = NoteAttachments::attach(path, folder, &error);
        if (name.isEmpty()) {
            failed.append(error);
        } else {
            links.append(NoteAttachments::markdownFor(name));
        }
    }
    if (!links.isEmpty()) {
        // An image on its own line shows as a picture; each link gets its own line.
        QTextCursor cursor = mEditor->textCursor();
        const bool lineStart = cursor.positionInBlock() == 0;
        cursor.insertText((lineStart ? QString() : u"\n"_s) + links.join(u'\n') + u'\n');
        mEditor->setTextCursor(cursor);
        mEditor->setFocus(Qt::OtherFocusReason);
    }
    if (!failed.isEmpty()) {
        showError(failed.join(u'\n'));
    }
}

bool NotesWorkspace::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == mEditor->viewport() && (event->type() == QEvent::DragEnter || event->type() == QEvent::Drop)) {
        auto drop = static_cast<QDropEvent *>(event);
        const QList<QUrl> urls = drop->mimeData()->urls();
        const bool files = !urls.isEmpty() && std::all_of(urls.cbegin(), urls.cend(), [](const QUrl &url) {
            return url.isLocalFile();
        });
        if (files && !currentNoteFolder().isEmpty()) {
            drop->acceptProposedAction();
            if (event->type() == QEvent::Drop) {
                QStringList paths;
                for (const QUrl &url : urls) {
                    paths.append(url.toLocalFile());
                }
                // Where the files were dropped.
                mEditor->setTextCursor(mEditor->cursorForPosition(drop->position().toPoint()));
                attachFiles(paths);
            }
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void NotesWorkspace::chooseFolder()
{
    if (!mInstance.isValid()) {
        return;
    }
    const QString identifier = mInstance.identifier();
    auto current = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(notesCall(identifier, u"vaultPath"_s)), this);
    connect(current, &QDBusPendingCallWatcher::finished, this, [this, identifier](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<QString> reply = *call;
        const QString chosen = QFileDialog::getExistingDirectory(this, i18nc("@title:window", "Folder for Notes"), reply.isError() ? QString() : reply.value());
        if (chosen.isEmpty()) {
            return;
        }
        if (mDirty) {
            save();
        }
        QDBusMessage message = notesCall(identifier, u"setVaultPath"_s);
        message << chosen;
        QDBusConnection::sessionBus().asyncCall(message);
        mVaultPath = chosen;
        mAttachButton->setEnabled(!currentNoteFolder().isEmpty());
    });
}

void NotesWorkspace::newNote()
{
    QByteArray text = i18nc("@item the first line of a new note, a Markdown heading", "# New note").toUtf8() + "\n\n";
    // A note added while a tag is chosen carries it, so it is listed.
    if (const QString tag = mNotes->tag(); !tag.isEmpty()) {
        text += QByteArray("#") + tag.toUtf8() + "\n";
    }
    createNote(text);
}

void NotesWorkspace::createNote(const QByteArray &text)
{
    auto folder = mFolderView->currentIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    if (!folder.isValid() && mFolderView->model()->rowCount() > 0) {
        folder = mFolderView->model()->index(0, 0).data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    }
    if (!folder.isValid()) {
        showError(i18nc("@info", "The notes folder is still loading. Try again in a moment."));
        return;
    }
    if (mDirty) {
        save();
    }
    Akonadi::Item note{QString(OpusMC::Notes::noteMimeType)};
    note.setPayloadFromData(text);
    auto job = new Akonadi::ItemCreateJob(note, folder, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "The note could not be created: %1", job->errorString()));
            return;
        }
        // Open it as soon as the list shows it.
        const Akonadi::Item::Id id = job->item().id();
        const auto select = [this, id]() {
            for (int row = 0; row < mNotes->rowCount(); ++row) {
                const QModelIndex index = mNotes->index(row, 0);
                if (index.data(Akonadi::EntityTreeModel::ItemIdRole).toLongLong() == id) {
                    mNoteView->setCurrentIndex(index);
                    mEditor->setFocus(Qt::OtherFocusReason);
                    mEditor->selectAll();
                    return true;
                }
            }
            return false;
        };
        if (!select()) {
            auto connection = std::make_shared<QMetaObject::Connection>();
            *connection = connect(mNotes, &QAbstractItemModel::rowsInserted, this, [select, connection]() {
                if (select()) {
                    QObject::disconnect(*connection);
                }
            });
        }
    });
}

void NotesWorkspace::deleteNote()
{
    if (!mCurrent.isValid()) {
        return;
    }
    const QString title = OpusMC::Notes::titleOf(mEditor->toPlainText().toUtf8(), mCurrent.remoteId());
    if (KMessageBox::warningContinueCancel(this,
                                           i18nc("@info %1 is a note title", "Delete the note “%1”? Its file goes to the trash.", title),
                                           i18nc("@title:window", "Delete Note"),
                                           KStandardGuiItem::del())
        != KMessageBox::Continue) {
        return;
    }
    mSaveTimer.stop();
    mDirty = false;
    auto job = new Akonadi::ItemDeleteJob(mCurrent, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "The note could not be deleted: %1", job->errorString()));
        }
    });
}

void NotesWorkspace::showNote(const QModelIndex &index)
{
    if (mDirty) {
        save();
    }
    mCurrent = index.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
    mNotes->keepVisible(mCurrent.isValid() ? mCurrent.id() : -1);
    mLoading = true;
    if (mCurrent.isValid() && mCurrent.hasPayload()) {
        mEditor->setPlainText(QString::fromUtf8(mCurrent.payloadData()));
        mEditor->setEnabled(true);
        setStatus(QString());
    } else {
        mEditor->clear();
        mEditor->setEnabled(false);
    }
    mLoading = false;
    mDeleteButton->setEnabled(mCurrent.isValid());
    mAttachButton->setEnabled(!currentNoteFolder().isEmpty());
    updateBacklinks();
}

void NotesWorkspace::noteChanged(const Akonadi::Item &item)
{
    if (!mCurrent.isValid() || item.id() != mCurrent.id() || mSavesRunning > 0) {
        return;
    }
    if (mDirty) {
        // Typed here meanwhile: the next save keeps both versions.
        return;
    }
    // Changed elsewhere, such as in another editor: show the new text.
    mCurrent = item;
    if (item.hasPayload() && QString::fromUtf8(item.payloadData()) != mEditor->toPlainText()) {
        mLoading = true;
        const int position = mEditor->textCursor().position();
        mEditor->setPlainText(QString::fromUtf8(item.payloadData()));
        QTextCursor cursor = mEditor->textCursor();
        cursor.setPosition(std::min(position, int(mEditor->toPlainText().size())));
        mEditor->setTextCursor(cursor);
        mLoading = false;
        setStatus(i18nc("@info:status", "Updated from the file"));
    }
}

void NotesWorkspace::save()
{
    mSaveTimer.stop();
    if (!mDirty || !mCurrent.isValid()) {
        return;
    }
    mDirty = false;
    const QByteArray content = mEditor->toPlainText().toUtf8();
    Akonadi::Item changed = mCurrent;
    changed.setPayloadFromData(content);
    const Akonadi::Item::Id id = mCurrent.id();
    ++mSavesRunning;
    setStatus(i18nc("@info:status", "Saving…"));
    // The folder service compares with the file itself: if another program changed it
    // meanwhile, this text is kept as a conflict copy beside it, never written over it.
    // Without a parent, a save started as the window closes still finishes.
    auto job = new Akonadi::ItemModifyJob(changed);
    job->disableRevisionCheck();
    connect(job, &KJob::result, this, [this, job, id]() {
        --mSavesRunning;
        if (job->error()) {
            // The text stays in the editor and is saved again with the next change.
            if (mCurrent.id() == id) {
                mDirty = true;
            }
            showError(i18nc("@info %1 is the error message", "The note could not be saved: %1", job->errorString()));
            return;
        }
        if (mCurrent.id() == id) {
            mCurrent = job->item();
            if (!mDirty) {
                setStatus(i18nc("@info:status", "Saved"));
            }
        }
    });
}

void NotesWorkspace::updateTags()
{
    QList<QStringList> notes;
    for (int row = 0, rows = mAllNotes->rowCount(); row < rows; ++row) {
        const auto item = mAllNotes->index(row, 0).data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
        if (item.isValid() && item.mimeType() == QLatin1StringView(OpusMC::Notes::noteMimeType) && item.hasPayload()) {
            notes.append(NoteTags::extract(QString::fromUtf8(item.payloadData())));
        }
    }
    const QString chosen = mNotes->tag();
    const QSignalBlocker blocker(mTagView);
    mTagView->clear();
    QHash<QString, QTreeWidgetItem *> items;
    QTreeWidgetItem *chosenItem = nullptr;
    const QList<NoteTags::Count> counts = NoteTags::count(notes);
    mKnownTags.clear();
    for (const NoteTags::Count &count : counts) {
        mKnownTags.append(count.tag);
    }
    for (const NoteTags::Count &count : counts) {
        // A nested tag goes under the tag above it, which sorts first.
        const qsizetype slash = count.tag.lastIndexOf(u'/');
        QTreeWidgetItem *parent = slash > 0 ? items.value(count.tag.left(slash).toLower()) : nullptr;
        auto item = parent ? new QTreeWidgetItem(parent) : new QTreeWidgetItem(mTagView);
        item->setText(0, i18nc("@item tag name and how many notes carry it", "%1 (%2)", count.tag.mid(slash + 1), count.notes));
        item->setToolTip(0, u"#"_s + count.tag);
        item->setData(0, Qt::UserRole, count.tag);
        items.insert(count.tag.toLower(), item);
        if (count.tag.compare(chosen, Qt::CaseInsensitive) == 0) {
            chosenItem = item;
        }
    }
    mTagView->expandAll();
    if (chosenItem) {
        mTagView->setCurrentItem(chosenItem);
    }
}

void NotesWorkspace::updateBacklinks()
{
    mBacklinks->clear();
    if (mCurrent.isValid()) {
        const QString remoteId = mCurrent.remoteId();
        const QString title = OpusMC::Notes::titleOf(mCurrent.hasPayload() ? mCurrent.payloadData() : QByteArray(), remoteId);
        for (int row = 0, rows = mAllNotes->rowCount(); row < rows; ++row) {
            const auto item = mAllNotes->index(row, 0).data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
            if (!item.isValid() || item.id() == mCurrent.id() || item.mimeType() != QLatin1StringView(OpusMC::Notes::noteMimeType) || !item.hasPayload()) {
                continue;
            }
            const QList<NoteLinks::Link> links = NoteLinks::extract(QString::fromUtf8(item.payloadData()));
            const bool linksHere = std::any_of(links.cbegin(), links.cend(), [&remoteId, &title](const NoteLinks::Link &link) {
                return NoteLinks::refersTo(link, remoteId, title);
            });
            if (linksHere) {
                auto entry = new QListWidgetItem(OpusMC::Notes::titleOf(item.payloadData(), item.remoteId()), mBacklinks);
                entry->setData(Qt::UserRole, item.id());
                entry->setToolTip(item.remoteId());
            }
        }
        mBacklinks->sortItems();
    }
    const bool any = mBacklinks->count() > 0;
    mBacklinksLabel->setVisible(any);
    mBacklinks->setVisible(any);
    updateOutgoingLinks();
}

void NotesWorkspace::updateOutgoingLinks()
{
    mOutgoing->clear();
    if (mCurrent.isValid()) {
        QSet<QString> listed;
        const QList<NoteLinks::Link> links = NoteLinks::extract(mEditor->toPlainText());
        for (const NoteLinks::Link &link : links) {
            // Images and other files are attachments, not notes.
            if (link.target.contains(u'.') && !link.target.endsWith(u".md"_s, Qt::CaseInsensitive)) {
                continue;
            }
            const QString key = link.target.toLower() + u'#' + link.heading.toLower();
            if (listed.contains(key)) {
                continue;
            }
            listed.insert(key);
            const Akonadi::Item item = noteFor(link);
            QString text = item.isValid() ? OpusMC::Notes::titleOf(item.hasPayload() ? item.payloadData() : QByteArray(), item.remoteId()) : link.target;
            if (!link.heading.isEmpty()) {
                text = i18nc("@item a note and one of its headings", "%1 › %2", text, link.heading);
            }
            auto entry = new QListWidgetItem(text, mOutgoing);
            entry->setData(Qt::UserRole, link.target);
            entry->setData(Qt::UserRole + 1, link.heading);
            if (!item.isValid()) {
                // Not created yet: choosing it offers to create it.
                QFont font = entry->font();
                font.setItalic(true);
                entry->setFont(font);
                entry->setIcon(QIcon::fromTheme(u"document-new-symbolic"_s));
                entry->setToolTip(i18nc("@info:tooltip", "There is no such note yet; choose it to create it."));
                // Italics are not read aloud (#613).
                entry->setData(Qt::AccessibleTextRole, i18nc("@info:whatsthis %1 is a link to a note that does not exist", "%1, not created yet", text));
                entry->setData(Qt::AccessibleDescriptionRole, entry->toolTip());
            } else {
                entry->setToolTip(item.remoteId());
            }
        }
    }
    const bool any = mOutgoing->count() > 0;
    mOutgoingLabel->setVisible(any);
    mOutgoing->setVisible(any);
}

bool NotesWorkspace::openNote(Akonadi::Item::Id id)
{
    const auto select = [this, id]() {
        for (int row = 0; row < mNotes->rowCount(); ++row) {
            const QModelIndex index = mNotes->index(row, 0);
            if (index.data(Akonadi::EntityTreeModel::ItemIdRole).toLongLong() == id) {
                mNoteView->setCurrentIndex(index);
                mNoteView->scrollTo(index);
                return true;
            }
        }
        return false;
    };
    if (select()) {
        return true;
    }
    // Otherwise in its folder.
    for (int row = 0, rows = mAllNotes->rowCount(); row < rows; ++row) {
        const QModelIndex index = mAllNotes->index(row, 0);
        if (index.data(Akonadi::EntityTreeModel::ItemIdRole).toLongLong() != id) {
            continue;
        }
        const auto folder = index.data(Akonadi::EntityTreeModel::ParentCollectionRole).value<Akonadi::Collection>();
        const QModelIndex folderIndex = Akonadi::EntityTreeModel::modelIndexForCollection(mFolderView->model(), folder);
        if (folderIndex.isValid()) {
            mFolderView->setCurrentIndex(folderIndex);
            showFolderNotes();
        }
        break;
    }
    return select();
}

Akonadi::Item NotesWorkspace::noteFor(const NoteLinks::Link &link) const
{
    for (int row = 0, rows = mAllNotes->rowCount(); row < rows; ++row) {
        const auto item = mAllNotes->index(row, 0).data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
        if (item.isValid() && item.mimeType() == QLatin1StringView(OpusMC::Notes::noteMimeType)
            && NoteLinks::refersTo(link, item.remoteId(), OpusMC::Notes::titleOf(item.hasPayload() ? item.payloadData() : QByteArray(), item.remoteId()))) {
            return item;
        }
    }
    return {};
}

void NotesWorkspace::jumpToHeading(const QString &heading)
{
    const int line = NoteLinks::headingLine(mEditor->toPlainText(), heading);
    if (line < 0) {
        return;
    }
    QTextCursor cursor(mEditor->document()->findBlockByNumber(line));
    mEditor->setTextCursor(cursor);
    mEditor->centerCursor();
    if (!mPreview->isHidden()) {
        // The preview follows the text on a timer; show it now, then scroll.
        updatePreview();
        mPreview->scrollToHeading(heading);
    }
}

void NotesWorkspace::openLink(const QString &target, const QString &heading)
{
    NoteLinks::Link link;
    link.target = target;
    if (const Akonadi::Item item = noteFor(link); item.isValid()) {
        if (openNote(item.id()) && !heading.isEmpty()) {
            jumpToHeading(heading);
        }
        return;
    }
    // A link to a note that does not exist yet, as in Obsidian.
    QString name = target.section(u'/', -1);
    if (name.endsWith(u".md"_s, Qt::CaseInsensitive)) {
        name.chop(3);
    }
    if (KMessageBox::questionTwoActions(this,
                                        i18nc("@info %1 is a note name", "There is no note “%1” yet. Create it?", name),
                                        i18nc("@title:window", "Linked Note"),
                                        KGuiItem(i18nc("@action:button", "Create Note"), u"document-new-symbolic"_s),
                                        KStandardGuiItem::cancel())
        != KMessageBox::PrimaryAction) {
        return;
    }
    // Listed in its folder, so it opens once created.
    showFolderNotes();
    createNote(QByteArray("# ") + name.toUtf8() + "\n\n");
}

void NotesWorkspace::openToday()
{
    const QDate today = QDate::currentDate();
    NoteLinks::Link link;
    link.target = NoteJournal::name(today);
    for (int row = 0, rows = mAllNotes->rowCount(); row < rows; ++row) {
        const auto item = mAllNotes->index(row, 0).data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
        if (item.isValid() && item.mimeType() == QLatin1StringView(OpusMC::Notes::noteMimeType)
            && NoteLinks::refersTo(link, item.remoteId(), OpusMC::Notes::titleOf(item.hasPayload() ? item.payloadData() : QByteArray(), item.remoteId()))) {
            openNote(item.id());
            return;
        }
    }
    // A new day's note goes into the Journal folder when there is one.
    const QAbstractItemModel *folders = mFolderView->model();
    if (folders->rowCount() == 0) {
        showError(i18nc("@info", "The notes folder is still loading. Try again in a moment."));
        return;
    }
    const QModelIndex root = folders->index(0, 0);
    QModelIndex target = root;
    for (int row = 0, rows = folders->rowCount(root); row < rows; ++row) {
        const QModelIndex folder = folders->index(row, 0, root);
        if (NoteJournal::isJournalFolder(folder.data(Qt::DisplayRole).toString())) {
            target = folder;
            break;
        }
    }
    mFolderView->setCurrentIndex(target);
    showFolderNotes();
    createNote(NoteJournal::text(today));
}

void NotesWorkspace::renameTag(const QString &tag)
{
    bool accepted = false;
    const QString entered = QInputDialog::getText(this,
                                                  i18nc("@title:window", "Rename Tag"),
                                                  i18nc("@label:textbox %1 is a tag", "Rename #%1, and the tags below it, to:", tag),
                                                  QLineEdit::Normal,
                                                  tag,
                                                  &accepted);
    if (!accepted) {
        return;
    }
    const QString newTag = NoteTags::cleaned(entered);
    if (newTag.isEmpty()) {
        showError(i18nc("@info %1 is what was typed", "“%1” cannot be a tag: use letters, digits, -, _, and / without spaces.", entered.trimmed()));
        return;
    }
    if (newTag == tag) {
        return;
    }
    if (mDirty) {
        save();
    }
    // The notes that change, shown before anything is written.
    QList<Akonadi::Item> changed;
    QStringList titles;
    for (int row = 0, rows = mAllNotes->rowCount(); row < rows; ++row) {
        const auto item = mAllNotes->index(row, 0).data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
        if (!item.isValid() || item.mimeType() != QLatin1StringView(OpusMC::Notes::noteMimeType) || !item.hasPayload()) {
            continue;
        }
        const QString text = QString::fromUtf8(item.payloadData());
        const QString renamed = NoteTags::renamed(text, tag, newTag);
        if (renamed == text) {
            continue;
        }
        Akonadi::Item update = item;
        update.setPayloadFromData(renamed.toUtf8());
        changed.append(update);
        titles.append(OpusMC::Notes::titleOf(item.payloadData(), item.remoteId()));
    }
    if (changed.isEmpty()) {
        return;
    }
    if (KMessageBox::warningContinueCancelList(
            this,
            i18ncp("@info %2 and %3 are tags", "Rename #%2 to #%3 in this note?", "Rename #%2 to #%3 in these %1 notes?", changed.size(), tag, newTag),
            titles,
            i18nc("@title:window", "Rename Tag"),
            KGuiItem(i18nc("@action:button", "Rename"), u"edit-rename-symbolic"_s))
        != KMessageBox::Continue) {
        return;
    }
    // Keep the renamed tag chosen once the list follows the change.
    if (mNotes->tag().compare(tag, Qt::CaseInsensitive) == 0) {
        mNotes->setTag(newTag);
    }
    for (const Akonadi::Item &item : std::as_const(changed)) {
        auto job = new Akonadi::ItemModifyJob(item, this);
        // The notes folder keeps both versions when a file changed meanwhile.
        job->disableRevisionCheck();
        connect(job, &KJob::result, this, [this, job]() {
            if (job->error()) {
                showError(i18nc("@info %1 is the error message", "A note could not be changed: %1", job->errorString()));
            }
        });
    }
}

void NotesWorkspace::fillFilterMenu(QMenu *menu)
{
    menu->clear();
    const NoteFilter filter = mNotes->filter();
    QMenu *tags = menu->addMenu(QIcon::fromTheme(u"tag-symbolic"_s), i18nc("@title:menu", "Tags"));
    // Chosen tags stay listed while no note carries them any more.
    QStringList listed = mKnownTags;
    for (const QString &tag : filter.tags) {
        if (!listed.contains(tag, Qt::CaseInsensitive)) {
            listed.append(tag);
        }
    }
    if (listed.isEmpty()) {
        tags->addAction(i18nc("@item:inmenu", "No tags in the notes yet"))->setEnabled(false);
    }
    for (const QString &tag : std::as_const(listed)) {
        QAction *action = tags->addAction(u"#"_s + tag);
        action->setCheckable(true);
        const bool chosen = filter.tags.contains(tag, Qt::CaseInsensitive);
        action->setChecked(chosen);
        connect(action, &QAction::triggered, this, [this, tag, chosen]() {
            NoteFilter changed = mNotes->filter();
            if (chosen) {
                changed.tags.removeIf([&tag](const QString &candidate) {
                    return candidate.compare(tag, Qt::CaseInsensitive) == 0;
                });
            } else {
                changed.tags.append(tag);
            }
            setFilter(changed);
        });
    }
    tags->addSeparator();
    auto matchGroup = new QActionGroup(tags);
    for (const bool all : {true, false}) {
        QAction *action = tags->addAction(all ? i18nc("@action:inmenu notes with every chosen tag", "Match All")
                                              : i18nc("@action:inmenu notes with one of the chosen tags", "Match Any"));
        action->setCheckable(true);
        action->setChecked(filter.matchAll == all);
        action->setActionGroup(matchGroup);
        connect(action, &QAction::triggered, this, [this, all]() {
            NoteFilter changed = mNotes->filter();
            changed.matchAll = all;
            setFilter(changed);
        });
    }

    QAction *openTasks = menu->addAction(i18nc("@action:inmenu", "Open Checklist Items"));
    openTasks->setToolTip(i18nc("@info:tooltip", "Notes with an unticked item, such as - [ ] Call Ada"));
    openTasks->setCheckable(true);
    openTasks->setChecked(filter.openTasks);
    connect(openTasks, &QAction::toggled, this, [this](bool on) {
        NoteFilter changed = mNotes->filter();
        changed.openTasks = on;
        setFilter(changed);
    });
    QAction *links = menu->addAction(i18nc("@action:inmenu", "Links to Notes"));
    links->setToolTip(i18nc("@info:tooltip", "Notes that link to another note, such as [[Plan]]"));
    links->setCheckable(true);
    links->setChecked(filter.links);
    connect(links, &QAction::toggled, this, [this](bool on) {
        NoteFilter changed = mNotes->filter();
        changed.links = on;
        setFilter(changed);
    });

    QMenu *changedMenu = menu->addMenu(QIcon::fromTheme(u"view-calendar-symbolic"_s), i18nc("@title:menu notes changed when", "Changed"));
    auto changedGroup = new QActionGroup(changedMenu);
    const QList<std::pair<NoteFilter::Changed, QString>> ranges{
        {NoteFilter::Changed::Any, i18nc("@action:inmenu notes changed", "Any Time")},
        {NoteFilter::Changed::Today, i18nc("@action:inmenu notes changed", "Today")},
        {NoteFilter::Changed::PastWeek, i18nc("@action:inmenu notes changed", "In the Past 7 Days")},
        {NoteFilter::Changed::PastMonth, i18nc("@action:inmenu notes changed", "In the Past 30 Days")},
    };
    for (const auto &[range, text] : ranges) {
        QAction *action = changedMenu->addAction(text);
        action->setCheckable(true);
        action->setChecked(filter.changed == range);
        action->setActionGroup(changedGroup);
        connect(action, &QAction::triggered, this, [this, range]() {
            NoteFilter changed = mNotes->filter();
            changed.changed = range;
            setFilter(changed);
        });
    }

    menu->addSeparator();
    QAction *clear = menu->addAction(QIcon::fromTheme(u"edit-clear-all-symbolic"_s), i18nc("@action:inmenu", "Clear Filters"), this, [this]() {
        setFilter({});
    });
    clear->setEnabled(!filter.isEmpty());
}

void NotesWorkspace::setFilter(const NoteFilter &filter)
{
    mNotes->setFilter(filter);
    KConfigGroup group = KSharedConfig::openConfig()->group(u"Notes"_s);
    group.writeEntry("FilterTags", filter.tags);
    group.writeEntry("FilterMatchAll", filter.matchAll);
    group.writeEntry("FilterOpenTasks", filter.openTasks);
    group.writeEntry("FilterLinks", filter.links);
    group.writeEntry("FilterChanged", int(filter.changed));
    updateFilterButton();
}

void NotesWorkspace::updateFilterButton()
{
    const int active = mNotes->filter().activeCount();
    mFilterButton->setText(active > 0 ? i18nc("@action:button %1 is how many filters are on", "Filter (%1)", active) : i18nc("@action:button", "Filter"));
    mFilterButton->setToolTip(active > 0 ? i18ncp("@info:tooltip %2 is how many notes match",
                                                  "1 filter is on; %2 notes match.",
                                                  "%1 filters are on; %2 notes match.",
                                                  active,
                                                  mNotes->rowCount())
                                         : i18nc("@info:tooltip", "Filter the notes by tags, open checklist items, links, or when they changed"));
}

void NotesWorkspace::showTag(const QString &tag)
{
    mFolderView->selectionModel()->clearSelection();
    mPinned->choose(-1);
    mNotes->setPinned(NoteListModel::Pinned::None);
    if (mNotes->sourceModel() != mAllNotes) {
        mNotes->setSourceModel(mAllNotes);
    }
    mNotes->setShowSources(true);
    mNotes->setTag(tag);
}

void NotesWorkspace::showPinned(int view)
{
    // A pinned view spans every folder; it leaves the chosen folder and tag.
    mFolderView->selectionModel()->clearSelection();
    {
        const QSignalBlocker blocker(mTagView);
        mTagView->setCurrentItem(nullptr);
        mTagView->clearSelection();
    }
    if (mNotes->sourceModel() != mAllNotes) {
        mNotes->setSourceModel(mAllNotes);
    }
    mNotes->setShowSources(true);
    mNotes->setTag(QString());
    NoteListModel::Pinned pinned = NoteListModel::Pinned::None;
    if (view == notesPinnedFavorites) {
        pinned = NoteListModel::Pinned::Favorites;
    } else if (view == notesPinnedRecent) {
        pinned = NoteListModel::Pinned::Recent;
    } else if (view == notesPinnedJournal) {
        pinned = NoteListModel::Pinned::Journal;
    }
    mNotes->setPinned(pinned);
}

void NotesWorkspace::updatePinnedCounts()
{
    const QDate today = QDate::currentDate();
    mPinned->setCount(notesPinnedAll, NoteListModel::count(mAllNotes, NoteListModel::Pinned::None, mNotes->favorites(), today));
    mPinned->setCount(notesPinnedFavorites, NoteListModel::count(mAllNotes, NoteListModel::Pinned::Favorites, mNotes->favorites(), today));
    mPinned->setCount(notesPinnedRecent, NoteListModel::count(mAllNotes, NoteListModel::Pinned::Recent, mNotes->favorites(), today));
    mPinned->setCount(notesPinnedJournal, NoteListModel::count(mAllNotes, NoteListModel::Pinned::Journal, mNotes->favorites(), today));
}

void NotesWorkspace::setFavorite(qint64 id, bool favorite)
{
    QSet<qint64> favorites = mNotes->favorites();
    if (favorite) {
        favorites.insert(id);
    } else {
        favorites.remove(id);
    }
    mNotes->setFavorites(favorites);
    QList<qint64> kept(favorites.cbegin(), favorites.cend());
    std::sort(kept.begin(), kept.end());
    KConfigGroup group = KSharedConfig::openConfig()->group(u"Notes"_s);
    group.writeEntry("Favorites", kept);
    updatePinnedCounts();
}

void NotesWorkspace::showFolderNotes()
{
    if (mPinned) {
        mPinned->choose(-1);
    }
    mNotes->setPinned(NoteListModel::Pinned::None);
    {
        const QSignalBlocker blocker(mTagView);
        mTagView->setCurrentItem(nullptr);
        mTagView->clearSelection();
    }
    if (mNotes->sourceModel() != mFolderNotes) {
        mNotes->setSourceModel(mFolderNotes);
    }
    // One folder is in one source.
    mNotes->setShowSources(false);
    mNotes->setTag(QString());
}

void NotesWorkspace::setStatus(const QString &text)
{
    mStatus->setText(text);
}

void NotesWorkspace::showError(const QString &message)
{
    mMessage->setMessageType(KMessageWidget::Error);
    mMessage->setText(message);
    mMessage->animatedShow();
}
} // namespace KMail

#include "moc_notesworkspace.cpp"
