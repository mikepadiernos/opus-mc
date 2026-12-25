# KDE KMail upstream inventory

This reference describes the reviewed upstream source used as the basis for
`opus-mc`.

> [!IMPORTANT]
>
> This inventory describes the reviewed source. It does not imply that every
> upstream behavior is final fork behavior or that it matches the latest
> upstream revision.

## Overview

The fork is based on KDE KMail, a feature-rich email application integrated with
Akonadi and KDE Frameworks. The upstream repository is
<https://github.com/KDE/kmail>.

The current source keeps the upstream project version, CMake project name and
target, `kmail2` application component, and `kmail` translation domain. The
executable, installed desktop identifier, display name, and per-profile D-Bus
activation service are native to Opus MC, as described in the
[standalone suite target](../development/architecture.md#standalone-suite-target).

## Inventory

- **CMake project:** `kmail`
- **Desktop application:** KMail upstream; Plasma Opus Mail Client in this fork
- **Desktop ID:** `org.kde.kmail2` upstream; the fork installs
  `io.github.mikepadiernos.opus-mc`
- **License metadata:** GPL-2.0-or-later
- **Mail infrastructure:** Akonadi and KDE PIM
- **Build system:** CMake with KDE/ECM modules
- **Primary build presets:** `dev`, `release`, `asan`, `coverage`, `dev-clang`,
  `unity`, `clazy`, and `ftime-trace`

## Differences and proposals

The fork has a distinct repository identity:

- The GitHub repository is named `opus-mc`.
- The project description identifies it as Plasma Opus Mail Client.
- The repository is a GitHub fork of KDE KMail.

The fork also contains local platform-policy changes. Their behavior and
compatibility are separate from the proposed modernization described in the
[roadmap](../ROADMAP.md); verify each against the actual source and tests.

## Known quirks and limitations

- Some product branding, such as settings and notification names, remains
  upstream.
- Internal names and identifiers other than the native application identity
  remain upstream.
- Opus MC no longer tracks upstream KMail changes. This inventory records the
  source it started from.

## Related documentation

[Caveats](../CAVEATS.md) | [Roadmap](../ROADMAP.md)
