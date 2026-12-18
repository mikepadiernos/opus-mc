# Plasma Opus Mail Client roadmap

This roadmap defines a proposed sequence for modernizing the KMail-based mail
client. The [issue tracker](https://github.com/mikepadiernos/opus-mc/issues) and
[project board](https://github.com/users/mikepadiernos/projects/5) are the
sources of work status; no milestone below is complete merely because it is
described here.

The product target is an independent Plasma Opus suite application, with its own
shell, feature workflows, identities, and profile. Reusable KDE libraries and
backend services are allowed; another PIM application is not the host. Native
identity/lifecycle migration is cross-cutting work tracked in [#47], not a new
feature milestone or a completed result of installer isolation. See the
[standalone contract](philosophy/scope.md#standalone-application-contract).

> [!IMPORTANT]
>
> The existing KMail code is the starting point. Verify inherited behavior
> before replacing or expanding it. The milestones are feature workstreams, not
> release promises; baseline and release-readiness work belongs in each
> workstream. Inspiration links are workflow references, not feature or code
> cloning specifications; verify each proposal against this project's baseline.

## At a glance

The status below follows each parent issue on the project board as of
2026-12-17. All nine are in Backlog; a board status does not establish feature
verification or release availability.

| Milestone                | Focus        | Board status        | Parent |
| ------------------------ | ------------ | ------------------- | ------ |
| [M01](#m01-mail)         | Mail         | ![Backlog][backlog] | [#4]   |
| [M02](#m02-calendar)     | Calendar     | ![Backlog][backlog] | [#2]   |
| [M03](#m03-contacts)     | Contacts     | ![Backlog][backlog] | [#6]   |
| [M04](#m04-news)         | News         | ![Backlog][backlog] | [#5]   |
| [M05](#m05-notes)        | Notes        | ![Backlog][backlog] | [#27]  |
| [M06](#m06-tasks)        | Tasks        | ![Backlog][backlog] | [#26]  |
| [M07](#m07-workspace)    | Workspace    | ![Backlog][backlog] | [#3]   |
| [M08](#m08-integrations) | Integrations | ![Backlog][backlog] | [#34]  |
| [M09](#m09-refinements)  | Refinements  | ![Backlog][backlog] | [#35]  |

## Contents

[Milestones](#feature-milestones) | [Decisions](#cross-cutting-decisions) |
[Tracking](#tracking) | [Related documentation](#related-documentation)

## Feature milestones

Each milestone links to its parent issue and GitHub milestone, followed by its
scope, tracked work, dependencies, and acceptance criteria. An unchecked item is
not completed or is still in review; check an item only when its board status is
Completed or Merged. A checked item does not by itself establish release
availability or verification.

The linked issues are **planning and baseline work**. The implementation
candidate lists below groom them into testable feature slices; they are not
claims that the features exist or are already committed. Create implementation
issues after the relevant baseline and service capabilities are verified.

For efficient delivery, each track starts by reusing and verifying the inherited
KMail/KDE PIM path, then adds one complete user workflow before optional views,
customization, or external services. Make preferences reversible and scoped to
the feature that owns them. Keep optional services isolated so an unavailable
calendar, provider, or companion app cannot block mail or standalone use.

Implement feature boundaries through the
[Qt model and typed-service plan](development/feature-services.md), tracked in
[#49](https://github.com/mikepadiernos/opus-mc/issues/49). Reuse existing
models, asynchronous jobs, and Akonadi storage/synchronization; deliver one
verified feature workflow at a time rather than introducing a second PIM data
layer.

### M01: Mail

**Project:** [M01 parent issue][#4] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/1)

- **Goal:** Make core mail workflows reliable, understandable, and safe.
- **Scope:** Inventory inherited account, settings, and mail behavior; improve
  account setup, synchronization, offline recovery, navigation, reading,
  composing, sending, search, organization, and privacy. Assess provider and
  protocol support against the existing stack and real services. Deliver Mail as
  an independent application that can coexist with KMail or optionally replace
  it; uninstalling KMail is not a prerequisite or a conflict workaround.
- **Recommended feature cues:**
  - Verify the inherited KMail workflows first; preserve established behavior
    unless the baseline review justifies changing it.
  - Apply
    [R01](philosophy/inspirations.md#r01-safe-message-display-and-credential-storage)
    for safe message display, secret storage, and explicit local-cache behavior.
  - Apply
    [R02](philosophy/inspirations.md#r02-configurable-mail-layout-and-keyboard-workflow)
    for adjustable density, preview, shortcuts, and keyboard navigation.
  - Apply
    [R03](philosophy/inspirations.md#r03-reviewable-rules-reusable-templates-and-optional-feeds)
    for inspectable rules and reusable composition patterns; treat any feed
    reader as a separately verified feature.
  - Use
    [R04](philosophy/inspirations.md#r04-explicit-cross-links-and-a-configurable-daily-overview)
    and
    [R07](philosophy/inspirations.md#r07-configurable-independent-kde-pim-workspaces)
    only for optional contextual links and KDE-native handoffs.
- **Implementation candidate features:**
  - **Independent mail runtime:** use distinct Opus MC executable, desktop,
    activation, service, profile, and agent identities. Resolve shared
    mail-transport D-Bus synchronization and wallet namespace collisions before
    retiring private-bus isolation. Restore Plasma theme, global menu,
    notifications, and wallet integration on the normal desktop session bus.
    Coordinate the cross-cutting runtime migration with [#47].
  - **Optional KMail replacement:** support explicit, non-destructive account
    and settings import and opt-in default-mail selection. Preserve KMail's
    profile, credentials, drafts, and mail; retain rollback and do not require
    removal of independently packaged KDE PIM libraries or Akonadi backends.
  - **Account setup and state:** configure supported accounts and identities;
    show per-account authentication, connection, sync, and offline status.
  - **KDE Online Accounts credentials (optional):** let users explicitly link
    accounts configured in System Settings' Online Accounts KCM through
    [KAccounts](https://invent.kde.org/network/kaccounts-integration) and its
    supported Accounts-SSO/SignOn authentication flows. Reuse authorized
    credentials or OAuth tokens only for verified mail services and scopes; an
    existing desktop login or calendar-only grant is not mail authorization.
    Keep Opus MC identities, mail configuration, and synchronization separately
    owned. Use supported credential APIs rather than copying secrets into
    settings, logs, or workspace exports, and retain manual account setup when
    the integration or provider's mail support is unavailable.
  - **Triage and navigation:** use the default
    [Unified/account accordion hierarchy](philosophy/design.md#primary-column-mail-accordions)
    with Unified pinned first and reorderable accounts below it. Provide unified
    standard-folder roles and custom filtered/global-rule views, with subscribed
    folder trees under each account. Keep account context clear while filtering,
    sorting, marking, moving, and archiving messages with recoverable bulk
    actions.
  - **Miller/Yazi-style mail workflow:** start in the primary unified
    mailbox/accounts column, advance to messages, and press Enter on a message
    to open its thread in the preview. Enter from preview navigation starts a
    reply; Space from unified mailbox/accounts navigation opens a new-mail
    composer, never sends immediately. Preserve account, sender, and selection
    context. Coordinate column focus and backtracking with M07.
  - **Reading and composition:** render conversations safely; preserve drafts
    and attachments; expose queued, sent, and failed send states and recovery.
  - **Attachment/contact navigation:** Right/l from a selected message opens
    available attachments; attachment selection previews in the right pane.
    Space in message-view navigation opens sender/Cc contacts; Enter starts
    addressed composition, or Ctrl+Space marks multiple contacts and Enter
    starts one composer for them. Sending remains explicit. Follow the
    [message-context layout](development/layout.md#message-attachments-and-preview).
  - **Composable threading/grouping:** support email address, topic/subject,
    conversation, date, keywords, rule(s), alphanumeric, and any combination.
    Make criterion order, match logic, and within-group sorting explicit while
    preserving true reply relationships and source identities. Follow the
    [grouping contract](philosophy/design.md#composable-threading-and-grouping).
  - **Search and rules:** make query scope visible; support verified search
    behavior and inspectable, testable organization rules.
  - **Personalization:** expose supported message density, preview placement,
    sorting, shortcuts, and composition preferences without replacing existing
    user settings.
- **Implementation path:** verify existing behavior and storage first; deliver
  account-aware reading, composition, triage, and recovery on the inherited
  stack; then refine search/rules and reversible view preferences. Keep RSS,
  provider expansion, and cross-feature handoffs separately verified.
- **Tracked planning work:**
  - [ ] Establish safe independent Mail operation and KMail coexistence through
        the shared standalone-runtime work [#47]
  - [ ] Inventory inherited KMail account and mail workflows [#9]
  - [ ] Define safe account setup, optional KDE Online Accounts credential
        reuse, synchronization, and outbox recovery [#15]
  - [ ] Define fast triage and recoverable bulk actions [#20]
  - [ ] Evaluate cross-account search and optional mail views [#24]
- **Dependencies:** Establish a reproducible build and compatibility baseline
  before changing data, settings, or identifiers. Native desktop integration
  depends on [#47], including dependency-level transport and credential
  isolation; renaming only Opus MC's application service is insufficient. Online
  Accounts reuse additionally requires available KAccounts providers, verified
  mail authentication support, and accessible desktop account services; ordinary
  mail setup must not require this optional integration.
- **Acceptance:** Existing data and settings remain safe; account and operation
  context is clear; interrupted work recovers; failures and partial results are
  visible; automated and real-environment checks cover supported workflows. The
  planned [column workflow](philosophy/design.md#milleryazi-style-mail-columns)
  supports thread opening, reply, and new composition with the correct account
  context, without sending on Enter or Space or intercepting text entry. Unified
  views retain source-account and folder targets; opening sections or views
  never changes subscriptions or executes rules. Verify installation, mail
  workflows, repeat launches, upgrade, and uninstall with KMail absent,
  installed but closed, and running concurrently, testing both application
  startup orders. Neither client may activate, reconfigure, stop, or overwrite
  the other's services, agents, profiles, or credentials. Verify the global
  menu, active Plasma appearance, notifications, and wallet behavior in a real
  desktop session. Replacement and default-handler choices must be explicit and
  reversible. For Online Accounts, verify consent, correct account/service
  mapping, token refresh, expired/revoked access, removed or disabled accounts,
  locked credential storage, and unavailable providers/services. Preserve drafts
  and queued mail while reauthentication or manual setup is required;
  disconnecting Opus MC must not delete the shared KDE account or alter other
  applications' credentials. These are planned requirements, not current runtime
  guarantees.
- **Tracker:**
  [Mail milestone](https://github.com/mikepadiernos/opus-mc/milestone/1)

### M02: Calendar

**Project:** [M02 parent issue][#2] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/2)

- **Goal:** Provide an integrated, Plasma-native calendar interface and
  dependable event workflows without making calendar services a prerequisite for
  mail.
- **Scope:** Verify existing KDE PIM and Akonadi calendar capabilities, then
  build an optional calendar workspace and compact agenda panel. Support event
  management and mail invitations through verified services, with explicit
  storage, sharing, and synchronization behavior. Coordinate task presentation
  and handoffs with M06; dedicated task capture and lifecycle belong there.
  Deliver enabled calendar workflows inside this app rather than requiring an
  external PIM application's calendar UI.
- **Recommended feature cues:**
  - Use [R08](philosophy/inspirations.md#r08-calendar-agenda-and-mail-handoffs)
    for calendar selection, agenda presentation, quick capture, and explicit
    mail handoffs, subject to verified KDE PIM support.
  - Use
    [R04](philosophy/inspirations.md#r04-explicit-cross-links-and-a-configurable-daily-overview)
    for optional daily context. Keep task creation and lifecycle in M06.
  - Offer inline event editing and an accessible dialog alternative, a compact
    calendar panel, and configurable working hours, time increments, reminders,
    and week start, subject to verified backend capabilities.
  - Support clearly identified local and online calendars, event invitations and
    responses through mail, and `.ics` import where the backend permits. Make
    account ownership and sharing explicit.
  - Define recurrence, time zones, daylight-saving transitions, conflicts,
    offline changes, reminder delivery, permissions, and recovery from
    unavailable services before implementation.
- **Implementation candidate features:**
  - **Calendar sources and views:** select local or online calendars and
    navigate day, week, month, and agenda views with clear ownership.
  - **Event editing:** create, update, and delete events with recurrence,
    time-zone, reminder, and conflict handling.
  - **Invitations and exchange:** handle supported invitations and responses,
    and import/export `.ics` data where the backend permits.
  - **Agenda panel:** show upcoming events and task summaries without making
    calendar availability a dependency of mail or task use.
  - **Calendar preferences:** make calendar visibility, week start, working
    hours, event detail, and reminder defaults configurable where the backend
    persists them.
- **Implementation path:** confirm service/source capabilities; ship a read-only
  calendar and agenda slice; add event edits and invitations; then add
  recurrence, time-zone, offline, and conflict handling with focused tests. Keep
  task lifecycle in M06.
- **Tracked planning work:**
  - [ ] Verify KDE PIM calendar handoffs and capabilities [#11]
  - [ ] Plan the calendar workspace and agenda [#7]
  - [ ] Define agenda and My Day scope alongside the full calendar [#17]
  - [ ] Specify event, time-zone, reminder, and fallback behavior [#23]
- **Dependencies:** Verified account identity and a usable workspace; calendar
  service availability must be handled explicitly.
- **Acceptance:** Users can navigate the calendar and create or edit an event
  with keyboard or pointer, choose an appropriate calendar and detail level, and
  understand where items are stored and shared. Automated and real-Plasma checks
  cover supported views, event changes, invitation handling, recurrence, time
  zones, sync failures, and inaccessible services. M06 covers task lifecycle
  behavior and verifies agenda handoffs; failures never disrupt core mail or
  imply that an unsaved change succeeded.
- **Tracker:**
  [Calendar milestone](https://github.com/mikepadiernos/opus-mc/milestone/2);
  [calendar interface planning](https://github.com/mikepadiernos/opus-mc/issues/7).

### M03: Contacts

**Project:** [M03 parent issue][#6] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/3)

- **Goal:** Provide an accessible address-book experience and make contact
  information available in mail workflows while respecting ownership and
  privacy.
- **Scope:** Verify inherited address completion and KDE address-book
  integration; plan contact browsing, search, editing, import/export, and
  contextual handoffs using existing KDE PIM services where appropriate.
- **Recommended feature cues:**
  - Apply
    [R07](philosophy/inspirations.md#r07-configurable-independent-kde-pim-workspaces)
    to keep address books configurable, KDE-native, and independently usable.
  - Apply
    [R04](philosophy/inspirations.md#r04-explicit-cross-links-and-a-configurable-daily-overview)
    for optional contextual links; preserve source ownership and permissions.
  - Define duplicate handling, contact-to-compose context, and write permissions
    before adding contact-management behavior.
- **Implementation candidate features:**
  - **Address-book navigation:** select a source and identify ownership and
    write permissions.
  - **Contact discovery and editing:** browse, search, view, create, and update
    contacts using supported fields and explicit error reporting.
  - **Import, export, and organization:** support verified vCard operations,
    moving contacts, duplicate resolution, and recoverable failures.
  - **Mail handoffs:** preserve recipient completion and offer authorized
    compose/copy actions without requiring the address book to send mail.
  - **Contact presentation:** offer supported sorting, visible fields, and
    useful source filters without inventing fields the selected address book
    cannot store.
- **Implementation path:** preserve and verify recipient completion; add
  source-aware browse/search/detail; then implement authorized edits, duplicate
  handling, and vCard import/export. Keep mail composition available if contact
  services are absent.
- **Tracked planning work:**
  - [ ] Verify address-book and recipient-completion boundaries [#8]
  - [ ] Plan the address-book experience [#25]
  - [ ] Define contextual contact-panel actions [#16]
  - [ ] Specify duplicate handling, privacy, and contact-write permissions [#22]
- **Dependencies:** Mail composition and identity context must remain reliable;
  contact integration is optional.
- **Acceptance:** Users can browse and search contacts, identify the source
  address book, and explicitly authorize supported edits and transfers. Lookup
  and completion behave predictably; unavailable address books do not block
  composing or sending mail. Verify import/export, permission errors, and
  accessibility before claiming support.
- **Tracker:**
  [Contacts milestone](https://github.com/mikepadiernos/opus-mc/milestone/3);
  [address-book planning](https://github.com/mikepadiernos/opus-mc/issues/25).

### M04: News

**Project:** [M04 parent issue][#5] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/4)

- **Goal:** Preserve and improve supported news-reading workflows as a distinct
  product area.
- **Scope:** Inventory KMail's existing news-account and NNTP behavior before
  proposing changes. Review account setup, subscriptions, article navigation,
  synchronization, and any inherited filtering or threading. Consider other news
  sources only after verifying that the current KDE PIM stack supports them.
- **Recommended feature cues:**
  - Record the inherited KMail news/NNTP feature set and tests as the baseline;
    do not infer support from mail-only inspiration.
  - Apply
    [R03](philosophy/inspirations.md#r03-reviewable-rules-reusable-templates-and-optional-feeds)
    to evaluate optional RSS subscriptions only after documenting inherited NNTP
    behavior; the protocols are distinct.
  - Apply
    [R07](philosophy/inspirations.md#r07-configurable-independent-kde-pim-workspaces)
    to keep news optional and consistent with KDE PIM integration boundaries.
  - Define subscription, article-state, filtering, and offline expectations from
    verified capabilities before expanding the news workflow.
- **Implementation candidate features:**
  - **News account and subscriptions:** verify existing NNTP account setup,
    server/group browsing, subscription state, and supported authentication.
  - **Article reading:** expose article state, threading, search, and filtering
    where supported by the inherited stack.
  - **Reading preferences:** preserve user-selected article sorting, filters,
    and density when supported by the existing news components.
  - **Offline and recovery:** show cache and sync state, preserve user actions,
    and report server or article retrieval failures.
  - **Optional feeds:** scope a separate RSS feature only after the NNTP
    baseline and required backend capabilities are documented.
- **Implementation path:** record current NNTP support and tests; improve
  subscription, article-reading, and offline recovery without changing
  protocols; evaluate RSS only as a later, independently optional feature.
- **Tracked planning work:**
  - [ ] Inventory inherited KMail NNTP and news-account behavior [#10]
  - [ ] Define news subscriptions, article state, and offline expectations [#13]
  - [ ] Research news-reader references after the baseline audit [#18]
- **Dependencies:** Compatibility baseline and reliable account state.
- **Acceptance:** Existing supported news behavior is documented and tested;
  subscription, article, and synchronization state is understandable; no
  unsupported source is advertised as working.
- **Tracker:**
  [News milestone](https://github.com/mikepadiernos/opus-mc/milestone/4)

### M05: Notes

**Project:** [M05 parent issue][#27] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/6)

- **Goal:** Plan an optional, privacy-conscious notes experience that remains
  useful without cloud services and does not become a dependency of core mail.
- **Scope:** Verify inherited KDE PIM note behavior before defining capture,
  editing, attachments, organization, search, and explicit links to mail,
  contacts, or tasks. Keep the note source and storage/synchronization state
  visible.
- **Recommended feature cues:**
  - Apply [R05](philosophy/inspirations.md#r05-searchable-organized-notes) for
    note editing, tags, attachments, and provider-aware storage.
  - Apply
    [R04](philosophy/inspirations.md#r04-explicit-cross-links-and-a-configurable-daily-overview)
    and
    [R10](philosophy/inspirations.md#r10-kde-integration-and-future-suite-boundaries)
    for explicit cross-links and optional, user-directed sync.
- **Implementation candidate features:**
  - **Note capture and editing:** create, update, and delete notes with
    accessible rich-text, image, or attachment support where verified.
  - **Organization and retrieval:** search notes and optionally use tags; make
    cross-links to mail, contacts, or tasks explicit.
  - **Storage and synchronization:** identify local or provider-backed storage,
    surface sync/conflict state, and recover without losing edits.
- **Implementation path:** audit available note stores first; deliver
  independent note capture, editing, and retrieval on a verified store; add
  tags, rich content, and cross-links as separate slices; add provider sync only
  when its ownership and conflict behavior are proven.
- **Tracked planning work:**
  - [ ] Define note capture, editing, and attachments [#29]
  - [ ] Specify note organization, search, tags, and cross-links [#30]
  - [ ] Evaluate note storage, sync providers, and privacy boundaries [#32]
- **Dependencies:** None for independent note use. Mail, contact, and task links
  are optional and must preserve source permissions and context.
- **Acceptance:** Users can create, edit, organize, and find notes; understand
  where each note is stored and whether it is synchronized; and recover from
  storage or sync errors without losing work. Any provider and attachment
  behavior is verified before support is claimed.
- **Tracker:**
  [Notes milestone](https://github.com/mikepadiernos/opus-mc/milestone/6)

### M06: Tasks

**Project:** [M06 parent issue][#26] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/7)

- **Goal:** Plan an optional task experience integrated with mail and calendar
  while remaining useful when either service is unavailable.
- **Scope:** Audit inherited KMail and KDE PIM task behavior, then define task
  capture, lifecycle, list and optional Kanban views, reminders, agenda
  presentation, and explicit mail handoffs. Avoid duplicating an existing KDE
  PIM store, but own the task UI and lifecycle rather than delegating them to a
  separate application.
- **Recommended feature cues:**
  - Apply
    [R06](philosophy/inspirations.md#r06-actionable-task-lists-and-reminders)
    for task lists, quick entry, due dates, tags, reminders, and agenda context.
  - Apply
    [R08](philosophy/inspirations.md#r08-calendar-agenda-and-mail-handoffs) for
    verified to-do list, agenda, and mail handoff behavior.
  - Apply
    [R04](philosophy/inspirations.md#r04-explicit-cross-links-and-a-configurable-daily-overview)
    for optional links while keeping source ownership visible.
  - Coordinate task visibility in Calendar (M02) and workspace entry points
    (M07), while keeping task creation and completion scoped here.
- **Implementation candidate features:**
  - **Task lists and lifecycle:** create, edit, complete, reopen, and remove
    tasks while showing list ownership and state.
  - **Task views:** retain a list view and evaluate an optional Kanban board
    with user-selectable status columns; the board must not be the only way to
    access or update tasks.
  - **Planning details:** support due dates, priority, tags, and reminders only
    where verified services can persist and deliver them.
  - **Capture and handoff:** provide quick entry and an explicit message-to-task
    action that retains source context.
  - **Agenda and sync:** show tasks alongside calendar items when available;
    make offline changes, conflicts, and sync failures visible.
  - **Task customization:** allow users to choose list or Kanban presentation
    and configure useful status columns without creating a second task model.
- **Implementation path:** verify an existing to-do store; ship list-based
  capture and lifecycle first; add Kanban as an alternate view of the same
  tasks; add reminders and mail/calendar handoffs only where supported.
- **Tracked planning work:**
  - [ ] Audit inherited KDE PIM task capabilities [#31]
  - [ ] Define task capture, lifecycle, reminders, and agenda views [#28]
  - [ ] Specify mail-to-task handoffs and task storage/synchronization [#33]
- **Dependencies:** No mandatory dependency on M01 or M02. Mail linking and
  calendar/agenda presentation are optional integrations and must fail
  independently.
- **Acceptance:** Users can create, update, complete, organize, and find tasks
  in the list view and, if implemented, the optional Kanban view; understand
  their list, source, due date, and reminder state; and see explicit errors for
  unavailable storage or sync. Mail handoffs and agenda views are verified
  without making either mail or calendar unavailable when tasks fail.
- **Tracker:**
  [Tasks milestone](https://github.com/mikepadiernos/opus-mc/milestone/7)

### M07: Workspace

**Project:** [M07 parent issue][#3] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/5)

- **Goal:** Deliver a clear, customizable Plasma-native shell for mail and
  optional feature integrations.
- **Scope:** Improve account and folder navigation, visible account context,
  message-list and reader layouts, keyboard flow, themes, accessibility, and
  persistent settings. Evaluate optional tabs, contextual panels, saved
  workspaces, feature entry points, and a daily overview without coupling them
  to core mail.
- **Recommended feature cues:**
  - Apply
    [R02](philosophy/inspirations.md#r02-configurable-mail-layout-and-keyboard-workflow)
    and [R09](philosophy/inspirations.md#r09-reversible-workspace-customization)
    for user-controlled layouts, panels, density, and keyboard workflows.
  - Apply
    [R07](philosophy/inspirations.md#r07-configurable-independent-kde-pim-workspaces)
    and
    [R10](philosophy/inspirations.md#r10-kde-integration-and-future-suite-boundaries)
    for independent feature areas, standard KDE handoffs, and explicit
    integration boundaries.
  - Apply
    [R04](philosophy/inspirations.md#r04-explicit-cross-links-and-a-configurable-daily-overview)
    only to evaluate an optional daily overview.
  - Apply [R13](philosophy/inspirations.md#r13-activity-linked-project-context)
    for Activity-linked, app-owned workspace context and selective restoration.
- **Implementation candidate features:**
  - **Workspace layout:** configure navigation, message list, reader, and
    optional panels; save and restore layouts without losing selection context.
  - **Movable/editable main toolbar:** default to the left, with top, bottom,
    left, and right docking. Support adding/removing/reordering available action
    buttons, separators/spacers, keyboard-accessible configuration, locking,
    restore defaults, and persistent orientation/placement. Reuse KDE's existing
    toolbar editor and action registry; follow the
    [toolbar contract](development/layout.md#movable-editable-toolbar).
  - **Primary-column accordions:** keep Unified first, with independently
    expandable and reorderable account sections below it. Enter on a selected
    header expands or collapses its folders without changing the current mail
    scope. Provide keyboard and pointer reordering and persist account order and
    expansion; M01 owns unified folder roles, custom views, and subscribed
    folder scope. Follow the
    [accordion contract](philosophy/design.md#primary-column-mail-accordions).
  - **Miller/Yazi-style column navigation:** implement primary unified
    mailbox/accounts > messages > thread/message preview, with Right advancing
    and Left returning while preserving selection. Left from the primary column
    opens the feature selector; Up/Down chooses a feature. Scope
    Enter-to-open-thread, Enter-to-reply, and Space-to-compose to their owning
    panes; M01 owns the mail actions. See the
    [column contract](philosophy/design.md#milleryazi-style-mail-columns).
  - **Appearance and input:** follow Plasma defaults and support accessible
    density, keyboard-first/Vim-like h/j/k/l navigation alongside arrow keys,
    remappable shortcuts, focus, scaling, and reversible preferences. Scope
    character bindings to navigation without intercepting text entry or
    overriding saved bindings; follow the
    [keyboard contract](development/layout.md#keyboard-workflow).
  - **Feature entry points:** expose optional calendar, contacts, news, notes,
    and tasks without coupling their availability to mail.
  - **Integration boundaries:** use documented desktop handoffs; require review
    for file sharing and never access another application's private data.
  - **Customization and restoration:** keep pane visibility, sizing, density,
    shortcuts, theme overrides, and saved layouts user-controlled, reversible,
    and migratable from inherited preferences.
  - **Project context:** retain mail/PIM collection references, search scopes,
    task list/Kanban choice, and appearance in local workspaces. Define
    selective apply/cancel and independent-window behavior before the
    [optional Activity adapter](integrations/workspace-activities.md); never
    retarget existing drafts or treat a workspace as an access boundary.
- **Implementation path:** adapt the existing KMail shell and establish the
  pane/action contract; add reversible layout and appearance settings; then add
  saved workspaces and optional panels without moving feature ownership into the
  shell. Establish local context and restoration contracts before desktop
  Activity associations or cross-app handoffs.
- **Tracked planning work:**
  - [ ] Define a configurable Plasma mail workspace shell and panel model [#12]
  - [ ] Specify saved workspaces, selective project-context restoration, and
        optional tabs/panels [#14]
  - [ ] Specify workspace accessibility, theme, and restoration checks [#19]
- **Dependencies:** Start from the inherited KMail interface and preserve
  existing settings; integrate Calendar, Contacts, News, Notes, and Tasks only
  when their corresponding capabilities are verified.
- **Acceptance:** Users can identify context and navigate essential workflows
  accessibly; chosen layouts persist across restart; optional integrations
  remain understandable when unavailable. Column navigation preserves context,
  returns focus predictably, exposes the feature selector from the primary
  column, and leaves text editing and embedded message controls unaffected.
  Accounts cannot move above Unified; header activation and folder selection
  remain distinct, and restoring order never changes mail or sender identities.
- **Tracker:**
  [Workspace milestone](https://github.com/mikepadiernos/opus-mc/milestone/5)

### M08: Integrations

**Project:** [M08 parent issue][#34] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/9)

- **Goal:** Provide optional, dependable handoffs to KDE desktop services,
  providers, files, and documented companion-app workflows.
- **Scope:** Inventory supported services and define discovery, ownership,
  permissions, user consent, error handling, and safe fallback behavior. Keep
  integrations optional; do not duplicate a sync engine or share private
  application data.
- **Recommended feature cues:**
  - Apply
    [R07](philosophy/inspirations.md#r07-configurable-independent-kde-pim-workspaces)
    for configurable KDE-native services and independent feature areas.
  - Apply
    [R10](philosophy/inspirations.md#r10-kde-integration-and-future-suite-boundaries)
    for standard desktop handoffs, reviewed file sharing, and suite contracts.
  - Apply
    [R04](philosophy/inspirations.md#r04-explicit-cross-links-and-a-configurable-daily-overview)
    for explicit cross-feature context.
  - Apply [R13](philosophy/inspirations.md#r13-activity-linked-project-context)
    for shared desktop Activity context without a shared workspace database.
- **Implementation candidate features:**
  - **KDE handoffs:** discover and use verified desktop services, file/URL
    handlers, notifications, and account context.
  - **Default application selection:** provide opt-in, per-user email-handler
    registration with previous-choice restoration and safe repeated activation.
    Add calendar, contact, and other default choices only when the corresponding
    feature handlers are implemented and verified; never claim unsupported
    formats or change preferences during ordinary installs.
  - **Optional file access and sharing:** select files or destinations, show
    permissions, and require review before upload or link creation.
  - **Companion interoperability:** define versioned, validated data contracts
    for any shared profiles or file-to-mail actions; do not access private
    stores or configuration.
  - **Native suite runtime:** establish an app-owned startup path, public
    identity, profile, agents, and package boundaries. Retire temporary
    private-bus isolation only after normal desktop-session operation and
    coexistence are safe; shared libraries do not imply a shared app host.
  - **Activity-linked projects:** use optional, app-owned Activity-to-workspace
    mappings with Apply/Dismiss, manual apply, selective restoration, and
    preserved unavailable targets. Add explicit project attach/save/reveal
    handoffs; defer automatic folder discovery until a public contract exists.
- **Implementation path:** inventory KDE services and their availability;
  implement standard, user-initiated handoffs with explicit permission and
  failure states; add file sharing and companion contracts as optional,
  separately tested integrations. Deliver Activity associations after M07
  restoration, then project file handoffs; verify each app independently before
  two-app acceptance.
- **Tracked planning work:**
  - [ ] Inventory supported KDE desktop and service handoffs [#38]
  - [ ] Specify optional file-provider access and sharing boundaries [#41]
  - [ ] Define Activity-linked workspace integration and companion file handoff
        contracts [#39]
  - [ ] Establish native standalone identity and suite runtime [#47]
  - [ ] Deliver opt-in default-handler selection and restoration [#48]
- **Dependencies:** Integrations may depend on the relevant feature area but
  must not block core mail or degrade unrelated features. Live desktop/suite
  acceptance requires native session access and verified identity isolation;
  planner tests alone cannot establish that boundary.
- **Acceptance:** Every integration identifies its source, destination,
  permissions, and availability. User consent precedes data transfer; failures
  are explicit and a useful fallback remains available. Activity changes never
  silently switch workspaces, alter existing draft identities, send, upload, or
  report mail history; missing services retain mappings and current work.
- **Tracker:**
  [Integrations milestone](https://github.com/mikepadiernos/opus-mc/milestone/9)

### M09: Refinements

**Project:** [M09 parent issue][#35] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/8)

- **Goal:** Improve verified features through measurable quality, accessibility,
  performance, consistency, and release-readiness work.
- **Scope:** Refine existing feature slices only; this milestone is not a
  catch-all for new, unscoped capabilities. Measure baselines before setting
  performance or reliability targets.
- **Recommended feature cues:**
  - Apply
    [R01](philosophy/inspirations.md#r01-safe-message-display-and-credential-storage)
    for clear safety states and recoverable operations.
  - Apply
    [R02](philosophy/inspirations.md#r02-configurable-mail-layout-and-keyboard-workflow)
    and [R09](philosophy/inspirations.md#r09-reversible-workspace-customization)
    for accessible, consistent interaction and reversible preferences.
  - Apply
    [R11](philosophy/inspirations.md#r11-cross-workflow-quality-review-and-acceptance)
    to review end-to-end handoffs, optional-service failures, and acceptance
    evidence across feature areas.
  - Apply
    [R12](philosophy/inspirations.md#r12-evidence-led-behavior-preserving-refinement)
    for measured baselines, traceable test coverage, and low-risk refactoring.
- **Implementation candidate features:**
  - **Accessibility and localization:** verify keyboard/focus, assistive
    technology, contrast, scaling, reduced motion, right-to-left layouts, and
    translated long strings across representative layouts and supported desktop
    environments.
  - **End-to-end workflow quality:** review cross-feature handoffs, rank
    friction by impact, align shared action/status/error patterns, and verify
    optional integrations when unavailable or failing. Cover Activity/project
    restoration, independent windows, stale offers, missing sources, and
    companion absence using the
    [suite acceptance plan](integrations/workspace-activities.md#delivery-and-verification).
  - **Performance and reliability:** record reproducible startup, first
    interactive, settings, navigation, search, sync, recovery, and resource-use
    baselines on representative data; optimize only measured bottlenecks.
  - **Test and evidence coverage:** map implemented workflows to automated or
    repeatable manual checks for success, cancellation, partial failure,
    recovery, persistence, and cross-feature interaction using isolated fixtures
    and synthetic data. Provide opt-in local protocol servers for repeatable
    IMAP/SMTP and future KDE PIM integration checks [#43].
  - **Behavior-preserving code health:** consider bounded maintenance slices
    only when tied to verified reliability or testability risks; use focused
    regression tests, keep edge cases traceable, and scope broader refactors
    separately from feature work.
  - **Release readiness:** document verified limitations and require relevant
    automated and real-Plasma checks before support claims; report unavailable
    tools and untested environments rather than implying full coverage.
- **Implementation path:** map the existing workflows and environments; record
  baseline evidence; prioritize measurable accessibility, reliability, and
  performance gaps; then close regressions and document remaining limitations.
- **Tracked planning work:**
  - [ ] Define accessibility and localization acceptance criteria [#40]
  - [ ] Establish performance and reliability baselines [#36]
  - [ ] Specify cross-feature polish, regression, and release gates [#37]
  - [ ] Plan behavior-preserving code-health refinements [#42]
  - [ ] Add local container-backed integration test services [#43]
- **Dependencies:** Refine a feature only after its behavior and baseline are
  understood; target thresholds follow measurement.
- **Acceptance:** Criteria are measurable, regression checks cover prior
  behavior, and no refinement degrades supported workflows. Thresholds and
  release gates are recorded before claiming completion. The release matrix
  includes clean installation without other PIM applications and coexistence
  with them, plus normal-session suite workflows after identity migration.
- **Tracker:**
  [Refinements milestone](https://github.com/mikepadiernos/opus-mc/milestone/8)

## Cross-cutting decisions

- Which existing identifiers must remain stable, and which require migration?
- Which protocols, providers, and optional integrations can be validated without
  reducing the inherited KMail experience?
- Which changes belong in this fork versus upstream fixes or existing KDE PIM
  services?
- What real Plasma sessions, providers, and data migration scenarios are
  required before release claims are made?

## Related documentation

[Product scope](philosophy/scope.md) |
[Inspirations](philosophy/inspirations.md) |
[Interface design](philosophy/design.md) | [Pending tasks](TODO.md) |
[Caveats](CAVEATS.md) | [Testing](testing/README.md)

## Tracking

The [project board](https://github.com/users/mikepadiernos/projects/5) owns work
status; the parent issues link the scoped sub-issues. Add each new
implementation issue to its milestone and board before adding it to a checklist.
Record unresolved verification and limitations in [pending tasks](TODO.md) and
[caveats](CAVEATS.md).

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[#2]: https://github.com/mikepadiernos/opus-mc/issues/2
[#3]: https://github.com/mikepadiernos/opus-mc/issues/3
[#4]: https://github.com/mikepadiernos/opus-mc/issues/4
[#5]: https://github.com/mikepadiernos/opus-mc/issues/5
[#6]: https://github.com/mikepadiernos/opus-mc/issues/6
[#7]: https://github.com/mikepadiernos/opus-mc/issues/7
[#8]: https://github.com/mikepadiernos/opus-mc/issues/8
[#9]: https://github.com/mikepadiernos/opus-mc/issues/9
[#10]: https://github.com/mikepadiernos/opus-mc/issues/10
[#11]: https://github.com/mikepadiernos/opus-mc/issues/11
[#12]: https://github.com/mikepadiernos/opus-mc/issues/12
[#13]: https://github.com/mikepadiernos/opus-mc/issues/13
[#14]: https://github.com/mikepadiernos/opus-mc/issues/14
[#15]: https://github.com/mikepadiernos/opus-mc/issues/15
[#16]: https://github.com/mikepadiernos/opus-mc/issues/16
[#17]: https://github.com/mikepadiernos/opus-mc/issues/17
[#18]: https://github.com/mikepadiernos/opus-mc/issues/18
[#19]: https://github.com/mikepadiernos/opus-mc/issues/19
[#20]: https://github.com/mikepadiernos/opus-mc/issues/20
[#22]: https://github.com/mikepadiernos/opus-mc/issues/22
[#23]: https://github.com/mikepadiernos/opus-mc/issues/23
[#24]: https://github.com/mikepadiernos/opus-mc/issues/24
[#25]: https://github.com/mikepadiernos/opus-mc/issues/25
[#26]: https://github.com/mikepadiernos/opus-mc/issues/26
[#27]: https://github.com/mikepadiernos/opus-mc/issues/27
[#28]: https://github.com/mikepadiernos/opus-mc/issues/28
[#29]: https://github.com/mikepadiernos/opus-mc/issues/29
[#30]: https://github.com/mikepadiernos/opus-mc/issues/30
[#31]: https://github.com/mikepadiernos/opus-mc/issues/31
[#32]: https://github.com/mikepadiernos/opus-mc/issues/32
[#33]: https://github.com/mikepadiernos/opus-mc/issues/33
[#34]: https://github.com/mikepadiernos/opus-mc/issues/34
[#35]: https://github.com/mikepadiernos/opus-mc/issues/35
[#36]: https://github.com/mikepadiernos/opus-mc/issues/36
[#37]: https://github.com/mikepadiernos/opus-mc/issues/37
[#38]: https://github.com/mikepadiernos/opus-mc/issues/38
[#39]: https://github.com/mikepadiernos/opus-mc/issues/39
[#40]: https://github.com/mikepadiernos/opus-mc/issues/40
[#41]: https://github.com/mikepadiernos/opus-mc/issues/41
[#47]: https://github.com/mikepadiernos/opus-mc/issues/47
[#48]: https://github.com/mikepadiernos/opus-mc/issues/48
