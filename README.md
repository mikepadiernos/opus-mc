# Plasma Opus Mail Client

![Plasma Opus Mail Client](docs/assets/plasma-opus-logo.svg#gh-light-mode-only)
![Plasma Opus Mail Client](docs/assets/plasma-opus-logo-dark.svg#gh-dark-mode-only)

Plasma Opus Mail Client (`opus-mc`) is being developed as an independent mail
and personal-information application in the Plasma Opus app suite, alongside
`opus-fm`. KDE KMail is its source-code heritage, not the intended runtime host:
Opus MC must not require KMail, Kontact, or KOrganizer to be installed or
running. Reusable Qt, KDE Frameworks, KDE PIM libraries, and Akonadi may remain
part of the implementation without depending on those applications.

The default platform target is Linux running KDE Plasma on Arch Linux, CachyOS,
or XrayOS. Other platforms can be enabled explicitly with
`-DOPUS_MC_ENABLE_CROSS_PLATFORM_SUPPORT=ON`.

[Getting started](#getting-started) | [Development](#development) |
[Documentation](#documentation)

## Overview

The project aims to combine reliable multi-account mail with a clear,
customizable Plasma-native interface. Its direction includes efficient triage,
readable conversations, recoverable composing and sending, transparent sync,
privacy controls, and useful desktop integration.

The current source is based on KMail; modernization plans are not claims that
the redesigned workflows already exist. See the
[product scope](docs/philosophy/scope.md),
[inspiration guide](docs/philosophy/inspirations.md),
[interface design](docs/philosophy/design.md), and [roadmap](docs/ROADMAP.md).
The roadmap starts with **M00: Global** foundations, followed by Mail, Calendar,
Contacts, News, Notes, Tasks, Workspace, Integrations, and Refinements. Global
includes feature flags and planned shared foundations: Miller/Yazi column
navigation and an accordion component that every feature reuses, and an Accounts
window separate from Settings; domain workflows remain in their feature
milestones.

Every toolbar area is available and built offline first: each reads and
changes the local copy Akonadi keeps, so it works without a connection, and
sends changes when an account is online again. Each feature has a local source
that needs no account and is listed first: Local Folders, Local Calendar,
Local Address Book, Local Feeds, and Local Notes.

- **Mail** is the inherited client, with Opus MC's search and status toolbars,
  filter tabs, row spacing, sender pictures, accented selection, and striped
  rows.
- **Calendar** has Agenda, Day, Week, Work Week, Month, custom, and Year views
  (the day and week views hour by hour, with events moved, resized, and added
  in place), an event dialog with repeat rules and several reminders, **Join**
  for online meetings, `.ics` import and export, and subscriptions to
  published calendars.
- **Contacts** shows, edits, imports, exports, moves, and copies contacts and
  groups, and finds and merges duplicates.
- **News** is an RSS and Atom reader with folders, OPML, per-feed settings, full
  article text, and optional Nextcloud News sync; feeds move or copy between
  sources.
- **Tasks** lists tasks by due date, as a sortable table, edited in place and
  exported as CSV, or as a board by status, priority, or tag, with quick
  entry, tags, priorities, and reminders.
- **Notes** is a folder of Markdown files with tags, `[[links]]` and embeds,
  filters, attachments, a daily journal, and optional Nextcloud Notes sync.
- **Accounts** is a window of its own; one Nextcloud sign-in sets up calendars,
  tasks, contacts, News, and Notes.

Every feature's first column lists its accounts as Mail's folder list does, one
section at a time under a colored header, and Left and Right move between the
columns from the keyboard.

The [user guide](docs/philosophy/user-guide.md) describes them, and
[TODO](docs/TODO.md) lists what still needs a check in a live Plasma session.

Opus MC also continues the work of
[Plasma Impresario](https://github.com/mikepadiernos/plasma-impresario), a
related mail client that is now archived. The
[Impresario carryover](docs/parity/plasma-impresario.md) maps each of its
features to the inherited KMail code and to a roadmap milestone; most land in
Mail (M01) and Workspace (M07). The proposed shell in the interface design, with
movable panels, an optional header, triage tools, and reader safety, comes from
that work. Carried features start as planned: Impresario's tests ran against its
own code, so its results do not transfer.

> [!NOTE]
>
> Product rebranding is not yet complete. The executable, desktop entry, display
> name, icon, and activation service are Opus MC's own, but `CMakeLists.txt`,
> internal targets, configuration files, the translation domain, and some menu
> text still use KMail terminology; see the
> [rebranding caveat](docs/CAVEATS.md#rebranding-is-incomplete). Native
> standalone identity and lifecycle migration are tracked in
> [#47](https://github.com/mikepadiernos/opus-mc/issues/47); the current
> installer isolation does not establish that migration as complete.

## Getting started

### Requirements

- CMake 3.30 or newer
- A C++ toolchain with the dependencies required by KDE Frameworks 6
- KDE Plasma on Arch Linux, CachyOS, or XrayOS
- Qt 6.10 or newer
- KDE Frameworks 6.31 or newer
- KDE PIM dependencies, including KPim6WebEngineViewer 6.9.0 or newer
- Ninja

The PIM dependency baseline is the released 6.9.0 stack, packaged as KDE Gear
26.12.0. The application's inherited `6.9.40` development version is separate
from this minimum; nightly PIM libraries are not required.

### Setup

Set `KF6` to the intended installation prefix, then configure and build the
development preset:

```sh
cmake --preset dev
cmake --build --preset dev
```

The generated build directory is `build-dev`. See
[testing](docs/testing/README.md) for the latest recorded configure check.

### Install from source

With the required Qt, KDE Frameworks, and KDE PIM development packages
installed, run:

```sh
./install.sh --check
./install.sh
```

The installer defaults to a per-user install under `~/.local`, alongside KMail:
the private payload is in `~/.local/lib/opus-mc`, the command is
`~/.local/bin/opus-mc`, and the application menu has a separate **Plasma Opus
Mail Client** entry. If `~/.local/bin` is on your `PATH`, launch it with
`opus-mc`; otherwise use the full command path.

Use `./install.sh --install-deps` to install the listed Arch-family packages,
`./install.sh --system` for `/usr/local`, or `./install.sh --uninstall` to
remove the recorded payload and launcher files. `--prefix DIR` changes the
installation root; the payload remains private under `DIR/lib/opus-mc`. Keep the
build directory for upgrades and uninstall, and close the app first. The
installer stages and validates files before copying them into place; it does not
replace KMail's binary or desktop entry. Mail defaults stay unchanged unless
explicitly selected.

To make Opus MC the default email client for `mailto:` links, opt in:

```sh
./install.sh --default-mail
```

This also works with `--prefix DIR` or `--system`; run as your desktop user, not
with `sudo`. Only file installation is elevated when necessary. Default
selection requires Python 3, `xdg-mime`, and `update-desktop-database`, plus
`kreadconfig6` and `kwriteconfig6` on Plasma. Custom prefixes receive a
discoverable user desktop entry. The installer preserves the previous handler
and KDE email preferences in `$XDG_STATE_HOME/opus-mc/default-mail.json`
(default `~/.local/state/opus-mc/default-mail.json`). Uninstall as the same
desktop user with the same XDG locations to restore preferences still owned by
this installation; later user choices are preserved.

Calendar, contact, and other default-client options are deferred until their
features and activation handlers are implemented and verified. The installer
does not claim `.ics`, contact files, or unsupported URL schemes.

The launcher uses a separate profile at `$XDG_DATA_HOME/opus-mc` (default
`~/.local/share/opus-mc`) and a named Akonadi instance on the desktop D-Bus
session. The installer builds hash-pinned, project-private transport and
credential libraries; system libraries are not replaced. It requires
`dbus-run-session`, `dbus-send`, `flock`, Python 3, and `akonadictl`. Existing
KMail accounts and mail are not imported or changed; configure accounts
separately. Uninstall preserves this profile. Set `OPUS_MC_PROFILE_ROOT` to an
absolute path to relocate it. A second launch forwards compose arguments and
mail links only to the running profile's Opus service, never to the host KMail
instance. If that session is still starting or unavailable, the launcher reports
a retryable error instead of opening a competing session.

Existing private-session profiles require an explicit transition:

```sh
opus-mc --adopt-desktop-session
```

The application-menu entry asks for this consent in a dialog and displays
startup failures instead of exiting invisibly. This entry requires `kdialog`.

Reauthenticate accounts afterward: old wallet entries are neither copied nor
deleted. To keep or return to the previous private-bus mode, close the app and
run `OPUS_MC_SESSION_MODE=private opus-mc`. Do not run both modes concurrently.
Desktop startup refuses an independently running backend with the same instance
name rather than reusing or stopping a backend it did not start.

The desktop runtime currently enables ordinary IMAP/POP3, local mail and
contact/calendar files, CalDAV/CardDAV (used for Nextcloud), Google resources,
and Opus MC's own agents and resources: mail agents, the conflict guard, Local
Feeds, Local Notes, and the Nextcloud News and Notes resources. EWS, Graph,
migration, custom agents, and the inherited new-mail notifier are excluded
until their cross-process contracts are verified. Profiles containing
unsupported account resources must remain in private-session mode. Retained
migration/new-mail notifier records are harmless exceptions: their descriptors
remain excluded, their processes cannot start through the curated metadata, and
their configuration is preserved for private-session rollback.

The launcher reads desktop appearance settings and user-installed theme
resources without sharing the KMail profile. It exposes the native Plasma Qt
plugins even when a separate Qt SDK is used. On Plasma, keep the Global Menu
widget enabled and focus the application window.

Application activation now uses a native, per-profile Opus MC service rather
than KMail or Kontact. The private payload executable is also named `opus-mc`;
the inherited CMake build target remains `kmail`. Existing profile filenames
such as `kmail2rc` are retained inside the isolated Opus MC profile for
compatibility. Shared-library ABI names and upstream attribution are retained;
they are not public application identities.

This is process/profile separation, not a security sandbox. Full real-account
coexistence and suite handoffs still require desktop acceptance. Use only the
`opus-mc` launcher, not the private payload's `bin/opus-mc` binary. See
[coexistence limitations](docs/CAVEATS.md#side-by-side-installation).

Legacy installer layouts are not migrated or automatically removed. If an old
build tree installed directly into a shared prefix, choose a new `--build-dir`
and review the old installation separately; the new installer refuses to
uninstall legacy KMail paths. See `./install.sh --help` for build options.

## Development

Run pre-commit checks from the repository root:

```sh
pre-commit install -f
pre-commit run --all
```

Use the CMake presets in `CMakePresets.json` for alternate build types and
toolchains. Development guidance is collected in
[the documentation index](docs/README.md).

## Documentation

- [Documentation index](docs/README.md)
- [Development guide](docs/development/README.md)
- [Roadmap](docs/ROADMAP.md)
- [Pending tasks](docs/TODO.md)
- [Caveats](docs/CAVEATS.md)
- [Product scope](docs/philosophy/scope.md)
- [Inspirations](docs/philosophy/inspirations.md)
- [Interface design](docs/philosophy/design.md)
- [Workspace layout](docs/development/layout.md)
- [Workspace and Plasma Activities](docs/integrations/workspace-activities.md)
- [KDE integration](docs/integrations/kde.md)
- [Plasma Opus File Manager integration](docs/integrations/opus-fm.md)
- [Plasma Opus Kandies integration](docs/integrations/plasma-opus-kandies.md)
- [Nextcloud integration](docs/integrations/nextcloud.md)
- [News source contract](docs/development/news-sources.md)
- [Testing](docs/testing/README.md)
- [Current user guidance](docs/philosophy/user-guide.md)
- [Upstream reference](docs/parity/reference.md)
- [Plasma Impresario carryover](docs/parity/plasma-impresario.md)

## License

The upstream project license is GPL-2.0-or-later. SPDX license records and
additional license texts are included in source files and
[`LICENSES/`](LICENSES/).
