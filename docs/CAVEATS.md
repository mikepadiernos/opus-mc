# Caveats and limitations

These caveats describe the verified state of the `opus-mc` fork. They apply to
the repository as currently cloned.

> [!NOTE]
>
> A limitation is not necessarily a defect. Proposed rebranding work is tracked
> separately from confirmed inherited behavior.

## Rebranding is incomplete

- **Current behavior:** The executable (`opus-mc`), installed desktop entry
  (`io.github.mikepadiernos.opus-mc`), display name, application icon, and
  per-profile activation service belong to Opus MC; see the
  [native activation slice](development/architecture.md#standalone-suite-target).
  The CMake project and build target, the `kmail2` application component and
  configuration filenames, the `kmail` translation domain, notification
  configuration, some interface text such as **Configure KMail…**, other
  inherited icons, and internal source paths still use KMail names.
- **Conditions:** This applies to the current repository state and should be
  rechecked after rebranding work.
- **Impact:** The installed application identifies as Plasma Opus Mail Client on
  the desktop, but settings, notifications, and some menu text still show KMail
  names. Crash reports and telemetry no longer reach KDE as KMail: the crash
  reporter is given the product `opus-mc` and the
  [project tracker](https://github.com/mikepadiernos/opus-mc/issues), and
  telemetry is compiled out unless a build supplies Opus MC's own server. This
  has not been checked with DrKonqi in a real Plasma session; if the crash
  reporter still offers KDE's tracker, report the crash on the project tracker
  instead. See [KDE integration](integrations/kde.md#identity-and-kde-services).
- **Recommendation:** Keep each inherited identifier until it is intentionally
  migrated, so existing profiles keep working. This is a transition toward a
  standalone Plasma Opus suite app, not a permanent dependency on KMail,
  Kontact, or KOrganizer applications.
- **Tracking:** [#47](https://github.com/mikepadiernos/opus-mc/issues/47).

> [!WARNING]
>
> Renaming internal identifiers may affect configuration, desktop integration,
> D-Bus services, and user data. Review those surfaces before changing them.

## Side-by-side installation

- **Current behavior:** `install.sh` stages the KMail-based payload privately
  under `<prefix>/lib/opus-mc` and exports only a distinct `opus-mc` launcher
  and desktop entry. The launcher separates XDG configuration, data, cache,
  state, and a profile-specific Akonadi instance on the desktop session bus. It
  does not replace KMail's launcher. Mail defaults change only with
  `--default-mail`.
- **Conditions:** Coexistence applies to the installer and its launcher. Direct
  `cmake --install` and running the payload's `bin/opus-mc` bypass this
  arrangement; the payload refuses startup without a launcher session mode.
  Legacy installer layouts are refused, not migrated; retain the original build
  directory for upgrades and uninstall.
- **Dependency boundary:** The payload now includes maintained private patches
  for KMailTransport, QtKeychain, and LibKGAPI. Transport service, interface,
  and signal paths are Opus/profile scoped; credential read/write/delete
  services and OAuth wallet folders are profile scoped. The launcher and client
  reject loaded libraries without the required namespace contract. A curated
  data view exposes only approved agents and gives Opus-owned agents absolute
  private executable paths, preventing the system controller from choosing
  KMail's copy.
- **Native activation slice:** The executable, desktop identity, and
  profile-specific activation service now belong to Opus MC. Default Kontact
  startup/plugin coupling is removed, and agent message callbacks no longer
  activate KMail. Existing internal configuration filenames remain compatible.
  The
  [remaining acceptance gates](development/architecture.md#remaining-normal-session-gate)
  still prevent claiming full standalone acceptance.
- **Impact:** Accounts must be configured separately. Some internal IDs remain
  inherited. The launcher reads the desktop's `kdeglobals` and user theme
  resources without exposing the KMail profile. Normal-session mode makes the
  Plasma global menu reachable. EWS/InTune, Graph, migration, custom agents,
  and the inherited new-mail notifier are disabled in that mode. An
  existing unsupported account resource or unscoped Akonadi configuration fails
  preflight explicitly. Legacy migration/new-mail notifier records no longer
  block startup: their descriptors stay excluded and their configuration is
  retained. This is not a security sandbox, and separately configured clients
  still affect the same remote mail if pointed at the same account. The DAV
  resource, which the [Nextcloud integration](integrations/nextcloud.md) uses
  for calendars, tasks, and contacts, is allowed; its passwords go to the
  profile's scoped keychain like other accounts'. It still needs a Plasma
  session check in this mode.
- **Recovery:** Close the app before upgrading or uninstalling. Existing
  profiles must opt in with `opus-mc --adopt-desktop-session` or accept the
  application-menu consent dialog and reauthenticate; no old wallet entries are
  read, copied, or deleted by the transition. Explicit
  `OPUS_MC_SESSION_MODE=private opus-mc` restores the previous bus/credential
  arrangement. A second launch forwards arguments only to the active profile
  after checking for its application service. Startup or unavailable-session
  conflicts report a retryable error instead of opening another session.
  Uninstall removes only recorded installation files, preserving both app
  profiles and mail. An independently started named backend is refused and left
  running. Application-menu startup requires `kdialog` and presents startup
  errors visibly; terminal launching retains text diagnostics.
- **Verification:** Installer tests exercise a synthetic payload with real CMake
  staging, D-Bus sessions, desktop launching, and temporary profiles. A real
  Release build and staged installation also pass against the released PIM 6.9.0
  stack. Actual patched-library tests use a synthetic wallet and two profiles;
  the compiled client registers a real exported menu and activates a toolbar
  visibility action under a disposable headless KWin/Xwayland session. This is
  not a live Plasma panel or real-account test. Native Wayland menu association,
  both real-client startup orders, token refresh, notifications, and full
  mail/backend lifecycle acceptance remain unverified.
- **Tracking:** [#45](https://github.com/mikepadiernos/opus-mc/issues/45).

## Default main toolbar

- **Current behavior:** The main toolbar's default buttons are the hamburger
  menu, Mail, Calendar, Contacts, News, Tasks, Notes, a spacer, Sync, and the
  Application menu. Every feature is on by default once its backend is installed
  ([#180](https://github.com/mikepadiernos/opus-mc/issues/180)); a feature
  turned off in **Settings → Misc → Features**, or whose backend is missing, has
  its button disabled with a tooltip saying why. Each feature replaces the mail
  view with its own workspace in the main window. While another feature is
  shown, keyboard shortcuts of mail commands do nothing, but the same commands
  still work from the menus. **Address Book** in the menus still opens the
  separate address book application. The inherited buttons (New Message, Print,
  Check Mail In, Reply, Forward, Move to Trash, Create To-do, and others) are no
  longer on the default toolbar; add them back through **Settings > Configure
  Toolbars…**. See the [workspace
  layout](development/layout.md#main-toolbar-and-columns).
- **Impact:** Users used to the inherited toolbar must restore its buttons
  themselves. A one-step Classic button set is planned, not implemented.
- **Verification:** `maintoolbaractionstest` and `sidebarpresentationtest` run
  offscreen only. A real Plasma session, right-to-left layout, and long
  translated labels remain unverified.
- **Tracking:** [#111](https://github.com/mikepadiernos/opus-mc/issues/111) and
  [#117](https://github.com/mikepadiernos/opus-mc/issues/117).

## Icon normalization

- **Current behavior:** Icons in the main toolbar, other toolbars, the status
  bar, menus, the folder list, the Settings page list, and other standard
  controls are drawn at the visible size of the theme's Network, Activities,
  History, Logs, and Calendar icons, unless **Settings > Appearance > Layout >
  Icons** turns this off for an area or everywhere. The message list's row
  icons, such as the status and attachment icons, are drawn by messagelib's own
  delegate and keep their native size. Kontact's embedded mail part is not
  affected; only the Opus MC main window applies the setting.
- **Impact:** An icon theme whose message-list icons differ in size still shows
  that difference. Enlarged small icons can look slightly softer than native
  artwork.
- **Recommendation:** Turn off **Normalize icon sizes**, or the affected area,
  to see the theme's native artwork. Normalizing message-list icons would be
  built in the app around messagelib's delegate, as the row spacing is, and is
  not planned.
- **Verification:** `iconnormalizertest` runs offscreen with synthetic icons and
  the Fusion style. Breeze, Starkly, other icon themes, fractional scaling, and
  a real Plasma session remain unverified.
- **Tracking:** [#213](https://github.com/mikepadiernos/opus-mc/issues/213).

## Hiding main window areas

- **Current behavior:** **View** shows or hides the menu bar, main toolbar,
  folder list, message preview, and status bar, and **View > Folder Sections**
  each folder section. Folder sections can be hidden only in accordion mode;
  the Classic folder tree always shows every top-level folder. Showing or
  hiding the message preview changes the **Message preview pane** setting and
  lays out every main window again. Kontact's embedded mail part offers only
  the folder list, message preview, and folder sections.
- **Impact:** Hiding the message preview briefly rebuilds the window's panes
  and menus. A hidden folder list cannot be used to choose folders; the
  **Go** menu, folder shortcuts, and search still work.
- **Recommendation:** Show the folder list again from **View**, or from
  **Settings > Appearance > Layout > Show**, its two places.
- **Verification:** `areavisibilitytest` and `folderaccordiontest` run
  offscreen. A real Plasma session and Kontact remain unverified.
- **Tracking:** [#214](https://github.com/mikepadiernos/opus-mc/issues/214).

## Hiding the HTML tab

- **Current behavior:** With **Hide the HTML tab for plain-text messages** on
  (the default), the message format tabs show only **Plain Text**, and
  **Calendar** when present, for a message with no HTML part. The check walks
  the MIME tree. Encrypted messages keep the tab, because their HTML is not
  visible until decryption.
- **Impact:** With **Prefer HTML to plain text** set globally or per folder, a
  plain-text message may still be drawn as HTML while its only tab reads
  **Plain Text**. This is not yet confirmed on a live session.
- **Recommendation:** Turn the option off in **Settings > Appearance > Layout >
  Reader** if the single tab is confusing.
- **Verification:** `messageformattabbartest` covers the tab bar with HTML
  hidden. The reader's MIME check and a live KDE session remain unverified.
- **Tracking:** [#221](https://github.com/mikepadiernos/opus-mc/issues/221).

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

## KDE library updates

- **Current behavior:** Opus MC started as a fork of KDE KMail and is now a
  separate application. It does not track upstream KMail changes, but it builds
  on the distribution's KDE libraries, such as messagelib and Akonadi.
- **Impact:** A library update can change internals the app relies on, such as
  the message list's search row and status filter buttons. The status filter
  actions then turn off and the inherited buttons stay visible, and
  `statusfilteractionstest`, which runs against messagelib's real search row,
  fails in CI.
- **Recommendation:** Build and run the tests against new library versions
  before promoting a build, and update this documentation when behavior
  changes.

## User documentation coverage

- **Current behavior:** The active user guidance covers source-verified safety
  and workflow details, but is not a complete manual.
- **Impact:** Provider-specific setup is not yet documented as current
  `opus-mc` behavior. Account and identity setup, mail workflows, and
  troubleshooting are documented as source-verified only, not as tested in a
  live KDE session.
- **Recommendation:** Add a topic once it is verified against the current
  source, and mark it "source-verified only" until a live KDE session confirms
  it. Only call a topic "tested" after the live run, tracked in
  [#207](https://github.com/mikepadiernos/opus-mc/issues/207). Provider-specific
  setup stays out of the guide until it is verified. Archived material in
  `docs/.old/` is not a source of truth.

## Feature limits

- **Current behavior:** The feature workspaces cover what the
  [user guide](philosophy/user-guide.md) describes, with these limits:
  - **Calendar:** the event dialog sets daily, weekly, monthly (on the start's
    day), and yearly repeat rules, and reminders at an offset from the start.
    Other rules, such as "the second Tuesday", and reminders at a fixed time are
    kept but cannot be edited. Invitations go out only through a CalDAV server
    such as Nextcloud; a calendar only on this computer cannot send them.
    People are invited by typing their addresses, without completion from the
    address book. The dialog shows and takes times in this computer's time
    zone and keeps an event's own zone, but cannot show that zone or choose
    another. **Edit Again** offers only the last save that failed.
  - **Tasks:** the table sorts, filters by tag, and edits cells in place, but
    does not group rows.
  - **News:** full article text is for Local Feeds only, at most 10 new
    articles' pages per update, and the main text is found by a heuristic that
    can miss on unusual pages. Newsgroups are not supported.
  - **Notes:** attachments are copied into the local notes folder, so notes
    from a Nextcloud account cannot take them. A Nextcloud Notes category
    exists on the server only while it holds a note; empty ones made here are
    remembered on this computer.
  - **Nextcloud:** Deck and KDE Online Accounts are not supported. A Nextcloud
    Notes or News change refused by the server is kept, as a separate note or
    by bringing back the server's state, rather than retried forever.
- **Impact:** Workflows outside these limits still need KOrganizer,
  KAddressBook, or the Nextcloud web interface.
- **Verification:** Each limit is covered by the tests listed in
  [Testing](testing/README.md#feature-workspaces); none of the workspaces has
  run against real accounts in a Plasma session yet.
- **Tracking:** [#454](https://github.com/mikepadiernos/opus-mc/issues/454),
  [#455](https://github.com/mikepadiernos/opus-mc/issues/455), and the M02 to
  M06 milestones in the [roadmap](ROADMAP.md).

## Related documentation

[Roadmap](ROADMAP.md) | [Pending tasks](TODO.md) |
[Upstream reference](parity/reference.md)
