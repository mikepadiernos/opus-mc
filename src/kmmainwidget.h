/*
  This file is part of KMail, the KDE mail client.
  SPDX-FileCopyrightText: 2002 Don Sanders <sanders@kde.org>

  Based on the work of Stefan Taferner <taferner@kde.org>

  SPDX-License-Identifier: GPL-2.0-only
*/

#pragma once

#include "config-kmail.h"
#include "kmail_export.h"
#include "kmkernel.h" // for access to config
#include "kmreaderwin.h" //for inline actions

#include <MailCommon/FolderTreeWidget>

#include "messageactions.h"
#include "widgets/messagelistfactory.h"
#include "widgets/messageliststate.h"
#include "widgets/messagelistview.h"
#include <Akonadi/StandardMailActionManager>
#include <KXMLGUIClient>
#include <MailCommon/FolderSettings>
#include <MessageList/View>
#include <QHash>
#include <QPointer>
#include <QTimer>

#include <memory>
#include <optional>

#include <KAboutData>
namespace MailTransport
{
class Transport;
}
namespace Akonadi
{
class FavoriteCollectionsModel;
class Tag;
}

namespace KMime
{
class Message;
}
class QUrl;
class QVBoxLayout;
class QSplitter;
class QShowEvent;
class KMLaunchExternalComponent;
class DisplayMessageFormatActionMenu;
class QAction;
class KActionMenu;
class KToggleAction;
class KMMetaFilterActionCommand;
class CollectionPane;
class KMCommand;
class KMMoveCommand;
class KMTrashMsgCommand;
class KRecentFilesMenu;
class ManageShowCollectionProperties;
class KActionMenuTransport;
class KActionMenuAccount;
class ZoomLabelWidget;
class HistoryClosedReaderMenu;
class KActionCollection;
namespace WebEngineViewer
{
class WebHitTestResult;
}

namespace KMail
{
class AccountColors;
class AddressBookPhotos;
class ColumnNavigator;
class FolderColumns;
class MessageContactsSelector;
class FilterTabBar;
class FilterTabMemory;
class SearchFieldAction;
class SearchFieldActions;
class StatusFilterActions;
class MessageListToolBar;
class FolderAccordion;
class SearchWindowDialog;
class VacationScriptIndicatorWidget;
class TagActionManager;
class FolderShortcutActionManager;
}

namespace KSieveCore
{
class SieveImapPasswordProvider;
}

namespace KSieveUi
{
class ManageSieveScriptsDialog;
class VacationManager;
}
namespace MailCommon
{
class FolderSelectionDialog;
class FavoriteCollectionWidget;
class MailFilter;
}
class QStatusBar;
class KMailPluginCheckBeforeDeletingManagerInterface;
class CollectionSwitcherTreeViewManager;
class KMAIL_EXPORT KMMainWidget : public QWidget
{
    Q_OBJECT

public:
    KMMainWidget(QWidget *parent,
                 KXMLGUIClient *aGUIClient,
                 KActionCollection *actionCollection,
                 const KSharedConfig::Ptr &config = KMKernel::self()->config());
    ~KMMainWidget() override;
    void destruct();

    /** Read configuration options before widgets are created. */
    void readPreConfig();

    /** Read configuration for current folder. */
    void readFolderConfig();

    /** Write configuration for current folder. */
    void writeFolderConfig();

    /** Read configuration options after widgets are created. */
    void readConfig();

    /** Write configuration options. */
    void writeConfig(bool force = true);

    void writeReaderConfig();

    /** Easy access to main components of the window. */
    [[nodiscard]] KMReaderWin *messageView() const;
    /** The message list the window shows (#401). */
    [[nodiscard]] KMail::MessageListView *messageList() const;
    /** Which message list the window shows (#401). */
    [[nodiscard]] KMail::MessageListKind messageListKind() const;
    /**
     * Shows the @p kind message list and saves the choice, keeping the folder,
     * the selected messages, the search and status filters, and the focus
     * (#401). View > Message List and Settings both come here.
     */
    void setMessageListKind(KMail::MessageListKind kind);
    /** Access to the header list pane, for what only the Classic message list has; null while the Opus MC list is shown. */
    CollectionPane *messageListPane() const;

    [[nodiscard]] Akonadi::Collection currentCollection() const;
    [[nodiscard]] QSharedPointer<MailCommon::FolderSettings> currentFolder() const;

    QAction *action(const QString &name);

    QAction *sendQueuedAction() const;

    KActionMenuTransport *sendQueueViaMenu() const;

    /**
      Returns a list of all KMMainWidgets. Warning, the list itself can be 0.
      @return the list of all main widgets, or 0 if it is not yet initialized
    */
    static const KMMainWidget *mainWidgetList();

    [[nodiscard]] QWidget *vacationScriptIndicator() const;
    [[nodiscard]] QWidget *dkimWidgetInfo() const;
    [[nodiscard]] MailCommon::FolderTreeView *folderTreeView() const;
    /** The account colors the folder accordion and the Accounts window share. */
    [[nodiscard]] KMail::AccountColors *accountColors() const;

    /** Returns the XML GUI client. */
    KXMLGUIClient *guiClient() const;

