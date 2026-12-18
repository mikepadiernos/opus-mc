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

The current source is not yet at that boundary:

- `src/main.cpp` derives the application from
  `KontactInterface::PimUniqueApplication`; application activation and startup
  need auditing rather than assuming this is a standalone lifecycle.
- `CMakeLists.txt` requires `KPim6KontactInterface`; `src/CMakeLists.txt` links
  that library and builds `kontactplugin`. A named shared library is not itself
  the Kontact application, but these application-integration paths must be
  removed, replaced, or made explicitly optional for the standalone target.
- The inherited KMail application/service/configuration identities and the
  private-payload installer are current compatibility scaffolding, not the final
  Opus MC product identity.

Deliver the migration in these bounded slices under [#46]:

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

[#46]: https://github.com/mikepadiernos/opus-mc/issues/46
