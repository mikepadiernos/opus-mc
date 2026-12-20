# Project Instructions

@~/Library/Projects/CLAUDE.md

## Project

The application name is **Plasma Opus Mail Client**. Its short name is
`opus-mc`.

## CI

`.github/workflows/ci.yml` runs on pushes and pull requests to `develop`,
`review`, and `main`. Branch protection on those branches requires a pull
request and both jobs to pass; only `develop` also requires the pull request's
branch to be up to date:

- `lint`: `pre-commit run --all-files --show-diff-on-failure`
- `build`: on `archlinux:latest`,
  `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON`,
  `cmake --build build`, then the whole suite with `QT_QPA_PLATFORM=offscreen`:

  ```sh
  dbus-run-session -- ctest --output-on-failure --no-tests=error --timeout 300 \
    -E '^akonadi-sqlite-(kmcomposerwintest|kmcommandstest|archivemailwidgettest)$'
  ```

  The three excluded Akonadi-isolated tests are tracked in #144. It then runs
  `tests/install-test.sh`, `tests/test_default_mail.py`, and
  `tests/test_runtime_data.py`. Tests run as an unprivileged user: QtWebEngine
  will not start as root, and the installer refuses default-mail changes as
  root.

Promotions leave merge commits on `review` and `main` that `develop` never
contains, so the three branches match by content rather than by commit. Do not
push to them directly to realign their commits.
