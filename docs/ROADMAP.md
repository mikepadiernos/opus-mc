# Plasma Opus Mail Client

## Roadmap

This roadmap defines a proposed sequence for modernizing the KMail-based mail
client. The [issue tracker](https://github.com/mikepadiernos/opus-mc/issues) and
[project board](https://github.com/users/mikepadiernos/projects/5) are the
sources of work status; no milestone below is complete merely because it is
described here.

The product target is an independent Plasma Opus suite application, with its own
shell, feature workflows, identities, and profile. Reusable KDE libraries and
backend services are allowed; another PIM application is not the host. Native
identity/lifecycle migration is foundation work in M00, tracked in [#47], not a
completed result of installer isolation. See the
[standalone contract](philosophy/scope.md#standalone-application-contract).

> [!IMPORTANT]
>
> The existing KMail code is the starting point. Verify inherited behavior
> before replacing or expanding it. The milestones are feature workstreams, not
> release promises; baseline and release-readiness work belongs in each
> workstream. Inspiration links are workflow references, not feature or code
> cloning specifications; verify each proposal against this project's baseline.

### At a glance

The status below follows each parent issue on the project board as of
2026-12-18. M00 precedes the existing M01–M09; all ten parent issues are in
Backlog. A board status does not establish feature verification or release
availability.

| Milestone                | Focus        | Board status        | Parent |
| ------------------------ | ------------ | ------------------- | ------ |
| [M00](#m00-global)       | Global       | ![Backlog][backlog] | [#58]  |
| [M01](#m01-mail)         | Mail         | ![Backlog][backlog] | [#4]   |
| [M02](#m02-calendar)     | Calendar     | ![Backlog][backlog] | [#2]   |
| [M03](#m03-contacts)     | Contacts     | ![Backlog][backlog] | [#6]   |
| [M04](#m04-news)         | News         | ![Backlog][backlog] | [#5]   |
| [M05](#m05-notes)        | Notes        | ![Backlog][backlog] | [#27]  |
| [M06](#m06-tasks)        | Tasks        | ![Backlog][backlog] | [#26]  |
| [M07](#m07-workspace)    | Workspace    | ![Backlog][backlog] | [#3]   |
| [M08](#m08-integrations) | Integrations | ![Backlog][backlog] | [#34]  |
| [M09](#m09-refinements)  | Refinements  | ![Backlog][backlog] | [#35]  |

### Contents

[Milestones](#feature-milestones) | [Decisions](#cross-cutting-decisions) |
[Tracking](#tracking) | [Related documentation](#related-documentation)

### Feature milestones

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

#### M00: Global

**Project:** [M00 parent issue][#58] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/10)

- **Goal:** Establish reusable application foundations before Mail and the other
  feature workflows without renumbering M01–M09.
- **Scope:** Own independent runtime/installation, core shell/action and
  feature-activation contracts, shared accounts and authorization, typed service
  boundaries, common asynchronous status/error patterns, accessibility and
  localization rules, reproducible baselines, and isolated test tooling.
- **Implementation candidate features:**
  - **Native application foundation:** own executable, package, desktop,
    activation, D-Bus, profile, and agent identities. Resolve shared transport
    and credential namespace collisions; verify normal-session theme, global
    menu, notifications, and wallet before retiring private-session rollback.
    Preserve safe KMail coexistence and independently packaged KDE PIM backends.
  - **Shared shell and feature flags:** define the feature registry, action and
    focus contracts, build/runtime availability, and capability checks. Keep
    Mail and essential Global services available; new optional Calendar,
    Contacts workspace, News, Notes, Tasks, saved-workspace extensions, and
    external integrations default off. Gate their feature-only dependencies,
    adapters, UI, handlers, and startup jobs, not just their visible controls.
    Preserve shipped mail views, recipient completion, and core shell behavior.
  - **Global Accounts window:** provide a dedicated app-owned manager outside
    Settings, reachable through a global Accounts action and feature setup.
    Reuse one stable account model across features, with explicit service
    bindings, capabilities, authorization, state, and recovery; retain
    feature-specific identities, collections, and sync semantics.
  - **Shared credential access:** support explicit manual setup and optional KDE
    Online Accounts/KAccounts linking using authorized provider/broker APIs.
    Require service-specific consent; do not infer mail access from a calendar
    grant. Store credential references, not secrets, in settings/workspaces;
    preserve namespaced wallet access, manual fallback, and other apps'
    accounts.
  - **Shared service and operation contracts:** reuse Qt/KDE/Akonadi models,
    asynchronous jobs, stable account/item IDs, capability checks, and typed
    failure/cancellation semantics. Feature adapters remain gated and lazy; each
    milestone implements its domain behavior rather than adding another queue,
    index, database, or synchronization engine.
  - **Installation and activation plumbing:** retain safe install/upgrade/
    uninstall and opt-in per-user default-handler selection/restoration.
    Register only enabled, implemented handlers; future format support belongs
    to its feature milestone, not a default-handler checkbox.
  - **Baseline design and verification:** establish shared accessibility,
    localization, failure/status conventions, reproducible performance and
    reliability measurements, and opt-in synthetic protocol fixtures. Feature
    acceptance and M09 refinements consume these foundations.
- **Implementation path:** verify the inherited baseline; establish native
  ownership and minimal shared contracts; deliver flags and Accounts with the
  first real Mail integration. Extend only as another enabled feature needs it;
  M00 does not require implementing every future provider before Mail.
- **Tracked planning and delivery work:**
  - [ ] Establish native identity and suite runtime [#47]
  - [ ] Preserve safe source installation and KMail coexistence [#45]
  - [ ] Maintain opt-in default-handler selection/restoration [#48]
  - [ ] Define shared feature flags and capability-gated foundations [#59]
  - [ ] Add the global Accounts manager separate from Settings [#57]
  - [ ] Define Qt model and typed-service boundaries [#49]
  - [ ] Define shared accessibility/localization criteria [#40]
  - [ ] Establish performance/reliability baselines [#36]
  - [ ] Provide opt-in local integration test infrastructure [#43]
- **Dependencies:** Reuse the supported Plasma/Arch-family baseline and the
  existing explicit cross-platform opt-in; domain feature flags do not expand
  platform support. Optional KAccounts/providers must not block manual setup.
- **Acceptance:** Verify Mail-only and representative enabled combinations,
  compiled-out features, unavailable services, and dirty-state
  disable/re-enable. Disabled features must not register handlers, request
  scopes, or start feature-only jobs when the app or Accounts window opens.
  Preserve bindings, pending writes, drafts, and other clients'
  data/credentials. Verify partial service authorization and recovery without
  disabling unrelated features. Cover clean installation and KMail
  absent/closed/concurrent startup orders, upgrade/uninstall, real-Plasma
  integration, and explicit default restoration; existing delivered slices do
  not establish unfinished acceptance. See the
  [Global foundation and account contracts](development/feature-services.md#global-foundations-m00).

#### M01: Mail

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
  - Apply
    [R15](philosophy/inspirations.md#r15-inspectable-mail-operations-and-delivery-recovery),
    [R16](philosophy/inspirations.md#r16-explainable-search-and-reusable-message-context),
    and
    [R17](philosophy/inspirations.md#r17-preview-bound-automation-and-quiet-mail-notifications)
    for actionable mail operations, explainable search/context, and safe
    automation without duplicating existing backend services.
  - Apply
    [R18](philosophy/inspirations.md#r18-network-access-state-and-offline-start)
    and
    [R23](philosophy/inspirations.md#r23-sync-strategy)
    for network state and sync ordering, and
    [R19](philosophy/inspirations.md#r19-capability-gated-server-behavior-and-submission)
    for capability-gated server behavior, after verifying the inherited baseline.
    Apply
    [R20](philosophy/inspirations.md#r20-account-setup-verification-and-discovery),
    [R21](philosophy/inspirations.md#r21-undo-for-server-changing-moves-and-deletes),
    and
    [R22](philosophy/inspirations.md#r22-outgoing-mail-and-link-safety)
    for account checks, undo for server changes, and outgoing-mail safety.
- **Implementation candidate features:**
  - **Independent Mail operation:** consume M00's native runtime and verify
    account-aware mail workflows under clean and KMail-coexistence conditions.
    Runtime identity, packaging, and shared credential infrastructure are owned
    by M00, not duplicated in this milestone.
  - **Optional KMail replacement:** support explicit, non-destructive account
    and settings import and opt-in default-mail selection. Preserve KMail's
    profile, credentials, drafts, and mail; retain rollback and do not require
    removal of independently packaged KDE PIM libraries or Akonadi backends.
  - **Mail account setup and state:** use the Global Accounts manager for
    account selection and authorization; own mail sender identities, folders,
    transports, authentication requirements, sync, and offline status. Explain
    discovered provider capabilities, supported authentication, and
    administrative restrictions. Clearly identify unavailable operations; never
    silently downgrade authentication or copy another app's registration without
    authorization. Supported provider/broker flows remain reusable.
  - **Mail authorization:** consume M00's optional KDE Online Accounts linking
    only for verified mail services/scopes. A desktop login or calendar grant is
    not mail authorization. Keep mail configuration and synchronization
    domain-owned and preserve manual setup through the shared manager.
  - **Triage and navigation:** use the default
    [Unified/account accordion hierarchy](philosophy/design.md#primary-column-mail-accordions)
    with Unified pinned first, Snoozed second, optional Local third, and
    reorderable accounts afterward. Keep the saved switch back to the classic
    tree. Provide unified standard-folder roles and custom filtered/global-rule
    views, with subscribed folder trees under each account. Keep account context
    clear while filtering, sorting, marking, moving, and archiving messages with
    recoverable bulk actions.
  - **Miller/Yazi-style mail workflow:** start in the primary unified
    mailbox/accounts column, advance to messages, and press Enter on a message
    to open its thread in the preview. Enter from preview navigation starts a
    reply; Space from unified mailbox/accounts navigation opens a new-mail
    composer, never sends immediately. Preserve account, sender, and selection
    context. Coordinate column focus and backtracking with M07.
  - **Reading and composition:** render conversations safely; preserve drafts
    and attachments; expose queued, sent, and failed send states and recovery.
    Persist queue state through restart and distinguish rejected submissions
    from unknown submission outcomes. Require review before an ambiguous resend;
    do not create a Sent copy or answered/forwarded state before acceptance. A
    failed Sent/flag update after acceptance must not resend the message.
    Verify that session end and crash paths save drafts too; the inherited
    `SaveDraftJob` runs when the composer closes. See [#87] and
    [smaller Impresario candidates](philosophy/inspirations.md#smaller-impresario-candidates).
  - **Mail operations center:** expose account-scoped sync, download, send, and
    rule jobs with progress, partial results, and actionable Retry, Sign In, or
    Review Rule states. Preserve unresolved failures across view changes and
    distinguish cancellation from rollback. This is operation history, not a
    Plasma Activity or workspace selector.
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
  - **Search and saved views:** make query scope visible; use verified backend
    queries with a query builder, facets, snippets, and saved searches with
    per-source progress and retry. Show local/index coverage versus server
    expansion; make history, decrypted text, and attachment indexing explicit
    opt-ins where available, and never fetch uncached bodies solely because a
    search view opens.
  - **Mailing-list and message context:** derive list views from verified
    headers, save their scoped queries, and preview destinations before
    user-approved list actions. Offer account-aware Message-ID lookup, related
    messages, and Show in Folder; ask before remote scope expansion and explain
    missing, ambiguous, or offline targets. M08 owns external handler exposure.
  - **Preview-bound automation:** derive rules from searches, expose order and
    account/folder scope, and bind previews to the current rule version before
    enabling new or changed destructive automation. Explain local versus server
    execution, preserve approved rules, and report partial results.
  - **Quiet, actionable notifications:** coalesce per-account announcements with
    optional folder overrides, focus/quiet settings, and sender/subject privacy.
    Avoid announcing already-read mail, old mail moved into the inbox, or the
    open conversation. Bind actions to the announced messages; dismissal must
    not mark them read or conceal failures in the operations center.
  - **Personalization:** expose supported message density, preview placement,
    sorting, shortcuts, and composition preferences without replacing existing
    user settings.
- **Implementation path:** verify existing behavior and storage first; deliver
  account-aware reading, composition, triage, and recovery on the inherited
  stack; establish operations visibility and durable send recovery before
  expanding search/context, then preview-bound automation and notifications.
  Refine reversible view preferences alongside their owning workflows. Keep RSS,
  provider-specific protocol expansion, and cross-feature handoffs separately
  verified; do not add another queue, index, or sync engine.
- **Tracked planning work:**
  - [x] Deliver the reversible accordion folder presentation [#56]
  - [ ] Inventory inherited KMail account and mail workflows [#9]
  - [ ] Define mail-specific setup via Global Accounts, operations visibility,
        and durable outbox recovery [#15]
  - [ ] Define recoverable triage, preview-bound automation, and account-aware
        notification actions [#20]
  - [ ] Evaluate scoped/faceted search, mailing-list views, and reusable message
        context [#24]
- **Dependencies:** M00 owns runtime identity [#47], flags [#59], the account
  manager [#57], and service contracts [#49]. Verify mail-specific providers,
  authentication scopes, and backend capabilities independently; ordinary setup
  must not require optional Online Accounts support.
- **Acceptance:** Existing data and settings remain safe; account and operation
  context is clear; interrupted work recovers; failures and partial results are
  visible; automated and real-environment checks cover supported workflows. The
  planned [column workflow](philosophy/design.md#milleryazi-style-mail-columns)
  supports thread opening, reply, and new composition with the correct account
  context, without sending on Enter or Space or intercepting text entry. Unified
  views retain source-account and folder targets; opening sections or views
  never changes subscriptions or executes rules. Use M00's clean/coexistence,
  installation, and real-desktop gates; verify Mail on that foundation without
  cross-client data, identity, or credential changes. Mail import and
  default-handler choices remain explicit and reversible. Verify Mail-specific
  consent, account/service mapping, token refresh/revocation, unavailable
  providers, and reauthentication while preserving drafts and queued mail.
  Shared account removal/credential safety belongs to M00. These are planned
  requirements, not current runtime guarantees. Exercise restart during
  submission, accepted submission followed by a failed Sent/flag update, changed
  rules after preview, stale notification targets, partial/offline search
  coverage, and ambiguous Message-IDs. Scope result and action identifiers to
  the correct account; no search, rule preview, or notification dismissal may
  silently mutate mail or contact a mailing list.
- **Tracker:**
  [Mail milestone](https://github.com/mikepadiernos/opus-mc/milestone/1)

#### M02: Calendar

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
- **Dependencies:** M00 feature gating, shared account/authorization contracts,
  and a usable shell; calendar service availability must be handled explicitly.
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

#### M03: Contacts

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
- **Dependencies:** M00 feature gating and shared account/source authorization;
  mail composition and identity context remain reliable without the optional
  Contacts workspace.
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
- **Dependencies:** M00 compatibility, feature gating, and shared account state;
  NNTP configuration/subscriptions remain News-owned.
- **Acceptance:** Existing supported news behavior is documented and tested;
  subscription, article, and synchronization state is understandable; no
  unsupported source is advertised as working.
- **Tracker:**
  [News milestone](https://github.com/mikepadiernos/opus-mc/milestone/4)

#### M05: Notes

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
- **Dependencies:** M00 gating and service contracts, plus account bindings only
  for provider-backed notes. Local notes require no cloud account. Mail,
  contact, and task links remain optional and preserve source permissions.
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
- **Dependencies:** M00 gating and service contracts, plus account bindings only
  for provider-backed tasks; no mandatory dependency on M01 or M02. Mail linking
  and calendar/agenda presentation remain optional and fail independently.
- **Acceptance:** Users can create, update, complete, organize, and find tasks
  in the list view and, if implemented, the optional Kanban view; understand
  their list, source, due date, and reminder state; and see explicit errors for
  unavailable storage or sync. Mail handoffs and agenda views are verified
  without making either mail or calendar unavailable when tasks fail.
- **Tracker:**
  [Tasks milestone](https://github.com/mikepadiernos/opus-mc/milestone/7)

#### M07: Workspace

**Project:** [M07 parent issue][#3] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/5)

- **Goal:** Deliver a clear, customizable Plasma-native shell for mail and
  optional feature integrations.
- **Scope:** Extend M00's core shell/action and capability contracts with
  account and folder navigation, visible account context, message-list and
  reader layouts, keyboard flow, themes, accessibility, and persistent settings.
  Evaluate optional tabs, contextual panels, saved workspaces, feature entry
  points, and a daily overview without coupling them to core mail.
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
    Status: the left-docked default is implemented (#81) and applied once to
    existing profiles (#85), pending build verification. Editing, placement
    and button locking, and Restore Default Toolbar remain planned.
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
  - **Thread and selection commands:** keep the inherited Expand and Collapse
    Thread (`.`, `,`), Expand and Collapse All Threads (Ctrl+`.`, Ctrl+`,`),
    and Select All (Ctrl+A) bindings. Add Alt+Up and Alt+Down thread stepping
    ([#88]), and Select Thread, Select Similar, and Invert Selection ([#89]).
    Verify reader Space paging before planning it. Add key-hint discovery for
    h/j/k/l navigation without intercepting text entry. Sources: Plasma
    Impresario `docs/FEATURES.md` lines 141, 187, 212, and 567-570.
  - **Feature entry points:** expose optional calendar, contacts, news, notes,
    and tasks through M00's feature registry without coupling availability to
    mail. Do not duplicate flags or the Global Accounts window in Settings.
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
- **Dependencies:** M00 core shell/activation contracts and the inherited
  interface; preserve settings and consume shared feature/account availability.
  Add feature entry points only when their capabilities are verified.
- **Acceptance:** Users can identify context and navigate essential workflows
  accessibly; chosen layouts persist across restart; optional integrations
  remain understandable when unavailable. Column navigation preserves context,
  returns focus predictably, exposes the feature selector from the primary
  column, and leaves text editing and embedded message controls unaffected.
  Accounts cannot move above Unified; header activation and folder selection
  remain distinct, and restoring order never changes mail or sender identities.
- **Tracker:**
  [Workspace milestone](https://github.com/mikepadiernos/opus-mc/milestone/5)

#### M08: Integrations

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
    and future format handoffs through M00's registration/restoration plumbing
    [#48]. Add choices only for enabled, implemented, verified handlers; never
    claim unsupported formats or change preferences during ordinary installs.
  - **Optional file access and sharing:** select files or destinations, show
    permissions, and require review before upload or link creation. Support
    provider-backed attach/link and attachment save with explicit destinations,
    access/expiry review, transfer progress, cancellation, and retry. Warn when
    a link's permissions or expiry prevent intended access before sending; never
    silently upload, widen sharing, or create a separate asset catalog.
  - **Companion interoperability:** define versioned, validated data contracts
    for any shared profiles or file-to-mail actions; do not access private
    stores or configuration.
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
- **Dependencies:** Consume M00's runtime, credentials, capability flags, and
  default-handler framework. Integrations may depend on the relevant feature
  area but must not block core mail or degrade unrelated features. Live
  desktop/suite acceptance requires native session access and verified identity
  isolation; planner tests alone cannot establish that boundary.
- **Acceptance:** Every integration identifies its source, destination,
  permissions, and availability. User consent precedes data transfer; failures
  are explicit and a useful fallback remains available. Activity changes never
  silently switch workspaces, alter existing draft identities, send, upload, or
  report mail history; missing services retain mappings and current work.
- **Tracker:**
  [Integrations milestone](https://github.com/mikepadiernos/opus-mc/milestone/9)

#### M09: Refinements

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
    and synthetic data. Consume M00's opt-in local protocol fixtures [#43] for
    IMAP/SMTP and future KDE PIM integration checks. Add repeatable full-client
    connect/read/triage/reply scenarios with synthetic mail, observable
    delivery, and diagnostic evidence.
  - **Behavior-preserving code health:** consider bounded maintenance slices
    only when tied to verified reliability or testability risks; use focused
    regression tests, keep edge cases traceable, and scope broader refactors
    separately from feature work.
  - **Release readiness:** document verified limitations and require relevant
    automated and real-Plasma checks before support claims; report unavailable
    tools and untested environments rather than implying full coverage. Separate
    headless, disposable-server, real-Plasma, and live-provider evidence per
    capability. Missing required desktop/provider checks block that capability's
    release claim, not unrelated development.
- **Implementation path:** map the existing workflows and environments; record
  baseline evidence; prioritize measurable accessibility, reliability, and
  performance gaps; then close regressions and document remaining limitations.
- **Tracked planning work:**
  - [ ] Specify cross-feature polish, regression, and release gates [#37]
  - [ ] Plan behavior-preserving code-health refinements [#42]
- **Dependencies:** M00 owns shared accessibility/localization criteria [#40],
  performance/reliability baselines [#36], and isolated test infrastructure
  [#43]. Refine features only after their behavior is understood; target
  thresholds follow measurement rather than creating duplicate foundations.
- **Acceptance:** Criteria are measurable, regression checks cover prior
  behavior, and no refinement degrades supported workflows. Thresholds and
  release gates are recorded before claiming completion. The release matrix
  includes clean installation without other PIM applications and coexistence
  with them, plus normal-session suite workflows after identity migration.
- **Tracker:**
  [Refinements milestone](https://github.com/mikepadiernos/opus-mc/milestone/8)

### Cross-cutting decisions

- Which existing identifiers must remain stable, and which require migration?
- Which protocols, providers, and optional integrations can be validated without
  reducing the inherited KMail experience?
- Which changes belong in this fork versus upstream fixes or existing KDE PIM
  services?
- What real Plasma sessions, providers, and data migration scenarios are
  required before release claims are made?

### Related documentation

[Product scope](philosophy/scope.md) |
[Inspirations](philosophy/inspirations.md) |
[Interface design](philosophy/design.md) | [Pending tasks](TODO.md) |
[Caveats](CAVEATS.md) | [Testing](testing/README.md)

### Tracking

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
[#42]: https://github.com/mikepadiernos/opus-mc/issues/42
[#43]: https://github.com/mikepadiernos/opus-mc/issues/43
[#45]: https://github.com/mikepadiernos/opus-mc/issues/45
[#47]: https://github.com/mikepadiernos/opus-mc/issues/47
[#48]: https://github.com/mikepadiernos/opus-mc/issues/48
[#49]: https://github.com/mikepadiernos/opus-mc/issues/49
[#56]: https://github.com/mikepadiernos/opus-mc/issues/56
[#57]: https://github.com/mikepadiernos/opus-mc/issues/57
[#58]: https://github.com/mikepadiernos/opus-mc/issues/58
[#59]: https://github.com/mikepadiernos/opus-mc/issues/59
[#87]: https://github.com/mikepadiernos/opus-mc/issues/87
[#88]: https://github.com/mikepadiernos/opus-mc/issues/88
[#89]: https://github.com/mikepadiernos/opus-mc/issues/89
