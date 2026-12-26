# Development guide

This guide covers setup and contribution work for the `opus-mc` repository. Its
verified build requirements are those declared by the CMake project.

> [!NOTE]
>
> The repository is a KDE/PIM application fork and requires KDE and Qt
> development dependencies not listed as package names here.

## Requirements

- CMake 3.30 or newer
- Ninja
- A C++ toolchain
- Qt 6.10 or newer
- KDE Frameworks 6.31 or newer
- PIM dependencies declared by `CMakeLists.txt`, including KPim6WebEngineViewer
  6.9.0 or newer
- Pre-commit for repository-wide source checks

`PIM_REQUIRED_VERSION` defines the released dependency baseline independently of
the application's inherited `PIM_VERSION` development metadata. Use a coherent
KDE PIM stack; do not edit installed package version files or upgrade one
library in isolation to bypass CMake checks. Qt strict mode retains the `QPair`
compatibility alias required by the released PIM public headers.

## Setup and build

Set `KF6` to the intended installation prefix, then configure and build the
debug development preset:

```sh
cmake --preset dev
cmake --build --preset dev
```

The configure preset uses `KF6` as its install directory and creates
`build-dev`. If `KF6` is unset, CMake may use the source directory as the
install prefix; do not install there. Other presets are listed in
`CMakePresets.json`, including release, ASan, coverage, Clang, mold, unity, and
build-time tracing configurations.

## Install from a checkout

The root `install.sh` configures, builds, and installs the application from the
current checkout. It defaults to `~/.local`; use `--system` for `/usr/local` or
`--prefix DIR` for another destination. Run `./install.sh --check` first to
configure without building or installing. The installer uses CMake's install
manifest for `--uninstall`, leaving user settings and mail data untouched. Build
progress is displayed and saved in `build-install/install-logs/build.log` (or
the selected build directory). Automatic parallelism is limited by available
memory; use `--jobs N` to override it when sufficient memory is free. Individual
compilation steps may take several minutes.

The default platform policy is Linux on Arch Linux, CachyOS, or XrayOS.
`--install-deps` explicitly installs the listed packages with pacman; CMake
still checks that the installed Qt, Frameworks, and PIM versions meet project
requirements. See `./install.sh --help` for all options.

## Pre-commit

Install the hooks and run all configured checks. The `-f` option replaces an
existing pre-commit hook:

```sh
pre-commit install -f
pre-commit run --all
```

The `commit-msg` hook removes `Co-authored-by:` trailers that name AI tools, so
the `pre-commit install` command above installs it too. The hooks cover
whitespace, XML, YAML, JSON, C++, Python, Markdown, CMake, shell formatting, and
spelling. openSUSE users can install `pre-commit` with `python313-pre-commit`
through Zypper.

## Workflow

This fork does not use GitLab or KDE CI. The GitHub Actions workflow
`.github/workflows/ci.yml` runs on pushes and pull requests to `develop`,
`review`, and `main`:

- `lint` runs every pinned pre-commit hook with
  `pre-commit run --all-files --show-diff-on-failure`.
- `static-analysis` runs cppcheck (`--library=qt`) over `src/` and lists its
  findings in the job summary. It is advisory: it fails only when the
  repository variable `REQUIRE_CPPCHECK_CLEAN` is `true`.
- `build` configures and builds on Arch Linux, then, as an unprivileged user,
  runs the `ctest` suite offscreen under `dbus-run-session`, except two
  inherited Akonadi-isolated tests (`kmcomposerwintest` and `kmcommandstest`)
  tracked in [#144](https://github.com/mikepadiernos/opus-mc/issues/144), and
  the installer, default-mail, and runtime-data script tests. Opus MC's own
  isolated Akonadi tests, such as the feed, Markdown notes, local sources, and
  Nextcloud News and Notes resource tests, run there too.

Branch protection on `develop`, `review`, and `main` requires a pull request,
resolved review conversations, and both checks to pass before it merges, and
blocks force pushes and deletion. No approving review is required. Only
`develop` also requires the pull request's branch to be up to date. Changes
reach `develop` by pull request and move on with promotion pull requests:
`develop` to `review`, then `review` to `main`, each after CI passes on the
pull request and on the merge commit. Promotions leave merge commits on
`review` and `main` that `develop` does not contain. Once a promotion reaches
`main` and the three branches match by content, `develop` and `review` may be
fast-forwarded to `main`'s commit, so all three share one history; push only
fast-forwards, never force.

CI runs the test suite but not a live Plasma session, so run the local build,
tests, and pre-commit checks that cover a change, and add the Plasma checks it
needs to the change's "Verify" entry in [TODO](../TODO.md).

Analysis configuration lives under `tools/analysis/`. When running cppcheck,
pass `--suppress-xml=tools/analysis/cppcheck-suppressions.xml`. For
LeakSanitizer, explicitly configure `LSAN_OPTIONS` to use the absolute path to
`tools/analysis/sanitizers.supp`; it is not automatically loaded by a CI
service.

Use project-specific instructions and shared project rules for issue, branch,
review, commit, and pull request conventions. Do not modify generated source or
configuration files manually.

## Related documentation

[Architecture](architecture.md) | [Workspace layout](layout.md) |
[Global foundations and feature services](feature-services.md) |
[News source contract](news-sources.md) |
[Language and UI options](language-and-ui-options.md) |
[Build performance](performance.md) | [Testing](../testing/README.md)
