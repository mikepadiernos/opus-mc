# Workspace layout

This is the proposed development layout for the standalone Opus MC workspace,
not a claim that these controls are implemented. Follow the shared design system
for theming, spacing, icons, focus, and accessibility, and the
[Qt model and typed-service plan](feature-services.md) for implementation.
Enabled feature workspaces belong inside Opus MC, not in external PIM apps.

## Main toolbar and columns

By default, place the main toolbar vertically at the left of the primary column.
This is the initial placement, not a fixed sidebar: users can dock it at the
top, bottom, left, or right of the application. Keep it outside the Miller-style
navigation columns so it remains reachable as their content changes.

```text
Main toolbar       Primary column           Messages       Preview
-----------------  -----------------------  -------------  -------------
Hamburger menu     Unified mailbox/accounts  Message list   Thread/message
Mail
Calendar
Contacts
News
Tasks
Notes

[expanding spacer]

Sync (detected feature)
Application (menu)
- Network
- Activities (heartbeat)
- History
- Logs (if debugging is enabled)
```

The default toolbar order, from top to bottom when docked on the left, is:

1. Hamburger menu
2. Mail
3. Calendar
4. Contacts
5. News
6. Tasks
7. Notes
8. Expanding spacer, not a focusable control
9. Sync, scoped to the detected active feature
10. Application menu

The spacer consumes available vertical space, anchoring the utility controls at
the bottom rather than imposing a fixed gap. Keep every control reachable in
short windows and with large fonts; do not let the spacer clip actions.

The Application menu contains **Accounts**, **Network**, **Activities** with a
heartbeat status, **History**, and **Logs** only when debugging is enabled, in
that order.
These are menu entries, not additional permanent toolbar buttons.

### Movable, editable toolbar

Support both the horizontal action-bar and vertical side-toolbar arrangements
shown in the reference screenshots:

- **Placement:** allow docking above, below, left, or right of the workspace.
  Use horizontal orientation at the top/bottom and vertical orientation at the
  left/right. Provide drag-to-dock and keyboard-accessible placement commands;
  repositioning must not require precise dragging.
- **Buttons:** provide a toolbar editor to add available action buttons, remove
  buttons, reorder them, and insert/remove separators and expanding spacers.
  Feature buttons and supported mail commands must not be restricted to the
  initial default list.
- **Action catalog:** expose existing registered actions with recognizable names
  and themed icons, including supported commands such as New Message, Check
  Mail, Print, Reply, Reply All, Forward, previous/next message, Archive, and
  Move to Trash. List only actions implemented for the relevant window or
  feature; screenshots are layout references, not proof of new capabilities.
- **Presentation:** default to 22 px symbolic icons with labels off; users can
  change the icon size and show labels to the right of the icons. Preserve
  supported icon size and icon/text choices when docking changes. Rotate the
  layout, not the icons or text. The expanding spacer follows the toolbar's
  orientation: it pushes trailing utilities down in a vertical toolbar or toward
  the trailing edge in a horizontal toolbar. Keep overflow and essential
  controls reachable in narrow/short windows.
- **Editing and locking:** make configuration explicit and reversible, with
  accessible move-up/move-down controls as alternatives to drag reordering.
  Provide lock/unlock behavior for placement so routine clicks do not move the
  toolbar. Editing a button or moving the toolbar must not trigger its command.
- **Persistence:** save placement, button order, separators/spacers, supported
  presentation choices, and lock state in the app-owned profile/window
  configuration. Retain them across restart and toolbar rebuilds. The left-side
  default is applied once per profile, after saved window state is restored, and
  then recorded so later user choices are not overwritten.
- **Recovery:** provide Restore Default Toolbar without resetting accounts,
  message state, shortcuts, or unrelated layout preferences. Keep a
  keyboard-accessible route to application commands and toolbar configuration
  even if users remove menu buttons or hide the toolbar.

Reuse the existing registered actions and their enabled/check states, shortcuts,
selection context, confirmations, and permission checks. A toolbar button and
its menu/keyboard counterpart must invoke the same command; customization must
not create an independent action implementation or bypass safeguards.

