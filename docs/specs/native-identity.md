# Native identity and ownership

Tracking: [#47](https://github.com/mikepadiernos/opus-mc/issues/47).
[M00](../ROADMAP.md#m00-global) owns this work. Related issues: the installer
(#45), opt-in default mail (#48), Accounts (#57), feature flags (#59), and live
verification (#207).

This document answers the open planning slices of #47: the dependency audit,
profile and agent ownership with explicit import, and lifecycle contracts for
the optional features. It also records what exists for packaging, the Plasma
session, and clean installation, and lists the live checks still needed.

It is a plan. A Specification section describes behavior to build; only a
What exists now section describes what is built. The audit read
`origin/develop` at commit `132d241` on 2026-12-30. Package data came from the
Arch Linux package search on the same day. Repositories change, so repeat the
package check before relying on it.

## Audit application and backend dependencies

### What exists now (audit)

#### Dependencies by kind

`CMakeLists.txt` and `src/CMakeLists.txt` find only libraries. The table also
lists the backends and applications the running app uses.

| Dependency | Kind | Need | KMail tie |
| --- | --- | --- | --- |
| Qt 6.10+ and KDE Frameworks 6.31+ | Library | Required | No |
| KDE PIM libraries 6.9.0+ | Library | Required | No |
| Gpgmepp, LibGpgError, KTextAddons | Library | Required | No |
| Akonadi server | Backend | Required | No |
| Akonadi Search and its indexing agent | Library, agent | Required | No |
| kdepim-runtime resources | Backend | Required | No |
| KMailTransport, QtKeychain, LibKGAPI | Library | Private copy | No |
| Account wizard | App | Private copy | Name only |
| KPim6 AkonadiCalendar | Library | Optional | No |
| KF6 Syndication | Library | Optional | No |
| KAccounts | Library, service | Optional | No |
| Plasma Activities | Library | Optional | No |
| KUserFeedback | Library | Off by default | No |
| kdialog | Utility | Menu start | No |
| KontactInterface | Library | Not used | Was the host |
| KAddressBook | App | Optional | Yes |
| Kleopatra | App | Optional | No |
| Akonadi Import Wizard | App | Optional | Yes |
| PIM Data Exporter | App | Optional | Yes |
| kdepim-addons | Plugins | Optional | Yes |

Notes on the table:

- **KDE PIM libraries:** Akonadi, AkonadiMime, AkonadiContactWidgets,
  IdentityManagement, Ldap, MailTransport, GAPI, TextEdit, Gravatar,
  Libkdepim, Libkleo, KSieveUi, MailCommon, MessageCore, MessageComposer,
  MessageList, MessageViewer, WebEngineViewer, PimCommonAkonadi,
  TemplateParser, Tnef, and MailTransportDBusService. All use the released
  minimum `PIM_REQUIRED_VERSION` 6.9.0, separate from the inherited
  development version 6.9.40.
- **Akonadi Search:** required on Linux unless `FORCE_DISABLE_AKONADI_SEARCH`
  is set. Its `akonadi_indexing_agent` is on the approved agent list.
- **kdepim-runtime:** the IMAP, POP3, Maildir, mbox, DAV, Google, iCalendar,
  and vCard resources and the mail dispatcher agent come from this package.
  `packaging/runtime/agents.json` approves them. The installer's Arch package
  list in `install.sh` does not include `kdepim-runtime`; the CI container
  installs it.
- **Private copies:** `packaging/runtime/` builds QtKeychain 0.18.0,
  LibKGAPI 26.12.0, KMailTransport 26.12.0, and the account wizard from
  `kmail-account-wizard` 26.12.0, each hash-pinned and patched. The patches
  scope credential and transport names by profile, and the wizard patch
  finishes automatic setup (#499, PR #501). The system copies are still needed
  at build time. The bundled wizard means the `kmail-account-wizard` package is
  not needed.
- **Optional features:** without AkonadiCalendar, CMake turns off Calendar and
  Tasks. Without Syndication, it turns off News and the feed resources. Without
  KAccounts and Qt Xml, it turns off KDE Online Accounts (#455). Plasma
  Activities is behind `OPTION_USE_PLASMA_ACTIVITIES`.
- **kdialog:** the application-menu entry starts `opus-mc --desktop-launch`,
  which requires `kdialog` for consent and error dialogs. A terminal start does
  not. The launcher also requires `dbus-run-session`, `dbus-send`, `flock`,
  `akonadictl`, `sha256sum`, and `python3`.
- **KontactInterface:** no built `CMakeLists.txt` links it, and nothing built
  uses `KontactInterface::PimUniqueApplication`. The Kontact plugin sources in
  `src/kontactplugin/` still link `KPim6::KontactInterface`, but no
  `add_subdirectory` reaches them. `src/kmail_part.cpp` is not built either.
- **Optional applications:** these are started only by a user action.
  - **Tools > Address Book** and the composer's address book button start
    `kaddressbook` through `KIO::CommandLauncherJob`
    (`src/kmlaunchexternalcomponent.cpp`, `src/editor/kmcomposerwin.cpp`). The
    menu item is disabled when the executable is missing.
  - **Certificate Manager** starts `kleopatra`, and is disabled when it is
    missing.
  - **Import Messages…**, **Import from another Email Client…**, and the
    first-start offer start `akonadiimportwizard`. **Import/Export KMail
    Data…** starts `pimdataexporter`. A missing program shows an error.
  - `kdepim-addons` plugins load at runtime when installed; see the
    [KDE integration notes](../integrations/kde.md#inherited-baseline).

#### Transitive package requirements

The dependency closure was computed from the Arch package search, following
`depends` recursively. Optional dependencies were checked one level deep.

- **Installer list** (`ARCH_PACKAGES` in `install.sh`, 72 packages): no
  application package from KMail, Kontact, KOrganizer, KAddressBook, Akregator,
  KNotes, Merkuro, Zanshin, the account wizard, the import wizard, PIM Data
  Exporter, `kdepim-addons`, or `kontactinterface`. The closure pulls two PIM
  packages that are not on the list: `mailimporter`, a library, through
  `mailcommon`; and `kaccounts-integration`, a desktop service, through
  `purpose` and `pimcommon`.
- **CI list** (`.github/workflows/ci.yml`): the same result. It adds
  `kdepim-runtime` and `akonadi-calendar`, and neither pulls an application.
  The full build, `ctest`, and the installer tests therefore run on a system
  without those applications.
- **`kdepim-runtime`** depends on `akonadi-calendar`. That package installs
  the `kalendarac` reminder service with an autostart entry and a D-Bus service
  file. It is a shared backend, not an application UI.
- **Arch's `kmail` package** depends on `kdepim-runtime`,
  `kmail-account-wizard`, `akonadi-import-wizard`, and `kontactinterface`. Its
  `usr/bin` holds `kmail`, `ktnef`, `kmail-refresh-settings`, and the seven
  inherited mail agents. The Opus MC payload builds its own copies of these
  under `<prefix>/lib/opus-mc`.
- **`kdepim-addons`** depends on `akonadi-import-wizard`, an application. It
  is optional for Opus MC.

#### Activation and agent callbacks

- `src/main.cpp` starts a plain `QApplication`. `OpusMC::ApplicationActivation`
  (`src/applicationactivation.cpp`) owns the service
  `io.github.mikepadiernos.opus_mc.p` plus 16 hex characters of the SHA-256 of
  the Akonadi instance name, with the object `/OpusMC` and the interface
  `io.github.mikepadiernos.opus_mc.Application`. A second start forwards its
  arguments, working folder, and activation token to that service and exits.
  It refuses to start without an instance name beginning with `opus-mc-`.
- `KMKernel::setupDBus()` still exports the inherited `/KMail` object with the
  `org.kde.kmail.kmail` interface, on Opus MC's own connection. Nothing
  registers `org.kde.kmail` or `org.kde.kmail2`.
- The snooze and follow-up agents call `showMail` on
  `OpusMC::dbusServiceName(AKONADI_INSTANCE)`, never on KMail's service
  (`agents/snoozeagent/job/showmessagejob.cpp`,
  `agents/followupreminderagent/jobs/followupremindershowmessagejob.cpp`).
  They report an unavailable or rejected call instead of starting KMail.
- The inherited agents register their D-Bus names through
  `Akonadi::ServerManager::agentServiceName()`, which adds the instance name.

#### Shared identifiers

These inherited names remain. The scope column says where each one is visible.

| Identifier | Source | Visible in |
| --- | --- | --- |
| Component name `kmail2` | `src/aboutdata.cpp` | Profile paths |
| `kmail2rc` and other files | `src/kmkernel.cpp` | Profile |
| `/KMail`, `org.kde.kmail.kmail` | `src/kmkernel.h` | Opus service |
| `org.kde.kmail.mailcomposer` | `kmcomposerwin.h` | Opus service |
| `kmail2.notifyrc` file name | `src/data/` | Payload |
| Translation domain `kmail` | `src/main.cpp` | Payload catalog |
| AppStream ID `org.kde.kmail2` | `src/kmmainwidget.cpp` | Read only |
| Inherited agent type IDs | `agents/` | Named instance |
| `kmail-refresh-settings` | Top-level folder | Session bus |
| Snap recipe `name: kmail` | `snap/snapcraft.yaml` | Not built |

- **Configuration files:** `kmail2rc`, `kmailsearchindexingrc`, and
  `kpimbalooblacklist` keep KMail's names. The launcher points
  `XDG_CONFIG_HOME` at the profile, so these are separate files.
- **Notifications:** the file keeps the name `kmail2.notifyrc`, because
  KNotification finds an application's events by its component name,
  `kmail2`. It is installed in the payload's `share/knotifications6`, which
  the launcher puts first in `XDG_DATA_DIRS`, so the app reads its own copy
  even when KMail's is installed. Its `[Global]` group names Opus MC (#612):
  `DesktopEntry=io.github.mikepadiernos.opus-mc`, the same name as the
  `KAboutData` desktop file name, the Opus MC icon, and the name Plasma Opus
  Mail Client, which **Settings > Configure Notifications…** shows. Plasma
  names and groups a notification by its desktop entry, so it should show
  Opus MC's name and icon; this is not checked in a live session.
  `aboutdatatest` checks the group against the application data. The
  installed desktop entry lists the senders in
  `X-PlasmaWorkspaces-Notifications` (#592, PR #593).
- **AppStream:** `KMMainWidget` reads release notes through
  `KAboutData::fromAppStreamId("org.kde.kmail2")`. Opus MC installs no
  metadata of its own, so with KMail installed this would find KMail's
  metadata. Not verified.
- **Agent type IDs:** `akonadi_archivemail_agent`,
  `akonadi_followupreminder_agent`, `akonadi_mailfilter_agent`,
  `akonadi_mailmerge_agent`, `akonadi_sendlater_agent`,
  `akonadi_snooze_agent`, and `akonadi_unifiedmailbox_agent` match KMail's.
  Opus MC builds its own copies, and `packaging/runtime-data.py` points their
  descriptors at the payload executables.
- **`kmail-refresh-settings`:** built and installed in the payload with
  `KDBusService::Unique` under KMail's component name. No Opus MC code starts
  it. `ktnef` is also built into the payload.
- **Not installed:** `src/data/org.kde.kmail2.desktop`,
  `org.kde.kmail2.metainfo.xml`, `org.kde.kmail.service.in`, and
  `kmail_view.desktop` remain in the source but no `install()` rule uses them.
  The inherited Snap recipe still declares the KMail identity; the installer
  does not use it.

#### Opus MC identifiers

- Executable `opus-mc`; the CMake target is still `kmail`.
- Desktop ID `io.github.mikepadiernos.opus-mc.desktop`, set as the
  `KAboutData` desktop file name. The product name for crash reports is
  `opus-mc` (#243, PR #244).
- Akonadi instance `opus-mc-` plus 16 hex characters of the SHA-256 of the
  profile root.
- Activation service as above. The credential namespace
  `OPUS_MC_PROFILE_NAMESPACE` equals the activation service name.
- Opus-only agents use `akonadi_opusmc_` names: the feed, Nextcloud News,
  Nextcloud Notes, Nextcloud Deck, and Markdown notes resources and the
  conflict guard agent.

### Specification (audit)

- **Required set:** a clean install needs only libraries, the Akonadi server,
  and independently packaged backends. No application package may be a hard
  dependency, directly or transitively.
- **Package list:** add `kdepim-runtime` to the installer's package list,
  because mail accounts need its resources. Add `akonadi-calendar` when
  Calendar or Tasks is built. Both are backends.
- **Optional applications:** each one is started only by an explicit command,
  is disabled or explained when missing, and is never a substitute for an Opus
  MC feature. Tools > Address Book opens the Contacts workspace when Contacts
  is active; KAddressBook stays a labelled handoff.
- **Activation:** Opus MC never registers, calls, or activates another
  application's D-Bus service as its host. Agent callbacks reach only the
  profile's activation service.
- **Kontact:** keep `src/kontactplugin/` out of every build. Delete it, or
  move it to an archive folder, once no plan refers to it.
- **Inherited identifiers:** an inherited name may stay only when it is scoped
  by the profile or the instance, or private to the Opus service. Names visible
  across the desktop change first:
  1. `kmail2.notifyrc` names Opus MC's desktop entry and icon (#612). Keep
     the sender list in step.
  2. Ship Opus MC AppStream metadata and read release notes from it.
  3. Remove `kmail-refresh-settings` from the payload, or give it an Opus
     component name.
  4. Remove the inherited Snap recipe or rewrite it for Opus MC.
- **Profile-scoped names** (`kmail2rc`, the `kmail2` component name, the
  translation domain, the `/KMail` interface) change only in the configuration
  identity migration, with a one-way rename of the profile's files and a
  rollback copy.
- **Repeat the audit** whenever a dependency, agent, or launched program is
  added.

### Acceptance (audit)

Offscreen and synthetic checks that exist:

- `applicationactivationtest`: `separatesProfilesAndKMail` holds
  `org.kde.kmail` and `org.kde.kmail2` on a test bus and checks that two
  profiles start and forward separately without taking them;
  `preservesQueuedInvocations`, `reportsForwardingFailure`, and
  `rejectsUnscopedStartup`.
- `agentactivationtest`: `routesToProfile` for snooze and follow-up, with the
  service present, rejecting, and absent.
- `aboutdatatest`: crash-report identity.
- `tests/install-test.sh`: native KMail files in the prefix and the user's
  `kmail2rc` stay unchanged through install, upgrade, and uninstall. An
  upgrade removes a previously installed `org.kde.kmail.service`.
- CI builds and runs `ctest` and the installer tests in an Arch container
  whose package closure has no PIM application.

New automated checks:

- A source check that fails if a built `CMakeLists.txt` links
  `KontactInterface` or adds `src/kontactplugin`.
- A CI step that runs `pactree` on the installer's package list in the Arch
  container and fails if an application package appears.

Live checks are listed under [Live checks for #207](#live-checks-for-207).

## Own the profile and agents, with explicit import

### What exists now (ownership)

#### Profile

- `packaging/opus-mc` uses `OPUS_MC_PROFILE_ROOT`, or `opus-mc` under
  `XDG_DATA_HOME` (by default `~/.local/share/opus-mc`). The path must be
  absolute.
- The launcher sets `XDG_CONFIG_HOME`, `XDG_DATA_HOME`, `XDG_CACHE_HOME`, and
  `XDG_STATE_HOME` to `config/`, `data/`, `cache/`, and `state/` in the
  profile, with `umask 077` (#265). `HOME` is unchanged.
- `state/` holds `launcher.lock`, `session-bus`, `session-mode`, and
  `desktop-session-v1`, which records the activation service after a desktop
  backend start. The temporary `desktop-appearance.*` and `desktop-data.*`
  folders are removed on exit.
- The desktop's `kdeglobals`, style settings, icons, color schemes, themes,
  and Plasma theme are linked into `XDG_CONFIG_DIRS` and `XDG_DATA_DIRS`, so
  the app reads them. Its own writes go to the profile.
- One launcher runs per profile (`flock`). A second start in another session
  mode is refused with a message.

#### Backend and agents

- In desktop mode, `packaging/opus-mc-session` refuses to start if the named
  instance is already running outside the launcher. It starts it with
  `akonadictl --instance`, and stops only an instance it started. In private
  mode the whole session runs under `dbus-run-session`.
- `packaging/runtime/agents.json` lists 29 agent types: 13 Opus-built
  (`private`), 14 shared backends, and 2 disabled (the migration agent and the
  new-mail notifier). `packaging/runtime-data.py` exposes only listed
  descriptors and points Opus-built ones at absolute payload paths. It refuses
  agent descriptors in the profile.
- `OpusMC::verifyRuntimeIsolation()` (`src/runtimeisolation.cpp`) refuses an
  unscoped `akonadi/agentsrc` in the configuration folders and any configured
  agent type not on the list. A disabled type is logged and its configuration
  kept. It also checks that the loaded QtKeychain, LibKGAPI, and KMailTransport
  libraries report the profile's namespace.
- The installer runs the same check against the staged payload before it
  copies anything.

#### Adoption means an older Opus MC profile

The launcher's adoption moves an existing Opus MC profile from the private
session to the desktop session. It does not read KMail's profile.

- It applies when the Opus profile has `config/kmail2rc` or `config/akonadi/`
  and `state/desktop-session-v1` is missing or names another service.
- From a terminal, `opus-mc --adopt-desktop-session` is required. From the
  application menu, a `kdialog` question asks first; **No** exits without
  changes (PR #55).
- Accounts reauthenticate in the new namespace. Old wallet entries are not
  read, copied, or deleted. `OPUS_MC_SESSION_MODE=private opus-mc` keeps the
  old arrangement.

#### Other applications' data

- No code reads KMail's configuration or the default Akonadi instance. The
  launcher moves `XDG_CONFIG_HOME` before the app starts, and the installer
  tests check that a `kmail2rc` in the real configuration folder keeps its
  contents.
- On first start, `KMMainWidget` calls `MailCommon::Util::foundMailer()`, which
  looks for Evolution, Balsa, Claws Mail, Opera, Sylpheed, Thunderbird,
  Icedove, and other mailers known to MailImporter. KMail is not among them.
  If one is found, it offers to start `akonadiimportwizard`; otherwise it
  starts the account wizard.
- External import and export tools inherit Opus MC's environment, including
  `AKONADI_INSTANCE` and the profile's folders. Whether each one writes only to
  the Opus MC instance is not verified.
- Feature imports read files and add items without replacing existing ones:
  `.ics` into a calendar (`src/calendar/icstransfer.h`), vCards into an
  address book, and OPML into News.
- `LocalSources` adopts an existing iCalendar or contacts resource in the same
  Opus MC instance instead of making a second one (PR #443).
- `--default-mail` changes the user's `mailto` handler and KDE email
  preferences only on request. It saves the previous values in
  `opus-mc/default-mail.json` under `XDG_STATE_HOME`, and uninstall restores
  them (`packaging/default-mail.py`, 12 tests).

#### Missing

- There is no import from a KMail profile, and no import with a preview or a
  rollback.

### Specification (ownership)

#### What Opus MC owns

- The profile root and its four folders.
- The named Akonadi instance for that profile, and every resource and agent in
  it.
- The profile's activation service and credential namespace, and wallet
  entries created under that namespace.
- Files recorded in the installer's manifest.
- With `--default-mail` only: its own `mailto` registration and the saved
  previous values.

Everything else belongs to someone else: KMail's files such as `kmail2rc` and
`emailidentities` in the real configuration folder, the default Akonadi
instance, other named instances, other applications' wallet entries, the
legacy private-session wallet entries, and desktop settings.

#### Rules

- Never write, move, rename, or delete another application's profile,
  accounts, identities, filters, transports, credentials, or data. Reading is
  allowed only during an import the user started.
- Never read or copy another application's credentials. Imported accounts
  reauthenticate.
- Never start, stop, or reconfigure the default Akonadi instance or another
  application's agents. Every `akonadictl` call names the profile's instance.
- Never fall back to KMail's profile when the Opus MC profile is missing or
  broken. Report the problem and offer setup.
- Every agent type in the instance is on the approved list. An Opus-built agent
  is `private`. Adding a type requires a test in `test_runtime_data.py` or
  `runtimeisolationtest`. Disabled types keep their configuration.
- A desktop default changes only with explicit consent, saves what it
  replaces, and restores it on removal.

#### Explicit import

Entry points: the first-start offer, with **Do Not Import** as the default, and
an **Import…** command in the Accounts window. Both use the same flow.

1. **Source:** a KMail profile, a PIM Data Exporter archive, or another mail
   client through MailImporter.
2. **Scan:** read the source without writing to it. Do not start the default
   Akonadi instance to scan it.
3. **Preview:** list what will be created: accounts with server and user name,
   identities, transports, filters, local folders with message counts, and
   settings. List what will not be imported: passwords, tokens, and wallet
   entries.
4. **Conflicts:** a name that already exists is renamed, never overwritten.
5. **Snapshot:** copy the profile's configuration to `state/` before
   applying.
6. **Apply:** create everything in the Opus MC instance only.
7. **Journal:** record the created resource IDs, identity IDs, transport IDs,
   and files in `state/`.
8. **Sign in:** imported accounts ask for credentials.

Rollback removes everything in the journal and restores the snapshot. It never
touches the source. The source is checked unchanged after the import.

An external tool may be offered for import only after a check shows it writes
to the Opus MC instance. Its label says that it imports into Opus MC.

#### Open decisions

- How long rollback stays available, and whether it expires on first sync.
- Whether a KMail import reads local mail from the default instance while KMail
  runs, or asks the user to close KMail first.
- Whether the first-start offer includes KMail.

### Acceptance (ownership)

Offscreen and synthetic checks that exist:

- `tests/install-test.sh`: adoption needs consent, the real `kmail2rc` keeps a
  private test token, profile files are owner-only, and a legacy layout is
  refused.
- `test_runtime_data.py`: approved agents only, absolute private executables,
  profile-local metadata refused, a descriptor cannot point at another
  executable, and a native copy of an Opus-built agent is not enabled.
- `runtimeisolationtest` (not in CI): unscoped and unsupported agent
  configuration, and loaded-library contracts.
- `test_default_mail.py`: 12 tests for opt-in, restore, and rollback.
- `akonadi-sqlite-localsourcestest`: a local source is made once and adopted.

New tests:

- An import planner test with a synthetic KMail profile: the preview lists
  each item, conflicts rename, no secret is copied, the source checksum is
  unchanged, and rollback restores the snapshot.
- An isolated Akonadi test that an import creates resources only in the test
  instance.

## Gate app-owned feature lifecycles

### What exists now (lifecycle)

`KMail::FeatureRegistry` (`src/features/featureregistry.h`) makes a feature
active only when it is built, enabled, and its backend is available. Mail is
always active. **Settings > Misc > Features** saves choices in the `[Features]`
group of `kmail2rc`. See
[feature registry](../development/feature-services.md#feature-registry-implemented)
(#59, PRs #166, #167, #232).

| Feature | Build switch | Backend report | First open makes |
| --- | --- | --- | --- |
| Calendar | `OPUS_MC_WITH_CALENDAR` | None | Local Calendar |
| Tasks | `OPUS_MC_WITH_TASKS` | None | Local Calendar |
| Contacts | `OPUS_MC_WITH_CONTACTS_WORKSPACE` | None | Local Address Book |
| Notes | `OPUS_MC_WITH_NOTES` | Notes type | Local Notes |
| News | `OPUS_MC_WITH_NEWS` | Feed type | Local Feeds |

- **Enable:** every feature defaults on once built and available. A choice
  equal to the default is not stored.
- **Start:** `KMMainWin` registers a workspace factory per feature. A factory
  runs only when the feature's button is first used, so a disabled feature
  makes no widgets, models, or jobs at startup.
- **Local sources:** each workspace makes its source when it is created.
  - Calendar and Tasks call `LocalSources::ensure(Calendar)`, which creates an
    `akonadi_ical_resource` holding both events and tasks.
  - Contacts calls `ensure(AddressBook)`, which creates an
    `akonadi_contacts_resource`.
  - Notes creates `akonadi_opusmc_markdown_notes_resource` and News creates
    `akonadi_opusmc_feed_resource`.
  - Local sources cannot be removed in the Accounts window (PR #443).
- **Backend report:** only Notes and News call `setBackendAvailable()`,
  following Akonadi type changes. Calendar, Tasks, and Contacts are always
  reported available. When their resource type is missing,
  `LocalSources::ensure()` emits `failed()` with a message from
  `LocalSources::describeFailure()` that names the source and the missing
  backend, such as `akonadi_ical_resource`. Calendar, Tasks, and Contacts
  show it in the workspace's message bar (#612). Other errors while making
  the source are shown the same way. Nothing is installed or started.
- **Other backends:** calendar subscriptions create one
  `akonadi_ical_resource` each. Accounts use `akonadi_davgroupware_resource`
  and `akonadi_google_resource` from kdepim-runtime, and the Opus-built
  Nextcloud News, Notes, and Deck resources. The conflict guard agent keeps
  both versions of a conflicting DAV change (PR #286).
- **Stop:** turning a feature off hides its workspace and returns to Mail. The
  workspace stays in memory, and its resources keep running and syncing.
  Nothing stops on disable.
- **Handlers:** the desktop entry advertises only `mailto`. Calendar and
  contact defaults are deferred (#48).
- **Accounts window:** opening it starts nothing (#57).
- **Reminders:** events store their alarms. Delivery with the app closed
  depends on KDE's reminder service; whether it watches the profile's instance
  is an open decision in
  [Calendar and Tasks](calendar-tasks.md#verify-kde-pim-calendar-handoffs-and-capabilities).

### Specification (lifecycle)

Each optional feature (Calendar, Tasks, Contacts, Notes, News) meets this
contract.

- **Build:** one CMake switch. A missing library turns it off with a reason in
  the configure summary.
- **Backends:** the feature names the Akonadi resource types it needs. Calendar
  and Tasks need `akonadi_ical_resource`; Contacts needs
  `akonadi_contacts_resource`. Each feature reports availability through
  `setBackendAvailable()` and follows type changes.
- **Start:** nothing runs at application start for a feature that is off,
  unavailable, or not built. On first open, the feature creates its workspace
  and its local source in the Opus MC instance. It starts no network job and
  requests no account scope until the user acts.
- **Run:** all reads and writes go through the profile's instance. The feature
  does not open another application's window or call its D-Bus service in
  place of its own workflow. Handoffs are optional and labelled.
- **Turn off:** hide the workspace and keep it, with unsaved edits. Keep
  resources, bindings, and queued changes. Pausing sync is an account action
  in the Accounts window, not part of turning a feature off.
- **Shared resources:** a resource serving more than one feature keeps running
  while any feature uses it. The Accounts window shows which features use it.
- **Desktop integration:** a feature registers handlers and reminders only
  while active and only after the user opts in. Notifications use Opus MC's
  identity.
- **Missing backend:** explain what is missing. Never install a package or
  start another application to fill the gap.
- **Turn on again:** the hidden workspace returns unchanged. A feature that
  was never opened starts as on first open.

### Acceptance (lifecycle)

Offscreen checks that exist:

- `featureregistrytest`: baseline Mail, defaults, compiled-out features,
  stored choices, separate backend state, reload, and turning off the shown
  feature keeps its workspace.
- `featureworkspacestacktest`, `featuresettingswidgettest`, and
  `featureselectortest`.
- `akonadi-sqlite-localsourcestest`.
- `localsourcesfailuretest`: the message for a missing backend and for other
  errors, for each kind of local source.

New tests:

- Calendar, Tasks, and Contacts report a missing resource type as unavailable.
- An isolated Akonadi test: with every optional feature off, starting the main
  window creates no resource instance. Turning a feature off removes none.

Live checks: Calendar reminders with the app closed, and features with KMail,
Kontact, and KOrganizer absent, installed, and running.

## Package, session, and clean-install status

This section covers delivery slices 2, 5, and 6 of #47: native package and
lifecycle ownership, the Plasma-session foundation, and clean installation.

### What exists now (package and lifecycle)

- **PR #50** (merged to `develop` on 2026-12-18, promoted by #53, published on
  `main` by #54): native activation, the `opus-mc` executable and desktop
  identity, removal of default Kontact coupling, same-profile agent
  callbacks, the private runtime patches, the agent policy, desktop-session
  mode with adoption, and the headless global menu check. It also carried the
  side-by-side installer (#45) and opt-in default mail (#48).
- **PR #55:** existing profiles with retained migration or notifier records
  start again; the application menu shows consent and startup errors through
  `kdialog`.
- **PRs #145 and #147:** CI runs the full `ctest` suite and the installer and
  runtime script tests as an unprivileged user in an Arch container.
- **PR #244:** crash reports and telemetry identify Opus MC (#243).
- **PR #501:** the payload bundles a patched account wizard (#499).
- **PR #593:** the desktop entry names the notification senders (#592).
- **Installer** (`install.sh`): stages into `<prefix>/lib/opus-mc` and
  publishes only `bin/opus-mc`, the desktop entry, and five icons. It refuses
  to overwrite untracked files, validates every manifest path, runs the
  staged runtime check before copying, removes obsolete recorded files on
  upgrade, and on uninstall removes only recorded files. A legacy layout is
  refused.

### What exists now (Plasma session)

- Desktop mode is the default. `OPUS_MC_SESSION_MODE=private` is the
  rollback.
- **Wallet:** credentials go through the patched QtKeychain and LibKGAPI into
  names scoped by the profile. `runtimeisolationtest` checks reads, writes,
  and deletes against a synthetic wallet, and fails with unpatched libraries.
  CI does not run it.
- **Transport changes:** the patched KMailTransport uses an Opus MC interface
  and a per-profile service and path, so KMail does not receive Opus MC's
  transport signals.
- **Global menu:** `tests/global-menu-smoke.sh` checks registration, layout
  export, and an action under a disposable headless KWin and Xwayland. It is
  run by hand.
- **Notifications:** the payload installs `kmail2.notifyrc`, which names
  Opus MC's desktop entry and icon (#612), and the agents' files. No
  notification has been checked in a live session.
- **Optional adapters:** KDE Online Accounts linking after opt-in (#455,
  PR #589). Activities and companion handoffs stay under #39.
- **Excluded in desktop mode:** EWS and InTune, Graph, custom agents, the
  migration agent, and the new-mail notifier.

### What exists now (clean install)

- The CI container's package closure has no PIM application, so the build,
  `ctest`, and the installer tests already pass without KMail, Kontact, or
  KOrganizer installed. CI does not run `install.sh` on a real build or start
  a real Akonadi with account resources.
- `tests/install-test.sh` uses a synthetic payload with native KMail sentinel
  files. It covers install, reinstall, upgrade, uninstall, custom prefixes,
  owner-only profile files, a GIO launch of the desktop entry, and a second
  `mailto` launch forwarded over a private bus.
- `tests/native-activation-smoke.sh` starts the compiled client on a
  disposable bus with KMail service sentinels and a failing backend stub. It
  is run by hand.
- No clean-system or coexistence run with real accounts is recorded.

### Specification (remaining slices)

- **Package:** a distribution package depends only on libraries and backends,
  lists `kdepim-runtime`, and puts optional applications in optional
  dependencies. It installs no file under KMail's names.
- **Session:** keep the private session as a rollback until the live checks
  below pass in both startup orders. Wallet prompts, notifications, and the
  global menu show Opus MC's name and icon.
- **Test matrix:** run each check in four states: KMail, Kontact, and
  KOrganizer absent; installed and closed; running and started first; and
  started after Opus MC. Each state covers storage, agents, install, upgrade,
  and uninstall, desktop services, and suite contracts.
- **Synthetic tests** do not count as live acceptance. Record versions and the
  commit with every live result.

### Acceptance (remaining slices)

The offscreen and synthetic checks are the ones listed in the sections above
and in [testing](../testing/README.md). The live checks follow.

### Live checks for #207

Follow the testing rules in #207: a throwaway `OPUS_MC_PROFILE_ROOT` for every
check, no real accounts for destructive checks, and the Plasma, KMail, and
opus-mc versions with the results. Throwaway accounts on the
[local services](../testing/local-services.md) are suitable for sync checks.

Clean system, with KMail, Kontact, and KOrganizer not installed:

- [ ] `pacman -Q kmail kontact korganizer kaddressbook` reports none of them.
  After `./install.sh --install-deps` and an install, it still reports none.
  Record whether `kdepim-runtime` had to be installed by hand.
- [ ] First start opens the account wizard from the payload: its process path
  is under `lib/opus-mc/bin`. An IMAP account syncs.
- [ ] `busctl --user list` shows Akonadi names with the profile's instance
  suffix, and no `org.kde.kmail` or `org.kde.kmail2`. Record any Akonadi name
  without the suffix and the process that owns it; Opus MC must not start
  it.
- [ ] A second `opus-mc` start raises the running window. A `mailto:` link
  from another app opens an Opus MC composer.
- [ ] Snooze and follow-up reminders open the message in Opus MC.
- [ ] Wallet entries for the account exist only under names that contain the
  profile's service name, `io.github.mikepadiernos.opus_mc.p…`.
- [ ] Record the app name and icon Plasma shows for an Opus MC notification,
  and where its settings appear in System Settings > Notifications.
- [ ] On Wayland, the Global Menu widget shows Opus MC's menus, and the window
  follows the active color scheme.
- [ ] A Google account stays signed in after its token expires, about one
  hour after sign-in.
- [ ] Turning Calendar off returns to Mail, and turning it on shows the same
  view. An event added on the server while Calendar is off appears.
- [ ] Record whether a reminder appears, and from which app, for an event in
  Local Calendar with Opus MC closed.
- [ ] Uninstall removes only installed files; the profile remains.

Coexistence, with KMail installed:

- [ ] With KMail installed and closed, record checksums of `~/.config/kmail2rc`
  and `~/.config/emailidentities`, use Opus MC, and check that both are
  unchanged and KMail starts with its accounts.
- [ ] Start KMail first, then Opus MC; then the reverse. Each repeat start
  reaches its own window, and `org.kde.kmail2` belongs only to KMail.
- [ ] With the same test account in both, changing the password or transport
  in one does not change the other.
- [ ] Snooze a message in Opus MC; it wakes in Opus MC, not KMail.
- [ ] With KAddressBook already running, record which contacts **Tools >
  Address Book** shows.
- [ ] Start **Import Messages…** and **Import/Export KMail Data…** from Opus
  MC. Record which Akonadi instance receives data. KMail's data is unchanged.
- [ ] With `kdepim-addons` installed, record where an invitation's accept
  button writes.
- [ ] With `--default-mail`, Plasma's Default Applications shows Opus MC;
  uninstall restores KMail.
- [ ] Reinstall over an existing install; the profile and accounts are intact.
