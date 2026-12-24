# Product scope and objectives

Plasma Opus Mail Client is intended to be an independent application in the
Plasma Opus app suite with `opus-fm`. Its inherited KMail source is a starting
point, not a requirement to use KMail, Kontact, or KOrganizer. It is for people
who need fast triage, connected personal-information workflows, dependable
synchronization, and control over their information.

> [!NOTE]
>
> This page describes product direction. The [roadmap](../ROADMAP.md) and issue
> tracker govern work, not a claim that the proposed experience exists.

## Audience and workflows

- Set up multiple accounts and identities, understand their connection state,
  and recover from authentication or synchronization problems.
- Navigate accounts and folders separately or triage a unified inbox with the
  originating account visible.
- Read threads, search across appropriate folders and accounts, and organize
  messages with clear, reversible actions where possible.
- Compose, reply, manage attachments, and recover drafts or failed sends without
  losing account context.
- Work with KDE desktop services while retaining control over notifications,
  appearance, privacy, and external connections.

## Standalone application contract

- Install and run without KMail, Kontact, or KOrganizer applications or their
  running processes. Do not route the app's primary workflows into those
  applications or present Opus MC as a Kontact component.
- Own the application shell, executable, package, desktop and D-Bus identities,
  configuration, profile, and lifecycle. Source-code provenance and licensing
  remain intact; independence is not cosmetic renaming or a launcher wrapper.
- Implement enabled Mail, Calendar, Contacts, News, Notes, and Tasks workflows
  within Opus MC. Shared backend services are acceptable; a calendar or task
  feature cannot be considered delivered merely by opening another PIM app.
- Reuse independently packaged Qt/KDE libraries and, where suitable, Akonadi.
  Application independence does not require replacing those libraries, storage,
  or synchronization merely because they are also used by other KDE apps.
- Keep any import from an existing PIM profile explicit, optional, and
  non-destructive. A clean Opus MC installation must not need an existing KMail
  profile, and coexistence must not retarget another application's services.