    [[nodiscard]] KMail::TagActionManager *tagActionManager() const;

    [[nodiscard]] KMail::FolderShortcutActionManager *folderShortcutActionManager() const;
    void savePaneSelection();

    void updatePaneTagComboBox();

    void addRecentFile(const QUrl &mUrl);
    void updateQuickSearchLineText();

    void populateMessageListStatusFilterCombo();
    void initializePluginActions();

    [[nodiscard]] Akonadi::Item::List currentSelection() const;

    [[nodiscard]] QString fullCollectionPath() const;

    void initializeFilterActions(bool clearFilter);
    /** Clear and create actions for marked filters */
    void clearFilterActions();
    /**
     * Convenience function to get the action collection in a list.
     *
     * @return a list of action collections. The list only has one item, and
     *         that is the action collection of this main widget as returned
     *         by actionCollection().
     */
    [[nodiscard]] QList<KActionCollection *> actionCollections() const;
    void refreshMessageListSelection();
    [[nodiscard]] Akonadi::StandardMailActionManager *standardMailActionManager() const;
    [[nodiscard]] QAction *akonadiStandardAction(Akonadi::StandardActionManager::Type type) const;
    [[nodiscard]] QAction *akonadiStandardAction(Akonadi::StandardMailActionManager::Type type) const;
    [[nodiscard]] QWidget *zoomLabelIndicator() const;

    void clearPluginActions();

    /**
     * Updates the View > Folder Sections actions from the folder accordion and
     * plugs the account sections into the menu again, also after the GUI is
     * rebuilt.
     */
    void updateFolderSectionActions();

    /** The message list's Search and Status Filters toolbars and filter tabs (#237), for Settings (#408); each may be null. */
    [[nodiscard]] KMail::MessageListToolBar *searchToolBar() const;
    [[nodiscard]] KMail::MessageListToolBar *statusFiltersToolBar() const;
    [[nodiscard]] KMail::FilterTabBar *filterTabBar() const;

    void replyMessageTo(const Akonadi::Item &item, bool replyToAll);

    void replyMessage(const Akonadi::Item &item,
                      MessageComposer::ReplyStrategy strategy,
                      const QString &selection = QString(),
                      const QString &templateName = QString());

public Q_SLOTS:

    /**
      Open a separate viewer window containing the specified message.
    */
    void slotMessageActivated(const Akonadi::Item &);

    /**
      Opens mail in the internal viewer.
    */
    void slotMessageSelected(const Akonadi::Item &);

    void slotItemsFetchedForActivation(KMCommand *command);
    void slotMessageStatusChangeRequest(const Akonadi::Item &, const Akonadi::MessageStatus &, const Akonadi::MessageStatus &);

    /** Adds if not existing/removes if existing the tag identified by @p aLabel
        in all selected messages */
    void slotUpdateMessageTagList(const Akonadi::Tag &tag);

    void slotSelectCollectionFolder(const Akonadi::Collection &col);

    void slotUpdateConfig();
Q_SIGNALS:
    void captionChangeRequest(const QString &caption);
    void recreateGui();

protected:
    void showEvent(QShowEvent *event) override;

private:
    /** Shows or hides the folder list and favourite folders, as View > Show Folder List chooses. */
    KMAIL_NO_EXPORT void applyFolderListVisibility();
    /**
     * Shows the message preview in its last shown position, or hides it, by
     * changing the Message preview pane setting, and lays out every main
     * window again.
     */
    KMAIL_NO_EXPORT void setMessagePreviewShown(bool shown);
    KMAIL_NO_EXPORT void assignLoadExternalReference();
    KMAIL_NO_EXPORT KMail::MessageActions *messageActions() const;

    KMAIL_NO_EXPORT KActionMenu *filterMenu() const;

    KMAIL_NO_EXPORT KActionMenu *mailingListActionMenu() const;

    // Moving messages around
    /**
     * This will ask for a destination folder and move the currently selected
     * messages (in MessageListView) into it.
     */
    KMAIL_NO_EXPORT void slotMoveSelectedMessageToFolder();

    // Copying messages around

    /**
     * This will ask for a destination folder and copy the currently selected
     * messages (in MessageListView) into it.
     */
    KMAIL_NO_EXPORT void slotCopySelectedMessagesToFolder();
    /**
     * Implements the "move to trash" action
     */
    KMAIL_NO_EXPORT void slotTrashSelectedMessages();

    KMAIL_NO_EXPORT void slotCheckMail();
    KMAIL_NO_EXPORT void slotCheckMailOnStartup();

    /** Trigger the dialog for editing out-of-office scripts.  */
    KMAIL_NO_EXPORT void slotEditVacation(const QString &serverName);

    KMAIL_NO_EXPORT void slotStartCheckMail();
    KMAIL_NO_EXPORT void slotEndCheckMail();
    KMAIL_NO_EXPORT void restoreCollectionFolderViewConfig();
    KMAIL_NO_EXPORT void applyFolderIconSize();
    /** Update message actions */
    KMAIL_NO_EXPORT void updateMessageActions(bool fast = false);
    KMAIL_NO_EXPORT void updateMessageActionsDelayed();
    /**
      Update message menu
    */
    KMAIL_NO_EXPORT void updateMessageMenu();

