/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "notefilter.h"
#include "notelinks.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/Collection>
#include <Akonadi/Item>

#include <QTimer>
#include <QWidget>

class KDescendantsProxyModel;
class KMessageWidget;
class QAbstractItemModel;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QMenu;
class QListView;
class QListWidget;
class QModelIndex;
class QPlainTextEdit;
class QPushButton;
class QToolButton;
class QTreeView;
class QTreeWidget;

namespace Akonadi
{
class EntityTreeModel;
class Monitor;
}

namespace KMail
{
class FolderAccordion;
class FeatureRegistry;
class LocalFirstProxyModel;
class NoteListModel;
class PinnedViews;
class NotePreview;

/**
 * The Notes area of the main window (roadmap M05 item 3, #307), over the
 * Markdown notes folder (#305).
 *
 * The folder and its subfolders are listed, then the chosen folder's notes,
 * then the chosen note's Markdown source in an editor that saves by itself.
 * Everything goes through Akonadi, so it works offline. When another program
 * changed a note while it was typed in here, the folder service keeps this
 * text as a conflict copy beside it, and the editor shows the file's version.
 *
 * The tags written in the notes are listed under the folders with their
 * counts (#327); choosing one lists the notes that carry it from every folder.
 * Links such as [[Plan]] open the note they name, and the notes that link to
 * the open one are listed below it (#329). Today opens the day's journal
 * note (#353).
 */
class NotesWorkspace final : public QWidget
{
    Q_OBJECT
public:
    explicit NotesWorkspace(QWidget *parent = nullptr);
    ~NotesWorkspace() override;

    /** Moves keyboard focus to the folder list, the workspace's primary column. */
    void focusPrimaryColumn();

    /** Whether the notes folder service is installed. */
    [[nodiscard]] static bool isBackendInstalled();
    /** Keeps @p registry's Notes availability in step with the service being installed. */
    static void trackBackend(FeatureRegistry *registry);

    /** How long after the last key press a note is saved. */
    static constexpr int saveDelayMs = 1000;

    /** How a note is shown: its Markdown source, formatted, or both side by side. */
    enum class Mode {
        Source,
        Preview,
        Split,
    };

protected:
    void hideEvent(QHideEvent *event) override;
    /** Takes files dropped on the editor as attachments. */
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void ensureResourceInstance();
    void chooseFolder();
    void newNote();
    /** Creates a note with @p text in the chosen folder, and opens it once it is listed. */
    void createNote(const QByteArray &text);
    /** Opens the note @p id, in its folder when the list does not show it; returns whether it did. */
    bool openNote(Akonadi::Item::Id id);
    /** Opens the note a [[link]] names, at @p heading when it has one (#30), or offers to create it. */
    void openLink(const QString &target, const QString &heading = {});
    /** Moves the editor and the preview to @p heading in the open note. */
    void jumpToHeading(const QString &heading);
    /** The note a link names, or an invalid item. */
    [[nodiscard]] Akonadi::Item noteFor(const NoteLinks::Link &link) const;
    /** Opens today's journal note, creating it in the Journal folder or the notes folder. */
    void openToday();
    void updateBacklinks();
    /** Lists the notes the open note's text links to, as it is typed. */
    void updateOutgoingLinks();
    void deleteNote();
    void showNote(const QModelIndex &index);
    void noteChanged(const Akonadi::Item &item);
    void save();
    void setStatus(const QString &text);
    void setMode(Mode mode);
    void updatePreview();
    /** The folder of the open note in the notes folder on this computer, or empty for another source's note. */
    [[nodiscard]] QString currentNoteFolder() const;
    /** Copies @p paths next to the open note and links them at the cursor (#29). */
    void attachFiles(const QStringList &paths);
    /** Asks the folder service where the notes are, for the preview's images. */
    void readVaultPath();
    void showError(const QString &message);
    /** Lists the tags of every note again, keeping the chosen one. */
    void updateTags();
    /** Lists the notes of every folder that carry @p tag. */
    void showTag(const QString &tag);
    /** Lists the chosen folder's notes again. */
    void showFolderNotes();
    /** Lists every note, the favorites, or the recent ones, from every folder (#568). */
    void showPinned(int view);
    /** Counts the notes of each pinned view again. */
    void updatePinnedCounts();
    /** Marks the note @p id as a favorite or not, and keeps the choice. */
    void setFavorite(qint64 id, bool favorite);
    /** Renames @p tag in every note that carries it, after showing which (#361). */
    void renameTag(const QString &tag);
    /** Fills the Filter menu (#521): tags, all or any, open checklist items, links, and when changed. */
    void fillFilterMenu(QMenu *menu);
    /** Lists only the notes @p filter accepts, and keeps it. */
    void setFilter(const NoteFilter &filter);
    /** Shows on the Filter button whether filters are on and how many notes match. */
    void updateFilterButton();

    Akonadi::AgentInstance mInstance;
    QToolButton *mAttachButton = nullptr;
    Akonadi::Monitor *const mMonitor;
    Akonadi::EntityTreeModel *mEntities = nullptr;
    /** The folders, Local Notes first (#456). */
    LocalFirstProxyModel *mFolders = nullptr;
    NoteListModel *mNotes = nullptr;
    /** The chosen folder's notes, and every note, for the note list to show. */
    QAbstractItemModel *mFolderNotes = nullptr;
    KDescendantsProxyModel *mAllNotes = nullptr;
    QTreeWidget *mTagView = nullptr;
    QLabel *mBacklinksLabel = nullptr;
    QListWidget *mBacklinks = nullptr;
    /** The notes the open note links to, including ones not created yet (#30). */
    QLabel *mOutgoingLabel = nullptr;
    QListWidget *mOutgoing = nullptr;
    QTimer mTagTimer;
    /** Every tag in the notes, for the Filter menu. */
    QStringList mKnownTags;
    QToolButton *mFilterButton = nullptr;
    QTreeView *const mFolderView;
    /** The folders in their column, with the accordion's headers (#556). */
    QWidget *mFolderColumn = nullptr;
    FolderAccordion *mAccordion = nullptr;
    /** All Notes, Favorites, and Recent above the folders (#568). */
    PinnedViews *mPinned = nullptr;
    QTimer mPinnedCountTimer;
    QLineEdit *const mSearch;
    QListView *const mNoteView;
    QPlainTextEdit *const mEditor;
    NotePreview *const mPreview;
    QButtonGroup *const mModes;
    QTimer mPreviewTimer;
    QString mVaultPath;
    QLabel *const mStatus;
    QPushButton *const mNewButton;
    QPushButton *mTodayButton = nullptr;
    QPushButton *const mDeleteButton;
    QPushButton *const mFolderButton;
    KMessageWidget *const mMessage;
    /** The note in the editor, with the revision the next save is based on. */
    Akonadi::Item mCurrent;
    bool mDirty = false;
    bool mLoading = false;
    int mSavesRunning = 0;
    QTimer mSaveTimer;
};
} // namespace KMail
