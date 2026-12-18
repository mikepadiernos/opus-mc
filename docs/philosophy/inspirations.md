# Inspirations

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Roadmap](https://img.shields.io/badge/roadmap-M01%E2%80%93M09-8957e5?style=flat-square)](../ROADMAP.md)
[![Interface design](https://img.shields.io/badge/design-interface-3daee9?style=flat-square)](design.md)

Initial sources reviewed 2026-12-17; Claws Mail reviewed 2026-12-18 against its
linked feature page. These sources inform design proposals for Plasma Opus Mail
Client; they are not feature-parity requirements or claims about this fork's
current behavior.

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
- [ePim](#epim--connected-personal-information)
- [eM Client](#em-client--notes-and-task-workflows)
- [Kontact](#kontact--integrated-kde-pim)
- [Plasma Impresario](#plasma-impresario-refinements)
- [Plasma Opus File Manager](#plasma-opus-file-manager--suite-integration)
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
- [ePim](#epim--connected-personal-information): R04 for M01, M02, M03, and
  M05–M08. Cross-links, daily overview, and optional sync.
- [eM Client](#em-client--notes-and-task-workflows): R05 and R06 for M05 and
  M06. Notes, attachments, task reminders, and agenda.
- [Kontact](#kontact--integrated-kde-pim): R07 and R08 for M01–M04 and M06–M08.
  KDE PIM workspaces, calendar, and mail handoffs.
- [Plasma Impresario](#plasma-impresario-refinements): R11 for M09.
  Cross-feature acceptance, recoverability, and integration quality.
- [Plasma Opus File Manager](#plasma-opus-file-manager--suite-integration): R09,
  R10, R12, and R13 for M05 and M07–M09. Customization, Plasma colors,
  Activity-linked project context, KDE integration, and evidence-led refinement.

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
agenda sidebar.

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
integrations. The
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

### Plasma Impresario boundary

Use the review method, not assumed feature parity. Findings and acceptance
criteria must reflect this project's implemented behavior, supported KDE
environment, and documented limitations.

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

## Design cues for this project

- **Customization:** User-controlled layouts, density, shortcuts and optional
  profiles. Respect existing KMail preferences; changes must be reversible.
- **Layout:** Adaptable mail regions with optional contextual panels. Preserve
  mail context; do not impose file-manager or mobile layouts.
- **Colors:** Plasma-first defaults and explicit app-level overrides. Maintain
  contrast, high-contrast behavior and non-color status cues.
- **KDE:** Reuse suitable KDE services and standard desktop handoffs. Verify
  availability; optional integrations must fail clearly.
- **Nextcloud:** User-directed file and share-link workflows. No required
  account, hidden upload, duplicate sync engine or automatic sharing.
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
