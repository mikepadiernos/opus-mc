# Quality specifications

These specifications set methods, checks, and gates. They record no results:
nothing here has been measured or run unless it says so. Results go in
[testing](../testing/README.md#results) or in the files named below.

Tests reduce risk; they do not prove the absence of defects. Every record of a
check names what was skipped, failed, or not tested.

## Establish performance and reliability baselines

Tracking: [#36](https://github.com/mikepadiernos/opus-mc/issues/36).
[M00](../ROADMAP.md#m00-global) owns the fixtures, metadata, and methods.
[M09](../ROADMAP.md#m09-refinements) owns optimization based on them.

### What exists now (baselines)

- No test measures time. No test under `src/` uses `QBENCHMARK` or
  `QElapsedTimer`, and the startup code has no timing points.
- [Build performance](../development/performance.md) covers compile time only,
  through the `ftime-trace` preset and ClangBuildAnalyzer.
- `CMakePresets.json` has `profile` (RelWithDebInfo), `asan`
  (`ECM_ENABLE_SANITIZERS` set to `address;undefined`), `coverage`, and
  `clazy`. `tools/analysis/sanitizers.supp` holds one LeakSanitizer
  suppression. No sanitizer run has been recorded, and CI runs none.
- The
  [Impresario carryover](../parity/plasma-impresario.md#reliability-and-release-quality)
  lists workload budgets for large folders and bulk actions as "nothing
  measured yet".
- The opt-in [local services](../testing/local-services.md) in
  `dev/compose.yaml` run Stalwart, Dovecot, Radicale, INN, and Mailpit on
  `127.0.0.1`. `dev/seed/seed.py` loads two sample messages, one event, one
  contact, and three news articles. There is no generator for large mailboxes.
- `akonadi-sqlite-imapofflinescenariotest` syncs, goes offline, changes mail,
  and reconnects against the Dovecot fixture. It skips itself unless the
  server is set, so CI only builds it.
- `KMKernel::recoverDeadLetters()` reopens composers saved in the
  `kmail2/autosave` folder. It is the existing crash recovery path for drafts.

### Specification (baselines)

#### Fixtures

- Generate mail with a script that takes a seed and writes the same messages
  every time. Name each fixture by tier, seed, and generator commit.
- Load the same fixture into a Local Folders (Maildir) source and into the
  Dovecot account, so local and IMAP runs use the same data.
- Folder tiers are inputs, not results: 1,000, 10,000, and 100,000 messages in
  one folder, plus an account with many folders. Revise the tiers after the
  first baseline if they do not separate fast and slow paths.
- Each tier mixes threads, read and unread mail, flags, HTML and plain text,
  and non-ASCII headers in fixed proportions set by the generator.
- Attachments: none, one small file, one of a few megabytes, one near the
  25 MB limit many providers use, and a message with many attachments.
- Search queries: a subject word, a sender address, a body phrase, a date
  range, a status such as unread, and a combination. Run each in one folder
  and across all folders, with the local index and, where offered, on the
  server.

#### Workloads

- **Cold start:** Akonadi stopped and file caches dropped, or the first launch
  after a reboot.
- **Warm start:** Akonadi running and Opus MC started before in the same
  session.
- **First interactive window:** from launch until the startup folder is shown
  and the message list takes keyboard input. `slotShowStartupFolder()` is the
  deferred startup step to mark.
- **Settings ready:** from **Configure** until the first page is drawn and
  takes input.
- **Navigation:** switching folders until the list is filled; next and
  previous message until the reader has drawn it.
- **Search:** from submit to the first result and to the last.
- **Sync:** a full sync of each tier from the Dovecot fixture, from start
  until the resource is idle.
- **Interrupted sync:** pause the server container mid-sync
  (`docker compose pause dovecot`), cut the network, kill the IMAP resource,
  run `akonadictl restart`, and kill the client. Measure the time until counts
  and messages match the server again, and record any loss or duplicates.
- **Restart and recovery:** kill a composer with unsaved text; restart with
  mail waiting in the outbox; kill the client while sending to Mailpit. Record
  what was kept, what was lost, and what was sent twice.
- **Resource use:** peak and steady memory and CPU time for `opus-mc`, the
  Akonadi server, and each resource process during each workload.

#### How to measure

- Add an opt-in logging category for timing points, off by default, that logs
  named milestones. Run it with `QT_MESSAGE_PATTERN` set to include
  `%{time process}`, so each line carries the time since process start.
- Use outside tools for the rest: `/usr/bin/time -v` and `/proc` for memory,
  `perf stat` for CPU, and heaptrack or Hotspot to find where time and memory
  go once a workload looks slow.
- Use the `profile` preset for timing runs. Debug builds are not baselines.
- Run each workload at least 10 times. For warm runs, discard the first.
  Report the median, minimum, maximum, and interquartile range, not a single
  number.
- Record with every result: machine (CPU, memory, storage type), distribution,
  kernel, Qt, Frameworks, and PIM versions, build preset and commit, session
  (Plasma version, Wayland or X11, or offscreen), display scale, fixture name
  and seed, sample count, and the distribution of times.
- Keep results in a new `docs/testing/baselines.md`, one table per workload.
  Write "not measured" for workloads whose feature is not yet usable, and list
  noisy, unavailable, or untested environments.

#### Rules

- Ordinary tests never assert a time. Timing scripts are opt-in and do not
  decide CI pass or fail. Shared CI runners are too noisy for baselines.
- Measure a feature once it is usable. Do not estimate unimplemented features.
- Set a threshold only after a baseline has been recorded and reviewed. A
  threshold names the workload, fixture, environment, statistic, and margin.
- Optimize only a measured bottleneck, with a profile that shows the cost.
  After the change, rerun the same workloads on the same machine and build.
- Run the test suite under the `asan` preset with the suppression file before
  each release, and record every finding.
- Before the Opus MC message list
  ([#401](https://github.com/mikepadiernos/opus-mc/issues/401)) becomes the
  default, run the same workloads on it and on Classic.

### Acceptance (baselines)

- The fixture generator, tiers, queries, and workloads above are committed
  and produce the same data from the same seed.
- The timing points and the method are documented, and a first baseline with
  full metadata exists for every usable workflow.
- No ordinary test depends on hardware timing.
- Thresholds exist only for workloads with a reviewed baseline.
- After a change, the affected workloads are rerun under the same conditions,
  and untested environments are listed.

## Specify cross-feature polish, regression, and release gates

Tracking: [#37](https://github.com/mikepadiernos/opus-mc/issues/37).
[M09](../ROADMAP.md#m09-refinements) owns the gates.

### What exists now (release gates)

- `.github/workflows/ci.yml` runs on pull requests and pushes to `develop`,
  `review`, and `main`, with three jobs:
  - `lint`: every pre-commit hook, including clang-format, gersemi, ruff,
    codespell, markdownlint, shfmt, and XML formatting.
  - `static-analysis`: cppcheck on `src/` only. It is advisory unless the
    repository variable `REQUIRE_CPPCHECK_CLEAN` is `true`. `agents/`,
    `ktnef/`, and the other top-level parts are not scanned.
  - `build`: a Debug build with `BUILD_TESTING=ON` in an Arch Linux container,
    then the whole `ctest` suite offscreen as an unprivileged user under
    `dbus-run-session`, with a 300-second timeout per test. It then runs
    `tests/install-test.sh`, `test_default_mail.py`, `test_runtime_data.py`,
    and `tests/dev/test_feed_fixtures.py`.
- The `ctest` run excludes `akonadi-sqlite-kmcomposerwintest` and
  `akonadi-sqlite-kmcommandstest`
  ([#144](https://github.com/mikepadiernos/opus-mc/issues/144)).
- These run only locally: the headless KWin global-menu smoke test, the
  native-activation smoke test, the private `packaging/runtime` build with
  `runtimeisolationtest`, `globalmenutest`, and `accountwizardtest`, and
  `tests/dev/test_local_services.py`.
- `akonadi-sqlite-imapofflinescenariotest` needs the opt-in Dovecot fixture.
  No other test runs the application against the local services.
- [CAVEATS](../CAVEATS.md) records verified limitations with behavior,
  impact, verification, and tracking. [EDGE](../EDGE.md) lists edge cases,
  all still Planned. [TODO](../TODO.md) has a **Verify** list per feature, and
  most of those need a real Plasma session that has not been run.
- The
  [suite acceptance plan](../integrations/workspace-activities.md#delivery-and-verification)
  covers Activities, but #14 and #38 have not delivered runtime behavior.
- Current documents disagree on details a release gate depends on:
  - The `ci.yml` comment says three Akonadi-isolated tests are excluded, and
    so does [M00 item 4](../ROADMAP.md#m00-global). The pattern excludes two,
    as [testing](../testing/README.md#setup-and-execution) says.
  - [Architecture](../development/architecture.md#operations-and-verification)
    says no GitHub Actions workflow is configured.

### Specification (release gates)

#### Shared behavior for every workflow

- **Action:** a command gives visible feedback at once. Work that takes time
  appears in the operations center
  ([#417](https://github.com/mikepadiernos/opus-mc/issues/417)), with Cancel
  where cancelling is safe.
- **Status:** status text names the object and the outcome, for example the
  folder and how many messages moved.
- **Focus:** after a dialog, refresh, or completed action, focus returns to
  where the user started, or to the result.
- **Error:** a failure says what failed, what was kept, and what to do next,
  in the feature's own terms. Partial results are reported as partial.
- **Recovery:** drafts, the outbox, and pending changes are never dropped
  silently. Cancelling does not roll back changes the server already made.

#### Workflow-to-test map

- Keep a map in a new `docs/testing/workflows.md`, one row per implemented
  workflow, with these columns: success, cancellation, partial failure,
  recovery, persistence, cross-feature effects, evidence tier, and gaps.
- Each cell names a test, a repeatable manual check, or "gap".
- Mail rows cover connect, read, triage, reply, and send, plus: restart during
  submission, unknown server acceptance, a failed Sent copy or flag update
  after acceptance, rules changed after a preview, stale notification
  actions, partial or offline search coverage, and ambiguous Message-IDs.
- Each optional integration is checked unavailable, disabled, and failing,
  with unrelated features still working.
- Destructive and sensitive checks use the local services and synthetic data
  only. The local services stay opt-in and outside the normal `ctest` run.
- Once #14 and #38 deliver, add the Activities rows from the suite acceptance
  plan, and assert no unintended send or upload, no sender change, no access
  to another app's private configuration, and no reporting of mail history.

#### Evidence tiers

1. **Headless:** CI and local offscreen tests.
2. **Local automated:** the smoke tests and `packaging/runtime` tests that do
   not run in CI.
3. **Disposable server:** the local services, with synthetic accounts.
4. **Real Plasma:** a disposable Plasma session with the built client.
5. **Live provider:** a real account at a real provider.

Each capability states which tiers it needs. Fake-event tests, synthetic
installer checks, and private-bus checks never stand in for tier 4.

#### Release gates

1. **CI:** all three jobs pass on the release commit. Record the cppcheck
   finding count while the job is advisory.
2. **Exclusions:** every excluded or skipped test has an open issue and is
   listed in the release notes.
3. **Local checks:** the tier 2 checks pass on the release commit.
4. **KDE libraries:** build and test against the distribution's KDE libraries,
   as in [M09 item 3](../ROADMAP.md#m09-refinements).
5. **Per-capability evidence:** each capability claimed in the release notes
   lists its tiers and results. A missing required tier blocks that claim, not
   the release of other capabilities.
6. **Standalone:** on a clean system without KMail, Kontact, or KOrganizer
   installed or running, with KDE libraries and backend services allowed,
   verify every enabled PIM feature. Repeat with those applications installed
   and running. Check identities, profiles, agent ownership, activation,
   uninstall safety, and the session wallet, notifications, and Activities;
   add `opus-fm` handoffs after
   [#47](https://github.com/mikepadiernos/opus-mc/issues/47).
7. **Full client:** connect, read, triage, and reply against the local
   services with synthetic mail, delivery seen in Mailpit, and logs kept.
8. **Accessibility and localization:** changed screens pass the
   [checks below](#define-accessibility-and-localization-acceptance-criteria).
9. **Performance:** once thresholds exist, baselined workloads stay within
   them, measured as in
   [baselines](#establish-performance-and-reliability-baselines).
10. **Documents:** open caveats are triaged, the disagreements above are
    fixed, EDGE items are run for claimed capabilities, and the release notes
    list known limitations and untested environments.

Do not carry over another project's completion badges, timing claims,
platform list, or provider assumptions.

#### Polish review

- Walk complete workflows across features, especially handoffs such as mail
  to calendar, contacts, and tasks.
- Rank each finding: blocks the task, causes an error, slows the user, or
  cosmetic. Fix in that order.

### Acceptance (release gates)

- `docs/testing/workflows.md` exists and maps every implemented workflow, with
  gaps marked.
- The shared behavior rules are linked from feature issues.
- The release gates are adopted, and the first release records the result of
  each gate, including skipped environments and remaining gaps.
- No release note implies that tests prove the absence of defects.

## Define accessibility and localization acceptance criteria

Tracking: [#40](https://github.com/mikepadiernos/opus-mc/issues/40).
[M00](../ROADMAP.md#m00-global) owns the criteria. Each feature and
[M09](../ROADMAP.md#m09-refinements) verify against them.

### What exists now (accessibility)

- Offscreen tests check accessible names or states in
  `sidebarpresentationtest`, `settingspagelisttest`, `folderaccordiontest`,
  `featureaccordiontest`, `dayviewtest`, `searchfilterssettingswidgettest`,
  and `messageformattabbartest`.
- `folderaccordiontest` and `messageformattabbartest` check right-to-left
  layout; `folderaccordiontest` also checks large fonts.
- `accentselectionstyletest` picks black or white text on the accent, and
  `plasmaaccenttest` derives selection and link colors from it.
- [Testing](../testing/README.md#coverage) and [TODO](../TODO.md) list as
  unverified: screen readers, a real Plasma session, high-contrast review,
  fractional scaling, other icon themes, and translated labels.
- The [design principles](../philosophy/design.md#appearance-and-interaction)
  require keyboard access, visible focus, accessible names and states, system
  colors, high contrast, reduced motion, narrow windows, scaling, long
  translations, and right-to-left layouts, with color never the only cue.
- Strings use the `kmail` translation domain. `po/` has catalogs in 82
  languages from KDE, installed by `ki18n_install(po)`. `po/` has not changed
  since the baseline import, so strings added by Opus MC have no
  translations.
- **Settings > Accessibility** holds text-to-speech and speech-to-text
  settings.

### Specification (accessibility)

#### Checks

- **Keyboard:** every essential action has a keyboard path. Tab order follows
  the screen. No control traps focus. Escape and the region keys behave as in
  [region focus](../philosophy/design.md#region-focus-and-shortcuts-proposed).
  Shortcut conflicts are shown, not reassigned silently.
  - Automated: QtTest key events, as in `folderaccordiontest`.
- **Focus:** focus is always visible, and returns to a predictable place after
  a dialog, refresh, or removal of the focused item.
- **Name and state:** every interactive control has an accessible name, from a
  label, buddy, or `setAccessibleName`. Icon-only buttons also have a tooltip.
  Checked, expanded, selected, and disabled states are exposed.
  - Automated: a shared test helper walks a window's `QAccessible` tree and
    fails on unnamed interactive controls.
- **Screen reader:** each workflow is completed with Orca in a Plasma session.
  Record what was read at each step.
  - Scripted AT-SPI scenarios, as planned in M00 item 4, repeat them. KDE's
    selenium-webdriver-at-spi is the candidate tool to evaluate.
- **Contrast:** custom colors meet WCAG 2.1 contrast ratios, 4.5:1 for text and
  3:1 for large text and control boundaries, against both light and dark
  schemes. Status never relies on color alone.
  - Check with Breeze, Breeze Dark, and a high-contrast scheme.
- **Scaling:** no clipped, overlapping, or unreachable content at 100%, 150%,
  and 200% scale, with large fonts, and from 800x600 to 2560x1440.
  - Offscreen tests can use `QT_SCALE_FACTOR`. Fractional scaling needs a
    Wayland session.
- **Reduced motion:** with Plasma's animation speed set to instant, nothing
  animates. Custom animations read the style's animation duration.
- **Right-to-left:** layouts, icons with direction, and keyboard navigation
  mirror. Check with the `-reverse` option and in an Arabic or Hebrew session.

#### Localization

- Every user-visible string uses `i18n`, `i18nc`, `i18np`, or `i18ncp`, with
  KDE's semantic context such as `@action` or `@label`. Do not build sentences
  by joining strings.
- Plurals use the plural forms. Dates, times, numbers, and sizes use
  `QLocale` or `KFormat`.
- Text that names data, such as folder names saved on disk, stays stable
  across languages.
- Check long strings with a translation known for long text, such as German or
  Finnish, or a pseudo-locale, at the narrow one-column layout and at the
  minimum window size.

#### Desktop behavior

- In a real Plasma session, check the color scheme and accent, the icon theme,
  fonts, and restored window and pane state after restart, including after a
  change of scale or language.
- Record each environment: Plasma version, Wayland or X11, scale, theme,
  locale, and assistive tool. List environments that could not be checked.

#### Feature acceptance

Each feature issue copies this list and marks each line as automated, manual,
or not applicable with a reason:

- Keyboard path for every essential action; visible focus; focus return.
- Accessible names and states; no unnamed controls in the walker test.
- Screen reader pass recorded.
- Contrast and non-color cues in light, dark, and high-contrast schemes.
- Scale, large-font, and size checks without clipping.
- Reduced motion.
- Right-to-left layout.
- Long-string locale at the narrow layout.
- All strings translatable with context.

### Acceptance (accessibility)

- These checks are linked from every feature issue and from the
  [release gates](#release-gates).
- The accessibility walker helper exists and runs in `ctest`.
- The first scripted AT-SPI scenario runs locally, or the reason it cannot is
  recorded.
- Each feature records its results and the environments it could not check.

## Plan behavior-preserving code-health refinements

Tracking: [#42](https://github.com/mikepadiernos/opus-mc/issues/42).
[M09](../ROADMAP.md#m09-refinements) owns this work.

### What exists now (code health)

- Pre-commit runs formatters and linters, including clang-format, gersemi,
  ruff, codespell, markdownlint, and shfmt.
- cppcheck runs in CI on `src/` only and is advisory. The `clazy`, `asan`, and
  `coverage` presets exist; none runs in CI, and no result has been recorded.
  Whether the build honors `BUILD_COVERAGE` from the preset is unconfirmed.
- The largest inherited files are `kmmainwidget.cpp` (6,315 lines),
  `kmcomposerwin.cpp` (4,320), `kmcommands.cpp` (2,027), and `kmkernel.cpp`
  (1,983).
- [Inherited TODO and FIXME markers](inherited-todos.md) sorts all 67
  inherited markers. Its follow-ups are behavior fixes, not refactors.
- `src/kmundoredomanager.cpp` has no tests.

### Specification (code health)

#### Choosing a slice

- Start from evidence: an issue, a caveat, a failing or excluded test, a
  sanitizer or cppcheck finding, a measured cost, or code that cannot be
  tested as it stands.
- Keep it bounded: one behavior contract, a few files, one pull request.
- Change no behavior. A fix or a feature is a separate issue and pull request.
- No broad rewrites, and no slice in code that a feature is about to replace.

#### Doing a slice

1. Write the behavior contract: inputs, outputs, side effects, and edge cases,
   each traced to a test, a document, or a manual check.
2. Add tests that pin the current behavior, and see them pass before any
   change.
3. Refactor. Keep it in its own commit.
4. Rerun the same tests and the full `ctest` suite, plus any manual checks the
   contract names.
5. Record the rationale, the contract, the tests, the evidence, and the gaps
   that remain in the pull request.

Static analysis and coverage point to risk; they do not show correctness.
Record checks that could not run.

#### Candidate slices

These were found by reading the code. Only the unused undo class is done.

- **Tag setting in two windows:** `KMMainWidget` and `KMReaderMainWin` both
  have `slotSelectMoreMessageTagList()` and `toggleMessageSetTag()` with the
  same bodies. Contract: same `KMSetTagCommand` mode and items; an empty
  selection does nothing. Move the shared part into one helper with a test.
- **Quick search to search pattern:** `slotRequestFullSearchFromQuickSearch()`
  maps each quick search term to a search rule inside a 6,000-line widget.
  Move the mapping into a function and test each term type, including the
  types it now drops. Fixing the dropped types is a separate issue.
- **Unused undo class:** `KMUndoInfoChangeStatusItems` was never created.
  Done: [#605](https://github.com/mikepadiernos/opus-mc/issues/605) removed it.
- **Delayed action state:** `startUpdateMessageActionsTimer()` refreshes
  message actions after 500 ms, and an inherited comment warns they can be
  stale until then. Take this on only if a stale action can be reproduced.

### Acceptance (code health)

- Every slice has a rationale, a behavior contract, tests written first, and
  before and after evidence.
- No slice adds a feature or changes behavior.
- Gaps in coverage and tooling are written down.
- Broad refactors stay out of scope.