The inherited [`KMMainWin`](../../src/kmmainwin.cpp) already exposes
`KStandardActions::configureToolbars`, `KEditToolBar`, and window-state
save/restore. Toolbar editing calls `slotUpdateGui()` to rebuild XMLGUI and
restore window settings. Build the planned toolbar on the existing
`KToolBar`/XMLGUI action system, verifying all four allowed docking areas,
orientation-aware spacers, dynamic action restoration, and stable action
identifiers. The separate reader has its own toolbar configuration in
[`KMReaderMainWin`](../../src/kmreadermainwin.cpp); do not overwrite it when
customizing the main window.

These are requirements for the planned Opus MC toolbar. The existing editor is a
reuse point, not evidence that the full feature-toolbar layout and every
customization above are already implemented.

**Status:** `KMMainWin` places `mainToolBar` on the left by default (#81, #85),
pending build verification. The default is applied once per profile after saved
window state is restored, which also replaces a top placement saved before this
default existed.

### Column toolbars

Toolbars other than the main toolbar sit in a column, above or below its
content, as described in
[toolbars and customization](../philosophy/design.md#toolbars-and-customization-proposed)
([#371](https://github.com/mikepadiernos/opus-mc/issues/371)). The contract
above applies to them: registered actions only, explicit editing, a lock,
keyboard placement, persistence, and recovery.

- **Placement:** a workspace, a column in it, an edge (top or bottom), and an
  order among the toolbars on that edge. Columns need stable identifiers, such
  as Mail's primary column, folder columns by depth, message list, reading pane,
  and right column, so a saved placement survives layout changes. A placement
  whose column no longer exists falls back to the workspace's first column, top
  edge.
- **Model:** `MessageListToolBarLayout`
  ([#237](https://github.com/mikepadiernos/opus-mc/issues/237)) holds one
  toolbar's items, icon size, labels, lock, and above or below placement for the
  message list. Generalize its placement to a column and an edge, and save one
  group per toolbar under a stable identifier: `search`, `statusFilters`, and a
  generated identifier for each custom toolbar, with its display name saved
  beside it.
- **Widgets:** build each column toolbar as a `KToolBar` inside its column's
  layout rather than in a main-window dock area, so it moves with its column,
  slides off with it on narrow windows, and never covers content.
- **Reading pane:** the preview's toolbars belong to the main window.
  `KMReaderMainWin` keeps its own toolbar settings.

The default button set is implemented in #111, with offscreen tests
(`maintoolbaractionstest`); it is not yet verified in a real Plasma session:

- `src/kmmainwin.rc` (version 570) lists the hamburger menu, Mail, Calendar,
  Contacts, News, Tasks, Notes, the expanding spacer, Sync, and the Application
  menu, at 22 px with labels off. `KMail::MainToolBarActions` registers the new
  actions, each with a `-symbolic` icon; News uses `rss-symbolic`.
- Mail is the checked feature. Contacts is available and opens the address book
  in the main window through `KMail::FeatureWorkspaceStack`, which creates
  `KMail::ContactsWorkspace` on first use and blocks mail shortcuts while Mail
  is hidden ([#127](https://github.com/mikepadiernos/opus-mc/issues/127)).
  Calendar ([#299](https://github.com/mikepadiernos/opus-mc/issues/299)), News,
  Tasks ([#303](https://github.com/mikepadiernos/opus-mc/issues/303)), and
  Notes ([#307](https://github.com/mikepadiernos/opus-mc/issues/307)) are
  available too.
- Sync triggers the existing Check Mail command and names Mail as its scope.
- The Application menu holds Network (the existing Work Offline / Work Online
  command), Activities (the Mail Operations window: background jobs from the
  progress manager and agent errors, with a text status that counts running or
  failed jobs), Folder History (the existing folder switcher, where Enter now
  opens the chosen folder), and Logs (the filter log, shown only while debug
  logging is on).
- The inherited buttons (New Message, Print, Check Mail In, Reply, Forward, Move
  to Trash, Create To-do, and others) are no longer on the default toolbar, but
  stay registered: **Configure Toolbars**, in the toolbar's context menu and in
  **Appearance > Layout > Sidebar**, lists them under available actions.
  User-chosen filter, tag, and plugin buttons keep their place.

Sidebar presentation is implemented in #117, with offscreen tests
(`sidebarpresentationtest`); it is not yet verified in a real Plasma session:

- **Settings > Appearance > Layout > Sidebar** offers the icon size (16 to 64
  px, plus any size chosen from the context menu), **Show labels beside icons**,
  and **Restore Default** (22 px, labels off).
- `KMail::SidebarPresentation` edits the same `KToolBar` icon size and text
  position as the toolbar context menu and saves the window state at once, so an
  XMLGUI rebuild or a restart keeps the choice. A value equal to the
  `kmmainwin.rc` default is stored as no override. Placement is never changed.
- Settings applies only a changed choice; a text style chosen in the context
  menu, such as text under icons, is kept unless labels are turned off.
- `MainToolBarActions` gives the hamburger menu its symbolic icon, so every
  default sidebar action uses a `-symbolic` Breeze icon. With labels off, each
  button keeps its accessible name and tooltip.

The Settings window's page list follows the same rules, implemented in #139 with
offscreen tests (`settingspagelisttest`) and not yet verified in a real Plasma
session:

- `KMail::SettingsPageList` sets its own item delegate on `ConfigureDialog`'s
  page view through the public `KPageView::setItemDelegate()`. Page icons from
  plugin metadata are drawn as `-symbolic` theme icons, mapping
  `accessories-text-editor` and `preferences-desktop-theme`, which have no
  symbolic variant, to `document-edit-symbolic` and
  `preferences-desktop-theme-global-symbolic`.
- The default is 16 px icons with labels beside the icons. The list's context
  menu and **Appearance > Layout > Settings Sidebar** offer 22 and 32 px icons
  and labels off, with **Restore Default**. Without labels, each page shows its
  name as a tooltip and keeps its accessible name, and the list stays wide
  enough for the search field.
- **Classic page list** restores KDE's own delegate and icon size, as the
  [Classic naming](../philosophy/design.md#classic-naming) rule requires; the
  Opus MC choices are kept for switching back.
- A presentation change re-lays out the existing list: the current page, the
  search filter, and unsaved page edits are kept. Right-clicking a page opens
  the menu without opening the page. The choice is saved in the application
  configuration (`Settings Page List` group).

Icon normalization is implemented in #213, with offscreen tests
(`iconnormalizertest`); it is not yet verified in a real Plasma session:

- Icon themes draw icons of one nominal size at different visible sizes. Breeze
  has 32 px artwork that fills the canvas for some symbolic icons, such as Mail
  and Sync, and only fixed 24 px artwork, drawn in the middle of a 32 px slot,
  for others, such as Calendar and Network.
- `KMail::IconNormalizer` measures an icon's visible content (pixels above a
  small alpha threshold) and scales and centres it so its larger dimension
  matches the reference extent: the median extent of the theme's Network,
  Activities, History, Logs, and Calendar symbolic icons at the same size and
  scale. Content within one pixel, or a tenth of the extent, stays unchanged,
  so near-matching icons stay crisp. Icons keep their requested slot size, so
  layouts do not change.
- `KMail::IconNormalizationStyle` wraps the application style and replaces the
  icon in the options of tool buttons, menu items, item views, buttons, tabs,
  headers, combo boxes, and tool boxes before the wrapped style draws them, so
  it works with Breeze and other styles. `KMMainWin` wraps a replaced style
  again after a widget style change. The folder accordion's headers and the
  icon-only Settings page list draw their icons themselves and call
  `IconNormalizationStyle::iconFor()`.
- Areas follow the nearest known ancestor: menus and the menu bar, the status
  bar, the main toolbar (`mainToolBar`), other toolbars, and widgets marked with
  `IconNormalizer::setArea()`: the folder list, favourite folders, and the
  Settings page list. Everything else is **Everywhere else**.
- **Settings > Appearance > Layout > Icons** offers **Normalize icon sizes**
  and one check box per area. Each is stored in the application configuration's
  `UserInterface` group and defaults to on: `NormalizeIcons`,
  `NormalizeMainToolBarIcons`, `NormalizeToolBarIcons`,
  `NormalizeStatusBarIcons`, `NormalizeMenuIcons`, `NormalizeFolderListIcons`,
  `NormalizeSettingsListIcons`, and `NormalizeOtherIcons`. Changes apply on
  Apply or OK, without a restart; turning the switch off draws every icon at
  its native size. **Defaults** restores the switch and every area.
- The message list's row icons are drawn by messagelib's own delegate and are
  not normalized; see [Caveats](../CAVEATS.md#icon-normalization).

Showing and hiding main window areas is implemented in #214, with offscreen
tests (`areavisibilitytest` and `folderaccordiontest`); it is not yet verified
in a real Plasma session:

- **View** lists **Show Menubar** (`options_show_menubar`), **Show Main
  Toolbar** (`view_show_main_toolbar`), **Show Folder List**
  (`view_show_folder_list`), **Show Message Preview Pane**
  (`view_show_message_preview`, worded as the Settings choice), and **Show
  Statusbar**
  (`options_show_statusbar`). `kmail_part.rc` (version 567) lists only the
  folder list and message preview, which the part owns.
- **View > Folder Sections** lists **Show Unified Mailboxes Section**
  (`view_show_unified_section`), **Show Snoozed Section**
  (`view_show_snoozed_section`), **Show Local Folder Section**
  (`view_local_folder_section`), and one action per account in the
  `view_account_sections` action list, named
  `view_show_folder_section_account_<collection ID>` so an assigned shortcut
  stays with the account. They are enabled only in accordion mode.
- Persistence: the menu bar uses `ShowMenuBar`; the toolbar and status bar are
  saved with the window state by `KMainWindow`; the folder list uses
  `ShowFolderList` (`Geometry` group, default on); the message preview sets
  `readerWindowMode` to hidden and remembers the shown position in
  `LastShownReaderWindowMode` (default below), then lays out every main window
  again; folder sections are saved as `HiddenSections` in the `FolderAccordion`
  group, which replaces `ShowLocal`. `ShowLocal` is still read when
  `HiddenSections` is absent and still written for older versions. View menu
  changes apply at once.
- **Settings > Appearance > Layout > Show** lists the same areas, except the
  message preview, which the page's **Message preview pane** choice already
  covers, and the folder sections. It triggers the View actions on Apply or OK,
  so each entry has the action's own wording and stored value, and **Defaults**
  shows every area.
- Settings is the primary place for every setting, with at most one menu
  besides (#408). Show Menubar and the main toolbar are therefore only in
  **View** and **Appearance > Layout > Show**: the Settings menu no longer lists
  `options_show_menubar`, and `KMMainWin` turns off KXmlGui's standard toolbar
  menu (`StandardToolBarMenuHandler`, **Settings > Show Toolbar**). Kontact's
  part keeps Kontact's own Settings menu.
- The rest of the #408 audit, each with Settings and one menu:
  - **View > Folder Icon Size** (`view_folder_icon_size`, `IconSize` in
    `[MainFolderView]`) is also **Appearance > Layout > Folder icon size**.
    MailCommon's folder header menu offered the same value as **Icon Size**;
    `KMail::FolderHeaderMenu` replaces that menu with its columns, **Folder
    Tooltips** (Settings' **Folder tooltips**, saved through
    `KMailSettings::toolTipDisplayPolicy`), and **Sort Folders**, without the
    icon size. `folderheadermenutest` covers it.
  - **View > Accordion Folder List** (`view_folder_accordion`) is listed in
    **Appearance > Layout > Show** above the folder sections, which its check
    box enables (`AreaVisibilitySettingsWidget::setActions()`).
  - **Configure Toolbars…** (`options_configure_toolbars`) is no longer in any
    window's Settings menu: KToolBar's context menu always offers it, and the
    dialog opens it from **Appearance > Layout > Sidebar**, **Composer >
    General > Composer**, and **Appearance > General > Message Window**. Its
    shortcut, if assigned, still works.
  - The composer and message windows turn off KXmlGui's toolbar menu, which
    also removes **Show Toolbar** from the toolbars' context menus. **View >
    Show Main Toolbar** and, in the composer, **Show Text Direction Toolbar**
    take its place (`SidebarPresentation::createToolBarVisibilityAction()`),
    saved with the window state as before. `KMail::WindowToolBarsSettingsWidget`
    lists them in Settings for the most recently opened window of its class.
    The composer's HTML toolbar follows **Formatting (HTML)**, a command for the
    message, so it has no toggle. `kmcomposerui.rc` (528) and
    `kmreadermainwin.rc` (534) use `noMerge` Settings menus so KDE's standard
    menu cannot add these back.
  - **View > Use Fixed Font** and **Disable Emoticons** change
    `MessageViewerSettings::useFixedFont` and `showEmoticons`, saved settings
    rather than commands for one message, so **Appearance > General > Message
    Window** lists them as **Use fixed font** and **Disable emoticons**;
    `KMReaderWin` names messagelib's **Disable Emoticon** in the plural.
  - **View > Message List** repeated the message list's header menu:
    **Sorting**, and **Aggregation** and **Theme**, which set the defaults that
    **Appearance > Message List** also sets. `KMMainWidget` removes the three
    submenus after messagelib builds them and keeps the tab commands; the
    dialog's labels are now **Aggregation** and **Theme**. Sorting is the
    view's state, like clicking a column header.
- **Settings > Appearance > Message List > Search and Filters**
  (`KMail::SearchFiltersSettingsWidget`) mirrors **View > Search and Filters**
  and the toolbars' and tabs' context menus: **Classic Search Row**, **Show
  Search Toolbar**, **Show Status Filters Toolbar**, and **Show Filter Tabs**
  trigger their View actions, and each toolbar's position, icon size, and
  labels and the tabs' position and labels go through
  `MessageListToolBar::changeLayout()` and `FilterTabBar::changeAppearance()`,
  which save as the context menus do. **Configure Toolbar…** opens the
  toolbar's editor. The context menus no longer offer **Hide**, and the View
  menu no longer offers **Configure Search Toolbar…** or **Configure Status
  Filters Toolbar…** (`view_search_toolbar_configure`,
  `view_status_filters_configure`), so each setting has the dialog and one
  menu. **Defaults** restores the shown state, position, icon size, and labels;
  a toolbar's **Restore Default** restores its items.
- The search field has one setting, **Show Search Toolbar** (#237). messagelib
  adds **Show Quick Search Bar** (`show_quick_search`, Ctrl+H) to the action
  collection with each pane; `KMMainWidget` removes it, the `.rc` files no
  longer list it, and `view_search_toolbar` takes Ctrl+H as its default.
  `MessageListToolBarLayout::mergeQuickSearchSetting()` carries a hidden quick
  search bar over once, as `Visible=false` in `SearchToolBar`, recorded by
  `QuickSearchMerged`; `MessageListSettings::showQuickSearch` is then kept on so
  the rows are never empty. The Classic row and a field held by no toolbar
  follow the same setting (`SearchFieldAction::setShownAtHome()`).
- While the folder list is hidden, its width is not saved, so it returns at its
  previous width.
- Default shortcuts, implemented in #215 (`KMail::AreaShortcuts`), are
  Ctrl+Alt+1 Show Main Toolbar, Ctrl+Alt+2 Show Folder List, Ctrl+Alt+3 Show
  Message Preview Pane, Ctrl+Alt+4 Show Statusbar, Ctrl+Alt+5 Show Unified
  Mailboxes Section, Ctrl+Alt+6 Show Snoozed Section, and Ctrl+Alt+7 Show Local
  Folder Section; Show Menubar keeps KDE's Ctrl+M. They are assigned before
  `createGUI()`, so shortcuts saved in **Configure Keyboard Shortcuts** replace
  them; Kontact's part assigns those of the actions it owns. Account section
  actions have no default; when an account appears after the GUI is built, the
  GUI factory reapplies saved shortcuts so an assigned one takes effect.

KDE's toolbar machinery already provides much of the customization above:
**Configure Toolbars** adds, removes, and reorders buttons and separators, and
its **Defaults** button restores this set. The toolbar's context menu changes
icon size and text position and locks toolbar positions, and an unlocked toolbar
can be dragged to any edge. Keyboard-accessible placement, button locking,
orientation-aware spacer editing, and a Restore Default Toolbar command that
leaves other settings alone are still planned.

## Control roles

- **Hamburger menu:** exposes application commands and settings, retaining
  access to existing configurable actions.
- **Mail, Calendar, Contacts, News, Tasks, Notes:** select the corresponding
  feature area. Distinguish the active feature from hover and keyboard focus.
  Explain unavailable features without presenting placeholder workspaces as
  functional. News is the RSS and Atom feed reader.
- **Sync:** uses the active feature and its selected account/collection scope.
  Expose the detected feature and effective scope in its accessible name,
  tooltip, and status presentation. Route requests through that feature's
  verified synchronization controls; do not implement a new sync engine or
  silently widen a request to every account. Explain when sync is unavailable.
- **Application menu:** groups application-wide status and support controls at
  the bottom, separate from the hamburger menu's command/settings entry point.
- **Network, within Application:** shows network access state and offline
  status. Candidate interaction is in
  [R18](../philosophy/inspirations.md#r18-network-access-state-and-offline-start);
  verify it against the inherited networking controls first. Expose
  understandable online/offline and connection state without implying that one
  connection indicator proves every account is synchronized.
- **Activities, within Application:** presents activity/operation status with a
  heartbeat indicator and access to the Activity/workspace controls described in
  the [integration plan](../integrations/workspace-activities.md). Keep
  operation activity and the selected Plasma Activity distinct. Opening it must
  not automatically switch desktop Activities or apply a workspace.
- **History, within Application:** opens navigation history; keep it distinct
  from diagnostic logs and private message content.
- **Logs, within Application:** appears only when debugging is enabled and opens
  diagnostic information with appropriate privacy safeguards. Opening the menu
  must not itself enable debug recording.

Use themed icons, accessible names, descriptive tooltips, visible keyboard
focus, and text alternatives. Do not rely on icons or color alone for meaning.
Provide a textual equivalent to the heartbeat and respect reduced-motion
preferences; animation must not be required to understand progress or failure.

## Feature panes and data flow

The toolbar and columns are presentation and navigation, not another storage
layer. Bind them to the feature boundaries in the
[implementation plan](feature-services.md#feature-boundaries):

- **Mail:** existing account/folder and message-list models supply the primary
  column and messages. The selected thread/message feeds the existing reader;
  typed Mail commands coordinate draft, archive, and other verified jobs.
- **Calendar:** calendar selection and event/agenda views share the same
  underlying event records. Specialized calendar grids need not imitate the Mail
  column layout.
- **Contacts:** address-book selection, contact list, and detail/editor share
  the contact model and typed write operations.
- **News:** feed sources and folders, the article list, and the article view,
  over the local feed store and an optional Nextcloud News account. Do not
  present a source as working before it is verified.
- **Tasks:** task-list selection, list/detail, and any optional Kanban view are
  projections of the same to-do records, not mail follow-up flags.
- **Notes:** note-collection selection and list/editor use a verified note
  backend. Explain unavailable storage instead of silently substituting a store.

Models and proxies deliver data and Qt model notifications to the views. User
commands pass explicit item/collection/account identities to small typed
services, which coordinate asynchronous jobs. Akonadi and its resources retain
persistence, caching, and supported provider synchronization.

Keep loading, empty, unavailable, error, and locally saved/sync-pending states
distinct and close to the affected pane or action. A completed local write is
not proof of remote synchronization. Network availability, a heartbeat, and
per-resource sync completion are different signals, not interchangeable success
indicators.

Retain each feature's selection, scroll position, and unsaved editor state
across navigation. Late preview results must not replace the newly selected
message; writes keep their captured target and report failures even if focus
changes. Keep model/view updates on the GUI thread without blocking the shell
while backend jobs run.

## Message threading and grouping

The message column will support threading/grouping by **email address**,
**topic/subject**, **conversation**, **date**, **keywords**, **rule(s)**,
**alphanumeric**, or **any combination** of these. Follow the
[composable grouping contract](../philosophy/design.md#composable-threading-and-grouping).
Let users choose criterion order, grouping levels, and within-group sorting
through keyboard-accessible controls; show the active policy and account scope.

Conversation trees retain real reply relationships. Other grouping modes must
not imply those relationships or change the selected message's reply target.
Preserve selection, stable message IDs, and source-account routing across
regrouping. Grouping and rule-based views must not copy, move, or rewrite mail
or implicitly execute destructive rules.

## Keyboard workflow

Opus MC is keyboard-first, with Vim-like navigation throughout the supported
feature workspaces. Essential actions must be reachable without a mouse; pointer
controls and standard Qt/Plasma keyboard operation remain available. This is a
planned interaction contract, not a claim that a full Vim command language or
modal text editor is implemented.

Within navigation focus, provide these equivalent bindings:

- **h / Left:** return to the parent column; from the primary column, open
  feature choice.
- **j / Down:** move to the next entry in the focused list or feature selector.
- **k / Up:** move to the previous entry in the focused list or feature
  selector.
- **l / Right:** descend or advance to the next available column; from feature
  choice, return to the current feature without switching. From selected-message
  navigation, enter its attachment list when attachments exist.
- **Enter:** activate the focused entry according to its context: disclose an
  accordion, open a thread, start a reply, select a feature, or open composition
  addressed to the chosen message contacts.
- **Space:** open new composition from unified mailbox/accounts navigation; from
  message-view navigation, open that message's contacts.
- **Ctrl+Space:** toggle the focused contact in the message-contact selector's
  recipient selection.
- **Escape:** dismiss feature choice or transient controls and restore focus
  without silently discarding edits.
- **Tab / Shift+Tab:** move between available controls and panes, including a
  parent folder's messages when it also contains subfolders.

Apply letter bindings only to navigation, never as application-global character
shortcuts. Search fields, composers, note/contact/event/task editors, and
embedded message controls retain their normal typing and activation behavior.
Keep bindings discoverable and remappable; preserve saved shortcuts and expose
conflicts rather than silently overriding them. **Go > Navigation Letters…**
replaces h, j, k, and l (#560), and **View > One Column at a Time** (#562) shows
only the focused column, with `KMail::ColumnNavigator::pathBar()` naming them.
Arrow-key alternatives, visible focus, accessible action names, and predictable
focus restoration are required.

The toolbar provides a visible feature-selection entry point alongside the
[keyboard feature selector](../philosophy/design.md#keyboard-feature-selection).
Left from primary-column navigation opens feature choice; Up/Down moves the
choice, Enter activates, and Escape or Right returns without switching.

The
[mail column workflow](../philosophy/design.md#milleryazi-style-mail-columns)
starts with unified mailbox/accounts, followed by messages and preview. Enter on
a message opens its thread; Enter from preview navigation starts a reply. Space
from unified mailbox/accounts navigation opens a new-mail composer, never sends
immediately. Preserve navigation context and normal text-editing and
embedded-control behavior.

Keep the Sync control, Application menu, and each available menu entry reachable
by keyboard with predictable focus restoration after dismissal. A spacer never
receives focus. Changing feature or pane changes the visible Sync scope, not the
destination or identity of an already submitted operation or open composer.

### Message attachments and preview

With a message selected, **Right/l** from message-list or message-view
navigation opens its attachment list, when attachments exist, and moves focus
there:

```text
Selected message > Attachment list > Attachment preview
                       j / k          Right-hand pane
```

Selecting an attachment with Up/Down, j/k, or the pointer shows its preview in
the pane to the right. Keep the message and attachment identity clear and
**Left/h** available to return to the parent pane with selection restored. Enter
on the message itself still opens its thread; Enter from message-view navigation
still starts a reply.

Without attachments, retain normal message-preview navigation rather than
opening an empty attachment list. Distinguish attachments still loading or
unavailable offline from a confirmed absence. Bind the list to the selected
message, not every message in a subject/group; discard stale previews after the
message or attachment selection changes.

Use the existing safe viewer capabilities for supported previews. Selection must
not execute an attachment or launch an external application. Explain unsupported
or unavailable previews and offer explicit open/save/download actions where
appropriate; do not silently enable external content.

### Message contacts and recipient selection

**Space** from message-view navigation opens a contact/participant selector for
the current message, including its **sender and Cc addresses**. Show each
address's header role and actual email address alongside its display name. An
address need not exist in an address book to appear here, and opening the
selector must not create or modify contact records.

**Up/Down or j/k** moves focus. **Enter** with no marked contacts opens a new
composer addressed to the focused contact. **Ctrl+Space** toggles the focused
contact in a persistent marked set; users can mark several contacts, move focus
without losing marks, and press **Enter** to open one composer addressed to all
marked contacts. Show selection marks and the recipient count accessibly;
deduplicate repeated mailbox addresses without conflating different addresses
that share a display name.

The resulting composer exposes the complete recipient list and sender identity
for review and editing. Follow the selected message's verified account-routing
rules without changing an existing draft. **Enter opens composition only; it
does not transmit mail.** Sending remains a separate explicit action.

**Escape or Left/h** closes the selector and returns to the message without
sending or creating a draft. Reset transient marks when opening a different
message's selector, and never leak a previous message's selections into it. Keep
Space's normal editing, button activation, and embedded-view behavior when those
controls have focus. Ctrl+Space must be scoped/remappable and must not silently
override input-method or user shortcut bindings.

### Nested mail folders

The Mail workflow supports subfolders within subfolders, not just one folder
level. Use successive Miller/Yazi-style columns for the selected folder path:

```text
Primary          Folders        Subfolders      Messages      Preview
---------------  -------------  --------------  ------------  -----------
Work account  >  Projects    >  Client A     >  Message    >  Thread
                                Releases

Deeper path: Work > Projects > Client A > 2026 > December > Messages
```

The current folder list offers a saved **View > Accordion Folder List** toggle
back to the **Classic** tree. It retains the existing view, selection-model
object, native folder delegate, and source proxy chain; a permanent presentation
proxy only orders section roots and supplies header heights. Local visibility
hides a view row, not a collection, so its active mailbox is not removed from
selection. Account reordering never calls a backend collection-move operation.
Calendar, Tasks, Contacts, Notes, and News install the same accordion through
`KMail::FeatureAccordion` (#556), each with its own settings group and toggle;
their pinned views are still to come.

Keep Unified first, Snoozed second, and optional Local third above account
accordions in the primary column, as defined in the
[accordion contract](../philosophy/design.md#primary-column-mail-accordions).
Expanding an account reveals its existing folder hierarchy. With **View >
Folder Columns** on
([#546](https://github.com/mikepadiernos/opus-mc/issues/546)), selecting a
folder exposes its children in the next folder column and its own
messages in the message column; selecting a child repeats this pattern at any
backend-supported depth without a fixed one- or two-level UI limit. The columns
present the folder list's own model and select through its selection, so the
current folder and folder actions stay the folder list's.

**Up/Down** chooses entries in the focused folder column. **Right** descends
into the selected folder's child column when children exist; at a leaf it
advances to messages. **Left** returns one column toward the parent, restoring
selection and scroll position. Only Left from the primary column opens feature
choice. Keep a parent folder's own messages reachable through the normal Tab
focus order even when Right leads to subfolders. Enter on an accordion header
still expands/collapses it; Enter on a message still opens its thread.

Show the account and selected folder path clearly. When space is limited, scroll
or slide the visible column window to retain the focused level and nearby
context, without losing the full path or making earlier levels unreachable.
Changing an ancestor replaces stale descendant columns and preview content; it
must not show a previous branch's messages as the new selection.

Build these columns from the existing collection hierarchy and stable collection
IDs, not copied folders or concatenated folder-name paths. A unified or filtered
view only exposes a child hierarchy when that view defines one; never invent
provider folders for virtual results. Preserve subscription and permission
boundaries, and distinguish loading/unavailable children from a confirmed empty
folder.

## Ownership and acceptance

M00 owns the shared Miller/Yazi-style column navigation, including column focus,
backtracking, nested columns, and scoped key routing, and the shared accordion
component. M07 owns toolbar layout, feature entry points, region focus routing,
and navigation history; M01 owns mail actions and network/account behavior.
Calendar, Contacts, News, Tasks, and Notes retain their own models, commands,
and verified sync capabilities under M02, M03, M04, M06, and M05. Coordinate
Activities with M08 and diagnostic privacy with M09. Track the shell contract
under [#12](https://github.com/mikepadiernos/opus-mc/issues/12) and
typed-service implementation under
[#49](https://github.com/mikepadiernos/opus-mc/issues/49).

Before claiming implementation, verify toolbar order, expanding-spacer behavior,
active-feature state, unavailable features, keyboard-only access, narrow and
short windows, large text, light/dark and high-contrast themes, localization,
and screen-reader names. Check Sync scope after feature/selection changes,
offline and failed operations, late results, debug-only Logs visibility, and
heartbeat text/reduced-motion behavior. Preserve inherited settings and
configurable shortcuts; do not claim remote sync from a local save or network
status alone.

For toolbar customization, verify all four docking edges, both orientations,
keyboard-only placement/editing, adding/removing/reordering action buttons,
orientation-aware spacers, overflow, locking, restore defaults, and persistence
across restart and XMLGUI rebuilds. Check that menu/shortcut/button actions
retain the same enabled state and behavior, separate-reader settings stay
independent, and removing menu buttons never strands the user outside
configuration.

Verify complete keyboard-only workflows with both arrow and h/j/k/l bindings,
including feature choice, nested folders, thread opening, reply/new composition,
and returning from editors. Ensure typing h/j/k/l in an editable control never
navigates away, and exercise remapped/conflicting shortcuts and screen readers.

For nested folders, verify at least three descendant levels, folders containing
both mail and child folders, ancestor changes, duplicate folder names in
different accounts, deleted/offline folders, narrow-window column sliding, and
backtracking without losing selection or reaching feature choice prematurely.

Verify attachment presence/absence/loading, unsupported previews, safe handling,
rapid message/attachment changes, and focus restoration. For message contacts,
check sender/Cc roles, duplicate addresses, Ctrl+Space toggle behavior, focus
versus marked selection, one composer for multiple recipients, cancellation, and
no transmission from navigation keys.