    KMAIL_NO_EXPORT void slotRemoveDuplicates();

    /**
      Start a timer to update message actions
    */
    KMAIL_NO_EXPORT void startUpdateMessageActionsTimer();
    KMAIL_NO_EXPORT void slotSelectMoreMessageTagList();
    KMAIL_NO_EXPORT void setupActions();
    /** Creates the window's widgets; @p restoreListSession as for createMessageList(). */
    KMAIL_NO_EXPORT void createWidgets(bool restoreListSession = true);
    KMAIL_NO_EXPORT void deleteWidgets();
    /**
     * Creates the message list the settings choose, with the Classic list's
     * pane when it is that one, without placing its widget (#401). When
     * switching, @p restoreSession is false: restoring the pane's tabs would
     * select their folders in the folder list.
     */
    KMAIL_NO_EXPORT void createMessageList(bool restoreSession = true);
    /** Connects the message list's signals, and sets up what only the Classic list's pane has. */
    KMAIL_NO_EXPORT void connectMessageList();
    /** Creates View > Message List and its Opus MC and Classic choices, once. */
    KMAIL_NO_EXPORT void setupMessageListChoice();
    /** Fills View > Message List: the two lists, then the Classic list's tab commands while it is shown. */
    KMAIL_NO_EXPORT void fillMessageListMenu();
    /** What a switch of message lists carries over: the list's state, with the status filters and Lock Search. */
    [[nodiscard]] KMAIL_NO_EXPORT KMail::MessageListState captureMessageListState() const;
    /**
     * Lets the toolbars, status filters, and filter tabs go of the list's
     * search row before the list goes, without the folder's filter tab
     * following the emptied filters.
     */
    KMAIL_NO_EXPORT void releaseSearchRow();
    /**
     * Shows @p state's folder in the new list without pre-selection, selects
     * its messages once they load, then puts the search and filters back, and
     * the focus (#401).
     */
    KMAIL_NO_EXPORT void restoreMessageListState(const KMail::MessageListState &state);
    /** Puts @p state's search with its "Search in" choice, status filters, and Lock Search into the list, each unless in @p changes. */
    KMAIL_NO_EXPORT void restoreMessageListSearch(const KMail::MessageListState &state, const KMail::MessageListState::Changes &changes);
    KMAIL_NO_EXPORT void layoutSplitters();
    /** Creates the Search and Status filters toolbars in the message-list column, from their saved layouts (#237). */
    KMAIL_NO_EXPORT void createMessageListToolBars();
    /**
     * Puts the message-list toolbars and the filter tabs above or below the
     * message list, the tabs nearest it, then the status filters. While the
     * filter tabs are on, the Status filters toolbar is hidden.
     */
    KMAIL_NO_EXPORT void placeMessageListToolBars();
    /** Applies the message list's row spacing (#223) to every tab's list. */
    KMAIL_NO_EXPORT void applyMessageListSpacing();
    /** Shades every other row of every tab's list, or none, as set in Settings. */
    KMAIL_NO_EXPORT void applyMessageListStripes();
    /** Shows or hides the sender pictures beside every tab's message list, in the chosen shape (#425). */
    KMAIL_NO_EXPORT void applySenderAvatars();
    /** Marks every tab's message list, so its selected rows follow the Selected rows setting (#434). */
    KMAIL_NO_EXPORT void markMessageLists();
    /** Hides the search rows' own buttons, and follows the current tab's row and search field. */
    KMAIL_NO_EXPORT void bindStatusFilters();
    /**
     * Chooses the current folder's filter tab, or All with a status message
     * saying why its tab cannot filter it. While the search is locked, the
     * filter stays as it is.
     */
    KMAIL_NO_EXPORT void restoreFilterTab();
    KMAIL_NO_EXPORT void newFromTemplate(const Akonadi::Item &);
    KMAIL_NO_EXPORT void moveSelectedMessagesToFolder(const Akonadi::Collection &dest);
    KMAIL_NO_EXPORT void copySelectedMessagesToFolder(const Akonadi::Collection &dest);
    KMAIL_NO_EXPORT KActionCollection *actionCollection() const;

    KMAIL_NO_EXPORT void updateHtmlMenuEntry();

    KMAIL_NO_EXPORT void updateMoveAction(const Akonadi::CollectionStatistics &statistic);
    KMAIL_NO_EXPORT void updateMoveAction(bool hasUnreadMails);

    KMAIL_NO_EXPORT void updateAllToTrashAction(qint64 statistics);

    /** Get override character encoding. */
    [[nodiscard]] KMAIL_NO_EXPORT QString overrideEncoding() const;

    KMAIL_NO_EXPORT void moveMessageSelected(KMail::MessageListView::MessageSet ref, const Akonadi::Collection &dest, bool confirmOnDeletion = true);

    KMAIL_NO_EXPORT void copyMessageSelected(const Akonadi::Item::List &selectMsg, const Akonadi::Collection &dest);

