# Mail workspace design

This proposed design describes how the KMail-based client can become a clear,
efficient Plasma workspace for managing accounts and mail. It is intended for
both mouse and keyboard users, from focused reading to high-volume triage.

> [!IMPORTANT]
>
> These are design goals and acceptance criteria, not evidence that the
> corresponding behaviors have been implemented in this fork.

## Principles and current baseline

Use the shared project design system and KDE conventions: follow the system
theme, keep content primary, make customization reversible, and support
assistive technology and localization. The existing KMail and Akonadi code is
the starting point; review its current layouts and configuration before
replacing or duplicating them.

## Proposed design

### Global Accounts window

Provide a dedicated, app-owned **Accounts** window outside Settings, reachable
through a global action and feature setup entry points without switching the
active feature. Use one shared account list with explicit feature/service
bindings, capability and authorization state, and actionable recovery. Settings
owns preferences, not another account editor. Preserve drafts and navigation
while the window is open; do not activate disabled features or request new
scopes merely by inspecting an account. Follow the
[Global account contract](../development/feature-services.md#global-account-manager)
under M00; feature workflows consume it rather than duplicating credentials.

### Workspace and navigation

- Organize the window around account and folder navigation, a message list, a
  reader, and optional contextual panels. A header or footer may provide common
  actions and status without forcing every region to be visible.
- Offer compact, wide, and focused arrangements as appropriate. Users can resize
  or hide supported panes and restore their chosen layout and selection.
- Consider optional mail tabs and saved workspaces, with contextual panels for
  message details, related messages, contacts, and attachments. A daily overview
  and Notes or Tasks context are optional additions, not mail prerequisites.
- Keep the active account, folder, and selected message clear. A unified inbox
  identifies each message's originating account and routes actions accordingly.
- Make compose, search, and connection status discoverable; toolbars and menus
  reflect the current account, folder, selection, and available capability.

#### Primary-column mail accordions

The drop-in folder presentation orders existing **Unified Mailboxes** first,
**Snoozed** second, **Local Folders** third when visible, and account sections
afterward. The first three sections are pinned; only accounts can be reordered.
Only one section is open at a time: opening another closes the previous one. The
open section fills the remaining pane height, with earlier headers above it and
later headers at the bottom. Its folders scroll inside that space without
scrolling the other headers away. Closing the open section leaves all headers
collapsed. Disable **View > Accordion Folder List** to return to the classic
folder tree; the choice is saved. **View > Show Local Folder Section** hides
Local only in accordion mode.

The two presentations share the same collection tree, selection model, folder
delegate, filtering, and folder actions. No accounts, folders, subscriptions, or
mail are copied or migrated. Counts show `(unread + total)` on a second line,
`(0)` for a known empty section, or `(unknown)` while statistics are
unavailable. Account totals include their folder descendants and do not shrink
when the folder-name filter hides children.

Headers have no divider lines. Collection icons and disclosure chevrons align
with the title line, above the counts. Titles preserve literal ampersands in
folder and account names without displaying injected shortcut markers.

Folder icons in both presentations and in section headers follow the system
accent colour, including icon themes that bake in a fixed folder colour rather
than using Breeze's `ColorScheme-Accent`. Only the icon's dominant hue is
recoloured: outlines, greys, other hues such as emblems, and shading are kept.
Selected rows blend the accent with the highlighted-text colour as KDE icon
colouring does. Monochrome and non-folder icons, including account and resource
icons, are unchanged, as is the application icon described in
[Branding](../BRANDING.md). Accent changes apply on the next repaint. Tracked in
[#75](https://github.com/mikepadiernos/opus-mc/issues/75).

Example with Unified expanded; the blank area represents unused content height:

```text
Unified Mailboxes                    v
(0 + 27538)
  Inbox




Snoozed                              >
(0)

Local Folders                        >
(0)

work@example.org                     >
(0 + 27538)
```

Focus an accordion header and press **Enter** or **Space** to expand it and
reveal its folders; repeat to collapse it. Keep focus on the header, with
**Down** reaching its first visible child. Selecting or expanding a header does
not select a folder, replace the current message list, or open a message or
composer. Selecting a folder chooses the mail scope for the message column. Keep
these actions distinct from Enter in the message list or preview and preserve
the existing Left/Right column and feature-selection contract.

For a leaf collection such as Snoozed, expansion reveals a separate **Open**
button that selects its existing mailbox. A header's context menu also offers
**Open Folder** and **Folder Actions**, with the latter opening the native
folder menu. Drag an account header onto another account to place it before that
account, or use **Alt+Up/Down** and the **Move Account Up/Down** context
actions. Order and the active section are saved by collection ID within the
current profile. Older independent expansion settings migrate to one open
section. A temporarily filtered-out or hidden active section uses an available
section without discarding the saved choice. Selecting a folder through another
navigation action reveals its account. Switching presentation does not replace
the view or its selection model and restores the classic root, frame, and column
configuration.

This reversible presentation is implemented under
[#56](https://github.com/mikepadiernos/opus-mc/issues/56), with the exclusive,
height-filling layout tracked in
[#69](https://github.com/mikepadiernos/opus-mc/issues/69). It exposes existing
collections; disabled or unconfigured agents do not gain synthetic mailboxes.
The broader unified-role mapping and column-navigation behavior below remain
planned.

Unified contains the standard folder-role views shown above, followed by any
user-created filtered or global-rule folders. Aggregate the corresponding roles
across configured accounts rather than matching localized folder names; map Spam
and Junk into one unified category. Keep source accounts and actual folder
targets visible for messages and actions. Explain missing roles, offline
accounts, and partial results rather than presenting unavailable mail as an
empty, fully synchronized view.

Custom unified folders expose explicitly scoped filtered items or global-rule
results as views over source mail. Creating or opening a view must not
implicitly copy or move mail between accounts or execute destructive rules. Rule
execution remains separately inspectable and explicit. Do not populate
placeholder custom folders when none have been configured.

An account accordion contains that account's subscribed folders and their
hierarchy, not another copy of the unified views. Preserve provider folder names
and subscription state; expanding the account must not subscribe to additional
folders. Provide keyboard-accessible folder disclosure controls without stealing
Left/Right from column and feature navigation.

Use the shared accordion style: flat full-width headers, leading titles,
trailing chevrons, visible focus, and accessible expanded/collapsed state. Offer
pointer reordering and keyboard-accessible move-up/move-down actions for
accounts. Persist account order by stable account identifiers and preserve
expansion, selected folder, and scroll context across refresh and restart.
Reordering must not change sender identities, subscriptions, rules, or mail.

M01 owns the remaining unified role mapping, filtered/global-rule views, and
subscribed-folder scope under
[cross-account mail views](https://github.com/mikepadiernos/opus-mc/issues/24).
M07 owns accordions, reordering, focus, and restoration under
[the workspace shell](https://github.com/mikepadiernos/opus-mc/issues/12).

#### Keyboard feature selection

The primary column is the active feature's navigation pane, such as account and
folder navigation in Mail. Follow the shared feature-selection pattern: **Left**
from primary-column navigation opens the feature selector with the current
feature focused. **Up/Down** moves the choice among Mail, Calendar, Contacts,
News, Notes, Tasks, and other supported areas. **Enter** activates the chosen
available feature and focuses its primary column. **Escape** or **Right**
returns to the original primary-column focus without switching.

Moving the choice must not activate a feature or discard unsaved work. Preserve
each feature's navigation context, distinguish focused choice from the active
feature, and explain unavailable areas without allowing activation. Keep these
keys local to navigation; do not intercept text editing or existing shortcuts in
the message list and reader. Provide a visible, accessible selector control as
an alternative entry point.

This is a navigation contract, not implemented behavior: the current KMail shell
does not yet provide an in-app feature selector or Calendar/Notes workspaces.
Implement the selector and focus routing as a scoped workspace change rather
than adding placeholder views or implicitly launching external applications.
Track implementation under
[the workspace shell issue](https://github.com/mikepadiernos/opus-mc/issues/12).

#### Optional mail tabs (proposed)

- Let mail views open in tabs so the user can move between folders, searches,
  and messages without losing context. Tabs are off by default; with tabs off,
  the window keeps the single-view workspace and shows no tab bar.
- Each tab keeps its own account, folder, selection, and reading position. Tabs
  are labeled, closable, and reachable from the keyboard.
- Let the user place the tab bar in any layout region, horizontally or
  vertically, or hide it. Hiding the bar does not close any view, and the chosen
  placement is saved with the layout.
- Collapse the bar when only one view is open so that it takes no space.
- Tabs complement the list and reading panes rather than replacing them.
- Closing a tab or turning tabs off must not discard a draft, a queued send, or
  other unfinished work. Ask before closing a view that has unsaved edits.
- Show an offline account or a removed message inside its tab instead of closing
  the tab silently.

See [R26](inspirations.md#r26-optional-mail-tabs-with-safe-placement) for the
reasoning and boundary.

### Mail flow

#### Miller/Yazi-style mail columns

Plan a progressive column workflow inspired by Miller columns and Yazi:

```text
Unified / account folders > Messages > Thread / message preview
         Space                 Enter             Enter
      New composer          Open thread       Reply composer
```

Folder paths can add successive columns before Messages:

```text
Account > Folder > Subfolder > Deeper subfolder > Messages > Preview
```

Support nested subfolders to the depth exposed by the backend, without a fixed
one- or two-level navigation limit. Right descends into a child-folder column
when available and advances to messages at a leaf; Left returns one column
toward the parent. Up/Down chooses within the focused column. Preserve each
level's selection and scroll state, show the full account/folder path, and slide
the visible columns on narrow windows rather than flattening the hierarchy. Keep
a selected folder's own messages reachable by Tab even when it also contains
subfolders. See the
[nested-folder layout](../development/layout.md#nested-mail-folders).

The primary column uses the
[Unified and account accordions](#primary-column-mail-accordions), retaining
folder navigation and clear account scope. Choosing a folder populates its
messages; Enter on a section header only expands or collapses that section.
**Right/Left** follow the folder/column path described above; only Left from the
primary column enters the [feature selector](#keyboard-feature-selection), where
Up/Down chooses a feature. Enter on accordion headers remains disclosure, not
column advancement or message activation.

**Enter** on a message opens that message's thread in the preview and moves
focus there. Enter from preview navigation opens a reply composer for the
selected message. **Space** from unified mailbox/accounts navigation opens a
new-mail composer. These actions open composers only: sending remains a
separate, explicit action, with existing validation and warnings intact.

Reply uses the selected message's account and identity. New composition from an
account uses that account's configured identity; from the unified mailbox, show
the configured default identity clearly and allow changing it before sending. Do
not silently borrow an unrelated message's sender or retarget existing drafts
when navigation changes.

Scope these keys to navigation focus. Preserve normal Enter/Space behavior in
search fields, editors, links, buttons, and other embedded message controls.
Keep existing configurable shortcuts and pointer-accessible actions available.
Opening or dismissing a composer must preserve the originating navigation
context; verify empty/loading mailboxes, unavailable messages, and long threads.

This workflow is planned, not implemented. M01 owns thread, reply, composition,
and identity behavior; M07 owns column layout, focus, backtracking, and feature
selection. Track the slices under
[mail triage](https://github.com/mikepadiernos/opus-mc/issues/20) and
[workspace shell](https://github.com/mikepadiernos/opus-mc/issues/12).

#### Attachments and message contacts

With a message selected, **Right/l** from message navigation enters its
attachments list when present; selecting an attachment previews it in the pane
to the right. Keep the selected message as the attachment scope, preserve Left/h
backtracking, and do not open an empty list when there are no attachments. Reuse
supported safe previews without executing files or implicitly launching external
applications. See the
[attachment layout](../development/layout.md#message-attachments-and-preview).

**Space** from message-view navigation opens its contacts, including sender and
Cc addresses. **Enter** opens a composer for the focused contact; alternatively,
**Ctrl+Space** marks/unmarks contacts, and Enter opens one composer for all
marked recipients. Keep focus distinct from marked selection, show actual
addresses and header roles, and preserve the source account context. This is new
composition, not an automatic send or an address-book write; users review
recipients and explicitly send. Escape or Left/h returns without creating a
draft. See the
[contact-selection contract](../development/layout.md#message-contacts-and-recipient-selection).

These are planned context-specific bindings. Enter in a message preview remains
reply; Enter in the contact selector addresses new composition. Preserve normal
Space/Enter/Ctrl+Space behavior in editors and embedded controls and expose
shortcut conflicts rather than overriding user choices.

#### Composable threading and grouping

Plan message threading/grouping by any of these criteria, individually or in any
combination:

- **Email address:** group by explicitly selected sender, recipient, or
  participant addresses; keep the chosen address role visible.
- **Topic / subject:** group by topic or normalized subject while retaining
  original subjects and making the matching policy understandable.
- **Conversation:** retain actual reply relationships using verified message
  identifiers and reply references; equal subjects alone do not prove a shared
  conversation.
- **Date:** group by a chosen message-date field and interval, with the time
  zone and ascending/descending order clear.
- **Keywords:** group by explicitly configured keywords and matching fields.
- **Rule(s):** use one or more inspectable grouping rules, with explicit
  match-all/match-any behavior and precedence when matches overlap.
- **Alphanumeric:** group/order by a chosen text field using a documented,
  consistent comparison policy.

Allow users to combine and reorder criteria rather than selecting only one fixed
mode. For example, address > subject > conversation can organize each
correspondent's topics and reply trees; rule > keyword > date > alphanumeric can
organize matching messages into dated, ordered groups. Expose grouping levels,
sorting within levels, and rule match logic separately so the effective
combination is predictable. Provide deterministic tie-breaking and an explicit
unmatched/missing-value group rather than silently dropping messages.

These are views over existing messages, not new copies or rewritten threading
headers. Distinguish true conversation trees from subject/address/date/rule
groups, preserve original message and source-account identities, and keep the
reply target tied to the selected message rather than the group label.
Cross-account grouping applies only within the user's explicit view scope.
Opening or regrouping a view must not move mail or execute destructive rules.

Keep the current policy visible and keyboard-configurable, with reversible saved
view preferences. Preserve selection and expansion where targets still exist
when the policy changes or late messages arrive. Verify combined modes,
duplicate subjects across unrelated conversations, overlapping rules, missing
headers, date boundaries, and source-account routing before claiming support.

This is planned M01 behavior under
[mail views](https://github.com/mikepadiernos/opus-mc/issues/24), coordinated
with M07 for keyboard controls and saved view state. Audit inherited
message-list capabilities before implementing new grouping models.

#### Reading, triage, and recovery

- Provide dense but readable message rows, stable sorting and threading, quick
  filters, and bulk actions with clear progress and partial failures. Preserve
  navigation context on refresh and offer undo where an operation can safely
  support it.
- Support readable conversations, keyboard-accessible reader actions, clear
  attachment loading and errors, and account-aware reply and forward flows.
- Preserve drafts and attachment state through supported interruptions. Expose
  queued, failed, and sent states without encouraging duplicate retries.
- Make search scope and active filters visible. Saved searches and any optional
  local index must explain which accounts, folders, and downloaded mail they
  cover. Rules should be inspectable and testable before destructive actions.

#### Message rows and quick actions (proposed)

- Use a readable multi-line row that shows the sender, subject, date, unread
  state, flag, and attachment indicator. A short preview is optional. Density
  settings control how many lines a row uses, and an optional card layout may
  sit beside the compact row.
- Offer archive, move, flag, mark read, and delete from the list. Each action
  must be reachable without a pointer and must name the account and folder it
  affects.
- Rows never load remote images or message bodies to fill the list. Loading
  follows the same remote-content choice as the reader.
- In a combined view, each row names its source account and folder. Bulk actions
  use the recoverable pattern in
  [R15](inspirations.md#r15-inspectable-mail-operations-and-delivery-recovery).
- Keep selection, keyboard focus, and unread state visually distinct at every
  density.

See [R24](inspirations.md#r24-scannable-message-rows-and-quick-actions) for the
reasoning and boundary.

#### Spam and junk handling (proposed)

- Use the provider's spam filter as the first layer wherever the account offers
  one.
- Offer Mark as spam and Not spam actions that move messages to and from the
  account's Junk folder. Both actions are reversible.
- Label each sender or domain rule as local (applied by this client) or
  provider-side (applied by the server). A local rule does not protect the
  user's other devices.
- Never delete spam automatically. Keep it in Junk for review.
- Show unknown when no verdict is available, never safe. Spam handling must not
  bypass or weaken the malware, phishing, and other checks that the provider or
  client already makes.
- Send message content to an external service only with explicit consent.

See [R28](inspirations.md#r28-recoverable-spam-handling) for the reasoning and
boundary. Folder mapping for Spam and Junk is covered under
[primary-column mail accordions](#primary-column-mail-accordions).

#### Follow-up, snooze, and command palette (proposed)

- Let the user flag a message for follow-up or snooze it until a chosen time.
  Snoozed messages stay in the pinned Snoozed folder rather than a separate
  deferred-mail location.
- Follow-up reminders reuse the reminder rules in
  [R06](inspirations.md#r06-actionable-task-lists-and-reminders) and need no
  task or calendar account.
- A snoozed message that cannot return at its time stays in Snoozed, with the
  reason shown.
- Offer a command palette that lists actions by name with their shortcuts. It
  shows only the actions valid in the current context and complements the menus
  and shortcuts.

See [R27](inspirations.md#r27-command-discovery-follow-up-and-snooze) for the
reasoning and boundary.

### Calendar workspace

The proposed optional calendar combines a full workspace with a compact agenda
panel, adapting interaction ideas from
[Vivaldi Calendar](https://vivaldi.com/features/calendar/) to Plasma and the
existing KDE PIM stack rather than copying its interface.
[Merkuro Calendar](https://apps.kde.org/merkuro.calendar/) also informs
Plasma-native calendar, task, and attendee workflows;
[Merkuro Mail](https://apps.kde.org/merkuro.mail/) informs message threading,
queued sending, and invitation handling. These are references, not claims of
implemented behavior or instructions to copy source code.

- Provide day, week, multiweek, month, year, and agenda views, with clear date
  navigation and configurable event detail. The grid should accommodate
  overlapping or detailed events without hiding information.
- Offer inline event creation and editing alongside a keyboard-accessible
  dialog. Show the target calendar, time zone, recurrence, reminders, and save
  errors.
- Present tasks and upcoming events in the panel. Keep calendar accounts and
  local versus online storage visible; ask before sharing or sending
  invitations, and support mail invitation responses when available.
- Respect theme, keyboard focus, screen readers, scaling, and localization.
  Preserve unsaved edits and explain permission, offline, conflict, and sync
  failures. Calendar failures must not block mail.

### Notes

The optional Notes area draws on
[eM Client's documented notes workflows](https://www.emclient.com/features-notes)
and must first verify what the inherited KDE PIM stack provides.

- Support clear note capture and editing, with search and optional tags; expose
  formatting, images, and attachments only where the chosen backend supports
  them accessibly.
- Show whether a note is local or provider-backed and whether changes are
  synchronized. Make conflicts and storage failures visible and recoverable.
- Keep links to messages, contacts, and tasks explicit. Do not infer note
  support from Kontact's suite overview or make cloud synchronization mandatory.

### Tasks

The optional Tasks area draws on
[eM Client's task workflows](https://www.emclient.com/features-calendar) and
[KOrganizer's to-do and agenda behavior](https://kontact.kde.org/components/korganizer/),
subject to verification against the inherited KDE PIM stack.

- Provide quick task capture, clear completion and due-date state, and
  discoverable lists and reminders. Evaluate tags and an agenda view without
  assuming provider support or copying a reference product's interface.
- Keep the list view available and offer Kanban as an optional, user-selectable
  view with clear status columns; do not make a board the sole way to manage
  tasks.
- Allow an explicit handoff from a message to a task while retaining source
  context. Identify the owning to-do list and the status of any save or sync.
- Keep standalone task use available when the mail or calendar workspace is
  unavailable; coordinate agenda presentation with the Calendar area.

### Contacts and address books

The proposed optional contacts experience takes workflow inspiration from
[Merkuro Contact](https://apps.kde.org/merkuro.contact/) and Kontact's
[configurable PIM integration](https://kontact.kde.org/components/kontact/), and
builds on verified KDE PIM address-book services.

- Provide an accessible address-book selector, searchable contact list, and
  contact details and editor. Search should cover names, nicknames,
  organizations, email addresses, and phone numbers where available.
- Identify each contact's source and permissions. Make edits, deletion, moves
  between address books, and vCard import/export explicit, and surface conflicts
  or failed writes without silently changing another collection.
- Offer actions such as composing mail, copying an address or phone number, and
  viewing related messages or events when available and authorized.
- Preserve recipient completion and mail composition when an optional address
  book is unavailable. Verify keyboard, screen-reader, and privacy behavior
  before claiming support.

### Status, safety, and integration

- Show per-account synchronization and offline state near the affected work,
  with last-successful sync, understandable errors, and retry where appropriate.
  Account setup should explain authentication, certificate, and provider
  capability failures without discarding existing credentials.
- Keep credential handling, remote-content decisions, external link targets,
  attachment actions, and sharing permissions visible and user-controlled.
  Distinguish an unavailable or unperformed scan from a successful scan.
- Respect Plasma notification, file, session, and theme conventions. Optional
  services such as cloud file sharing or calendar, contact, note, and task
  handoffs should remain useful and understandable when unavailable. Consider
  grouped notifications, an activity view, Plasma Search, and desktop widgets
  after the core workflow is reliable.

#### Panels and unavailable data (proposed)

- When calendar, task, or contact data is unavailable, say so in the panel
  instead of showing an empty schedule or list.
- A daily overview built from mail alone can still show flagged and follow-up
  messages when calendar and task data is unavailable.
- Hiding an optional panel keeps focus and the current selection where they are.
  When the panel returns, it restores its last size.

### Appearance and interaction

- Make the application keyboard-first with scoped Vim-like h/j/k/l navigation
  alongside arrow keys, not instead of standard keyboard or pointer access.
  Follow the [keyboard contract](../development/layout.md#keyboard-workflow);
  preserve text entry, remappable bindings, visible focus, and existing saved
  shortcuts. This is planned navigation support, not a full Vim editor.
- Follow system colors, icons, fonts, high-contrast settings, and reduced motion
  by default; offer explicit, reversible overrides where supported.
- Preserve user-chosen toolbars, shortcuts, density, and layouts when defaults
  change. Avoid intercepting shortcuts in text editors.
- Make the main toolbar movable to the top, bottom, left, or right; the initial
  left-side layout is a default, not a fixed sidebar. Allow users to add/remove
  action buttons, reorder them, configure separators/spacers, and restore
  defaults. Preserve saved choices and provide keyboard-accessible customization
  through the
  [toolbar contract](../development/layout.md#movable-editable-toolbar).
- Support narrow windows, scaling, long translations, and right-to-left layouts.
  Every essential action needs keyboard access, visible focus, and an accessible
  name and state; color must not be the only status cue.

#### Theme layers and text (proposed)

- Apply appearance in layers: Plasma defaults, then a saved theme profile, then
  per-workspace overrides, then an optional custom stylesheet. A layer that a
  workspace does not set keeps the value from the layer below it.
- A theme styles the application chrome: navigation, the folder tree, message
  rows and headers, the composer, side panels, tabs, and the status line.
  Rendered HTML mail keeps the styling its sender chose. The reader's
  remote-content setting still decides what loads, and a theme never restyles
  that content or loads remote resources for it.
- Show unread, unseen, account, thread, and security state with text or an icon
  as well as color. Check the contrast of every custom color.
- Allow text size to be set per surface, such as the message list, folder tree,
  headers, plain-text bodies, and the status line.
- Keep the customization mode separate from normal use. Outside it, panels and
  toolbars stay fixed while ordinary actions remain available.
- Offer an optional which-key style hint for Vim-style multi-key sequences, off
  by default. The hint lists the next valid keys and does not replace the
  keyboard contract above.

### Plasma Opus suite

[Plasma Opus File Manager](https://github.com/mikepadiernos/plasma-opus) is a
suite sibling and design/integration reference, not a required dependency. Opus
MC owns its shell and enabled PIM workflows; KMail, Kontact, and KOrganizer are
not runtime hosts. Shared KDE libraries are still reusable. See the
[inspiration review](inspirations.md#plasma-opus-file-manager--suite-integration)
for sources and boundaries.

- **Customization:** Preserve user choices in panes, toolbars, shortcuts and
  named workspaces. Make changes reversible; do not silently replace KMail
  preferences.
- **Layout:** Adapt configurable regions and contextual panels to mail
  workflows. Do not copy the file manager's dual-pane layout.
- **Colors:** Follow Plasma by default; allow explicit, previewable overrides.
  Protect contrast and retain non-color status cues.
- **KDE integration:** Prefer supported KDE services, Plasma Activities and
  standard file/`mailto:` handoffs. Optional integrations must degrade clearly;
  keep app data separately owned.
- **Nextcloud:** Evaluate explicit file and share-link workflows. No hidden
  upload, mandatory account or second synchronization engine.
- **App suite:** Consider opt-in theme/keymap exchange and file-to-mail
  handoffs. Use documented contracts; never access a companion app's private
  config or store.

Any shared profiles should be validated, versioned data rather than executable
configuration. Import and export must be explicit, reversible, and safe when the
other application is absent. Calendar, contacts, notes, tasks, Nextcloud, and
companion-app integrations must not block core mail.

The
[workspace and Activities integration plan](../integrations/workspace-activities.md)
extends this into project-oriented workflows: a Plasma Activity links each app's
independently owned workspace, optional PIM scopes, and explicit file handoffs.
Show the desktop Activity and local workspace separately; offer Apply/Dismiss
with selective restoration rather than automatically changing context. Preserve
drafts, sender identity, and manual workspace selection. Activity changes must
not switch the desktop, send mail, share files, or expose mail in recent
history.

## Acceptance and open questions

- Unified, Snoozed, and optional Local remain pinned in that order; accounts
  reorder only below them and restore their order and expansion state. Enter on
  a selected header reveals or hides folders without changing the active mail
  scope.
- Unified includes Inbox, Drafts, Sent, Spam/Junk, Archived, and configured
  custom filter/global-rule views. Account sections show their subscribed folder
  trees; opening sections never changes subscriptions or runs rules.
- Keyboard users can move between regions, identify focus and context, and
  return to the correct place after a dialog or refresh.
- Layout and account context survive restart and reconnect without overwriting
  existing customization.
- Failed or partially completed actions explain what happened and how to
  recover; existing mail and pending work are not silently lost.
- Planned layouts and integrations are checked with automated tests and a real
  Plasma session, including accessibility, theme, scale, and localization cases.
- Before implementation, decide which existing KMail controls can be adapted,
  which optional panels or integrations are justified, and how existing settings
  migrate.

## Tracking

[Roadmap](../ROADMAP.md) | [Product scope](scope.md) |
[Inspirations](inspirations.md) | [Architecture](../development/architecture.md)
| [Testing](../testing/README.md) |
[Calendar interface planning](https://github.com/mikepadiernos/opus-mc/issues/7)
| [Workspace milestone](../ROADMAP.md#m07-workspace) |
[Notes milestone](../ROADMAP.md#m05-notes) |
[Tasks milestone](../ROADMAP.md#m06-tasks) |
[Integrations milestone](../ROADMAP.md#m08-integrations) |
[Refinements milestone](../ROADMAP.md#m09-refinements)
