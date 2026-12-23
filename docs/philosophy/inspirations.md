# Inspirations

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Roadmap](https://img.shields.io/badge/roadmap-M00%E2%80%93M09-8957e5?style=flat-square)](../ROADMAP.md)
[![Interface design](https://img.shields.io/badge/design-interface-3daee9?style=flat-square)](design.md)

Initial sources reviewed 2026-12-17; Claws Mail and the expanded mail/milestone
review below were reviewed 2026-12-18. The Plasma Impresario mail-operation,
sync, and link-safety candidates and the Trojitá network-behavior candidates
were reviewed 2026-12-19. The Aqua Mail, Vivaldi Mail, Thunderbird, eM Client,
and Qt prototype candidates were also reviewed 2026-12-19. These sources inform
design proposals for Plasma Opus Mail Client; they are not feature-parity
requirements or claims about this fork's current behavior.

> [!NOTE]
>
> The [roadmap](../ROADMAP.md) and
> [project board](https://github.com/users/mikepadiernos/projects/5) own project
> status. Treat every cue here as a candidate until it has a scoped issue, is
> checked against the inherited KMail behavior, and is verified.

## Contents

- [At a glance](#at-a-glance)
- [Korrespond](#korrespond--plasma-native-mail-basics)
- [Mailove](#mailove--configurable-mail-workflows)
- [The Bat!](#the-bat--power-user-mail-and-news-workflows)
- [Claws Mail](#claws-mail--folder-aware-mail-workflows)
- [Aqua Mail](#aqua-mail--scannable-triage)
- [Vivaldi Mail](#vivaldi-mail--state-and-view-clarity)
- [Thunderbird](#thunderbird--optional-mail-tabs)
- [ePim](#epim--connected-personal-information)
- [eM Client](#em-client--notes-and-task-workflows)
- [Kontact](#kontact--integrated-kde-pim)
- [Plasma Impresario](#plasma-impresario-refinements)
- [Trojitá](#trojitá--network-aware-imap-client-behavior)
- [Plasma Opus File Manager](#plasma-opus-file-manager--suite-integration)
- [Other Qt prototypes](#other-qt-prototypes)
- [Design cues for this project](#design-cues-for-this-project)
- [Adoption rules](#adoption-rules)

## At a glance

- [Korrespond](#korrespond--plasma-native-mail-basics): R01 for M01 and M09.
  Safe display, credentials, and local cache.
- [Mailove](#mailove--configurable-mail-workflows): R02 for M01, M07, and M09.
  Layout, density, shortcuts, and keyboard access.
- [The Bat!](#the-bat--power-user-mail-and-news-workflows): R03 for M01 and M04.
  Rules, templates, toolbars, and optional RSS.
- [Claws Mail](#claws-mail--folder-aware-mail-workflows): R14 for M01 and M04;
  reinforces R02, R03, and R12 for M01, M07, and M09. Folder defaults, thread
  triage, recoverable composition, customization, and diagnostics.
- [Aqua Mail](#aqua-mail--scannable-triage): R24 for M01; it also informs M07's
  accordion appearance and M01's thread presentation. Scannable message rows,
  quick actions without a pointer, and per-folder notification limits.
- [Vivaldi Mail](#vivaldi-mail--state-and-view-clarity): R25 for M01. Distinct
  unseen and unread states, and views that do not move messages.
- [Thunderbird](#thunderbird--optional-mail-tabs): R26 for M07. Optional tabs
  with safe placement and draft protection.
- [ePim](#epim--connected-personal-information): R04 for M01, M02, M03, and
  M05–M08. Cross-links, daily overview, and optional sync.
- [eM Client](#em-client--notes-and-task-workflows): R05, R06, R27, and R28 for
  M01 and M05–M07. Notes, task reminders, agenda, command discovery, follow-up
  snoozing, and recoverable spam handling.
- [Kontact](#kontact--integrated-kde-pim): R07 and R08 for M01–M04 and M06–M08.
  KDE PIM workspaces, calendar, and mail handoffs.
- [Plasma Impresario](#plasma-impresario-refinements): R15–R17 and R20–R23 for
  M01 and M08, plus R11 for M09. Recoverable mail operations, scoped search and
  message links, mailing-list tools, preview-bound automation, quiet
  notifications, account setup checks, undo for server changes, outgoing-mail
  and link safety, and sync ordering.
- [Trojitá](#trojitá--network-aware-imap-client-behavior): R18 and R19 for M01
  and M07. Network access state, offline start, and capability-gated server and
  view behavior.
- [Plasma Opus File Manager](#plasma-opus-file-manager--suite-integration): R09,
  R10, R12, and R13 for M05 and M07–M09. Customization, Plasma colors,
  Activity-linked project context, KDE integration, and evidence-led refinement.
- [Other Qt prototypes](#other-qt-prototypes): reinforces R01 and R16 for M01.
  Remote-content isolation and asynchronous search. No new recommendation IDs.

These are references, not adoption status or feature-parity requirements. The
roadmap refers to the source-neutral recommendation IDs below rather than to
products. Each recommendation is a candidate to verify against the inherited
KMail and KDE PIM baseline.

The milestone mapping makes inspiration coverage explicit; it does not mean
every cue must be implemented. Use each milestone's scope and acceptance
criteria to select only the workflows and customization that fit its verified
backend capabilities.

## Korrespond — Plasma-native mail basics

[Korrespond](https://github.com/topke63/Korrespond) documents a Kirigami mail
client that follows the Plasma color scheme, supports multiple accounts, stores
secrets in the system keychain, and displays messages without remote content or
JavaScript. Its README also describes recipient completion and configurable
local-cache retention.

### Korrespond recommendations

#### R01: Safe message display and credential storage

- Keep remote content blocked or user-controlled by default; make the loading
  decision clear and reversible.
- Store secrets with KDE's supported secret-storage facilities and explain local
  cache retention.

### Korrespond boundary

Korrespond talks directly to IMAP and SMTP and does not use Akonadi. That
architecture is not a requirement for this KMail fork; preserve the inherited
backend unless the roadmap establishes a verified reason to change it.

## Mailove — configurable mail workflows

[Mailove](https://github.com/nekromoff/mailove) documents user-adjustable
message-list density, preview placement, backgrounds, sorting, shortcuts, and
whether composition opens in a tab or window. It also emphasizes keyboard
navigation, clear advanced settings, local offline search, and a sandboxed
message viewer.

### Mailove recommendations

#### R02: Configurable mail layout and keyboard workflow

- Offer discoverable controls for message density, preview placement, sorting,
  shortcuts, and supported composition layouts.
- Keep keyboard navigation and offline search understandable; explain attachment
  and remote-content handling.

### Mailove boundary

Its specific storage, protocol, and rendering implementation belongs to Mailove.
Evaluate the user-facing behavior against KMail and KDE PIM rather than
importing its architecture or settings wholesale.

## The Bat! — power-user mail and news workflows

[The Bat!](https://www.ritlabs.com/en/products/thebat/features.php) describes
configurable account and folder trees, message lists and toolbars, filtering and
message templates, attachment handling, and RSS subscriptions.

### The Bat! recommendations

#### R03: Reviewable rules, reusable templates, and optional feeds

- Make mail rules inspectable and testable, and support reusable composition
  patterns and configurable toolbars where the baseline permits.
- Evaluate RSS as a distinct, optional feed workflow only after documenting
  inherited NNTP behavior; never treat the protocols as interchangeable.

### The Bat! boundary

The Bat! is a Windows product and its full feature set is not a target. Keep
automation reviewable and reversible; do not infer RSS, NNTP, or other protocol
support without implementation and tests in this project.

## Claws Mail — folder-aware mail workflows

The [Claws Mail feature list](https://www.claws-mail.org/features.php) describes
multiple accounts, threaded messages, folder-specific settings and processing,
labels and scoring, templates, composition autosave, queued mail, configurable
toolbars, a message cache, and a log window. It also lists NNTP workflows,
external-editor support, and optional plugins.

### Claws Mail recommendations

#### R14: Folder-aware defaults and recoverable mail triage

- Evaluate per-folder account, recipient, dictionary, and offline-sync defaults.
  Show inherited versus overridden settings, support reset, and preserve the
  sender identity of an existing draft when navigation changes.
- Keep folder processing inspectable and scoped, with preview and explicit
  execution for bulk or destructive actions. Expanding an account accordion or
  selecting a folder must not implicitly run processing rules.
- Consider watched/ignored threads, hiding read messages, labels, scoring, and
  finding replies as optional triage tools. Make hidden or ignored content easy
  to reveal again, and pair colors with accessible text or icons.
- Review draft autosave and visible queued-send states against the inherited
  composer before adding parallel mechanisms. Preserve recipients, sender
  identity, attachments, and unsent content through cancellation or recovery.
- Evaluate NNTP thread and cross-post state only after the M04 baseline audit.
  Keep news-account scope explicit; this reference does not establish news
  support in Opus MC or make NNTP interchangeable with RSS.

Reinforce [R02](#r02-configurable-mail-layout-and-keyboard-workflow) with
configurable toolbars, fonts, shortcuts, and theme-aware labels; retain Plasma
defaults rather than importing a separate theme system. Extend the review of
[R03](#r03-reviewable-rules-reusable-templates-and-optional-feeds) with explicit
templates, user-defined headers, and opt-in external-editor handoffs that
protect temporary message files. Use
[R12](#r12-evidence-led-behavior-preserving-refinement) for measured cache
responsiveness and discoverable, redactable diagnostics, not unverified speed
claims.

### Claws Mail boundary

Treat these as workflow candidates, not a storage migration, plugin API, or
feature-parity target. Reuse existing Qt/KDE and backend contracts before
duplicating caching, filtering, composition, or synchronization. Do not adopt
listed legacy authentication mechanisms or debugger-based crash collection by
default; preserve current privacy, credential, and sender-selection safeguards.

## Aqua Mail — scannable triage

[Aqua Mail](https://www.aqua-mail.com/) is a mobile-first mail client. Its
[customization](https://www.aqua-mail.com/android/features/customizations)
reference shows how a dense list can stay readable. Its account list became the
proposed
[Cards accordions](design.md#accordion-appearance-and-account-colors-proposed),
and its thread rows inform the proposed
[thread presentation](design.md#thread-presentation-proposed). The ideas below
adapt to a desktop KDE layout rather than copying its mobile design.

### Aqua Mail recommendations

#### R24: Scannable message rows and quick actions

- Show the sender, subject, and a short preview in a readable multi-line row.
  Let the density setting from
  [R02](#r02-configurable-mail-layout-and-keyboard-workflow) control how many
  lines appear.
- Offer archive, move, flag, mark read, and delete from the message list, and
  make each one reachable without a pointer.
- Keep remote images and message bodies out of the list. Load them only where
  [R01](#r01-safe-message-display-and-credential-storage) allows.
- Extend [R17](#r17-preview-bound-automation-and-quiet-mail-notifications) with
  per-account and per-folder notification limits, so one busy folder does not
  interrupt the user.
- Name the account and folder each action affects, and route bulk actions
  through the recoverable pattern in
  [R15](#r15-inspectable-mail-operations-and-delivery-recovery).

### Aqua Mail boundary

Grouping and density must not weaken focus or selection visibility. Verify the
inherited KMail message list before adding columns, item layouts, or
quick-action buttons, and keep every action available from the keyboard and the
menus.

## Vivaldi Mail — state and view clarity

[Vivaldi Mail](https://vivaldi.com/features/mail/) is a desktop client for
high-volume, multi-account inboxes. Two of its ideas are useful here: keeping
new-mail state separate from read state, and looking at a message without
changing it. Its indexed search is covered by
[R16](#r16-explainable-search-and-reusable-message-context).

### Vivaldi Mail recommendations

#### R25: Distinct unseen and unread states, and non-moving views

- Show unseen (new since the folder was last viewed) and unread (not yet read)
  as separate states. Use text or an icon as well as color, so the difference
  survives high-contrast and color-blind settings.
- Let the user switch a message between views, such as plain text, HTML, or
  headers, without moving it or changing its read or flagged state.
- Give the view toggle a keyboard shortcut and list it in the same shortcut
  reference described in
  [R02](#r02-configurable-mail-layout-and-keyboard-workflow).

### Vivaldi Mail boundary

Confirm that the inherited Akonadi flags can represent unseen and unread
separately before promising either state. If they cannot, record the gap instead
of approximating it with color or a badge. They cannot: Akonadi keeps one read
state, `\SEEN`, so the gap is recorded under
[M01 item 6](../ROADMAP.md#m01-mail)
([#355](https://github.com/mikepadiernos/opus-mc/issues/355)).

## Thunderbird — optional mail tabs

[Thunderbird](https://www.thunderbird.net/en-US/) keeps several mail and
productivity views open in tabs, and its tab bar stays out of the way when it is
not needed. Take the behavior, not the interface.

### Thunderbird recommendations

#### R26: Optional mail tabs with safe placement

- Offer optional tabs for open mail views, so the user can switch between
  folders, searches, and messages without losing context. Tabs are off by
  default.
- Let the user place the tab bar in any layout region, or hide it. Hiding the
  bar does not close any view.
- Collapse the tab bar when only one view is open, so an unused bar takes no
  space.
- Closing a tab, or turning tabs off, must not discard an unsent draft, a queued
  send, or other in-progress work. Ask before closing a view with unsaved edits.

### Thunderbird boundary

We chose the off-by-default setting; Thunderbird does not dictate it. Tabs
depend on the M07 layout and panel work and must not become a requirement for
core mail.

## ePim — connected personal information

[ePim](https://www.epim.com/features) connects mail, calendar, tasks, notes,
contacts, and a daily overview. Its feature descriptions include configurable
views, fields, shortcuts and colors, cross-links between records, and Nextcloud
synchronization for calendar, task, note and contact data.

### ePim recommendations

#### R04: Explicit cross-links and a configurable daily overview

- Evaluate contextual links between mail, events, tasks, notes, and contacts,
  plus an optional daily overview.
- Show record ownership and cloud destinations; keep Nextcloud synchronization
  optional and user-directed.

### ePim boundary

Do not turn the mail client into a mandatory all-in-one manager or add an
ePim-style service dependency. Optional Nextcloud support must follow the
project's KDE integration boundaries and remain useful when unavailable.

## eM Client — notes and task workflows

[eM Client Notes](https://www.emclient.com/features-notes) describes local and
server-side notes, tags, pictures, attachments, and synchronization with
providers that expose a Notes feature. Its
[Calendar and Tasks](https://www.emclient.com/features-calendar) page describes
task tags, reminders, synchronized task views, a GTD-inspired view, and a daily
agenda sidebar. Its
[email features](https://www.emclient.com/features-email?lang=en) and
[spam controls](https://www.emclient.com/blogpost.aspx?id=748) inform R27 and
R28.

### eM Client recommendations

#### R05: Searchable, organized notes

- Support clear local or provider-backed note ownership, tags, rich editing,
  attachments, and retrieval when the chosen backend supports them.
- Show sync state and keep provider compatibility explicit.

#### R06: Actionable task lists and reminders

- Evaluate quick task entry, clear status and due dates, optional tags,
  reminders, and an agenda view.
- Preserve task-list ownership and source context; keep synchronization
  capability-specific.

#### R27: Command discovery, follow-up, and snooze

- Add a command palette that lists actions by name with their shortcuts, so
  commands can be found without memorizing keys. Include it in the keyboard flow
  from [R02](#r02-configurable-mail-layout-and-keyboard-workflow).
- Let the user flag a message for follow-up or snooze it until a chosen time.
  Snoozed messages stay in **Snoozed items** under the pinned **Snoozed**
  section rather than a second deferred-mail location.
- Follow-up reminders reuse the reminder rules in
  [R06](#r06-actionable-task-lists-and-reminders) and need no task or calendar
  account.
- A snoozed message that cannot return at its time stays visible in Snoozed
  items with the reason. It must not disappear.

#### R28: Recoverable spam handling

- Use the provider's spam filter as the primary control where the account offers
  one.
- Offer Mark as spam and Not spam actions that move messages to and from the
  account's Junk folder. Both actions must be reversible.
- Explain each sender or domain rule as local (applied by the app) or
  provider-side (applied by the server), so the user knows where the rule lives.
- Never delete spam automatically. Keep it in Junk for review.
- Do not bypass or weaken checks the provider or client already makes. Show
  unknown when no verdict is available, never safe.
- Send no message content to an external service without explicit consent.

### eM Client boundary

Provider compatibility depends on a provider's actual Notes or task support.
Verify KDE PIM capabilities before advertising sync; do not require cloud
services or copy eM Client's interface.

## Kontact — integrated KDE PIM

[Kontact](https://kontact.kde.org/components/kontact/) combines configurable
personal-information components in one window while allowing them to run
standalone. Its published overview emphasizes service flexibility, privacy, and
cross-component integration.
[KOrganizer](https://kontact.kde.org/components/korganizer/) documents multiple
calendars and to-do lists, quick to-do entry, agenda integration, attachments,
and mail-to-todo handoffs within Kontact.

### Kontact recommendations

#### R07: Configurable, independent KDE PIM workspaces

- Offer a coherent KDE-native shell while keeping feature areas independently
  useful and configurable.
- Use supported data services and make collection ownership and availability
  visible.

#### R08: Calendar, agenda, and mail handoffs

- Evaluate multiple calendars and to-do lists, agenda presentation, quick
  capture, and explicit mail-to-event or mail-to-task handoffs.
- Preserve source context and attachments where supported; verify persistence,
  conflict handling, and service availability.

### Kontact boundary

These pages do not establish that this fork already has these behaviors. The
reviewed Kontact component overview does not document a Notes component; use eM
Client and verified KDE capabilities—not an assumption—for Notes planning.

## Plasma Impresario refinements

[Plasma Impresario](https://github.com/mikepadiernos/plasma-impresario) is a
related mail client whose refinement plans cover cross-product quality, shell
interaction, accounts and sync, security and privacy, settings, and desktop
integrations. It is now archived, and Opus MC continues its mail work; the
[carryover plan](../parity/plasma-impresario.md) maps each of its features to
this project. The
[cross-product quality plan](https://github.com/mikepadiernos/plasma-impresario/blob/main/docs/refinements/00-cross-product-quality.md)
emphasizes realistic workloads, cross-feature friction review, reproducible
acceptance evidence, and explicit environment limitations. Related plans cover
[shell and interaction](https://github.com/mikepadiernos/plasma-impresario/blob/main/docs/refinements/01-shell-and-interaction.md),
[accounts and sync](https://github.com/mikepadiernos/plasma-impresario/blob/main/docs/refinements/02-accounts-sync-and-storage.md),
[security and privacy](https://github.com/mikepadiernos/plasma-impresario/blob/main/docs/refinements/06-security-and-privacy.md),
[settings](https://github.com/mikepadiernos/plasma-impresario/blob/main/docs/refinements/07-settings-and-notifications.md),
and
[desktop services](https://github.com/mikepadiernos/plasma-impresario/blob/main/docs/refinements/08-desktop-services-and-assets.md).

### Plasma Impresario recommendations

The mail carryover review uses the
[feature catalog](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/FEATURES.md)
and
[roadmap](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md)
at the reviewed revision. These add workflow detail missing from M01, not a
claim that the inherited KMail implementation lacks equivalent capabilities.
Audit and reuse existing Qt/KDE/Akonadi paths before creating new services.

#### R15: Inspectable mail operations and delivery recovery

- Offer an account-scoped operations center for sync, downloads, sending, and
  failed background jobs, with progress and appropriate Retry, Sign In, or
  Review Rule actions. Keep it distinct from Plasma Activities/workspaces;
  cancellation is not a promise to roll back completed server changes.
- Preserve queued messages and attachments across interruption. Distinguish
  waiting, submitting, accepted, rejected, and unknown submission outcomes;
  require review before resending an interrupted submission whose acceptance
  cannot be determined. Do not promise exactly-once SMTP delivery.
- Mark the original answered/forwarded and update Sent only after confirmed
  submission acceptance, reporting a failed follow-up update separately rather
  than sending again. Reconcile against stable backend identifiers after
  reconnect.

#### R16: Explainable search and reusable message context

- Combine a scoped query builder, facets, snippets, and saved searches with
  explicit per-source progress, cancellation, partial results, and retry.
  Separate local/index coverage from optional server expansion; reuse existing
  search services rather than adding another index or sync engine.
- Make mail-content indexing, decrypted text, attachment extraction, and search
  history separately controlled where supported. Explain exclusions and stale
  results; do not download missing bodies merely by opening a search view.
- Detect mailing lists from message headers, pin them as saved views, and
  preview destinations before opening list links or composing an unsubscribe
  request. Do not infer consent to contact a list from receiving its mail.
- Provide account-aware Message-ID lookup, related-message navigation, and Show
  in Folder. Ask before widening a lookup to remote folders; handle ambiguous,
  missing, moved, or offline messages without exposing other accounts.
  Coordinate external `mid:` activation with M08.

#### R17: Preview-bound automation and quiet mail notifications

- Extend [R03](#r03-reviewable-rules-reusable-templates-and-optional-feeds) with
  rules derived from searches, explicit order/scope, and previews bound to the
  current rule version before enabling new or changed destructive automation.
  Identify client versus server execution so a message is not processed twice;
  preserve previously approved rules and require review for semantic changes.
- Coalesce mail notifications per account with optional folder overrides.
  Suppress duplicate announcements for already-read mail, old mail moved into
  the inbox, and the conversation being read. Respect quiet/active-window
  settings and sender/subject privacy.
- Keep actions bound to the advertised messages even after selection changes.
  Dismissing an alert must not mark mail read; quiet settings must not hide
  unresolved failures in the operations center.

#### R11: Cross-workflow quality review and acceptance

- Review complete user workflows across feature areas, identify friction at
  their handoffs, and prioritize findings by user impact rather than treating
  each milestone as an isolated feature.
- Keep actions, status, focus, errors, and recovery behavior consistent while
  preserving enough context to explain feature-specific outcomes.
- Exercise integrations together, including unavailable, disabled, and failing
  optional services; record what was tested and what remains unverified.
- Evaluate usability, accessibility, reliability, and resource use with
  representative workloads and reproducible acceptance evidence.

#### R20: Account setup verification and discovery

- Check incoming and outgoing settings (connection, TLS, authentication, and
  folder listing) before saving an account, and name the step that failed so a
  wrong password, an unreachable server, and a missing permission look
  different.
- Show discovered provider settings for review before use. Never silently
  downgrade TLS or authentication; keep authorization failures actionable
  through the Global Accounts flow.
- Report discovered capabilities through the capability record in
  [R19](#r19-capability-gated-server-behavior-and-submission). Verify whether
  the inherited account setup already runs these checks before adding any.

#### R21: Undo for server-changing moves and deletes

- Inherited KMail already has undo-send and an undo/redo manager (`undosend/`,
  `kmundoredomanager`). Audit which move, delete, and flag operations they cover
  before adding anything; do not propose undo for sending.
- Where an uncovered server change is reversible, offer undo only within a
  bounded window and through the same verified server path that made the change.
  Reversal is a new server change, not a rollback of history.
- If the change has already completed or the message has moved again, say so and
  promise no restoration, consistent with R15: cancellation does not roll back
  completed server changes.

#### R22: Outgoing-mail and link safety

- Strip CR and LF from header values before they reach the wire, so user input
  cannot inject headers, and generate Message-IDs that include a host name.
  Check existing KMime handling before adding custom code.
- Remove Bcc recipients from the copy sent on the wire, but keep them in the
  Sent copy and drafts.
- Before opening a link from a message, show its real target. Apply the same
  preview to list and unsubscribe links described in
  [R16](#r16-explainable-search-and-reusable-message-context).
- Create cache and draft files with owner-only permissions (directories 0700,
  files 0600), and remove temporary copies of opened attachments after a day.
  This extends the local-cache guidance in
  [R01](#r01-safe-message-display-and-credential-storage).
- Verify each item against inherited behavior first; KMime, Akonadi, or the
  existing composer may already handle some of them.

#### R23: Sync strategy

- Fetch the last 30 days of headers first so the message list becomes usable
  quickly, then fetch older headers in background batches.
- Send outbox items and user-initiated changes ahead of background fetches.
- Keep background batches cancellable and visible through the operations center
  in [R15](#r15-inspectable-mail-operations-and-delivery-recovery). Under the
  expensive-connection mode in
  [R18](#r18-network-access-state-and-offline-start), use smaller batches.
- Check whether the Akonadi IMAP resource's cache policy can express a header
  window before changing sync behavior. A resource-level change belongs in KDE
  PIM, not in the UI.

The R20–R23 candidates come from reviewed Impresario roadmap items M06.05, M10,
M13.03, and M13.04 (issues #372, #379, #382, #383, and related #373–#375). They
are candidates to verify, not Opus MC requirements.

#### Smaller Impresario candidates

- Session-end draft save (#468): the baseline already saves drafts when the
  composer closes (`SaveDraftJob`). Verify whether session end or a crash path
  also saves.
- Reply grouping without `References` headers (#369): fold into the threading
  work in [R16](#r16-explainable-search-and-reusable-message-context).
- Dark-mode HTML mail with remote content blocked (#370): check against the safe
  display rules in [R01](#r01-safe-message-display-and-credential-storage).
- Background-portal autostart (#371): an M00 desktop-integration item.
- KRunner provider (#354): M08, within the boundaries in
  [R10](#r10-kde-integration-and-future-suite-boundaries).
- Task-manager unread count (#471): M08.
- Mail tabs, off by default (#246, #497): M07, now
  [R26](#r26-optional-mail-tabs-with-safe-placement). The inherited
  `MessageFormatTabBar` switches HTML and plain-text formats; it is not a
  mail-tab feature.
- Password-store credential backend (#533): an optional M00 credential choice.
- Settings schema with tests (#553):
  [R09](#r09-reversible-workspace-customization) and M00.
- Vim-style keys (#437, #438): h/j/k/l navigation is already in M07. Key-hint
  discovery is now in M07's thread and selection bullet
  ([#87](https://github.com/mikepadiernos/opus-mc/issues/87)). Expand, collapse,
  and Select All are inherited; verify before adding them again.

### Milestone carryover assessment

Source milestone numbers below belong to the reviewed reference roadmap;
destinations are Opus MC's existing milestones. **Carry** means adapt useful
workflow requirements, not copy code, completion badges, or entire milestones.
Keep M01–M09 in order after the project's M00 Global foundation. M00 groups
shared prerequisites; it does not import the source's milestone hierarchy.

| Source | Scope             | Decision     | Destination      |
| ------ | ----------------- | ------------ | ---------------- |
| M01    | Qt/KDE baseline   | Adapt gates  | M00, per feature |
| M02    | Shell/accounts    | Split        | M00, M01, M07    |
| M03    | Mail triage       | Carry        | M01              |
| M04    | Read/compose      | Carry        | M01              |
| M05    | Search/index      | Carry        | M01              |
| M06    | Desktop/providers | Split        | M00, M01, M08    |
| M07    | Rules/alerts      | Carry        | M01, M08         |
| M08    | Settings/layouts  | Merge        | M00, M07         |
| M09    | Themes/branding   | Merge        | M07, M09         |
| M10    | Reliability       | Carry gates  | M00, M01, M09    |
| M11    | Release gates     | Carry gates  | M00, M09         |
| M12    | Cloud files       | Adapt subset | M08; M01 handoff |
| M13    | Refinements       | Merge        | M09              |
| M14    | Live Plasma       | Gate claims  | M00, M09         |
| M15    | Microsoft/PIM     | Defer scope  | Provider slices  |

- Prioritize R15 recovery, then R16 search/context, then R17 automation and
  notifications under M01. Treat the R22 header, Bcc, and local-file checks as
  verification gates alongside R15, because they affect correctness and privacy
  rather than adding workflow. R18 network state, R19 capability handling, R20
  account checks, R21 undo, and R23 sync ordering follow under M01 once the
  inherited baseline is audited. Existing navigation, layout, themes, and
  workspace plans already cover much of source M02/M08/M09; refine them rather
  than duplicating their feature lists.
- Carry M12's authorized browse/attach/link/save, permission preview, and
  cancellable transfer flows into optional file-provider handoffs. Do not create
  a second file manager, digital-asset catalog, or synchronization engine; keep
  file browsing/sharing complementary to `opus-fm`.
- Put shared Qt/KDE, account/credential, feature-flag, and test foundations in
  Opus MC's M00. The global Accounts window is separate from Settings and serves
  all enabled feature areas; keep their adapters gated and lazy.
- Apply source M01/M10/M11 quality gates as each feature is delivered, using
  M00's baseline contracts and tooling. Adapt M14's real-session checks into the
  relevant release criteria, not a late milestone that allows unverified desktop
  support claims. Unrelated development may proceed while a capability remains
  explicitly unverified.
- Defer M15's dedicated Microsoft/Exchange/Graph and whole-PIM bundle until
  provider demand, supported KDE backends, application registration, consent,
  and real-account verification justify separate slices. Account discovery,
  capability reporting, and actionable authorization failures are useful now as
  M01 setup requirements. Reuse authorized provider/broker flows; do not copy
  source-app registration IDs without authorization or bypass provider
  restrictions.
- Keep Notes, Tasks, and Workspace in M05, M06, and M07. Source M13's optional
  notes/journal proposals do not establish implemented capabilities or justify
  moving new features into M09.
- Do not transplant Trojitá-specific storage/protocol layers, a parallel search
  index, source-specific theme/backend APIs, or broader platform/dependency
  baselines. Preserve this project's KDE Plasma/Arch-family policy and reuse its
  existing Qt/KDE PIM architecture. The network-behavior candidates that remain
  in scope are in the
  [Trojitá section](#trojitá--network-aware-imap-client-behavior).

### Plasma Impresario boundary

The source distinguishes headless/disposable-server results from pending real
Plasma/provider verification and records draft-attachment, sending, and rule
limitations. Those are warnings to avoid, not behavior to inherit. No source
completion badge proves Opus MC support. Findings and acceptance criteria must
reflect this project's implemented behavior, supported KDE environment, and
documented limitations; consider code reuse only after a separate license and
architecture review.

## Trojitá — network-aware IMAP client behavior

[Trojitá](https://github.com/KDE/trojita) is a Qt IMAP client. Its
[user specification](https://github.com/KDE/trojita/blob/ad1bb0453163298c75993bf9ac31129d9b264006/docs/user-spec.txt)
and
[handbook](https://github.com/KDE/trojita/blob/ad1bb0453163298c75993bf9ac31129d9b264006/docs/index.docbook)
describe network access modes, per-account offline start, capability handling,
and server features for large forwards and threads. The handbook is dated 2013
(version 0.3.92), so treat its behavior as a lead to check against the reviewed
ref, `ad1bb045`, rather than as current behavior. Trojitá is GPL-licensed with
CC-BY-SA documentation; use these sources for ideas only, not for code, artwork,
or text.

### Trojitá recommendations

#### R18: Network access state and offline start

- Offer one explicit network state with online, offline, and
  expensive-connection choices. Offline uses only local data and still lets
  users compose and queue mail. Expensive mode limits header and background
  transfers. A free-access mode may prefetch message bodies. The baseline
  already has a Work Offline action, network-state handling, and a per-account
  offline-on-shutdown option (`akonadi_work_offline`, `OfflineOnShutdown`);
  extend those rather than adding a second state machine. Verify whether the
  expensive and prefetch distinctions exist; a search of `src/` found neither.
- Let each account choose whether to start offline, separately from the global
  state. Show the effective state in the status presentation without implying
  that one indicator proves every account is synchronized.
- Keep queued sends across offline periods, as in
  [R15](#r15-inspectable-mail-operations-and-delivery-recovery). Going offline
  holds submission; it must not discard it.
- If a cache-retention option is added (keep all, keep for N days, or none),
  make the pruning path work and test it before advertising it. The handbook
  says cache pruning is unimplemented in Trojitá, so treat that as a gap to
  avoid.

#### R19: Capability-gated server behavior and submission

- Record each account's advertised IMAP capabilities as per-account data, and
  gate threaded views, server-side threading, and large-forward handling on
  them. The handbook says threaded view depends on voluntary server extensions,
  and describes the BURL extension, which sends a message without downloading it
  first. Verify whether the inherited stack uses server `THREAD` or BURL; a
  search of `src/` found no hits.
- Offer a per-account list of advertised capabilities to ignore, for servers
  that advertise features they do not implement. Report ignored or unavailable
  features in diagnostics rather than hiding them silently. The handbook calls
  this a blacklist.
- Expose view options as M07 settings where the server and folder model support
  them: hide read messages, show only subscribed folders, and a wide or compact
  layout choice. Verify inherited coverage first; a search of `src/` found no
  match for hide-read or subscribed-only folder filtering.
- Watch, but do not design around, two 2013 individual IETF drafts by Trojitá's
  author. `draft-kundrat-imap-submit-02` proposes `UID SUBMIT` with a `SUBMIT`
  capability and result codes; it could inform the submission outcomes in
  [R15](#r15-inspectable-mail-operations-and-delivery-recovery).
  `draft-kundrat-incthread-02` proposes incremental threading. Neither is a
  standard. The server capability lists in Trojitá's `docs/server-capabilities`
  file do not advertise `SUBMIT` or `INCTHREAD`, so verify server support before
  any design work.

### Trojitá boundary

Trojitá's IMAP-only, single-account handbook model, its storage and parser
layers, and its plain-text password storage are not models for this project; see
the carryover notes above. The handbook records unimplemented cache pruning and
plain-text password storage, so avoid both. Its feature claims come from a 2013
handbook and a user specification; verify each against current code before
treating it as a requirement. Any reuse of its code or documentation needs a
separate license and architecture review.

## Plasma Opus File Manager — suite integration

[Plasma Opus](https://github.com/mikepadiernos/plasma-opus) is the companion KDE
file manager (`opus-fm`) and a sibling in the intended Plasma Opus application
suite. Suite membership is decided; the shared workflows remain implementation
work. Its
[interface design](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/philosophy/designs.md)
and
[shared design-system notes](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/integrations/plasma-design-system.md)
record concrete decisions; its
[Nextcloud plan](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/integrations/nextcloud.md)
and
[Plasma Impresario integration plan](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/integrations/plasma-impresario.md)
describe boundaries as well as proposals. Its
[refinement plans](https://github.com/mikepadiernos/plasma-opus/tree/main/docs/refinements)
cover review and acceptance, performance, testing, and staged code-health work.
Relevant examples include
[review and acceptance](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/refinements/00-review-and-acceptance.md),
[performance](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/refinements/05-performance.md),
[testing](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/refinements/06-testing.md),
and the
[code-health refactor plan](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/refinements/07-code-health-refactor-plan.md).

### Plasma Opus File Manager recommendations

#### R09: Reversible workspace customization

- Adapt configurable regions, panels, toolbars, and named layouts to mail
  workflows; preserve user choices as defaults evolve.
- Follow Plasma colors by default. Make overrides previewable, reversible, and
  accessible, with contrast and non-color status cues preserved.

#### R10: KDE integration and future-suite boundaries

The future work here is the integration mechanism, not whether Opus MC belongs
to the suite. Product independence is defined by the
[standalone application contract](scope.md#standalone-application-contract).

- Prefer established KDE services and standard desktop handoffs over private
  cross-app APIs; keep each application's accounts, settings, and data owned by
  that application.
- Treat Nextcloud file access and sharing as optional. Show destination and
  permissions, require review before sharing, and avoid a second sync engine.
  Optional Nextcloud PIM services sync through Akonadi resources, as in the
  [Nextcloud plan](../integrations/nextcloud.md).
- Keep companion applications independently useful. Any shared profiles or
  file-to-mail handoffs need an explicit, documented contract.

#### R12: Evidence-led, behavior-preserving refinement

- Record reproducible startup, first-interactive, settings, and representative
  workflow baselines before setting targets; optimize measured bottlenecks and
  keep hardware-specific timings out of ordinary pass/fail tests.
- Map implemented workflows to automated tests or repeatable manual checks.
  Cover success, cancellation, partial failure, recovery, persistence, and
  cross-feature interactions with isolated fixtures and synthetic data.
- Use a representative accessibility and desktop matrix, and report skipped
  environments, unavailable analysis tools, and residual limitations plainly.
- Refactor in small, behavior-preserving vertical slices with focused tests;
  avoid feature expansion in refactor-only work and keep edge cases traceable to
  tests or manual evidence.

Broader code-health plans remain separately scoped proposals; include only
bounded, evidence-backed maintenance slices in this track when they improve
verified reliability or testability.

#### R13: Activity-linked project context

- Use the Plasma Activity UUID as the shared project context, with independent
  app-owned workspace mappings. The companion's
  [Activity integration](https://github.com/mikepadiernos/plasma-opus/blob/7ffc3d351f64933be60617967cb900ca1e833897/docs/integrations/kde-plasma.md#plasma-activities)
  offers explicit Apply rather than silently restoring on a desktop change.
- Carry this model into optional mail/PIM scopes, selective layout restoration,
  and user-directed project file handoffs. Preserve drafts, sender identity,
  unavailable mappings, and standalone use; never equate Activity membership
  with data access or authorization.
- Follow the
  [workspace integration plan](../integrations/workspace-activities.md) for
  staged delivery, privacy boundaries, and two-app acceptance. Automatic
  companion-folder discovery is not an established public interface.

## Other Qt prototypes

These Qt prototypes answer narrow questions. They are not feature sources and do
not add recommendation IDs. Review each project's license before reusing any
code.

- [Javelin Mail](https://github.com/ripdog/Javelin-Mail) uses a Qt Widgets
  WebEngine viewer with an inline-resource scheme and asynchronous search, so
  the interface stays responsive during a search. Its backend uses JMAP, so only
  the search and resource-handling patterns transfer; see
  [R16](#r16-explainable-search-and-reusable-message-context).
- [Argonaut Emails](https://github.com/jgiannop/argonaut-emails) is a Qt Widgets
  IMAP client that isolates message rendering in its own WebEngine profile. It
  also resolves inline images through a content-ID handler, exposes
  remote-content controls, and ships viewer tests. Compare its message isolation
  with [R01](#r01-safe-message-display-and-credential-storage) and its tests
  with [R12](#r12-evidence-led-behavior-preserving-refinement).
- [LoveLetter](https://github.com/guoyunhe/loveletter) is an early KDE/Qt Quick
  prototype. Its message view is a stub, so it offers no rendering guidance.

## Design cues for this project

- **Customization:** User-controlled layouts, density, shortcuts and optional
  profiles. Respect existing KMail preferences; changes must be reversible, and
  KMail-like choices stay available as [Classic](design.md#classic-naming).
- **Layout:** Adaptable mail regions with optional contextual panels. Preserve
  mail context; do not impose file-manager or mobile layouts.
- **Colors:** Plasma-first defaults and explicit app-level overrides. Maintain
  contrast, high-contrast behavior and non-color status cues.
- **KDE:** Reuse suitable KDE services and standard desktop handoffs. Verify
  availability; optional integrations must fail clearly.
- **Nextcloud:** Optional PIM services and user-directed file and share-link
  workflows, managed locally through KDE PIM. No required account, hidden
  upload, duplicate sync engine or automatic sharing.
- **App suite:** Optional interoperability through documented formats or desktop
  APIs. No hard dependency, private config access or shared-store assumptions.

These are design directions, not implementation commitments. See the
[interface design](design.md), [product scope](scope.md), and
[feature milestones](../ROADMAP.md#feature-milestones) for the current proposal
and its acceptance boundaries.

## Adoption rules

- Compare a reference with inherited KMail behavior before changing or
  duplicating a workflow.
- Prefer user benefit and KDE conventions over feature count or visual parity.
- Deliver the smallest complete workflow first, then add preferences and
  optional integrations as independent slices. Reuse inherited KMail and KDE PIM
  services before proposing new storage, synchronization, or protocols.
- Keep customization scoped and reversible: preserve defaults, account/source
  ownership, persistence, reset behavior, and keyboard/accessibility support.
- Do not copy source code, artwork, screenshots, or product text; review each
  source's license before considering any code reuse.
- Do not document a proposed cue as implemented behavior. Track accepted work on
  the project board and verify it in the supported Plasma environment.
- Keep cloud, calendar, contacts, and companion-app features optional unless a
  separate product decision establishes otherwise. Notes and Tasks integrations
  must also remain optional to core mail.

## Related documentation

[Product scope](scope.md) | [Interface design](design.md) |
[Roadmap](../ROADMAP.md) | [Caveats](../CAVEATS.md) |
[Documentation index](../README.md)
