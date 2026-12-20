# Compatibility baseline

**[Documentation](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/README.md)**
·
**[Roadmap](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md)**
·
**[Pending tasks](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/TODO.md)**
·
**[Caveats](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/CAVEATS.md)**
·
**[Installation](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/INSTALL.md)**
· **[Scope](scope.md)**

This page is the source of truth for the supported build target: the
requirements `CMakeLists.txt` declares today and the evidence recorded for them.
It is not a claim of full reader or desktop-session support.

- [Current CMake requirements](#current-cmake-requirements) were re-verified
  against `CMakeLists.txt` and `install.sh` as of 2026-11-30.
- [Initial target and observed environment](#initial-target-and-observed-environment)
  and the [package audit](#cmake-and-cachyos-package-audit) are a dated record
  from the completion of the
  [M01 release gate](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md#m01-kde--qt6-compatibility-baseline).
  The observed versions were not measured again.

M01–M12 are merged into `main`. Live account, reading and composing checks have
run only against synthetic servers; real Plasma-session checks are in
[M14](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md#m14-real-plasma-session-verification),
as recorded in
[pending tasks](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/TODO.md#m01-release-gate-and-integration).

| Badge                                     | Meaning                                                    |
| ----------------------------------------- | ---------------------------------------------------------- |
| ![Verified][verified]                     | Observed to work on the recorded host                      |
| ![Needs verification][needs-verification] | Implemented or declared, but not observed on a target host |
| ![Planned][planned]                       | Scheduled check that has not run                           |
| ![Limitation][limitation]                 | Known restriction of the current target                    |

## Contents

- [Current CMake requirements](#current-cmake-requirements)
- [Initial target and observed environment](#initial-target-and-observed-environment)
  - [Installer package managers](#installer-package-managers)
- [Dependencies and limitations](#dependencies-and-limitations)
  - [CMake and CachyOS package audit](#cmake-and-cachyos-package-audit)
  - [Runtime limitations](#runtime-limitations)
- [Reproducing the current component checks](#reproducing-the-current-component-checks)

## Current CMake requirements

`CMakeLists.txt` sets `QT_REQUIRED_VERSION` to 6.7.0 and `KF_MIN_VERSION` to
6.26.0. The KDE minimum applies to ECM and to every KF6 component, matching the
Qt 6.7+ and KF6 6.26+ badges in the
[README](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/README.md).

| Dependency                                                                     | Minimum | Required when                                                              |
| ------------------------------------------------------------------------------ | ------- | -------------------------------------------------------------------------- |
| CMake                                                                          | 3.16    | Always                                                                     |
| C++20 compiler                                                                 | C++20   | Always                                                                     |
| Qt Core, Core5Compat, DBus, Network, Sql, Svg, Test and Widgets                | 6.7.0   | Always, including Test and DBus when `BUILD_TESTING` or `WITH_DBUS` is off |
| Qt WebEngineWidgets                                                            | 6.7.0   | `WITH_WEBENGINE=ON`, the default                                           |
| ECM                                                                            | 6.26.0  | Always                                                                     |
| KF6 ItemModels                                                                 | 6.26.0  | Always                                                                     |
| KF6 ColorScheme, Config, CoreAddons, I18n, KIO, WidgetsAddons and WindowSystem | 6.26.0  | `WITH_DESKTOP=ON`, the default                                             |

Optional features are enabled when their dependencies are found, unless their
option is turned off:

| Feature                                             | Dependency and minimum                                 | Option                                                                        |
| --------------------------------------------------- | ------------------------------------------------------ | ----------------------------------------------------------------------------- |
| Client-side MIME parsing                            | Mimetic                                                | `WITH_MIMETIC`                                                                |
| OpenPGP messages                                    | Gpgmepp and QGpgmeQt6, each 1.24.0 or newer            | `WITH_GPGMEPP`; encrypted messages also need Mimetic (`WITH_CRYPTO_MESSAGES`) |
| Secure credential plugin                            | Qt6Keychain                                            | `WITH_QTKEYCHAIN_PLUGIN`                                                      |
| Spell checking                                      | KF6Sonnet 6.21.0 or newer                              | `WITH_SONNET_PLUGIN`                                                          |
| Handbook generation                                 | KF6DocTools 6.26.0 or newer                            | Built when found                                                              |
| Desktop notifications for background account errors | KF6Notifications                                       | `WITH_KNOTIFICATIONS`                                                         |
| Attachment text in the local search index           | KF6FileMetaData                                        | `WITH_KFILEMETADATA`                                                          |
| KDE PIM events and tasks in My Day                  | KPim6AkonadiCalendar                                   | `WITH_AKONADI_CALENDAR`                                                       |
| Nextcloud accounts from KDE Online Accounts         | KAccounts6                                             | `WITH_KACCOUNTS`                                                              |
| Plasma widgets                                      | Qt6Quick and KF6Service; Qt6QuickTest for their tests  | `WITH_PLASMA_WIDGETS`, which also needs `WITH_DESKTOP` and `WITH_DBUS`        |
| Akonadi address book                                | KPim6AkonadiContactCore and KPim6AkonadiContactWidgets | `WITH_AKONADIADDRESSBOOK_PLUGIN`                                              |
| Ragel and zlib support                              | Ragel and zlib                                         | `WITH_RAGEL`, `WITH_ZLIB`                                                     |

> [!NOTE]
>
> `./install.sh --install-deps` installs the required KF6 desktop components and
> offers a package for every optional feature above where the distribution's
> name is known; `./install.sh --deps` lists them. After configuring, the
> installer reports each feature as on or off with the package that is missing.
> See
> [optional features](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/INSTALL.md#optional-features).

## Initial target and observed environment

This table records the M01 audit. The Plasma-session row has been updated to
point at the milestone that now owns the check.

| Area                                  | Target                                  | Status                                    | Evidence and limits                                                                                                                                                                                                                                                                                                                                                                                                 |
| ------------------------------------- | --------------------------------------- | ----------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Distribution and architecture         | CachyOS on x86_64 with `pacman`         | ![Verified][verified]                     | Renderer-free and WebEngine builds, user-prefix and temporary-prefix installs, and installer checks passed. Other Arch derivatives and architectures are not verified.                                                                                                                                                                                                                                              |
| Desktop and session                   | KDE Plasma 6, Wayland                   | ![Needs verification][needs-verification] | Plasma Workspace 6.8.3 and a KDE Wayland session were present on the observed host. Account setup and message reading in the session have not been verified.                                                                                                                                                                                                                                                        |
| X11 session                           | None                                    | ![Limitation][limitation]                 | Not a release target.                                                                                                                                                                                                                                                                                                                                                                                               |
| Compiler                              | GCC with C++20 support                  | ![Verified][verified]                     | GCC 16.2.1. No older GCC minimum or any Clang version has been validated.                                                                                                                                                                                                                                                                                                                                           |
| Qt                                    | Qt 6.7.0 or newer, as required by CMake | ![Verified][verified]                     | Qt 6.12.0. This does not validate every version from 6.7 onward.                                                                                                                                                                                                                                                                                                                                                    |
| KDE Frameworks                        | KF6 and ECM 6.26.0 or newer             | ![Verified][verified]                     | ECM and KF6 6.32.0. CMake requires KDE Frameworks and ECM 6.26.0 or newer; the [release gate](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/quality/release-gate.md) checks the versions found against that minimum. Versions between 6.26 and 6.32 have not been built.                                                                                    |
| Build tools                           | CMake and Ninja                         | ![Verified][verified]                     | CMake 4.5.1 and Ninja 1.13.2. CMake declares 3.16 as its minimum, which has not been tested with the required ECM and Qt toolchain.                                                                                                                                                                                                                                                                                 |
| WebEngine reader                      | Qt6 WebEngineWidgets, on by default     | ![Verified][verified]                     | Renderer-enabled build with the `qt6-webengine` 6.140.0 package passed all 35 CTest cases at M01 completion; live-session reading remains unverified.                                                                                                                                                                                                                                                               |
| Live account setup                    | Isolated test account                   | ![Needs verification][needs-verification] | Merged in M02 ([#78](https://github.com/mikepadiernos/plasma-impresario/issues/78)); exercised only against a disposable Dovecot container in `tools/dev-container/`. A real provider and KWallet are checked in M14 ([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319)).                                                                                                                       |
| Live reading, replies and attachments | Isolated test mail                      | ![Needs verification][needs-verification] | Merged in M04 ([#93](https://github.com/mikepadiernos/plasma-impresario/issues/93)); exercised against the same synthetic server, with sending through a local sendmail script rather than SMTP.                                                                                                                                                                                                                    |
| Plasma-session startup and recovery   | Real Plasma session                     | ![Planned][planned]                       | The session-lifecycle work of M06.01 ([#101](https://github.com/mikepadiernos/plasma-impresario/issues/101)) is merged; its check in a real session is in M14 ([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319)). See [pending tasks](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/TODO.md#m0601-desktop-session-check-moved-to-m14). |
| System-prefix installs                | Renderer-free and WebEngine             | ![Planned][planned]                       | Pending; only user and temporary prefixes have been verified.                                                                                                                                                                                                                                                                                                                                                       |

### Installer package managers

`install.sh` installs packages only with `--install-deps`. It selects a package
manager from `ID` and `ID_LIKE` in `/etc/os-release` and fails rather than
choosing an unrelated one; `./install.sh --deps` prints the packages for the
machine it runs on. Package names and repository availability vary between
releases. On unsupported distributions, install the components it lists yourself
and run the installer without `--install-deps`; `--check` configures without
building and reports what is missing. See
[installation](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/INSTALL.md#requirements-by-distribution).

| Distribution family                               | Package manager | Status                                    | Notes                                                                             |
| ------------------------------------------------- | --------------- | ----------------------------------------- | --------------------------------------------------------------------------------- |
| CachyOS                                           | `pacman`        | ![Verified][verified]                     | Package names installed by the earlier installer; the rewrite is mock-tested      |
| Arch, Manjaro, EndeavourOS and Garuda             | `pacman`        | ![Needs verification][needs-verification] | Same package list as CachyOS; AUR packages such as `mimetic` are left to the user |
| Fedora, RHEL, CentOS, Rocky, AlmaLinux and Nobara | `dnf`           | ![Needs verification][needs-verification] | Names match the Fedora 44 dev container; not run through the installer            |
| Debian, Ubuntu, KDE neon, Linux Mint and Pop!_OS  | `apt-get`       | ![Needs verification][needs-verification] | Akonadi and KDE Online Accounts packages are not mapped                           |
| openSUSE, SUSE and SLES                           | `zypper`        | ![Needs verification][needs-verification] | PIM, crypto and QtKeychain packages are not mapped                                |

## Dependencies and limitations

### CMake and CachyOS package audit

At M01 completion, `CMakeLists.txt` declared CMake 3.16, C++20 and Qt 6.7.0 as
minimums and required ECM and the KF6 ItemModels, Config and I18n components.
Today ECM and every KF6 component require 6.26.0, and the default desktop build
also requires KF6 ColorScheme, CoreAddons, KIO, WidgetsAddons and WindowSystem;
see [current CMake requirements](#current-cmake-requirements). Their CachyOS
versions were not recorded in the M01 audit. Qt Test and DBus are required
unconditionally, even when `BUILD_TESTING` or `WITH_DBUS` is disabled.

| Required build dependency                                        | CachyOS package       | Observed version |
| ---------------------------------------------------------------- | --------------------- | ---------------- |
| CMake 3.16 or newer                                              | `cmake`               | 4.5.1            |
| C++20 compiler                                                   | `base-devel`          | GCC 16.2.1       |
| Ninja generator                                                  | `ninja`               | 1.13.2           |
| ECM CMake modules                                                | `extra-cmake-modules` | 6.32.0           |
| Qt Core, DBus, Network, Sql, Test and Widgets, Qt 6.7.0 or newer | `qt6-base`            | 6.12.0           |
| Qt Core5Compat, Qt 6.7.0 or newer                                | `qt6-5compat`         | 6.12.0           |
| Qt Svg, Qt 6.7.0 or newer                                        | `qt6-svg`             | 6.12.0           |
| Qt WebEngineWidgets, Qt 6.7.0 or newer (`WITH_WEBENGINE=ON`)     | `qt6-webengine`       | 6.140.0          |
| KF6 ItemModels                                                   | `kitemmodels`         | 6.32.0           |
| KF6 Config and I18n                                              | `kconfig`, `ki18n`    | 6.32.0           |

> [!NOTE]
>
> `6.140.0` is the version of the Arch `qt6-webengine` package, as reported by
> pacman and the
> [Arch package database](https://archlinux.org/packages/extra/x86_64/qt6-webengine/).
> It is numbered separately from the Qt 6.12.0 libraries it was built against
> and is not a typo.

The earlier installer also installed `pkgconf` 3.0.11, `qt6-tools` 6.12.0 and
`qt6-declarative` 6.12.0. These are not direct components of the root CMake Qt
requirement; `qt6-declarative` belongs to the WebEngine dependency chain and
also provides Qt Quick for the optional Plasma widgets, for which today's
installer offers it.

> [!NOTE]
>
> The installer does not pin package versions; CMake checks the minimums while
> configuring, and the installer names packages that are too old. The versions
> above are observations from the tested rolling CachyOS repositories, not
> constraints; the CMake package summary is the source for effective minimums.

| Optional feature         | CMake dependency and constraint             | CachyOS package and evidence                                                   |
| ------------------------ | ------------------------------------------- | ------------------------------------------------------------------------------ |
| MIME parsing             | Mimetic (`WITH_MIMETIC`)                    | `mimetic` was not installed, so CMake disabled it.                             |
| OpenPGP messages         | Gpgmepp and QGpgmeQt6, each 1.24.0 or newer | `gpgme` 2.3.1, `gpgmepp` 2.2.0 and `qgpgme` 2.2.0 were installed and detected. |
| Secure credential plugin | Qt6Keychain                                 | `qtkeychain-qt6` 0.18.0 was installed and detected.                            |
| Spell checking           | KF6Sonnet 6.21.0 or newer                   | `sonnet` 6.32.0 was installed and detected.                                    |
| Akonadi address book     | KPim6AkonadiContactCore                     | `akonadi` and `akonadi-contacts` 26.08.3 were installed and detected.          |
| Handbook generation      | KF6DocTools 6.26.0 or newer                 | `kdoctools` 6.32.0 was installed and detected.                                 |

With `--install-deps`, optional packages missing from the configured
repositories are skipped with a warning. The installer runs `pacman -S --needed`
and does not upgrade the system; the M01 audit above was made with the earlier
installer, which ran `pacman -Syu`.

### Runtime limitations

| Area                             | Dependency or behavior                                                                                       | Current limitation                                                                                                                                                                                                                             |
| -------------------------------- | ------------------------------------------------------------------------------------------------------------ | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| IMAP and TLS                     | Qt Network supplies sockets and TLS; the observed host had the Qt OpenSSL TLS plugin.                        | ![Limitation][limitation] A working TLS backend and trusted certificates are needed for encrypted connections. An account can still be configured for cleartext. Real server and certificate behavior were not verified for M01.               |
| Local storage                    | The persistent cache uses Qt SQL's `QSQLITE` driver and the filesystem.                                      | ![Limitation][limitation] The observed host had the SQLite driver. If the persistent cache cannot open, setup reports an error and falls back to memory. Cached mail is not application-encrypted.                                             |
| Message rendering                | Qt6 WebEngineWidgets is required when `WITH_WEBENGINE=ON`.                                                   | ![Limitation][limitation] The observed renderer-enabled build and tests pass, but live-session and cross-distribution verification remain. A build with WebEngine disabled cannot display messages.                                            |
| Credentials and desktop services | QtKeychain, DBus, Sonnet, Akonadi and KDE documentation tools are optional integrations.                     | ![Limitation][limitation] Behavior depends on installed plugins and session services. Neither a secure credential provider nor desktop integration has been verified in the target session. The cleartext password plugin is built by default. |
| MIME and OpenPGP                 | Mimetic, GpgME++ and QGpgme are optional; encrypted-message support needs both the MIME and crypto features. | ![Limitation][limitation] The observed build disabled Mimetic, and therefore encrypted-message support.                                                                                                                                        |

See
[CAVEATS](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/CAVEATS.md#security-and-data-protection)
for security recommendations.

## Reproducing the current component checks

Use a separate development build directory so an existing installation is
untouched. The first configuration is deliberately **not a complete mail
reader**:

```bash
cmake -S . -B build-m01 -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DQT_MAJOR_VERSION=6 \
  -DWITH_WEBENGINE=OFF -DBUILD_TESTING=ON
cmake --build build-m01 --parallel 2
QT_QPA_PLATFORM=offscreen ctest --test-dir build-m01 --output-on-failure
```

This renderer-free configuration builds and passes the available CTest suites,
but it does not exercise message rendering, a real IMAP account, Plasma desktop
integration, installed plugins or message-reading workflows. The
renderer-enabled configuration was verified on the observed CachyOS and Qt
toolchain with:

```bash
cmake -S . -B build-m01-webengine -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DQT_MAJOR_VERSION=6 \
  -DWITH_WEBENGINE=ON -DBUILD_TESTING=ON
cmake --build build-m01-webengine --parallel 2
QT_QPA_PLATFORM=offscreen ctest --test-dir build-m01-webengine --output-on-failure
```

At M01 completion all 35 CTest cases passed, along with a temporary-prefix
installation, `--version` startup and the installer checks. Later work adds test
cases, so current counts differ.

> [!NOTE]
>
> Neither configuration exercises a real account. The opt-in live tests in
> `tools/dev-container/` cover multiple accounts, the embedded panels, reading,
> replies, attachments and failed sends against a disposable Dovecot server
> (`live-imap-accounts.sh`, `live-imap-panels.sh`, `live-imap-compose.sh` and
> others), plus POP3, JMAP and Nextcloud (`live-pop3.sh`, `live-jmap.sh`,
> `live-nextcloud.sh`). Real providers, SMTP submission and Plasma-session
> behavior remain unverified. On hosts without Plasma, use the dev container
> described in
> [building outside Plasma](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/CONTRIBUTING.md#building-outside-plasma).

[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[planned]: https://img.shields.io/badge/Planned-6e7781
[verified]: https://img.shields.io/badge/Verified-1a7f37
