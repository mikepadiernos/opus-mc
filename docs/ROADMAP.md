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

Plasma Impresario is archived, and its mail work continues here. The
[Impresario carryover](parity/plasma-impresario.md) maps each of its features to
the inherited KMail baseline and to a milestone below. Carried features start as
Planned; Impresario's test results do not transfer.

The current design direction, detailed in the
[interface design](philosophy/design.md) and the milestones below:

- **Shared foundations in M00:** the Miller/Yazi column navigation and the
  accordion component are shared by every feature, not built per feature.
- **Accordions:** Cards, after the Aqua Mail account list, is the default style,
  with account colors, sync status, and `unread / total` counts; Flat follows
  the shared design system. Calendar, Tasks, Notes, Contacts, and News reuse
  them, including date accordions.
- **Classic:** anything that looks like KMail's interface is named Classic and
  stays available, one step away from each Opus MC default.
- **Local-first data:** Akonadi is the local database and cache for every
  feature; Opus MC adds no database or sync engine of its own. Optional
  Nextcloud services build on it with an Available offline option.

> [!IMPORTANT]
>
> The existing KMail code is the starting point. Verify inherited behavior
> before replacing or expanding it. The milestones are feature workstreams, not
> release promises; baseline and release-readiness work belongs in each
> workstream. Inspiration links are workflow references, not feature or code
> cloning specifications; verify each proposal against this project's baseline.

### At a glance

The status below follows each parent issue on the project board as of
2026-12-23. M00 precedes the existing M01–M09; all ten parent issues are in
**Backlog** on the board, while some of their sub-issues have merged. **Done**
counts the checked candidate features and, in parentheses, the checked sub-tasks
in each milestone, as checked out of total. A board status or a checked box does
not establish feature verification or release availability.

