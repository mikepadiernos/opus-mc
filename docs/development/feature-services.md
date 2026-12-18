<!--
SPDX-FileCopyrightText: none
SPDX-License-Identifier: CC0-1.0
-->

# Qt models and typed feature services

This is the implementation plan for Mail, Calendar, Contacts, Tasks, and Notes.
The existing mail code already uses Qt models and asynchronous Akonadi jobs; the
feature-service boundaries below are proposed, not implemented APIs. Track this
plan under [#48].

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

Keep account/folder models and the existing message-list, reader, composer, and
sending paths. Introduce a small `MailService` only where it removes command
coordination from widgets: for example, save a draft or archive selected items
using verified existing jobs. Do not rewrite transport or outbox handling.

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
the view appear functional.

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

1. Establish the build/backend baseline and the standalone ownership rules.
   Inventory each candidate model/job and record known limitations.
2. Under M01, cover draft save success, error, and concurrent editing with
   focused tests; extract the Mail command boundary while preserving current
   behavior. Add proposed Mail service/request files under `src/mail/` only when
   that slice is implemented.
3. Under M07, wire the shell and Miller-style columns to existing models and
   Mail commands. Preserve selection, identity, keyboard scope, and draft state.
4. Deliver Contacts, Calendar, Tasks, and Notes slices under their owning
   milestones as their backends are verified, without making them prerequisites
   of one another or core mail. Add cohesive feature code under corresponding
   `src/contacts/`, `src/calendar/`, `src/tasks/`, or `src/notes/` directories.
   Share only real common behavior; keep existing jobs in `src/job/` unless a
   demonstrated ownership need justifies moving them.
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
Verify both without other PIM applications and alongside them, per [#46].
Document checks that cannot run; the current dependency mismatch must not be
bypassed by claiming a fake-only test validates the full application.

## Related documentation

[Architecture](architecture.md) | [Workspace layout](layout.md) |
[Mail interaction](../philosophy/design.md#milleryazi-style-mail-columns) |
[Roadmap](../ROADMAP.md) | [Testing](../testing/README.md)

[#48]: https://github.com/mikepadiernos/opus-mc/issues/48
[#46]: https://github.com/mikepadiernos/opus-mc/issues/46
