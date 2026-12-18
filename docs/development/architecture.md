# Project architecture

This architecture record distinguishes the inherited KMail/Akonadi baseline from
the target: an independent Opus MC application in the Plasma Opus app suite with
`opus-fm`. Source reuse does not make KMail, Kontact, or KOrganizer the intended
application host.

> [!NOTE]
>
> Detailed component ownership should be verified in source before architectural
> claims are expanded.

## Components and responsibilities

- **`src/`:** KMail application, UI, account, composer, view, and plugin code.
- **`cmake/`:** Input templates for generated configuration and version headers;
  generated headers remain in the build directory.
- **`agents/`:** Akonadi agents for filtering, archiving, snoozing, sending,
  mailbox, reminders, and mail merging.
- **`po/`:** Translation catalogs.
- **`kmail-refresh-settings/`:** Desktop settings refresh utility.
- **`autotests/` directories:** Test sources distributed through the upstream
  project structure.
- **`docs/`:** Active project documentation. Material in `.old/` is retained
  only as an archive and is not authoritative.
- **`tools/analysis/`:** ClangBuildAnalyzer reporting settings, cppcheck
  suppressions, and sanitizer suppressions.
- **`snap/`:** Inherited Snap packaging recipe in Snapcraft's conventional
  `snap/snapcraft.yaml` location; moving it does not modernize or verify the
  recipe's dependencies.
- **`packaging/`:** Checkout-install launcher and session helpers.
- **`dev/`:** Local integration-service configuration and fixtures.

Keep required entry points at the repository root: CMake project/presets,
`install.sh`, the README, maintainer and licensing metadata, assistant
instruction links, and tool configuration that relies on root discovery.
Supporting assets belong under `docs/assets/`; runtime application assets remain
with their existing source and installation rules.

## Data flow and interfaces

The application uses KDE and PIM/Akonadi interfaces supplied by the dependency
stack declared in `CMakeLists.txt`. Desktop, D-Bus, plugin, settings, and
Akonadi integration remain inherited from upstream until fork-specific changes
are introduced.

The [Qt model and typed-service implementation plan](feature-services.md)
defines the proposed Mail, Calendar, Contacts, Tasks, and Notes boundaries:
existing Qt/KDE models for reads, small typed services and asynchronous jobs for
commands, and Akonadi resources for persistence and synchronization. It includes
source-verified reuse points, operation/error contracts, incremental source
placement, and verification gates; it does not add another PIM store or API
server.

## Decisions and constraints

- Preserve upstream synchronization unless a fork-specific change is explicit.
- Preserve compatible backend and data contracts where useful; do not preserve
  application identity collisions as a permanent requirement.
- Migrate application-specific identities and lifecycle deliberately, with
  isolated profiles, explicit imports, and coexistence checks.

## Standalone suite target

