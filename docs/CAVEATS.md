# Caveats and limitations

These caveats describe the verified state of the `opus-mc` fork. They apply to
the repository as currently cloned.

> [!NOTE]
>
> A limitation is not necessarily a defect. Proposed rebranding work is tracked
> separately from confirmed upstream behavior.

## Rebranding is incomplete

- **Current behavior:** Application metadata, build targets, desktop entries,
  service identifiers, and internal source paths continue to use KMail names.
- **Conditions:** This applies to the current repository state and should be
  rechecked after rebranding work.
- **Impact:** The GitHub project and repository may be named
  `Plasma Opus Mail Client` while the installed application still identifies as
  KMail.
- **Recommendation:** Preserve upstream compatibility until each product
  identifier is intentionally migrated. This is a transition toward a standalone
  Plasma Opus suite app, not a permanent dependency on KMail, Kontact, or
  KOrganizer applications.
- **Tracking:** [#47](https://github.com/mikepadiernos/opus-mc/issues/47).

> [!WARNING]
>
> Renaming internal identifiers may affect configuration, desktop integration,
> D-Bus services, and user data. Review those surfaces before changing them.

## Side-by-side installation

- **Current behavior:** `install.sh` stages the KMail-based payload privately
  under `<prefix>/lib/opus-mc` and exports only a distinct `opus-mc` launcher
  and desktop entry. The launcher separates XDG configuration, data, cache,
  state, a profile-specific Akonadi instance, and the session bus. It does not
  replace KMail's launcher. Mail defaults change only with `--default-mail`.
- **Conditions:** Coexistence applies to the installer and its launcher. Direct
  `cmake --install` and running the payload's `bin/opus-mc` bypass this
  arrangement. Legacy installer layouts are refused, not migrated; retain the
  original build directory for upgrades and uninstall.
- **Target boundary:** This isolation is transitional, not the final standalone
  architecture. Native application and service identities must allow normal
  Plasma-session operation before full desktop and `opus-fm` integration is
  claimed. The wrapper does not prove independence from inherited application
  activation or plugin coupling. The shared KDE mail-transport library also uses
  a fixed D-Bus service and wallet namespace, so renaming Opus MC's own services
  alone is insufficient to safely share the desktop session bus.
- **Native activation slice:** The executable, desktop identity, and
  profile-specific activation service now belong to Opus MC. Default Kontact
  startup/plugin coupling is removed, and agent message callbacks no longer
  activate KMail. Existing internal configuration filenames remain compatible.
  The
  [remaining dependency gate](development/architecture.md#remaining-normal-session-gate)
  still prevents normal-session acceptance.
- **Impact:** Accounts must be configured separately. Some internal IDs remain
  inherited. The launcher reads the desktop's `kdeglobals` and user theme
  resources without exposing the KMail profile. The private bus prevents access
  to Plasma's global menu registrar; wallet access, notifications, and cross-app
  handoffs also require verification. Desktop helpers launched there inherit the
  private XDG environment. This is not a security sandbox, and separately
  configured clients still affect the same remote mail if pointed at the same
  account.
- **Recovery:** Close the app before upgrading or uninstalling. A second launch
  forwards arguments only to the active profile's private session after checking
  for its application service. Startup or unavailable-session conflicts report a
  retryable error instead of opening another session. Uninstall removes only
  recorded installation files, preserving both app profiles and mail.
- **Verification:** Installer tests exercise a synthetic payload with real CMake
  staging, D-Bus sessions, desktop launching, and temporary profiles. A real
  Release build and staged installation also pass against the released PIM 6.9.0
  stack. Live side-by-side mail, Akonadi, wallet, and Plasma behavior remains
  unverified; a successful build is not functional desktop acceptance.
- **Tracking:** [#45](https://github.com/mikepadiernos/opus-mc/issues/45).

## Default application registration

- **Current behavior:** `install.sh --default-mail` opts the invoking user into
  `mailto:` handling and updates the active KDE email profile on Plasma. It
  publishes a user desktop entry when needed for a custom/system prefix and
  records the previous handler and affected KDE keys outside the build tree.
  Ordinary installs and upgrades do not select defaults.
- **Recovery:** Uninstall from the same desktop user and XDG environment.
  Preferences are restored only while still owned by this installation; later
  choices and unrelated settings are preserved. User-modified published desktop
  entries are retained. Setup errors return failure and attempt preference
  rollback; if rollback fails, the state record is retained for recovery. The
  application payload may already be installed when default selection fails.
  Resolve the reported error and retry selection or uninstall.
- **Limits:** Selection is per-user even with `--system`, never a machine-wide
  policy. Calendar, contacts, and other defaults must wait for implemented,
  verified handlers; no such types are advertised now.
- **Verification:** Temporary XDG profiles cover real MIME lookup, GIO `mailto:`
  activation, KDE configuration utilities, restoration, and a synthetic service
  on a real private bus. Full-client compose delivery and Plasma's
  default-applications UI still require live desktop verification.
- **Tracking:** [#48](https://github.com/mikepadiernos/opus-mc/issues/48).

## Upstream synchronization

- **Current behavior:** The repository is a fork of KDE KMail.
- **Impact:** Future upstream changes can affect fork-specific documentation,
  build requirements, and source behavior.
- **Recommendation:** Review upstream changes before promoting them and update
  this documentation when behavior changes.

## User documentation coverage

- **Current behavior:** The active user guidance covers source-verified safety
  and workflow details, but is not a complete manual.
- **Impact:** Provider setup, detailed mail workflows, and troubleshooting are
  not yet documented as current `opus-mc` behavior.
- **Recommendation:** Verify each topic against the current source and a live
  KDE session before adding it. Archived material in `docs/.old/` is not a
  source of truth.

## Related documentation

[Roadmap](ROADMAP.md) | [Pending tasks](TODO.md) |
[Upstream reference](parity/reference.md)
