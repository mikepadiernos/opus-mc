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

Sections marked **(proposed)** adapt the
[Plasma Impresario interface design](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/philosophy/designs.md)
to this project's columns, accordions, and keyboard contract. Where they overlap
with the
[Plasma Impresario candidates](inspirations.md#plasma-impresario-refinements),
the linked recommendation is the reasoning. Impresario's completion status does
not carry over: each item here is Planned until this fork implements and
verifies it, as defined in
[validation before claims](scope.md#validation-before-claims).

### Classic naming

Any presentation, layout, preset, or option that looks like KMail's inherited
interface is named **Classic** in the interface: in menus, settings choices,
presets, tooltips, and documentation for users. The KMail message list already
ships a theme called Classic, and this extends the same word to every other
choice.

- Use "Classic", never "KMail", in user-visible names. Opus MC is its own
  application; KMail is named only where documentation explains where something
  came from.
- Classic choices stay available, supported, and reversible. Where an Opus MC
  default differs from KMail, the Classic choice is one step away, and it
  receives the same fixes, accessibility, and localization as the default.
- Classic means the look, not frozen code: a Classic choice may run on new code
  as long as it looks and behaves like the inherited interface.
- An Opus MC presentation that is not KMail-like gets its own name, such as
  Accordions, Cards, or Flat; only KMail-like choices are called Classic.

Where the rule applies:

- **Folder list:** Accordions or **Classic** (the inherited folder tree). The
  implemented **View > Accordion Folder List** toggle becomes this choice, with
  its saved setting kept.
- **Main toolbar:** the Opus MC default buttons or the **Classic** button set
  (New Message, Print, Check Mail In, Reply, Forward, Move to Trash, Create
  To-do, and the others it held).
- **Quick search:** the Search and Status filters toolbars, or the **Classic**
  row with the field and status buttons together above the list.
- **Message list:** the Opus MC message list or the **Classic** message list,
  the inherited one, as in
  [message list](#message-list-opus-mc-and-classic-proposed).
- **Thread rows:** in the Opus MC message list, Latest message or **Classic**
  (the thread's first message leads), as in
  [thread presentation](#thread-presentation-proposed).
- **Message list theme:** the inherited **Classic** theme keeps its name.
- **Window layout:** a **Classic** arrangement preset that restores the
  inherited panes, as in [window regions](#window-regions-and-layouts-proposed).
- **Settings sidebar:** the Opus MC icon presentation or the **Classic** page
  list.
- **Everything at once:** a **Classic** preset that switches all of the above to
  Classic in one step and can be undone the same way.

### Opus MC and Classic versions

Where Opus MC offers its own version of a KMail view or function, it follows one
model ([#402](https://github.com/mikepadiernos/opus-mc/issues/402)), first used
for the [message list](#message-list-opus-mc-and-classic-proposed):

- **Opus MC by default:** the Opus MC version is the default. The original stays
  available as the **Classic** version, named under
  [Classic naming](#classic-naming), and receives the same fixes, accessibility,
  and localization.
- **One interface:** both versions implement one interface for what the rest of
  the app asks of them. Menus, shortcuts, toolbars, panels, and commands are
  written once against it and work with either version; no command is
  implemented twice.
- **The same data:** both versions read and write the same Akonadi data and
  shared settings. Switching never converts, copies, or loses anything. A
  setting only one version uses says so.
- **Switching:** one choice per area, in the View menu where it fits and in the
  Appearance settings, plus the Classic preset. Switching keeps the account,
  folder, selection, search, focus, and unsaved edits.
- **Delivery order:** first put the original behind the interface, as the
  Classic version, with no visible change. Then build the Opus MC version, then
  the switch.
- **Release gate:** the Opus MC version becomes the default in a release only
  when it offers every Classic command or names the ones it lacks, and handles
  large data, keyboard use, and assistive technology at least as well as the
  Classic version.
- **Tests:** one contract test suite runs against both versions.

A setting of one component, such as the Classic toolbar buttons or the Classic
page list, is a Classic choice and needs only the naming and switching rules. A
separate component, such as the Classic message list, is a Classic version and
follows the whole model. When a later plan replaces another inherited component,
such as the reader, the composer, or account setup, it follows this model.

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
collapsed. Disable **View > Accordion Folder List** to return to the **Classic**
folder tree; the choice is saved. **View > Folder Sections** hides Unified
Mailboxes, Snoozed, Local Folders, or any account section, only in accordion
mode.

The two presentations share the same collection tree, selection model, folder
delegate, filtering, and folder actions. No accounts, folders, subscriptions, or
mail are copied or migrated. Counts show `(unread + total)` on a second line,
`(0)` for a known empty section, or `(unknown)` while statistics are
unavailable. Account totals include their folder descendants and do not shrink
when the folder-name filter hides children. The proposed
[accordion appearance](#accordion-appearance-and-account-colors-proposed) moves
counts to the trailing edge and puts the last sync time on the second line.

Headers have no divider lines today; the proposed appearance makes dividers a
setting. Collection icons and disclosure chevrons align with the title line,
above the counts. Titles preserve literal ampersands in folder and account names
without displaying injected shortcut markers.

Folder icons in both presentations and in section headers follow the system
accent colour, including icon themes that bake in a fixed folder colour rather
than using Breeze's `ColorScheme-Accent`. Only the icon's dominant hue is
recoloured: outlines, greys, other hues such as emblems, and shading are kept.
Selected rows blend the accent with the highlighted-text colour as KDE icon
colouring does. Monochrome and non-folder icons, including account and resource
icons, are unchanged, as is the application icon described in
[Branding](../BRANDING.md). Accent changes apply on the next repaint. Tracked in
[#75](https://github.com/mikepadiernos/opus-mc/issues/75).

Folder icons under the accordion sections default to 16 px, and users can change
the size. Reuse the inherited folder view's **Icon Size** setting (16, 22, or 32
px, which defaults to 22 today) rather than adding a second one, and offer it
from the folder list's context menu and the View menu, because the column header
that holds it today is not shown in accordion mode. Apply the 16 px default once
per profile so a size the user already chose is kept. The size applies to folder
rows in both presentations; section headers keep their own layout.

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

For a leaf collection, expansion reveals a separate **Open** button that selects
its existing mailbox. Snoozed is no longer a leaf: it holds the three
[Snoozed folders](#snoozed-folders-proposed), and **Snoozed items** replaces its
**Open Snoozed** button. A header's context menu also offers **Open Folder** and
**Folder Actions**, with the latter opening the native folder menu. Drag an
account header onto another account to place it before that account, or use
**Alt+Up/Down** and the **Move Account Up/Down** context actions. Order and the
active section are saved by collection ID within the current profile. Older
independent expansion settings migrate to one open section. A temporarily
filtered-out or hidden active section uses an available section without
discarding the saved choice. Selecting a folder through another navigation
action reveals its account. Switching presentation does not replace the view or
its selection model and restores the classic root, frame, and column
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

Use the selected
[accordion style](#accordion-appearance-and-account-colors-proposed), Cards or
Flat, with leading titles, trailing chevrons, visible focus, and accessible
expanded/collapsed state. Offer pointer reordering and keyboard-accessible
move-up/move-down actions for accounts. Persist account order by stable account
identifiers and preserve expansion, selected folder, and scroll context across
refresh and restart. Reordering must not change sender identities,
subscriptions, rules, or mail.

M01 owns the remaining unified role mapping, filtered/global-rule views, and
subscribed-folder scope under
[cross-account mail views](https://github.com/mikepadiernos/opus-mc/issues/24).
M00 owns the shared accordion component, which other features reuse. M07 owns
the mail accordions' appearance, reordering, focus, and restoration under
[the workspace shell](https://github.com/mikepadiernos/opus-mc/issues/12).

#### Accordion appearance and account colors (proposed)

The accordions follow the Aqua Mail account list. Unified Mailboxes takes the
place of its Smart Folder and Snoozed the place of its Drafts entry:

```text
  [*] Unified Mailboxes               1110 / 1709  v   pinned tiles
  [z] Snoozed                                  148  v
( ) mike@padiernos.me                       20980  ^   account color,
    December 19 at 23:58                                open
    > Inbox                          20976 / 29934
    > Archive                                 6364
    > Sent                                     230
    > Deleted                                    1
( ) dev@padiernos.me                          609  v   account color
    December 19 at 23:58
( ) work@example.org                               v   error
    ! December 18 at 22:57
    (!) Persistent incoming server network errors
```

Pinned sections:

- Unified Mailboxes, Snoozed, and Local Folders are drawn as inset tiles with
  rounded corners on a raised background, set apart from the account list. Each
  shows its icon, title, and count on the trailing edge, and keeps its chevron
  because it still holds folders: Unified its role views, Snoozed its
  [three folders](#snoozed-folders-proposed).
- Counts read `unread / total` when anything is unread and the total alone
  otherwise, with the unread form in bold.

Account headers:

- Each header is a full-width row: a sync button at the leading edge, the
  account name, its last successful sync time on a second line, its unread count
  on the trailing edge, and a chevron that points down when closed and up when
  open.
- The sync button syncs only that account. While it syncs, the button becomes a
  progress indicator.
- When the account has a problem, the second line shows the time of the last
  successful sync after a warning mark, and a banner row below the header gives
  the reason, such as "Persistent incoming server network errors". The banner
  opens the matching entry in the operations center. The warning uses text and
  an icon as well as color.

Folder rows:

- An open account lists its folders with role icons (Inbox, Archive, Spam, Sent,
  Deleted, and plain folders), the folder name, and the count on the trailing
  edge in the same `unread / total` form.
- Optional folder colors show as a small mark at the leading edge of the folder
  row and of message rows from that folder, never as the only identifier.

Account colors:

- Users can give each account a color from the header's context menu or the
  Accounts window: a palette of named colors, a custom color, or **None**, which
  follows the theme and is the default.
- A colored account fills its header with the color. Text and icons switch
  between dark and light so they keep at least a 4.5:1 contrast ratio, and a
  color that cannot reach it is adjusted with a notice. In high-contrast
  schemes, the fill becomes a stripe at the leading edge.
- The same color tints the account label on message rows in unified views and
  other account markers described under
  [theme layers](#theme-layers-and-text-proposed). The account name always stays
  visible.
- Colors are saved by account identifier in the profile and kept when accounts
  are reordered or renamed.

Settings, under the folder list's appearance settings and its context menu:

- **Accordion style:** Cards or Flat. Cards, the default, is the presentation
  above. Flat follows the shared design system's accordion: flat full-width
  headers without fills or tiles, and a chevron that points right when closed
  and down when open. The settings below apply to both styles; account colors
  show as a stripe in Flat.

- **Dividers between sections:** on or off. On by default, matching the
  reference.
- **Lines between folders:** on or off. Off by default, matching the reference.
- **Account colors:** fill, stripe, or off. Fill by default; off hides every
  account color without forgetting it.
- **Folder colors:** on or off. Off by default.
- **Show last sync time:** on or off. On by default; off keeps the header to one
  line.

The accordion header is app-owned (`FolderAccordionButton`), so the tiles,
headers, banner, and settings are changes in this project. Folder rows use the
inherited folder delegate; lines and color marks go into the accordion's own row
painting rather than a separate delegate. The last sync time needs a recorded
time of each account's last successful sync, taken from the agent's status;
verify what the resource reports before showing it.

The shared design system's accordion component
(`project-rules/design/components.md`) asks for flat headers with right and down
chevrons. The Cards style departs from it on request, which is why Flat stays
available. If Cards should become the suite default, change the shared design
system rather than this project.

#### Accordions across features (proposed)

The accordion presentation is a shared component, not a Mail-only one. Any
feature whose navigation groups items under sources, categories, or dates uses
it, tailored to what it shows. Mail is the first user.

Every feature that uses it gets the same parts:

- **Pinned views** at the top, drawn as tiles in the Cards style: smart views
  that combine sources, like Unified Mailboxes.
- **Sections** below them: one per account or source, category, or date range,
  each with an optional color, a status line, a count, and a problem banner.
- **Rows** in an open section: the collections or groups it holds, each with an
  icon, a name, a count, and an optional color mark.
- **The same settings:** style, dividers, lines, colors, and status line, set
  once for every feature with an override per feature.
- **The same keyboard and focus rules** as the mail accordions, and the same M00
  column navigation.

Each feature tailors which pinned views it offers, what a section groups, what
the count means, and where a row's color comes from:

- **Mail:** pinned Unified Mailboxes and Snoozed; sections are accounts with
  their folders; counts are unread out of total.
- **Calendar:** pinned Today, Upcoming, and Invitations; sections are sources
  (local, Nextcloud, Google, and others) listing their calendars; counts are
  today's events, and Invitations counts responses still owed. Each calendar row
  uses the calendar's own color and a checkbox that shows or hides it in the
  views.
- **Tasks:** pinned Today, Overdue, and Scheduled; sections are sources listing
  their task lists, with each list's color; counts are open out of total. A
  section can group by category or tag instead of list, so task categories are
  sections too.
- **Notes:** pinned All Notes, Favorites, and Recent; sections are note stores
  listing their categories, nested as deeply as the store allows; counts are
  notes. Nextcloud Notes categories are folders.
- **Contacts:** pinned All Contacts and Favorites; sections are sources listing
  their address books and contact groups; counts are contacts.
- **News:** pinned All Unread and Starred; sections are sources (Local Feeds or
  a Nextcloud News account) listing their folders and feeds; counts are unread
  out of total. A feed that keeps failing shows the problem banner.

Date accordions apply the same pattern to lists ordered by time, such as the
calendar agenda and task lists by due date:

```text
Overdue                     3  v
  Pay invoice          Dec 17
  Call plumber         Dec 18
Today                       4  v
  Standup              09:30
  ...
Tomorrow                    2  >
This week                   6  >
Later                      14  >
No date                     5  >
Completed                  31  >
```

- Sections are date ranges: Overdue, Today, Tomorrow, This week, Later, and No
  date, plus Completed for tasks. Overdue and Today start open; Completed starts
  closed.
- Several date sections can be open at once, because the list scrolls as a whole
  rather than filling a fixed height, as the shared design system allows.
- Each header shows its count and, in the agenda, the day's first start time.
  Empty ranges are hidden unless the user chooses to show them.
- Ranges follow the system time zone and roll over at midnight, like the daily
  overview. Overdue items use text as well as color.

Account colors carry across features: an account colored in Mail shows the same
color in Calendar, Tasks, Notes, Contacts, and News. Calendar and task list
colors come from the stored collection color, so they match other KDE
applications. A feature adopts the component when its own workspace ships;
nothing adds placeholder sections for features that are not available.

#### Accounts and unified views (proposed)

- An account header that needs attention shows a warning icon. Its tooltip and
  accessible name give the reason and the unread count, such as "Work, 3 unread,
  sign-in required". Background accounts keep their counts current.
- Next and previous account commands switch sections without reconnecting.
- Let the user leave accounts out of unified views; at least one account stays
  included. The unified scope and its accounts are restored at startup.
- In a unified view, actions on a selection that spans accounts are split per
  account. Moving or copying such a selection to a folder is refused with a
  reason, because a folder belongs to one account.
- Commands that only apply to a single folder, such as per-folder views, are
  disabled in unified views with a tooltip that says why.
- The status line names accounts that are offline or unavailable, and their
  cached messages stay listed.

#### Local sources (proposed)

Every feature has a default local source that needs no account and stays on this
computer, as Mail has **Local Folders** and News has **Local Feeds**:

| Feature  | Local source       | Stored as                          |
| -------- | ------------------ | ---------------------------------- |
| Mail     | Local Folders      | Maildir, as inherited              |
| Calendar | Local Calendar     | An iCalendar file in the profile   |
| Tasks    | Local Calendar     | The same file as Calendar          |
| Contacts | Local Address Book | A vCard folder in the profile      |
| Notes    | Local Notes        | Markdown files, Notes in Documents |
| News     | Local Feeds        | Opus MC's feed resource            |

- Calendar and Tasks share **Local Calendar**: KDE's single-file iCalendar
  resource cannot keep tasks without events, so separate files would each show
  in both features' lists.
- A local source is created the first time its feature opens, never for a
  feature that is turned off. If the profile already has a local resource of
  that kind, it is adopted and renamed rather than duplicated.
- It is listed first among the feature's sources and is used when no other
  source is chosen, so new items always have somewhere to go.
- Like Local Folders and Local Feeds, it cannot be removed in the Accounts
  window. It can be renamed, given a color, or hidden from the feature's
  navigation.
- Local Notes is the notes resource's default folder. Pointing the vault at
  opus-fm's vault or another folder keeps the name.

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

The selector is implemented
([#530](https://github.com/mikepadiernos/opus-mc/issues/530)): **Go To** opens
from the first column of every feature with columns, lists the features shown
on the toolbar, dims unavailable ones with their reason, and switches through
the same actions as the toolbar buttons, without placeholder views or external
applications.
Track implementation under
[the workspace shell issue](https://github.com/mikepadiernos/opus-mc/issues/12).

#### Window regions and layouts (proposed)

Arrange the window in five regions, followed by the status bar. The main toolbar
stays outside them, as described in the
[toolbar contract](../development/layout.md#main-toolbar-and-columns).

```text
Header (optional): account, folder, and status
+----------------+------------------------------+----------------+
| Primary column | Main column                  | Right column   |
| Accordions or  | Mail columns: messages,      | Contextual     |
| panels         | preview, attachments         | panels         |
+----------------+------------------------------+----------------+
Footer (optional): panels and condensed summaries
Status bar
```

- The header is off by default. It shows the active account, the folder, and any
  account problem. Search, compose, and an account switcher can join it later.
- A side column or the footer appears only while it holds navigation or a shown
  panel. When it returns, it gets its previous size back.
- Offer compact (messages above the preview), wide (side by side), and one at a
  time arrangements of the main column, plus a focus preset that hides the side
  regions, and a **Classic** preset that restores the inherited KMail panes and
  splitter positions under the [Classic naming](#classic-naming) rule. One at a
  time is the narrowest form of the sliding
  [mail columns](#milleryazi-style-mail-columns).
- Save region sizes, the main-column split, and panel placement for each
  arrangement. A size the user sets by dragging is kept for that panel, also
  after it is hidden or moved.
- A new panel starts with room for its title and a few rows. Panels that share a
  column with navigation or the preview take at most two thirds of it, and
  panels side by side in the footer share its width.
- On first use, carry over the inherited KMail splitter sizes so no resize is
  needed after upgrading.
- Changing the arrangement keeps the account, folder, selected message, and
  focus.

#### Contextual panels (proposed)

Panels follow the message in the preview. Only Attachments is shown by default,
so the default window matches the **Classic** layout:

- **Attachments** (below the preview): the files a reader would call files, with
  type, name, and size. Inline images that HTML references, signatures, and the
  encrypted envelope are left out. An attached message is listed once, not
  expanded.
- **Message details** (right column): subject, addresses, date, size, folder,
  account, message state, and the security result. Empty rows are hidden.
- **Contacts** (right column): each From, Reply-To, To, and Cc address once,
  with all its roles. Reply-To appears only when it differs from From. Actions
  are write mail, copy address, and open in Contacts when that feature is
  enabled.
- **Related messages** (right column): the same conversation and other mail from
  the sender, newest first, with a cap per group.
- **Search results** (right column): quick-search results, so the message list
  keeps showing the chosen folder.
- **Daily overview** (right column): today's events, due tasks, and flagged or
  follow-up mail; see
  [Panels and unavailable data](#panels-and-unavailable-data-proposed).

Panel rules:

- From the View menu, each panel can be shown, set to hide when empty, and
  placed below the preview, in either side column, or in the footer. Panels in
  one region keep a fixed order.
- Panels update when the message's headers, flags, structure, or security
  results arrive later. Unless set to hide when empty, they say when no message
  is selected, when one is loading, and when there is nothing to show.
- Related messages and Contacts use data already loaded. Opening a panel never
  downloads headers or bodies; widening a lookup follows
  [R16](inspirations.md#r16-explainable-search-and-reusable-message-context).
- Message details reports the reader's own signature and decryption results and
  never starts either. Each state has its own text, icon, and accessible name:
  verifying; valid and trusted; valid but untrusted or not the sender; unknown
  key; invalid; could not verify; signed but not verified; decrypting;
  decrypted; decryption failed; and encrypted but not decrypted. A message that
  is both signed and encrypted shows a line for each. Inline PGP that the reader
  does not process is labelled, never shown as verified.
- In the footer, the daily overview shrinks to one line with the next event and
  the number of due items. Its day follows the system time zone and rolls over
  at midnight. Items are reached in time order, and each accessible name
  combines time, title, and source. Editing opens the Calendar or Tasks
  workspace when enabled; the panel never edits that data itself.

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

Space in the folders, Enter on a message, and Enter in the preview are
implemented ([#532](https://github.com/mikepadiernos/opus-mc/issues/532)); a
link or button in the message keeps its Enter, and double-click still opens a
message's window. Nested folder columns came with
[#546](https://github.com/mikepadiernos/opus-mc/issues/546) behind **View >
Folder Columns**. M00 owns the shared column
navigation: column layout, focus, backtracking, and nested columns. M01 owns
thread, reply, composition, and identity behavior; M07 owns the feature-selector
control. Track the slices under the
[Global milestone](https://github.com/mikepadiernos/opus-mc/issues/58),
[mail triage](https://github.com/mikepadiernos/opus-mc/issues/20), and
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

#### Conversations (proposed)

Threads, related messages, and conversation stepping share one definition of a
conversation:

- Messages that share a Message-ID, whether as their own ID, in In-Reply-To, or
  in References, belong together. A message whose References name two
  conversations joins them.
- A subject match is used only for a message with neither In-Reply-To nor
  References whose subject starts with a reply or forward prefix. It joins the
  closest earlier message with the same normalized subject, or else the closest
  later one, at most 30 days apart. Two messages without prefixes never join.
- Mark a message joined by subject so it is not mistaken for a verified reply.
- The normalized subject ignores case, spacing, leading list tags such as
  `[team]`, and repeated or counted reply and forward prefixes in common
  languages (for example Re, Fwd, AW, WG, SV, TR, RV, and 回复), including
  full-width colons.
- Conversations merge again as more headers load, without moving the current
  message or selection.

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

#### Message list: Opus MC and Classic (proposed)

Mail has two message lists, and one is shown at a time
([#401](https://github.com/mikepadiernos/opus-mc/issues/401)). They are the
first area to follow the
[Opus MC and Classic versions](#opus-mc-and-classic-versions) model:

- **Opus MC message list**, the default: Opus MC's own view over messagelib's
  public `MessageList::MessageModel`, a threaded model over Akonadi first
  shipped in KDE Gear 26.12. It draws the
  [message rows](#message-rows-and-quick-actions-proposed) and
  [thread presentation](#thread-presentation-proposed) below, with densities, an
  optional card layout, and quick actions.
- **Classic message list:** the inherited messagelib list, with its themes,
  aggregations, and tabs, unchanged.

How the two fit together:

- **One interface:** the main window asks either list the same things: the
  current folder and message, the selection, next and previous, threads, search,
  and filters. Menus, shortcuts, toolbars, the Search and Status filters
  toolbars, filter tabs, and the preview work with either list.
- **Switching:** **View > Message List** and the Appearance settings switch
  between them. Switching keeps the folder, the selected message, the search,
  and the focus. The Classic preset switches to the Classic list.
- **Settings:** row spacing, lines, and icon sizes apply to both lists.
  messagelib's themes and aggregations apply to the Classic list only. The
  Classic list keeps its inherited tabs; the Opus MC list's tabs follow the
  [optional mail tabs](#optional-mail-tabs-proposed).
- **Release gate:** the Opus MC list becomes the default in a release only after
  it handles large folders and assistive technology at least as well as the
  Classic list.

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
- **Selected rows in the accent** (implemented,
  [#434](https://github.com/mikepadiernos/opus-mc/issues/434)): a selected row
  is one solid block of the accent, not the widget style's rounded selection
  over the alternate-row stripe, and its text is black or white by contrast.
  The pure accent is used, not Plasma's selection color, which blends it with
  the view background. In the inherited list an application style wrapper
  fills the row, since QTreeView paints the thread indentation outside the
  delegate; the Opus MC list draws it itself. **Classic** keeps the style's
  selection.

See [R24](inspirations.md#r24-scannable-message-rows-and-quick-actions) for the
reasoning and boundary.

#### Thread presentation (proposed)

Threads follow the Aqua Mail reference used for R24: a collapsed thread takes
one row showing its latest message, and an open thread shows a header with its
messages beneath it.

```text
[ ] Make docking panels easier: "Position Panel"      03:57   open thread
    2 messages                                                 (header)
  | Re: Make docking panels easier            mike: Inbox  9.4 kB
  | Arkarit                                               03:57
  | Re: Make docking panels easier            mike: Inbox  7.6 kB
  | Arkarit                                               03:57
2   MISSING CHILD ALERT reported in your area  mike: Inbox  143 kB   collapsed
    Alerts in Lynbrook                                    22:45   thread
```

- **Collapsed thread:** one row shows the thread's latest message: its sender,
  subject, preview, time, account and folder, and size. A small badge at the
  leading edge shows how many messages the thread has. The thread sorts by its
  latest message, so a new reply moves it to the right place in the list and its
  date group.
- **Open thread:** a header row shows the thread's subject, "N messages", and
  the latest time, on a highlighted background with a checkbox that selects the
  whole thread. Each message follows as its own indented row, keeping its own
  account, folder, size, and state, with a vertical bar along the leading edge
  that marks which rows belong to the thread. Messages follow the list's sort
  order.
- **Opening and closing:** clicking the badge or the header, or the inherited
  Expand and Collapse Thread keys (`.` and `,`), opens and closes a thread.
  Enter on the header opens or closes it; Enter on a message keeps its column
  meaning and opens the thread in the preview. Opening a thread never marks its
  messages read.
- **State:** the collapsed row shows the thread as unread, flagged, or with
  attachments when any of its messages is. The badge can show the unread count
  beside the total, such as "2/5".
- **Accessibility:** the badge, highlight, and bar always have text equivalents.
  A collapsed row's accessible name includes "thread, 5 messages, 2 unread", and
  the header's includes "expanded". Colors follow the theme's accent and
  selection colors and are never the only cue.
- **Classic:** a **Thread rows** setting offers Latest message, the default
  described here, or **Classic**, where the thread's first message leads the
  collapsed row as in the inherited message list.
- **Selection:** the header's checkbox selects every message in the thread, as
  **Select Thread** does. The header is not a message: actions on it apply to
  the selected messages, and next and previous message commands skip it.

Other row details in the reference are optional parts of the R24 row: the
account and folder label tinted with the account color, the message size, and a
sender avatar with initials. Avatars use only local address-book photos unless
the user turns on a remote image service.

Until the Opus MC message list exists, sender pictures are drawn for the
inherited list in a strip at its left, one level with each message row
([#425](https://github.com/mikepadiernos/opus-mc/issues/425)). messagelib's
hit test lays out a row's items from both edges of its column, so the row's
content cannot move right to make room inside it. The Opus MC list draws the
picture inside the row and keeps the same initials, colors, and shapes.

The inherited message list already sorts threads by their latest message
(`Aggregation::MostRecentMessage`) and can show the folder, size, and most
recent date in a row. It still shows the thread's first message as the collapsed
row and has no thread message count. Showing the latest message, the count
badge, the header row, and the bar is the Opus MC message list's job:
messagelib's `MessageModel` reports each thread's root and messages, and the
Opus MC list draws the rows. The Classic list keeps the inherited rows.

#### Folder roles and navigation (proposed)

- Recognize Inbox, Drafts, Sent, Archive, Junk, and Trash, plus All Mail and
  Flagged where the server announces them. Take roles from the server and the
  account's configured folders, not from folder names alone, and explain a
  missing role. List role folders first in that order with theme icons; other
  folders keep the provider's order.
- **Go to Folder** opens a searchable picker over the loaded folders; reuse the
  inherited KMail Jump to Folder command. Role entries open the active account's
  folder and are disabled when it has none. **Next Unread Folder** wraps around.
  Each one moves focus to the message list.
- Renaming a folder keeps its subscription and reopens it if it was open. It is
  unavailable offline and for Inbox, and names containing the hierarchy
  separator are refused.
- **Empty Trash** and **Empty Junk** are in the folder menu and in the context
  menu of those folders, and ask for confirmation first.

#### Filters, views, and selection (proposed)

- Beside the search field, offer **Unread**, **Flagged**, and **With
  attachments** toggles, **Clear filters** while any is on, and a **Sort**
  button that shows the sort column and direction. Filters combine with each
  other and with search, and are saved per account.
- A thread is shown when any of its messages matches, and then shown whole. Rows
  must not vanish while scrolling: a message whose flags are unknown is hidden
  by Unread and Flagged until they load, and a message whose structure is
  unknown stays visible under With attachments.
- The current message stays listed until another becomes current, even after it
  stops matching. Changing filters or grouping keeps it current and visible.
- Each folder remembers its own sort, threading, and grouping, with an account
  default behind it. **Use This View for All Folders** (after confirmation) and
  **Reset View for This Folder** manage the two. Views follow renamed folders
  and are dropped with deleted ones. The inherited message list's aggregation
  and theme settings may already cover part of this; audit them first.
- Each folder also remembers its position: the current message, the selection,
  and the top row. Returning to the folder restores them. If the message is gone
  or the folder was rebuilt, show the newest messages and select nothing.
- New mail and changes from other clients keep the selection and the current
  message's place on screen. A list scrolled to its top stays at its top.
- Group headers show their message and unread counts, such as "Today (5, 2
  unread)". They cannot be selected, and actions, Select All, and drag and drop
  skip them. Messages still loading wait in their own group.
- **Relevance** sorting is offered only while a search or Show Related filter is
  active, and is never saved as a folder view.
- The status line under the list starts with the scope, such as "Work › Inbox",
  and adds the folder's counts, "showing 7 of 120" while filtered, and "3
  selected" for multiple selections.
- **Select All** applies only while the list has focus, so text selection still
  works in the preview and search field. Add **Select Thread**, **Invert
  Selection**, and **Deselect**.
- When the current message is moved, archived, or deleted, the next remaining
  message becomes current and the only selected one, or the previous one at the
  end of the list. Focus stays in the list.

#### Quick search and filter tabs (proposed)

The message list's quick-search row comes from KDE's `messagelib`
(`MessageList::Core::QuickSearchLine`). Its search field holds its own buttons:
the saved-filters menu before the text, and after it the clear button, **Show or
Hide search command line**, and **Lock search**. The command-line button shows
or hides a row under the field that builds search commands, such as a sender or
subject term. Status toggles for Unread, Replied, Forwarded, Important, Action
Item, Watched, Ignored, Has Attachment, Has Invitation, Spam, and Ham follow the
field. The toggles are plain buttons rather than toolbar actions, so they cannot
be moved, removed, or reordered.

**Current state:** the Search toolbar is shown above the message list and holds
the current tab's search row, moved there from messagelib's tab; the Status
filters toolbar can be turned on above or below the list
([#237](https://github.com/mikepadiernos/opus-mc/issues/237)). The status
toggles, Lock search, and the saved filters are actions in **View > Search and
Filters** that drive messagelib's own, now hidden, buttons, so searching and
filtering are unchanged. Each toolbar's editor adds any registered action,
including the search field, separators, and spacers, and removes and reorders
them. Filter tabs (All, Unread, Flagged, and With Attachments) can be turned
on below or above the list and replace the Status filters toolbar while on;
**Save as Tab** keeps the current search and filters as another tab, and tabs
can be renamed, given a color, closed, and reordered. Each folder remembers
its tab, and **Next Filter Tab** and **Previous Filter Tab** step through them
([#452](https://github.com/mikepadiernos/opus-mc/issues/452)). **Classic
Search Row** puts the inherited row back. **Show Search Toolbar** is the only
control for the search field, in the View menu and in Settings, in either
placement; messagelib's **Show Quick Search Bar** is removed and its last state
and Ctrl+H carried over. Every search and filter setting is in **Settings >
Appearance > Message List > Search and Filters**, its primary place, and in one
menu besides: showing and hiding in View, and position, icon size, labels, and
items in the bar's context menu (#408). Toolbars in other columns and tab
counts are not built yet.

The row splits into two toolbars. Each is an ordinary
[column toolbar](#toolbars-and-customization-proposed), edited and moved like
any other:

- **Search toolbar:** the search field, its clear button, and the **Show or Hide
  search command line** button, which shows or hides the search-command row
  under the field. It is shown by default, above the message list.
- **Status filters toolbar:** Unread, Replied, Forwarded, Important, Action
  Item, Watched, Ignored, Has Attachment, Has Invitation, Spam, and Ham, in that
  order. It is off by default. A View setting turns it on, and it then sits
  above the message list until moved.

Search toolbar:

- The search field is a single item. Moved to another toolbar or column, it
  still searches the current message list, including the current mail tab when
  tabs are on. It keeps its own typing, Escape, completion, and clear behavior,
  and Find still focuses it.
- Lock search and the saved-filters menu are in neither default toolbar. They
  stay in the menus and can be added to any toolbar from the toolbar editor.
- **Restore Default** puts the toolbar back above the message list with its
  three items, without clearing the current search.

Status filters toolbar:

- The setting is not offered while [filter tabs](#filter-tabs) are on, because
  the tabs replace the toolbar. Turning filter tabs on hides the toolbar;
  turning them off restores the toolbar as it was. Switching between them keeps
  the active filter.
- Make Lock search, the saved-filters menu, and each status toggle a registered,
  checkable action. While the toolbar is off, they stay available from the
  menus, shortcuts, and the command bar, with the same checked state.
- The toolbar editor can add, remove, and reorder these actions, along with
  separators, spacers, and other list actions such as Clear filters, Sort, Show
  Related, and Select Similar.
- Use symbolic icons, as the sidebars do, with an icon size set separately from
  the main toolbar sidebar, and labels that can be shown beside the icons or
  hidden. Every button keeps a tooltip and an accessible name.
- **Restore Default** brings back the eleven toggles in their order and turns
  the toolbar off. Moving, editing, or hiding the toolbar never changes the
  active search or filters.

A **Classic** placement puts the field, Lock search, the saved-filters menu, and
the status buttons back together in one row above the message list, as in the
inherited interface.

Save both toolbars' state, placement, items, and labels in the app-owned
profile.

##### Filter tabs

- An optional strip of filter tabs sits below the message list, or above it, in
  the style of The Bat!. A View setting turns the strip on or off; it is off by
  default. Hiding it keeps the active filter.
- Tabs are views of the current folder, not separate folders. **All** comes
  first and cannot be closed, followed by defaults such as **Unread**,
  **Flagged**, and **With attachments**. Selecting a tab sets the search and
  status toggles to its filter; it never moves mail, changes flags, or runs
  rules.
- Each tab has an icon and a label. Labels can be turned off to show icons only,
  with the label kept as the tooltip and accessible name. A tab may also have a
  color, but color is never the only way to tell tabs apart. The color is a
  stripe at the tab's leading edge beside its icon and label, outlined in the
  text color when it contrasts less than 3:1 with the bar or when the system
  asks for high contrast.
- Build tabs on messagelib's saved filters. **Save as Tab** turns the current
  search and toggles into a tab. Tabs can be renamed, recolored, reordered by
  drag or keyboard, and closed; closing removes the tab, not any mail. **Restore
  Default** brings back the default set.
- When the tabs do not fit, scroll buttons step to the first, previous, next,
  and last tab. Shortcuts move to the next and previous filter tab without
  colliding with [mail tabs](#optional-mail-tabs-proposed): Alt+Page Down and
  Alt+Page Up, while mail tabs keep Ctrl+Page Down and Ctrl+Page Up. With the
  tabs focused, Left and Right step and Home and End go to the ends.
- A tab may show a count from statistics already loaded; it never fetches
  messages to compute one.
- The tab set is shared by all folders, and each folder remembers its active tab
  like its other per-folder view settings. When a folder cannot apply a tab's
  filter, the tab says why instead of showing an empty list: **All** is shown
  and the status bar says why, and the folder keeps its tab for later. A locked
  search keeps its filter in every folder.
- A filter tab narrows the current view, while a mail tab holds a separate view.
  Both can be on at once.

`SearchStatusButtons` is private in messagelib, and `QuickSearchLine` builds it
in a fixed layout. The app adapts them without changing messagelib: each status
action presses messagelib's own button, the row's buttons are hidden, and the
search row moves into the Search toolbar as a widget action. If a messagelib
update changes these internals, the actions turn off and the inherited buttons
stay visible, and a test against messagelib's real search row fails in CI. Adapt
the row in the app rather than forking messagelib.

#### Deleting, confirmations, and results (proposed)

- **Delete** moves messages to the account's Trash when it has one and the open
  folder is not Trash. Otherwise it marks them deleted, recoverable until the
  folder is purged. Keep this as a per-account choice, on by default.
- **Delete Permanently** is a separate command. It removes only the selected
  messages where the backend can do that; otherwise it says so and offers to
  purge the whole folder as an explicit step.
- Confirm irreversible actions (delete permanently, purge, and empty folder),
  naming the number of messages. A "Do not ask again" choice takes effect only
  when the user accepts. Moves that can be reversed are not confirmed.
- Report results in a bar above the message list instead of a dialog, such as
  "Moved 3 messages to Trash". Information hides after a few seconds; errors
  stay until closed. The bar clears when the account changes.
- After a move, offer **Undo** where
  [R21](inspirations.md#r21-undo-for-server-changing-moves-and-deletes) allows,
  and otherwise **Open Folder** for the destination. Copies offer only **Open
  Folder**.
- Report batch changes once with a count. A read or flag change on a single
  message is not reported.
- Show progress only when an operation takes longer than about half a second,
  such as "Moving 250 messages to Archive…". Failures name the action, the
  number of messages, and the server's message.
- **Move to** and **Copy to** list the account's five most recent destinations,
  newest first, then **Other Folder**. Destinations that no longer exist are
  dropped.

#### Fast triage (proposed)

- **Show Related** limits the folder to messages from this sender, to this
  recipient, with this subject (ignoring reply prefixes and list tags), or from
  this mailing list. The condition appears in the search field as an editable
  `from:`, `to:`, `subject:`, or `list:` term, and Escape returns to the whole
  folder.
- **Select Similar** selects loaded messages from the same sender, with the same
  subject, unread, or flagged. Matching threads expand so that actions apply to
  exactly the selected rows.
- Add **Mark as Read and Go to Next Unread**, plus next and previous message
  commands that do not skip read mail. Keep the inherited KMail shortcuts; new
  single-letter keys belong only to navigation focus, as in the
  [keyboard contract](../development/layout.md#keyboard-workflow).
- A **dense processing** layout switches to compact rows, hides Message details,
  Contacts, and Related messages, keeps Attachments, and focuses the list.
  Turning it off restores what it changed, and its state survives restart.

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
  Snoozed messages appear in **Snoozed items** under the pinned Snoozed section
  rather than a separate deferred-mail location.
- Follow-up reminders reuse the reminder rules in
  [R06](inspirations.md#r06-actionable-task-lists-and-reminders) and need no
  task or calendar account.
- A snoozed message that cannot return at its time stays in Snoozed items, with
  the reason shown.
- Offer a command palette that lists actions by name with their shortcuts. It
  shows only the actions valid in the current context and complements the menus
  and shortcuts.
- Let the user pin a message to the top of its folder. Define persistence,
  offline behavior, and account scope for pins, snoozes, and reply reminders
  before promising that they synchronize across devices.

See [R27](inspirations.md#r27-command-discovery-follow-up-and-snooze) for the
reasoning and boundary.

#### Snoozed folders (proposed)

The pinned Snoozed section holds three folders, in this order; its count is
Snoozed items plus Queued:

```text
[z] Snoozed                         16  v
      Snoozed items                 12
      Queued                         4
      Archived                      38
```

- **Snoozed items** lists messages that are snoozed now, with each one's wake-up
  time. It replaces the section's **Open Snoozed** button and keeps its
  behavior: selecting it shows the same messages. **Wake Up Now** and
  **Unsnooze** return a message to its folder at once. A message that could not
  return at its time stays here with the reason.
- **Queued** lists messages scheduled to be snoozed that are not snoozed yet: a
  snooze set to start at a later time, such as "from 6 PM until Monday 9 AM",
  and a snooze waiting to be applied, for example while the snooze agent is
  unavailable. Each row shows when the snooze starts and ends. **Snooze Now**
  starts it at once, and **Cancel Snooze** removes it without changing the
  message. When its start time comes, the message moves to Snoozed items.
- **Archived** lists messages whose snooze has ended, newest first, with when
  they were snoozed and when they returned, so returned mail is easy to find
  again. It is a history view, not an archive folder: the messages stay in their
  own folders, and **Show in Folder** opens them there. Entries are kept for a
  period the user chooses, 30 days by default, and **Clear History** empties the
  list without touching any message.

Rules:

- All three are views over messages in their own folders. Snoozing, queueing, or
  archiving never copies or moves mail between accounts, and each row names its
  account and folder.
- The Snoozed header counts Snoozed items and Queued. Archived is left out,
  because its messages are already counted in their own folders.
- Deleting or moving a message removes it from these views; it never deletes the
  message from its folder unless the user deletes it there.
- The three are the section's folders in the accordion and the **Classic** tree
  alike, and follow the same keyboard and selection rules as other folders.

The inherited snooze agent creates one virtual Snoozed collection that links
snoozed messages, and the inherited Snooze menu snoozes at once. The plan is to
make Snoozed a parent with three virtual child collections, adding scheduled
snoozes and a history to the agent. Existing snoozed links move into Snoozed
items once per profile, without changing any wake-up time.

#### Contact history and attachment search (proposed)

- A context panel can show the selected contact's recent messages and
  attachments, keeping the account and folder scope visible. Calendar details
  appear only when the Calendar feature is enabled.
- An attachment search view lists files with their source message and account.
  Attaching from it keeps the composer's identity, draft, and existing
  attachments.

#### Reader display and safety (proposed)

- **Colors:** plain text uses the color scheme. HTML that sets its own page
  background keeps all its colors. Other HTML is assumed to be written for white
  paper: in a dark scheme it is shown on a white page with black default text,
  while colors the message sets still win. A reader option forces black on
  white. Colors are applied with a stylesheet only, with message scripts
  disabled and no remote content loaded. Scheme changes apply to the open
  message at once.
- **Search matches:** a message opened from a search shows the matches in the
  find bar, with the first selected, while focus stays in the list. Only loaded
  parts are searched, and header-only filters highlight nothing.
- **Remote content:** a bar names up to three servers the message would contact,
  then a count, and explains that loading may tell the sender the message was
  read. Loading applies to this message only.
- **Links:** following [R22](inspirations.md#r22-outgoing-mail-and-link-safety),
  confirm before opening a web link when its text names another site, the
  address has a user name before the host, the host is a numeric address, or the
  host uses internationalized labels. The dialog names the site, lists the
  reasons, and shows the full address, with Cancel as the default. Other links
  show their target on hover.
- **Unavailable parts:** offline, a bar says the part loads when the network
  returns, and it does. A part the server does not send is retried once
  automatically, then offers **Try Again**. A message whose structure cannot be
  fetched shows a page that says so; the reader never waits forever or shows the
  web engine's own error page. Large parts on an expensive connection wait
  behind a **Load** button with their type and size, as in
  [R18](inspirations.md#r18-network-access-state-and-offline-start).
- **Action bar:** above the message, act on the open message whatever the list
  selection is: Reply with its menu, Forward, Archive, Move to Trash (or Delete
  and Undelete without Trash), Read and Flag toggles that show the server state,
  an attachment count that reveals and focuses the Attachments panel, zoom, and
  prefer plain text. Server-changing buttons are disabled offline, and the bar
  collapses into an overflow menu when narrow.
- **Reading:** wrap plain text at a readable width, about 90 characters, that
  the user can override. **Next** and **Previous in Conversation** step from the
  oldest message to the newest whatever the sort order, open collapsed threads
  on the way, stop at either end, and include a message a filter hides while it
  is current.

#### Accounts in reading and composing (proposed)

- With two or more accounts, the message headers and Message details show the
  receiving account. With one account the row is hidden.
- Replies and forwards open with the receiving account and the identity the
  message was addressed to, whichever account is active.
- The composer offers an account selector beside the identity. Switching account
  offers its identities, keeping the reply's identity or the same address when
  it can, and sends with that account's transport, Sent folder, and credentials.
  The original is marked answered on its own account after acceptance, as in
  [R15](inspirations.md#r15-inspectable-mail-operations-and-delivery-recovery).
- A warning above the composer explains what would stop or surprise a send: no
  outgoing server, an identity from another account, a draft identity that no
  longer exists, or a draft whose account was removed. Sending without an
  outgoing server is refused with the same reason. Renaming or removing an
  account updates open composers.
- Drafts remember their account. If it was removed, the draft opens with the
  active account and says so.
- Audit the inherited KMail identity and transport handling first; much of this
  may only need clearer presentation.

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

- Provide these views, switched from the toolbar or by shortcut. Switching keeps
  the chosen date and the selected event.
  - **Day:** one day, hour by hour, with all-day events above the hours.
  - **Work week:** the working days only, Monday to Friday by default. The
    working days come from the locale and can be changed.
  - **Week:** seven days, starting on the first day of the week.
  - **Month:** six weeks with each day's events.
  - **Year:** twelve small months that mark the days with events. Choosing a day
    opens it in the Day or Week view.
  - **Agenda:** upcoming events grouped by date.
  - **Custom:** a chosen number of days (2 to 14) or weeks (2 to 6), kept
    between sessions.
- **First day of the week:** follows the system locale by default, and the user
  can choose Sunday, Monday, or any other day. Every week-based view, the
  agenda's This Week group, date pickers, and the Tasks date groups follow it.
- Offer clear date navigation and configurable event detail. The grid should
  accommodate overlapping or detailed events without hiding information.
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

The optional Notes area keeps notes as Markdown files in a vault: an ordinary
local folder the user chooses. It shares that vault with the Plasma Opus File
Manager (opus-fm), whose built-in editor already offers a workspace vault with
CommonMark, Obsidian-style wiki links, backlinks, tags, and a relationship view
([opus-fm design](https://github.com/mikepadiernos/plasma-opus/blob/a16cebd4b6f08d62afd5f2a6611b1bcba1df5fe9/docs/philosophy/designs.md)).
A note edited in either application reads the same in the other. Workflow ideas
also come from [eM Client's notes](https://www.emclient.com/features-notes).

- **Vault:** the user chooses the vault folder in Opus MC, the same folder
  opus-fm uses or another one. Notes stay ordinary `.md` files that any editor
  can open; Opus MC never moves them into a private store, runs plugins, or
  changes Obsidian configuration. Subfolders are categories. A Plasma Activity
  workspace can suggest the vault for a project, as in the
  [workspace plan](../integrations/workspace-activities.md).
- **Markdown:** CommonMark with Obsidian-style `[[wiki links]]`,
  `[[note#heading]]` and `![[embeds]]`, inline `#tags`, and `tags:` in YAML
  front matter. Offer source and preview modes, and a split view. Images and
  attachments are files in the vault, and remote images follow the
  remote-content setting.
- **Tags:** tags come from the notes themselves, inline or in front matter, so
  they travel with the files. A tag pane lists them with counts and nesting
  (`#project/opus`), and renaming a tag rewrites it in every note after a
  preview. opus-fm's own file tags live in its library document; Opus MC shows
  them only if that document sits in the vault and its format is documented as a
  shared contract, and never reads opus-fm's private storage.
- **Filtering:** filter by tags (all or any), category, linked items, notes with
  open tasks, favorites, and modified date, combined with search. Saved filters
  become pinned views in the [accordion](#accordions-across-features-proposed).
- **Backlinks:** a panel lists the notes that link to the open note, its own
  outgoing links, and links to notes that do not exist yet, which can be created
  from there. An optional relationship view shows the links as a graph, matching
  opus-fm's. Renaming a note offers to update the links to it.
- **Links to the suite:** a note can link to messages, events, tasks, contacts,
  news articles, and files, as described in
  [connected records](#connected-records-across-the-suite-proposed).
- **Tasks in notes:** a Markdown checklist item (`- [ ] Call Ana`) can become a
  real task with **Make Task**. The task links back to the note, and the item
  shows the task's state; completing either one completes both. Plain checklist
  items stay plain until the user converts them.
- **Journal:** an optional daily note in a vault folder, from a file-name
  pattern and template, matching opus-fm's proposed journal. The daily overview
  opens today's note.
- **Storage and sync:** the vault reaches Akonadi through a resource for
  Markdown folders that Opus MC ships, so notes get Akonadi's local copy, change
  notifications, offline changes, and search index. Nextcloud Notes stores
  Markdown files too, so the same vault can be a Nextcloud Notes folder. Show
  whether a note is local or synced, and never overwrite a note silently.

### Tasks

The optional Tasks area draws on
[eM Client's task workflows](https://www.emclient.com/features-calendar) and
[KOrganizer's to-do and agenda behavior](https://kontact.kde.org/components/korganizer/),
subject to verification against the inherited KDE PIM stack. Tasks are iCalendar
to-dos in Akonadi, so every view below shows the same tasks.

- **Views:** the user switches between them, and each view remembers its own
  settings:
  - **List:** the default; grouped in
    [date accordions](#accordions-across-features-proposed) or by list.
  - **Spreadsheet:** a table with columns for title, status, due date, start
    date, priority, progress, tags, list, and linked items. Columns can be
    shown, hidden, reordered, and resized. Cells edit in place from the
    keyboard, several rows can be edited at once, and the table can be sorted,
    filtered, grouped, and exported as CSV.
  - **Kanban:** a board whose columns are the task status by default (Needs
    action, In progress, Completed, Cancelled), or priority, list, or a tag.
    Moving a card changes that field, with undo. Card order is a view setting
    and never changes the task.
  - **Calendar:** tasks with dates appear in the Calendar workspace and agenda,
    and can be scheduled into a time block there.
- **Capture:** quick entry with natural dates ("tomorrow 9am"), and explicit
  handoffs from a message, a note checklist item, an event, or a contact. Each
  keeps a link to its source.
- **Details:** due and start dates, priority, progress, tags, reminders,
  subtasks, and recurrence, where the backend stores them. Identify the owning
  task list and the state of any save or sync.
- **Links:** a task shows what links to it and what it links to, as in
  [connected records](#connected-records-across-the-suite-proposed).
- Keep standalone task use available when the mail or calendar workspace is
  unavailable, and keep the list view available whatever other view is chosen.

#### Connected records across the suite (proposed)

Mail, Calendar, Contacts, Tasks, Notes, and News share one way of linking
records, and the Plasma Opus suite extends it to files in opus-fm. Each feature
shows what links to the open item, so connections can be followed in both
directions.

- **Stable links:** links name records by identifiers that survive moves and
  sync: a message by its Message-ID (`mid:`), an event or task by its iCalendar
  UID, a contact by its vCard UID, a note by its vault path, a news article by
  its feed and item, and a file by its location. Akonadi item numbers are never
  stored, because they differ between profiles.
- **Stored in the record:** where the format allows, a link lives in the record
  itself so it survives outside the app: a Markdown link in a note,
  `RELATED-TO`, `URL`, or `ATTACH` in an event or task, and a note in a contact.
  Messages are never modified; their links live in the other record.
- **Linked items panel:** every workspace can show a panel with the items that
  link to the open one and those it links to, grouped by type, with **Open** and
  **Remove Link**. Missing targets say they are missing and are never dropped
  silently.
- **Capture:** message to task, note, or event; note checklist to task; event to
  meeting note in the journal; contact to a new note about them. Each capture
  shows the destination and content before saving and links back to its source.
- **With opus-fm:** notes live in the shared vault, file links open in opus-fm
  through standard desktop interfaces, and opus-fm can open a linked message or
  task through a documented Opus MC interface. Neither app reads the other's
  private configuration or stores.
- **Privacy:** linking never copies message content into another record unless
  the user chooses to quote it, and opening a link never fetches remote content.

This is planned under M05, M06, and M08; see the roadmap.

### Contacts and address books

The proposed optional contacts experience takes workflow inspiration from
[Merkuro Contact](https://apps.kde.org/merkuro.contact/) and Kontact's
[configurable PIM integration](https://kontact.kde.org/components/kontact/), and
builds on verified KDE PIM address-book services.

**Current state:** the toolbar's **Contacts** button opens the address book in
the main window, in place of Mail, the way Mail opens. It shows the profile's
address books, a searchable list of the selected book's contacts and groups, and
a read-only viewer. **Mail** returns to the mail workspace with its selection
kept. The **Address Book** action still opens the separate address book
application in its own window. While Contacts is shown, keyboard shortcuts of
mail commands are blocked so they cannot act on the hidden mail selection; the
same commands still work from the menus. Editing, groups management, and the
other points below remain planned. The switching is covered by an offscreen
test; the address book view itself compiles but has not yet been run against a
real Akonadi store or in a Plasma session.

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

#### Status bar (proposed)

The status bar holds these items, each shown only while it applies:

- connection state for activity, offline mode, and network or sign-in failures;
- alerts for background accounts that need attention, which switch to that
  account;
- an **Operations** button while background sync, scanning, or rule work runs or
  has failed. It opens the operations center in
  [R15](inspirations.md#r15-inspectable-mail-operations-and-delivery-recovery),
  the same view as the Application menu's
  [Activities entry](../development/layout.md#control-roles), and is distinct
  from Plasma Activities;
- an **Outbox** button while mail is queued;
- a **Sign In** button when an account must authorize again;
- the pending keys of a multi-key sequence while Vim-style navigation is on;
- per-account sync progress and the last successful sync.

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

#### Region focus and shortcuts (proposed)

- **F6** and **Shift+F6** cycle focus through the header while shown, the
  primary column, the search field, the message list, the preview, and each
  shown panel, skipping hidden ones. The order follows the screen: the header,
  then each column from the leading side and top to bottom, then the footer. It
  mirrors in right-to-left layouts and follows panel placement.
- **Escape** in the preview, its action bar, or a panel returns focus to the
  message list. The find bar and the search field keep their own Escape.
- **Find** goes to the search field with its text selected. While the preview
  has focus, it opens the reader's find bar instead. Keep the inherited bindings
  and show conflicts in the shortcut settings rather than reassigning keys
  silently.
- A **Keyboard Shortcuts** window lists every action and its current shortcut,
  grouped by menu and searchable, with a button that opens the shortcut
  settings. It complements the command palette.
- Folder expansion is remembered per account.

#### Toolbars and customization (proposed)

Every toolbar other than the main toolbar is a column toolbar: it sits at the
top or bottom of one column, above or below that column's content. The Search
and Status filters toolbars are column toolbars, and users can create more.

- **Where:** any column of the workspace: the primary column, each folder
  column, the message list, the reading pane, and the right column, and in other
  features the columns of their own workspaces, such as the calendar grid or the
  task list. Toolbars on the same edge of a column stack in a chosen order.
- **Reading pane:** toolbars above or below the message preview act on the
  previewed message. The separate reader window keeps its own toolbar and its
  own settings.
- **Custom toolbars:** **New Toolbar…** creates a named, empty toolbar in the
  focused column, edited like a built-in one. Custom toolbars can be renamed,
  and deleted after a confirmation. Built-in toolbars can be hidden but not
  deleted.
- **Contents:** any registered action of the toolbar's workspace, app-wide
  actions, separators, expanding spacers, and, in Mail, the search field. Each
  item acts on the account, folder, message, or record of its workspace, so
  moving it between toolbars or columns keeps what it acts on. An action that is
  not in the build shows nothing.
- **Moving:** drag a toolbar to another column or edge in customization mode, or
  use **Move To** in its context menu, which lists every column and edge so no
  dragging is needed. Moving never runs a command or changes the search or
  filters.
- **Hidden columns:** a toolbar in a column that is hidden, collapsed, or slid
  off a narrow window is hidden with it and returns with it. Its actions stay in
  the menus, shortcuts, and command bar. A toolbar whose workspace is turned off
  keeps its place for when the workspace returns.
- **Presentation and locking:** each toolbar has its own icon size, labels, and
  lock, as in the
  [toolbar contract](../development/layout.md#movable-editable-toolbar).
- **Saving:** the placement (workspace, column, edge, and order), items,
  presentation, and lock of every toolbar, custom ones included, are saved in
  the app-owned profile and survive restarts and toolbar rebuilds. **Restore
  Default** on one toolbar resets only that toolbar; **Restore Default
  Toolbars** resets the built-in ones and asks before deleting custom ones.
- Besides the edge placements in the
  [toolbar contract](../development/layout.md#movable-editable-toolbar), the
  main toolbar has a full-height placement at the left or right window edge,
  from the top of the header to the bottom of the status bar, with space
  reserved so it covers nothing. Inside a side column it can dock to any edge.
  Other toolbars stay horizontal.
- One customization mode rearranges panels, toolbars, and toolbar items. In the
  same mode, panels can also slide in or float outside the five regions.

#### Theme layers and text (proposed)

- **Lines, dividers, and borders** (implemented,
  [#376](https://github.com/mikepadiernos/opus-mc/issues/376)): one setting, on
  by default, turns off the lines that separate and frame areas everywhere in
  the app, such as the calendar grid, panel and list frames, separators, and
  splitter lines. Turning it off keeps every size, so nothing moves, and keeps
  the borders that show where to type or click: text fields, editable text,
  buttons, focus outlines, and popups. A theme profile can carry the choice
  later.
- **Plasma color scheme and accent** (implemented,
  [#430](https://github.com/mikepadiernos/opus-mc/issues/430)): the first layer
  follows Plasma automatically. **Appearance > Colors > Color scheme** is
  **Plasma (automatic)** by default and is the same setting as **Settings >
  Window Color Scheme**. KColorScheme reads a chosen scheme from its own file,
  which lacks the accent Plasma writes into the desktop's scheme, so **Use the
  Plasma accent color** applies the accent to a copy of that file the way
  Plasma's color settings do and shows the copy, as palette and as the scheme
  KColorScheme reads. It follows accent changes and puts the plain scheme back
  when turned off.
- Apply appearance in layers: Plasma defaults, then a saved theme profile, then
  per-workspace overrides, then an optional custom stylesheet. A layer that a
  workspace does not set keeps the value from the layer below it.
- A theme styles the application chrome: navigation, the folder tree, message
  rows and headers, the composer, side panels, tabs, and the status line.
  Rendered HTML mail keeps the styling its sender chose. The reader's
  remote-content setting still decides what loads, and a theme never restyles
  that content or loads remote resources for it.
- App-local appearance never changes the desktop's global appearance, widget
  style, or window decorations.
- Show unread, unseen, account, thread, and security state with text or an icon
  as well as color. Check the contrast of every custom color.
- Account and folder colors may mark the folder tree, unified-view source
  indicators, message cards, and tabs, but never as the only identifier. Tree
  lines apply to folders and threads alike.
- Blur comes from the compositor and is reported as unavailable without one.
  Text, icons, selection, and message content stay fully opaque. Effects can be
  suspended with high-contrast schemes, and one step resets everything to the
  Plasma defaults.
- Allow text size to be set per surface, such as the message list, folder tree,
  headers, plain-text bodies, and the status line.
- Keep the customization mode separate from normal use. Outside it, panels and
  toolbars stay fixed while ordinary actions remain available.
- Offer an optional which-key style hint for Vim-style multi-key sequences, off
  by default. The hint lists the next valid keys and does not replace the
  keyboard contract above.

#### Preferences and notifications (proposed)

- Group settings by task, show only options backed by available features, and
  explain when an account or folder inherits a value.
- Offer per-account and per-folder notification preferences, quiet periods, and
  private previews that respect Plasma Do Not Disturb, following
  [R17](inspirations.md#r17-preview-bound-automation-and-quiet-mail-notifications).
- Touch-capable devices can enable gestures that do not replace keyboard or
  pointer actions or interfere with scrolling.
- Offer sync schedules and loading preferences only where the service supports
  them, as in [R23](inspirations.md#r23-sync-strategy).
- No preference preloads message content, fetches remote contact images, or
  sends content to an external service without the matching privacy choice.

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
- **Nextcloud:** Offer optional Nextcloud calendar, tasks, contacts, notes, and
  news, kept locally through Akonadi, plus explicit file and share-link
  workflows; opus-fm keeps file browsing. See the
  [Nextcloud plan](../integrations/nextcloud.md). No hidden upload, mandatory
  account or second synchronization engine.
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

Deliver the proposed shell in this order:

1. Record the current main-window behavior with acceptance tests before changing
   it.
2. Build the new regions and panels without changing sync, cache, or composition
   behavior.
3. Validate each arrangement and density with realistic mail volume and long
   folder names. Test keyboard navigation and selection while switching
   arrangements, then check accessibility in a real Plasma session.
4. Migrate settings and saved window state only after the new behavior is
   tested, carrying over existing sizes.

## Tracking

[Roadmap](../ROADMAP.md) | [Global milestone](../ROADMAP.md#m00-global) |
[Product scope](scope.md) | [Inspirations](inspirations.md) |
[Architecture](../development/architecture.md) |
[Workspace layout](../development/layout.md) | [Testing](../testing/README.md) |
[Calendar interface planning](https://github.com/mikepadiernos/opus-mc/issues/7)
| [Workspace milestone](../ROADMAP.md#m07-workspace) |
[Notes milestone](../ROADMAP.md#m05-notes) |
[Tasks milestone](../ROADMAP.md#m06-tasks) |
[Integrations milestone](../ROADMAP.md#m08-integrations) |
[Nextcloud](../integrations/nextcloud.md) |
[Refinements milestone](../ROADMAP.md#m09-refinements) |
[Impresario carryover](../parity/plasma-impresario.md)
