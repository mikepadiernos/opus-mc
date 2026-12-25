# Project Instructions

@~/Library/Projects/CLAUDE.md

## Project

The application name is **Plasma Opus Mail Client**. Its short name is
`opus-mc`.

## Product principle: offline first

Every feature must work on this computer without depending on a server. Build
each feature local first, on the local store, with no account or network needed
to open and use it. Online services such as Nextcloud are optional additions the
user requests or turns on, and they plug into the same local model; turning one
off or losing the connection leaves the feature working.

Groom, build, and verify every feature against the
[offline scenario](docs/philosophy/scope.md#offline-scenario): go online briefly
and everything downloads in full; go offline and keep reading, creating,
changing, and deleting items, across restarts; when the connection returns, the
app sends the waiting changes in order and reports conflicts. Use Akonadi's
offline change recording and resources that declare they need the network, never
a second queue or cache. For News, see
[news-sources.md](docs/development/news-sources.md).

## Product principle: Opus MC and Classic versions

Where Opus MC offers its own version of a KMail view or function, the Opus MC
version is the default and the original stays available as the **Classic**
version, never called "KMail" in the interface. Both implement one interface
over the same data, so menus, shortcuts, toolbars, and commands are written
once. Put the original behind the interface first with no visible change, then
build the Opus MC version, then the switch, which keeps the user's account,
folder, selection, search, focus, and unsaved edits. The Opus MC version becomes
the default in a release only after it matches the Classic version's commands,
performance, and accessibility, checked by one contract test suite run against
both. See
[Opus MC and Classic versions](docs/philosophy/design.md#opus-mc-and-classic-versions).

## CI

`.github/workflows/ci.yml` runs on pushes and pull requests to `develop`,
`review`, and `main`. Branch protection on those branches requires a pull
request and the `lint` and `build` jobs to pass; only `develop` also requires
the pull request's branch to be up to date:

- `lint`: `pre-commit run --all-files --show-diff-on-failure`
- `static-analysis`: advisory `cppcheck --library=qt
  --enable=warning,style,performance` with `--std=c++20` over `src/` only.
  Findings go to the job summary and do not fail the job unless the repository
  variable `REQUIRE_CPPCHECK_CLEAN` is `true`; `agents/`, `ktnef/` and the other
  top-level components are not analyzed yet.
- `build`: on `archlinux:latest`,
  `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON`,
  `cmake --build build`, then the whole suite with `QT_QPA_PLATFORM=offscreen`:

  ```sh
  dbus-run-session -- ctest --output-on-failure --no-tests=error --timeout 300 \
    -E '^akonadi-sqlite-(kmcomposerwintest|kmcommandstest)$'
  ```

  The two excluded Akonadi-isolated tests are tracked in #144. It then runs
  `tests/install-test.sh`, `tests/test_default_mail.py`, and
  `tests/test_runtime_data.py`. Tests run as an unprivileged user: QtWebEngine
  will not start as root, and the installer refuses default-mail changes as
  root.

Promotions leave merge commits on `review` and `main` that `develop` never
contains, so the three branches match by content rather than by commit. Do not
push to them directly to realign their commits.
