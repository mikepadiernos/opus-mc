# Pending tasks and handoffs

Pending work is recorded from repository state. The
[project board](https://github.com/users/mikepadiernos/projects/5) and
[issue tracker](https://github.com/mikepadiernos/opus-mc/issues) are
authoritative for fork issue status.

> [!IMPORTANT]
>
> A handoff is not a completion marker. Check the current tracker before acting.

## Pending work

### Extract typed feature services over existing models and jobs

- **Tracking:** [M00 item 5](ROADMAP.md#m00-global); the plan's issue,
  [#49](https://github.com/mikepadiernos/opus-mc/issues/49), is done.
- **Remaining work:** Implement the
  [Qt model and typed-service plan](development/feature-services.md)
  incrementally. The feature-service APIs and non-mail workspaces remain
  proposed, not implemented.
- **Prerequisites:** Verify the build/backend baseline and standalone ownership;
  audit existing models, jobs, payload formats, and collection permissions.
- **Resume:** Begin with one Mail draft-save command using the existing storage
  job, then wire model updates and shell actions before optional feature slices.
- **Verify:** Explicit errors, late results, concurrent edits, preserved drafts,
  resource isolation, single model updates, and persistence in a disposable
  Akonadi profile. Distinguish local writes from provider synchronization.

### Verify keyboard feature selection

- **Tracking:** [#530](https://github.com/mikepadiernos/opus-mc/issues/530),
  part of M00 item 7 and
  [#12](https://github.com/mikepadiernos/opus-mc/issues/12).
- **Current implementation:** `KMail::FeatureSelector` lists the features
  shown on the toolbar, with unavailable ones dimmed and their reason, and
  switches through the toolbar's feature actions. `KMail::ColumnNavigator`
  opens it for Left in any feature's first column through
  `ColumnNavigator::setFeatureChoice`, which the main window sets.
  `featureselectortest` and `columnnavigatortest` cover it.
- **Verify:** In a Plasma session, select a top-level folder in Mail and press
  Left: **Go To** opens with Mail chosen. Press Down twice and confirm nothing
  switches, then Enter and confirm that feature opens with its first column
  focused. Press Left in its first column, then Escape, and confirm focus is
  back where it was; do the same with Right and, with Vim-style keys on, with h
  and l. Turn a feature off and confirm it is not listed. Confirm Left in a
  search field moves the cursor and never opens the selector.
- **Verify:** Current-feature focus on entry, choice versus activation,
  unavailable features, restoration of primary-column focus and selection,
  preserved unsaved work, and no interference with text editing or message
  navigation.

### Complete primary-column mail accordions

- **Tracking:** [#24](https://github.com/mikepadiernos/opus-mc/issues/24) owns
  unified mail views and folder scope;
  [#12](https://github.com/mikepadiernos/opus-mc/issues/12) owns shell behavior.
  The presentation is implemented under
  [#56](https://github.com/mikepadiernos/opus-mc/issues/56) and
  [#69](https://github.com/mikepadiernos/opus-mc/issues/69).
- **Current implementation:** The
  [accordion folder list](philosophy/design.md#primary-column-mail-accordions)
  pins Unified Mailboxes, Snoozed, and optional Local Folders, in that order,
  above reorderable accounts, with one open section at a time. Disabling
  **View > Accordion Folder List** returns to the Classic folder tree. It is
  covered by offscreen `folderaccordiontest`, not a real Plasma session.
- **Remaining work:** Unified standard-role views and custom
  filtered/global-rule views; the three
  [Snoozed folders](philosophy/design.md#snoozed-folders-proposed) (Snoozed
  items, Queued, and Archived); and the
  [Cards appearance and account colors](philosophy/design.md#accordion-appearance-and-account-colors-proposed),
  built on the planned M00 shared accordion component.
- **Verify:** Account order and expansion survive refresh/restart; header
  activation does not change the active folder or trigger a message action.
  Check keyboard-only reordering, missing/offline folder roles, source-account
  visibility, preserved subscriptions, and no implicit rule execution.

### Verify the message list row spacing

- **Tracking:** [#223](https://github.com/mikepadiernos/opus-mc/issues/223),
  [#423](https://github.com/mikepadiernos/opus-mc/issues/423).
- **Current implementation:** `KMail::MessageListSpacing` wraps messagelib's
  delegate in each tab's list: rows are taller by the added space, split above
  and below the content with any odd pixel below, messagelib paints once over
  the whole row for its background and selection and once in between for its
  content, and mouse positions move up by the space above within the row before
  messagelib's hit test sees them. `[General] MessageListSpacing` holds
  Classic, Default (2 px added to each row, the default), or Comfort (5 px),
  set in **Appearance > Message List > Row spacing**.
  `messagelistspacingtest` covers row heights with and without uniform rows,
  where the content is drawn, where clicks land, and that the selection covers
  the stripe
  ([#496](https://github.com/mikepadiernos/opus-mc/issues/496)), against a
  stand-in for messagelib's delegate.
- **Remaining work:** Horizontal spacing belongs to the Opus MC message list
  (#401). messagelib's hit test lays out a row's items from both edges of the
  column, so content shifted sideways in its list cannot be mapped back for
  clicks.
- **Verify:** In a Plasma session with Breeze, open a folder with threads,
  tags, and unread mail, and switch between **Classic**, **Default**, and
  **Comfort** with **Apply**. Confirm the rows grow, a tagged message's color
  and the selection fill the whole row with no stripe at the top or bottom,
  alternate row colors line up, and the focus frame surrounds the row. Click
  the star, the thread toggle, and a column's text in each setting and confirm
  each acts on what is under the pointer; drag a message to a folder; hover for
  the tooltip. Open a second tab and confirm it has the same spacing. Grouped
  by date, confirm the group headers look right. Turn off **Appearance >
  Message List > Striped rows**, apply, and confirm every row of every open
  tab has the same background, a new tab too, and that it stays off after a
  restart.

### Verify the accent selection in the message list

- **Tracking:** [#434](https://github.com/mikepadiernos/opus-mc/issues/434).
- **Current implementation:** `KMail::AccentSelectionStyle` gives each marked
  message list the accent as `Highlight` and black or white `HighlightedText`
  in the active and inactive groups, only when they change, since messagelib
  reloads its list on a palette change. The accent is a chosen scheme's
  `DecorationFocus`, else `kdeglobals [General] AccentColor`, else the
  palette's accent; palette changes on the list bring new colors. The
  application style wrapper fills `PE_PanelItemViewItem` and
  `PE_PanelItemViewRow` of selected rows whose selection color is the list's
  accent, so messagelib's group headers keep their color, and draws branch
  indicators in the selected text color. `[General] MessageListSelection` is
  Accent or Classic. `accentselectionstyletest` covers the text color, finding
  the accent, the fill over stripes and indentation with Fusion, rows in their
  own color, following accent changes, and Classic.
- **Remaining work:** The Opus MC message list (#401) draws its own selection.
- **Verify:** In a Plasma session with Breeze, select several messages on both
  stripes, a reply inside an open thread, and a tagged message, with each row
  spacing; confirm each is one solid block of the accent from edge to edge
  with readable text and arrows, also with the window unfocused and while
  hovering. Try a bright accent, such as yellow, and a dark one. Confirm group
  headers keep their color. Change the accent in System Settings and choose a
  scheme in the app; confirm the selection follows. Choose **Classic** and
  confirm Breeze's selection returns.

### Verify the Google account setup

- **Tracking:** [#500](https://github.com/mikepadiernos/opus-mc/issues/500),
  [#506](https://github.com/mikepadiernos/opus-mc/issues/506).
- **Current implementation:** **Accounts > Add Account > Google Account…** uses
  `KMail::GoogleAccountDialog` for the address and services, and
  `KMail::GoogleAccountSetup` to create KDE's Google resource, then its IMAP
  resource with an SMTP transport and identity. `KMail::GoogleSignInDialog` and
  `KMail::GoogleMailSignIn` sign in for mail first, through LibKGAPI and its
  wallet folder of this profile, where the IMAP resource and the transport find
  the sign-in.
- **Remaining work:** The mail sign-in has not been completed with a real
  account.
- **Verify:** With a real Google account, add both services. Confirm that each
  sign-in opens in the browser, that Gmail folders and calendars arrive, that a
  message sends without a third sign-in, and that both accounts work after a
  restart. Cancel the calendar settings and confirm that no empty account stays
  and that mail is still added. Close Google's mail page and confirm that **Open
  Page Again** brings it back, cancel and confirm that no mail account stays,
  and confirm that **Sign In Again…** reconnects an account.

### Verify the sender pictures in the message list

- **Tracking:** [#425](https://github.com/mikepadiernos/opus-mc/issues/425).
- **Current implementation:** `KMail::SenderAvatarStrip` stands beside each
  tab's messagelib list and draws one picture level with each message row;
  group headers get none. `KMail::SenderAvatar` picks the initials, a color
  from the address, and the outline. `KMail::AddressBookPhotos` searches the
  address book by email address, four lookups at a time, uses only photos
  stored in the contact, and forgets what it found when contacts change.
  `[General] ShowSenderAvatars` (on) and `SenderAvatarShape` (Circle, Square,
  or Squircle) are set in **Appearance > Message List**. `senderavatartest`
  covers initials, company detection, the shapes, and colors;
  `senderavatarstriptest` covers placement, alignment with rows, header rows,
  outgoing folders, and clicks.
- **Remaining work:** Pictures inside the row belong to the Opus MC message
  list (#401). Contacts whose photo is a link are shown with initials.
- **Verify:** In a Plasma session with Breeze, open a folder with mail from
  contacts with and without photos, a company, and a noreply sender, grouped by
  date. Confirm each picture sits level with its row at every row spacing,
  headers have none, and scrolling, expanding threads, and resizing keep them
  aligned. Add a photo to a contact and confirm it appears without a restart.
  Open Sent and confirm recipients are shown. Switch shapes and turn the
  pictures off with **Apply**, in every open tab. Check with a screen reader
  that the strip does not take focus.

### Verify the main window on the message list interface

- **Tracking:** [#401](https://github.com/mikepadiernos/opus-mc/issues/401),
  slice 1 and the Classic side of slice 3.
- **Current implementation:** `KMMainWidget` creates the Classic message list
  (`KMail::ClassicMessageList`) with the inherited pane and works through
  `KMail::MessageListView` for the list's signals, current folder and message,
  selection and its stats, message sets for move, delete, and trash,
  navigation, threads, Select Thread, Select Similar Messages, Invert
  Selection, Next and Previous Thread, and search focus. The filter commands
  read the selected ids from it. Search and filters go through it too: the
  search rows the status filters, search field, and filter tabs bind to, the
  tab change that rebinds them, the quick search placeholder, the status filter
  and tag reloads, and the search terms for **Search Messages**. Each call
  reaches the same `MessageList::Pane` function as before.
  `messagelistviewtest` covers the interface on an empty list.
  **Search Messages** now maps size, date, and `is:unread` terms and names the
  ones it leaves out (`quicksearchtofullsearchtest`).
- **Remaining work:** The Classic list's tabs and per-tab row spacing,
  stripes, accent, and sender pictures still use the pane directly, as
  Classic-only features, and are skipped while the Opus MC list is shown.
- **Verify:** Nothing should look or act differently. In a Plasma session,
  open folders with each **Enter folder** choice and confirm the preselected
  message. Use next and previous, unread, first and last, extend selection,
  expand and collapse threads, Select Thread, Select Similar Messages, Invert
  Selection, and Next and Previous Thread. Delete, move, copy, and trash a
  selection and a thread, cancel a delete, and apply a filter from **Apply
  Filter**. Confirm the message actions enable as before, Enter opens the
  message but not from the search field, Escape in the search field moves
  focus to the preview, and switching tabs updates the caption and selection.
  Change the reader window layout in Settings, which rebuilds the list, and
  repeat a few of these. For search and filters: open a second mail tab and
  switch between them, and confirm the status filters, filter tabs, and search
  field follow the shown tab, in the toolbars and with **Classic Search Row**.
  Check that the empty search field shows the Set Focus to Quick Search
  shortcut, also after changing it, that a new tag appears in the Classic tag
  filter, and that the filters still work after changing Settings. Search for
  `from:anna larger:1M older_than:2w is:unread category:work`, choose **Search
  Messages**, and confirm the From, size, date, and Unread conditions, and a
  notice naming `category:work`.

### Verify the Opus MC message list

- **Tracking:** [#401](https://github.com/mikepadiernos/opus-mc/issues/401),
  slice 2.
- **Current implementation:** `KMail::OpusMessageList` implements
  `KMail::MessageListView` over messagelib's public `MessageList::MessageModel`
  (messagelib 26.12). `KMail::OpusMessageModel` sorts it by date, threads by
  their latest message, answers the row content from the headers, and groups
  rows under Today, Yesterday, This Week, Last Week, This Month, and Older; a
  closed thread's row stands for its latest message. `KMail::OpusMessageTree`
  and `OpusMessageDelegate` draw two-line rows with a count badge that opens
  and closes the thread, a bar on replies, and the group headers, and drag
  Akonadi item URLs to folders. Threads, sort order, date groups, and the last
  selected message are kept per folder in its `Folder-<id>` group.
  `KMail::createMessageList()` makes either list, and **View > Message List**
  chooses which (below). The list shows messagelib's own search row above its
  rows and filters them by its search terms and status buttons
  (`KMail::MessageSearchFilter`). `messagelistviewtest` runs the contract on
  both lists and `opusmessagelisttest` covers the Opus MC list with real
  messages through messagelib's model, and its search and status filters.
- **Remaining work:** Commands for its per-folder settings, an open thread's
  header row (M01 item 17; replies stay nested under the first message),
  clickable status marks, dropping messages onto the list, full-text
  (`body:`) search, a tag filter, saved filters, and large-folder and screen
  reader checks (slice 5).
- **Verify:** With **View > Message List > Opus MC**, in a Plasma session
  with Breeze, open a folder with threads, unread, flagged, and attached mail
  from today back to last month. Confirm each thread is one row showing its
  latest message and "unread/total", the group headers, and that a new
  reply moves its thread to
  the top. Click a badge to open and close a thread and confirm the preview
  keeps its message. Use Up, Down, Home, End, Space, Enter, next and previous
  unread, and Select Thread. Drag a message and a closed thread to another
  folder, from a read-only folder too. Switch folders and back and confirm the
  last selected message returns. Type a word from a subject, then a sender's
  name, then `from:`, `subject:`, and `is:unread`; click **Unread** and
  **Important** in the Status Filters toolbar and a filter tab; confirm the
  rows narrow, that a thread stays for a matching reply, that reading a
  message under **Unread** keeps it until you move on, and that another folder
  clears the search unless **Lock Search** is on. Press Escape in the field
  and confirm the focus moves to the preview.

### Verify switching between the message lists

- **Tracking:** [#401](https://github.com/mikepadiernos/opus-mc/issues/401),
  slice 4.
- **Current implementation:** **View > Message List > Opus MC** and
  **Classic**, and **Appearance > Message List > Message list**, set
  `MessageListKind` (Classic by default). `KMMainWidget::setMessageListKind()`
  replaces the list in place through `KMail::createMessageList()`: it reads
  the old list's folder, selection, search text, focus
  (`KMail::MessageListState`), status filters, and Lock Search, rebinds the
  toolbars, filter tabs, and Akonadi's actions to the new list, shows the same
  folder without pre-selection, selects the same messages once they all load
  (`KMail::MessageListSelectionRestorer`, or those there once rows stop
  arriving), then puts the search, its "Search in" choice, and the filters
  back, so a current message read under Unread is still there. Pending moves
  and deletes release their message sets in the list that made them. The same
  carry-over applies when Settings changes the list and the layout together.
  The Opus MC list hides snoozed messages before threading, as the Classic
  list does.
  View > Message List stays one menu whichever list is shown; with Classic it
  also lists the pane's tab commands. `opusmessagelisttest` covers capturing
  and restoring the state between two lists and the restorer giving way to
  another selection.
- **Remaining work:** Other Classic tabs open empty after switching to
  Classic. The Classic preset does not exist yet; when built, it chooses
  Classic. Opus MC becomes the default only after slice 5. Kontact's mail
  part is compiled only.
- **Verify:** In a Plasma session, select two messages in a folder with a
  search and the **Unread** filter on, with the focus in the list, and switch
  to **Opus MC** from the View menu. Confirm the same folder, the same
  messages selected and previewed, the search text and **Unread**, and that
  the arrow keys move in the new list. Switch back with the search field
  focused and confirm the focus returns to it. Lock the search and switch
  again. Switch from **Settings > Configure KMail… > Appearance > Message
  List** with **Apply** and confirm the View menu follows, and that changing
  the View menu while Settings is open is not undone by **OK**. With a
  composer open with unsaved text, switch and confirm the composer is
  untouched. With the Search toolbar hidden, with **Classic Search Row**, and
  with the filter tabs on, switch and confirm each still works. Restart and
  confirm the choice is kept.

### Verify the Plasma color scheme and accent

- **Tracking:** [#430](https://github.com/mikepadiernos/opus-mc/issues/430).
- **Current implementation:** **Appearance > Colors > Color scheme** lists
  `KColorSchemeManager`'s schemes, with its automatic entry first as **Plasma
  (automatic)**, and saves through the manager, so `[UiSettings] ColorScheme`
  and the **Window Color Scheme** menu stay the same; saving marks the menu
  item. `KMail::PlasmaAccentFollower`, started in `KMKernel::init()`, watches
  the application palette: when it comes from a scheme file, it writes an
  accented copy to the cache, as Plasma's `colorsapplicator.cpp` does without
  the title bar and tint parts, and shows it through `KDE_COLOR_SCHEME_PATH`
  and the palette. It reads `kdeglobals [General] AccentColor` again when
  `KConfigWatcher` reports a change. `[General] UsePlasmaAccent` (on) turns it
  off. `plasmaaccenttest` covers reading the accent, the derived colors, the
  copy, the menu item, and following scheme and accent changes offscreen.
- **Remaining work:** Plasma's tint of window colors from the accent is not
  applied to chosen schemes. Colors the app derives once at start, such as
  messagelib's default quote and link colors, may need a restart.
- **Verify:** In a Plasma session, keep **Plasma (automatic)** and change the
  scheme and accent in System Settings, including accent from wallpaper;
  confirm the app follows without a restart. Choose Breeze Dark in the app with
  **Apply** and confirm **Settings > Window Color Scheme** marks it, the
  selection, focus outlines, and links use the Plasma accent, and the window
  decoration matches. Change the accent and confirm the app follows; turn
  **Use the Plasma accent color** off and confirm the scheme's own blue
  returns. Choose a scheme from the menu and confirm the settings page shows it
  when opened again. Repeat outside Plasma with **Automatic**.

### Verify the default main toolbar and sidebar presentation

- **Tracking:** [#111](https://github.com/mikepadiernos/opus-mc/issues/111)
  (default buttons) and
  [#117](https://github.com/mikepadiernos/opus-mc/issues/117) (sidebar icon size
  and labels) are merged.
- **Current implementation:** See the
  [workspace layout status](development/layout.md#main-toolbar-and-columns).
  Feature buttons other than Mail are disabled with a tooltip; the inherited
  buttons remain available through **Configure Toolbars**. CI runs the offscreen
  `maintoolbaractionstest` and `sidebarpresentationtest`.
- **Remaining work:** Verify both in a real Plasma session, with right-to-left
  layout and long translated labels.
- **Prerequisites:** A disposable Plasma session running the built client, a
  right-to-left locale, and a translation or pseudo-locale with long labels.
- **Verify:** Button order, the expanding spacer, and mirroring in right-to-left
  layout; disabled-feature tooltips; labels on and off at each icon size without
  clipping; persistence across restart and toolbar rebuilds; **Restore Default**
  and the **Configure Toolbars** defaults; and accessible names with labels off.

### Verify the in-window address book

- **Tracking:** [#127](https://github.com/mikepadiernos/opus-mc/issues/127).
- **Current implementation:** The **Contacts** button shows
  `KMail::ContactsWorkspace` in the main window through
  `KMail::FeatureWorkspaceStack`. CI runs the offscreen
  `featureworkspacestacktest` for workspace switching and mail shortcut
  blocking; the address book view compiles but has not been run against a real
  Akonadi store. **New Contact…**, **New Group…**, **Edit…**, and **Delete…**
  use KDE's contact editors and save through Akonadi (#312), following the
  address book's rights. **Write Email…** and the context menu's copy actions
  (#345) use `KMail::ContactHandoffs`, covered by `contacthandoffstest`.
  vCard import and export (#347) use `KMail::VCardTransfer`, covered by
  `vcardtransfertest`. **Move To** and **Copy To** in the context menu (#22)
  list the other address books that take the entry from
  `KMail::ContactDestinations`, covered by `contactdestinationstest`, and move
  only out of address books that allow removing. **Find Duplicates…** (#518)
  uses `KMail::ContactDuplicates` to match, merge, and point groups at the
  contact kept, covered by `contactduplicatestest`, and
  `KMail::DuplicatesDialog` to choose; a vCard copy is saved under
  `contact-merges` in the app's data folder before anything changes.
  Right-clicking an address in a message offers **Edit contact…** only when
  the contact's address book allows changes, else **Show Contact** (#604),
  chosen by `KMail::ContactMenuActions`, covered by `contactmenuactionstest`.
- **Remaining work:** Run it in a Plasma session with real address books, then
  the M00 accordion presentation.
- **Prerequisites:** A disposable profile with local vCard and, if available,
  CardDAV address books containing synthetic contacts and groups.
- **Verify:** Address books listed per profile, contact and group selection in
  the viewer, search by name and email, switching to Mail and back with both
  selections kept, mail shortcuts blocked and menus working while Contacts is
  shown, **Address Book** still opening the separate application, keyboard focus
  on switching, and an empty or missing address book. Add, edit, and delete a
  contact in a CardDAV address book, also offline, and confirm the changes
  reach the server after reconnecting. Choose **Write Email…** for a contact
  and a group and confirm the composer is addressed to them; copy an address
  and a phone number from the context menu and paste them. Export an address
  book with **Export vCard…**, import the file into another one offline, and
  confirm the count, the contacts, and that they reach the server after
  reconnecting. Move a contact from Local Address Book to a CardDAV address
  book and copy a group the other way; confirm each lands once, the moved one
  leaves its address book, and a read-only address book offers only
  **Copy To**. Add two contacts with the same email address and a third with
  the same phone number written another way, put one in a group, and use
  **Find Duplicates…**: confirm they are one set, the merged contact has
  every address and number, the group lists it, the others are gone here and
  on the server, and importing the saved copy brings them back.
  Right-click an address whose contact is in a read-only address book, in the
  main window and in a message's own window: confirm **Edit contact…** is not
  offered and **Show Contact** shows the contact without an editor. Then
  right-click one in Local Address Book and confirm **Edit contact…** opens
  the editor and saves.

### Finish feature flags

- **Tracking:** [#59](https://github.com/mikepadiernos/opus-mc/issues/59).
- **Current implementation:** `KMail::FeatureRegistry` decides which features
  may be activated from build, saved user choice, and backend availability, and
  `KMail::bindFeatureShell()` applies it to the toolbar and workspace stack. The
  Contacts workspace has the `OPUS_MC_WITH_CONTACTS_WORKSPACE` build switch, and
  **Settings → Misc → Features** turns built features on or off. CI runs the
  offscreen `featureregistrytest` and `featuresettingswidgettest`.
- **Remaining work:** None in code. Turning a feature off hides its workspace
  without discarding it, and writes go through Akonadi, so a disable never needs
  deferring (see
  [feature services](development/feature-services.md#feature-registry-implemented)).
  Every area is on once it is available
  ([#180](https://github.com/mikepadiernos/opus-mc/issues/180)), and News
  reports whether its feed resource is installed.
- **Verify:** In a Plasma session, turn **Contacts** off in **Settings → Misc →
  Features**, apply, and confirm the **Contacts** button is disabled with a
  "turned off" tooltip, the window returns to Mail if Contacts was shown, and
  **Address Book** and recipient completion still work. Turn it back on and
  confirm the address book returns with its selection. Build with
  `-DOPUS_MC_WITH_CONTACTS_WORKSPACE=OFF` and confirm the tab says the build has
  no optional areas and the tooltip says the feature is not in the build.

### Verify folder navigation

- **Tracking:** [#268](https://github.com/mikepadiernos/opus-mc/issues/268).
- **Current implementation:** **Go > Next Unread Folder** and **Previous Unread
  Folder** wrap around the folder list and, when they change the folder, focus
  the message list on its first unread message. **Go > Go to Folder…** (the
  inherited Jump to Folder) and the role entries **Inbox**, **Drafts**,
  **Sent**, **Archive**, **Junk**, and **Trash** open the current folder's
  account's folder and focus the message list; `folderrolestest` covers how
  roles are found.
- **Verify:** In a Plasma session with unread mail in two accounts, press the
  Next Unread Folder shortcut from the last unread folder and confirm it wraps
  to the first, opens that account's accordion section, and focuses the message
  list so the arrow keys move between messages. With no unread mail, confirm
  the focus stays where it was. In an IMAP account, confirm **Go > Inbox**,
  **Sent** (from the identity), and **Trash** open that account's folders, that
  **Junk** and **Archive** are disabled with a reason until configured, and
  that switching to Local Folders retargets them. In Local Folders' spam folder,
  confirm the folder menu offers **Empty Junk**, asks first, and deletes the
  messages rather than moving them to Trash.

### Verify the status filters

- **Tracking:** [#237](https://github.com/mikepadiernos/opus-mc/issues/237).
- **Current implementation:** `KMail::StatusFilterActions` makes Unread
  through Ham checkable actions that click messagelib's own status buttons in
  the current tab's quick-search row, found by object name and status id, and
  follow them both ways; the row's buttons are hidden and stay hidden when
  messagelib shows the row again. `KMail::MessageListToolBar` shows them
  from `KMail::MessageListToolBarLayout`, saved in `[StatusFiltersToolBar]`,
  and the Search toolbar, saved in `[SearchToolBar]`, where
  `KMail::SearchFieldAction` holds the current tab's search row;
  `searchfieldactiontest` covers moving it between tabs and toolbars and back.
  The toolbar is as tall as the row needs at its current width (#503);
  `searchfieldactionstest` covers it with the wrapping category buttons.
  `KMail::FilterTabBar` shows the filter tabs, saved in `[FilterTabs]`, and
  sets the status filters through `StatusFilterActions::setCheckedNames`;
  `filtertabbartest` runs against the real search row. Tab colors are kept in
  `[FilterTabs]` too and drawn as a stripe, and Alt+Page Down and Alt+Page Up
  step through the tabs (#452); `filtertabbartest` checks the stripe's pixels
  and outline. `KMail::FilterTabMemory` keeps each folder's tab by collection
  id in `[FilterTabsPerFolder]`; `KMMainWidget::restoreFilterTab` chooses it
  after the pane shows the folder, and `filtertabmemorytest` covers it.
  `statusfilteractionstest` runs against messagelib's real search row, so a
  rename there fails CI; it and `messagelisttoolbartest` pass with
  messagelib 24.12 and 26.12. `KMail::MessageListToolBarEditor` edits its
  buttons; `messagelisttoolbareditortest` covers adding, removing, moving, and
  Restore Default. `KMail::SearchFieldActions` makes Lock search and the saved
  filters actions that drive the field's own buttons, which are taken out of
  the field; `searchfieldactionstest` runs against the real search row with
  messagelib 24.12 and 26.12.
- **Remaining work:** Toolbars in other columns, tracked in
  [#371](https://github.com/mikepadiernos/opus-mc/issues/371); counts on the
  filter tabs.
- **Verify:** In a Plasma session, confirm the Search toolbar sits above the
  message list with the search field, typing filters the list, Escape leaves the
  field, and Alt+Q focuses it. Open a second tab and confirm the field follows
  the tab with its own text. Right-click the Search toolbar, move it below the
  list, hide it, and bring it back with **View > Search and Filters > Show
  Search Toolbar**; confirm the search stayed as it was. Remove the field in
  **Configure Toolbar…** and confirm it shows above the list as before;
  **Restore Default** puts it back. Confirm **View > Search and Filters >
  Unread** filters the list. Turn on **Show Status Filters Toolbar**, filter
  with its buttons, and clear the search to see its buttons turn off. Move it
  below the list, show labels, set 22 px, restart, and confirm each is kept and
  the filters stayed as they were. Confirm the Settings menu has no **Show
  Quick Search Bar**, that **Ctrl+H** toggles **Show Search Toolbar**, that
  **Settings > Configure KMail… > Appearance > Message List > Search and
  Filters** follows the View menu and the toolbars' and tabs' context menus,
  and they follow it after Apply, and that **Alt+Q** shows a hidden field and
  focuses it (#406, #408). Confirm the context menus offer no **Hide** and the
  Settings menu no **Show Menubar** or **Show Toolbar**. Open **Configure
  Toolbar…**, add **Check Mail** and a spacer, move Unread to the end, accept,
  restart, and confirm the toolbar kept them; with the toolbar hidden, open the
  editor from **Configure Toolbar…** in Settings. Confirm the search field
  shows no lock or saved-filters button, that **Lock Search** keeps a search when
  changing folders and follows Alt+Shift+Q in the field, and that **Saved
  Filters** saves the current search and applies it again. Close a tab and quit
  while the field is in a toolbar, and confirm nothing crashes. Turn on **Show
  Filter Tabs** with the Status Filters toolbar shown: confirm the toolbar goes
  and **Show Status Filters Toolbar** is disabled; choose **Unread**,
  **Flagged**, and **All**, and confirm the list filters and the menu's filters
  follow; turn the tabs off and confirm the toolbar is back and the filter
  stayed. Type a search, check **Unread**, and choose **Save Current Filter as
  Tab…**; choose **All** and then the new tab, and confirm the search and
  filter come back. Rename and close it, drag **Flagged** before **All** and
  confirm **All** stays first, restart, and confirm the tabs are kept. Turn on
  **Classic Search Row** and confirm the field shows its lock, saved filters,
  and status buttons above the list, the toolbars and tabs are gone, and their
  entries are disabled except **Show Search Toolbar**, which hides and shows
  the row; turn it off and confirm they are back as they were. With the tabs
  on, right-click **Unread**, choose **Tab Color > Blue**, and confirm a blue
  stripe shows beside its icon and label; choose **Yellow** and confirm the
  stripe is outlined; turn on high contrast in System Settings and confirm
  every stripe is outlined and wider; restart and confirm the color is kept,
  then choose **None**. Press Alt+Page Down and Alt+Page Up and confirm the
  filter tabs step and wrap while Ctrl+Page Down still changes mail tabs;
  focus the tabs and confirm Home and End. Narrow the window until the scroll
  buttons show and step with them. Choose **Unread** in Inbox and **Flagged**
  in another folder, switch between them and restart, and confirm each folder
  comes back with its tab; choose **All** in one and confirm it stays on All.
  Choose **Unread** in an account's top-level entry that holds only folders,
  switch away and back, and confirm it shows All with a status bar message
  saying why. Turn on **Lock Search** and confirm changing folders keeps the
  current tab and filter.

### Verify settings entry points

- **Tracking:** [#408](https://github.com/mikepadiernos/opus-mc/issues/408).
- **Current implementation:** Each setting the issue lists is in Settings and
  at most one menu, worded the same; see
  [layout](development/layout.md#main-toolbar-and-columns) for the details.
  `folderheadermenutest`, `areavisibilitytest`, `sidebarpresentationtest`,
  and `mainmenutest` cover the menus, rc files, and Settings controls offscreen.
- **Remaining work:** The audit found settings outside the issue's list that
  still need a decision: the Classic folder header's columns and **Sort
  Folders** have no Settings entry; the composer's and message window's **Show
  Menubar** is only in their Settings menus; the composer's View menu (**Use
  Fixed Font**, the header field toggles) is not audited; the message list
  header's **Display Tooltips** is worded differently from its Settings check
  box. **Defaults** does not reset the composer's or message window's
  toolbars.
- **Verify:** In a Plasma session, choose 22 px in **View > Folder Icon Size**,
  open **Settings > Configure KMail… > Appearance > Layout** and confirm
  **Folder icon size** shows 22 px; set 32 px there, apply, and confirm the
  folder list and the View menu follow. Turn off **Accordion Folder List**,
  right-click the folder tree's column header, and confirm it offers columns,
  **Folder Tooltips**, and **Sort Folders** but no icon size, and that a
  tooltip choice shows in Settings. Turn the accordion back on from
  **Appearance > Layout > Show** and confirm the folder sections there become
  available. Confirm no Settings menu lists **Configure Toolbars…** and that
  the main toolbar's context menu and **Appearance > Layout > Sidebar** open
  the editor. In a composer, hide the main toolbar with **View > Show Main
  Toolbar**, confirm **Composer > General** shows it hidden, show it from
  there, and open its editor from the same page; show **Text Direction
  Toolbar** and restart the composer. Repeat with a message opened in its own
  window and **Appearance > General**. Press **X** and confirm **Use fixed
  font** follows when Settings opens, and that **Disable emoticons** turns
  emoticons off in the preview. Confirm **View > Message List** offers only the
  tab commands and the header menu still sorts and changes the theme.

### Verify column navigation

- **Tracking:** [#294](https://github.com/mikepadiernos/opus-mc/issues/294),
  part of M00 item 7.
- **Current implementation:** `KMail::ColumnNavigator` moves focus between
  columns on Left and Right, after tree entries open or close in place, and
  skips hidden columns. Mail (folders, messages, preview), News, and Contacts
  use it. **Go > Vim-Style Navigation Keys** adds h, j, k, and l, or the keys
  **Go > Navigation Letters…** chooses (#560), which `KMail::FeatureSelector`
  and `KMail::MessageContactsSelector` follow too, covered by
  `navigationlettersdialogtest` and `columnnavigatortest`. F6 and
  Shift+F6 cycle the columns, wrapping around, and Escape after the list
  returns to it (#367). Columns can carry Enter and Space actions (#532): in
  Mail, Space in the folders composes, Enter on a message focuses the preview,
  and Enter in the preview replies unless an element in the message has focus,
  which `KMReaderWin::checkFocusedElement` asks the page. Space in the preview
  opens `KMail::MessageContactsSelector` with the people from
  `KMail::MessageContacts` (#534), covered by `messagecontactstest`, and
  writes through `ComposeNewMessageJob::setRecipients`. Right in the preview
  opens `KMail::AttachmentColumn` (#538) inside `KMReaderWin`, covered by
  `attachmentcolumntest`; a column can sit inside another and carry its own
  Right action. **View > Folder Columns** (#546) shows `KMail::FolderColumns`,
  covered by `foldercolumnstest`, over the folder list's model and selection;
  the folder list stays flat below the accounts while it is on (#552), which
  `foldercolumnsnavigationtest` checks with the accordion and the navigator.
  Contacts, Notes, News, and Tasks give their columns Enter and
  Space actions too (#540); buttons, boxes, and check-box entries keep those
  keys.
  `columnnavigatortest` covers it with plain Qt views. **View > One Column at
  a Time** (#562) has every navigator hide the outer columns other than the
  focused one and show a path bar of the names each feature gives
  (`setTitles`); `setColumnVisible` keeps a feature's own hidden column
  hidden, and Mail keeps the pane sizes from before while it is on.
  **View > One Column When Narrow** (#581) does it per window below about 100
  average characters, until it is wider than 110.
- **Remaining work:** None of the column work listed here; the feature
  selector (#530), the attachment column (#538), folder columns (#546), one
  column at a time (#562), and one column when narrow (#581) are done. Tracked
  in
  [#457](https://github.com/mikepadiernos/opus-mc/issues/457),
  [#12](https://github.com/mikepadiernos/opus-mc/issues/12).
- **Verify:** In a Plasma session, select a folder and press Right: the message
  list takes focus with its selection; Right again focuses the preview, and
  Left returns. Confirm Right on a collapsed thread opens it first, the quick
  search fields keep Left and Right, and with Vim-style keys on, j and k move
  in the message list while J no longer opens Go to Folder there. Press F6
  from the quick search field and confirm the preview takes focus, and F6
  again returns to the folders; Shift+F6 goes the other way. Press Escape in
  the preview and confirm the message list takes focus with its selection.
  Press Space in the folders and confirm a composer opens for that account and
  nothing scrolls; press Enter on a message and confirm the preview shows it
  with focus, and Enter again opens a reply. Tab to a link in the message and
  confirm Enter opens the link instead. Turn the preview off and confirm Enter
  opens the message window, and in Drafts confirm Enter edits the draft.
  Press Space in the preview of a message with a Reply-To and two Cc
  addresses: confirm **Write To** lists each address once with its roles,
  Ctrl+Space marks two, the count says so, and Enter opens one composer to
  both from the account's identity, without sending. Escape returns to the
  message, and opening it again starts without marks.
  Choose a message with a photo, a PDF, and a `.sh` file, and press Right
  twice: confirm the attachments open beside the message, the photo is
  previewed, the PDF shows its type and size, and the `.sh` file can only be
  saved. Confirm choosing never opens anything, Enter on the PDF opens it,
  Left returns to the message, and choosing another message closes the list.
  Offline, with a message whose body was never downloaded, confirm the column
  says it is not available. In Contacts and Notes, press Space in the first
  column and confirm a new contact or note starts; in each feature, press
  Enter on an entry in the list and confirm its viewer, editor, reader, or
  details take focus. Confirm Space still ticks a calendar or task list.
  Turn on **View > Folder Columns** with an IMAP account that has folders three
  levels deep: confirm the folder list stops showing subfolders under their
  folders, choose a top folder and confirm its subfolders open beside the
  messages; use **Go to Folder** on a deep folder and confirm the columns open
  along its path; press Right repeatedly and confirm each level opens, the
  messages follow the chosen folder, and at the deepest folder Right reaches the
  messages. Press Left back to the folder list and confirm each column kept
  its choice; choose another top folder and confirm the columns start again.
  Narrow the window and confirm the columns slide with the path above them.
  Turn it off and confirm the folders open in the folder list as before.
  Open **Go > Navigation Letters…**, choose a, s, d, and f, and confirm the
  Vim-style toggle turns on, its tooltip names them, they move between and
  within the columns and in **Go To**, h and l type nothing special, and the
  choice survives a restart; **Restore Defaults** brings back h, j, k, and l.
  Turn on **View > One Column at a Time** and confirm Mail shows only the
  folder list with **Folders > Messages > Message** above it; Right slides to
  the messages and the preview, Left back, each keeping its selection, and the
  path bar goes straight to a column. Confirm Calendar, Tasks, Contacts, Notes,
  and News do the same, that a turned-off preview or folder list stays off,
  and that turning it off restores the pane sizes from before. Turn on **View >
  One Column When Narrow**, narrow the window, and confirm one column shows,
  then every column once it is wide again, without flicker near the edge.

### Verify feature accordions

- **Tracking:** [#556](https://github.com/mikepadiernos/opus-mc/issues/556),
  part of M00 item 11.
- **Current implementation:** `KMail::FeatureAccordion` puts Calendar's,
  Tasks', Contacts', Notes', and News' first column in a box and installs
  `KMail::FolderAccordion` on it, with the feature's menu words, counts, account
  colors, and account names, saved in its own settings group. A section that
  is itself checkable gets **Show** in its header's menu. Each feature has a
  toggle back to the plain tree. `featureaccordiontest` covers the counts, the
  toggle, **Show**, and the keys with `KMail::ColumnNavigator`.
  `KMail::PinnedViews` (#564) lists a feature's pinned views above its
  accordion and continues into it with Up and Down; Tasks pins All Tasks,
  Today, Overdue, and Scheduled through `TaskModel::Scope`, also filtering the
  table and board, covered by `taskmodeltest`, `tasktablemodeltest`, and
  `featureaccordiontest`.
  Calendar pins Today and Upcoming (#566), counted by
  `AgendaModel::occurrenceCount()`, covered by `agendamodeltest`, and
  Invitations (#578), the agenda filtered by `KMail::Invitations`, covered by
  `invitationstest`.
  Notes pins All Notes, Favorites, and Recent (#568) through
  `NoteListModel::Pinned`, with favorites kept by item id in the Notes
  settings group, covered by `notelistmodeltest`, and Journal (#580), the
  daily notes by `NoteJournal::dayOf()`, covered by `notejournaltest`.
  Contacts pins All Contacts and Favorites (#569) through
  `KMail::ContactFavoritesModel`, covered by `contactfavoritestest`.
- **Remaining work:** Notes' saved filters as pinned views, once filters can be
  saved.
- **Verify:** In a Plasma session, open Calendar, Tasks, Contacts, Notes, and
  News and confirm each account is a header with its color and name, one open
  at a time. Choose a calendar at the top of a section, press Left, and confirm
  the header takes focus; Left again opens **Go To**. Press the Menu key on a
  Local Calendar header and confirm **Show** hides and shows it. Rename an
  account from a header and confirm the name changes in every feature. Turn
  each toggle off and confirm the plain tree returns with the same selection,
  and that the choice survives a restart. In Tasks, choose **Today**, then
  **Overdue** and **Scheduled**, and confirm the list, table, and board show
  only those open tasks, the counts match, the choice survives a restart, Down
  from **Scheduled** reaches the first list header and Up comes back, and new
  tasks still go to the chosen list. In Calendar, choose **Today** and
  **Upcoming** and confirm the Day view shows today and the agenda opens, the
  counts match, the mark follows the view buttons and day navigation, and
  focus stays in the column. With a Nextcloud calendar, have someone invite
  you: confirm **Invitations** lists it, the details show the attendees, and
  **Accept** offline is saved, sent once online, and seen by the organizer.
  In Notes, mark a note with **Add to Favorites**,
  confirm the star, the **Favorites** count and list, and that it survives a
  restart; confirm **Recent** lists this week's notes, **Journal** lists the
  daily notes newest day first without starting one, and choosing a folder or
  tag leaves the pinned view. In Contacts, add a contact to the favorites and
  confirm the star, **Favorites**, and **All Contacts** across address books,
  and that choosing an address book lists its contacts again.

### Verify the operations center

- **Tracking:** [#291](https://github.com/mikepadiernos/opus-mc/issues/291),
  part of [#15](https://github.com/mikepadiernos/opus-mc/issues/15).
- **Current implementation:** **Application > Activities** opens
  `KMail::OperationsWindow`. `KMail::OperationTracker` records the progress
  manager's top-level jobs and Akonadi agent errors into `KMail::OperationLog`
  from startup, so jobs that ran before the window opened are listed. Retry,
  Cancel, Sign In…, Review Rule…, Dismiss, and Clear Finished act on them.
  Details… opens `KMail::OperationDetailsDialog` for the selected job (#417).
  `operationlogtest` covers the list, failures, the available actions, and the
  detail rows; `operationdetailsdialogtest` covers the details window.
  Failed jobs are saved to `opus-mc/operation-failures.json` in the data
  directory and listed again at startup until dismissed (#325).
  Per-account progress below the job level is in the status bar's
  **Syncing** item and the Accounts window
  ([#458](https://github.com/mikepadiernos/opus-mc/issues/458)).
- **Remaining work:** The outbox states of M01 item 5. Tracked in
  [#15](https://github.com/mikepadiernos/opus-mc/issues/15).
- **Verify:** In a Plasma session, sync an IMAP account and confirm the job
  shows progress and then Done. Change its password to a wrong one, sync again,
  and confirm the job fails with the server's message, **Activities** reads
  "1 failed", **Sign In…** opens the account's settings, and **Retry** after
  fixing it succeeds. Send a message and confirm the send job is listed.
  Leave a failure undismissed, restart, and confirm it is listed with its
  error and **Activities** still counts it; dismiss it, restart, and confirm
  it is gone. Select the failed job, choose **Details…**, and confirm its
  account, the server's message, and its times are shown and **Copy** copies
  them. During a long sync, select it, confirm the details count up, and
  **Cancel** stops it with Canceled.

### Verify the status bar items

- **Tracking:** [#320](https://github.com/mikepadiernos/opus-mc/issues/320).
- **Current implementation:** `KMail::StatusIndicators` holds the items;
  `KMMainWin::setupStatusIndicators` feeds them from the network state, the
  resources' change journals (every 5 s), the outbox's Akonadi statistics,
  and `KMail::OperationLog`. `statusindicatorstest` covers when each item
  shows and what it sends.
  Accounts that are not set up, or broken while online, show as needing
  attention (#339).
  `KMail::AccountSyncTracker`, fed by `KMail::AccountSyncMonitor` from the
  Akonadi agent manager, keeps each account's state, progress, refused
  sign-in, and last successful sync; the last is saved in `[AccountLastSynced]`
  of the app's configuration, keyed by resource identifier. A refused sign-in
  is recognized from the words of the agent's Broken message or error, such as
  "authentication", "password", or "401". `KMail::PendingKeys` takes over
  shortcuts made of several keys through `ShortcutOverride`, as Qt offers no
  hook or timeout for them, and ends them after 2 s
  ([#458](https://github.com/mikepadiernos/opus-mc/issues/458)).
  `accountsynctest`, `pendingkeystest`, `statusindicatorstest`, and
  `accountlistmodeltest` cover them.
- **Remaining work:** Nothing beyond the checks below. Outbox states are
  tracked in [#15](https://github.com/mikepadiernos/opus-mc/issues/15).
- **Verify:** In a Plasma session, choose **Work Offline** and confirm
  **Offline** appears; edit an event in a DAV calendar and confirm "1 change to
  sync" appears and opens Accounts. Write a message, send it, and confirm "1
  message to send" appears and opens the outbox. Click **Offline**, confirm
  the app goes online, the message is sent, and both items disappear. Unplug
  the network and confirm **No network** appears. Change an IMAP account's
  password to a wrong one, sync, and confirm **Sign In to** the account
  appears, is not counted as needing attention, and opens its settings in
  Accounts, where its state reads "Needs sign-in"; enter the right password and
  confirm it syncs and **Sign In** disappears. Stop a POP3 or DAV account's
  server and confirm "1 account needs attention" names it while online, and is
  no longer counted offline. Sync an IMAP account with many messages and
  confirm **Syncing** names it with a percentage, its tooltip says what it is
  doing, and Accounts shows "Syncing 45%" and then **Last Synced** with the
  time. Go offline, restart, and confirm the **Offline** tooltip and Accounts
  still show when each account last synced. In **Settings > Configure Keyboard
  Shortcuts…**, give an action a shortcut such as Ctrl+K, Ctrl+D; press Ctrl+K
  and confirm "Ctrl+K …" shows until Ctrl+D runs the action, and that
  **Escape** or a two-second pause clears it.

### Verify the Calendar workspace

- **Tracking:** [#299](https://github.com/mikepadiernos/opus-mc/issues/299).
- **Current implementation:** `KMail::CalendarWorkspace` reads events through
  Akonadi's `ETMCalendar` with collection filtering; every calendar starts
  checked. `KMail::CalendarSources` keeps the choices in `[CalendarWorkspace]`:
  unchecked calendars in `CalendarsUnchecked`, hidden calendars in
  `CalendarsHiddenIds`, and hidden accounts in `CalendarsHiddenAccounts`.
  `KMail::CalendarSourceFilterModel` records a choice only when the user clicks
  a check box, so calendars that leave the model while Akonadi resyncs or shuts
  down keep their state; the older `HiddenCalendars` list, which that bug
  filled, is discarded once. `calendarsourcestest` covers restarts, resyncs,
  nested calendars, and hiding.
  `KMail::AgendaModel` expands occurrences for 60 days and groups them;
  `agendamodeltest` covers grouping, recurrences, all-day and ongoing events,
  the range, and changes. `KMail::EventEditDialog` creates and edits events,
  saved with Akonadi's `IncidenceChanger` (#309); `eventeditdialogtest` covers
  it. `KMail::MonthModel` lays out six weeks for the month view (#318), drawn
  by `KMail::MonthDelegate`; the chosen view is kept in
  `[CalendarWorkspace] View`. `monthmodeltest` covers the grid, the first day
  of the week, recurrences, events across days, and changes. The week view
  (#337) shows `MonthModel`'s one-week span, also in `monthmodeltest`. The
  work week and custom views and the first day of the week (#372) are
  `MonthModel` spans and settings kept in `[CalendarWorkspace]`
  (`FirstDayOfWeek`, `CustomLength`, `CustomUnit`); `monthmodeltest` covers
  each first day, the work week, and the custom spans, and `agendamodeltest`
  This Week for each first day. `KMail::YearView` shows a year as twelve
  months, with days that have events bold and underlined; `yearviewtest`
  covers the counts, including repeating and multi-day events, the marks, and
  following calendar changes. `KMail::DayView` shows a day hour by hour with
  each event as a button, and the Week and Work Week views' days side by side
  (#453); `dayviewtest` covers placing overlapping, short, and
  midnight-crossing events, several days' columns, choosing and activating
  events, keeping them when nothing changed, and adding one at an hour.
  Moving, resizing, and adding events in the grid (#523) are covered by
  `dayviewtest`, with the new times from `KMail::EventTiming` covered by
  `eventtimingtest`; **Undo** uses the change history of Akonadi's
  `IncidenceChanger`. Dialog edits and grid moves keep an event's own time
  zone, floating times, and all-day dates (#602); `eventeditdialogtest` and
  `eventtimingtest` cover them under another system zone and across a
  daylight-saving change. **Edit…** and **Delete…** follow the calendar's
  rights through `KMail::EventRights`, covered by `eventrightstest`, and a
  failed dialog save offers **Edit Again** with its values.
  **Join** (#357) finds meeting links with `KMail::MeetingLinks`, covered by
  `meetinglinkstest`.
  `KMail::SourceLabelModel` marks read-only calendars and task lists and
  names their accounts (#359), covered by `sourcelabelmodeltest`.
  `KMail::RecurrenceEdit` changes one occurrence of a repeating event (#332),
  as an exception or a date left out; `recurrenceedittest` covers it.
  `KMail::EventReminders` reads and sets an event's reminders (#334, #454),
  covered by `eventreminderstest` and `eventeditdialogtest`.
  `KMail::RepeatRule` reads, sets, and describes the repeat rules the event
  dialog offers (#454); `repeatruletest` covers each kind, their ends, dates
  left out, and rules left alone.
  Calendar subscriptions (#526) use `KMail::CalendarSubscription`, which checks
  the address and sets up a read-only `akonadi_ical_resource` that fetches it
  periodically, and `KMail::SubscribeDialog`, covered by
  `calendarsubscriptiontest`; subscribed resources are kept in
  `[CalendarWorkspace] Subscriptions`.
  `.ics` import and export (#511) use `KMail::IcsTransfer`; `icstransfertest`
  covers reading events and tasks, skipping what a calendar has by UID, and a
  file that reads back.
  Inviting people from `KMail::EventEditDialog` (#454) keeps everyone's
  answers; `KMail::Invitations::changes()` lists who is added or removed and
  `askBeforeSaving()` names them in the question asked before saving, told
  by a CalDAV calendar's server and by no one in a calendar on this computer.
  `invitationstest` and `eventeditdialogtest` cover them. The workspace keeps
  `IncidenceChanger`'s groupware email off.
- **Remaining work:** The M00 accordion for sources, item 2 of M02 in the
  [roadmap](ROADMAP.md).
- **Verify:** In a Plasma session with a local calendar and a DAV account,
  choose **Calendar** and confirm both calendars are listed and checked,
  unchecking one hides its events and survives a restart, a daily event
  appears once per day, and the details show the calendar's name. Add, edit,
  and delete an event in the DAV calendar and confirm each change reaches the
  server. Go offline, add an event, restart, reconnect, and confirm it is
  sent; confirm the agenda still shows everything offline. Choose **Month**,
  confirm the grid starts on your first day of the week, a daily event shows
  on each day, a day with many events shows "+N more", and choosing a day
  lists its events beside the grid. Press Enter on a day and confirm the new
  event starts there at 09:00. Restart and confirm **Month** is still chosen.
  Choose **Week**, confirm the label names the week's first and last days,
  each day's name sits above its column with today highlighted, events on the
  same hour of different days sit in their own columns, clicking one lists its
  day's events on the right with its details, double-clicking an empty hour on
  Wednesday starts an event there, **Next Week** and Page Down move a week, and
  a restart keeps **Week**. In **Work Week**, confirm only the working days
  have columns. Set
  **First Day of the Week** to Sunday and confirm the month, week, and **Work
  Week** start on Sunday and the agenda's This Week ends on Saturday; choose
  **5 Days** and **3 Weeks** under **Custom View**, step with Page Down, and
  restart to confirm the view and length are kept. Choose **Year**, confirm days
  with events are bold and underlined with a count in their tooltip, and that
  clicking one or pressing Enter on it opens it in **Day**. In **Day**, confirm
  overlapping events sit side by side, Tab and Enter reach and edit them,
  double-clicking an empty hour starts a new event at that hour, and Page Down
  moves a day. In **Week**, drag an event in the DAV calendar to another day
  and hour, drag another's bottom edge, and use Alt+Down on a third; confirm
  each reaches the server, and **Undo** puts the last back. Drag a daily
  event, choose **This Occurrence**, and confirm only that day moves. Drag
  across empty hours, type a title, press Enter, and confirm the event is
  added; go offline, move it, reconnect, and confirm the change is sent. Add
  an event whose place is a Nextcloud Talk link and confirm
  **Join** opens the call; an event with an ordinary web link shows no **Join**.
  Subscribe to a read-only calendar on the server and confirm it reads
  "(read-only)" and its tooltip names the account. Choose one of its events
  and confirm **Edit…** and **Delete…** are disabled with a tooltip naming
  the calendar, and Enter in **Day** says why in the message above. With
  the system zone set to Europe/Berlin, import an event made in
  America/New_York, change only its title, and confirm the server copy keeps
  its `TZID` and time; move it a week past a daylight-saving change in the
  dialog and confirm it keeps the zone. Open an event's dialog, run
  `akonadictl stop`, save a change, and confirm the message offers **Edit
  Again**; run `akonadictl start`, choose it, and confirm the dialog shows
  the values entered and saving them works.
  For a daily event in the DAV calendar, edit one occurrence with **This
  Occurrence**, move it an hour, and confirm only that day moves, here and on
  the server; delete another day's with **This Occurrence** and confirm only
  that day is gone. Delete the moved occurrence and confirm the day stays
  empty rather than showing the original time again. Add an event two
  minutes ahead with **Reminder** set to **At the start**, close the app, and
  confirm KDE's reminder appears; confirm the details say "At the start" and
  the reminder reaches the server. Make an event repeat every 2 weeks on
  Tuesday and Thursday, 6 times, with reminders the day before and 15 minutes
  before; confirm the month view shows the 6 dates, the details describe the
  rule and both reminders, both reminders appear, and Nextcloud shows the
  same rule. Open an event whose rule was set in Nextcloud as "every second
  Tuesday of the month" and confirm the dialog keeps it.
  In the DAV calendar, add an event, type two people's addresses under
  **Invite**, and press **Save**: confirm it asks "Send the invitation to …?"
  naming both, **Don't Send** goes back to the event, and **Send** saves it.
  Go offline, invite a third person, send, reconnect, and confirm Nextcloud
  sends the invitations, the people receive them, and their answers show in
  the list after they reply. Remove one and confirm the question says they
  are no longer invited. In the Local Calendar, invite someone and confirm the
  question says they will not be told because the calendar is only on this
  computer. Edit an event someone else organizes and confirm only the list of
  people and answers is shown.
  In **Week**, **Month**, and **Year**, confirm **Today** sits beside the
  settings button and opens today in **Day**, and that it is hidden in Agenda
  and Day. Copy the school calendar address in
  [#526](https://github.com/mikepadiernos/opus-mc/issues/526), choose
  **Subscribe to Calendar…**, and confirm the address is filled in, the
  name is `eastrockawayschools.org`, and the calendar appears read-only with
  its events; go offline, restart, and confirm they are still shown; choose
  **Update Now** online, then **Unsubscribe…**, and confirm it is gone. Try a
  web page that is not a calendar and confirm it is refused.
  Choose the DAV calendar, use **Export .ics File…**, then go offline and use
  **Import .ics File…** with that file into Local Calendar: confirm the events
  appear there, a repeating event keeps its changed occurrences, and a second
  import of the same file reports every event as there already. Reconnect,
  import a file exported from another app into the DAV calendar, and confirm
  its events reach the server.

### Verify the Tasks workspace

- **Tracking:** [#303](https://github.com/mikepadiernos/opus-mc/issues/303).
- **Current implementation:** `KMail::TasksWorkspace` reads to-dos through
  Akonadi's `ETMCalendar`, shows or hides lists with the Calendar workspace's
  `KMail::CalendarSources` (kept in `[CalendarWorkspace]` under
  `TaskListsUnchecked`, `TaskListsHiddenIds`, and `TaskListsHiddenAccounts`),
  and
  saves every change with Akonadi's `IncidenceChanger`. `KMail::TaskModel`
  groups the tasks; `taskmodeltest` covers grouping, ordering, completion
  requests, changes, and the edit dialog, including tags and reminders (#343),
  which `KMail::EventReminders` sets from the due date, and due times kept
  through an edit, added, or removed (#603). `TaskModel` builds the list
  again just after midnight, and the table's pinned filter follows the new
  day; `taskmodeltest` covers the rollover. The entry line reads
  a trailing due date and priority (#351) with `KMail::TaskQuickEntry`,
  covered by `taskquickentrytest`. The tag box beside the entry line lists
  only the tasks with the chosen tag (#459); `taskmodeltest` covers the tags
  offered and the filter. **Table** (#485) shows `KMail::TaskTableModel`,
  covered by `tasktablemodeltest`, with the column layout and the view kept in
  `[Tasks]`, and **More > Export as CSV…** writes its rows. Its cells are
  edited in place (#514) through `KMail::TaskTableDelegate`, for every chosen
  row; `tasktablemodeltest` covers each column's editing and read-only lists,
  and `taskquickentrytest` reading a date on its own. **Board** (#516) shows
  `KMail::TaskBoardView` with the columns from `KMail::TaskBoard`, covered by
  `taskboardtest`; the grouping is kept in `[Tasks] BoardColumns`, and
  **Undo** uses the change history of Akonadi's `IncidenceChanger`.
- **Remaining work:** The M00 accordion for lists, and message-to-task.
  Tracked in
  [#459](https://github.com/mikepadiernos/opus-mc/issues/459),
  [#33](https://github.com/mikepadiernos/opus-mc/issues/33).
- **Verify:** In a Plasma session with a local calendar and a DAV account with
  a task list, add a task from the entry line, complete and reopen it, edit its
  due date and priority, and delete it; confirm each change reaches the server.
  Go offline, add and complete tasks, restart, reconnect, and confirm they are
  sent in order. Give a task due tomorrow the tags `home, errands` and a
  reminder **On the day at 09:00**; confirm Nextcloud Tasks shows the tags and
  KDE's reminder appears at 09:00. Type "Call Ada friday !2" and confirm the
  task is "Call Ada", due on the coming Friday, with medium priority.
  Choose `errands` in the tag box and confirm only tasks tagged `errands` or
  `Errands` are listed, the groups other than Completed are open, and removing
  the tag from the last such task lists every task again. Choose **Table**,
  sort by Due and Priority, hide Tags, move Status first, restart, and confirm
  the table comes back as left; export it and open the CSV in a spreadsheet.
  In the table, press F2 on a title and rename it, type `friday` in a Due
  cell, clear a Start cell, and set a priority; confirm each change reaches
  the server and the row stays chosen. Choose three tasks with Ctrl, set
  Status to Completed on one, and confirm all three are completed. Go offline,
  edit a cell, reconnect, and confirm it is sent. Confirm a task in a
  read-only list cannot be edited.
  Choose **Board**, **By Status**, and drag a task to **Completed**; confirm it
  is completed here and on the server, and **Undo** reopens it. Choose **By
  Tag**, move a task tagged `work` and `home` from `work` to `errands` with the
  Menu key and **Move To**, and confirm its tags are `home` and `errands`.
  Restart and confirm **Board** and **By Tag** are kept. Confirm a task in a
  read-only list cannot be dragged.
  Give a task a due time with **Edit…** and **Time**, change its title, and
  confirm the server keeps the time; uncheck **Time** and confirm the task is
  due all day. Edit a task with a due time made in Nextcloud Tasks in another
  time zone and confirm the time and zone are unchanged there. Leave Tasks
  open over midnight with **Today** chosen and confirm the groups, the
  table, and the counts move to the new day.

### Verify the Markdown notes resource

- **Tracking:** [#305](https://github.com/mikepadiernos/opus-mc/issues/305).
- **Current implementation:** `akonadi_opusmc_markdown_notes_resource`
  (`agents/markdownnotes/`) serves a folder of `.md` files through Akonadi.
  `notefilestest` covers naming, titles, revisions, and the trash; the isolated
  `markdownnotesresourcetest` lists a folder, adds, edits, and deletes notes,
  follows another program's edits, and keeps both versions of a note changed
  offline and on disk. It passed in 6 s with Debian's KDE PIM 24.12.
- **Built on it:** The Notes workspace (#307) turns on the Notes area:
  `KMail::NotesWorkspace` starts the resource on first use, lists folders and
  notes (`KMail::NoteListModel`, covered by
  `notelistmodeltest`), and edits a note's Markdown source with saves a second
  after typing stops; **Folder…** sets the folder over D-Bus. Source, Preview,
  and Split modes (#314) render with Qt's Markdown support; `notepreviewtest`
  checks that images load only from the notes folder. Tags (#327) come from
  `KMail::NoteTags`, covered by `notetagstest`; the **Tags** list counts them
  over every note and filters `KMail::NoteListModel` by tag. Links between
  notes (#329) come from `KMail::NoteLinks`, covered by `notelinkstest`; the
  preview turns them into `note:` links, and **Linked from** lists backlinks.
  A link to a heading opens the note there, and `![[Note]]` or
  `![[Note#Heading]]` shows that text in place (#30), covered by
  `notelinkstest` and `notepreviewtest`; **Links to** lists the open note's
  links as it is typed.
  **Today** (#353) opens or starts the day's note with `KMail::NoteJournal`,
  covered by `notejournaltest`. **Rename Tag…** (#361) rewrites tags with
  `NoteTags::renamed`, covered by `notetagstest`. **Attach File…** and drops
  on the editor (#29) copy files next to the note with
  `KMail::NoteAttachments`, covered by `noteattachmentstest`, and the preview
  opens attachments inside the notes folder only, covered by
  `notepreviewtest`. **Filter** (#521) applies a `KMail::NoteFilter`, covered
  by `notefiltertest` and `notelistmodeltest`, kept in `[Notes]`. Lists that
  span folders name each note's source when there is more than one, and
  favorites and links not created yet have text for screen readers (#613),
  covered by `notelistmodeltest`.
- **Verify:** In a Plasma session, choose **Notes**, add a note, type, and
  confirm the file appears in the documents folder's Notes with the text. Edit
  a note in another editor while the app runs and confirm the change appears;
  type in a note while another editor changes it and confirm both versions
  remain; delete a note and confirm it is in the trash. Write `#idea` in one
  note and `tags: [project/opus]` at the top of another in a subfolder;
  confirm **Tags** lists `idea (1)` and `project (1)` > `opus (1)`, choosing
  `project` lists the second note, **New Note** then adds `#project` to the
  new note, removing a tag while typing keeps the note open, and choosing a
  folder lists its notes again. Write `[[Plan]]` in a note, switch to
  Preview, and click it: with a note Plan in another folder, it opens there;
  without one, the app offers to create it. Confirm Plan's **Linked from**
  lists the first note and opens it. Write `[[Plan#Goals]]` and confirm it
  opens Plan at Goals; write `![[Plan#Goals]]` and confirm the preview shows
  that section in place, and **Links to** lists Plan › Goals, and a link to a
  note not created yet in italics. Choose **Today** twice and confirm the
  second opens the note the first started, in Journal when that folder
  exists. Rename `project` to `work` from the Tags list and confirm the
  preview lists both notes, the files change on disk, and `project/opus`
  became `work/opus`. Attach a photo and a PDF with **Attach File…**, then
  drop another photo with the same name on the editor; confirm the files are
  next to the note, the second photo is named `(2)`, the photos show in
  Preview, clicking the PDF opens it, and **Attach File…** is disabled for a
  Nextcloud note. Under **Filter**, tick `idea` and `project` with **Match
  All**, then **Match Any**, and confirm the list follows; turn on **Open
  Checklist Items**, tick an item in a note, and confirm it leaves the list
  once saved; set **Changed** to **Today**, restart, and confirm the filters
  are kept and the button says how many are on. With Local Notes and a
  Nextcloud account that has notes (#613), confirm **All Notes**,
  **Favorites**, **Recent**, **Journal**, and a chosen tag show each note's
  source dimmed after its title and in its tooltip, a folder's list does not,
  and with only Local Notes no list does. With Orca, confirm a favorite is
  read with "favorite" and a **Links to** entry not created yet with "not
  created yet".

### Verify the Nextcloud sign-in

- **Tracking:** [#374](https://github.com/mikepadiernos/opus-mc/issues/374).
- **Current implementation:** `KMail::NextcloudSignIn::LoginFlow` starts Login
  Flow v2, reports the page to open, and polls every two seconds for up to 20
  minutes; `checkServer` reads the capabilities (version, DAV, Notes, Deck) and
  probes the News API. `nextcloudsignintest` covers the flow, the check, and
  refusals against an in-process server. **Add Account > Nextcloud Account…**
  in the Accounts window opens `KMail::NextcloudAccountDialog`, which lists the
  services; `nextcloudaccountdialogtest` covers it. The window then stores the
  app password in the system keychain under the DAV resource's keys, creates and
  configures one DAV resource over D-Bus, and creates a News and a Notes
  resource, or hands the password to the ones for the same server and user. The
  packaged runtime allows the DAV resource. On 2026-12-23 a read-only check
  against Nextcloud 34.0.7 found the `dav`, `notes`, and `deck` capabilities the
  parser reads, the News API answering, and `/remote.php/dav` resolving the
  user's principal, as the DAV resource expects. **Remove…** on the last account
  that uses a sign-in offers **Remove and Revoke Access**, which revokes the app
  password with `DELETE /ocs/v2.php/core/apppassword`; either way the window
  deletes the keychain entries it wrote, unless another account still reads
  them.
  The Notes resource, `akonadi_opusmc_nextcloud_notes_resource` in
  `agents/nextcloudnotes/`, keeps the account's notes in Akonadi (#455);
  `nextcloudnotesclienttest` covers its API client and the isolated
  `nextcloudnotesresourcetest` the download, changes sent with their ETag,
  conflicts kept as a separate note, new and deleted notes, and empty
  categories.
  The Deck resource, `akonadi_opusmc_nextcloud_deck_resource` in
  `agents/nextclouddeck/`, keeps the account's boards in Akonadi as task
  lists and their cards as to-dos (#455); the sign-in offers **Deck** and
  creates it, or reuses the one for the same server and user.
  `nextclouddeckclienttest` covers its API client, `nextclouddeckmappingtest`
  the card and to-do mapping, and the isolated `nextclouddeckresourcetest`
  the download, a change checked against the card first, a conflict kept as
  a separate card, a move between stacks, new and deleted cards, and offline
  changes replayed in order. When built with KAccounts,
  **Add Account > Nextcloud from Online Accounts…** asks once, then lists the
  Nextcloud and ownCloud accounts in KDE Online Accounts and opens the same
  service list with that account's sign-in; `onlineaccountstest` and
  `nextcloudaccountdialogtest` cover the parts that need no Online Accounts
  service.
- **Remaining work:** the Tasks board's columns by Deck stack, and checks
  against a real Deck server and a real Online Accounts entry. Tracked in
  [#455](https://github.com/mikepadiernos/opus-mc/issues/455).
- **Verify:** In a Plasma session, sign in to a real server in the browser,
  confirm the app password appears under Personal settings › Security as
  "Opus MC", and the service list matches the server's apps. Add the account
  and confirm one "Nextcloud (user on host)" account syncs calendars, task
  lists, and address books with no password prompt, and that an existing News
  account for the same user is reused, not duplicated. With **Notes** chosen,
  confirm a "Nextcloud Notes (user on host)" account lists the server's notes
  and categories in Notes, an edit here shows in Nextcloud, and an edit made
  in Nextcloud at the same time as one here leaves both versions. Go offline,
  edit and add a note, reconnect, and confirm both reach the server. With
  **Deck** chosen, confirm a "Nextcloud Deck (user on host)" account shows
  each open board as a task list in Tasks, in the board's color, with its
  cards' titles, descriptions, due dates, labels as tags, and done state.
  Finish a task and confirm the card is done in Deck, or moves to Done on a
  server before Deck 1.12; edit a card in Deck while editing it here and
  confirm both versions are kept. Go offline, add and edit a task, reconnect,
  and confirm both reach the board in that order. In System Settings, Online
  Accounts, add a Nextcloud account; then choose **Add Account > Nextcloud
  from Online Accounts…**, agree once, pick it, and confirm the service list
  opens without a browser sign-in. Removing the accounts made from it offers
  no revoke, and the desktop account keeps working. Remove the News account
  and confirm the calendar account keeps working; then remove that one with
  **Remove and Revoke Access** and confirm "Opus MC" is gone from Security.

### Verify the local sources

- **Tracking:** [#373](https://github.com/mikepadiernos/opus-mc/issues/373).
- **Current implementation:** `KMail::LocalSources` makes **Local Calendar**
  (KDE's iCalendar resource, `local-calendar.ics` in the profile's data
  folder, for events and tasks) and **Local Address Book** (KDE's contacts
  resource, `local-address-book`) the first time Calendar, Tasks, or Contacts
  opens, or adopts an existing resource of that kind, renaming it only while
  it has its default name. The identifiers are kept in `[LocalSources]`; the
  Accounts window marks them essential, and new events, tasks, and contacts
  go to them when no other target is chosen. `localsourcestest` runs against
  an isolated Akonadi with the real resources: making the calendar once,
  adopting and renaming an address book, and keeping a name the user chose.
  The notes resource is named **Local Notes** and is essential too.
  `KMail::LocalFirstProxyModel` lists each one first in Calendar, Tasks,
  Contacts, and Notes, keeping the other sources in their order
  ([#456](https://github.com/mikepadiernos/opus-mc/issues/456));
  `localfirstproxymodeltest` covers the order. When a backend is missing or
  the source cannot be made, Calendar, Tasks, and Contacts show
  `LocalSources::describeFailure()` in their message bar
  ([#612](https://github.com/mikepadiernos/opus-mc/issues/612));
  `localsourcesfailuretest` covers the wording.
- **Verify:** On a new profile in a Plasma session, open Calendar, Tasks, and
  Contacts and confirm one **Local Calendar** and one **Local Address Book**
  appear, add an event, a task, and a contact without choosing a calendar or
  address book and confirm they land there, and confirm **Remove…** is
  disabled for both in the Accounts window. On a profile with Personal
  Contacts, confirm it becomes Local Address Book instead of a second one.
  Add a CalDAV and a CardDAV account, and confirm Local Calendar and Local
  Address Book stay at the top of the Calendar, Tasks, and Contacts lists after
  a restart. On a system without `kdepim-runtime`, on a new profile, open
  Calendar, Tasks, and Contacts and confirm each names the missing backend,
  `akonadi_ical_resource` or `akonadi_contacts_resource`, and that nothing is
  installed or started.

### Verify the Accounts window

- **Tracking:** [#57](https://github.com/mikepadiernos/opus-mc/issues/57).
- **Current implementation:** **Accounts…** in the toolbar's **Application**
  menu, the **Settings** menu, and the hamburger menu opens
  `KMail::AccountsWindow`. It lists every Akonadi resource that serves an area,
  with its areas and state, and follows changes while open.
  `accountlistmodeltest` covers the area mapping, the state wording, and areas
  that are off; the window itself has not run in a Plasma session. A DAV
  account that keeps only recent events (`limitSyncRange`) shows the range,
  read over D-Bus, and **Keep Everything Offline** turns the limit off and
  syncs (#252). **Sync Now**, **Work Offline** or **Work Online**, and
  **Settings…** act on the selected account, also from its context menu.
  **Add Account** offers the mail account wizard or any resource that serves an
  area, and opens its settings; **Remove…** asks first, says what is lost, and
  is unavailable for Local Folders and Local Feeds. The State column adds how
  many changes made on this computer wait to be sent, read from the resource's
  change journal without waking it, and how many conflicts the conflict guard
  agent recorded for it; a message above the list names the items, and
  **Dismiss** hides them until the next conflict (#255). **Accounts…** on the
  **Settings > Misc > Features** page opens it too, and on the first start it
  opens after the mail account wizard or import is offered.
- **Remaining work:** None in code: **Sign In Again…** and the last successful
  sync came with #458, and **Add Account > Nextcloud from Online Accounts…**
  with #455. The live checks are below and in
  [#207](https://github.com/mikepadiernos/opus-mc/issues/207).
- **Verify:** In a Plasma session with an IMAP account, a DAV account, and the
  local feeds, open **Application > Accounts…** and confirm each account shows
  its areas (DAV as Calendar, Contacts, Tasks). Confirm the DAV account reports
  that events older than three months are not kept, and that **Keep Everything
  Offline** removes the message and an event older than three months appears
  after the sync. Go offline and confirm the
  states change to Offline while the window is open, and back when online. Turn
  Calendar off in **Settings → Misc → Features** and confirm the DAV row marks
  Calendar and Tasks as off and stays listed. Confirm a second **Accounts…**
  raises the same window, the main window stays usable while it is open, and
  Esc closes it. Use **Work Offline** on one account and confirm only it shows
  Offline and **Sync Now** is disabled for it; **Work Online** brings it back.
  Confirm **Settings…** and a double-click open the account's own settings.
  Add a CalDAV account with **Add Account > Other Account…** and confirm its
  settings open and it appears in the list. Remove it and confirm the question
  names its areas, Cancel keeps it, and **Remove** deletes it; confirm
  **Remove…** is disabled for Local Folders and Local Feeds. Take an IMAP
  account offline, flag and move a few messages, and confirm the State column
  counts them as waiting; bring it online and confirm the count goes away.

### Verify account colors

- **Tracking:** [#57](https://github.com/mikepadiernos/opus-mc/issues/57).
- **Current implementation:** **Account Color** in an account header's context
  menu offers a palette of named colors, **Custom…**, and **None**.
  `KMail::AccountColors` saves the choice per account resource in the app's
  configuration, and colored headers use black or white text, whichever
  contrasts more; one of the two always reaches 4.5:1. `accountcolorstest`
  covers the contrast rule, storage, and the menu, and `folderaccordiontest`
  covers which headers are filled.
  The Accounts window's **Color** button and context menu offer the same
  choices, and an account's color shows as its icon in the list.
  When the system asks for high contrast, the header keeps the theme's colors
  and the account color becomes a stripe at its leading edge.
- **Remaining work:** None beyond the live check.
- **Verify:** In a Plasma session with Breeze and Breeze Dark, give one
  account a light color (Yellow) and one a dark color (Purple). Confirm the
  text and the expand arrow switch between black and white, the header keeps
  its focus frame, the color survives a restart, and **None** returns the
  header to the theme. Change a color from the Accounts window and confirm the
  header follows at once. Turn on high contrast in System Settings and confirm
  colored headers switch to a stripe at the leading edge, also right to left.

### Verify the offline scenario for calendars and contacts

- **Tracking:** [#188](https://github.com/mikepadiernos/opus-mc/issues/188).
- **Current implementation:** Mail passes: `imapofflinescenariotest` runs KDE's
  IMAP resource against the local Dovecot server, and changes made offline (a
  flag and a new message) reach the server only after reconnecting. The IMAP
  resource caches all mail locally by default (`DisconnectedModeEnabled`).
  Calendars and contacts pass: `davofflinescenariotest` runs KDE's DAV resource
  against the local Radicale server, and an event changed, a contact added, and
  a contact deleted offline reach the server only after reconnecting. Sending
  passes: `outboxofflinescenariotest` queues a message while the mail
  dispatcher is offline, and it waits in the outbox across a dispatcher restart
  until the connection returns. News sources follow the same pattern (#189).
- **Remaining work:** The DAV resource downloads only events from the last three
  months by default (`limitSyncRange`). The Accounts window shows this and
  offers **Keep Everything Offline** (#252), and DAV accounts added there start
  with every event kept; accounts added elsewhere still start limited. The
  Accounts window shows how many changes each account still has to send (#255).
  KDE's DAV resource settles a conflict by taking the server's version and
  dropping the local change; the conflict guard agent
  (`agents/conflictguard/`) keeps the local version as a copy next to it and
  sends a notification (#281), which `davofflinescenariotest` checks when the
  agent is built; the Accounts window then reports the conflict for the
  account (#255). For mail, `imapofflinescenariotest` checks that the IMAP
  resource sends flag changes as additions and removals, so a flag set offline
  and another set on the server meanwhile both survive, and that a message
  deleted on the server while flagged offline is deleted here too, with
  nothing left waiting.
- **Verify:** In a Plasma session, also confirm the desktop path: the IMAP
  resource rereads its password from the wallet when it reconnects, and the
  folder list shows the account as offline meanwhile. Edit an event offline and
  the same event in another client, reconnect, and check that the conflict
  copy appears beside the server's version with a **Sync conflict**
  notification, which **Settings > Configure Notifications…** lists under
  Opus MC Conflict Guard.

### Verify the News workspace

- **Tracking:** [#168](https://github.com/mikepadiernos/opus-mc/issues/168),
  [#170](https://github.com/mikepadiernos/opus-mc/issues/170), and
  [#171](https://github.com/mikepadiernos/opus-mc/issues/171).
- **Current implementation:** Once the feed resource is installed, News is on
  unless it was turned off in **Settings → Misc → Features**, and the **News**
  button shows `KMail::NewsWorkspace`: All Unread, Starred, and the Local Feeds
  tree, an article list, and a reader. The first time it is shown it creates the
  local feed resource instance if the profile has none. **Add Feed…** opens the
  Subscribe dialog, and the feed tree's context menu manages folders and feeds.
  CI runs `newsarticlebrowsertest`, `newsarticlefiltermodeltest`,
  `newssubscribedialogtest`, `opmltest`, and the resource's isolated Akonadi
  test; the workspace itself has not run in a Plasma session. The article list's
  **View** menu chooses Default rows (title, feed and date, and a plain-text
  preview) or Compact rows, Newest First or Oldest First, and Unread Only, and
  saves the choices (#261). Protected feeds take a user name and password in
  the Subscribe dialog or with **Credentials…** in the feed's menu; the
  password is only in the system keychain, and is sent only over HTTPS or to
  this computer (#263).
  **Pin to Top** in a feed's menu lists it under All Unread and Starred (#271).
  **Feed Settings…** pauses updates, marks changed articles unread again, marks
  old new articles read, and filters new articles (#282), and sets the feed's
  own article order, which a Nextcloud News feed takes from the server (#288).
  Keyboard shortcuts step through articles and feeds and act on the article
  (#323); `newsnavigationtest` covers the stepping, and the shortcuts are kept
  in `[News Shortcuts]`.
  **Mark Read When Scrolled Past** (#341) is kept as `MarkReadOnScroll` in
  `[News]`; `newsnavigationtest` covers the rows it marks.
  **Move To** and **Copy To** take a feed to another source, such as from
  Local Feeds to a Nextcloud News account (#463); a move unsubscribes the
  original only once the destination accepts the feed. `newssourcestest`
  covers the destinations offered. **Open Website** and **Open Feed Address**
  open a feed's site and address (#465); the site is kept in the feed's status.
  **Show the full article from its web page** in **Feed Settings…** (#460)
  makes each update download the pages of up to 10 new articles of a Local
  Feeds feed and keep their main text, found by
  `OpusMC::Feeds::readableContent()`, in the article; the reader shows it,
  sanitized, while the setting is on. `readablecontenttest`,
  `articlesynctest`, `newsarticlebrowsertest`, and the isolated
  `feedresourcetest` cover it.
- **Remaining work:** Newsgroups (M04 item 9).
- **Prerequisites:** A disposable profile, and the static feeds in `dev/feeds/`
  served with
  `python3 -m http.server 18090 --bind 127.0.0.1 --directory dev/feeds` (see
  [local services](testing/local-services.md#static-feeds)). Subscribe to
  `http://127.0.0.1:18090/rss.xml` for the reader's safety checks, to
  `index.html`, `single.html`, and `not-a-feed.html` for discovery, and import
  `subscriptions.opml` for OPML.
- **Verify:** On a fresh profile, confirm the **News** button is available
  without changing any setting, and that no feed resource instance exists before
  News is first shown. Subscribe by feed address and by a web page that links
  one or several feeds; confirm the name starts as the feed's title, the folder
  choice applies, and the feed lists its articles with an unread count. A
  failing address shows an error icon and tooltip. From the feed tree's context
  menu, create, rename, and delete a folder, move a feed between folders and the
  top level, delete a feed, and mark a feed, a folder, and the article list
  read; empty folders stay visible. Import an OPML export from Nextcloud News or
  Akregator, confirm the folders and feeds appear and a second import reports
  them as already subscribed, then export and re-import into a fresh profile.
  In the article list's **View** menu, switch to Compact Rows, Oldest First, and
  Unread Only; confirm long titles elide on one line, the order reverses, read
  articles leave feeds and Starred, an article read while shown stays until
  another list is chosen, and the choices survive a restart. Serve a feed that
  needs a password (for example over HTTPS with Basic authentication), confirm
  the Subscribe dialog asks for it on the 401 answer, that the feed updates, and
  that KWallet Manager shows the password under `opus-mc-feeds` and the feed
  list file does not. Change it with **Credentials…**, then unsubscribe and
  confirm the keychain entry is gone. Pin two feeds, confirm they appear under
  Starred in pin order and show their articles, survive a restart and a rename,
  and that **Unpin** from either list removes them. In **Feed Settings…**, add a
  filter word from an upcoming article's title and confirm it arrives read, in
  italics, with "Filtered" in its tooltip; pause updates and confirm **Update**
  leaves the feed as it is. Set **Article order** to **Oldest first** and
  confirm the feed's list turns over at once, the View menu's order is disabled
  while it is shown, and other feeds keep the View menu's order.
  Selecting an article marks it read and keeps it in All Unread until another
  source is chosen; **Keep Unread** and **Star** update the list and Starred;
  links and **Open in Browser** open the default browser; remote images stay
  blocked. Turn News off and confirm the window returns to Mail. Restart and
  confirm read and starred state persist. With focus in News, press **N**,
  **P**, **+**, **-**, **F**, and **D** and confirm each moves as described in
  the user guide; **S** and **U** change the article, and **Space** scrolls a
  long article and then moves to the next unread one. Change **Next Article**
  in **More > Configure Shortcuts…**, restart, and confirm the new key works
  and **N** in Mail still goes to the next message. Turn on **Mark Read When
  Scrolled Past**, scroll a feed's list down, and confirm the articles above
  the list are read and stay listed; scroll back up and confirm nothing else
  changes. With a Nextcloud News account added, **Copy To** a Local Feeds feed
  to the account and confirm both sources list it and the account downloads its
  articles; **Move To** another Local Feeds feed and confirm it leaves Local
  Feeds only after it appears in the account. Repeat the move with the network
  off: the feed is listed in both until the connection returns, then only in
  the account. Move an address the server refuses and confirm the original
  stays and the reason is shown. After a feed's first update, confirm **Open
  Website** opens its site, for a local feed and a Nextcloud News one, and
  **Open Feed Address** opens the feed.
  In a Local Feeds feed's **Feed Settings…**, turn on **Show the full article
  from its web page**, choose **Update**, and confirm new articles show the
  page's text without its menus, with images blocked; turn it off and confirm
  the feed's summary comes back. Go offline and confirm the full text stays
  readable.

### Implement Activity-linked workspace integration

- **Tracking:** [#14](https://github.com/mikepadiernos/opus-mc/issues/14) owns
  local restoration; [#39](https://github.com/mikepadiernos/opus-mc/issues/39)
  owns the adapter and handoffs. Check the board for current status.
- **Remaining work:** Implement the
  [workspace/Activities plan](integrations/workspace-activities.md) in M07/M08
  slices. The integration, its feature gate, and two-app acceptance are not
  implemented or verified.
- **Prerequisites:** Local workspace restoration over verified KMail settings,
  supported KDE Activities APIs, and a disposable Plasma/Akonadi test session.
- **Resume:** Begin with local context and pure restore-planner tests, then
  opt-in Activity associations; audit desktop file interfaces before handoffs.
- **Verify:** Apply/Dismiss, preserved drafts and identities, absent services,
  independent windows, and explicit attach/save/reveal without private-state
  access, automatic sharing, or mail-history disclosure.

### Plan Nextcloud services

- **Tracking:** No issue is linked yet. [M08](ROADMAP.md#m08-integrations) item
  7 and the [Nextcloud plan](integrations/nextcloud.md) describe the proposed
  integration.
- **Remaining work:** News sync is implemented in Opus MC's own resource
  (#189). **Add Account > Nextcloud Account…** in the Accounts window (#374)
  sets up News and a DAV account for calendars, tasks, and contacts; both need
  a Plasma session check. Notes need a new Akonadi resource. Akonadi remains the
  only local store.
- **Prerequisites:** The local services in
  [#43](https://github.com/mikepadiernos/opus-mc/issues/43) and the M00 Accounts
  window. The desktop-session runtime now allows the DAV resource; verify it
  there (see [caveats](CAVEATS.md#side-by-side-installation)).
- **Resume:** Open an issue, then add a disposable Nextcloud test server with
  Calendar, Contacts, Tasks, Notes, and News to the
  [local services](testing/local-services.md), using synthetic accounts and
  data.
- **Verify:** Follow the plan's
  [delivery and verification](integrations/nextcloud.md#delivery-and-verification)
  steps; real-server and real-Plasma checks gate each service's support claim.

### Carry over Plasma Impresario work

- **Tracking:** No issue is linked yet. The
  [Impresario carryover](parity/plasma-impresario.md) lists each feature with a
  decision and a destination milestone.
- **Remaining work:** Plasma Impresario is archived. Open an Opus MC issue for
  each Inherited, Adapt, or New entry when its milestone starts, naming the
  Impresario source issue. Close or point the open Impresario issues to their
  successors once the repository is writable.
- **Prerequisites:** The modernization baseline below, so each entry's inherited
  KMail code can be checked in a running build.
- **Resume:** Start with M01 entries marked Inherited (Unified Inbox, saved
  searches, rules, undo, composer autosave) to confirm the baseline, then the
  M07 shell entries the design depends on.
- **Verify:** Each carried feature is reported as Implemented or Verified only
  with this project's evidence. Impresario's caveats serve as edge-case
  checklists; its code is reused only after a license and architecture review.

### Establish the modernization baseline

- **Tracking and status:** No issue is linked for the full baseline.
- **Remaining work:** Inventory inherited account, mail, search, privacy, and
  desktop behavior; distinguish verified capabilities from proposed changes.
  Review legacy handbook topics in `docs/.old/` only as leads, then verify and
  migrate useful account setup, mail workflow, agent, and troubleshooting
  guidance into active docs.
- **Prerequisites:** A build environment with the required KDE PIM versions.
- **Resume:** Create scoped issues and capture reproducible build, test, and
  real-session results before implementing each roadmap area.
- **Verify:** The inventory identifies existing functionality, data and
  compatibility boundaries, test coverage, and any unverified behavior.

### Establish native standalone identity and suite runtime

- **Tracking:** [#47](https://github.com/mikepadiernos/opus-mc/issues/47); check
  the board for status.
- **Remaining work:** Deliver the
  [standalone suite target](development/architecture.md#standalone-suite-target):
  complete package/configuration identities, owned profiles and agents, and safe
  desktop-session integration. Native executable, desktop identity, per-profile
  application activation, and removal of default Kontact host coupling are
  implemented; this is not full standalone acceptance.
- **Prerequisites:** Inventory application versus shared-library dependencies
  and verify KDE PIM versions, activation, data ownership, and migration rules.
- **Implemented dependency boundary:** Pinned private KMailTransport,
  QtKeychain, and LibKGAPI patches isolate transport synchronization and
  credential operations. Loaded-library preflight, approved-agent discovery,
  private agent executable selection, explicit profile adoption, and backend
  ownership checks gate desktop-session startup. Actual client menu export,
  registrar registration, and toolbar action activation pass under disposable
  KWin/Xwayland. The private-bus mode remains an explicit rollback option.
- **Resume:** Complete the
  [normal-session acceptance gates](development/architecture.md#remaining-normal-session-gate):
  real named backends/accounts, native Wayland and Plasma-panel integration,
  notifications, token refresh, and safe expansion beyond approved providers.
  The application icon is in place; a logo and the remaining inherited icons are
  separately unfinished.
- **Verify:** Build and run without KMail, Kontact, or KOrganizer installed,
  allowing independently packaged KDE libraries/backends. Exercise enabled PIM
  features in Opus MC, then verify coexistence, native desktop services, and
  `opus-fm` Activity/file handoffs without sharing private profiles. M01 also
  requires KMail absent, installed but closed, and running in both startup
  orders; verify transport changes, credentials, agent shutdown, repeat
  activation, Plasma global menu, and explicit replacement/import rollback.
  Uninstalling KMail is not the fix and must not be required for coexistence.
  With KMail installed, send an Opus MC notification (for example, archive
  a folder) and confirm Plasma shows Plasma Opus Mail Client and its icon,
  not KMail, and that its settings in System Settings > Notifications are
  Opus MC's ([#612](https://github.com/mikepadiernos/opus-mc/issues/612)).

### Verify full-client default-handler activation

- **Tracking:** [#48](https://github.com/mikepadiernos/opus-mc/issues/48).
- **Current implementation:** The installer has opt-in `--default-mail`,
  discoverable desktop registration, scoped preference restoration, and
  active-profile forwarding in either session mode. Isolated installer and
  default-selection tests use synthetic application payloads.
- **Remaining work:** Verify full-client compose delivery and the Plasma
  default-applications UI in a disposable desktop session. The released PIM
  build-version mismatch is resolved; this does not establish runtime mail or
  desktop integration acceptance. Calendar, contact, and other default-client
  choices remain deferred until their feature handlers are implemented and
  verified.
- **Verify:** New and already-running activation, preserved URL arguments, KMail
  present and absent, per-user selection with a system/custom prefix, failed
  setup, and uninstall without overriding later user preferences.

## Related documentation

[Roadmap](ROADMAP.md) | [Caveats](CAVEATS.md) | [Branding](BRANDING.md)