    /**
     * Move the messages referenced by the specified set to trash.
     * The set parameter must not be null and the ownership is passed
     * to this function.
     */
    KMAIL_NO_EXPORT void trashMessageSelected(KMail::MessageListView::MessageSet ref);
    /**
     * Set the status of the messages referenced by the specified set, eventually toggling it.
     * The set parameter must not be null and the ownership is passed to this function.
     */
    KMAIL_NO_EXPORT void setMessageSetStatus(const Akonadi::Item::List &select, Akonadi::MessageStatus status, bool toggle);
    /**
     * Toggles a tag for the messages referenced by the specified set.
     * The set parameter must not be null and the ownership is passed to this function.
     */
    KMAIL_NO_EXPORT void toggleMessageSetTag(const Akonadi::Item::List &select, const Akonadi::Tag &tag);
    /**
     * This applies setMessageSetStatus() on the current thread.
     */
    KMAIL_NO_EXPORT void setCurrentThreadStatus(Akonadi::MessageStatus status, bool toggle);

    KMAIL_NO_EXPORT void applyFilters(const Akonadi::Item::List &selectedMessages);
    KMAIL_NO_EXPORT void applyFilters(const Akonadi::Collection::List &selectedCols);
    KMAIL_NO_EXPORT void applyFilter(const Akonadi::Collection::List &selectedCols, const QString &filter);

    /**
     * Internal helper that creates the folder selection dialog used for the
     * move and copy to folder actions on demand. Only folders where items can
     * be added are listed.
     */
    KMAIL_NO_EXPORT MailCommon::FolderSelectionDialog *moveOrCopyToDialog();

    /**
     * Internal helper that creates the folder selection dialog used for
     * jumping to folders, or adding them as favourites. All folders are listed.
     */
    KMAIL_NO_EXPORT MailCommon::FolderSelectionDialog *selectFromAllFoldersDialog();

    /**
     * Internal helper that applies the current settings so the
     * favorite folder view.
     */
    KMAIL_NO_EXPORT void refreshFavoriteFoldersViewProperties();

    KMAIL_NO_EXPORT void openFilterDialog(const QByteArray &field, const QString &value);

    KMAIL_NO_EXPORT void showMessagePopup(const Akonadi::Item &msg,
                                          const QUrl &aUrl,
                                          const QUrl &imageUrl,
                                          const QPoint &aPoint,
                                          bool contactAlreadyExists,
                                          bool uniqueContactFound,
                                          const WebEngineViewer::WebHitTestResult &result);

    KMAIL_NO_EXPORT void setZoomChanged(qreal zoomFactor);

private Q_SLOTS:
    KMAIL_NO_EXPORT void updateFileMenu();
    KMAIL_NO_EXPORT void slotFilter();
    KMAIL_NO_EXPORT void slotManageSieveScripts();
    KMAIL_NO_EXPORT void slotCompose();
    /** Shows the chosen message in the preview and focuses it, for Enter in the list; false without a preview. */
    KMAIL_NO_EXPORT bool openInPreview();
    /** Starts a reply to the previewed message for Enter in the preview, unless a link or button in it has focus. */
    KMAIL_NO_EXPORT bool replyFromPreview(QWidget *target);
    /** Lists the previewed message's people to write to, for Space in the preview (#534), unless a link or button in it has focus. */
    KMAIL_NO_EXPORT bool showMessageContacts(QWidget *target);
    KMAIL_NO_EXPORT void slotPostToML();
    KMAIL_NO_EXPORT void slotExpireFolder();
    KMAIL_NO_EXPORT void slotExpireAll();
    KMAIL_NO_EXPORT void slotArchiveFolder();
    KMAIL_NO_EXPORT void slotRemoveFolder();
    KMAIL_NO_EXPORT void slotEmptyFolder();
    KMAIL_NO_EXPORT void slotClearCurrentFolder();
    KMAIL_NO_EXPORT void slotAddFavoriteFolder();
    KMAIL_NO_EXPORT void slotShowSelectedFolderInPane();
    KMAIL_NO_EXPORT void slotOverrideHtmlLoadExt();
    KMAIL_NO_EXPORT void slotUseTemplate();
    KMAIL_NO_EXPORT void slotTrashThread();
    KMAIL_NO_EXPORT void slotDeleteThread(bool confirmDelete); // completely delete thread
    KMAIL_NO_EXPORT void slotUndo();
    KMAIL_NO_EXPORT void slotRedo();
    KMAIL_NO_EXPORT void slotReadOn();
    KMAIL_NO_EXPORT void slotSaveMsg();
    KMAIL_NO_EXPORT void slotOpenMsg();
    KMAIL_NO_EXPORT void slotSaveAttachments();
    KMAIL_NO_EXPORT void slotDeleteAttachments();
    KMAIL_NO_EXPORT void slotJumpToFolder();
    /** Enables the Go menu's folder role entries for the current folder's account. */
    KMAIL_NO_EXPORT void updateFolderRoleActions();
    KMAIL_NO_EXPORT void slotCheckVacation();
    KMAIL_NO_EXPORT void slotDebugSieve();
    KMAIL_NO_EXPORT void slotApplyFilters();
    KMAIL_NO_EXPORT void slotApplyFiltersOnFolder(bool recursive);
    KMAIL_NO_EXPORT void slotApplyFilterOnFolder(bool recursive);
    KMAIL_NO_EXPORT void slotExpandThread();
    KMAIL_NO_EXPORT void slotExpandAllThreads();
    KMAIL_NO_EXPORT void slotCollapseThread();
    KMAIL_NO_EXPORT void slotCollapseAllThreads();
    KMAIL_NO_EXPORT void slotSetThreadStatusUnread();
    KMAIL_NO_EXPORT void slotSetThreadStatusRead();
    KMAIL_NO_EXPORT void slotSetThreadStatusImportant();
    KMAIL_NO_EXPORT void slotSetThreadStatusToAct();
    KMAIL_NO_EXPORT void slotSetThreadStatusWatched();
    KMAIL_NO_EXPORT void slotSetThreadStatusIgnored();
    KMAIL_NO_EXPORT void slotSendQueued();
    KMAIL_NO_EXPORT void slotSendQueuedVia(MailTransport::Transport *transport);
    KMAIL_NO_EXPORT void slotOnlineStatus();
    KMAIL_NO_EXPORT void slotUpdateOnlineStatus(KMailSettings::EnumNetworkState::type);
    KMAIL_NO_EXPORT void slotMessagePopup(const Akonadi::Item &aMsg, const WebEngineViewer::WebHitTestResult &result, QPoint aPoint);
    KMAIL_NO_EXPORT void slotContactSearchJobForMessagePopupDone(KJob *job);
    KMAIL_NO_EXPORT void slotSelectAllMessages();
    KMAIL_NO_EXPORT void slotFocusQuickSearch();

