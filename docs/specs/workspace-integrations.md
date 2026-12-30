# Workspace and integration specifications

This document answers the planning questions of three M07 Workspace issues and
three M08 Integrations issues. Each section has three parts:

- **What exists now:** behavior verified by reading the current source, with
  the files, tests, and issues that show it.
- **Specification:** the required behavior, as rules.
- **Acceptance:** the checks that close the work. Each check says whether an
  existing offscreen test covers it, a new offscreen test is needed, or it needs
  a live Plasma session.

> [!IMPORTANT]
>
> Everything under **Specification** is planned behavior unless **What exists
> now** says otherwise. CI runs every test with `QT_QPA_PLATFORM=offscreen`
> ([Testing](../testing/README.md)). No shell or integration behavior in this
> document has been checked in a live Plasma session.

Ownership follows the
[workspace layout](../development/layout.md#ownership-and-acceptance): M00 owns
the shared column navigation, the accordion component, and the feature
registry; M01 owns mail actions, identities, and unified views; M07 owns the
shell; M08 owns desktop, provider, and companion handoffs.

## Define a configurable Plasma mail workspace shell and panel model

Tracking: [#12](https://github.com/mikepadiernos/opus-mc/issues/12).

**What exists now.** The shell is the inherited KMail window, extended in place.

- **Window:** `KMMainWin` in [`src/kmmainwin.cpp`](../../src/kmmainwin.cpp)
  builds its menus and toolbars from
  [`src/kmmainwin.rc`](../../src/kmmainwin.rc) and saves window state through
  `setAutoSaveSettings()`. The main toolbar moves to the left once per profile,
  after saved state is restored, and records `MainToolBarLeftDefaultApplied`
  so a later choice is kept ([#81], [#85]; not yet checked in a build).
- **Main toolbar:** `KMail::MainToolBarActions` provides the hamburger menu,
  Mail, Calendar, Contacts, News, Tasks, Notes, a spacer, Sync, and the
  Application menu ([#111], [#121]), covered by `maintoolbaractionstest`.
  `KMail::SidebarPresentation` sets icon size and labels ([#117]);
  `sidebarpresentationtest` checks that choices survive an XMLGUI rebuild and a
  restart and that placement stays independent.
- **Panes:** `KMMainWidget::layoutSplitters()` in
  [`src/kmmainwidget.cpp`](../../src/kmmainwidget.cpp) builds the inherited
  two-splitter layout from the `readerWindowMode` setting (hidden, below, or
  beside the list) and saves `FolderViewWidth` and `SearchAndHeaderHeight`.
  There is no header, footer, right column, or contextual panel.
- **Area visibility:** View actions show and hide the menu bar, main toolbar,
  folder list, message preview, status bar, and each folder section ([#214]).
  [`src/widgets/areashortcuts.cpp`](../../src/widgets/areashortcuts.cpp) gives
  them Ctrl+Alt+1 to Ctrl+Alt+7 ([#215]). Covered by `areavisibilitytest`.
- **Feature areas:** `KMail::FeatureRegistry` in
  [`src/features/`](../../src/features/featureregistry.h) reports each area as
  not built, disabled, backend unavailable, or available, and never enables one
  area because another is on (`featureregistrytest`).
  `KMail::FeatureWorkspaceStack` creates each workspace on first use and blocks
  mail shortcuts while Mail is hidden ([#127], `featureworkspacestacktest`).
  No code saves the active feature, so the window opens on Mail.
- **Feature selector:** `KMail::FeatureSelector` ([#530]) opens on Left from a
  feature's first column. `featureselectortest` covers choosing without
  switching and returning on Escape or Right; `columnnavigatortest` covers
  `leftFromTheFirstColumnOpensFeatureChoice`.
- **Column navigation:** `KMail::ColumnNavigator` moves focus with Left and
  Right, chosen letters ([#560]), F6, Shift+F6, and Escape ([#367]), runs Enter
  and Space actions ([#532], [#540]), and shows one column at a time ([#562])
  or only when narrow ([#581]). Its choices are saved in `[Navigation]`.
  **View > Folder Columns** ([#546]) is saved in `[FolderColumns]`. Covered by
  `columnnavigatortest`, `foldercolumnstest`, `foldercolumnsnavigationtest`,
  and `navigationlettersdialogtest`.
- **Mail accordions:** `KMail::FolderAccordion` pins Unified Mailboxes,
  Snoozed, and Local Folders above reorderable accounts, with one open section
  at a time ([#56], [#69]). It saves `AccountOrder`, `ActiveSection`,
  `HiddenSections`, and `Enabled` in `[FolderAccordion]`. `folderaccordiontest`
  covers pinned order, drag reordering of accounts only, exclusive sections,
  persistence, migration of older settings, large fonts, and right-to-left.
  Other areas use `KMail::FeatureAccordion` ([#556]) and `KMail::PinnedViews`
  ([#564]), covered by `featureaccordiontest`.
- **Search row:** the Search and Status filters toolbars, filter tabs, and the
  Classic search row exist ([#237]); toolbars in other columns remain ([#371]).

The issue body asks for sections that expand independently. The
[accordion contract](../philosophy/design.md#primary-column-mail-accordions)
and [#69] replaced that with one open section at a time; this specification
follows the contract.

**Specification.**

Regions:

- The window has five regions and a status bar, as in
  [window regions](../philosophy/design.md#window-regions-and-layouts-proposed):
  an optional header, the primary column, the main column, the right column,
  and an optional footer. The main toolbar sits outside them.
- The primary column holds the active feature's navigation: pinned views and
  accordions, or the Classic tree. The main column holds the feature's own
  columns. The right column and footer hold panels only.
- A side region or the footer shows only while it holds navigation or a shown
  panel. When it returns, it gets its previous size back.
- The main column offers four arrangements: **Classic** (the inherited
  splitters), compact (list above preview), wide (side by side), and one at a
  time. A focus preset hides the side regions.
- On first use, the Classic arrangement takes its sizes from
  `readerWindowMode`, `FolderViewWidth`, `SearchAndHeaderHeight`, and the saved
  splitter state, so upgrading needs no resize.
- Changing arrangement, hiding a region, or showing a panel keeps the account,
  folder, selected message, scroll position, focus, and any unsaved editor.

Panels:

- Every panel declares an identifier, its owning feature, the regions it may
  use, its default region, and its place in a fixed order within a region.
- From the View menu, each panel can be shown, hidden, set to hide when empty,
  and moved. A size set by dragging is kept for that panel.
- Each panel shows distinct states for no selection, loading, empty,
  unavailable, and error.
- Panels read data that is already loaded. Opening one never downloads headers
  or bodies and never edits another feature's records.
- Attachments is the only default panel, so the default window matches the
  Classic layout. The panel list follows
  [contextual panels](../philosophy/design.md#contextual-panels-proposed).
- A panel whose feature is not available in `FeatureRegistry` keeps its saved
  place, stays hidden, and the View menu says why.

Feature areas:

- The shell reads availability only from `FeatureRegistry`. It adds no second
  flag and no account editor in Settings; accounts stay in the global Accounts
  window ([#57], [#59]).
- Switching features keeps each feature's navigation and unsaved work. Turning
  off the shown feature returns to Mail and keeps the hidden workspace alive,
  as today.
- The selector follows the
  [selection contract](../philosophy/design.md#keyboard-feature-selection). A
  visible toolbar entry opens the same selector.

Accordions:

- Unified Mailboxes, Snoozed, and Local Folders stay pinned in that order.
  Accounts reorder below them by drag, Alt+Up and Alt+Down, or **Move Account
  Up** and **Move Account Down**. Order is saved by collection identifier.
- One section is open at a time. Enter or Space on a header opens or closes it,
  keeps focus on the header, and lets Down reach its first child.
- Opening a header never changes the mail scope, replaces the message list, or
  opens a message or composer. Selecting a folder sets the scope.
- Unified roles, custom views, and subscribed-folder scope belong to M01
  ([#24]).

Keyboard:

- Left, Right, the feature selector, F6, Escape, Enter, and Space follow the
  [keyboard contract](../development/layout.md#keyboard-workflow). Text fields,
  editors, and embedded message controls keep their keys.
- Every layout choice is a named action, so it appears in menus, the shortcut
  settings, and **Help > Find Action…**.
- Hiding the menu bar or toolbar never removes the keyboard route to commands
  and toolbar settings.

Persistence and reversibility:

- Layout state is saved in the app-owned profile. Until [#47] renames the
  configuration identity, that is the inherited `kmail2` configuration.
- A new default is applied once per profile and recorded, as
  `MainToolBarLeftDefaultApplied` does, so it never overwrites a later choice.
- Migration reads inherited keys and never deletes them.
- **Restore Default** for one area resets only that area. It never touches
  accounts, messages, shortcuts, or other areas.
- A **Classic** preset switches the folder list, toolbar, search row, window
  arrangement, and settings sidebar to their Classic choices in one step, and
  back, under [Classic naming](../philosophy/design.md#classic-naming).
- No shell element requires Activities, opus-fm, Nextcloud, or any optional
  integration.

Decisions needed:

- Whether the window reopens on the last active feature when it is still
  available. The recommendation is yes, falling back to Mail.
- What the optional header shows beyond account, folder, and account problems.

**Acceptance.**

- Pinned order, account-only reordering, exclusive sections, persistence, and
  right-to-left accordions: covered offscreen by `folderaccordiontest`.
- Area toggles and their shortcuts: covered offscreen by `areavisibilitytest`.
- Feature availability, choice versus activation, and Escape or Right return:
  covered offscreen by `featureregistrytest`, `featureselectortest`, and
  `columnnavigatortest`.
- Toolbar order, icon size, labels, and persistence across rebuild and restart:
  covered offscreen by `maintoolbaractionstest` and `sidebarpresentationtest`.
- New offscreen tests: the region model, panel placement and order, switching
  arrangements without losing selection or focus, Classic splitter carry-over,
  the Classic preset and its reversal, and header activation never changing the
  current collection.
- Live Plasma session: all four toolbar edges with drag and keyboard
  placement, Breeze, right-to-left, long translated labels, a screen reader,
  and fractional scaling.

## Specify saved workspaces and selective project-context restoration

Tracking: [#14](https://github.com/mikepadiernos/opus-mc/issues/14).

**What exists now.** Opus MC has no saved workspaces. There is no workspace
catalog, workspace identifier, or restore preview in the source, and the planned
`--reset-appearance` and `--no-workspace-appearance` options are not in
[`src/kmail_options.h`](../../src/kmail_options.h). Restoration today is a set
of separate inherited and new settings:

- Window state and toolbars: `KMMainWin` autosave.
- Pane sizes: `FolderViewWidth`, `SearchAndHeaderHeight`, and
  `readerWindowMode`.
- Folder tree expansion and current folder:
  `KMMainWidget::restoreCollectionFolderViewConfig()` uses `ETMViewStateSaver`
  with `[CollectionFolderView]`, and applies the inherited startup folder when
  **start in a specific folder** is set.
- Message-list tabs: `CollectionPane` in
  [`src/widgets/collectionpane.h`](../../src/widgets/collectionpane.h) restores
  messagelib's saved tabs only when no specific startup folder is set.
- Accordion order and open section, navigation options, and folder columns, as
  listed in the section for [#12] above.
- Several main windows only through session management:
  `KMKernel::doSessionManagement()` restores each saved `KMMainWin`.
  `kmmainwin.rc` has no action that opens a second main window.
- Inherited per-Activity filters for accounts, identities, transports, and LDAP
  servers in [`src/activities/`](../../src/activities/activitiesmanager.h).
  They hide items; they do not restore a layout. See the section for [#39]
  below.

**Specification.**

Scope and gating:

- Restoring the current context after restart or failure is core behavior and
  always on.
- Named workspaces and mail tabs are optional and off by default. Each stays
  off until a recorded workflow in M07 shows it helps, following
  [R09](../philosophy/inspirations.md#r09-reversible-workspace-customization)
  and [R26][r26].
- A workspace filters and arranges existing data. It is not an authorization
  boundary and never subscribes, downloads, moves, or copies anything.

Data:

- Each window keeps a **current context**, saved when it changes, not only on
  quit, so a crash restores the last saved context.
- A named workspace is a saved snapshot with a local identifier generated by
  Opus MC, a name, and a schema version. Activity UUIDs are never used as
  workspace identifiers.
- A snapshot holds six parts:
  - **Layout:** arrangement, region sizes, panel placement, and toolbar
    visibility.
  - **Tabs and selection:** open tabs, each with its collection and selected
    message.
  - **Scope:** per-feature collection references, unified-view membership, and
    saved search or filter.
  - **Panels:** which panels are shown and their order.
  - **Appearance:** the workspace layer of
    [theme layers](../philosophy/design.md#theme-layers-and-text-proposed).
  - **Task view:** list or Kanban.
- References use collection identifiers within the profile plus the last-known
  display name, so a missing collection can still be named. Account and
  collection records stay owned by Akonadi and M01.
- Workspaces live in the app-owned profile, never in Akonadi or a shared file.

Applying:

- The user chooses all, some, or none of the six parts for each workspace.
  Applying asks for nothing else.
- **Apply** first shows a preview: the parts that will change and the
  references that are unavailable. **Cancel** changes nothing.
- Before applying, keep the current context so it can be restored. If a part
  fails, report which parts changed and offer to return to the kept context.
  Never report complete restoration when a part failed.
- Applying never closes a dirty editor or composer, sends mail, or changes an
  existing draft's sender, recipients, or account.
- A workspace may suggest a sender identity for new drafts only. The sender
  stays visible and can be changed before sending.
- After a manual change, the window shows the workspace name as modified. A
  later automatic event, such as an Activity offer, never overrides a manual
  choice.

Startup and failure:

- At startup, restore the current context of each window. An inherited
  **start in a specific folder** choice still wins for the folder.
- A missing or offline collection keeps its reference and shows as unavailable
  in place. The saved reference is never overwritten by a fallback.
- An unreadable or newer-version snapshot is kept unchanged and reported; the
  window opens with the inherited defaults.

Independent windows:

- Each main window has its own current context. Applying a workspace changes
  only the window it was applied in.
- The catalog of named workspaces is shared by the windows of one profile.
  Saving in one window does not change another window.

Reset and migration:

- Scoped reset: layout, appearance, and scope can each be reset alone. Reset
  never deletes a named workspace; deleting one is a separate, confirmed
  action.
- The first current context is built from the inherited keys listed above.
  Migration writes new keys and leaves the inherited ones unchanged.
- `--reset-appearance` and `--no-workspace-appearance` are the recovery path for
  a broken appearance, as planned in M07 item 18.

Contextual panels for other areas:

- Calendar, Contacts, News, Notes, and Tasks appear in Mail only as panels or
  feature-selector entries, and only while `FeatureRegistry` reports them
  available. A panel for an unavailable area says so instead of showing an
  empty list.

Decisions needed:

- Which recorded workflow justifies named workspaces and tabs.
- Whether to add a **New Window** action, since independent windows exist today
  only through session restore.

**Acceptance.**

- Account order and open-section restore and migration: covered offscreen by
  `folderaccordiontest` (`accountOrderingLocalAndPersistence`,
  `activeSectionMigrationAndFiltering`).
- Toolbar presentation across restart: covered offscreen by
  `sidebarpresentationtest` (`choicesSurviveARestart`).
- New offscreen tests, with a pure restore planner and isolated settings:
  each part alone and together, cancel, failed part with return, missing
  collections, newer schema version, scoped reset, migration from inherited
  keys, two windows applying different workspaces, a dirty composer kept open,
  and an existing draft's identity unchanged.
- New tests with an isolated Akonadi profile: restart with real collections and
  restore of the selected folder and message.
- Live Plasma session: crash recovery, session-managed restore of several
  windows, and offline IMAP collections.

## Specify workspace accessibility, theme, and restoration checks

Tracking: [#19](https://github.com/mikepadiernos/opus-mc/issues/19).

**What exists now.** Offscreen tests already check parts of accessibility,
theme, and persistence:

- **Accessible names:** `sidebarpresentationtest`
  (`buttonsKeepAccessibleNamesAndToolTipsWithoutLabels`), `folderaccordiontest`,
  `featureaccordiontest`, `settingspagelisttest`, `messageformattabbartest`,
  `searchfilterssettingswidgettest`, and `dayviewtest`.
- **Right-to-left and large fonts:** `folderaccordiontest`
  (`largeFontAndRightToLeft`) and `messageformattabbartest`.
- **Contrast:** `accountcolorstest` (`contrastFollowsTheWcagFormula`,
  `highContrastCanBeOverridden`).
- **Theme:** `plasmaaccenttest` for the Plasma scheme and accent ([#430]),
  `linevisibilitystyletest` for lines and borders ([#376]),
  `iconnormalizertest` ([#213]), and `accentfoldericontest` ([#75]).
- **Keyboard:** `columnnavigatortest`, `featureselectortest`,
  `navigationlettersdialogtest`, and `areavisibilitytest`
  (`areaActionsHaveDefaultShortcuts`).
- **Persistence:** `sidebarpresentationtest`, `featureregistrytest`
  (`choicesPersistAndDefaultsAreNotStored`), and `folderaccordiontest`.

Gaps found in the source: no test covers screen-reader output, reduced motion,
or high-contrast color schemes as a whole, and only the icon tests vary the
device pixel ratio. The [caveats](../CAVEATS.md) and [pending tasks](../TODO.md)
list every shell item above as unverified in a live Plasma session.

**Specification.**

Release gate:

- A shell change becomes a default only when its offscreen tests pass, the live
  checklist below is recorded for it, and its Classic choice is one step away.
  Until then it stays optional or off.

Keyboard:

- Every action is reachable without a pointer, with visible focus.
- F6 and Shift+F6 follow screen order, skip hidden regions, and mirror in
  right-to-left layouts. Escape returns to the list as specified.
- Focus returns to its previous place after a dialog, a composer, a feature
  switch, a refresh, or a layout change.
- Navigation keys never act inside text fields, editors, or embedded controls.
  Remapped keys refuse duplicates and show conflicts.

Accessibility:

- Every control has an accessible name and role. Expanded, collapsed, checked,
  selected, active, and unavailable states are exposed, with the reason for
  unavailability.
- Color is never the only cue: unread, account, thread, security, and problem
  states also use text or an icon.
- Status shown by animation, such as the Activities heartbeat, has a text
  equivalent. With reduced motion on, nothing needs animation to be understood.

Theme:

- The app follows the Plasma color scheme and accent by default and never
  changes the desktop's global appearance.
- Light, dark, and high-contrast schemes keep focus outlines, selection, and
  text readable. Custom colors meet 4.5:1 contrast, as the accordion design
  requires.
- Message content keeps its sender's styling; themes style only the chrome.

Scale and text:

- Layouts work at 100 percent, a fractional scale, and 200 percent, with large
  fonts, long translations, right-to-left text, and narrow or short windows.
  Essential controls never clip; the toolbar overflows instead.

Persistence and restoration:

- Each layout, theme, and keyboard choice is saved in the profile, survives a
  restart and an XMLGUI rebuild, and resets only its own area.
- After restart, crash, or reconnect, the account, folder, selection, and
  layout return as specified in the section for [#14] above.

Live checklist, recorded per release candidate:

- A disposable profile in the default desktop session mode of
  [`packaging/opus-mc`](../../packaging/opus-mc), with synthetic accounts.
- Breeze light, Breeze dark, and a high-contrast scheme.
- Orca reading the toolbar, accordions, feature selector, message list, and
  panels; an accessibility inspector confirming names and states.
- 100 percent, fractional, and 200 percent scaling.
- A right-to-left locale and a pseudo-locale with long labels.
- Reduced motion on.
- Restart and forced quit, checking restoration.

Results, including skipped environments, go into [Testing](../testing/README.md)
and the matching [pending task](../TODO.md).

**Acceptance.**

- Names, right-to-left, contrast, theme, keyboard, and persistence for the
  items listed above: covered offscreen by the tests named there.
- New offscreen tests: accessible state (expanded, selected, unavailable) for
  the feature selector, pinned views, and panels; F6 order with panels; focus
  return after dialogs; reduced-motion text equivalents; device pixel ratio 2
  for the main window.
- Live Plasma session: the whole checklist above. Screen-reader output,
  fractional scaling, and Breeze rendering cannot be shown offscreen.

## Inventory supported KDE desktop and service handoffs

Tracking: [#38](https://github.com/mikepadiernos/opus-mc/issues/38).

**What exists now.** This is the inventory, from source. Nothing here is
verified in a live Plasma session unless a test is named.

Session and identity:

- **Session mode:** the launcher [`packaging/opus-mc`](../../packaging/opus-mc)
  sets `OPUS_MC_SESSION_MODE` to `desktop` by default, on the normal session
  bus. `private` keeps the older isolated bus; existing profiles adopt the
  desktop mode with `--adopt-desktop-session`. The private-bus limit in the
  issue body now applies only to that opt-in mode. Full normal-session
  acceptance remains under [#45] and [#47].
- **Desktop entry:** [`install.sh`](../../install.sh) writes
  `io.github.mikepadiernos.opus-mc.desktop` with
  `MimeType=x-scheme-handler/mailto` and `Exec=… --desktop-launch %u`, and no
  desktop actions. The inherited `src/data/org.kde.kmail2.desktop` (with
  **New Message** and **Check Mail** actions) and `src/data/kmail_view.desktop`
  (`message/rfc822`, `application/mbox`) stay inside the private payload.
  [KDE integration](../integrations/kde.md#inherited-baseline) lists those
  actions as inherited; the installed entry does not offer them.
- **Application identity:** `aboutdata.cpp` sets the desktop file name and the
  crash-report product to Opus MC ([#243], `aboutdatatest`).
- **Activation:** each profile owns a D-Bus service
  `io.github.mikepadiernos.opus_mc.p…` that forwards command lines
  (`src/applicationactivation.cpp`, `applicationactivationtest`). It is
  internal. The inherited `/KMail` object is also registered
  (`src/kmkernel.cpp`).

Incoming handoffs:

- **`mailto:`:** `CommandLineInfo` reads `to`, `cc`, `bcc`, `subject`, `body`,
  `in-reply-to`, and `attach` or `attachment`
  ([`src/commandlineinfo.cpp`](../../src/commandlineinfo.cpp),
  `commandlineinfotest`).
- **Command line:** `--composer`, `--check`, `--startintray`, `--view`,
  `--attach`, `--identity`, and the address and body options in
  [`src/kmail_options.h`](../../src/kmail_options.h). There is no `mid:` or
  `--message-id` entry.
- **Default mail handler:** opt-in with `install.sh --default-mail`
  ([`packaging/default-mail.py`](../../packaging/default-mail.py),
  `tests/test_default_mail.py`, [#48]).

Outgoing handoffs:

- **Links:** reader links open through `KIO::OpenUrlJob`
  (`src/messageactions.cpp`); images, News, Notes, and meeting links open
  through `QDesktopServices::openUrl`.
- **Attachments:** `KMail::AttachmentColumn` opens a read-only temporary copy
  through `QDesktopServices`, refuses types that could run, and saves through
  `QFileDialog`, starting in Downloads (`attachmentcolumntest`). Nothing calls
  `org.freedesktop.FileManager1`, so there is no **Show in Folder**.
- **Other applications:** `src/kmlaunchexternalcomponent.cpp` finds Kleopatra,
  the import wizard, and the PIM data exporter with
  `KService::serviceByDesktopName` and shows an error when one is missing.
  KAddressBook starts by command name.
- **Contacts to Mail:** `KMail::ContactHandoffs` chooses the address and phone
  number handed to Mail ([#345], `contacthandoffstest`).

Desktop services:

- **Notifications:** `KNotification` events use the inherited `kmail`
  component and `src/data/kmail2.notifyrc`. The Akonadi new-mail notifier is
  disabled in
  [`packaging/runtime/agents.json`](../../packaging/runtime/agents.json), so
  there are no new-mail notifications.
- **Tray and badge:** `KMSystemTray` is a `KStatusNotifierItem` whose tooltip
  title and icon still say KMail. `UnityServiceManager` sets the unread badge
  with `QGuiApplication::setBadgeNumber` when **show unread in taskbar** is on.
- **Plasma Activities:** inherited filters, described in the section for
  [#39] below.
- **Global menu:** reachable in desktop mode; the installer tests activate a
  menu action under a headless KWin session ([caveats](../CAVEATS.md)).
- **Credentials:** profile-scoped QtKeychain and KMailTransport patches
  ([caveats](../CAVEATS.md#side-by-side-installation)).
- **Not present:** KRunner, KGlobalAccel, a Purpose **Share** menu for messages
  or files, `FileManager1`, Baloo, and portal-specific code. The composer has
  PimCommon's Purpose result bar for editor plugins only.

**Specification.**

Inventory record:

- Each handoff in [KDE integration](../integrations/kde.md) and
  [opus-fm](../integrations/opus-fm.md) gets one entry with: direction,
  standard interface, owner, discovery method, consent, fallback, failure text,
  and test. This section is the starting record; update it as each is verified.

Discovery:

- Find applications by desktop name or MIME default (`KService`,
  `KApplicationTrader`), and services by D-Bus name ownership. Never by process
  name or install path.
- Check at the moment of use, not only at startup, since applications and
  services come and go.
- Call standard interfaces, such as `FileManager1` or the email-handler MIME
  type, rather than a named companion, so other applications also work.
- A missing target is hidden when it is optional and nothing depends on it.
  When the user asked for it, the entry is disabled with a reason, as
  `FeatureRegistry` does for areas.

Consent and data:

- Incoming handoffs only open an unsent composer or a viewer. Attachments named
  by `mailto:` or `--attach` are listed in the composer before anything is sent.
  A `mailto:` link clicked inside a message ignores `attach`, as documented in
  [opus-fm](../integrations/opus-fm.md#what-works-through-the-desktop).
- Outgoing handoffs that carry files or message content run only after a user
  action that names the destination.
- The internal activation service is not a public interface. A public entry for
  opening a message from another application uses `mid:` or `--message-id`
  (M08 item 3).

Identity:

- Every service sees Opus MC: tray tooltip and icon, notification component and
  `notifyrc`, translation domain, and desktop actions. These follow the
  configuration-identity migration in [#47].
- The exported desktop entry offers **New Message** and **Check Mail** actions,
  and later one action per built feature, under the Opus MC identity.

Fallbacks:

- No file manager: keep the saved file and show its path.
- No notification service: keep status in the status bar and operations center.
- Private session mode: D-Bus handoffs are reported as unavailable in that mode,
  not as missing applications.
- A failed launch names the application and the reason, and leaves mail work
  unchanged.

**Acceptance.**

- `mailto:` parsing: covered offscreen by `commandlineinfotest`.
- Activation forwarding and profile separation: covered by
  `applicationactivationtest` and the installer tests in
  [`tests/install-test.sh`](../../tests/install-test.sh).
- Default-handler opt-in and restoration: covered by
  `tests/test_default_mail.py`.
- Crash-report identity: covered by `aboutdatatest`.
- Attachment open and save rules: covered offscreen by `attachmentcolumntest`.
- New offscreen tests: discovery with a fake service lookup (present, missing,
  failing), the disabled-with-reason entry, and that no handoff sends mail.
- Live Plasma session: `mailto:` from a browser and from opus-fm with several
  attachments, desktop actions in the task manager, notification identity in
  System Settings, tray and badge, KWallet, DrKonqi, Wayland global menu, and
  each external application installed, missing, and failing.

## Specify optional file-provider access and sharing boundaries

Tracking: [#41](https://github.com/mikepadiernos/opus-mc/issues/41).

**What exists now.**

- **Local files:** the inherited composer attaches local and KIO URLs, and
  accepts dropped file URLs ([opus-fm](../integrations/opus-fm.md)).
  `KMail::AttachmentColumn` saves through `QFileDialog` with an explicit
  destination and opens only a read-only temporary copy of files that cannot
  run (`attachmentcolumntest`: `neverOpensWhatCouldRun`).
  `temporaryattachmentcleanuptest` checks that only the app's own old copies
  are removed.
- **Nextcloud account:** **Add Account > Nextcloud Account…** signs in with
  Login Flow v2 and stores the app password in the system keychain ([#374],
  `nextcloudsignintest`, `nextcloudaccountdialogtest`). It feeds calendars,
  contacts, notes, and news. No code browses Nextcloud files, uploads, or
  creates share links.
- **Ownership:** the [Nextcloud plan](../integrations/nextcloud.md) gives file
  browsing and shares to opus-fm; Opus MC attaches, links, and saves only.

**Specification.**

Boundaries:

- File access and sharing are optional and off by default, with their own
  setting. No mail workflow depends on them.
- Opus MC attaches, inserts links, and saves. It never browses or manages a
  provider's files beyond choosing one, never mounts, and adds no sync engine
  or asset catalog.
- Providers are reached through KIO and the standard file dialog or portal, and
  through the Nextcloud account from [#374] for share links.
- M01 owns the composer's attachment list; M08 owns provider adapters.

Attach a file:

- Choosing a remote file copies it into the draft. The composer shows its
  source, size, and that it is a copy.
- Download progress, cancellation, and retry appear in the operations center.
  A failed download names the file and keeps the draft open.

Insert or create a link:

- Before a link is added, a review shows the server, account, path, who can
  open it, permission (view or edit), expiry, and whether a password is set.
  Credentials never go into a URL.
- Inserting an existing link changes nothing on the server.
- Creating a link, uploading a file, or changing permissions each needs an
  explicit confirmation naming the server and account. Sharing is never widened
  silently.
- When the draft is sent, links are checked again if the provider is
  reachable. An expired link, or one the recipients cannot open, gets a warning.
  A check that could not run says so; it never reads as success.

Save attachments:

- The user chooses the destination. Existing files are never overwritten
  without a choice. Each file's result is reported.
- An inaccessible destination offers the chooser again or a retry, never a
  silent save elsewhere.
- **Show in Folder** appears only after a successful save and uses
  `FileManager1`.

Failure and privacy:

- Offline or signed-out providers keep the draft unchanged and offer **Sign
  In** or retry. Uploads are never queued in the background.
- No message content is uploaded or shared, and no file location is reported
  to desktop history, without a separate choice.

Decision needed:

- Whether Opus MC creates new share links itself, as M08 item 13 plans, or only
  inserts links made in opus-fm, as the Nextcloud plan's ownership suggests.

**Acceptance.**

- Safe open and explicit save: covered offscreen by `attachmentcolumntest`.
- Temporary copy cleanup: covered by `temporaryattachmentcleanuptest`.
- Nextcloud sign-in and keychain storage: covered by `nextcloudsignintest`.
- New offscreen tests against a fake provider: no network request before
  confirmation, cancel and retry, expiry and permission warnings, failed
  checks reported as unchecked, overwrite prompts, and per-file results.
- Live: the disposable Nextcloud test server ([#43]), the Plasma file dialog
  and portal, and a KIO remote location in a Plasma session.

## Define Activity-linked workspace integration and companion file handoff contracts

Tracking: [#39](https://github.com/mikepadiernos/opus-mc/issues/39).

**What exists now.**

- **Specifications:** the contract is in
  [Workspace and Plasma Activities](../integrations/workspace-activities.md)
  and [Plasma Opus File Manager](../integrations/opus-fm.md). The issue's last
  comment moved it to Defined; the adapter, its gate, and two-app acceptance
  are not implemented.
- **No Opus MC adapter:** nothing maps Activities to workspaces. The
  Application menu's **Activities** entry reports background operations
  (`maintoolbaractionstest`: `activitiesReportsBackgroundWorkAsText`), not
  Plasma Activities.
- **Inherited per-Activity filters:** with `OPTION_USE_PLASMA_ACTIVITIES` on
  and Plasma Activities found, `KMAIL_HAVE_ACTIVITY_SUPPORT` builds
  `src/activities/`. It filters accounts in the folder tree, the folder order,
  the move and copy dialogs, and **Check Mail In**; transports in **Send
  Queued Messages Via**; identities in the Identities settings page, which
  offers **Show only identity on current activity**; and the unread count,
  which recounts when Activities change (`src/unityservicemanager.cpp`).
  Covered only by `activitiesmanagertest` (`shouldHaveDefaultValues`).
- **Handoffs today:** `mailto:` with `attach`, `--attach`, and dropped file
  URLs. No `FileManager1` call and no desktop action for a feature area.

Summary of the existing contract:

- The Activity UUID is the only shared key. Each app keeps its own workspaces
  and mappings, and never reads the other's configuration.
- The adapter is optional, off by default, and separately opted into. Startup
  keeps the current context; an Activity change offers **Apply** and
  **Dismiss** and never switches by itself.
- Restoration is selective and previewed, uses [#14], and never closes dirty
  editors, retargets drafts, sends, uploads, or reports mail to history.
- Missing Activities, targets, services, and companions keep mappings and
  leave mail usable.
- File handoffs are explicit attach, save, reveal, and open-folder actions.
  Automatic discovery of companion folders needs a separate public contract.

**Specification.** Additions to the existing contract:

Inherited per-Activity filters:

- The inherited filters already change what is shown when the Activity
  changes. They stay as they are and are named in the interface as account,
  identity, and transport visibility per Activity.
- The adapter never edits these filters. Applying a workspace treats an
  account hidden by a filter as unavailable, with that reason.
- An existing draft's identity is never changed because a filter hides it.
  Whether the composer's identity list follows the filter is not traced yet;
  check it before the adapter ships.

Shared theme and keymap profiles:

- A profile is a data file with a format identifier, an integer version, a
  kind (theme or keymap), and a name. It holds no executable content, no
  stylesheet, no file paths, and no account or collection references.
- A theme profile holds a color scheme name, an accent choice, and color
  overrides. A keymap profile holds action names and shortcuts, with names
  scoped per application so one app's actions never bind in the other.
- Import validates the file, shows what will change and what is ignored, and
  keeps the previous values for one-step undo. Export is a user action.
- A newer version is refused with a reason, never partly applied.
- The format is agreed with Plasma Opus before either app ships it (Impresario
  #486 and #487, roadmap M08 item 11).

Desktop entry points for the companion:

- The exported desktop entry offers one action per built feature area, so
  opus-fm can open Mail, Calendar, Contacts, News, Notes, or Tasks. The command
  behind each action is documented; its name is not chosen yet.
- opus-fm opens a linked message through `mid:` or `--message-id`, not through
  the internal activation service.

Naming and session:

- Plasma Activity settings live in the integration settings and say **Plasma
  Activity**, so they are not confused with the Application menu's
  **Activities** entry for operations.
- In private session mode, the adapter reports that Activities cannot be
  reached in that mode, rather than that none exist.

Decisions needed:

- Whether the inherited per-Activity filters stay, become part of workspace
  scope, or are hidden once the adapter exists.
- Whether to rename the Application menu's **Activities** entry, for example
  to **Operations**, as the status bar's button is already named.
- Which repository name to cite for the companion: the opus-fm page links
  `mikepadiernos/opus-fm`, while the Activities page cites
  `mikepadiernos/plasma-opus` at revision `7ffc3d3`.

**Acceptance.**

- Inherited Activity manager construction: covered offscreen by
  `activitiesmanagertest`; filter behavior has no test.
- New offscreen tests: a pure association planner with fake Activity events
  (rename, removal, rapid changes, service loss, dismissed offers), filtered
  accounts reported as unavailable, no draft identity change, profile import
  validation and undo, and a refused newer version.
- Live Plasma session, desktop mode: Work and Personal Activities with the
  inherited filters on and off, Opus MC alone, then with opus-fm installed,
  missing, and closed, following the [delivery steps] and suite acceptance in
  [#37].

[delivery steps]: ../integrations/workspace-activities.md#delivery-and-verification
[r26]: ../philosophy/inspirations.md#r26-optional-mail-tabs-with-safe-placement
[#12]: https://github.com/mikepadiernos/opus-mc/issues/12
[#14]: https://github.com/mikepadiernos/opus-mc/issues/14
[#39]: https://github.com/mikepadiernos/opus-mc/issues/39
[#24]: https://github.com/mikepadiernos/opus-mc/issues/24
[#37]: https://github.com/mikepadiernos/opus-mc/issues/37
[#43]: https://github.com/mikepadiernos/opus-mc/issues/43
[#45]: https://github.com/mikepadiernos/opus-mc/issues/45
[#47]: https://github.com/mikepadiernos/opus-mc/issues/47
[#48]: https://github.com/mikepadiernos/opus-mc/issues/48
[#56]: https://github.com/mikepadiernos/opus-mc/issues/56
[#57]: https://github.com/mikepadiernos/opus-mc/issues/57
[#59]: https://github.com/mikepadiernos/opus-mc/issues/59
[#69]: https://github.com/mikepadiernos/opus-mc/issues/69
[#75]: https://github.com/mikepadiernos/opus-mc/issues/75
[#81]: https://github.com/mikepadiernos/opus-mc/issues/81
[#85]: https://github.com/mikepadiernos/opus-mc/issues/85
[#111]: https://github.com/mikepadiernos/opus-mc/issues/111
[#117]: https://github.com/mikepadiernos/opus-mc/issues/117
[#121]: https://github.com/mikepadiernos/opus-mc/issues/121
[#127]: https://github.com/mikepadiernos/opus-mc/issues/127
[#213]: https://github.com/mikepadiernos/opus-mc/issues/213
[#214]: https://github.com/mikepadiernos/opus-mc/issues/214
[#215]: https://github.com/mikepadiernos/opus-mc/issues/215
[#237]: https://github.com/mikepadiernos/opus-mc/issues/237
[#243]: https://github.com/mikepadiernos/opus-mc/issues/243
[#345]: https://github.com/mikepadiernos/opus-mc/issues/345
[#367]: https://github.com/mikepadiernos/opus-mc/issues/367
[#371]: https://github.com/mikepadiernos/opus-mc/issues/371
[#374]: https://github.com/mikepadiernos/opus-mc/issues/374
[#376]: https://github.com/mikepadiernos/opus-mc/issues/376
[#430]: https://github.com/mikepadiernos/opus-mc/issues/430
[#530]: https://github.com/mikepadiernos/opus-mc/issues/530
[#532]: https://github.com/mikepadiernos/opus-mc/issues/532
[#540]: https://github.com/mikepadiernos/opus-mc/issues/540
[#546]: https://github.com/mikepadiernos/opus-mc/issues/546
[#556]: https://github.com/mikepadiernos/opus-mc/issues/556
[#560]: https://github.com/mikepadiernos/opus-mc/issues/560
[#562]: https://github.com/mikepadiernos/opus-mc/issues/562
[#564]: https://github.com/mikepadiernos/opus-mc/issues/564
[#581]: https://github.com/mikepadiernos/opus-mc/issues/581