These are target requirements. The current inherited startup and identifiers
still need the
[standalone migration](../development/architecture.md#standalone-suite-target)
tracked in [#47](https://github.com/mikepadiernos/opus-mc/issues/47).

## In scope

The roadmap starts with Global foundations before the existing nine feature and
quality areas, each tracked by its own
[roadmap milestone](../ROADMAP.md#feature-milestones):

- **Global:** Establish shared native identity, installation, shell/service
  contracts, feature flags, credential/account ownership, accessibility and
  localization rules, baselines, and test infrastructure. Provide a global
  Accounts window separate from Settings, reusable by all enabled features, and
  plan the shared Miller/Yazi-style column navigation and accordion component
  that every feature reuses. Keep new optional feature foundations gated and
  lazy; a flag does not establish backend or provider support.
- **Mail:** Modernize inherited KMail sync, reading, composing, search,
  organization, and privacy workflows. Preserve supported provider and protocol
  behavior; evaluate IMAP, SMTP, POP3, JMAP, OAuth, and Microsoft/Exchange
  support against the actual stack and real providers. Use the Global account
  manager for setup and authorization; keep mail identities, folders,
  transports, and delivery recovery owned by Mail.
- **Calendar:** Plan an optional calendar workspace and agenda panel for events,
  reminders, and mail invitations, using verified KDE PIM services. Coordinate
  task presentation with the Tasks area; do not make calendar a dependency of
  core mail or independent task use.
- **Contacts:** Plan a KDE PIM address-book experience for browsing, searching,
  editing, and mail completion, with explicit sources, access, and writes.
- **News:** An RSS and Atom feed reader: add feeds, organize them in folders,
  and read their items as articles, modeled on the Nextcloud News app. Local
  feeds need no account; Nextcloud News sync is optional. Newsgroups (NNTP) may
  become an optional later source.
- **Notes:** Plan optional note capture, editing, organization, and retrieval.
  Keep local or provider-backed storage, synchronization, attachments, and
  cross-links explicit and verifiable; do not require a cloud service.
- **Tasks:** Plan optional task capture, lifecycle, reminders, list and optional
  Kanban views, and calendar/agenda or mail handoffs using verified KDE PIM
  capabilities. Keep tasks useful when mail or calendar integrations are
  unavailable.
- **Workspace:** Provide a Plasma-native shell with adaptable panes, compact and
  comfortable density, keyboard-first/Vim-like navigation, and accessible
  customization. Keep standard keys, pointer access, and normal text editing.
  Surface optional feature entry points, a daily overview, and saved workspaces
  without making them dependencies of mail. Keep KMail-like layouts, toolbar,
  and quick search available as [Classic](design.md#classic-naming) choices.
- **Integrations:** Plan optional KDE desktop, provider, file, and documented
  companion-app handoffs. Make ownership, destination, permissions, consent, and
  failure behavior explicit; do not require a cloud account or duplicate
  synchronization service. Plan optional Nextcloud PIM sources kept locally
  through Akonadi, as in the [Nextcloud plan](../integrations/nextcloud.md).
- **Refinements:** Improve verified features through measurable accessibility,
  localization, performance, reliability, consistency, and regression work.
  Review end-to-end handoffs, document reproducible evidence and limitations,
  and keep code-health work behavior-preserving. Keep this track focused on
  quality and release readiness rather than unscoped new functionality.

Across all areas, favor reliable synchronization and offline state, visible
local storage behavior, durable drafts and outgoing mail, inspectable search and
automation, privacy-conscious credential and remote-content handling, and clear
recovery when an optional service is unavailable.

Global establishes minimal reusable foundations, not every future feature's
implementation ahead of Mail. New optional workspaces and their feature-only
adapters default off until explicitly enabled and verified. Preserve inherited
mail behavior and recipient completion. The
[feature and account contracts](../development/feature-services.md#global-foundations-m00)
define activation, consent, shared account bindings, and failure isolation;
local Notes or Tasks must not require a cloud account.

## Validation before claims

Each area above stays planned until its behavior is shown to work. Use three
terms in roadmap entries, release notes, and pull request descriptions:

- **Planned:** tracked in a roadmap milestone; not started or not yet merged.
- **Implemented:** merged, with automated or offscreen tests that cover the
  behavior. It has not been checked against a real provider or Plasma session.
- **Verified:** checked against a real provider, server, or Plasma session, with
  the evidence recorded in the linked issue or document.

These terms describe evidence, not progress. The project board remains the
source of work status, and an Implemented feature is not a Verified one.

Validate each area before a release claims it:

- **Global:** Clean installation without KMail, Kontact, or KOrganizer running;
  native identity; feature flags default off.
- **Mail:** Sync, reading, composing, and send recovery against a real server
  for each protocol the release claims.
- **Calendar:** Agenda and invitations with a real KDE PIM calendar source;
  behavior when that source is unavailable.
- **Contacts:** Browsing, editing, and mail completion with explicit sources;
  write behavior per source.
- **News:** Subscribing, updating, and reading real RSS and Atom feeds, with
  read and starred state kept offline and across restarts. Nextcloud News sync
  needs real-server verification before support is claimed.
- **Notes:** Local and provider-backed storage, attachments, and cross-links;
  the app works without any cloud account.
- **Tasks:** Capture, reminders, and list or Kanban views; task use with mail
  and calendar unavailable.
- **Workspace:** Shell layout, keyboard-only navigation, screen reader, and
  scaled display in a real Plasma session.
- **Integrations:** Each documented handoff in a real session, with permissions,
  consent, and failure messages checked.
- **Refinements:** Measured accessibility, localization, and performance
  results, with reproducible steps and recorded limitations.

## Plasma Opus app suite

Opus MC is intended as a sibling application to
[Plasma Opus File Manager](https://github.com/mikepadiernos/plasma-opus)
(`opus-fm`), not as an extension of the KDE PIM application suite. Suite
membership is a product decision; its integration mechanisms remain planned.

Align customization, appearance, keyboard conventions, workspace/Activity
context, and explicit file-to-mail workflows through documented contracts. Keep
both apps independently useful and separately owned; neither the file manager
nor Nextcloud becomes a prerequisite for core mail. The
[workspace integration plan](../integrations/workspace-activities.md) defines
the first suite boundary, and the [Nextcloud plan](../integrations/nextcloud.md)
leaves Nextcloud files to `opus-fm`.

Opus MC is also the suite's only mail client. It continues the work of the
archived Plasma Impresario client: the
[carryover](../parity/plasma-impresario.md) brings over Impresario's features as
behavior on the KMail and Akonadi stack, not as its Trojitá-based code.

## Out of scope

- Replacing Akonadi or KMail's backend merely to implement the new interface.
- Requiring or embedding another PIM application as Opus MC's host, or treating
  a private-bus KMail wrapper as the completed standalone product.
- Claiming a provider, protocol, platform, or integration is supported without
  implementation and verification in this fork.
- Requiring a cloud service or companion application for core mail workflows.
- Silently overwriting existing mail, user settings, or credentials during a
  migration.

The default platform target is Linux with KDE Plasma on Arch Linux, CachyOS, or
XrayOS. Cross-platform builds require the explicit CMake opt-in described in the
[README](../../README.md); opting in does not establish support or testing.

## Principles and constraints

- **Offline first:** Every feature works on this computer without depending on a
  server. Mail, calendars, contacts, news, notes, and tasks keep their data in
  the local store, and their workspaces open and work with no account and no
  network. Online services, such as Nextcloud sync, are optional additions that
  the user requests or turns on, on the same local model; turning one off, or
  losing the connection, leaves the local feature working. A feature reaches the
  internet only for the user's own content, such as a feed the user subscribed
  to, never to make the feature itself work. Every feature meets the
  [offline scenario](#offline-scenario).
- **Native and accessible:** Follow Plasma conventions, the active theme,
  assistive technology, localization, and keyboard and motion preferences.
- **Reliable and transparent:** Identify the affected account and operation,
  expose sync and failure state, and never present failed work as successful.
- **User-controlled:** Make destructive actions, external links, remote content,
  data sharing, and appearance changes explicit and reversible where possible.
- **Compatible by design:** Inventory existing settings, services, and data
  before changes; preserve user choices and plan migrations.
- **Composable:** Keep account, mailbox, desktop, and cross-app behavior
  separate so integrations stay optional.
- **Incremental:** Prefer existing KDE PIM facilities where they serve the
  product, and build what is missing in Opus MC rather than waiting on upstream
  KMail, messagelib, or KDE PIM changes.

### Offline scenario

This is the acceptance scenario for every feature with an online source:

1. Go online for about a minute. Mail, calendars, contacts, news, notes, and
   tasks download completely: every item and its content, not only what was
   opened.
2. Turn the internet off. Everything stays readable, and items can be created,
   changed, deleted, moved, read, starred, and organized as usual. Each change
   is saved locally at once and shown as waiting to sync, never as synced.
3. Keep working offline for as long as needed, across restarts.
4. When the internet is back, the app sends every waiting change in the order it
   was made, fetches what changed on the server meanwhile, and reports conflicts
   and refused changes by name instead of dropping them.

Akonadi provides this: each resource keeps the full local copy, records offline
changes, and replays them when it is online again. Resources declare that they
need the network, so they go offline and catch up on their own; features never
work around them with a second queue or cache.

Where a resource settles a conflict by dropping the local change, as KDE's DAV
groupware resource does for calendars and contacts, Opus MC adds what is
missing beside it rather than a queue of its own: the conflict guard agent
keeps the local version as a copy next to the server's (#281).

## Related decisions

[Inspirations](inspirations.md) | [Interface design](design.md) |
[Roadmap](../ROADMAP.md) | [Upstream reference](../parity/reference.md) |
[Caveats](../CAVEATS.md)