    KMAIL_NO_EXPORT void slotShowWhatsNews();
    KMAIL_NO_EXPORT void slotShowStartupFolder();
    KMAIL_NO_EXPORT void slotCopyDecryptedTo(QAction *action);

    /** Message navigation */
    KMAIL_NO_EXPORT void slotSelectNextMessage();
    KMAIL_NO_EXPORT void slotExtendSelectionToNextMessage();
    KMAIL_NO_EXPORT void slotSelectNextUnreadMessage();
    KMAIL_NO_EXPORT void slotSelectPreviousMessage();
    KMAIL_NO_EXPORT void slotExtendSelectionToPreviousMessage();
    KMAIL_NO_EXPORT void slotSelectPreviousUnreadMessage();
    KMAIL_NO_EXPORT void slotFocusOnNextMessage();
    KMAIL_NO_EXPORT void slotFocusOnPrevMessage();
    KMAIL_NO_EXPORT void slotSelectFirstMessage();
    KMAIL_NO_EXPORT void slotSelectLastMessage();
    KMAIL_NO_EXPORT void slotSelectFocusedMessage();

    KMAIL_NO_EXPORT void slotNextUnreadFolder();
    /** Focuses the message list when the current folder is no longer @p before. */
    KMAIL_NO_EXPORT void focusMessageListAfterFolderJump(const Akonadi::Collection &before);
    KMAIL_NO_EXPORT void slotPrevUnreadFolder();

    /** etc. */
    KMAIL_NO_EXPORT void slotDisplayCurrentMessage();

    KMAIL_NO_EXPORT void slotShowNewFromTemplate();
    KMAIL_NO_EXPORT void slotDelayedShowNewFromTemplate(KJob *);
    KMAIL_NO_EXPORT void slotNewFromTemplate(QAction *);

    /** Update the undo action */
    KMAIL_NO_EXPORT void slotUpdateUndoText(const QString &text);
    KMAIL_NO_EXPORT void slotUpdateRedoText(const QString &text);

    /** Update html and threaded messages preferences in Folder menu. */
    KMAIL_NO_EXPORT void updateFolderMenu();

    /** Settings menu */

    /** XML-GUI stuff */
    KMAIL_NO_EXPORT void slotEditNotifications();

    /** Slot to reply to a message */
    KMAIL_NO_EXPORT void slotCustomReplyToMsg(const QString &tmpl);
    KMAIL_NO_EXPORT void slotCustomReplyAllToMsg(const QString &tmpl);
    KMAIL_NO_EXPORT void slotForwardInlineMsg();
    KMAIL_NO_EXPORT void slotForwardAttachedMessage();
    KMAIL_NO_EXPORT void slotRedirectMessage();
    KMAIL_NO_EXPORT void slotNewMessageToRecipients();
    KMAIL_NO_EXPORT void slotCustomForwardMsg(const QString &tmpl);
    KMAIL_NO_EXPORT void slotSubjectFilter();
    KMAIL_NO_EXPORT void slotFromFilter();
    KMAIL_NO_EXPORT void slotToFilter();

    KMAIL_NO_EXPORT void slotConfigChanged();

    /** Show a splash screen for the longer-lasting operation */
    KMAIL_NO_EXPORT void slotShowBusySplash();

    /**
      Show a message screen explaining that we are currently offline, when
      an online folder is selected.
    */
    KMAIL_NO_EXPORT void showOfflinePage();
    KMAIL_NO_EXPORT void showResourceOfflinePage();
    KMAIL_NO_EXPORT void updateVacationScriptStatus(bool active, const QString &serverName = QString());

