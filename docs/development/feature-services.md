<!--
SPDX-FileCopyrightText: none
SPDX-License-Identifier: CC0-1.0
-->

# Global foundations and Qt feature services

This plan starts with [M00: Global](../ROADMAP.md#m00-global), then defines
service boundaries for Mail, Calendar, Contacts, News, Tasks, and Notes. The
existing mail code already uses Qt models and asynchronous Akonadi jobs; the
Global account/activation contracts and feature-service boundaries below are
proposed, not implemented APIs. Track shared service boundaries under [#49],
feature activation under [#59], and Accounts under [#57].

## Global foundations: M00

Deliver the smallest reusable foundation needed by the first real workflow.
Global owns native identity/lifecycle, shared account and capability contracts,
the shared Miller/Yazi-style column navigation and accordion component, common
asynchronous status/error patterns, accessibility/localization rules, baseline
measurement, and isolated test tooling. Feature milestones own actual records,
commands, protocol support, and domain-specific recovery; M09 refines delivered
behavior. Do not build every future provider or a generic service framework
before Mail.

### Feature flags and activation

The following is the **planned** domain feature policy, not a list of existing
CMake switches:

| Area                      | Default           | Scope                       |
| ------------------------- | ----------------- | --------------------------- |
| Core Global and Mail      | Baseline          | Essential shared services   |
| Optional PIM workspaces   | On when available | Feature-only UI/adapters    |
| Saved-workspace additions | Off               | New project/layout behavior |
| External integrations     | Off               | Optional handoffs           |

Optional PIM workspaces include new Calendar, Contacts, News, Notes, and Tasks.
Each turns on as soon as it is available, built and with its service present
([#180]); users can turn it off in Settings, and that choice is kept. External
integrations, such as syncing with a Nextcloud account, stay off until the user
adds and authorizes them. Core mail panes, shipped customization, and native
Plasma appearance/activation remain baseline behavior rather than optional
integrations.

Use explicit build availability plus runtime enablement and backend/provider
capability checks. A runtime toggle cannot enable compiled-out code or grant
authorization. Keep disabled features out of activation, handler registration,
startup jobs, and scope requests; hide entries or explain why unavailable. Load
feature-only adapters lazily. Do not remove shared dependencies or mail helpers
still required by the baseline, including recipient completion.

The current platform opt-in, `OPUS_MC_ENABLE_CROSS_PLATFORM_SUPPORT`, remains
separate: domain flags do not expand the supported Plasma/Arch-family policy. Do
not advertise proposed flag names as working build commands.

#### Feature registry (implemented)

`KMail::FeatureRegistry` (`src/features/featureregistry.h`) is the first slice
of this policy. A feature is active only when it is:

1. **Built:** compiled in. `FeatureRegistry::compiledFeatures()` reports the
   build; a saved runtime choice cannot activate a compiled-out feature.
2. **Enabled:** turned on by the user in **Settings → Misc → Features**, which
   lists only the optional features in the build. Choices live in the
   `[Features]` group of `kmail2rc`, one boolean per feature (`Contacts`,
   `News`, and so on); a value equal to the default is stored as no override.
   The main window applies them when the Settings window saves.
3. **Backend available:** reported by the feature's adapter through
   `setBackendAvailable()`. It defaults to available.

Mail is always built, enabled, and available. Enabling one feature never enables
another. The registry emits `stateChanged()` once per feature whose state
changed, including after `reload()` re-reads the configuration.

`KMail::bindFeatureShell()` keeps the toolbar's feature buttons and the
workspace stack in step with the registry. A button is available only when its
feature is active and has a workspace; otherwise its tooltip gives the reason
("not included in this build", "turned off", or "the service it needs is not
running"). Turning off the feature on screen returns the window to Mail but
keeps the hidden workspace, so unsaved edits survive and reappear if the feature
is turned back on. Workspace factories still run only on first use, so a
disabled feature creates no widgets, models, or jobs at startup.

| Feature  | Build switch                      | Default           |
| -------- | --------------------------------- | ----------------- |
| Mail     | Always built                      | Always on         |
| Contacts | `OPUS_MC_WITH_CONTACTS_WORKSPACE` | On when available |
| Calendar | `OPUS_MC_WITH_CALENDAR`           | On when available |
| News     | `OPUS_MC_WITH_NEWS`               | On when available |
| Tasks    | `OPUS_MC_WITH_TASKS`              | On when available |
| Notes    | `OPUS_MC_WITH_NOTES`              | On when available |

Calendar and Tasks need KPim6 AkonadiCalendar, and News needs KF6
Syndication; without them, their switch turns off.

Because choices equal to the default are not stored, an area added in a later
build, or whose service is installed later, starts on without any setting.
Turning Contacts off hides only the in-window workspace; the inherited **Address
Book** command and recipient completion stay available because Mail uses them.

News and Notes report their backends: each is unavailable when Akonadi does not
list its resource type (the local feed resource or the Markdown notes
resource), and it updates as agent types are installed or removed.
Turning a feature off is safe with unsaved work or pending writes, so it is never
deferred:

- **Nothing is torn down.** Turning a feature off hides its workspace and
  disables its button; the workspace widget, its selection, and any text typed
  into it stay in memory and come back unchanged when the feature is turned on
  again (`featureregistrytest` covers this). Nothing is discarded until the
  application quits, and quitting goes through the usual close handling.
- **Writes go through Akonadi.** Workspaces save changes, such as a News read
  flag or a new subscription, to Akonadi at once. Akonadi keeps them and the
  resources replay them, whether the feature is shown, hidden, or off, and
  across restarts; see the
  [offline scenario](../philosophy/scope.md#offline-scenario).
- **Resources keep running.** Turning a feature off does not stop its Akonadi
  resources, revoke credentials, or remove bindings, so queued changes still
  reach their server. Removing an account is a separate, confirmed action in the
  Accounts window ([#57]).

The Contacts workspace only reads address books, and News writes every change to
Akonadi as it is made, so neither holds unsaved state that a disable could lose.
A future workspace with an editor of its own must keep its draft in the hidden
widget the same way, or save it to Akonadi, before this holds for it.

Retain account bindings and saved data when disabling a feature. Resolve dirty
editors and pending writes explicitly before disabling, deferring until restart
when safe live shutdown is unavailable. Do not silently drop queued mail, revoke
shared credentials, or stop independently owned KDE services. Enabling one
feature must not activate another without consent.

### Global account manager

Provide one app-owned **Accounts** window, separate from Settings and reachable
from the global application action, initial setup, and each feature's setup
flow. It is not a second executable. Feature entry points may supply an explicit
filter, but reuse the same account model, authorization, and recovery flow. Keep
the manager usable across feature switches without changing the current view or
draft identity; provide keyboard access and clear focus return.

The shared model holds stable profile/resource/account references, display
identity, supported services, credential references, authorization state, and
per-feature bindings. Domain services retain their own models, mail sender
identities/transports, collections, sync semantics, and permissions. Do not
duplicate PIM storage or invent a provider synchronization engine.

Allow explicit manual setup and optional KDE Online Accounts linking through
supported KAccounts/Accounts-SSO/SignOn flows. Show which services are
available, authorized, enabled, or unavailable; a calendar grant or desktop
login does not authorize Mail. Request additional scopes only for an explicit
feature/service selection. Preserve authorized provider/broker reuse, manual
fallback, and the credential namespace boundaries under [#47]. The Nextcloud
sign-in uses Login Flow v2 app passwords and, when built with KAccounts, offers
the Nextcloud and ownCloud entries in KDE Online Accounts after the user opts
in ([#455]; [M00](../ROADMAP.md#m00-global) item 10).

Configured accounts remain inspectable when a bound feature is disabled; opening
Accounts must not initialize its adapters, request scopes, or start feature-only
network jobs. Local Notes/Tasks remain usable without a cloud account. Disabling
an Opus binding is distinct from deleting a shared desktop account or remote
data: preview affected features, sources, and pending work, and never implicitly
alter other applications' credentials or account settings.

Use supported credential APIs; persist references, not secrets, in settings,
logs, workspaces, or suite exports. Handle locked credentials, denied scopes,
refresh/revocation, missing providers, removed accounts, and partial service
authorization with explicit recovery. Preserve pending drafts/jobs and unrelated
feature access rather than treating one failed service as a global account
deletion.

### Foundation acceptance

Verify Mail-only and representative enabled combinations, compiled-out and
missing-backend cases, and disable/re-enable around dirty state and pending
jobs. Assert that disabled features do not register handlers or start
feature-only resources merely because the app or Accounts window opens.
Independently running backend activity is not proof that Opus started it.

Test a shared Mail/Calendar account, a single-feature account, partial grants,
locked credentials, provider removal, and reauthentication during pending work.
Check stable account binding and correct action targets across feature/window
changes. Use synthetic profiles and approved broker mocks before relevant real
Plasma/provider verification; never inspect personal wallets or accounts.

## Architecture and ownership

```text
Opus MC shell and feature widgets
    | display                     | user commands
    v                             v
Qt models and proxies       Small typed feature services
    ^                             |
    | model notifications         | asynchronous jobs
    |                             v
Existing KDE PIM models / Akonadi client APIs
    ^                             |
    | monitor notifications       | item/collection operations
    +-----------------------------+
                  |
        Akonadi storage and resources
                  |
        Existing provider synchronization
```

Keep the read and command paths separate without adding a generic repository,
GraphQL server, or another persistence system:

- **Models** expose collections, records, roles, loading state, and supported
  actions through Qt's model/view interfaces. Reuse existing KDE PIM models; add
  proxies for account scope, filtering, sorting, and alternate views.
- **Services** accept feature-specific commands, validate context and
  capabilities, and coordinate existing jobs. They do not own widgets, render
  dialogs, or implement provider protocols.
- **Jobs** represent asynchronous operations with a definite completion and
  explicit error. Reuse existing `KJob`-based work where its behavior fits.
- **Akonadi and its resources** retain responsibility for PIM persistence, local
  caching, and supported provider synchronization. A successful local write is
  not proof that the provider has synchronized it.
- **The shell** owns feature selection, column focus, workspace preferences, and
  presentation of progress/errors. It does not own every feature's data.
- **Global account/activation contracts** supply shared account references,
  explicit service authorization, and feature availability. Widgets and domain
  services consume them rather than maintaining separate credential forms.

Qt models may retain their normal in-memory state. App settings may store view
preferences and references to existing collections/items; neither is a second
PIM database. Do not copy message bodies, events, contacts, tasks, or notes into
a workspace catalog or a suite-wide store.

This boundary must support the
[standalone application target](architecture.md#standalone-suite-target): Opus
MC supplies the enabled feature UI and lifecycle. Reusing KDE libraries and
independently packaged backends does not require hosting another PIM application
or launching it as the feature implementation.

## Verified starting points

- [`KMKernel`](../../src/kmkernel.cpp) creates an Akonadi session, a
  `FolderCollectionMonitor`, an `EntityTreeModel` with lazy item population, and
  an `EntityMimeTypeFilterModel`.
- [`CollectionPane`](../../src/widgets/collectionpane.cpp) builds on
  `MessageList::Pane` and `MessageList::StorageModel`, adding a snooze filter.
  Keep that established model path rather than rebuilding the message list from
  copied records.
- [`SaveDraftJob`](../../src/job/savedraftjob.cpp) uses `Akonadi::ItemCreateJob`
  and reports errors through its job result.
- [`AddEmailToExistingContactJob`](../../src/job/addemailtoexistingcontactjob.cpp)
  edits a `KContacts::Addressee` through `Akonadi::ItemModifyJob`. Audit its
  invalid-payload/error paths before adopting it as a service contract.
- [`CreateTaskJob`](../../src/job/createtaskjob.cpp) changes mail follow-up
  flags; it does not establish an independent to-do store or a complete Tasks
  feature.

These are reuse candidates, not evidence that the five-feature architecture is
already complete. Verify installed APIs, payload types, permissions, and backend
capabilities before adding a feature's dependencies.

## Feature boundaries

### Mail: M01

Consume Global account bindings; keep mail-specific account/folder projections
and the existing message-list, reader, composer, and sending paths. Introduce a
small `MailService` only where it removes command coordination from widgets: for
example, save a draft or archive selected items using verified existing jobs. Do
not rewrite transport or outbox handling.

Requests carry explicit account, destination collection, item IDs, and sender
identity where relevant. Opening a composer and sending mail are different
commands; Enter/Space navigation must never issue a send command.

Implement the
[composable threading/grouping policy](../philosophy/design.md#composable-threading-and-grouping)
through verified message-list models and focused proxies where needed. Keep
grouping/sorting preferences separate from mail mutations and retain original
message identities and reply relationships; do not build a parallel message
store for combined views.

Expose attachment and message-participant lists as read projections of the
selected message, following the
[message-context workflow](layout.md#message-attachments-and-preview).
Fetch/preview attachments asynchronously and reject stale selections.
Participant selection supplies an explicit recipient set to composition; it does
not mutate address books or trigger sending. Keep this usable without the
optional Contacts workspace.

### Calendar: M02

Audit available KDE calendar/Akonadi models first. Bind calendar selection,
agenda, and date views to the same event records. A proposed `CalendarService`
coordinates event creation, modification, and deletion through the verified
calendar APIs; recurrence, time zones, invitations, and permissions remain
explicit parts of the feature contract.

Deliver one event-list/editing slice before alternate grids or agenda panels. Do
not implement CalDAV or another calendar synchronization loop in the UI.

### Contacts: M03

Reuse address-book collection models and verified contact payloads. A proposed
`ContactService` coordinates contact writes and explicit address-book moves; the
contact list and detail editor observe the same source records.

Start with list, detail, and one safe edit path. Keep recipient completion
available when the optional Contacts workspace is closed or unavailable.

### Tasks: M06

Verify the to-do collection and payload contract independently of mail flags.
Use one source model for the task list and any future Kanban proxy. A proposed
`TaskService` handles capture, completion, and editing, with collection
ownership and conflict behavior explicit.

Calendar agenda views may project these same tasks; they must not create another
task store. Mail-to-task creation is an explicit handoff with retained source
context, not an implicit conversion or synchronization rule.

### Notes: M05

Audit the inherited note resources, payload format, and editing capabilities
before defining a proposed `NoteService`. Deliver list, detail, and plain
editing on a verified collection before rich content or attachments.

Unsupported storage must appear unavailable with an explanation. Do not silently
substitute a private SQLite database, filesystem vault, or cloud service to make
the view appear functional. The planned provider path for Nextcloud Notes is a
new Opus MC Akonadi resource for the Notes API, as in the
[Nextcloud plan](../integrations/nextcloud.md).

## Typed commands and asynchronous lifecycle

Use concrete feature-specific request types, not string action names or
unstructured `QVariantMap` commands. Suggested names such as `SaveDraftRequest`
and `CompleteTaskRequest` describe future contracts, not existing classes.
Introduce each type beside the operation that needs it; avoid an all-purpose
service hierarchy.

Each request captures the relevant item/collection identity, profile/resource
context, expected revision, and an owned snapshot of edited content. Resolve
proxy indexes to source identities at the UI boundary. Do not persist a
`QModelIndex`, row number, display name, or a reference to mutable editor state
as an operation target.

The first Mail extraction should follow this sequence:

1. The composer captures a draft snapshot, target collection, and sender
   identity. It keeps dirty state and attachments until completion.
2. `MailService` validates the request against the current collection and
   permissions, then supplies an unstarted operation job.
3. The caller connects progress and `KJob::result` with a QObject context before
   calling `start()`. The job delegates to the existing draft-storage path.
   Invalid input must produce a visible typed failure/job error, not success.
4. On completion, inspect `error()` and present useful failure information.
   Success means the documented local operation completed; show remote sync
   status separately. Do not clear edits made after the submitted snapshot.
5. Akonadi model/monitor notifications update the list. Do not insert a
   duplicate row manually or require a particular ordering between the job
   result and the model notification.

Apply the same lifecycle to other features while retaining their domain
semantics. A job result reports the command outcome; Qt model signals report the
current visible records. Do not use a single generic "changed" signal to refetch
every feature after every operation.

## Responsiveness, conflicts, and failures

- Keep model and widget updates on their owning GUI thread. Use asynchronous
  backend jobs rather than blocking calls, polling, `exec()` wait loops, or
  `processEvents()` to simulate asynchronous behavior. Move expensive pure
  computation to workers only when needed, passing owned values back safely.
- Scope read requests to a feature/window and attach a generation or request
  identity. A late preview for message A must not replace selected message B.
  Dropping a stale read result must not hide a write failure or imply that a
  previously submitted mutation was canceled.
- Own read jobs with the viewing context and durable writes with the appropriate
  feature/composer operation owner. QObject-context connections prevent
  callbacks into destroyed widgets. Closing a view must not silently abandon an
  unreported save/send outcome.
- Expose loading, empty, unavailable, failed, and locally saved/sync-pending
  states distinctly. Keep errors close to the originating action and retain
  unsaved content for correction or retry.
- Recheck permissions and revisions at mutation time. Surface concurrent edits
  for deliberate resolution; do not disable revision checks or overwrite a newer
  record merely to force a save through.
- Offer cancellation only when the underlying job supports it. A canceled
  request is not proof that a committed local/remote operation was rolled back.
  Do not blindly retry non-idempotent creates or sends after an ambiguous
  outcome; reconcile existing state first.
- Keep optional resources independent. A failed calendar/contact/note resource
  must not disable mail or discard another feature's pending work.

## Incremental delivery and source placement

Do not move the existing code wholesale or create empty feature directories.
Keep current model/job implementations in place while extracting one complete
workflow at a time:

1. Under M00, establish the build/backend baseline, standalone ownership,
   feature gating, shared account model, and minimal service contracts.
   Inventory each candidate model/job and record known limitations; keep future
   feature adapters gated instead of implementing empty services.
2. Under M01, cover draft save success, error, and concurrent editing with
   focused tests; extract the Mail command boundary while preserving current
   behavior. Add proposed Mail service/request files under `src/mail/` only when
   that slice is implemented.
3. Under M00, add the shared Miller-style column navigation wired to existing
   models and Mail commands; under M07, extend M00's shell/action and capability
   contracts with workspace customization. Preserve selection, identity,
   keyboard scope, and draft state.
4. Deliver Contacts, Calendar, Tasks, and Notes slices under their owning
   milestones as their backends are verified, without making them prerequisites
   of one another or core mail. Add cohesive feature code under corresponding
   `src/contacts/`, `src/calendar/`, `src/tasks/`, or `src/notes/` directories.
   Share only real common behavior; keep existing jobs in `src/job/` unless a
   demonstrated ownership need justifies moving them. Each feature adopts the
   M00 shared accordion component as its workspace ships.
5. Add cross-feature projections and explicit handoffs only after both source
   and destination contracts work independently. Keep Activity/workspace
   restoration as references and view state, following the
   [integration contract](../integrations/workspace-activities.md).

## Verification gates

Test a small service with a controlled job completion source for validation,
failure propagation, stale reads, and concurrent edits; assert observable
outcomes rather than only mocked calls. Use `QSignalSpy` for completion and
model signals, and `QAbstractItemModelTester` for newly introduced custom models
or proxies where applicable.

Then use a disposable Akonadi profile and synthetic records to verify real
create/update behavior, permissions, revisions, notifications, offline saves,
and reconnection. Check that records appear once and persist after restart,
without accessing personal accounts. Verify each feature's provider sync
separately from local persistence.

Exercise the real shell with delayed reads, deleted collections, resource
failure, rapid column/feature changes, multiple windows, and unsaved editors.
Verify both without other PIM applications and alongside them, per [#47].
Document checks that cannot run; the current dependency mismatch must not be
bypassed by claiming a fake-only test validates the full application.

## Related documentation

[Architecture](architecture.md) | [Workspace layout](layout.md) |
[Mail interaction](../philosophy/design.md#milleryazi-style-mail-columns) |
[Roadmap](../ROADMAP.md) | [Nextcloud](../integrations/nextcloud.md) |
[Testing](../testing/README.md)

[#49]: https://github.com/mikepadiernos/opus-mc/issues/49
[#47]: https://github.com/mikepadiernos/opus-mc/issues/47
[#57]: https://github.com/mikepadiernos/opus-mc/issues/57
[#59]: https://github.com/mikepadiernos/opus-mc/issues/59
[#180]: https://github.com/mikepadiernos/opus-mc/issues/180
[#455]: https://github.com/mikepadiernos/opus-mc/issues/455
