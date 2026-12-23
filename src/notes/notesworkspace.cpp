/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notesworkspace.h"
#include "features/featureregistry.h"
#include "notefiles.h"
#include "notelistmodel.h"
#include "widgets/columnnavigator.h"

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

#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KStandardGuiItem>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTextCursor>
#include <QTreeView>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto resourceType = "akonadi_opusmc_markdown_notes_resource"_L1;

QDBusMessage notesCall(const QString &identifier, const QString &method)
{
    return QDBusMessage::createMethodCall(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, identifier),
                                          u"/MarkdownNotes"_s,
                                          u"org.kde.opusmc.MarkdownNotes"_s,
                                          method);
}
}

NotesWorkspace::NotesWorkspace(QWidget *parent)
    : QWidget(parent)
    , mMonitor(new Akonadi::Monitor(this))
    , mFolderView(new QTreeView(this))
    , mSearch(new QLineEdit(this))
    , mNoteView(new QListView(this))
    , mEditor(new QPlainTextEdit(this))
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
    mFolderView->setObjectName(u"noteFolders"_s);
    mFolderView->setAccessibleName(i18nc("@info:whatsthis", "Note folders"));
    mFolderView->setModel(folders);
    mFolderView->header()->setVisible(false);
    connect(folders, &QAbstractItemModel::rowsInserted, this, [this]() {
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
    mNoteView->setObjectName(u"noteList"_s);
    mNoteView->setAccessibleName(i18nc("@info:whatsthis", "Notes"));
    mNoteView->setModel(mNotes);
    mNoteView->setUniformItemSizes(true);
    connect(mNoteView->selectionModel(), &QItemSelectionModel::currentChanged, this, &NotesWorkspace::showNote);
    mSearch->setObjectName(u"noteSearch"_s);
    mSearch->setPlaceholderText(i18nc("@info:placeholder", "Search notes…"));
    mSearch->setClearButtonEnabled(true);
    connect(mSearch, &QLineEdit::textChanged, mNotes, &NoteListModel::setSearchText);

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
    folderLayout->addWidget(mFolderView, 1);
    folderLayout->addWidget(mFolderButton);

    auto noteColumn = new QWidget(this);
    auto noteLayout = new QVBoxLayout(noteColumn);
    noteLayout->setContentsMargins({});
    noteLayout->addWidget(mSearch);
    noteLayout->addWidget(mNoteView, 1);
    noteLayout->addWidget(mNewButton);

    auto editorColumn = new QWidget(this);
    auto editorLayout = new QVBoxLayout(editorColumn);
    editorLayout->setContentsMargins({});
    editorLayout->addWidget(mEditor, 1);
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
        {folderColumn,
         [this]() {
             mFolderView->setFocus(Qt::OtherFocusReason);
         }},
        {noteColumn,
         [this]() {
             mNoteView->setFocus(Qt::OtherFocusReason);
         }},
        {editorColumn,
         [this]() {
             mEditor->setFocus(Qt::OtherFocusReason);
         }},
    });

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
        mInstance.setName(i18nc("@item account name", "Notes"));
        mInstance.synchronize();
    });
    job->start();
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
    });
}

void NotesWorkspace::newNote()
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
    note.setPayloadFromData(i18nc("@item the first line of a new note, a Markdown heading", "# New note").toUtf8() + "\n\n");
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