    KMAIL_NO_EXPORT void slotItemAdded(const Akonadi::Item &, const Akonadi::Collection &col);
    KMAIL_NO_EXPORT void slotItemRemoved(const Akonadi::Item &);
    KMAIL_NO_EXPORT void slotItemMoved(const Akonadi::Item &item, const Akonadi::Collection &from, const Akonadi::Collection &to);
    KMAIL_NO_EXPORT void slotCollectionStatisticsChanged(Akonadi::Collection::Id, const Akonadi::CollectionStatistics &);

    KMAIL_NO_EXPORT void slotAkonadiStandardActionUpdated();
    KMAIL_NO_EXPORT void slotCollectionChanged(const Akonadi::Collection &, const QSet<QByteArray> &);
    KMAIL_NO_EXPORT void slotCreateNewTab(bool);
    KMAIL_NO_EXPORT void slotUpdateActionsAfterMailChecking();
    KMAIL_NO_EXPORT void slotCreateAddressBookContact();
    KMAIL_NO_EXPORT void slotOpenRecentMessage(const QUrl &url);

    KMAIL_NO_EXPORT void slotMoveMessageToTrash();
    /**
     * Called when a "move to trash" operation is completed. @p origin is the
     * message list that made the command's message set; a switch between the
     * lists may have replaced it since (#401).
     */
    KMAIL_NO_EXPORT void slotTrashMessagesCompleted(KMTrashMsgCommand *command, const QPointer<KMail::MessageListView> &origin);

    /**
     * Called when a "move" operation is completed, with the list that made its
     * message set, as for slotTrashMessagesCompleted().
     */
    KMAIL_NO_EXPORT void slotMoveMessagesCompleted(KMMoveCommand *command, const QPointer<KMail::MessageListView> &origin);

    /**
     * Called when a "copy" operation is completed
     */
    KMAIL_NO_EXPORT void slotCopyMessagesCompleted(KMCommand *command);

    KMAIL_NO_EXPORT void slotRequestFullSearchFromQuickSearch();
    KMAIL_NO_EXPORT void slotFolderChanged(const Akonadi::Collection &);
    KMAIL_NO_EXPORT void slotCollectionFetched(int collectionId);

    KMAIL_NO_EXPORT void itemsReceived(const Akonadi::Item::List &list);
    KMAIL_NO_EXPORT void itemsFetchDone(KJob *job);

    KMAIL_NO_EXPORT void slotServerStateChanged(Akonadi::ServerManager::State state);
    KMAIL_NO_EXPORT void slotArchiveMails();
    KMAIL_NO_EXPORT void slotChangeDisplayMessageFormat(MessageViewer::Viewer::DisplayFormatMessage format);

    KMAIL_NO_EXPORT void slotCollectionRemoved(const Akonadi::Collection &col);
    KMAIL_NO_EXPORT void slotCcFilter();
    KMAIL_NO_EXPORT void slotDeleteMessages();

    KMAIL_NO_EXPORT void slotMarkAllMessageAsReadInCurrentFolderAndSubfolder();
    KMAIL_NO_EXPORT void slotRemoveDuplicateRecursive();
    KMAIL_NO_EXPORT void slotRedirectCurrentMessage();
    KMAIL_NO_EXPORT void slotEditCurrentVacation();
    KMAIL_NO_EXPORT void slotReplyMessageTo(const std::shared_ptr<KMime::Message> &message, bool replyToAll);

private:
    KMAIL_NO_EXPORT void slotSetFocusToViewer();
    KMAIL_NO_EXPORT void deleteSelectedMessages(bool confirmDelete); // completely delete message
    [[nodiscard]] KMAIL_NO_EXPORT bool showSearchDialog();
    KMAIL_NO_EXPORT void clearCurrentFolder();
    KMAIL_NO_EXPORT void setCurrentCollection(const Akonadi::Collection &col);
    KMAIL_NO_EXPORT void showMessageActivities(const QString &str);
    KMAIL_NO_EXPORT void slotPageIsScrolledToBottom(bool isAtBottom);
    KMAIL_NO_EXPORT void setupUnifiedMailboxChecker();
    KMAIL_NO_EXPORT QAction *filterToAction(MailCommon::MailFilter *filter);
    [[nodiscard]] KMAIL_NO_EXPORT Akonadi::Collection::List applyFilterOnCollection(bool recursive);
    KMAIL_NO_EXPORT void setShowStatusBarMessage(const QString &msg);
    KMAIL_NO_EXPORT void slotRestartAccount();
    KMAIL_NO_EXPORT void slotAccountSettings();
    KMAIL_NO_EXPORT void updateDisplayFormatMessage();
    KMAIL_NO_EXPORT void slotHistorySwitchFolder(const Akonadi::Collection &collection);
    KMAIL_NO_EXPORT void redoSwitchFolder();
    KMAIL_NO_EXPORT void undoSwitchFolder();
    KMAIL_NO_EXPORT void updateMoveAllToTrash();
    KMAIL_NO_EXPORT void slotClearFolder();
    KMAIL_NO_EXPORT void slotClearCacheDone();
    KMAIL_NO_EXPORT void slotClearFolderAndSubFolders();
    KMAIL_NO_EXPORT void slotRestoreClosedMessage(Akonadi::Item::Id id);
    KMAIL_NO_EXPORT void slotHistoryClosedReaderChanged();
    KMAIL_NO_EXPORT void slotExpandAll();
    KMAIL_NO_EXPORT void slotCollapseAll();

