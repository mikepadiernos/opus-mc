# Workspace and Plasma Activities integration

Connect mail and optional PIM workflows to the companion file manager's project
context through Plasma Activities, while keeping both applications independently
useful on the supported Plasma/Arch-family platform.

> [!IMPORTANT]
>
> This is a proposed integration, not implemented application behavior.
> [M07](../ROADMAP.md#m07-workspace) owns local workspace context;
> [M08](../ROADMAP.md#m08-integrations) owns desktop and file handoffs. [#14]
> and [#39] track the work.

## Verified companion baseline

The companion called opus-fm is currently published as
[Plasma Opus File Manager](https://github.com/mikepadiernos/plasma-opus).
Reviewed `main` at revision `7ffc3d351f64933be60617967cb900ca1e833897` on
2026-12-17:

- Its [workspace catalog] supports stable workspace IDs, saved layouts,
  selective behaviors, appearance, assigned locations, and an editor vault.
- Its [Activity associations] map each Plasma Activity to an app-owned workspace
  and optional pane folders. Missing targets retain their mappings.
- Its [desktop integration] offers an association when the Activity changes.
  Nothing applies until the user chooses Apply; manual application is also
  available. It reads Activities rather than creating or switching them.
- Its [companion integration plan] identifies the Plasma Activity as the only
  shared workspace context. It does not expose a shared workspace database or
  establish a public workspace-control API.

These are reviewed source/documentation facts, not a live two-application test.
The mail-client behavior below remains planned.

## Requirements and boundaries

- Target native Opus MC operation on the normal Plasma session bus, with
  app-owned identities and lifecycle under [#47]. The current isolated
  KMail-derived launcher is transitional and cannot establish live access to the
  desktop's Activities or suite services. Do not remove isolation until
  identity/storage coexistence is safe; fake-event tests may proceed separately.
- Use KDE Activities through the supported KDE Frameworks APIs. Validate the
  installed dependency and service behavior before adding build requirements.
- Add the adapter behind an optional feature gate, disabled by default until
  verified. Enabling the build must not enable associations or history reporting
  without user choice. No concrete flag name is established by this plan.
- Treat the Activity UUID as the shared context key, not its mutable name.
  Workspace IDs belong to their application; matching names do not link them.
  Each app may map the same Activity to a differently named local workspace.
- Keep account credentials, Akonadi collections, drafts, settings, and workspace
  catalogs app-owned. Never read or edit the file manager's private
  configuration.
- Do not add a suite daemon, second sync engine, mandatory cloud account, or
  private cross-app D-Bus dependency. Neither app needs the other running to
  apply its own Activity association.
- Activity scoping is a navigation aid, not an account authorization boundary,
  process sandbox, or guarantee that background sync and notifications stop.

## Planned setup and interaction

1. Enable Activity associations in integration settings. List current Activities
   and their availability; provide a link to Plasma's Activity settings rather
   than creating, deleting, or switching Activities from the mail client.
2. Associate an Activity with one local workspace, or leave it unassociated.
   Choose which context parts to restore: layout, tabs/selection, visible
   collections and search scope, optional panels, and appearance. Offer all,
   selected, or none; keep scope and layout choices independent.
3. Keep the current session on startup. A manually invoked Apply action can
   restore the current Activity's association. On later Activity changes, offer
   Apply and Dismiss without stealing focus or switching automatically.
4. Preview the target workspace and unavailable parts before applying. Preserve
   dirty composers and editors; cancellation leaves the current context intact.
   A workspace default must never retarget an existing draft's sender.
5. Show the desktop Activity and local workspace distinctly, including any
   mismatch after dismissal or manual workspace selection. A local switch must
   not switch the desktop Activity or command the companion application.
6. Permit per-association edits, unlinking, and scoped reset. Disabling or
   resetting associations preserves saved mappings and local workspaces;
   deleting a mapping requires a separate explicit action.

Start with one association target per Activity for each application. Applying in
one mail window must not retarget other windows or drafts. Any future automatic
follow mode needs a separately reviewed interaction and recovery contract.

## Context across feature areas

- **Mail:** restore selected account/folder references, saved-search scope,
  list/reader preferences, and tabs where supported. Show account ownership. New
  drafts may suggest a workspace identity, but the sender stays visible and
  user-confirmable; replies retain their original account-routing rules.
- **Calendar and Contacts:** select existing calendars/address books, agenda
  filters, and contextual panels. Scope visibility without moving records or
  changing collection permissions; a missing source remains visibly unavailable.
- **News:** restore subscriptions, filters, and reading context only after the
  corresponding backend is verified.
- **Notes and Tasks:** restore existing note/task collections, tags or filters,
  and the chosen task list or optional Kanban view. Preserve unsaved changes.
  Linking a file-manager project folder or vault does not grant access to
  private mail, convert files into PIM records, or imply provider sync.
- **Files and project context:** offer explicit attach, save, reveal, and
  open-folder actions for a user-selected project location. Shared Activity
  membership alone neither discovers nor authorizes a file destination.

Disabled feature areas retain saved references for later use. A workspace
filters existing data; it neither duplicates stores nor silently subscribes,
downloads, mounts, synchronizes, or changes account notification policy.

## Interfaces and data

### Activity association and restoration

Persist mail-side associations locally: Activity UUID and last-known name, local
workspace ID, restore-part selection, and app-owned collection/view references.
Keep any explicitly selected destination separate from credentials. Do not
export account tokens, message bodies, draft content, or private paths through
an Activity identifier or a shared profile.

Separate the Activity event source, pure association/restore planner, and UI
application step. Reuse existing KMail settings and KDE PIM identity references;
validate restore targets before replacing the current view. An unavailable
Activities service is not evidence that Activities were deleted.

Coalesce rapid changes and discard stale offers. Revalidate the current
Activity, mapping, and target when Apply is invoked; applying the same offer
twice must not duplicate tabs or attachments. Do not write Activity state in
response to an observed change, avoiding a cross-app feedback loop.

### File and attachment handoffs

- **Files to draft:** use a verified standard desktop/command interface or
  supported URL drop. Preview sender and attachments, then create an unsent
  draft. Do not assume a `mailto:` attachment extension works.
- **Attachments to project:** select and display a destination, confirm
  overwrite decisions, and report each save result. Reveal only successfully
  saved files through a supported desktop file-manager interface, verifying
  which handler is selected rather than assuming it is the companion app.
- **Remote locations and Nextcloud:** show copy versus link, destination, and
  permissions. Never silently mount, download, upload, create a public share, or
  put credentials in a URL. An inaccessible destination offers a chooser or
  explicit retry, not a silent save elsewhere. Under the planned
  [Nextcloud integration](nextcloud.md), `opus-fm` keeps Nextcloud file browsing
  and shares; Opus MC only attaches, links, and saves.
- **Notes/tasks and vaults:** make exporting a message excerpt or linking a file
  an explicit, reviewed action. Verify a public file/URI contract first; never
  write directly into the companion's private workspace or vault settings.

The first increment uses independent Activity mappings plus user-selected
locations. Automatic discovery of companion workspace folders is deferred: it
would require a separately agreed, versioned public contract in both apps. Any
future profile exchange validates a bounded data schema and offers a preview and
reversible import; it cannot contain executable configuration.

### Privacy and recent resources

Keep mail/PIM resource-history reporting off by default and separate from
Activity association settings. Do not report message subjects, recipients,
bodies, draft URLs, temporary attachments, or credential-bearing locations to
desktop history. File-history integration, if added, needs its own consent,
eligibility rules, disable behavior, and tests; do not copy the companion's
file-reporting behavior into mail automatically.

## Failure and recovery

- An unassociated Activity leaves the current workspace untouched.
- A renamed Activity retains its mapping by UUID. Removed Activities or deleted
  workspaces retain a visibly unavailable association until explicitly repaired
  or removed; the same name must not bind to a different UUID.
- Service loss preserves mappings and current work. Reconnection refreshes
  availability without silently applying context or declaring targets deleted.
- Offline collections and missing files keep their references and explain
  unavailable actions. Permit explicit application of available parts after
  review; never report complete restoration when parts failed.
- Restoring layout cannot close a dirty editor, send mail, change an existing
  draft identity, or activate a cloud transfer. A failed apply preserves a
  recoverable previous layout and reports any parts already changed.
- Missing, disabled, or incompatible companions leave ordinary mail, PIM, and
  standard file-dialog workflows available.

## Delivery and verification

1. **M07 / [#14]: local context.** Define versioned local workspace state and
   selective restoration over inherited settings; verify restart, reset,
   cancellation, dirty editors, missing collections, and independent windows.
2. **M08 / [#39]: Activity adapter.** Add opt-in discovery and associations,
   preview/apply/dismiss, availability reporting, and stale-event handling.
   Verify mappings without a companion installed before testing both apps.
3. **M08 / [#39]: project handoffs.** Audit existing public desktop interfaces,
   then deliver attach/save/reveal using synthetic files and explicit
   destinations. Provider-specific sharing also follows [#41].
4. **M09 / [#37]: suite acceptance.** Exercise Work and Personal Activities,
   distinct app workspace names, startup/manual apply, rapid changes, renames,
   removals, service restart, offline data, and missing companions. Check
   keyboard/focus, screen readers, themes, scaling, and long translations.

Use pure planner tests plus fake Activity events for deterministic coverage,
isolated settings/Akonadi fixtures for restoration, and a real supported Plasma
session for desktop and two-app acceptance. Include assertions that no send,
upload, identity mutation, private-config access, or history reporting occurs as
a side effect of Activity switching. Record skipped environments explicitly. No
runtime integration or two-app acceptance has been verified by this document.

## Related documentation

[Workspace design](../philosophy/design.md#plasma-opus-suite) |
[Inspiration recommendation R13](../philosophy/inspirations.md#r13-activity-linked-project-context)
| [Architecture](../development/architecture.md) | [Nextcloud](nextcloud.md) |
[Roadmap](../ROADMAP.md) | [Testing](../testing/README.md)

[workspace catalog]:
  https://github.com/mikepadiernos/plasma-opus/blob/7ffc3d351f64933be60617967cb900ca1e833897/src/core/workspacecatalog.h
[Activity associations]:
  https://github.com/mikepadiernos/plasma-opus/blob/7ffc3d351f64933be60617967cb900ca1e833897/src/core/activityassociations.h
[desktop integration]:
  https://github.com/mikepadiernos/plasma-opus/blob/7ffc3d351f64933be60617967cb900ca1e833897/docs/integrations/kde-plasma.md#plasma-activities
[companion integration plan]:
  https://github.com/mikepadiernos/plasma-opus/blob/7ffc3d351f64933be60617967cb900ca1e833897/docs/integrations/plasma-impresario.md#workspaces-and-plasma-activities
[#14]: https://github.com/mikepadiernos/opus-mc/issues/14
[#39]: https://github.com/mikepadiernos/opus-mc/issues/39
[#41]: https://github.com/mikepadiernos/opus-mc/issues/41
[#37]: https://github.com/mikepadiernos/opus-mc/issues/37
[#47]: https://github.com/mikepadiernos/opus-mc/issues/47
