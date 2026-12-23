/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/AgentInstance>
#include <Akonadi/Item>

#include <QTimer>
#include <QWidget>

class KMessageWidget;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QListView;
class QModelIndex;
class QPlainTextEdit;
class QPushButton;
class QTreeView;

namespace Akonadi
{
class EntityTreeModel;
class Monitor;
}

namespace KMail
{
class FeatureRegistry;
class NoteListModel;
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

private:
    void ensureResourceInstance();
    void chooseFolder();
    void newNote();
    void deleteNote();
    void showNote(const QModelIndex &index);
    void noteChanged(const Akonadi::Item &item);
    void save();
    void setStatus(const QString &text);
    void setMode(Mode mode);
    void updatePreview();
    /** Asks the folder service where the notes are, for the preview's images. */
    void readVaultPath();
    void showError(const QString &message);

    Akonadi::AgentInstance mInstance;
    Akonadi::Monitor *const mMonitor;
    Akonadi::EntityTreeModel *mEntities = nullptr;
    NoteListModel *mNotes = nullptr;
    QTreeView *const mFolderView;
    QLineEdit *const mSearch;
    QListView *const mNoteView;
    QPlainTextEdit *const mEditor;
    NotePreview *const mPreview;
    QButtonGroup *const mModes;
    QTimer mPreviewTimer;
    QString mVaultPath;
    QLabel *const mStatus;
    QPushButton *const mNewButton;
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