    // Message actions
    QAction *mDeleteAction = nullptr;
    QAction *mTrashThreadAction = nullptr;
    QAction *mDeleteThreadAction = nullptr;
    QAction *mSaveAsAction = nullptr;
    QAction *mApplyAllFiltersAction = nullptr;
    QAction *mSaveAttachmentsAction = nullptr;
    QAction *mDeleteAttachmentsAction = nullptr;
    QAction *mOpenAction = nullptr;
    QAction *mMoveMsgToFolderAction = nullptr;
    QAction *mCollectionProperties = nullptr;
    QAction *mSendQueued = nullptr;
    QAction *mArchiveAction = nullptr;
    QAction *mSelectAllMessages = nullptr;
    KActionMenuTransport *mSendActionMenu = nullptr;
    QAction *mRestartAccountSettings = nullptr;
    // Filter actions
    KActionMenu *mFilterMenu = nullptr;
    QAction *mExpireConfigAction = nullptr;
    KActionMenu *mApplyFilterFolderActionsMenu = nullptr;
    KActionMenu *mApplyFilterFolderRecursiveActionsMenu = nullptr;
    QAction *mApplyAllFiltersFolderAction = nullptr;
    QAction *mApplyAllFiltersFolderRecursiveAction = nullptr;
    // Custom template actions menu
    KActionMenu *mTemplateMenu = nullptr;

    KActionMenu *mThreadStatusMenu = nullptr;
    KActionMenu *mApplyFilterActionsMenu = nullptr;
    QAction *mCopyActionMenu = nullptr;
    QAction *mMoveActionMenu = nullptr;
    QAction *mCopyDecryptedActionMenu = nullptr;
    QAction *mMarkThreadAsReadAction = nullptr;
    QAction *mMarkThreadAsUnreadAction = nullptr;
    KToggleAction *mToggleThreadImportantAction = nullptr;
    KToggleAction *mToggleThreadToActAction = nullptr;

    KToggleAction *mWatchThreadAction = nullptr;
    KToggleAction *mIgnoreThreadAction = nullptr;

    MailCommon::FavoriteCollectionWidget *mFavoriteCollectionsView = nullptr;
    Akonadi::FavoriteCollectionsModel *mFavoritesModel = nullptr;
    KMReaderWin *mMsgView = nullptr;
    KMail::ColumnNavigator *mColumnNavigator = nullptr;
    KMail::MessageContactsSelector *mMessageContacts = nullptr;
    QSplitter *mSplitter1 = nullptr;
    QSplitter *mSplitter2 = nullptr;
    QSplitter *mFolderViewSplitter = nullptr;
    Akonadi::Collection mTemplateFolder;
    bool mLongFolderList = false;
    bool mStartupDone = false;
    bool mWasEverShown = false;
    bool mHtmlGlobalSetting = false;
    bool mHtmlLoadExtGlobalSetting = false;
    bool mFolderHtmlLoadExtPreference = false;
    bool mReaderWindowActive = true;
    bool mReaderWindowBelow = true;
    bool mEnableFavoriteFolderView = false;
    bool mEnableFolderQuickSearch = false;

    QPointer<KMail::SearchWindowDialog> mSearchWinDlg;

    QAction *mExpireFolderAction = nullptr;
    QAction *mFolderMailingListPropertiesAction = nullptr;
    QAction *mShowFolderShortcutDialogAction = nullptr;
    QAction *mArchiveFolderAction = nullptr;
    QAction *mMessageNewList = nullptr;
    KToggleAction *mPreferHtmlLoadExtAction = nullptr;

    QTimer *menutimer = nullptr;
    QTimer *mShowBusySplashTimer = nullptr;

    KSieveUi::VacationManager *mVacationManager = nullptr;
    KActionCollection *mActionCollection = nullptr;
    QAction *const mToolbarActionSeparator;
    QVBoxLayout *mTopLayout = nullptr;
    bool mDestructCalled = false;
    QList<QAction *> mFilterMenuActions;
    QList<QAction *> mFilterFolderMenuActions;
    QList<QAction *> mFilterFolderMenuRecursiveActions;
    QList<QAction *> mFilterTBarActions;
    QList<KMMetaFilterActionCommand *> mFilterCommands;

    KMail::TagActionManager *mTagActionManager = nullptr;
    KMail::FolderShortcutActionManager *mFolderShortcutActionManager = nullptr;
    KSharedConfig::Ptr mConfig;
    KXMLGUIClient *mGUIClient = nullptr;