| Milestone                | Focus        | Parent | Done          |
| ------------------------ | ------------ | ------ | ------------- |
| [M00](#m00-global)       | Global       | [#58]  | 1/11 (25/63)  |
| [M01](#m01-mail)         | Mail         | [#4]   | 0/34 (13/150) |
| [M02](#m02-calendar)     | Calendar     | [#2]   | 0/10 (3/18)   |
| [M03](#m03-contacts)     | Contacts     | [#6]   | 0/9 (3/12)    |
| [M04](#m04-news)         | News         | [#5]   | 3/9 (18/20)   |
| [M05](#m05-notes)        | Notes        | [#27]  | 0/11 (4/10)   |
| [M06](#m06-tasks)        | Tasks        | [#26]  | 0/9 (5/15)    |
| [M07](#m07-workspace)    | Workspace    | [#3]   | 0/23 (13/91)  |
| [M08](#m08-integrations) | Integrations | [#34]  | 0/14 (1/38)   |
| [M09](#m09-refinements)  | Refinements  | [#35]  | 0/11 (0/7)    |

### Contents

[Milestones](#feature-milestones) | [Decisions](#cross-cutting-decisions) |
[Tracking](#tracking) | [Related documentation](#related-documentation)

### Feature milestones

Each milestone links to its parent issue and GitHub milestone, followed by its
scope, tracked work, dependencies, and acceptance criteria. Candidate features,
their sub-tasks, and tracked work all use checkboxes:

- **Checked:** the work is merged to `main` and its issue is Completed or Merged
  on the board. Status notes such as "Delivered" or "Implemented" say what still
  needs verification, such as a real Plasma session.
- **Unchecked:** not done, or still in review.
- **Partly done:** a candidate feature with some sub-tasks checked. It is
  checked only when all its sub-tasks are.

A checked item does not by itself establish release availability or
verification.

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

Each milestone's candidate features are numbered in suggested delivery order: by
priority, then by ease, with prerequisites ahead of the work that needs them.
Sub-items are separately deliverable tasks, also in suggested order. The labels
are planning estimates, not commitments:

| Label  | Meaning                                                       |
| ------ | ------------------------------------------------------------- |
| **P1** | Foundation: unblocks other work or protects data and privacy. |
| **P2** | Core workflow: completes an everyday task for the milestone.  |
| **P3** | Enhancement: optional view, preference, or later integration. |
| **S**  | Small: verify, expose, or present inherited behavior.         |
| **M**  | Medium: one new workflow slice on existing services.          |
| **L**  | Large: several slices, new models, or backend work.           |

#### M00: Global

**Project:** [M00 parent issue][#58] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/10)

- **Goal:** Establish reusable application foundations before Mail and the other
  feature workflows without renumbering M01–M09.
- **Scope:** Own independent runtime/installation, core shell/action and
  feature-activation contracts, the shared Miller/Yazi-style column navigation
  and accordion component, shared accounts and authorization, typed service
  boundaries, common asynchronous status/error patterns, accessibility and
  localization rules, reproducible baselines, and isolated test tooling.
- **Implementation candidate features:**
  1. [ ] **Installation and activation plumbing** (P1, S; [#45], [#48]): retain
         safe install/upgrade/uninstall and opt-in per-user default-handler
         selection/restoration. Register only enabled, implemented handlers;
         future format support belongs to its feature milestone, not a
         default-handler checkbox.
     - [ ] Re-run install, upgrade, and uninstall with KMail absent, installed
           but closed, and running in both startup orders.
     - [ ] Verify full-client compose delivery and the Plasma
           default-applications UI in a disposable desktop session.
     - [ ] Verify uninstall restores defaults without overriding later user
           preferences.
  2. [x] **Sidebar icons and labels** (P1, S; [#117]): set one presentation for
         the main toolbar sidebar that every feature shares. Build on
         `KToolBar`'s existing text-position and icon-size settings rather than
         a custom control, and save the choices in the app-owned profile.
     - [x] Symbolic icons are mandatory. Every sidebar action uses a `-symbolic`
           theme icon at every size and docking position, recolored with the
           Plasma color scheme. A missing symbolic icon is a defect to fix, not
           a reason to fall back to a full-color icon.
     - [x] Default the icon size to 22 px, with labels off.
     - [x] Let users change the icon size from the toolbar context menu and
           Settings, with Restore Default.
     - [x] Offer a setting to show labels to the right of the icons, mirrored to
           the left in right-to-left layouts. With labels off, every button
           keeps an accessible name and tooltip.
     - [x] Keep labels, icon size, and toolbar placement independent, so moving
           or resizing the sidebar never resets the others.
     - [x] Test that every sidebar action resolves a symbolic icon, and that
           labels and size survive restart and XMLGUI rebuilds.
     - [x] Implemented in [#117] with offscreen tests
           (`sidebarpresentationtest`): a **Sidebar** group in Settings >
           Appearance > Layout edits the same `KToolBar` settings as the context
           menu. Verify in a real Plasma session, with right-to-left and long
           translated labels.
  3. [ ] **Settings sidebar icons and labels** (P1, S; [#139]; partly done):
         apply the same presentation rules to the Settings window's page
         sidebar. Reuse the inherited `KCMultiDialog` page view
         (`ConfigureDialog` and `GpgSettingsDialog`, List face) rather than a
         custom navigation control, and save the choices in the app-owned
         profile.
     - [x] Symbolic icons are mandatory. Every settings page uses a `-symbolic`
           theme icon at every size, recolored with the Plasma color scheme.
           Page icons come from KCM plugin metadata, so map any full-color icon
           to its symbolic name; a missing symbolic icon is a defect to fix, not
           a reason to fall back to a full-color icon.
     - [x] Default the icon size to 16 px, with labels beside the icons.
     - [x] Let users change the icon size from the sidebar's context menu and
           from Settings, with Restore Default.
     - [x] Offer a setting to show labels to the right of the icons, mirrored to
           the left in right-to-left layouts. With labels off, every page keeps
           its accessible name and tooltip.
     - [x] Keep page selection, search, and unsaved changes in the open dialog
           when the presentation changes.
     - [x] Test that every settings page resolves a symbolic icon, that long
           translated labels stay readable, and that labels and size survive
           restart (`settingspagelisttest`).
     - [x] Keep the inherited page list available as the **Classic** choice.
     - [x] Implemented in [#139] for `ConfigureDialog` with offscreen tests
           (`settingspagelisttest`): an item delegate set through the public
           `KPageView::setItemDelegate()`, a context menu on the list, and a
           **Settings Sidebar** group in Appearance > Layout.
           `GpgSettingsDialog` holds one page, so it shows no page list. Verify
           in a real Plasma session, with right-to-left and long translated
           labels.
  4. [ ] **Baseline design and verification** (P1, M; [#36], [#40], [#43];
         partly done): establish shared accessibility, localization,
         failure/status conventions, reproducible performance and reliability
         measurements, and opt-in synthetic protocol fixtures. Feature
         acceptance and M09 refinements consume these foundations.
     - [ ] Expand CI beyond the two offscreen tests: the full `ctest` suite,
           installer tests, and offscreen runtime and menu tests. [#142] runs
           the whole suite, including the inherited Akonadi-isolated tests
           since [#144], and the installer, default-mail, and runtime-data
           tests; the headless menu, native-activation smoke, and private
           runtime build remain local.
     - [ ] Write the shared accessibility, localization, and failure/status
           criteria [#40].
     - [ ] Record workload budgets for large folders and bulk actions, and add
           sanitizer runs on the `asan` preset [#36].
     - [x] Extend the opt-in local services [#43]: add static RSS and Atom test
           feeds so M04 can verify subscribing and updating without the
           internet, and an NNTP server for the optional newsgroups source. The
           INN server and seeded test newsgroups are in the stack; KMail has not
           yet been checked against them.
     - [ ] Start the workflow-to-test map and scripted AT-SPI scenarios.
     - [ ] Add a versioned settings schema with tests (Impresario #553), so
           defaults can change without overwriting saved choices.
  5. [ ] **Shared service and operation contracts** (P1, M; [#49]): reuse
         Qt/KDE/Akonadi models, asynchronous jobs, stable account/item IDs,
         capability checks, and typed failure/cancellation semantics. Feature
         adapters remain gated and lazy; each milestone implements its domain
         behavior rather than adding another queue, index, database, or
         synchronization engine.
     - [ ] Audit existing models, jobs, payload formats, and collection
           permissions.
     - [ ] Deliver the first slice: one Mail draft-save command over the
           existing storage job.
     - [ ] Define typed errors, cancellation, and late-result handling, then
           wire model updates and shell actions.
  6. [ ] **Shared shell and feature flags** (P1, M; [#59]; partly done): define
         the feature registry, action and focus contracts, build/runtime
         availability, and capability checks. Keep Mail and essential Global
         services available. Optional Calendar, Contacts workspace, News, Notes,
         and Tasks turn on as soon as they are built and their services are
         present, and users can turn them off ([#180]); saved-workspace
         extensions and external integrations default off. Preserve shipped mail
         views, recipient completion, and core shell behavior.
     - [x] Add the feature registry with build-time and runtime availability
           (registry, toolbar binding, Settings → Misc → Features, and the
           Contacts build switch are in place).
     - [ ] Define the shared action, focus, and capability-check contracts.
     - [ ] Gate feature-only dependencies, adapters, UI, handlers, and startup
           jobs, not just their visible controls.
     - [x] Handle disabling and re-enabling a feature with dirty state or
           pending writes (done in [#59]: a disable hides the workspace without
           discarding it, and writes go through Akonadi).
  7. [ ] **Miller/Yazi-style column navigation** (P1, L): provide one shared
         column-navigation framework, built on the action and focus contracts
         above, for every feature's navigation. Mail uses it first (primary
         unified mailbox/accounts > folders > messages > thread/message
         preview); Contacts, News, Notes, and Tasks reuse it for their list
         workflows. Specialized views such as the calendar grid need not use
         columns. Each feature owns the actions behind Enter and Space; M01 owns
         the mail actions and M07 the feature-selector control. See the
         [column contract](philosophy/design.md#milleryazi-style-mail-columns)
         and [keyboard contract](development/layout.md#keyboard-workflow).
     - [x] Column focus: Right/l advances, Left/h returns, and Up/Down or j/k
           chooses within the focused column. Restore each level's selection and
           scroll position. `KMail::ColumnNavigator` ([#294]) serves Mail,
           News, and Contacts; h/j/k/l follow **Go > Vim-Style Navigation
           Keys**, off by default.
     - [x] Scoped key routing: arrows and h/j/k/l apply only in navigation
           focus; Enter and Space go to the owning feature's actions. Never
           intercept text entry or embedded controls, and keep bindings
           remappable. Text entry and item editors keep their keys ([#294]);
           columns carry their feature's Enter and Space actions ([#532],
           [#540]), and controls keep theirs. **Go > Navigation Letters…**
           chooses the letters for every feature ([#560]).
     - [x] Left from the primary column opens the feature selector; Escape or
           Right returns without switching ([#530]).
     - [x] Nested columns to any backend-supported depth, built from stable
           collection IDs, with a parent's own items reachable by Tab
           ([#546]): **View > Folder Columns**, over the folder list's own
           model and selection.
     - [x] Slide columns on narrow windows while keeping the full path visible.
           One-at-a-time is the narrowest arrangement. Folder columns slide
           with the path above them ([#546]); **View > One Column at a Time**
           shows only the focused column in every feature, with a path bar
           naming the columns ([#562]), and **One Column When Narrow** does it
           by itself in narrow windows ([#581]).
     - [x] Replace stale descendant columns and previews when an ancestor
           changes; discard late results for an old selection ([#546]).
     - [x] Test at least three descendant levels, narrow-window sliding, and
           backtracking without reaching feature choice early ([#546]):
           `foldercolumnstest` covers four levels and backtracking.
  8. [ ] **Native application foundation** (P1, L; [#47]; partly done): own
         executable, package, desktop, activation, D-Bus, profile, and agent
         identities. Preserve safe KMail coexistence and independently packaged
         KDE PIM backends.
     - [ ] Complete package and configuration identities, and add AppStream
           metainfo for the native identity.
     - [ ] Finish the rebrand: translation domain, application metadata, and the
           remaining KMail tray, agent, and splash icons, plus a logo. Add
           compatibility tests for user-facing rebranding.
     - [ ] Resolve the remaining shared transport and credential namespace
           collisions.
     - [ ] Map `--profile` to the runtime profile namespace and raise the
           running window with activation tokens.
     - [ ] Pass the normal-session gates: theme, Plasma global menu,
           notifications, wallet, token refresh, native Wayland, and
           Plasma-panel integration.
     - [ ] Start through the background portal after login where available
           (Impresario #371).
     - [ ] Decide whether to modernize, replace, or drop the inherited Snap
           recipe, and which distribution packages to support.
     - [x] Report crashes and opt-in telemetry as Opus MC. Delivered ([#243]):
           crash reports name the product `opus-mc` and the project's issue
           tracker instead of `bugs.kde.org`, keeping the `kmail2` component
           name that configuration paths derive from. Telemetry is compiled out
           unless a build supplies its own server, and then reports as Opus MC.
           Not yet checked with DrKonqi in a real Plasma session. See
           [KDE integration](integrations/kde.md#identity-and-kde-services).
     - [ ] Retire the private-session rollback only after the gates above pass.
  9. [ ] **Global Accounts window** (P2, L; [#57]): provide a dedicated
         app-owned manager outside Settings. Reuse one stable account model
         across features, with explicit service bindings, capabilities,
         authorization, state, and recovery; retain feature-specific identities,
         collections, and sync semantics.
     - [x] Show a read-only account list with service bindings and state:
           **Application > Accounts…** lists every account with the areas it
           serves and whether it is ready, syncing, offline, or needs
           attention, and marks areas that are off.
     - [x] Open it from a global Accounts action, from feature setup
           (**Accounts…** on the Features settings page), and from first-run
           setup (it opens after the mail account wizard or import is
           offered).
     - [x] Open it from **File > Accounts…**, and drop **Add Account…** from
           the Settings menu, since accounts are added in the window
           ([#413]).
     - [x] Add authorization state and recovery actions without activating
           disabled features or requesting new scopes on inspection. Sync Now,
           Work Offline/Online, and Settings… per account, and **Sign In
           Again…** for an account whose sign-in is refused ([#458]).
     - [x] Add accounts (the mail account wizard, or any resource that serves
           an area) and remove them after a confirmation that says what is
           lost; Local Folders and Local Feeds cannot be removed.
     - [x] Preserve drafts and navigation while the window is open: it is not
           modal, and opening or using it changes no view or draft in the main
           window.
     - [x] Let each account have a color, also set from its accordion header,
           that M07's accordion appearance uses. Done for the accordion
           header (**Account Color** in its context menu) and the Accounts
           window (**Color**). With the system's high-contrast preference
           (Qt 6.10 and later), the color is a leading-edge stripe instead of a
           fill.
  10. [ ] **Shared credential access** (P2, M): support explicit manual setup
          and optional KDE Online Accounts/KAccounts linking using authorized
          provider/broker APIs. Store credential references, not secrets, in
          settings/workspaces; preserve namespaced wallet access, manual
          fallback, and other apps' accounts.
      - [ ] Keep manual setup with namespaced wallet references as the baseline.
      - [ ] Add optional KAccounts linking with service-specific consent; do not
            infer mail access from a calendar grant (Impresario #428, #429).
      - [ ] Evaluate an optional password-store (`pass`) credential backend
            (Impresario #533) (P3).
      - [ ] Support Nextcloud Login Flow v2 app passwords for the M08 Nextcloud
            services, and list Nextcloud entries from KDE Online Accounts.
  11. [ ] **Shared accordion component** (P2, M;
          [accordions across features](philosophy/design.md#accordions-across-features-proposed)):
          turn the mail folder accordion into a feature-neutral component that
          every feature with grouped navigation uses: pinned views, sections
          with color, status line, count, and problem banner, and rows with
          icon, name, count, and color mark.
      - [ ] Separate the presentation from mail collections, keeping the current
            mail behavior and tests unchanged.
      - [ ] A per-feature description of pinned views, section grouping, count
            meaning, and row color source.
      - [ ] Date sections (Overdue, Today, Tomorrow, This week, Later, No date,
            Completed) for time-ordered lists, with several open at once.
      - [ ] Shared appearance settings with a per-feature override, and account
            colors shared across features.
      - [ ] Features adopt it as their workspaces ship; no placeholder sections.
            Calendar, Tasks, Contacts, Notes, and News show their accounts and
            sources as sections with Mail's keys, counts, colors, and names
            ([#556]); their pinned views remain.

  Impresario's quality documents are templates, not results. See the
  [reliability carryover](parity/plasma-impresario.md#reliability-and-release-quality).

- **Implementation path:** verify the inherited baseline; establish native
  ownership and minimal shared contracts; deliver flags and Accounts with the
  first real Mail integration. Extend only as another enabled feature needs it;
  M00 does not require implementing every future provider before Mail.
- **Tracked planning and delivery work:**
  - [ ] Establish native identity and suite runtime [#47]
  - [ ] Preserve safe source installation and KMail coexistence [#45]
  - [ ] Maintain opt-in default-handler selection/restoration [#48]
  - [x] Define shared feature flags and capability-gated foundations [#59]
  - [ ] Add the global Accounts manager separate from Settings [#57]
  - [x] Define Qt model and typed-service boundaries [#49]
  - [ ] Define shared accessibility/localization criteria [#40]
  - [ ] Establish performance/reliability baselines [#36]
  - [x] Provide opt-in local integration test infrastructure [#43]
  - [x] Add sidebar icon size and label settings [#117]
  - [x] Add Settings page list icon size and label settings [#139]
  - [x] Run the full ctest suite and the installer tests in CI [#142]
  - [x] Turn optional areas on by default once they are available [#180]
  - [x] Report crashes and telemetry as Opus MC, not KMail [#243]
  - [x] Give every feature a default Local source [#373]: Local Calendar, for
        events and tasks, Local Address Book, and Local Notes, each listed
        first in its feature's navigation [#456]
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
  not establish unfinished acceptance. Column navigation preserves context,
  returns focus predictably, opens the feature selector only from the primary
  column, and leaves text editing and embedded message controls unaffected. See
  the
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
    and [R23](philosophy/inspirations.md#r23-sync-strategy) for network state
    and sync ordering, and
    [R19](philosophy/inspirations.md#r19-capability-gated-server-behavior-and-submission)
    for capability-gated server behavior, after verifying the inherited
    baseline. Apply
    [R20](philosophy/inspirations.md#r20-account-setup-verification-and-discovery),
    [R21](philosophy/inspirations.md#r21-undo-for-server-changing-moves-and-deletes),
    and [R22](philosophy/inspirations.md#r22-outgoing-mail-and-link-safety) for
    account checks, undo for server changes, and outgoing-mail safety.
  - Apply
    [R14](philosophy/inspirations.md#r14-folder-aware-defaults-and-recoverable-mail-triage)
    for folder-aware defaults, optional thread and label triage tools,
    templates, and recoverable composition.
  - Apply
    [R24](philosophy/inspirations.md#r24-scannable-message-rows-and-quick-actions),
    [R25](philosophy/inspirations.md#r25-distinct-unseen-and-unread-states-and-non-moving-views),
    [R27](philosophy/inspirations.md#r27-command-discovery-follow-up-and-snooze),
    and [R28](philosophy/inspirations.md#r28-recoverable-spam-handling) for
    scannable rows, distinct unseen and unread states, follow-up and snooze, and
    recoverable spam handling.
- **Implementation candidate features:**
  1. [ ] **Inherited baseline inventory** (P1, S; [#9]): verify what KMail
         already covers before adapting it, and record each result in the
         [carryover](parity/plasma-impresario.md).
     - [ ] Accounts and sync: IMAP and POP3 resources, POP3 retention, wallet
           storage, Google OAuth (and whether Microsoft works), retries with
           growing delays, offline and sign-in recovery, and consistent folder
           and unread counts.
     - [ ] Triage: Unified Inbox, special folders, Jump to Folder, Next Unread
           Folder, quick-search status filters, per-folder aggregation, archive,
           and move/copy.
     - [ ] Undo: which moves, deletes, and flag changes `kmundoredomanager` and
           `undosend/` cover
           ([R21](philosophy/inspirations.md#r21-undo-for-server-changing-moves-and-deletes)).
     - [ ] Composing: identity chosen from recipients, composer autosave,
           session end and crash draft save ([#87]), and when the original is
           marked answered.
     - [ ] Search and rules: saved searches, Akonadi index coverage and
           rebuilds, and `mailfilteragent` ordering.
     - [ ] Network: Work Offline, `OfflineOnShutdown`, whether expensive or
           prefetch modes exist, and whether server `THREAD` or BURL is used.
  2. [ ] **Outgoing-mail and local-data safety gates** (P1, S;
         [R22](philosophy/inspirations.md#r22-outgoing-mail-and-link-safety)):
         verification gates for correctness and privacy, checked against KMime,
         Akonadi, and the composer before adding code.
     - [x] Strip CR and LF from header values; generate Message-IDs with a host
           name ([#265]): KMime keeps unstructured values as given, so the gate
           is the composer, which cleans the subject and From
           (`cleanedUpHeaderString`); the D-Bus, command-line, and mailto:
           paths all open the composer. KMime falls back to `local.domain`
           when no host name is given.
     - [x] Remove Bcc from the wire copy but keep it in the Sent copy and
           drafts ([#265]): the mail dispatcher removes the header from the
           copy it sends, and `outboxofflinescenariotest` checks the wire copy
           and the Sent copy against Mailpit.
     - [x] Create cache and draft files owner-only (directories 0700, files
           0600) ([#265]): the launcher sets `umask 077` before creating the
           profile, so the app and its Akonadi instance inherit it;
           `tests/install-test.sh` checks the modes.
     - [x] Remove temporary copies of opened attachments after a day ([#265]):
           the reader removes its copies 10 s after moving on, and the
           background tasks remove this user's copies older than a day, such
           as those a crash left behind.
  3. [ ] **Independent Mail operation** (P1, M): consume M00's native runtime
         and verify account-aware mail workflows under clean and
         KMail-coexistence conditions. Runtime identity, packaging, and shared
         credential infrastructure are owned by M00, not duplicated in this
         milestone.
     - [ ] Run with KMail absent, installed but closed, and running in both
           startup orders.
     - [ ] Verify transport changes, credentials, agent shutdown, and repeat
           activation without cross-client changes.
  4. [ ] **Mail operations center** (P1, M; [#15],
         [R15](philosophy/inspirations.md#r15-inspectable-mail-operations-and-delivery-recovery)):
         expose account-scoped jobs with actionable states. This is operation
         history, not a Plasma Activity or workspace selector.
     - [x] List sync, download, send, and rule jobs per account, extending
           `filter_log_viewer` and `notification_history` rather than replacing
           them: **Application > Activities** opens Mail Operations ([#291]),
           fed by the progress manager and agent errors from startup.
     - [ ] Show progress and partial results. Progress and the latest status
           are shown, also per account in the status bar and the Accounts
           window ([#458]); partial results remain.
     - [ ] Show each job's details, with its account, full status or error, and
           times, and cancel a running job ([#417]): **Details…** opens them for
           the selected job, and **Cancel** stops it.
     - [x] Offer Retry, Sign In, and Review Rule actions ([#291]).
     - [x] Keep unresolved failures across view changes; distinguish
           cancellation from rollback ([#291]): failures stay until dismissed,
           also across restarts ([#325]), and Canceled says work already done
           is kept.
     - [x] Provide the entry points used by the M07 status bar and Application
           menu: **Activities** ([#291]) and the status bar's operations
           item ([#320]).
  5. [ ] **Durable send and outbox recovery** (P1, L; [#15], [#87],
         [R15](philosophy/inspirations.md#r15-inspectable-mail-operations-and-delivery-recovery)):
         preserve drafts and attachments, and expose queued, sent, and failed
         send states with recovery.
     - [ ] Persist queue state and attachments through restart.
     - [ ] Distinguish waiting, submitting, accepted, rejected, and unknown
           outcomes; require review before an ambiguous resend.
     - [ ] Keep the composer open on a refused send and return refused mail to
           drafts.
     - [ ] Create the Sent copy and answered/forwarded state only after
           acceptance. A failed Sent/flag update after acceptance must not
           resend.
     - [ ] Save drafts at session end and on crash paths, not only when the
           composer closes (`SaveDraftJob`).
     - [ ] Reconcile with stable backend identifiers after reconnect.
  6. [ ] **Unseen and unread states and view toggles** (P2, S;
         [R25](philosophy/inspirations.md#r25-distinct-unseen-and-unread-states-and-non-moving-views)):
     - [x] Check whether Akonadi flags can represent unseen separately from
           unread; record the gap rather than approximating it ([#355]):
           `Akonadi::MessageStatus` and `Akonadi::MessageFlags` have one read
           state, `\SEEN`, and no new or unseen status (KDE PIM 24.12). An
           unseen state needs a flag of the app's own, whose sync to each
           kind of server must be checked, or a list kept on this computer;
           until then the message list shows read and unread only.
     - [ ] Show each state with text or an icon as well as color.
     - [ ] Switch plain text, HTML, and headers without moving the message or
           changing its flags, building on the inherited format tabs.
     - [ ] Give the view toggle a shortcut listed in the shortcut reference.
  7. [ ] **Folder commands** (P2, S;
         [folder roles](philosophy/design.md#folder-roles-and-navigation-proposed)):
     - [x] **Go to Folder** over the inherited Jump to Folder, with role entries
           for the active account ([#268]): **Go > Go to Folder…** (**J**) and
           **Inbox**, **Drafts**, **Sent**, **Archive**, **Junk**, and
           **Trash** for the current folder's account, taken from its
           identity, trash, and archive settings and the server's special
           folders, not from names. Missing roles are disabled with a reason,
           and each entry focuses the message list.
     - [x] **Next Unread Folder** that wraps around and focuses the list. The
           inherited command already wraps (mailcommon's
           `selectNextUnreadFolder`); Next and Previous Unread Folder now also
           move the focus to the message list when they change the folder.
     - [x] Rename that keeps the subscription and refuses hierarchy separators;
           unavailable for Inbox ([#268]). Already inherited: the folder
           properties refuse `/` and leading or trailing dots and offer no name
           for Inbox and system folders, and the IMAP resource strips the
           separator and subscribes to the renamed folder. Offline, the rename
           is kept and sent on reconnect, as the offline scenario requires,
           instead of being unavailable.
     - [x] **Empty Trash** and **Empty Junk**, with confirmation ([#268]): the
           folder's **Move All Messages to Trash** becomes **Empty Trash** in
           Trash, as inherited, and **Empty Junk** in the account's Junk folder,
           which deletes its messages after asking.
  8. [ ] **Mail account setup and state** (P2, M;
         [R19](philosophy/inspirations.md#r19-capability-gated-server-behavior-and-submission),
         [R20](philosophy/inspirations.md#r20-account-setup-verification-and-discovery)):
         use the Global Accounts manager for account selection and
         authorization; own mail sender identities, folders, transports,
         authentication requirements, sync, and offline status. Explain
         discovered capabilities, supported authentication, and administrative
         restrictions. Never silently downgrade authentication or copy another
         app's registration without authorization; supported provider/broker
         flows remain reusable.
     - [ ] Check incoming and outgoing settings before saving (connection, TLS,
           authentication, folder listing) and name the step that failed.
     - [ ] Show discovered provider settings, including Gmail setup, for review
           before use.
     - [ ] Record advertised capabilities per account and hide actions the
           protocol cannot perform.
     - [ ] Offer a per-account list of capabilities to ignore, reported in
           diagnostics.
     - [ ] Support per-account sender identities, including No identity.
     - [ ] Show account attention state on accordion headers with the reason and
           unread count in the tooltip and accessible name
           ([accounts and unified views](philosophy/design.md#accounts-and-unified-views-proposed)).
  9. [ ] **Mail authorization** (P2, M): consume M00's optional KDE Online
         Accounts linking only for verified mail services/scopes. A desktop
         login or calendar grant is not mail authorization. Keep mail
         configuration and synchronization domain-owned and preserve manual
         setup through the shared manager.
     - [ ] Verify Google and Microsoft OAuth for IMAP and SMTP.
     - [ ] Handle token refresh, revocation, and reauthentication while
           preserving drafts and queued mail.
  10. [ ] **Accounts in reading and composing** (P2, M;
          [design](philosophy/design.md#accounts-in-reading-and-composing-proposed)):
          audit inherited identity and transport handling first; much may only
          need clearer presentation.
      - [ ] Show the receiving account in headers and Message details when there
            are two or more accounts.
      - [ ] Reply and forward from the receiving account and addressed identity.
      - [ ] Add a composer account selector beside the identity.
      - [ ] Warn before sends that would fail or surprise: no outgoing server,
            another account's identity, or a removed identity or account.
      - [ ] Make drafts remember their account; update open composers when an
            account is renamed or removed.
  11. [ ] **Unified views and folder roles** (P2, M; [#24]): use the default
          [Unified/account accordion hierarchy](philosophy/design.md#primary-column-mail-accordions)
          with Unified pinned first, Snoozed second, optional Local third, and
          reorderable accounts afterward. Keep the saved switch back to the
          **Classic** folder tree.
      - [ ] Aggregate roles (Inbox, Drafts, Sent, Archive, Spam/Junk, Trash, and
            All Mail and Flagged where announced) from server and account
            configuration, not localized names; add Unified Spam.
      - [ ] Explain missing roles, offline accounts, and partial results.
      - [ ] Show the source account and folder for each message and action.
      - [ ] Let users leave accounts out of unified views, keeping at least one.
      - [ ] Split cross-account actions per account; refuse cross-account moves
            and single-folder commands with a reason.
      - [ ] Add custom filtered and global-rule unified views that never copy
            mail or run rules on opening.
      - [ ] Show subscribed folder trees under each account without changing
            subscriptions.
  12. [ ] **Snoozed folders** (P2, M;
          [Snoozed folders](philosophy/design.md#snoozed-folders-proposed)):
          give the pinned Snoozed section three folders, built on the inherited
          snooze agent as virtual child collections. Messages stay in their own
          folders.
      - [ ] **Snoozed items**: messages snoozed now, with wake-up times, **Wake
            Up Now**, and **Unsnooze**. It replaces the **Open Snoozed** button,
            and existing snoozed links move into it once per profile.
      - [ ] **Queued**: snoozes scheduled to start later, or waiting to be
            applied, with **Snooze Now** and **Cancel Snooze**. Add scheduled
            snoozes to the Snooze menu and the agent.
      - [ ] **Archived**: a history of returned snoozes with **Show in Folder**,
            kept 30 days by default, with **Clear History**.
      - [ ] The Snoozed header counts Snoozed items and Queued, not Archived.
      - [ ] Test migration, scheduled starts across restart, wake-up failures,
            and messages deleted or moved while snoozed.
  13. [ ] **Triage actions and results** (P2, M;
          [deleting and results](philosophy/design.md#deleting-confirmations-and-results-proposed)):
          keep account context clear while marking, moving, and archiving
          messages with recoverable bulk actions.
      - [ ] Delete to Trash, or mark deleted without Trash, as a per-account
            choice; keep **Delete Permanently** separate.
      - [ ] Confirm irreversible actions with the message count; honor "Do not
            ask again" only on accept.
      - [ ] Report results in a bar above the list, with Undo where
            [R21](philosophy/inspirations.md#r21-undo-for-server-changing-moves-and-deletes)
            allows or Open Folder otherwise.
      - [ ] Report batches once, and show progress only after about half a
            second.
      - [ ] List the five most recent destinations in Move to and Copy to.
      - [ ] Make the next remaining message current after a move or delete.
      - [ ] Add bounded undo for reversible server changes that the inherited
            manager does not cover.
  14. [ ] **Filters, per-folder views, and selection** (P2, M;
          [filters and views](philosophy/design.md#filters-views-and-selection-proposed)):
      - [ ] Unread, Flagged, and With attachments toggles, Clear filters, and a
            Sort button, saved per account. M07 makes the search field movable
            and adds an optional status-filter toolbar and filter tabs.
      - [ ] Keep whole threads and the current message visible while filtered.
      - [ ] Per-folder sort, threading, and grouping with an account default,
            Use This View for All Folders, and Reset View for This Folder.
      - [ ] Restore each folder's current message, selection, and top row.
      - [ ] Keep the selection steady when new mail arrives.
      - [ ] Group headers with message and unread counts; a status line with
            scope, counts, and selection.
      - [ ] Select All only while the list has focus; coordinate Select Thread,
            Invert Selection, and Deselect with M07 [#89].
  15. [ ] **Opus MC and Classic message lists** (P2, L; [#401];
          [message list](philosophy/design.md#message-list-opus-mc-and-classic-proposed)):
          two interchangeable message lists, one shown at a time. The Opus MC
          list is the default, built on messagelib's public
          `MessageList::MessageModel`; the inherited list is **Classic**. The
          first area to follow the
          [Opus MC and Classic versions](philosophy/design.md#opus-mc-and-classic-versions)
          model ([#402]). Items 16 and 17 are drawn by the Opus MC list.
      - [x] Move the main window's message-list calls behind one interface, with
            the Classic list as its first implementation and no visible change
            ([#401]). The interface (`KMail::MessageListView`), the Classic
            list behind it, and the contract tests came first; the main window
            now takes the list's signals, folder, current message, selection,
            message sets, navigation, threads, and search focus from it, and
            the filter commands read the selection from it. The Classic list's
            tabs and per-tab list styling stay on the inherited pane as
            Classic-only features.
      - [x] The Opus MC list: threading, sorting, date groups, selection,
            keyboard, drag and drop, and per-folder settings ([#401]).
            `KMail::OpusMessageList` implements the interface over
            messagelib's `MessageList::MessageModel` (messagelib 26.12),
            with its own rows, view, and date groups, since that model
            answers only Akonadi's item roles, has no grouping, and sorts
            newest first only. A closed thread's row shows its latest
            message with a count badge; rows sort either way by date under
            Today, Yesterday, This Week, Last Week, This Month, and Older.
            Threads, sort order, date groups, and the last selected message
            are kept per folder in its `Folder-<id>` group.
            `KMail::createMessageList()` makes either list, and the View
            and Settings choice (below) uses it. Still to come: commands for
            its per-folder settings.
            Slice 5 needs: large-folder timing (thread counts and sorting
            walk each thread), screen reader checks of the rows' accessible
            names, and right-to-left rows.
      - [x] Search, status filters, filter tabs, and search commands on both
            lists ([#401]): the main window reads the search terms and search
            rows, sets the search placeholder, and reloads the status filters
            and tags through the interface, so the status filters, filter
            tabs, and search field follow either list. Search Messages from a
            quick search keeps size, date, and `is:unread` terms and names
            the terms it leaves out. The Opus MC list shows messagelib's own
            search row, so the toolbars, filter tabs, and Lock Search work on
            it unchanged, and filters its rows by the search terms and status
            filters from the headers and flags it has, keeping a thread's
            messages above a match and the current message while it is
            shown. It has no full-text (`body:`) search, tag filter, or saved
            filters yet, and says so for saved filters.
      - [x] A View and Settings choice that keeps the folder, selection, search,
            and focus ([#401]): **View > Message List > Opus MC** or
            **Classic**, and **Appearance > Message List > Message list**,
            one setting (`MessageListKind`). Switching replaces the list in
            place through `KMail::createMessageList()` and carries over the
            folder, the selected and current messages, the search text,
            status filters, Lock Search, and focus
            (`KMail::MessageListState`); composer windows are untouched.
            With the Opus MC list the Classic-only pane calls (tabs, row
            spacing, stripes, accent, sender pictures) are skipped. **Classic
            stays the default in this release**, and the Classic preset, when
            it is built, chooses Classic. Making Opus MC the default waits
            for slice 5's comparison.
      - [ ] Large-folder performance and accessibility compared with the Classic
            list before it is the default in a release: folder load, sorting,
            filtering, and selection restore timed in a folder of tens of
            thousands of messages; screen reader names and keyboard use of
            rows and the search row; right-to-left rows; and every Classic
            command offered or named as missing (full-text search, tag
            filter, saved filters, clickable status marks, dropping onto the
            list, an open thread's header row). Only then does
            `MessageListKind` default to Opus MC.
  16. [ ] **Scannable message rows and quick actions** (P2, M;
          [R24](philosophy/inspirations.md#r24-scannable-message-rows-and-quick-actions)):
      - [ ] Multi-line rows with sender, subject, date, state, and indicators;
            density sets the line count.
      - [ ] Archive, move, flag, mark read, and delete from the list, reachable
            without a pointer and naming the affected account and folder.
      - [ ] Never load remote images or bodies to fill rows.
      - [ ] Keep selection, focus, and unread state distinct at every density.
      - [x] Selected rows in the accent color ([#434]): filled solid from edge
            to edge on every stripe and across the thread indentation, with
            black or white text, whichever reads better. **Selected rows** is
            **Accent** by default, or **Classic** for the widget style's
            selection.
      - [x] A **Striped rows** setting ([#446]), on by default, for the
            alternating row colors.
      - [ ] Offer an optional card layout beside the compact row (P3).
  17. [ ] **Thread presentation** (P2, M;
          [thread presentation](philosophy/design.md#thread-presentation-proposed)):
          show a collapsed thread as one row with its latest message and a
          message-count badge, and an open thread as a highlighted header with
          its messages indented beneath a vertical bar.
      - [ ] Verify the inherited `MostRecentMessage` thread leader and the
            folder, size, and most recent date row items.
      - [ ] Draw them in the Opus MC message list (item 15) from messagelib's
            `MessageModel`, which reports each thread's root and messages: the
            latest message on the collapsed row, a thread message count, a
            header row, and the thread bar. The Classic list keeps the inherited
            rows. The Opus MC list draws the collapsed row, its badge, and the
            bar on replies; the header row is still to come, and an open
            thread keeps its replies nested under the first message.
      - [ ] Collapsed row: latest message, count badge (optionally
            unread/total), and unread, flagged, and attachment state from any
            message.
      - [ ] Open thread: header with subject, "N messages", latest time, and a
            Select Thread checkbox; indented message rows with their own
            account, folder, and size.
      - [ ] Open and close by badge, header, Enter on the header, or `.` and
            `,`, without marking messages read; next and previous skip the
            header.
      - [ ] Text equivalents and accessible names for the badge, header, and
            bar.
      - [ ] Optional row details: account-tinted folder label, size, and
            initials avatars from local address-book photos only (P3).
      - [x] Sender pictures for the inherited list ([#425]): the photo stored
            in the sender's contact, or initials, at the very left of each
            row in a circle, square, or squircle, on by default. They stand
            in a strip beside messagelib's list, since its hit test leaves no
            room inside the row; the Opus MC list draws them in the row.
      - [ ] A **Thread rows** setting: Latest message (default) or **Classic**,
            where the thread's first message leads as in the inherited list.
  18. [ ] **Fast triage** (P2, M;
          [fast triage](philosophy/design.md#fast-triage-proposed)):
      - [ ] **Show Related** as an editable `from:`, `to:`, `subject:`, or
            `list:` search term instead of creating a rule.
      - [ ] **Select Similar** for sender, subject, unread, or flagged.
      - [ ] **Mark as Read and Go to Next Unread**, plus next and previous
            commands that do not skip read mail.
      - [ ] A dense processing layout, coordinated with M07 panels.
  19. [ ] **Spam and junk handling** (P2, M;
          [R28](philosophy/inspirations.md#r28-recoverable-spam-handling)):
      - [ ] Reversible Mark as spam and Not spam that move messages to and from
            Junk.
      - [ ] Use the provider's spam filter first; label sender and domain rules
            as local or provider-side.
      - [ ] Never delete spam automatically; show unknown when no verdict
            exists.
      - [ ] Check the KDE PIM add-ons for virus scanning, spam hooks, and
            attachment warnings before adding any; send no content to an
            external service without consent.
  20. [x] **Miller/Yazi-style mail workflow** (P2, M): start in the primary
          unified mailbox/accounts column, advance to messages, and press Enter
          on a message to open its thread in the preview. Enter from preview
          navigation starts a reply; Space from unified mailbox/accounts
          navigation opens a new-mail composer, never sends immediately.
          Preserve account, sender, and selection context. Column focus,
          backtracking, and nested columns come from M00's column navigation.
          Space in the folders, Enter on a message, and Enter in the preview
          came with [#532]; a link or button in the message keeps its Enter.
  21. [ ] **Attachment/contact navigation** (P2, M): follow the
          [message-context layout](development/layout.md#message-attachments-and-preview).
          Sending remains explicit.
      - [x] Right/l from a selected message opens available attachments;
            selection previews safely in the right pane ([#538]): from the
            preview, as a column beside the message.
      - [x] Space in message-view navigation opens sender/Cc contacts; Enter
            starts addressed composition ([#534]).
      - [x] Ctrl+Space marks multiple contacts, and Enter starts one composer
            for them ([#534]).
  22. [ ] **Reading and reader safety** (P2, L;
          [conversations](philosophy/design.md#conversations-proposed),
          [reader safety](philosophy/design.md#reader-display-and-safety-proposed)):
          render conversations safely and keep the reader usable when parts
          fail.
      - [ ] Use one conversation definition: subject joins only within 30 days,
            marked as unverified.
      - [ ] Remote-content bar naming up to three servers, loading per message.
      - [ ] Confirm deceptive links and show real link targets.
      - [ ] Report unavailable parts, retry once, then offer Try Again; never
            wait forever.
      - [ ] Show signature and decryption results with distinct text and icons.
      - [ ] Handle dark schemes with a stylesheet only (Impresario #370).
      - [ ] Show search matches in the find bar; add a reader action bar,
            readable plain-text width, and Next/Previous in Conversation.
      - [ ] Compare the inherited viewer's isolation and content-ID image
            handling with the
            [other Qt prototypes](philosophy/inspirations.md#other-qt-prototypes).
  23. [ ] **Network state and sync ordering** (P2, L;
          [R18](philosophy/inspirations.md#r18-network-access-state-and-offline-start),
          [R23](philosophy/inspirations.md#r23-sync-strategy)): extend the
          inherited offline handling rather than adding a second state machine.
      - [ ] One explicit online, offline, and expensive-connection state;
            offline still composes and queues.
      - [ ] Per-account start offline, separate from the global state.
      - [ ] Expensive mode limits background transfers and puts large parts
            behind a Load button; an optional free-access mode may prefetch
            bodies.
      - [ ] Send outbox items and user changes ahead of background fetches.
      - [ ] Check whether the Akonadi IMAP cache policy can fetch 30 days of
            headers first; make any resource change in an Opus MC resource.
      - [ ] Offer cache retention and sync schedules only with working, tested
            pruning and backend support.
  24. [ ] **Search and saved views** (P2, L; [#24],
          [R16](philosophy/inspirations.md#r16-explainable-search-and-reusable-message-context)):
          make query scope visible and never fetch uncached bodies solely
          because a search view opens.
      - [ ] Show scope with per-source progress, Stop, and Retry, keeping the
            interface responsive.
      - [ ] Query syntax with fields, dates, sizes, and OR, plus a builder.
      - [ ] Saved searches as virtual folders with counts.
      - [ ] Snippets, facets, recent searches, and suggestions.
      - [ ] Show local/index coverage versus server expansion; make history,
            decrypted text, and attachment indexing explicit opt-ins.
      - [ ] Offer Relevance sorting only during a search or Show Related.
      - [ ] An attachment search view whose results attach without changing the
            composer's identity or draft.
  25. [ ] **Personalization** (P3, S;
          [R02](philosophy/inspirations.md#r02-configurable-mail-layout-and-keyboard-workflow)):
          expose supported message density, preview placement, sorting,
          shortcuts, and composition preferences, including composing in a tab
          or window, without replacing existing user settings.
  26. [ ] **Optional KMail replacement** (P3, M): support explicit,
          non-destructive account and settings import and opt-in default-mail
          selection. Preserve KMail's profile, credentials, drafts, and mail;
          retain rollback and do not require removal of independently packaged
          KDE PIM libraries or Akonadi backends.
  27. [ ] **Templates, headers, and external editor** (P3, M;
          [R03](philosophy/inspirations.md#r03-reviewable-rules-reusable-templates-and-optional-feeds),
          [R14](philosophy/inspirations.md#r14-folder-aware-defaults-and-recoverable-mail-triage)):
      - [ ] Verify inherited templates, then add reusable composition templates.
      - [ ] Support user-defined headers.
      - [ ] Offer an opt-in external-editor handoff that protects temporary
            message files.
  28. [ ] **Folder-aware defaults and triage tools** (P3, M;
          [R14](philosophy/inspirations.md#r14-folder-aware-defaults-and-recoverable-mail-triage)):
      - [ ] Per-folder account, recipient, dictionary, and offline-sync defaults
            that show inherited versus overridden values and can be reset.
      - [ ] Watched and ignored threads, and Find Replies.
      - [ ] Labels and scoring, paired with text or icons, not color alone.
      - [ ] Keep hidden or ignored content easy to reveal again.
  29. [ ] **Follow-up, snooze, and pins** (P3, M;
          [R27](philosophy/inspirations.md#r27-command-discovery-follow-up-and-snooze)):
      - [ ] Flag for follow-up with a reminder that needs no task or calendar
            account.
      - [ ] Snooze until a chosen time into Snoozed items (item 12); a message
            that cannot return stays there with the reason.
      - [ ] Pin a message to the top of its folder.
      - [ ] Define persistence, offline behavior, and account scope before
            promising cross-device sync.
  30. [ ] **Quiet, actionable notifications** (P3, M;
          [R17](philosophy/inspirations.md#r17-preview-bound-automation-and-quiet-mail-notifications),
          [R24](philosophy/inspirations.md#r24-scannable-message-rows-and-quick-actions)):
      - [ ] One updatable notification per account, with folder overrides and
            per-folder limits.
      - [ ] Quiet periods, Do Not Disturb, and sender/subject privacy.
      - [ ] Skip already-read mail, old mail moved into the inbox, and the open
            conversation.
      - [ ] Bind actions to the announced messages; dismissal must not mark them
            read or hide failures in the operations center.
  31. [ ] **Preview-bound automation** (P3, M; [#20],
          [R17](philosophy/inspirations.md#r17-preview-bound-automation-and-quiet-mail-notifications)):
      - [ ] Derive rules from searches, extending `create_filter`.
      - [ ] Show order and account/folder scope; explain local versus server
            execution so nothing is processed twice.
      - [ ] Bind previews to the current rule version before enabling new or
            changed destructive rules; preserve approved rules.
      - [ ] Report partial results; never run rules when a folder is selected or
            a section expands.
  32. [ ] **Mailing-list and message context** (P3, M;
          [R16](philosophy/inspirations.md#r16-explainable-search-and-reusable-message-context)):
          M08 owns external handler exposure.
      - [ ] Derive list views from verified headers and pin them as saved views.
      - [ ] Preview destinations before list actions or unsubscribe requests.
      - [ ] Account-aware Message-ID lookup, related messages, and Show in
            Folder.
      - [ ] Ask before widening a lookup to remote folders; explain missing,
            ambiguous, or offline targets.
  33. [ ] **Contact history panel** (P3, M;
          [design](philosophy/design.md#contact-history-and-attachment-search-proposed)):
          show the selected contact's recent messages and attachments with their
          account and folder scope. Calendar details appear only when Calendar
          is enabled. Coordinate the panel with M07.
  34. [ ] **Composable threading/grouping** (P3, L;
          [grouping contract](philosophy/design.md#composable-threading-and-grouping)):
          make criterion order, match logic, and within-group sorting explicit
          while preserving true reply relationships and source identities.
      - [ ] Audit inherited message-list aggregations first.
      - [ ] Add Group By in unified views and search results.
      - [ ] Add email address, topic/subject, date, keyword, rule, and
            alphanumeric criteria.
      - [ ] Allow combinations with deterministic tie-breaking and an unmatched
            group.

  Plasma Impresario's mail features are folded into the items above; the
  [carryover](parity/plasma-impresario.md) records each decision. JMAP and the
  header window need KDE PIM resource work first and are deferred.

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
  - [ ] Add the Opus MC message list, with the inherited list as Classic [#401]
- **Dependencies:** M00 owns runtime identity [#47], flags [#59], the account
  manager [#57], service contracts [#49], and column navigation. Verify
  mail-specific providers, authentication scopes, and backend capabilities
  independently; ordinary setup must not require optional Online Accounts
  support.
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
  1. [ ] **Capability audit and handoffs** (P1, S; [#11]): verify the Akonadi
         calendar resources, what they persist, and whether the inherited
         create-event viewer plugin loads.
  2. [ ] **Calendar sources** (P1, S): select local or online calendars with
         clear ownership, permissions, and visibility. Nextcloud calendars
         arrive through the DAV resource, as in the
         [Nextcloud plan](integrations/nextcloud.md).
     - [ ] Use the M00 accordion component: Today, Upcoming, and Invitations as
           pinned views, sources as sections, and calendars as rows with their
           own color and a show or hide checkbox. Sources as sections, with
           **Show** in a header's menu ([#556]), and pinned **Today** and
           **Upcoming** with counts ([#566]), and **Invitations** ([#578]),
           are done.
     - [x] Ownership and permissions ([#359]): calendars and task lists are
           listed under their accounts, read-only ones say so, and each one's
           tooltip names its account.
     - [x] A **Local Calendar** that needs no account, created on first use and
           listed first ([#373]). `KMail::LocalSources` makes it with KDE's
           iCalendar resource in the profile, or adopts an existing one, and
           new events go there when no other calendar is chosen.
  3. [ ] **Read-only views** (P1, M; [#7]): navigate with clear ownership and
         configurable event detail; overlapping events stay readable.
     - [x] Day, week, month, and agenda views first. The agenda is in the
           Calendar workspace ([#299]): calendars with show or hide, the next
           60 days grouped Today, Tomorrow, This Week, and Later, and the
           chosen event's details. The month view ([#318]) shows six weeks
           with each day's events and lists the chosen day's events beside
           it. The week and work week views ([#337], [#453]) show their days
           hour by hour, side by side, as the day view ([#372]) shows one.
     - [x] Day, work week, year, and custom views ([#372]): one day hour by
           hour, the working days only (Monday to Friday by default, from the
           locale), twelve months that mark days with events, and a chosen 2 to
           14 days or 2 to 6 weeks. Work week and custom views are built, as
           spans of `MonthModel`, the year view, `KMail::YearView`, and the
           day view, `KMail::DayView`.
     - [x] A first-day-of-the-week setting ([#372]): the locale by default, or
           Sunday, Monday, or any other day, followed by every week-based view,
           the agenda, date pickers, and the Tasks date groups. Built for the
           month, week, work week, custom, and year views, the agenda's This
           Week, and the event and task date pickers, kept in
           `[CalendarWorkspace] FirstDayOfWeek`; the Tasks date groups are not
           week-based.
  4. [ ] **Add to Calendar from a message** (P2, S): carried from Plasma
         Impresario; verify the inherited plugin, and open this app's Calendar
         workspace rather than KOrganizer.
  5. [ ] **Agenda panel and daily overview** (P2, M; [#17]): show upcoming
         events and task summaries without making calendar availability a
         dependency of mail or task use.
     - [ ] Group the agenda in date accordions (Today, Tomorrow, This week,
           Later), each with its count and first start time. Groups with
           counts are in the Calendar workspace ([#299]).
     - [ ] Today's events with **Join** and **Open in Calendar**. **Join**
           for online meetings is in the Calendar workspace's details
           ([#357]); the daily overview remains.
     - [x] Say when calendar data is unavailable instead of showing an empty
           schedule ([#299]).
     - [ ] A one-line footer form; the day follows the system time zone and
           rolls over at midnight.
  6. [ ] **Event editing** (P2, M): create, update, and delete events, showing
         the target calendar, reminders, and save errors.
     - [x] A keyboard-accessible dialog first ([#309]): **New Event…**,
           **Edit…**, and **Delete…** in the Calendar workspace, saved
           through Akonadi's `IncidenceChanger`, offline first. One
           occurrence of a repeating event can be changed or deleted on its
           own ([#332]).
     - [x] Inline creation and editing in the grid ([#523]): in the day and
           week views, drag or Alt and the arrow keys move and resize events,
           and dragging across empty hours adds one with a typed title.
     - [x] Reminders, where the backend delivers them. Reminders before the
           start, or on or before an all-day event's day, are set in the
           dialog and shown by KDE's reminder service ([#334]), as many as
           wanted ([#454]).
  7. [ ] **Recurrence, time zones, and conflicts** (P2, L; [#23]): define the
         behavior before implementation.
     - [x] Recurrence rules and exceptions. Exceptions for one occurrence
           and dates left out of a series came with [#332]; the dialog sets
           daily, weekly on chosen days, monthly, and yearly rules, every so
           many, ending never, on a date, or after a count ([#454]), and keeps
           rules it cannot show.
     - [ ] Time zones and daylight-saving transitions.
     - [ ] Conflicts, offline changes, and recovery from unavailable services.
           An event changed here and on the server keeps both versions: the
           conflict guard agent stores the local one as a conflict copy next
           to the server's, which the DAV resource uploads, and says so in a
           notification ([#281]), and the Accounts window lists it for the
           account ([#255]).
  8. [ ] **Invitations and responses** (P2, M): handle supported invitations and
         responses through mail; ask before sharing or sending invitations.
     - [x] Attendees and answers in the details, and **Accept**, **Maybe**, and
           **Decline**, saved offline and passed on by the CalDAV server
           ([#578]).
     - [x] Invite people from the event dialog, asking before sending ([#454]).
  9. [ ] **Calendar preferences** (P3, S): make calendar visibility, week start,
         working hours, time increments, event detail, and reminder defaults
         configurable where the backend persists them.
  10. [ ] **Import and export** (P3, M): import/export `.ics` data where the
          backend permits.
      - [x] Import and export `.ics` files ([#511]).
      - [x] Subscribe to published calendars by address, such as `webcal://`
            or `.ics` links ([#526]): read-only, fetched again on a chosen
            interval, and readable offline from their last copy.
      - [ ] Offer explicit, non-destructive import of existing KOrganizer or
            Kontact calendar sources into this app's profile.

  See the
  [settings carryover](parity/plasma-impresario.md#settings-themes-and-accessibility).

- **Implementation path:** confirm service/source capabilities; ship a read-only
  calendar and agenda slice; add event edits and invitations; then add
  recurrence, time-zone, offline, and conflict handling with focused tests. Keep
  task lifecycle in M06.
- **Tracked planning work:**
  - [ ] Verify KDE PIM calendar handoffs and capabilities [#11]
  - [ ] Plan the calendar workspace and agenda [#7]
  - [ ] Define agenda and My Day scope alongside the full calendar [#17]
  - [ ] Specify event, time-zone, reminder, and fallback behavior [#23]
  - [ ] Add day, work week, year, and custom views, and the first day of the
        week [#372]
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
  1. [ ] **Recipient completion and address-book boundary** (P1, S; [#8]):
         verify inherited completion and KDE address-book integration; keep
         composing available when contact services are absent.
  2. [ ] **Address-book navigation** (P1, S; [#25]; partly done): select a
         source and identify ownership and write permissions. Nextcloud address
         books arrive through the DAV resource, as in the
         [Nextcloud plan](integrations/nextcloud.md).
     - [x] Use the M00 accordion component: All Contacts and Favorites as pinned
           views, sources as sections, and address books and groups as rows.
           Sources as sections ([#556]) and pinned **All Contacts** and
           **Favorites** with counts ([#569]).
     - [x] The **Contacts** button opens the address book in the main window, in
           place of Mail, with address books, a searchable contact list, and a
           read-only viewer ([#127]). The **Address Book** action still opens
           the separate application. Implemented; switching is tested offscreen
           and the view is not yet checked against a real Akonadi store.
     - [x] A **Local Address Book** that needs no account, created on first use
           and listed first ([#373]). Made with KDE's contacts resource in the
           profile, or adopted from an existing one such as Personal Contacts.
  3. [ ] **Mail handoffs** (P2, S): preserve recipient completion and offer
         authorized compose/copy actions without requiring the address book to
         send mail.
     - [x] Compose to a contact, and copy an address or phone number
           ([#345]): **Write Email…** for a contact or group, and copying
           from the contact list's context menu.
     - [ ] Make `--addressbook` open this app's Contacts feature.
  4. [ ] **Contact discovery** (P2, M): browse, search, and view contacts.
         Search covers names, nicknames, organizations, email addresses, and
         phone numbers where available.
  5. [ ] **Message Contacts panel** (P2, M; [#16]): carried from Plasma
         Impresario. See
         [contextual panels](philosophy/design.md#contextual-panels-proposed).
     - [x] List each From, Reply-To, To, and Cc address once with its roles
           ([#534]): **Write To**, from Space in the preview.
     - [ ] Add address-book names, photos, and organizations, looked up locally
           only.
     - [ ] Offer write mail, copy address, and open in Contacts when enabled.
  6. [ ] **Contact editing** (P2, M; [#22]): create, update, and delete contacts
         using supported fields, write permissions, and explicit error
         reporting. The Contacts workspace ([#312]) creates, edits, and deletes
         contacts and groups with KDE's contact editors, saved through Akonadi
         and offered only where the address book allows it; duplicate handling
         remains.
  7. [ ] **Contact presentation** (P3, S): offer supported sorting, visible
         fields, and useful source filters without inventing fields the selected
         address book cannot store.
  8. [ ] **Related messages and events** (P3, M): show a contact's related
         messages or events when available and authorized.
  9. [ ] **Import, export, and organization** (P3, L; [#22]): make every
         transfer explicit and recoverable.
     - [x] vCard import and export ([#347]): **Import vCard…** into the
           chosen address book and **Export vCard…** of the listed contacts,
           as vCard 3.0.
     - [x] Moves between address books ([#22]): **Move To** and **Copy To**
           in a contact's menu list the other address books that take it.
     - [x] Duplicate detection and resolution ([#518]): **Find Duplicates…**
           matches by email, phone, or name in the chosen address book and
           merges the chosen sets after saving a vCard copy.
     - [ ] Explicit, non-destructive import of existing KAddressBook sources
           into this app's profile.

  See the [command-line carryover](parity/plasma-impresario.md#command-line).

- **Implementation path:** preserve and verify recipient completion; add
  source-aware browse/search/detail; then implement authorized edits, duplicate
  handling, and vCard import/export. Keep mail composition available if contact
  services are absent.
- **Tracked planning work:**
  - [ ] Verify address-book and recipient-completion boundaries [#8]
  - [ ] Plan the address-book experience [#25]
  - [x] Open the address book in the main window from the Contacts button [#127]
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

#### M04: News

**Project:** [M04 parent issue][#5] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/4)

- **Goal:** A feed reader inside Opus MC: add RSS and Atom feeds and read their
  items as articles, modeled on the
  [Nextcloud News](https://github.com/nextcloud/news) app ([#154]). Local feeds
  work without any account; syncing with a Nextcloud News server is optional.
- **Scope:** Subscriptions, folders, background updates, reading, per-feed
  settings, OPML, offline copies, and optional Nextcloud News sync. Newsgroups
  (NNTP) are not part of the feed reader; they may become an optional later
  source.
- **Recommended feature cues:**
  - Follow Nextcloud News for the model and behavior users expect: feeds in
    folders, All Unread and Starred, per-feed update errors, read policies,
    keyword filters, and OPML, so a Nextcloud News account maps onto the same
    views.
  - Apply
    [R03](philosophy/inspirations.md#r03-reviewable-rules-reusable-templates-and-optional-feeds)
    for reviewable keyword filters.
  - Apply
    [R07](philosophy/inspirations.md#r07-configurable-independent-kde-pim-workspaces)
    to keep News optional and independent of Mail: on once it is available, and
    easy to turn off.
  - Treat article content like mail content: block remote content and tracking
    images by default, and open links in the browser on request.
- **Implementation candidate features:**
  1. [x] **Local feed storage and updates** (P1, L; [#18]): keep feeds and
         articles in Akonadi like other PIM data. Check for an existing KDE PIM
         feed resource first; otherwise build a local feed resource on KF6
         Syndication (the RSS/Atom parser Akregator uses) and propose it to KDE
         PIM.
     - [x] Folders and feeds as collections, articles as items; read and starred
           as the seen and flagged states.
     - [x] Identify articles by the feed's GUID, or by the item URL when it has
           none, so an edited article is not duplicated.
     - [x] Update in the background on a configurable interval, with conditional
           requests (ETag and Last-Modified), and an **Update** action for one
           feed or all.
     - [x] Record each feed's last update, error count, and last error.
     - [x] No KDE PIM feed resource exists, and Akregator (Metakit) and
           Alligator (SQLite) keep private stores, so News has its own resource
           in `agents/feedresource/` ([#18]). Its parsing core is in [#158]. The
           resource, `akonadi_opusmc_feed_resource`, is in [#162]: a Local Feeds
           root with folders and feeds as collections, articles as items with
           read and starred as flags, conditional downloads that keep flags
           across edited articles, per-feed status, and an update timer. Changes
           it cannot accept are undone and reported. It is tested in an isolated
           Akonadi environment (`feedresourcetest`). The runtime agent policy
           allows it since the News workspace ([#168]); the workspace creates
           its instance on first use.
  2. [x] **Subscribe and organize** (P1, M; [#13]): a Subscribe
         dialog with the feed or web page address, automatic feed discovery from
         a web page, an optional folder, and optional credentials kept in
         KWallet, never in plain text. Rename, move, delete, and pin feeds;
         create, rename, and delete folders; open the feed or site address.
     - [x] Delivered ([#170]): `NewsSubscribeDialog` downloads the address once,
           shows a feed's title or the feeds a page advertises (opening a single
           one directly), and takes a name and optional folder. The feed tree's
           context menu adds folders, renames, moves feeds, deletes with
           confirmation, and marks all read. **Pin to Top** ([#271]) lists a
           feed under All Unread and Starred.
     - [x] Credentials ([#263]): the Subscribe dialog takes an optional user
           name and password, and asks for them when a feed answers 401.
           **Credentials…** in a Local Feeds feed's menu changes or removes
           them. The password is only in the system keychain, and is sent with
           HTTP Basic authentication only over HTTPS or to this computer.
     - [x] **Open Website** and **Open Feed Address** ([#465]) in a feed's
           menu. Each source records the site from the feed or the server.
  3. [ ] **Reading workspace** (P1, M; [#13]; partly done): navigation, article
         list, and article in the M00 column navigation and accordion.
     - [x] Pinned All Unread and Starred; sections are sources (Local Feeds, a
           Nextcloud News account) listing folders and feeds with unread counts;
           a feed that keeps failing shows the problem banner with its last
           error.
     - [x] Article list in Default (title and preview) or Compact rows, newest
           or oldest first, unread only or all articles ([#261]): the list's
           **View** menu, saved for every list.
     - [x] Article view with title, feed, author, date, and sanitized content;
           **Open in Browser**, **Star**, **Mark Read**/**Mark Unread**, and
           **Mark All Read** for a feed, folder, or view.
     - [x] Mark read on open, and optionally on scrolling past; keyboard
           navigation between articles and feeds, with remappable shortcuts.
           Mark read on open came with [#168]. Keyboard navigation
           ([#323]): next and previous article, unread article, and feed,
           Read On with Space, and the article actions, changed with
           **Configure Shortcuts…**. **Mark Read When Scrolled Past**
           ([#341]) is in the View menu.
     - [x] First slice ([#168]): `KMail::NewsWorkspace` behind the
           `OPUS_MC_WITH_NEWS` build switch and the News feature flag (on once
           the feed resource is installed, since [#180]). All Unread, Starred,
           and the Local Feeds tree with unread counts and update errors; an
           article list newest first; a reader that removes scripts and active
           content and loads no remote or local resources; mark read on open,
           **Keep Unread**, **Star**, and **Open in Browser**; **Add Feed…** by
           feed address and **Update**. A feed added by address takes its title
           on the first update. **Mark All Read** for the list, a feed, or a
           folder came with [#170]. The column navigation, Compact rows, and
           sort order follow.
  4. [x] **OPML import and export** (P2, S): import and export the subscription
         list with folders, reporting feeds that fail to load. Covers the
         [Akregator import](integrations/kde.md).
     - [x] Delivered ([#171]): **Import OPML…** and **Export OPML…** in the News
           workspace's **More** menu. Import creates missing folders, skips
           feeds already subscribed, names feeds uniquely in their folder, and
           reports what was added, already there, or refused. Deeper OPML
           folders go into their top-level folder, as in Nextcloud News.
  5. [x] **Feed settings** (P2, M): per feed, turn updates on or off, choose its
         order, choose whether an updated article becomes unread again, mark
         articles older than a threshold as read, and set keyword filters
         (title, body, and address) that mark matches read and show them as
         filtered. Changes apply to new updates and say so.
     - [x] **Feed Settings…** ([#282]) for Local Feeds: pause updates, mark
           changed articles unread again, mark new articles older than a number
           of days read, and filters that mark new matches read and show them
           in italics as filtered.
     - [x] **Article order** ([#288]): newest or oldest first per feed,
           applied at once over the View menu's order, which is then disabled
           for that feed. A Nextcloud News feed follows the server's order.
  6. [x] **Offline and retention** (P2, M): keep articles readable
         offline, show update state and failures, and remove old read articles
         after a retention period while keeping starred and unread ones.
     - [x] Retention delivered ([#175]): after each successful update the
           resource deletes read, unstarred articles beyond the newest
           `KeepReadArticles` (default 200, 0 keeps all) that the feed no longer
           lists, so nothing returns as new; unread and starred articles are
           always kept.
     - [x] Offline ([#189], [#224]): sources keep every article locally,
           record changes made offline and send them when the connection
           returns, and the feed tree marks a source offline or needing
           attention; a failing feed shows its last error.
  7. [x] **Nextcloud News sync** (P2, L; M08 item 7): an optional
         Nextcloud News account through the
         [Nextcloud News resource](integrations/nextcloud.md), syncing folders,
         feeds, articles, and read and starred state with the News API v1.3. The
         server fetches feeds for that account. Off by default; added from the
         M00 Accounts window with explicit consent.
     - [x] First slice ([#182]): the News API v1.3 client in
           `agents/nextcloudnews/`, tested offline against a fake server and,
           opt in, against a real one.
     - [x] The resource ([#189]), `akonadi_opusmc_nextcloud_news_resource`: an
           account's folders, feeds, and articles in Akonadi, downloaded in full
           and then by changes, usable offline, with changes made offline sent
           in order when back online. The app password is in the system
           keychain.
     - [x] Account setup in the Accounts window ([#57], [#297], [#374]):
           **Add Account > Nextcloud Account…** signs in with Login Flow v2,
           and **Settings…** asks for the server, user, and app password.
     - [x] Move or copy local feeds to a Nextcloud News account, and back
           ([#463]): **Move To** and **Copy To** list the other sources. The
           destination subscribes anew; a move unsubscribes the original once
           the destination accepts the feed, so a refusal or an outage loses
           nothing.
  8. [x] **Full text** (P3, M): per feed, fetch the linked page and show its
         main content instead of the feed summary, with remote content still
         blocked.
     - [x] Delivered for Local Feeds ([#460]): **Show the full article from
           its web page** in **Feed Settings…**; each update keeps the main
           text of up to 10 new articles' pages, so it reads offline. A
           Nextcloud News feed's full text is set on the server.
  9. [ ] **Newsgroups** (P3, L; [#10]): an optional NNTP source. The
         [inventory](parity/newsgroups.md) found no inherited news support:
         KMail has no news accounts and Akonadi has no NNTP resource, though it
         can store `message/news` items. It would need a new resource, account
         type, and composer support. The M00 INN server ([#43]) is its test
         fixture.

  Plasma Impresario had no news features, so nothing carries over.

- **Sources** ([#186]): News is offline first. Local Feeds needs no server, and
  the workspace shows every resource that follows the
  [News source contract](development/news-sources.md) as its own section, so a
  Nextcloud News account plugs in later without workspace changes.
- **Implementation path:** decide the feed storage path first; deliver local
  feeds end to end (subscribe, update, read, star) before feed settings, OPML,
  and retention; add Nextcloud News sync on the same model once the M00 Accounts
  window and the Nextcloud account exist.
- **Tracked planning work:**
  - [x] Choose and verify the local feed storage and update path [#18]
  - [x] Define subscriptions, article state, and offline expectations for feeds
        [#13]
  - [x] Inventory inherited KMail NNTP and news-account behavior for an optional
        newsgroups source [#10]
  - [x] Redefine News as an RSS/Atom feed reader [#154]
  - [x] Parse RSS and Atom feeds into articles [#158]
  - [x] Add the local feed Akonadi resource with background updates [#162]
  - [x] Add the News reading workspace [#168]
  - [x] Add the subscribe dialog, folders, and mark all read [#170]
  - [x] Import and export OPML [#171]
  - [x] Purge old read articles after each update [#175]
  - [x] Add the Nextcloud News API v1.3 client [#182]
  - [x] Make the News workspace source-agnostic [#186]
  - [x] Add the offline Nextcloud News Akonadi resource [#189]
  - [x] Show when a News source is offline or needs attention [#224]
- **Dependencies:** M00 feature flags (News is on once available and can be
  turned off), the Accounts window and KWallet credential references for feed
  and Nextcloud credentials, and the column navigation and accordion. M08 owns
  the Nextcloud account; M04 owns the feed model and workspace.
- **Acceptance:** With News enabled and no account, a user can add a feed by
  page or feed address, see new articles after an update, read, star, and mark
  them, organize feeds in folders, and import and export OPML; read and starred
  state and articles survive a restart and remain readable offline. Failing
  feeds show their error without blocking others. Remote content stays blocked
  until allowed. With a Nextcloud News account, read and starred changes sync
  both ways. No source is advertised as working before it is verified against
  real feeds or a real server.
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
  1. [x] **Note store audit** (P1, S; [#32]): identify the available local and
         provider-backed note stores and what each persists, and confirm whether
         a KDE PIM resource for Markdown folders exists. Settled by the
         Markdown folder decision ([#128]) and Opus MC's own notes resource
         ([#305]).
  2. [ ] **Shared Markdown vault** (P1, M; [#29], [#128]): keep notes as `.md`
         files in a user-chosen vault folder shared with opus-fm's workspace
         vault. See [Notes](philosophy/design.md#notes).
     - [ ] Choose the vault, or reuse opus-fm's, without moving files, running
           plugins, or changing Obsidian configuration.
     - [x] Read and write the vault through an Akonadi resource for Markdown
           folders, so notes get the local copy,
           change notifications, offline changes, and search.
           `akonadi_opusmc_markdown_notes_resource` ([#305]) serves a folder
           (by default Notes in the documents folder): subfolders are
           collections and `.md` files notes; deletions go to the trash.
     - [x] Detect changes made by opus-fm or other editors and never overwrite a
           note silently ([#305]): edits on disk are followed, and a note
           changed both here and on disk keeps both, as a conflict copy.
     - [x] Name the default folder **Local Notes** and list it first ([#373],
           [#456]).
  3. [ ] **Note capture and Markdown editing** (P1, M; [#29]): create, edit, and
         delete notes with source, preview, and split modes. The Notes
         workspace ([#307]) creates, edits (Markdown source, saved by itself),
         searches, and deletes notes in the folder, with source, preview, and
         split modes ([#314]).
     - [x] CommonMark with Obsidian-style `[[wiki links]]`, `[[note#heading]]`,
           and `![[embeds]]`. Links open their note and embedded images show
           in the preview ([#329]); links open at their heading, and an
           embedded note, or a heading's section of it, shows in place
           ([#30]).
     - [x] Images and attachments as vault files, following the remote-content
           setting ([#29]): **Attach File…** or a drop copies files next to the
           note and links them; the preview shows images from the vault only
           and opens other attachments in their usual app.
  4. [ ] **Save as Note from a message** (P2, S): carried from Plasma
         Impresario; off by default and explained when no vault is chosen. The
         note links back to the message.
  5. [ ] **Tags and filtering** (P2, M; [#30]): tags from the notes themselves.
     - [x] Inline `#tags`, nested `#project/opus`, and `tags:` in front matter
           ([#327]).
     - [x] A tag pane with counts, and rename across notes after a preview.
           The **Tags** list with counts, which filters notes across folders,
           came with [#327]; **Rename Tag…** with [#361].
     - [ ] Filters by tags (all or any), category, linked items, open tasks,
           favorites, and date, combined with search; saved filters as pinned
           views. **Filter** takes tags (all or any), open checklist items,
           links, and when a note changed ([#521]); categories, favorites,
           and saved filters as pinned views remain.
     - [ ] Use the M00 accordion component: All Notes, Favorites, Recent,
           Today's journal, and saved filters as pinned views, vaults as
           sections, and nested categories as rows. Sources as sections
           ([#556]), pinned **All Notes**, **Favorites**, and **Recent**
           ([#568]), and **Journal** ([#580]) are done; saved filters as pinned
           views remain, once filters can be saved.
  6. [ ] **Backlinks and relationship view** (P2, M; [#30]): a backlinks panel
         with incoming and outgoing links and unresolved links that can create
         notes, link updates on rename, and an optional graph matching
         opus-fm's. **Linked from** lists incoming links, and an unresolved
         link offers to create its note ([#329]); **Links to** lists outgoing
         ones, unresolved in italics ([#30]); updates on rename and the graph
         remain.
  7. [ ] **Storage and sync state** (P2, M; [#32]): identify local or synced
         storage, surface sync and conflict state, and recover without losing
         edits.
  8. [ ] **Checklists to tasks** (P2, M): **Make Task** turns a checklist item
         into an M06 task that links back to the note; completing either
         completes both.
  9. [ ] **Journal** (P3, S): an optional daily note from a file-name pattern
         and template, matching opus-fm's proposed journal, opened from the
         daily overview. **Today** opens or starts the day's note, named
         `YYYY-MM-DD`, in a Journal folder ([#353]); the pattern, template,
         and the daily overview remain.
  10. [ ] **Cross-links** (P3, M; [#30]): links to messages, events, tasks,
          contacts, news articles, and files through M08's connected records.
  11. [ ] **Provider sync** (P3, L; [#32]): add optional, user-directed provider
          sync only when its ownership and conflict behavior are proven.
          Nextcloud Notes, which also stores Markdown files, is the first
          provider ([#455]): its notes sync both ways, usable offline, and an
          edit that conflicts with the server is kept as a separate note; see
          the [Nextcloud plan](integrations/nextcloud.md).
- **Implementation path:** audit available note stores first; deliver
  independent note capture, editing, and retrieval on a verified store; add
  tags, rich content, and cross-links as separate slices; add provider sync only
  when its ownership and conflict behavior are proven.
- **Tracked planning work:**
  - [ ] Define note capture, editing, and attachments [#29]
  - [ ] Specify note organization, search, tags, and cross-links [#30]
  - [x] Evaluate note storage, sync providers, and privacy boundaries [#32]
- **Dependencies:** M00 gating and service contracts, plus account bindings only
  for provider-backed notes. Local notes require no cloud account. Mail,
  contact, and task links remain optional and preserve source permissions.
- **Acceptance:** Users can create, edit, organize, and find notes; understand
  where each note is stored and whether it is synchronized; and recover from
  storage or sync errors without losing work. Any provider and attachment
  behavior is verified before support is claimed.
- **Tracker:**
  [Notes milestone](https://github.com/mikepadiernos/opus-mc/milestone/6)

#### M06: Tasks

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
  1. [ ] **Task store audit** (P1, S; [#31]): verify an existing to-do store and
         the inherited create-to-do viewer plugin.
  2. [ ] **Task lists and lifecycle** (P1, M; [#28]): in a list view, create,
         edit, complete, reopen, and remove tasks while showing list ownership
         and state. Nextcloud task lists arrive through the DAV resource, as in
         the [Nextcloud plan](integrations/nextcloud.md). The Tasks workspace
         ([#303]) creates, edits, completes, reopens, and deletes tasks
         through Akonadi, offline first; the M00 accordion remains.
     - [x] Use the M00 accordion component: Today, Overdue, and Scheduled as
           pinned views, sources as sections, and task lists or categories as
           rows with their colors. Sources as sections ([#556]); **All Tasks**,
           **Today**, **Overdue**, and **Scheduled** pinned above them with
           counts ([#564]).
     - [x] Group a list by due date in date accordions, with Completed closed by
           default ([#303]): Overdue, Today, Upcoming, No Due Date, and
           Completed, with counts.
     - [x] A **Local Tasks** list that needs no account, created on first use
           and listed first ([#373]). Tasks share **Local Calendar**: KDE's
           single-file iCalendar resource cannot hold tasks without events, so
           a separate file would show in both lists.
  3. [ ] **Quick entry and message-to-task** (P2, S; [#33]): provide quick entry
         and an explicit message-to-task action that retains source context.
     - [x] Quick entry with a trailing due date and priority ([#351]), such
           as "Call Ada tomorrow !1".
     - [ ] Message-to-task.
  4. [ ] **Daily-overview tasks** (P2, S): carried from Plasma Impresario; show
         due and overdue tasks alongside flagged mail. Mail follow-up flags stay
         separate from to-do records, as the
         [layout contract](development/layout.md#feature-panes-and-data-flow)
         requires.
  5. [ ] **Planning details** (P2, M; [#28]): support due dates, priority, tags,
         and reminders only where verified services can persist and deliver
         them.
     - [x] Due dates and priority ([#303]).
     - [x] Tags ([#343]): saved as the task's categories. The tag box lists
           only the tasks with the chosen tag ([#459]).
     - [x] Reminders ([#343]): at 09:00 on the due date or days before,
           shown by KDE's reminder service.
  6. [ ] **Agenda and sync** (P2, M; [#33]): show tasks alongside calendar items
         when available; make offline changes, conflicts, and sync failures
         visible.
  7. [ ] **Spreadsheet view** (P2, M; [#128]): a table over the same tasks, with
         columns for title, status, dates, priority, progress, tags, list, and
         linked items. See [Tasks](philosophy/design.md#tasks).
     - [ ] Show, hide, reorder, and resize columns; sort, filter, and group.
           The **Table** view ([#485]) shows, hides, reorders, resizes, and
           sorts columns, filtered by tag; grouping remains.
     - [x] Edit cells in place from the keyboard, and edit several rows at once
           ([#514]).
     - [x] Export as CSV ([#485]): the table's tasks as sorted, with the shown
           columns in their order.
  8. [ ] **Links and capture** (P2, M; [#128]): capture from a message, a note
         checklist item, an event, or a contact, each linking back to its
         source, and show linked items through M08's connected records.
  9. [ ] **Kanban view** (P3, M): evaluate an optional board as an alternate
         view of the same tasks; the list view remains, and the board must not
         be the only way to access or update tasks.
     - [x] The board with user-selectable status columns ([#516]).
     - [x] Let users choose list or Kanban presentation and configure useful
           status columns without creating a second task model ([#516]).
     - [ ] Columns by status (default), priority, list, or tag; moving a card
           changes that field with undo, and card order is only a view setting.
           Status, priority, and tag columns, with undo, are done ([#516]);
           columns by list remain.
     - [ ] Nextcloud Deck boards with their stacks as columns; moving a card
           moves it between stacks on the server ([#374]). The Deck resource
           keeps each task's stack and moves the card when it changes
           ([#455]); the columns remain.
- **Implementation path:** verify an existing to-do store; ship list-based
  capture and lifecycle first; add Kanban as an alternate view of the same
  tasks; add reminders and mail/calendar handoffs only where supported.
- **Tracked planning work:**
  - [ ] Audit inherited KDE PIM task capabilities [#31]
  - [x] Define task capture, lifecycle, reminders, and agenda views [#28]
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
  - Apply
    [R26](philosophy/inspirations.md#r26-optional-mail-tabs-with-safe-placement)
    for optional tabs that never discard unfinished work.
  - Apply
    [R27](philosophy/inspirations.md#r27-command-discovery-follow-up-and-snooze)
    for a command palette, and
    [R18](philosophy/inspirations.md#r18-network-access-state-and-offline-start)
    and
    [R19](philosophy/inspirations.md#r19-capability-gated-server-behavior-and-submission)
    for network status and server-aware view options.
- **Implementation candidate features:**
  1. [ ] **Shell acceptance baseline** (P1, S; [#12], [#19]): record the current
         main-window behavior with acceptance tests before changing it, and
         inventory KMail's folder-list and preview-position options. Migrate
         settings and saved window state only after the new behavior is tested.
     - [ ] Apply the [Classic naming](philosophy/design.md#classic-naming) rule:
           every KMail-like presentation, layout, or preset is named
           **Classic**, never "KMail", and stays available and reversible.
     - [ ] Add a **Classic** preset that switches the folder list, main toolbar,
           quick search, thread rows, window layout, and settings sidebar to
           their Classic choices in one step, and back.
  2. [ ] **Primary-column accordions** (P1, S; partly done): keep Unified first,
         with reorderable account sections below it. The presentation, exclusive
         sections, and reordering are delivered ([#56], [#69]); M01 owns unified
         folder roles, custom views, and subscribed folder scope. Follow the
         [accordion contract](philosophy/design.md#primary-column-mail-accordions).
     - [ ] Verify keyboard and pointer reordering, and order and expansion
           across refresh and restart.
     - [ ] Verify that header activation never changes the mail scope or
           triggers a message action.
     - [x] Delivered ([#219]): folder icons under the accordions default to 16
           px. The inherited folder view's Icon Size setting (16, 22, or 32 px)
           is also offered from the View menu, and the default applies once per
           profile without overriding a saved choice. The folder list's header
           context menu changes the size as before, but its change shows in the
           View menu after a restart.
     - [ ] Add next and previous account commands that switch sections without
           reconnecting.
     - [ ] Show Snoozed's three folders (M01's Snoozed folders) in place of the
           **Open Snoozed** button; the **Open** button stays for other leaf
           sections.
  3. [ ] **Thread and selection commands** (P1, S; [#88], [#89]; partly done):
         keep the inherited Expand and Collapse Thread (`.`, `,`), Expand and
         Collapse All Threads (Ctrl+`.`, Ctrl+`,`), and Select All (Ctrl+A)
         bindings. See the
         [shell carryover](parity/plasma-impresario.md#shell-and-navigation).
     - [x] Add Alt+Up and Alt+Down thread stepping ([#88]).
     - [x] Add Select Thread, Select Similar, and Invert Selection ([#89]).
     - [ ] Verify reader Space paging before planning it.
  4. [ ] **Feature selector and entry points** (P1, M; [#12]; partly done):
         expose optional calendar, contacts, news, notes, and tasks through
         M00's feature registry without coupling availability to mail. Do not
         duplicate flags or the Global Accounts window in Settings. Follow the
         [selection contract](philosophy/design.md#keyboard-feature-selection).
     - [ ] A visible, accessible feature-selector control on the toolbar.
     - [ ] Left from the primary column opens it; Up/Down chooses, Enter
           activates, and Escape or Right returns without switching.
     - [ ] Explain unavailable features without activating them, and keep each
           feature's navigation context.
     - [x] Feature workspaces open in the main window in place of Mail, through
           a workspace stack that creates each one on first use and blocks mail
           shortcuts while Mail is hidden. Contacts is the first ([#127]).
  5. [ ] **Movable/editable main toolbar** (P1, M; partly done): default to the
         left, with top, bottom, left, and right docking. Reuse KDE's existing
         toolbar editor and action registry; follow the
         [toolbar contract](development/layout.md#movable-editable-toolbar).
     - [ ] Verify the left-docked default ([#81]) and its one-time application
           to existing profiles ([#85]) in a build.
     - [x] Replace the inherited KMail actions with the default button set: the
           hamburger menu, Mail, Calendar, Contacts, News, Tasks, Notes, an
           expanding spacer, Sync, and the Application menu. Implemented in
           [#111] with offscreen tests; the inherited buttons stay available in
           Configure Toolbars. Verify in a real Plasma session.
     - [ ] Drag-to-dock and keyboard placement for all four edges.
     - [ ] Add, remove, and reorder buttons, separators, and orientation-aware
           spacers through `KEditToolBar`.
     - [ ] Placement and button locking.
     - [ ] Restore Default Toolbar.
     - [ ] A **Classic** button set that restores the inherited buttons, offered
           beside Restore Default Toolbar.
     - [ ] Apply M00's sidebar icon and label settings in every docking
           position.
  6. [ ] **Region focus and shortcuts** (P2, S;
         [region focus](philosophy/design.md#region-focus-and-shortcuts-proposed)):
     - [x] F6 and Shift+F6 in screen order, mirrored for right-to-left layouts
           ([#367]): the shared column navigation cycles the columns of Mail
           and every area, wrapping around, in their reading order.
     - [x] Escape from the preview or a panel returns to the list ([#367]):
           in a column after the list, outside text fields; in the folder
           list and message list, Escape still aborts the current operation.
     - [ ] Find goes to the search field, or the reader's find bar from the
           preview.
     - [x] A searchable Keyboard Shortcuts window: inherited, **Settings >
           Configure Keyboard Shortcuts…** has a search field ([#367]).
     - [ ] Remember folder expansion per account.
  7. [ ] **Accordion appearance and account colors** (P2, M;
         [accordion appearance](philosophy/design.md#accordion-appearance-and-account-colors-proposed)):
         present the accordions like the Aqua Mail account list, with Unified
         Mailboxes as its Smart Folder and Snoozed in its Drafts position. The
         header is app-owned code, so this needs no upstream change.
     - [ ] Pinned sections as inset rounded tiles with icon, title,
           `unread / total` count, and chevron.
     - [ ] An Accordion style setting: Cards (this presentation, the default) or
           Flat (the shared design system's flat headers with right and down
           chevrons). Build both on the M00 shared accordion component.
     - [ ] Account headers with a per-account sync button and progress
           indicator, last successful sync time, unread count, and an up or down
           chevron.
     - [ ] Account problems: a warning mark with the last good sync time and a
           banner row with the reason that opens the operations center.
     - [ ] Folder rows with role icons and `unread / total` counts; optional
           folder color marks.
     - [ ] Account colors from a palette, a custom color, or None: a filled
           header with dark or light text at 4.5:1 contrast or better, a stripe
           in high-contrast schemes, and the same color on unified message rows.
           Saved by account identifier.
     - [ ] Settings: dividers between sections (on), lines between folders
           (off), account colors as fill, stripe, or off (fill), folder colors
           (off), and the last sync time (on).
     - [ ] Record each account's last successful sync time from the agent
           status, after verifying what the resource reports.
  8. [ ] **Sync control and Application menu** (P2, M;
         [control roles](development/layout.md#control-roles)):
     - [ ] A Sync button scoped to the active feature and its selection, never
           widened silently to every account.
     - [ ] An Application menu with Network, Activities (with a heartbeat and a
           text equivalent), History, and Logs only when debugging is enabled.
  9. [ ] **Status bar** (P2, M;
         [status bar](philosophy/design.md#status-bar-proposed)): show each item
         only while it applies.
     - [ ] Connection state and background-account alerts. **Offline** and
           **No network**, and the count of changes waiting to sync, are in
           the status bar ([#320]), as is an alert for accounts that need
           attention ([#339]).
     - [x] Operations, Outbox, and Sign In buttons backed by the M01 operations
           center. Operations and Outbox are in ([#320]), and **Sign In** while
           an account's server refuses its sign-in ([#458]).
     - [x] Per-account sync progress and last successful sync ([#458]), also
           in the Accounts window; the last sync is kept on this computer and
           shown offline.
     - [x] Pending keys of a multi-key sequence ([#458]).
  10. [ ] **Vim-style key hints and remapping** (P2, M): M00's column navigation
          provides h/j/k/l alongside arrow keys; this item makes the bindings
          discoverable and adjustable without intercepting text entry or
          overriding saved bindings. Follow the
          [keyboard contract](development/layout.md#keyboard-workflow).
      - [ ] Remappable bindings, with conflicts shown. The navigation letters
            can be chosen ([#560]), and repeated ones are refused; showing
            clashes with single-key shortcuts remains.
      - [ ] Key-hint discovery, and an optional which-key hint that is off by
            default.
  11. [ ] **Command palette** (P2, M;
          [R27](philosophy/inspirations.md#r27-command-discovery-follow-up-and-snooze)):
          list the actions valid in the current context by name with their
          shortcuts, complementing menus and the Keyboard Shortcuts window.
      - [x] Inherited ([#363]): the main window is a `KXmlGuiWindow` that
            calls `createGUI()`, so KDE Frameworks' `KCommandBar` lists its
            actions with their shortcuts under **Help > Find Action…**
            (Ctrl+Alt+I).
      - [ ] List the area workspaces' own actions, such as News' shortcuts,
            which are kept in their own collections.
  12. [ ] **Window regions and arrangements** (P2, L;
          [window regions](philosophy/design.md#window-regions-and-layouts-proposed)):
          configure navigation, message list, reader, and optional panels; save
          and restore layouts without losing selection context.
      - [ ] Carry over the inherited KMail splitter sizes on first use.
      - [ ] Compact, wide, and one-at-a-time arrangements, keeping account,
            folder, selection, and focus. One at a time is done ([#562]);
            compact and wide as named arrangements remain.
      - [ ] Compact, Comfortable, and Focus presets.
      - [ ] Per-arrangement region sizes and panel placement.
      - [ ] An optional header with account, folder, and status, off by default.
      - [ ] A **Classic** arrangement preset that restores the inherited panes
            and splitter positions.
  13. [ ] **Search and Status filters toolbars** (P2, L; [#237], [#371];
          [quick search](philosophy/design.md#quick-search-and-filter-tabs-proposed)):
          split the message list's quick-search row into two toolbars. The
          Search toolbar holds the search field, its clear button, and the
          **Show or Hide search command line** button. The Status filters
          toolbar holds Unread, Replied, Forwarded, Important, Action Item,
          Watched, Ignored, Has Attachment, Has Invitation, Spam, and Ham. The
          row comes from messagelib, where the toggles are fixed, private
          buttons. The status filters are actions, and the Search and Status
          filters toolbars and their editor exist ([#237]).
      - [ ] Adapt messagelib's search row in the app, with no messagelib change
            ([#237]). Each status action clicks messagelib's own button by its
            status id, so the list filters as before, and the row's buttons are
            hidden; a test runs against messagelib's real search row. The
            search field needs no change either: messagelib reaches its row
            through a pointer, so the row moves into the Search toolbar and
            back unchanged.
      - [ ] Show the Search toolbar above the message list by default, movable
            to any column like the other column toolbars (item 19). Built
            ([#237]) above or below the message list:
            `KMail::SearchFieldAction` shows the current tab's search row in
            the first visible toolbar holding it, and returns it to its tab
            when hidden or removed. Other columns remain.
      - [ ] Register Lock search, saved filters, and each status toggle as
            actions shared with menus, shortcuts, and the command palette.
            Built ([#237]): the eleven status toggles, **Lock Search**, and
            **Saved Filters** are actions in **View > Search and Filters**; the
            field's own lock and saved-filters buttons are taken out of it and
            still work through them. Command palette entries remain.
      - [ ] Add the Status filters toolbar, off by default. When turned on, it
            can be placed in any column. Its setting is not offered while filter
            tabs (item 17) are on. Built ([#237]), above or below the message
            list, with icon size, labels, Restore Default, and Hide in its
            context menu; other columns and the filter-tabs rule remain.
      - [ ] Add, remove, and reorder its buttons, separators, and spacers in the
            toolbar editor, including Clear filters, Sort, Show Related, and
            Select Similar. Built ([#237]): **Configure Toolbar…** in its
            context menu and **View > Search and Filters > Configure Status
            Filters Toolbar…** open `KMail::MessageListToolBarEditor`, which
            offers the search field and the status filters, then every named
            action. Clear filters, Sort, Show
            Related, and Select Similar are not actions yet.
      - [ ] Use symbolic icons with their own icon-size setting, separate from
            the sidebar, and optional labels beside the icons.
      - [ ] Restore Default without clearing the current search: the Search
            toolbar returns above the list with its three items, and the Status
            filters toolbar to its eleven toggles, turned off. Save both in the
            app-owned profile. Built ([#237]): each toolbar's Restore Default
            keeps it shown; the Search toolbar's three items are its search
            row, with the clear and search command line buttons in the field.
      - [ ] Test that moving, hiding, or editing never changes the active search
            or filters, and that the search field keeps its own typing and
            Escape.
      - [x] A **Classic** placement with the field, Lock search, saved filters,
            and status buttons together in one row above the list. Built
            ([#237]): **View > Search and Filters > Classic Search Row**, kept
            in `[MessageListSearch] Classic`.
  14. [ ] **Contextual panels** (P2, L;
          [contextual panels](philosophy/design.md#contextual-panels-proposed)):
          Attachments is the only default panel, so the default window matches
          the **Classic** layout.
      - [ ] Attachments, then Message details, Contacts, Related messages,
            Search results, and Daily overview.
      - [ ] Placement, fixed order, and hide-when-empty from the View menu.
      - [ ] Loading, empty, and unavailable states; panels never download
            headers or bodies.
      - [ ] The dense processing layout from M01's fast triage.
  15. [ ] **Server-aware view options** (P3, S;
          [R19](philosophy/inspirations.md#r19-capability-gated-server-behavior-and-submission)):
          hide read messages and show only subscribed folders, where the server
          and folder model support them.
  16. [ ] **Optional mail tabs** (P3, M;
          [mail tabs](philosophy/design.md#optional-mail-tabs-proposed)): build
          on the inherited message-list tabs, off by default.
      - [ ] Labeled, closable, keyboard-reachable tabs with their own context.
      - [ ] Tab bar placement in any region, hidden, or collapsed with one view.
      - [ ] Never discard drafts, queued sends, or unsaved edits on close.
  17. [ ] **Filter tabs** (P3, M;
          [filter tabs](philosophy/design.md#filter-tabs)): an optional strip of
          filter tabs (All, Unread, Flagged, With attachments, and saved
          filters) below or above the message list, off by default. Builds on
          item 13's status-filter actions and M01's filters.
      - [x] A View setting to turn the strip on or off without losing the active
            filter. Turning it on hides the status-filter toolbar and removes
            that toolbar's setting; turning it off restores the toolbar as it
            was. Built ([#237]): **View > Search and Filters > Show Filter
            Tabs**, kept in `[FilterTabs]`.
      - [x] Tabs with icons and labels, and a setting to hide labels so tabs
            show icons only. Labels stay as tooltips and accessible names
            ([#237]).
      - [x] **All** first and fixed; selecting a tab applies its filter to the
            current folder without moving mail, changing flags, or running
            rules. `KMail::FilterTabBar` sets the status filters through their
            actions and follows them ([#237]).
      - [x] **Save as Tab** from the current search, backed by messagelib's
            saved filters. Tabs can be renamed, recolored, reordered, and
            closed, with Restore Default. Built ([#237]): a tab keeps the
            search text and status filters, in `[FilterTabs]` rather than
            messagelib's saved filters, whose other search options are private
            to messagelib; recoloring is built in [#452].
      - [x] Optional colors, never the only way to tell tabs apart. Built
            ([#452]): **Tab Color** in a tab's context menu, None or a small
            palette, drawn as a stripe beside the icon and label, outlined below
            3:1 contrast and in high contrast.
      - [x] Scroll buttons for first, previous, next, and last tab when the
            strip overflows, and shortcuts that do not clash with mail tabs.
            Built ([#452]): the strip's scroll buttons, **Next Filter Tab** and
            **Previous Filter Tab** on Alt+Page Down and Alt+Page Up (mail tabs
            keep Ctrl), and Home and End for the first and last tab.
      - [ ] Optional counts from statistics already loaded; never fetch messages
            to count them.
      - [x] Remember the active tab per folder, and explain a filter a folder
            cannot apply. Built ([#452]): `KMail::FilterTabMemory` keeps each
            folder's tab by collection id in `[FilterTabsPerFolder]`; a tab
            that cannot filter the folder falls back to **All** with a status
            message.
  18. [ ] **Appearance and theme layers** (P3, L;
          [theme layers](philosophy/design.md#theme-layers-and-text-proposed),
          [preferences](philosophy/design.md#preferences-and-notifications-proposed)):
          follow Plasma defaults and support accessible density, focus, and
          scaling with reversible preferences.
      - [ ] Recovery options first: `--reset-appearance` and
            `--no-workspace-appearance`.
      - [ ] Layers: Plasma defaults, a theme profile, workspace overrides, then
            an optional stylesheet.
      - [ ] Color presets, a color editor, and an app accent with contrast
            checks.
      - [x] Follow the Plasma color scheme and accent automatically
            ([#430]): **Appearance > Colors > Color scheme** is **Plasma
            (automatic)** by default, the same setting as **Settings > Window
            Color Scheme**, and **Use the Plasma accent color** (on) keeps the
            Plasma accent with a scheme chosen for the app, as Plasma's color
            settings apply it, following later accent changes.
      - [ ] Account and folder colors, never as the only identifier.
      - [ ] Per-area fonts, spacing, and animation speed. The message list's
            row spacing is built ([#223], [#423]): Classic, Default (2 px
            added to each row, the default), or Comfort (5 px), without
            changing messagelib. Horizontal spacing belongs to the Opus MC
            message list (item 15 of M01): messagelib's hit test lays out items
            from both edges of a column, so sideways shifts cannot be mapped
            back for clicks.
      - [ ] Settings that explain inheritance.
      - [ ] A setting, on by default, to turn off lines, dividers, and borders
            across the app, such as the calendar grid. Implemented ([#376]);
            not yet checked with Breeze in a real Plasma session.
  19. [ ] **Toolbars and customization mode** (P3, L; [#371];
          [toolbars](philosophy/design.md#toolbars-and-customization-proposed)):
      - [ ] Column toolbars at the top or bottom of any column, including the
            reading pane and the columns of other workspaces, with **Move To**
            for placing them without dragging.
      - [ ] Custom toolbars: create, rename, delete, edit, and place them like
            the built-in ones, saved in the app-owned profile.
      - [ ] A full-height main-toolbar placement.
      - [ ] One customization mode for panels, toolbars, and items, including
            sliding or floating panels.
  20. [ ] **Navigation history** (P3, M;
          [control roles](development/layout.md#control-roles)): back and
          forward through visited folders and messages from the History entry,
          kept distinct from diagnostic logs and private message content.
  21. [ ] **Saved workspaces and project context** (P3, L; [#14]): retain
          mail/PIM collection references, search scopes, task list/Kanban
          choice, and appearance in local workspaces. Define selective
          apply/cancel and independent-window behavior before the
          [optional Activity adapter](integrations/workspace-activities.md);
          never retarget existing drafts or treat a workspace as an access
          boundary.
      - [ ] Save and restore local workspaces.
      - [ ] Selective apply and cancel; independent windows.
      - [ ] Suggest a workspace sender identity for new drafts only, kept
            visible and confirmable.
      - [ ] Keymap export and import.
  22. [ ] **Touch gestures** (P3, S): optional gestures on touch-capable devices
          that never replace keyboard or pointer actions or interfere with
          scrolling.
  23. [ ] **Qt Quick/Kirigami evaluation** (P3, M): optionally prototype one
          isolated view, such as the daily overview, with a Widgets fallback.
          Adopt it only if it passes theming, accessibility, scaling, and
          packaging gates; see the
          [language and UI options](development/language-and-ui-options.md).

  Across all items, keep pane visibility, sizing, density, shortcuts, theme
  overrides, and saved layouts user-controlled, reversible, and migratable from
  inherited preferences. Use documented desktop handoffs; require review for
  file sharing and never access another application's private data.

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
  - [x] Replace the main toolbar's inherited buttons with the default set [#111]
  - [x] Add News to the main toolbar feature buttons [#121]
  - [x] Normalize icon sizes across the app [#213]
  - [x] Show and hide main window areas and folder sections [#214]
  - [x] Add keyboard shortcuts to show and hide main window areas [#215]
  - [x] Default accordion folder icons to 16 px [#219]
  - [x] Add Alt+Up and Alt+Down thread stepping [#88]
  - [x] Add Select Thread, Select Similar, and Invert Selection [#89]
  - [ ] Add search and status toolbars, and custom toolbars in any column [#371]
- **Dependencies:** M00 core shell/activation contracts and the inherited
  interface; preserve settings and consume shared feature/account availability.
  Add feature entry points only when their capabilities are verified.
- **Acceptance:** Users can identify context and navigate essential workflows
  accessibly; chosen layouts persist across restart; optional integrations
  remain understandable when unavailable. The feature selector opens from the
  primary column and returns focus predictably. Accounts cannot move above
  Unified; header activation and folder selection remain distinct, and restoring
  order never changes mail or sender identities.
- **Tracker:**
  [Workspace milestone](https://github.com/mikepadiernos/opus-mc/milestone/5)

#### M08: Integrations

**Project:** [M08 parent issue][#34] |
[GitHub milestone](https://github.com/mikepadiernos/opus-mc/milestone/9)

- **Goal:** Provide optional, dependable handoffs to KDE desktop services,
  providers, files, and documented companion-app workflows; deeper integration
  with KDE Frameworks, Plasma, and KDE Gear applications; and optional Nextcloud
  data sources kept locally through Akonadi.
- **Scope:** Inventory supported services and define discovery, ownership,
  permissions, user consent, error handling, and safe fallback behavior. Keep
  integrations optional; do not duplicate a sync engine or share private
  application data. Includes optional Nextcloud calendar, tasks, contacts,
  notes, and news, managed locally through Akonadi, and mail support through
  contacts, invitations, and files; mailboxes stay on IMAP.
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
  - Follow the [KDE integration plan](integrations/kde.md) for KDE Frameworks,
    Plasma, KDE Gear, and KDE services.
- **Implementation candidate features:**
  1. [ ] **Desktop service inventory** (P1, S; [#38]): discover and use verified
         desktop services, file/URL handlers, notifications, and account
         context.
     - [ ] Verify the inherited tray, start-hidden (`--startintray`), and
           task-manager unread count.
     - [ ] Record which services are available and how each fails.
  2. [ ] **Default application selection** (P1, S; [#48]): provide opt-in,
         per-user email-handler and future format handoffs through M00's
         registration/restoration plumbing. Add choices only for enabled,
         implemented, verified handlers; never claim unsupported formats or
         change preferences during ordinary installs.
  3. [ ] **`mid:` and `--message-id` activation** (P2, S): route external
         Message-ID links to M01's account-aware lookup.
  4. [ ] **KDE file handoffs** (P2, M): Show in Folder, Open With, KIO files,
         and the portal file chooser for attachments and the composer.
  5. [ ] **Plasma Search (KRunner) provider** (P2, M): return results from the
         existing index within the
         [R10](philosophy/inspirations.md#r10-kde-integration-and-future-suite-boundaries)
         boundaries.
  6. [ ] **Activity-linked projects** (P2, L; [#39]): use optional, app-owned
         Activity-to-workspace mappings after M07 restoration. Follow the
         [workspace plan](integrations/workspace-activities.md).
     - [ ] Mappings with Apply/Dismiss, manual apply, and selective restoration.
     - [ ] Preserve unavailable targets and current work.
     - [ ] Manage associations: list Activities with a link to Plasma's Activity
           settings, edit, unlink, scoped reset, and separate delete.
     - [ ] Show when the desktop Activity and the local workspace differ.
     - [ ] Explicit project attach, save, and reveal handoffs; defer automatic
           folder discovery until a public contract exists.
  7. [ ] **Nextcloud services with local management** (P2, L; [#374]): make a
         Nextcloud server on the same computer, the local network, or the
         internet a native source for calendar, tasks, Deck boards, contacts,
         notes, and news, all set up from one account, and support mail with
         contacts, invitations, and files. Data is kept locally by Akonadi, with
         offline changes, sync state, and confirmed server-side collection
         changes. Off by default; no feature depends on it. Follow the
         [Nextcloud plan](integrations/nextcloud.md). `opus-fm` keeps Nextcloud
         file browsing and shares.
     - [ ] Add a disposable Nextcloud test server with Calendar, Contacts,
           Tasks, Deck, Notes, and News to the M00 local services ([#43]).
     - [ ] Nextcloud accounts in the M00 Accounts window: Login Flow v2 with the
           app password in the KDE wallet, KDE Online Accounts entries after
           opt-in, a capability and app-version check, every available service
           selected for the user to confirm, and removal that offers to revoke
           the app password. Built ([#374]): **Add Account > Nextcloud
           Account…** signs in with Login Flow v2, checks the capabilities and
           probes News, and lists Calendar and Tasks, Contacts, News, Notes,
           and Deck, the ones it can sync selected. The app password goes to
           the system keychain. Removing the last account of a sign-in offers
           to revoke its app password. KDE Online Accounts entries are built
           too ([#455]), when KAccounts is available: **Add Account >
           Nextcloud from Online Accounts…** asks once, then lists the
           Nextcloud and ownCloud accounts there and sets up the services
           chosen for one, never revoking its password. A Plasma session check
           remains.
     - [x] Adopt an existing Nextcloud News account ([#297]) into the Nextcloud
           account for the same server and user, keeping its local copy: the
           account with the same `ServerUrl` and `UserName` takes the new app
           password instead of a second account being created ([#374]).
     - [ ] Calendars and task lists through the Akonadi DAV resource's Nextcloud
           profile, shown in the M02 and M06 workspaces with their source. The
           account is created ([#374]): one DAV resource named "Nextcloud (user
           on host)" with the CalDAV and CardDAV addresses under
           `/remote.php/dav`, keeping every event offline. The packaged runtime
           now allows the DAV resource; a Plasma session check remains.
     - [ ] Address books through the same resource, feeding M03, recipient
           completion, and the message Contacts panel.
     - [ ] Mail support: Nextcloud contacts for completion, CalDAV scheduling
           for invitations, and files for attach, link, and save (item 13).
           Mailboxes stay on IMAP.
     - [ ] Local management: per-service sync status, pending changes, and
           conflicts; offline edits; local storage use with **Clear Local
           Copy**; pause and resume; and on-demand or scheduled sync.
     - [ ] **Available offline**, per account with service and collection
           overrides: each sync pulls the complete data locally through the
           Akonadi cache policy, so it stays usable and current as of the last
           sync without internet. Akonadi's per-profile store (SQLite by
           default) is the local database; Opus MC adds no database or cache of
           its own. Offline creates, edits, and deletes are queued, survive
           restart, and sync in order when the connection returns, with
           conflicts and rejected changes shown. On by default for calendar,
           tasks, contacts, and notes; news keeps 30 days and starred items.
     - [ ] Server collections: create, rename, and delete calendars, task lists,
           address books, note categories, and news folders and feeds, each
           confirmed and naming who else sees a shared collection.
     - [x] Notes through a new Akonadi resource for the Nextcloud Notes API,
           with ETag conflict detection (feeds M05; [#455]), added from the
           Nextcloud sign-in.
     - [x] News through a new Akonadi resource for the Nextcloud News API,
           syncing feeds and read and starred state (feeds M04; [#182],
           [#189]).
     - [ ] Deck through a new Akonadi resource for the Deck API: boards as task
           lists, stacks as Kanban columns, and cards as tasks (feeds M06).
           The resource is built ([#455]): boards are task lists, cards are
           tasks with their stack kept, offline changes are replayed in order,
           and a card changed on the server meanwhile keeps both versions. It
           is added from the Nextcloud sign-in. Stack columns in the Tasks
           board and a real-server check remain.
     - [ ] An optional second address for the same server, such as a home
           network address and a public one, used only after confirming the
           server and user match, without downgrading TLS (P3).
  8. [ ] **Connected records across the suite** (P2, L; [#128]): link messages,
         events, tasks, notes, contacts, news articles, and opus-fm files, and
         show the links in every feature. See
         [connected records](philosophy/design.md#connected-records-across-the-suite-proposed).
     - [ ] Stable identifiers: Message-ID, iCalendar UID, vCard UID, vault path,
           feed item, and file location; never Akonadi item numbers.
     - [ ] Links stored in the records where the format allows (Markdown links,
           `RELATED-TO`, `URL`, `ATTACH`); messages are never modified.
     - [ ] A linked-items panel in every workspace, with missing targets
           reported.
     - [ ] Capture flows: message to task, note, or event; note checklist to
           task; event to journal note; contact to note. Each previews the
           destination and content and links back.
     - [ ] opus-fm: the shared notes vault, file links opened through standard
           desktop interfaces, and a documented interface for opus-fm to open a
           linked message or task.
  9. [ ] **Deeper KDE integration** (P2, L): use KDE Frameworks, Plasma, KDE
         Gear applications, and KDE services under Opus MC's own identity and
         Akonadi instance. Follow the
         [KDE integration plan](integrations/kde.md).
     - [ ] Verify the inherited message add-ons in an Opus MC profile:
           invitations, travel bookings, wallet passes, vCards, and Markdown.
     - [ ] Plasma: grouped notifications with actions bound to the announced
           messages, jump-list actions for each feature, job progress, and the
           panel calendar reading the active profile instead of the default
           Akonadi instance.
     - [ ] Frameworks: a Purpose **Share** menu, KJobWidgets progress, KHolidays
           in the calendar, Solid power and network state for sync, and optional
           KGlobalAccel shortcuts; then KNewStuff downloads and KPeople (P3).
     - [ ] KDE Gear handoffs: KDE Itinerary's **Add to Calendar** into Opus MC's
           calendar, KDE Connect send-to-phone, Kleopatra key management, KParts
           attachment previews, a Spectacle screenshot attachment, and an
           Akregator OPML import into News.
     - [ ] Portals for file choosing, links, screenshots, and background
           running, so non-Plasma sessions work the same way.
  10. [ ] **Recent-resource reporting** (P3, S): an opt-in setting, off by
          default, with its own consent, kept separate from Activity
          associations.
  11. [ ] **Companion interoperability** (P3, M): define versioned, validated
          data contracts for any shared profiles or file-to-mail actions; do not
          access private stores or configuration.
      - [ ] Share theme profiles and keymaps with Plasma Opus through versioned
            files (Impresario #486, #487).
      - [ ] Align search query syntax with `opus-fm` where it fits mail.
  12. [ ] **Find Saved Files** (P3, M): find saved attachments through Baloo, in
          coordination with `opus-fm`.
  13. [ ] **Optional file access and sharing** (P3, L; [#41]): select files or
          destinations, show permissions, and require review before upload or
          link creation. Never silently upload, widen sharing, or create a
          separate asset catalog. Build Nextcloud file handoffs on the account
          from item 7, after the handoffs above are verified; see the
          [Impresario carryover](parity/plasma-impresario.md#nextcloud).
      - [ ] Provider sign-in and disconnect, using KDE Online Accounts where
            available.
      - [ ] Browse without blocking mail; attach files or insert existing links.
      - [ ] Save attachments with explicit destinations, without overwriting.
      - [ ] Transfer progress, cancellation, and Retry in the operations center.
      - [ ] Warn before sending links whose permissions or expiry prevent
            access.
      - [ ] A `--nextcloud-share` handoff.
  14. [ ] **Plasma widgets** (P3, M): Mail Status and Mail Ticker, deferred
          until the handoffs above are verified.

  See the [desktop carryover](parity/plasma-impresario.md#desktop-integration).

- **Implementation path:** inventory KDE services and their availability;
  implement standard, user-initiated handoffs with explicit permission and
  failure states; add file sharing and companion contracts as optional,
  separately tested integrations. Deliver Activity associations after M07
  restoration, then project file handoffs; verify each app independently before
  two-app acceptance. Deliver Nextcloud services one at a time on the test
  server: account first, then calendar, tasks, and contacts on the existing DAV
  resource, then notes, news, and Deck once their resources exist.
- **Tracked planning work:**
  - [ ] Inventory supported KDE desktop and service handoffs [#38]
  - [ ] Specify optional file-provider access and sharing boundaries [#41]
  - [ ] Define Activity-linked workspace integration and companion file handoff
        contracts [#39]
  - [ ] One Nextcloud account for calendar, contacts, tasks, Deck, notes, and
        news [#374]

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
  Nextcloud services name their server and account, keep local copies usable
  offline, never report a local save as synced, and never change server
  collections without confirmation.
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
  1. [ ] **Caveat triage** (P1, S): triage every open caveat, record verified
         limitations, and reconcile docs that disagree about current behavior.
  2. [ ] **Test and evidence coverage** (P1, M): map implemented workflows to
         automated or repeatable manual checks for success, cancellation,
         partial failure, recovery, persistence, and cross-feature interaction
         using isolated fixtures and synthetic data.
     - [ ] Consume M00's opt-in local protocol fixtures [#43] for IMAP/SMTP and
           future KDE PIM integration checks.
     - [ ] Add repeatable full-client connect/read/triage/reply scenarios with
           synthetic mail, observable delivery, and diagnostic evidence.
  3. [ ] **KDE library compatibility** (P1, M): Opus MC no longer tracks
         upstream KMail. Before each release or package, build and test against
         the distribution's KDE libraries (messagelib, Akonadi, the PIM
         libraries, and Frameworks), including the tests that run against
         library internals, and confirm the fallbacks to inherited behavior.
  4. [ ] **Release readiness** (P1, M; [#37]): document verified limitations and
         require relevant automated and real-Plasma checks before support
         claims; report unavailable tools and untested environments rather than
         implying full coverage. Missing required desktop/provider checks block
         that capability's release claim, not unrelated development.
     - [ ] Separate headless, disposable-server, real-Plasma, and live-provider
           evidence per capability.
     - [ ] Fold Impresario's real-session checks (its M14) into each
           capability's release claim rather than a late milestone.
     - [ ] Define the release gate and criteria.
  5. [ ] **Accessibility and localization** (P2, M; [#40]): verify
         keyboard/focus, assistive technology, contrast, scaling, reduced
         motion, right-to-left layouts, and translated long strings across
         representative layouts and supported desktop environments.
     - [ ] Run the scale and contrast matrix: 800x600 to 2560x1440, large text,
           200%, and high-contrast schemes.
     - [ ] Run the AT-SPI scenarios from M00.
  6. [ ] **Performance and reliability** (P2, M; [#36]): record reproducible
         startup, first interactive, settings, navigation, search, sync,
         recovery, and resource-use baselines on representative data, including
         cache responsiveness; optimize only measured bottlenecks.
  7. [ ] **Diagnostics** (P2, M): discoverable, redactable diagnostics behind
         the debug-only Logs entry; opening them never enables recording by
         itself.
  8. [ ] **User documentation** (P2, M): replace the legacy handbook in
         `docs/.old/` with source-verified account setup, provider, workflow,
         and troubleshooting guides.
  9. [ ] **End-to-end workflow quality** (P2, L): review cross-feature handoffs,
         rank friction by impact, align shared action/status/error patterns, and
         verify optional integrations when unavailable or failing. Cover
         Activity/project restoration, independent windows, stale offers,
         missing sources, and companion absence using the
         [suite acceptance plan](integrations/workspace-activities.md#delivery-and-verification).
  10. [ ] **Behavior-preserving code health** (P3, M; [#42]): consider bounded
          maintenance slices only when tied to verified reliability or
          testability risks; use focused regression tests, keep edge cases
          traceable, and scope broader refactors separately from feature work.
  11. [ ] **Visual effects** (P3, S): blur and opacity from the compositor,
          corner radii, and accent markers on toolbar menu buttons. Text, icons,
          and message content stay opaque, and effects suspend with
          high-contrast schemes.

  Drop the Ubuntu AppArmor profile. See the
  [quality carryover](parity/plasma-impresario.md#reliability-and-release-quality).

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

Decided:

- **Shared components:** the column navigation and the accordion component
  belong to M00 and are reused by every feature; features tailor them rather
  than building their own.
- **Classic naming:** KMail-like presentations are named Classic in the
  interface, never "KMail", and stay available and reversible. See
  [Classic naming](philosophy/design.md#classic-naming).
- **Opus MC and Classic versions:** where Opus MC offers its own version of a
  KMail view or function, the Opus MC version is the default and the original
  stays as the Classic version ([#402]). Both implement one interface over the
  same data, switching keeps the user's context, the original moves behind the
  interface first, and the Opus MC version is the default in a release only
  after it matches the Classic version's commands, performance, and
  accessibility. The message list ([#401]) is the first. See
  [Opus MC and Classic versions](philosophy/design.md#opus-mc-and-classic-versions).
- **Accordion style:** Cards is the default and Flat follows the shared design
  system. Making Cards the suite default is a change to the shared design
  system, not to this project.
- **Local-first storage:** Akonadi, with its per-profile database and cache, is
  the only local store for PIM data. Missing backends, such as Nextcloud Notes
  and News, are built as Opus MC's own Akonadi resources.
- **Independent from KMail:** Opus MC is a separate application. It does not
  track upstream KMail or wait on, or propose, changes to messagelib or KDE PIM.
  It adapts the KDE libraries it links in the app, keeps a fallback to the
  inherited behavior where it relies on library internals, and tests against
  the real libraries.
- **Local sources:** every feature has a default local source that needs no
  account and cannot be removed: Local Folders, Local Calendar (also for
  tasks), Local Address Book, Local Notes, and Local Feeds. See
  [local sources](philosophy/design.md#local-sources-proposed).
- **Column toolbars:** every toolbar but the main toolbar sits at the top or
  bottom of a column, including the reading pane, and users can add their own.
  See [toolbars](philosophy/design.md#toolbars-and-customization-proposed).
- **Nextcloud accounts:** one account sets up every service the server offers,
  Deck included, with the user confirming the selection. See the
  [Nextcloud plan](integrations/nextcloud.md).

Open:

- Which existing identifiers must remain stable, and which require migration?
- Which protocols, providers, and optional integrations can be validated without
  reducing the inherited KMail experience?
- What real Plasma sessions, providers, and data migration scenarios are
  required before release claims are made?
- For each carried Plasma Impresario feature, does inherited KMail already cover
  it, and does any gap need an Opus MC Akonadi resource rather than app code?
  Record the answer in the [carryover](parity/plasma-impresario.md) before
  opening an implementation issue.

### Related documentation

[Product scope](philosophy/scope.md) |
[Inspirations](philosophy/inspirations.md) |
[Interface design](philosophy/design.md) |
[Workspace layout](development/layout.md) |
[Feature services](development/feature-services.md) |
[Workspace and Plasma Activities](integrations/workspace-activities.md) |
[KDE integration](integrations/kde.md) | [Nextcloud](integrations/nextcloud.md)
| [Pending tasks](TODO.md) | [Caveats](CAVEATS.md) |
[Testing](testing/README.md) |
[Impresario carryover](parity/plasma-impresario.md)

### Tracking

The [project board](https://github.com/users/mikepadiernos/projects/5) owns work
status; the parent issues link the scoped sub-issues. Add each new
implementation issue to its milestone and board before adding it to a checklist.
Record unresolved verification and limitations in [pending tasks](TODO.md) and
[caveats](CAVEATS.md).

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
[#186]: https://github.com/mikepadiernos/opus-mc/issues/186
[#189]: https://github.com/mikepadiernos/opus-mc/issues/189
[#261]: https://github.com/mikepadiernos/opus-mc/issues/261
[#263]: https://github.com/mikepadiernos/opus-mc/issues/263
[#265]: https://github.com/mikepadiernos/opus-mc/issues/265
[#271]: https://github.com/mikepadiernos/opus-mc/issues/271
[#282]: https://github.com/mikepadiernos/opus-mc/issues/282
[#288]: https://github.com/mikepadiernos/opus-mc/issues/288
[#291]: https://github.com/mikepadiernos/opus-mc/issues/291
[#294]: https://github.com/mikepadiernos/opus-mc/issues/294
[#297]: https://github.com/mikepadiernos/opus-mc/issues/297
[#299]: https://github.com/mikepadiernos/opus-mc/issues/299
[#303]: https://github.com/mikepadiernos/opus-mc/issues/303
[#305]: https://github.com/mikepadiernos/opus-mc/issues/305
[#307]: https://github.com/mikepadiernos/opus-mc/issues/307
[#309]: https://github.com/mikepadiernos/opus-mc/issues/309
[#323]: https://github.com/mikepadiernos/opus-mc/issues/323
[#325]: https://github.com/mikepadiernos/opus-mc/issues/325
[#327]: https://github.com/mikepadiernos/opus-mc/issues/327
[#329]: https://github.com/mikepadiernos/opus-mc/issues/329
[#353]: https://github.com/mikepadiernos/opus-mc/issues/353
[#355]: https://github.com/mikepadiernos/opus-mc/issues/355
[#361]: https://github.com/mikepadiernos/opus-mc/issues/361
[#363]: https://github.com/mikepadiernos/opus-mc/issues/363
[#332]: https://github.com/mikepadiernos/opus-mc/issues/332
[#334]: https://github.com/mikepadiernos/opus-mc/issues/334
[#337]: https://github.com/mikepadiernos/opus-mc/issues/337
[#339]: https://github.com/mikepadiernos/opus-mc/issues/339
[#341]: https://github.com/mikepadiernos/opus-mc/issues/341
[#343]: https://github.com/mikepadiernos/opus-mc/issues/343
[#345]: https://github.com/mikepadiernos/opus-mc/issues/345
[#347]: https://github.com/mikepadiernos/opus-mc/issues/347
[#351]: https://github.com/mikepadiernos/opus-mc/issues/351
[#357]: https://github.com/mikepadiernos/opus-mc/issues/357
[#367]: https://github.com/mikepadiernos/opus-mc/issues/367
[#359]: https://github.com/mikepadiernos/opus-mc/issues/359
[#312]: https://github.com/mikepadiernos/opus-mc/issues/312
[#314]: https://github.com/mikepadiernos/opus-mc/issues/314
[#318]: https://github.com/mikepadiernos/opus-mc/issues/318
[#320]: https://github.com/mikepadiernos/opus-mc/issues/320
[#458]: https://github.com/mikepadiernos/opus-mc/issues/458
[#268]: https://github.com/mikepadiernos/opus-mc/issues/268
[#182]: https://github.com/mikepadiernos/opus-mc/issues/182
[#45]: https://github.com/mikepadiernos/opus-mc/issues/45
[#47]: https://github.com/mikepadiernos/opus-mc/issues/47
[#48]: https://github.com/mikepadiernos/opus-mc/issues/48
[#49]: https://github.com/mikepadiernos/opus-mc/issues/49
[#56]: https://github.com/mikepadiernos/opus-mc/issues/56
[#57]: https://github.com/mikepadiernos/opus-mc/issues/57
[#58]: https://github.com/mikepadiernos/opus-mc/issues/58
[#59]: https://github.com/mikepadiernos/opus-mc/issues/59
[#69]: https://github.com/mikepadiernos/opus-mc/issues/69
[#81]: https://github.com/mikepadiernos/opus-mc/issues/81
[#85]: https://github.com/mikepadiernos/opus-mc/issues/85
[#87]: https://github.com/mikepadiernos/opus-mc/issues/87
[#88]: https://github.com/mikepadiernos/opus-mc/issues/88
[#89]: https://github.com/mikepadiernos/opus-mc/issues/89
[#111]: https://github.com/mikepadiernos/opus-mc/issues/111
[#117]: https://github.com/mikepadiernos/opus-mc/issues/117
[#139]: https://github.com/mikepadiernos/opus-mc/issues/139
[#142]: https://github.com/mikepadiernos/opus-mc/issues/142
[#144]: https://github.com/mikepadiernos/opus-mc/issues/144
[#154]: https://github.com/mikepadiernos/opus-mc/issues/154
[#158]: https://github.com/mikepadiernos/opus-mc/issues/158
[#162]: https://github.com/mikepadiernos/opus-mc/issues/162
[#168]: https://github.com/mikepadiernos/opus-mc/issues/168
[#170]: https://github.com/mikepadiernos/opus-mc/issues/170
[#171]: https://github.com/mikepadiernos/opus-mc/issues/171
[#175]: https://github.com/mikepadiernos/opus-mc/issues/175
[#180]: https://github.com/mikepadiernos/opus-mc/issues/180
[#121]: https://github.com/mikepadiernos/opus-mc/issues/121
[#213]: https://github.com/mikepadiernos/opus-mc/issues/213
[#214]: https://github.com/mikepadiernos/opus-mc/issues/214
[#215]: https://github.com/mikepadiernos/opus-mc/issues/215
[#219]: https://github.com/mikepadiernos/opus-mc/issues/219
[#128]: https://github.com/mikepadiernos/opus-mc/issues/128
[#127]: https://github.com/mikepadiernos/opus-mc/issues/127
[#223]: https://github.com/mikepadiernos/opus-mc/issues/223
[#224]: https://github.com/mikepadiernos/opus-mc/issues/224
[#243]: https://github.com/mikepadiernos/opus-mc/issues/243
[#255]: https://github.com/mikepadiernos/opus-mc/issues/255
[#281]: https://github.com/mikepadiernos/opus-mc/issues/281
[#237]: https://github.com/mikepadiernos/opus-mc/issues/237
[#371]: https://github.com/mikepadiernos/opus-mc/issues/371
[#372]: https://github.com/mikepadiernos/opus-mc/issues/372
[#373]: https://github.com/mikepadiernos/opus-mc/issues/373
[#456]: https://github.com/mikepadiernos/opus-mc/issues/456
[#374]: https://github.com/mikepadiernos/opus-mc/issues/374
[#376]: https://github.com/mikepadiernos/opus-mc/issues/376
[#401]: https://github.com/mikepadiernos/opus-mc/issues/401
[#402]: https://github.com/mikepadiernos/opus-mc/issues/402
[#413]: https://github.com/mikepadiernos/opus-mc/issues/413
[#417]: https://github.com/mikepadiernos/opus-mc/issues/417
[#423]: https://github.com/mikepadiernos/opus-mc/issues/423
[#425]: https://github.com/mikepadiernos/opus-mc/issues/425
[#430]: https://github.com/mikepadiernos/opus-mc/issues/430
[#434]: https://github.com/mikepadiernos/opus-mc/issues/434
[#446]: https://github.com/mikepadiernos/opus-mc/issues/446
[#453]: https://github.com/mikepadiernos/opus-mc/issues/453
[#454]: https://github.com/mikepadiernos/opus-mc/issues/454
[#455]: https://github.com/mikepadiernos/opus-mc/issues/455
[#459]: https://github.com/mikepadiernos/opus-mc/issues/459
[#460]: https://github.com/mikepadiernos/opus-mc/issues/460
[#485]: https://github.com/mikepadiernos/opus-mc/issues/485
[#514]: https://github.com/mikepadiernos/opus-mc/issues/514
[#516]: https://github.com/mikepadiernos/opus-mc/issues/516
[#463]: https://github.com/mikepadiernos/opus-mc/issues/463
[#521]: https://github.com/mikepadiernos/opus-mc/issues/521
[#465]: https://github.com/mikepadiernos/opus-mc/issues/465
[#523]: https://github.com/mikepadiernos/opus-mc/issues/523
[#526]: https://github.com/mikepadiernos/opus-mc/issues/526
[#530]: https://github.com/mikepadiernos/opus-mc/issues/530
[#532]: https://github.com/mikepadiernos/opus-mc/issues/532
[#534]: https://github.com/mikepadiernos/opus-mc/issues/534
[#538]: https://github.com/mikepadiernos/opus-mc/issues/538
[#540]: https://github.com/mikepadiernos/opus-mc/issues/540
[#546]: https://github.com/mikepadiernos/opus-mc/issues/546
[#560]: https://github.com/mikepadiernos/opus-mc/issues/560
[#562]: https://github.com/mikepadiernos/opus-mc/issues/562
[#564]: https://github.com/mikepadiernos/opus-mc/issues/564
[#566]: https://github.com/mikepadiernos/opus-mc/issues/566
[#568]: https://github.com/mikepadiernos/opus-mc/issues/568
[#569]: https://github.com/mikepadiernos/opus-mc/issues/569
[#578]: https://github.com/mikepadiernos/opus-mc/issues/578
[#580]: https://github.com/mikepadiernos/opus-mc/issues/580
[#581]: https://github.com/mikepadiernos/opus-mc/issues/581
[#556]: https://github.com/mikepadiernos/opus-mc/issues/556
[#511]: https://github.com/mikepadiernos/opus-mc/issues/511
[#518]: https://github.com/mikepadiernos/opus-mc/issues/518
[#452]: https://github.com/mikepadiernos/opus-mc/issues/452