The [product contract](../philosophy/scope.md#standalone-application-contract)
requires Opus MC to own its shell, feature modules, lifecycle, package,
executable, desktop identity, D-Bus services, settings, and profile. Calendar,
Contacts, Notes, and Tasks can reuse KDE libraries or backend services but must
not require another PIM application to provide their UI or lifecycle.

The first native-activation slice is implemented, but the complete runtime is
not yet at that boundary:

- `src/main.cpp` now uses `QApplication` and the app-owned
  `ApplicationActivation` service. Each `AKONADI_INSTANCE` gets a service named
  `io.github.mikepadiernos.opus_mc.p<16 hex SHA-256 characters>`, exporting
  `/OpusMC` with the `io.github.mikepadiernos.opus_mc.Application` interface.
  Complete invocations, working directories, and activation tokens queue until
  the kernel is ready; another profile or KMail is never the activation target.
- The executable is `opus-mc`, with the native Opus desktop identity and display
  name. The inherited CMake target stays `kmail`. Existing `kmail2`
  configuration filenames and inherited mail-interface paths remain private
  compatibility contracts, not reasons to share the KMail profile.
- Kontact application startup, tray activation, plugins, and the KMailPart host
  module are no longer in the default application/build path. The direct
  `KPim6KontactInterface` dependency and inherited KMail desktop, AppStream, and
  activation-service installation are removed. Retained plugin sources are not
  built. This does not prove that all transitive package dependencies are free
  of application packages.
- Snooze and follow-up message callbacks target the same profile's Opus service,
  report unavailable/rejected calls, and do not activate KMail.
- The private-payload installer and private bus remain compatibility
  scaffolding. Upgrades remove only obsolete, previously recorded payload files;
  untracked files and the native KMail installation are preserved.

### Remaining normal-session gate

The external KDE mail-transport library still registers the fixed
`org.kde.pim.TransportManager` service, listens globally for transport changes,
and uses the shared `mailtransports` keychain namespace. Separate XDG profiles
and renamed application services do not fix that dependency.

Before removing the private bus, complete the following work under [#47]:

1. Provide a maintained dependency-level transport namespace for D-Bus service
   ownership, signal subscriptions, and keychain read/write/delete operations.
   Apply it consistently to the client and every enabled helper/agent. Pin
   compatible dependency versions; never modify system libraries or use runtime
   interposition.
2. Audit and isolate backend secrets as well: POP3 resource keys and Gmail OAuth
   storage require explicit per-profile handling. Define a non-destructive
   migration for existing Opus credentials, with no automatic fallback to or
   deletion of KMail's entries. Verify downstream packages as well as upstream
   release code.
3. Check all enabled cross-process signals, including completion-order
   notifications, and retained activation paths for profile filtering.
4. Exercise two real named Akonadi instances and disposable wallets/accounts,
   including identical resource/transport IDs, credential replacement/deletion,
   token refresh, both application startup orders, and backend shutdown.
5. Only then enable the normal desktop bus and verify global-menu export and
   activation, the active Plasma theme, notifications, wallet behavior, and
   independent clean-package operation. Finish explicit import, default-mail
   replacement, and rollback acceptance separately.

Uninstalling KMail does not fix a shared dependency's identity or credential
contract. No personal account, wallet, or installed application needs changing
to continue this work.

The installed packages inspected were KDE Gear 26.12.0 (including Akonadi,
KMailTransport, kdepim-runtime, PimCommon, and LibKGAPI) and QtKeychain 0.18.0.
The [POP3 read/write/delete keys][pop3-secrets] and [Gmail account
lookup][gmail-secrets] in the matching upstream release use the shared
namespaces; [LibKGAPI wallet storage][kgapi-secrets] adds no Akonadi instance
namespace. Downstream package patches and live credential behavior have not been
verified. Completion-order cross-profile effects are unconfirmed, not an
established additional bug.

### Overall migration sequence

Deliver the migration in these bounded slices under [#47]:

1. Inventory application versus library dependencies, activation, plugins, agent
   callbacks, settings, and installation outputs. Keep reusable Qt/KDE/Akonadi
   components where they can be packaged without the other apps.
2. Introduce native Opus MC application and service identities and a standalone
   startup path. Remove default host-app activation and plugin coupling while
   preserving mail behavior, backend contracts, and upstream attribution.
3. Give profiles and agents explicit ownership and migration rules. Never
   silently reuse or rewrite a KMail/Kontact/KOrganizer profile.
4. Replace the transitional private-bus launcher with normal Plasma-session
   operation only after identity and storage collisions are eliminated. Verify
   wallet, notifications, Activities, and suite file handoffs on that session.
5. Verify installation and enabled workflows in a clean environment without
   those PIM applications, then coexistence with them installed and running.
   Libraries and independently packaged backend services remain allowed.

Do not remove the current isolation before the native migration is safe, or
declare independence merely because the wrapper can open a separate window. The
[workspace/Activities contract](../integrations/workspace-activities.md)
requires real desktop-session access; its two-app acceptance cannot be claimed
through the current private-bus workaround.

## Operations and verification

This fork does not use GitLab or KDE CI; their inherited configuration has been
removed. GitHub is the intended hosting and CI direction, but no GitHub Actions
workflow is configured yet. KDE/Qt dependencies and local build tooling remain
unchanged.

Verify builds with the CMake presets and repository hooks. Verify desktop and
service behavior in an isolated KDE session before changing application or D-Bus
identifiers.

## Future work

The direction is to build the standalone suite application incrementally from
the inherited code, not to assume a new mail backend. Account, folder, and
message identity should remain explicit across UI actions and asynchronous work.
Desktop and external services should be optional boundaries with visible
failures and predictable fallback.

Before changing services, settings, storage, or message processing, document the
existing contract and migration path and test existing user data. The
[roadmap](../ROADMAP.md) and [interface design](../philosophy/design.md)
describe proposed work, not an implemented architecture.

The [workspace layout](layout.md) specifies the proposed vertical main toolbar
to the left of the primary column, its feature and utility controls, and the
relationship to the mail column workflow.

Language and UI alternatives are assessed in
[Language and UI rewrite options](language-and-ui-options.md). The default is to
preserve the existing C++/Qt/KDE boundaries and require measured evidence before
introducing another runtime or UI stack.

The proposed
[workspace/Activities boundary](../integrations/workspace-activities.md) uses
KDE Activities as the shared context source, a mail-owned association and
restore planner, and an explicit UI apply step. Companion workspace catalogs
remain private. This adapter and its optional feature gate are planned, not
implemented architecture.

[#47]: https://github.com/mikepadiernos/opus-mc/issues/47
[pop3-secrets]:
  https://github.com/KDE/kdepim-runtime/blob/v26.12.0/resources/pop3/pop3resource.cpp#L236-L242
[gmail-secrets]:
  https://github.com/KDE/kdepim-runtime/blob/v26.12.0/resources/imap/gmailpasswordrequester.cpp#L26-L49
[kgapi-secrets]:
  https://github.com/KDE/libkgapi/blob/v26.12.0/src/core/accountstorage_kwallet.cpp#L111-L138