    KMail::MessageActions *mMsgActions = nullptr;
    Akonadi::StandardMailActionManager *mAkonadiStandardActionManager = nullptr;
    CollectionPane *mMessagePane = nullptr;
    /**
     * The message list behind its interface (#401): the Classic list, wrapping mMessagePane and owned by it, or the
     * Opus MC list, owned by this widget, while mMessagePane is null. mMessagePane stays for what only the Classic list
     * has: its tabs, its XML GUI client, and its list views' styling.
     */
    QPointer<KMail::MessageListView> mMessageList;
    /**
     * A switch's state still being put back (#401): the selection, then the search, wait for the new list's
     * messages. Switching again meanwhile carries this over rather than the half-loaded list's.
     */
    std::optional<KMail::MessageListState> mCarriedListState;
    /** What the user changed while mCarriedListState waits; also tells its restore apart. */
    std::shared_ptr<KMail::MessageListState::Changes> mCarriedChanges;
    KMail::MessageListKind mMessageListKind = KMail::MessageListKind::Classic;
    /** View > Message List, kept across switches and layout changes, and its two choices. */
    KActionMenu *mMessageListMenu = nullptr;
    /** The Classic list's pane's own View > Message List, out of the menus, whose tab commands mMessageListMenu shows. */
    QPointer<KActionMenu> mPaneMessageListMenu;
    KToggleAction *mOpusMessageListAction = nullptr;
    KToggleAction *mClassicMessageListAction = nullptr;
    /** The message list with the toolbars above and below it (#237). */
    QPointer<QWidget> mMessageListColumn;
    QPointer<KMail::MessageListToolBar> mStatusFiltersToolBar;
    KMail::StatusFilterActions *mStatusFilters = nullptr;
    KMail::SearchFieldActions *mSearchFieldActions = nullptr;
    QPointer<KMail::MessageListToolBar> mSearchToolBar;
    KMail::SearchFieldAction *mSearchField = nullptr;
    QPointer<KMail::FilterTabBar> mFilterTabs;
    QPointer<KMail::FilterTabMemory> mFilterTabMemory;
    QSharedPointer<MailCommon::FolderSettings> mCurrentFolderSettings;

    MailCommon::FolderTreeWidget *mFolderTreeWidget = nullptr;
    KMail::FolderAccordion *mFolderAccordion = nullptr;
    /** Subfolders in columns beside the messages, when View > Folder Columns is on (#546). */
    KMail::FolderColumns *mFolderColumns = nullptr;
    KMail::AccountColors *mAccountColors = nullptr;
    KMail::AddressBookPhotos *mAddressBookPhotos = nullptr;
    /** Go menu entries for Inbox, Drafts, Sent, Archive, Junk, and Trash, in that order. */
    QList<QAction *> mFolderRoleActions;
    /** Whether the current folder is its account's Junk folder, which empties like Trash. */
    bool mCurrentFolderIsJunk = false;
    /** View > Folder Sections actions of account sections, keyed by section identifier. */
    QHash<QString, QAction *> mAccountSectionActions;

    KMail::VacationScriptIndicatorWidget *mVacationScriptIndicator = nullptr;
    bool mVacationIndicatorActive = false;
    bool mGoToFirstUnreadMessageInSelectedFolder = false;
    KMail::MessageListView::PreSelection mPreSelectionMode;

    QTimer mCheckMailTimer;

    KSieveCore::SieveImapPasswordProvider *const mSievePasswordProvider;
    QPointer<MailCommon::FolderSelectionDialog> mMoveOrCopyToDialog;
    QPointer<MailCommon::FolderSelectionDialog> mSelectFromAllFoldersDialog;
    QAction *mAccountSettings = nullptr;
    KRecentFilesMenu *mOpenRecentMenu = nullptr;
    QPointer<KSieveUi::ManageSieveScriptsDialog> mManageSieveDialog;
    QAction *mQuickSearchAction = nullptr;
    DisplayMessageFormatActionMenu *mDisplayMessageFormatMenu = nullptr;
    MessageViewer::Viewer::DisplayFormatMessage mFolderDisplayFormatPreference = MessageViewer::Viewer::UseGlobalSetting;
#ifndef Q_OS_WIN
    QAction *mSearchMessages = nullptr;
#endif
    KMLaunchExternalComponent *const mLaunchExternalComponent;
    ManageShowCollectionProperties *const mManageShowCollectionProperties;
    QAction *mShowWhatsNews = nullptr;
    QAction *mMarkAllMessageAsReadAndInAllSubFolder = nullptr;
    KActionMenuAccount *mAccountActionMenu = nullptr;
    QAction *mRemoveDuplicateRecursiveAction = nullptr;
    Akonadi::Collection mCurrentCollection;
    QStatusBar *mCurrentStatusBar = nullptr;
    ZoomLabelWidget *mZoomLabelIndicator = nullptr;
    KMailPluginCheckBeforeDeletingManagerInterface *mPluginCheckBeforeDeletingManagerInterface = nullptr;
    CollectionSwitcherTreeViewManager *const mCollectionSwitcherTreeViewManager;
    QAction *mClearFolderCacheAction = nullptr;
    HistoryClosedReaderMenu *mRestoreClosedMessageMenu = nullptr;
    QList<KAboutRelease> mReleasesInfo;
};
