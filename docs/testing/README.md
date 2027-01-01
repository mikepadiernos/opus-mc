# Testing plan and results

This document records the project's testing scope and verified results. Opus MC
does not use GitLab or KDE CI. The
GitHub Actions workflow (`.github/workflows/ci.yml`) runs a `lint` job with
every pre-commit hook and a `build` job that configures and builds on Arch Linux,
runs the `ctest` suite and the installer, default-mail, and runtime-data script
tests. The other checks below run locally.

> [!NOTE]
>
> Tests reduce risk; they do not prove the absence of defects. Record skipped,
> failed, and untested checks explicitly.

## Coverage

The repository inherits KDE KMail unit, integration, and application tests.
Fork-specific documentation changes can be checked with repository Markdown and
link checks. The checkout installer has isolated tests using mock builds plus a
real CMake fixture and temporary install paths. They verify private payloads,
native KMail sentinels, upgrade/uninstall, legacy-layout refusal, symlinks,
quoted desktop arguments, isolated XDG profiles, a real private D-Bus session,
profile locking, and application exit status. Cleanup checks distinguish an
absent backend from a failed shutdown and stop only the profile's named
instance. A synthetic application and Akonadi-control stub stand in for a live
mail client and server; no system packages are modified. These tests need CMake,
Ninja, Bash, ShellCheck for lint, `dbus-run-session`, `dbus-send`,
`dbus-test-tool`, `flock`, `gio`, Python 3, `xdg-mime`,
`update-desktop-database`, and `desktop-file-validate`. The default-selection
tests additionally exercise `kreadconfig6` and `kwriteconfig6`. All
default-changing tests isolate HOME and XDG config, data, cache, state, runtime,
and search directories. They cover opt-in-only selection, custom-prefix
discovery, absent and previous handlers, repeated installation, restoration,
later user changes, registration ownership, and failure rollback. A synthetic
application owning the native profile-specific Opus service verifies forwarding
into the existing private session without host-session activation. Upgrade
checks remove a recorded obsolete KMail activation service and payload binary
while preserving untracked payload files and the real KMail sentinel.
`applicationactivationtest` covers native service ownership, two independent
profiles, KMail sentinels, queued startup requests, literal arguments, working
directories, activation tokens, and explicit forwarding failure.
`aboutdatatest` checks the application data that KCrash hands to the crash
reporter: the project tracker as bug address, `opus-mc` as product name, the
native desktop file name, and the retained `kmail2` component name.
`agentactivationtest` runs the real snooze/follow-up callback code in worker
processes and checks profile routing, unavailable/rejected requests, and no
native KMail calls. `messageformattabbartest` covers default-first ordering,
pointer and keyboard selection, silent programmatic updates, calendar tabs,
dark-accent rendering, and right-to-left layout. An opt-in local protocol
fixture stack is documented in [Local integration services](local-services.md);
it does not yet provide automated application-level coverage.

`folderaccordiontest` exercises a real Qt tree with synthetic Akonadi collection
metadata: pinned ordering without localized-name matching, reversible mode and
native delegate/column restoration, stable selection, pointer and keyboard
disclosure, leaf-mailbox access, account-only drag/keyboard ordering, Local
visibility, live and filtered aggregate counts, exclusive expansion, available
height on resize, fixed headers during native folder overflow, active-section
migration and filtering, deferred startup selection, Akonadi folder-tree
current-folder and item-fetch notifications, classic
startup/restoration, large fonts, right-to-left rendering, accessible
expanded state, and accent-coloured folder icons in rows and headers. It does
not connect to a mail server or read a real profile. Live account refresh, a
screen-reader session, and a manual Plasma light/dark/high-contrast review
remain unverified.

`maintoolbaractionstest` covers the default main toolbar actions, order, and
states. `sidebarpresentationtest` builds `kmmainwin.rc` in an offscreen window
and covers symbolic Breeze icons for every default sidebar action, accessible
names and tooltips with labels off, icon size and labels surviving an XMLGUI
rebuild and a restart, independence from placement, Restore Default removing
the saved overrides, a kept context-menu text style, and the Settings controls.
Right-to-left rendering, long translated labels, and a real Plasma session
remain unverified.

`settingspagelisttest` builds a List-face `KPageWidget` with KMail page icons
and covers the symbolic icon of every `kmail_config_*.json` page, the 16 px
default with labels beside the icons, accessible names and tooltips without
labels, room for the
search field, labels widening the list for a long name, kept page, search
filter, and unsaved edits across presentation changes, restart persistence,
Restore Default removing the saved overrides, a right-click that opens the menu
without switching pages, the context menu, the reversible Classic page list,
and the Layout tab controls. A real Settings window, right-to-left rendering,
and translated labels remain unverified.

`featureworkspacestacktest` covers the main window's feature workspaces: Mail
first, other workspaces created once on first use, a feature without a
workspace leaving the current one shown, and mail shortcuts blocked while
another workspace hides Mail, with menu use, window-level commands, and toolbar
feature buttons still working. The Contacts workspace itself needs Akonadi and
is not covered by an automated test.

`featureregistrytest` covers the feature registry: Mail always active, shipped
and unshipped defaults, compiled-out features that a saved choice cannot turn
on, persistence with defaults stored as no override, enabling one feature
leaving the others off, missing backends reported separately, and reloading
choices made elsewhere. It also checks the binding to the toolbar and workspace
stack: unavailable buttons explain why, no workspace is created at startup, and
turning off the feature on screen returns to Mail while keeping its workspace
and unsaved state.

`featuresettingswidgettest` covers **Settings → Misc → Features**: only built
features other than Mail are offered, each with a description; an explanation
shows when the build has none; choices load from and save to the registry; and
**Restore Default** returns to the shipped defaults.

`feedparsertest` covers the News feed parsing core with synthetic RSS 2.0, RSS
1.0, Atom, and HTML fixtures: feed and article fields, UTC dates, article
identity by GUID or Atom id, then link, then text hash, relative links
(including KF6 Syndication's mangled relative RSS 2.0 links), non-feed input,
and feed discovery from `<link rel="alternate">` tags. It needs KF6 Syndication
and makes no network requests; the build skips it when Syndication is missing.

The feed resource's other tests use an in-process HTTP server on `127.0.0.1`
instead of the network. `feedstoretest` covers the feed and folder list file,
`feedfetchertest` conditional requests, 304 responses, redirects, and failures,
and `articlesynctest` the article payload, the merge that keeps read and starred
flags, and the purge of old read articles. `akonadi-sqlite-feedresourcetest`
runs the resource in an isolated Akonadi environment: subscribing, updates that
edit and add articles, unchanged feeds, failing feeds and non-feed pages, feeds
subscribed by address taking the feed's title (made unique), purging read
articles beyond the limit, folders (which, like the root, list the article type
so filtered views show them), and changes the resource undoes. It fails if
Akonadi reports the article MIME type as unknown.

`newsarticlebrowsertest` covers the News reader: escaped title, feed, and
author; the summary standing in for missing content; removal of scripts, styles,
frames, objects, forms, and event handlers; refusing every resource (remote
images, local files); resolving links against the article and refusing
`javascript:` and `file:` links; and links not navigating the view.
`newsarticlefiltermodeltest` covers the article list over synthetic Akonadi
items: All Unread, Starred, and chosen feeds, newest first; the display, font,
and article roles; an article read while shown staying until the source changes;
and edited payloads decoded again. `newssubscribedialogtest` covers the
Subscribe dialog with a fake download: classifying feeds, pages with feeds,
pages without, and failures; assuming https for a bare address and refusing
other schemes without downloading; a page with one feed opening it and several
offering a choice; name and folder; and ignoring a late answer.
`newssourcestest` covers how News reads sources from the feed tree, with Local
Feeds and a second, Nextcloud-like source: finding sources, folders, and feeds;
actions from collection rights; subscribe locations named by source only when
there are several; read-only places left out; where a feed can move within its
source, and where it can move or copy to another source, leaving out sources
that already have it; and source states (offline, needs attention) with their
explanations. `readablecontenttest` covers finding an article's main text in a
web page for full text, and `newsnavigationtest` and `newspinstest` the
keyboard stepping and pinned feeds.
`opmltest` covers OPML: feeds and one level of folders, deeper outlines folded
into their top-level folder, missing titles, case-insensitive attributes,
duplicates and non-web addresses, documents that are not OPML, writing with
escaping, a round trip, and unique names. They need no Akonadi server and are
built when `OPUS_MC_WITH_NEWS` is on.

`nextcloudnewsclienttest` covers the Nextcloud News API v1.3 client against an
in-process server: secure addresses only, the subdirectory-aware API address,
credentials only in the Authorization header, error kinds (unreachable, rejected
credentials, missing News app, server failures, invalid answers, and refused
changes with the server's message), redirects not followed, parsing of folders,
feeds, and items, and every folder, feed, and item request with its method and
body. `akonadi-sqlite-nextcloudnewsresourcetest` runs the Nextcloud News
resource in an isolated Akonadi environment against an in-process News server:
the full first download with read and starred state, changes made while the
resource is offline reaching the server only once it is back online, later
updates fetching only changes (including flags cleared by another client), and
folder and feed changes sent to the server. `nextcloudnewslivetest` checks a
real server only when its variables are set; see the [Nextcloud
plan](../integrations/nextcloud.md#delivery-and-verification).

Nextcloud Notes has the same layers: `nextcloudnotesclienttest` covers the
Notes API v1 client against an in-process server (secure addresses only,
credentials in the header, pruned listings, the ETag sent with every change, a
conflict reported instead of overwriting, and error kinds), and
`akonadi-sqlite-nextcloudnotesresourcetest` runs the resource in an isolated
Akonadi environment: the full download into categories, changes sent with their
ETag, a conflict kept as a separate note, new and deleted notes, and empty
categories. `nextcloudnoteslivetest` is the opt-in check against a real server.
Nextcloud Deck has them too: `nextclouddeckclienttest` covers the Deck REST
API client against an in-process server (secure addresses only, credentials in
the header, boards, stacks, and cards, card changes, moves, and labels, and
error kinds), `nextclouddeckmappingtest` the mapping of cards to to-dos and
back, and `akonadi-sqlite-nextclouddeckresourcetest` the resource in an
isolated Akonadi environment: boards and cards downloaded, a change sent after
reading the card, a conflict kept as a separate card, a move between stacks,
new and deleted cards, and changes made offline sent in order once back
online. `nextclouddecklivetest` is a read-only opt-in check against a real
server; it has not been run yet.
`nextcloudsignintest` and `nextcloudaccountdialogtest` cover the single
Nextcloud sign-in (Login Flow v2, the capability check, the services offered,
and a sign-in given by KDE Online Accounts), `onlineaccountstest` the Online
Accounts entries Opus MC offers, and `nextcloudnewsaccountdialogtest` the
News account settings. Reading a real Online Accounts entry is not covered; it
needs the desktop's accounts service.

`googleaccountdialogtest` covers the Google address and the services offered for
it. `akonadi-sqlite-googleaccountsetuptest` adds Gmail in an isolated Akonadi
environment and checks the IMAP resource's settings, the transport, and the
identity, the account's name, and that adding the address again reuses the
transport and identity. `googlesignindialogtest` covers the mail sign-in window
with a stand-in for Google. `akonadi-sqlite-accountnamestest` renames accounts
of KDE's IMAP and Google resources and checks that the names survive a restart
and new settings. Signing in to Google is not covered; it needs a real
account.

### Feature workspaces

Each workspace's models and helpers have offscreen tests that need no Akonadi
server; the workspaces themselves are compiled in CI and checked in a Plasma
session as listed under "Verify" in [TODO](../TODO.md).

- **Calendar:** `agendamodeltest`, `monthmodeltest` (months, weeks, work weeks,
  and custom spans), `dayviewtest` (one day or several side by side, hour by
  hour, and moving, resizing, and adding events in it), `eventtimingtest`,
  `yearviewtest`, `eventeditdialogtest` (including inviting and removing
  people, and asking before saving), `invitationstest` (your answer,
  answering, the count waiting, who is added or removed, and the question
  that names who will be told), `eventreminderstest` (one or
  several reminders), `repeatruletest` (reading, setting, and describing repeat
  rules), `recurrenceedittest` (one occurrence of a series), `meetinglinkstest`,
  `sourcelabelmodeltest`, `calendarsourcestest` (check box choices that survive
  a resync and a restart, and hidden calendars and accounts),
  `icstransfertest` (`.ics` import and export), and
  `calendarsubscriptiontest` (subscription addresses, names, and the window).
- **Tasks:** `taskmodeltest` (groups, ordering, completion, the tag filter, and
  the edit dialog), `taskquickentrytest`, and `tasktablemodeltest` (the table's
  fields, sorting by value, editing cells, and CSV export), and
  `taskboardtest` (the board's columns and moving tasks between them).
- **Contacts:** `contacthandoffstest`, `vcardtransfertest`,
  `contactdestinationstest` (where a contact can move or copy to),
  `contactduplicatestest` (finding and merging duplicates), and
  `contactfavoritestest` (favorites behind the pinned Favorites).
- **Notes:** `notefilestest`, `akonadi-sqlite-markdownnotesresourcetest` (the
  Markdown folder resource with conflict copies), `notelistmodeltest`,
  `notefiltertest` (tags all or any, checklist items, links, and dates),
  `notetagstest`, `notelinkstest` (links, headings, sections, and embeds),
  `notepreviewtest` (images and attachments only from the notes folder, embeds,
  and headings), `notejournaltest`, and `noteattachmentstest`.
- **Local sources and accounts:** `akonadi-sqlite-localsourcestest` (making or
  adopting Local Calendar and Local Address Book), `localfirstproxymodeltest`,
  `accountlistmodeltest`, `accountcolorstest`, `changejournaltest`,
  `accountsynctest` (refused sign-ins, and the last successful sync kept on
  this computer), `conflictreporttest`, and the conflict guard agent's
  `conflictcopytest` and `conflicttrackertest`.
- **Mail shell:** `messagelistspacingtest`, `messagelistselectiontest`,
  `messagelisttoolbartest`, `messagelisttoolbarlayouttest`,
  `messagelisttoolbareditortest`, `searchfieldactiontest`,
  `searchfieldactionstest`, `statusfilteractionstest`, `filtertabbartest`
  (with tab colors and stepping between tabs), `filtertabmemorytest` (each
  folder's filter tab),
  `searchfilterssettingswidgettest`, `statusindicatorstest`,
  `pendingkeystest` (the keys typed so far of a shortcut made of several
  keys), `operationlogtest`, `columnnavigatortest`,
  `navigationlettersdialogtest`, `featureselectortest`,
  `messagecontactstest`, `attachmentcolumntest`, `foldercolumnstest`,
  `foldercolumnsnavigationtest`, `foldericonsizetest`, `folderrolestest`,
  `featureaccordiontest` (the other features' accordions: counts, **Show**, the
  toggle, and the keys), and `mainmenutest`.

The offline scenario has opt-in checks against the local services:
`imapofflinescenariotest`, `davofflinescenariotest`, and
`outboxofflinescenariotest` download, go offline, make changes, and check that
they reach the server, with conflicts kept, once back online.

`accentfoldericontest` covers folder-icon recolouring with synthetic named
icons: folder name families, live accent changes, high-DPI and painted output,
selected and disabled modes, preserved outlines, shading, and other hues, and
unchanged monochrome, unnamed, and non-folder icons. It does not load an icon
theme; rendering against a real theme with the KDE platform theme was checked
manually.

## Setup and execution

Configure the development build and run the project test targets through CMake:

```sh
cmake --preset dev
cmake --build --preset dev
ctest --test-dir build-dev --output-on-failure
bash tests/install-test.sh
python3 -m unittest discover -s tests -p test_default_mail.py
```

After configuring, run only the message-format widget tests with:

```sh
cmake --build --preset dev --target messageformattabbartest
QT_QPA_PLATFORM=offscreen ctest --test-dir build-dev \
  -R '^messageformattabbartest$' --output-on-failure
```

Run the drop-in folder-list checks with:

```sh
cmake --build build-dev --target folderaccordiontest -j1
QT_QPA_PLATFORM=offscreen ctest --test-dir build-dev \
  -R '^folderaccordiontest$' --output-on-failure
```

`iconnormalizertest` covers icon content measurement, scaling to the reference
extent at 1x and 2x with centring and the aspect ratio kept, unchanged
near-matching and empty icons, the median reference extent, normalized icons
keeping their name in every mode, the area of nested toolbars, menus, status
bars, and marked widgets, the per-area options, a tool button painted with and
without normalization, and the Settings controls. A real Plasma session,
Breeze and third-party icon themes, and fractional scaling remain unverified.

`linevisibilitystyletest` covers the lines, dividers, and borders setting: the
frames, separators, splitter handles, and tab, dock, and status bar frames it
stops drawing; the line edit, focus, button, and menu borders it keeps; editable
text that keeps its frame until it is read-only; widgets in popups; group boxes
that keep their title; a table that renders exactly as one without a grid; and
wrapping the application style once, together with icon normalization in either
order. It uses the Fusion style offscreen; Breeze and a real Plasma session
remain unverified.

`operationdetailsdialogtest` covers the details of a job in the operations
center (#417): the selected job's rows, following the job as newer jobs move it
down and as it fails, keeping its last details once it is dismissed, and Copy.
The Cancel action and the window itself need Akonadi and are compiled only.

`messagelistviewtest` is the contract every message list meets (#401). Each
case runs once per implementation: the Classic list over messagelib's real
`MessageList::Pane`, and the Opus MC list over messagelib's real
`MessageList::MessageModel`. An empty list has no folder, current message,
selection, selected ids, or message sets, navigation finds nothing, and
commands with nothing to act on, including the thread and selection commands,
do nothing. An empty list has no search terms, its current search row is among
its rows, and setting the placeholder and reloading the filters and tags does
nothing harmful; `selectItems()` finds nothing to select. Each list's search
row is messagelib's, with the field and status buttons the toolbars find by
name. It also checks that the Classic list passes on every signal of
the inherited list, tab changes included as `searchRowChanged()`, that its
search row is the shown tab's and stays it while the search field shows it in a
toolbar, that it keeps working after that list is destroyed, and that
`createMessageList()` makes each kind. A real Akonadi store is not covered;
the main window's use of the interface is compiled only.

`opusmessagelisttest` covers the Opus MC message list (#401) with real KMime
messages in an in-memory entity tree. On their own, the rows group by date
for fixed days and never return to a newer group, a closed thread's row shows
its latest message and counts, rows sort both ways by each thread's latest
message, groups start and are shared, a reply moves its thread, dragged URLs
name their folder, and rows about to be removed cannot be selected. Through
messagelib's model, it checks threading by `In-Reply-To`, the rows and
groups, loading progress, drag actions per folder rights, Up, Down, Home,
End, Space, and Enter, every navigation and selection method, opening and
closing threads, per-folder settings kept and read again, each pre-selection,
message sets, and working on after the widget is destroyed. For search
(slice 3), it checks how the search line becomes terms, including the "Search
in" buttons, which messages each term and status filter matches, that a
thread stays for a matching reply and the shown message stays once it no
longer matches, the list filtering by typing, `from:`, and its status
buttons, and clearing the search for another folder. For the switch (slice
4), it checks `selectItems()`, including a closed thread's first message,
capturing a list's folder, selection, search, and focus and putting them into
another list once it loads, with the "Search in" choice, the restorer waiting
for every message and then selecting those there, giving way to another
selection, another folder, and its time limit, selecting exactly the requested
messages without an unselected current one, both messages of a closed thread,
messages left out before threading by an item filter (as the snooze filter),
a flag change filtering a message again, the kept message going once another
is kept, and giving the focus back to the list or its search field
(skipped where the window cannot be made active). The switch inside the main
window, with its toolbars and menus, is compiled only. Painting is
exercised offscreen with Fusion only; a Plasma session, large folders, and a
screen reader remain unverified.

`quicksearchtofullsearchtest` covers **Search Messages** from a quick search
(#401): one term of every kind becomes the full search's condition, with sizes
in bytes, K, M, and G, periods in days, weeks, months, and years from a fixed
day, and the Unread status; tags, `is:encrypted`, and sizes, periods, and dates
it cannot read are named as left out, as typed and with why; other terms keep
their order; and the notice lists the left-out terms, escaped. The search
window showing the notice is compiled only.

`areavisibilitytest` covers the View menu entries of `kmmainwin.rc` and
`kmail_part.rc`, Show Main Toolbar and Show Statusbar in a window built from
`kmmainwin.rc`, the account section action list, and the Settings **Show**
controls, including Show Menubar acting on its trigger. `folderaccordiontest`
covers hiding each section individually, the section list, persistence, and the
migration of `ShowLocal`. It also checks that the seven default area
shortcuts are Ctrl+Alt+1 to Ctrl+Alt+7, distinct and outside KDE's standard
shortcuts, and assigned to actions in the View menu. A real Plasma session, the
message preview relayout, and conflicts with shortcuts registered by the PIM
libraries at run time remain unverified.

`accentselectionstyletest` covers black or white text on the accent, finding
the accent from a chosen scheme, Plasma, or the platform, selected rows filled
from edge to edge on both stripes and across the thread indentation with the
Fusion style, unmarked lists and rows in their own color left alone, following
an accent change, and Classic. Run it with:

```sh
cmake --build build-dev --target accentselectionstyletest -j1
QT_QPA_PLATFORM=offscreen ctest --test-dir build-dev \
  -R '^accentselectionstyletest$' --output-on-failure
```

`senderavatartest` covers sender initials, including last-name-first names,
suffixes, companies, and addresses without a name, company and role detection,
the three picture shapes, stable colors with readable letters, and drawing a
photo or initials. `senderavatarstriptest` covers placing the strip beside a
list in its layout, pictures level with rows and none for header rows, the
first recipient in outgoing folders, selecting by clicking a picture, and
hiding the strip. Run them with:

```sh
cmake --build build-dev --target senderavatartest senderavatarstriptest -j1
QT_QPA_PLATFORM=offscreen ctest --test-dir build-dev \
  -R '^senderavatar(strip)?test$' --output-on-failure
```

`plasmaaccenttest` covers reading the Plasma accent, the selection, text, and
link colors derived from it, writing an accented copy of a read-only scheme
without header colors it lacked, marking the Window Color Scheme menu item, and
following a scheme chosen from the menu, accent changes, an accent taken from
the scheme, turning the accent off, and the platform's own scheme. Run it
with:

```sh
cmake --build build-dev --target plasmaaccenttest -j1
QT_QPA_PLATFORM=offscreen ctest --test-dir build-dev \
  -R '^plasmaaccenttest$' --output-on-failure
```

Run the default main toolbar and sidebar presentation checks with:

```sh
cmake --build build-dev \
  --target maintoolbaractionstest sidebarpresentationtest iconnormalizertest \
  featureworkspacestacktest featureregistrytest featuresettingswidgettest -j1
QT_QPA_PLATFORM=offscreen ctest --test-dir build-dev --output-on-failure \
  -R 'maintoolbaractionstest|sidebarpresentationtest|iconnormalizertest|feature(workspacestack|registry|settingswidget)test'
```

CI runs the whole suite with `QT_QPA_PLATFORM=offscreen`:

```sh
dbus-run-session -- ctest --output-on-failure --no-tests=error --timeout 300
```

CI runs the suite and the script tests below as an unprivileged `builder` user
with its own home directory, as on a developer machine: QtWebEngine will not
start as root without disabling its sandbox, and the installer and
`packaging/default-mail.py` refuse to change a desktop user's defaults as root.
The activation tests read their worker processes' warnings from stderr, so they
set `QT_FORCE_STDERR_LOGGING`; without a terminal Qt would send those warnings
to the journal.

The Akonadi-isolated tests run inside `akonaditest`'s isolated directories and
do not enable `QStandardPaths` test mode. None is excluded since
[#144](https://github.com/mikepadiernos/opus-mc/issues/144). The composer
crypto tests, `kmcommandstest` and `kmcomposerwintest`, put their test keys
into Kleo's key cache, give their identities their own crypto settings, and do
not call `KMKernel::init()`, which would request the special mail folders.

CI then runs `tests/install-test.sh`, `tests/test_default_mail.py`, and
`tests/test_runtime_data.py`. The headless KWin menu smoke test, the
native-activation smoke test, and the private `packaging/runtime` build still
run only locally.

Check the optional test-service configuration independently:

```sh
python3 -m unittest tests/dev/test_local_services.py
```

Run focused native-activation checks after configuring the development build:

```sh
cmake --build build-dev --target applicationactivationtest agentactivationtest -j1
ctest --test-dir build-dev \
  -R '^(applicationactivationtest|agentactivationtest)$' --output-on-failure
./install.sh --check
cmake --build build-install --target kmail \
  akonadi_snooze_agent akonadi_followupreminder_agent -j1
timeout 120 bash tests/native-activation-smoke.sh \
  "$PWD/build-install/bin/opus-mc"
```

The smoke test creates an empty profile and an activation-disabled disposable
bus, supplies KMail service sentinels and a failing backend stub, and checks the
compiled client's native service and repeat launch. It cannot reach the desktop
wallet or start the real Akonadi server. It is not a real mail/coexistence test.

Run the private dependency and menu regressions with:

```sh
cmake -S packaging/runtime -B build-runtime -G Ninja \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-runtime --target runtimeisolationtest globalmenutest \
  accountwizardtest -j1
ctest --test-dir build-runtime --output-on-failure
python3 -m unittest discover -s tests -p test_runtime_data.py
timeout 90 bash tests/global-menu-smoke.sh \
  "$PWD/build-runtime/globalmenutest" "$PWD/build-install/bin/opus-mc"
```

The menu check requires installed `kwin_wayland`, Xwayland, and Plasma Qt
integration. It starts a disposable headless compositor and X server, not a
window in the user's desktop. It verifies actual registrar registration, menu
layout export, and a visible/enabled toolbar action's changed check state
through the compiled client. It also switches **Accordion Folder List** off
through the exported menu and checks the saved classic-view preference. Qt's
offscreen platform cannot exercise this exporter, and Qt 6.12's `GetProperty` is
unimplemented; the check uses `GetLayout`. The backend is deliberately disabled
and the client is terminated after the menu assertion, so this is not clean
shutdown or real mail acceptance.

The runtime tests run actual library jobs against a synthetic in-memory wallet
on an activation-disabled bus. They cover profile/native read/write/delete
isolation, cloned jobs, Google OAuth folder operations, same-profile transport
signals, exclusion of native/other-profile signals, loaded-library contracts,
and unsupported/unscoped agent configuration. This negative control must fail:

```sh
OPUS_MC_TEST_LIBRARY_PATH=/usr/lib \
  bash tests/runtime-isolation.sh "$PWD/build-runtime/runtimeisolationtest"
```

No live wallet, account, installed KMail files, or host-session service is used.

`accountwizardtest` runs the bundled account wizard's automatic setup against an
Akonadi of its own, through the same script, and checks that the new IMAP
account keeps its settings
([#499](https://github.com/mikepadiernos/opus-mc/issues/499)). It fails without
`patches/accountwizard.patch`. It needs KDE's IMAP resource, and CI does not run
the runtime tests:

```sh
bash tests/runtime-isolation.sh "$PWD/build-runtime/accountwizardtest"
```

Run repository checks before submitting documentation or source changes:

```sh
pre-commit run --all
```

> [!WARNING]
>
> Use disposable resources and synthetic data when tests can modify mail or
> account state.

## Results

Initial configure checks on 2026-12-17 failed because the installed
KPim6WebEngineViewer was 6.9.0 while the inherited development snapshot
requested 6.9.40. At that point, the application build and test suite had not
run.

The released-stack compatibility fix separates the PIM 6.9.0 dependency minimum
from application development metadata. Qt strict mode stops at 6.11 so that
released PIM headers can still use `QPair`. A full Release build and real
installer staging/copy pass against the installed KDE Gear 26.12.0 PIM packages,
Qt 6.12.1, and Frameworks 6.33.0, using two build jobs and an isolated prefix.
An offscreen `--version` launch exits successfully without starting Akonadi, and
real uninstall removes the recorded payload while preserving the separate
profile. The build uses the installer's `BUILD_TESTING=OFF` default, not an
upstream test-suite pass; full desktop/mail workflows remain separate acceptance
work.

The side-by-side installer suite passes with temporary prefixes, native KMail
sentinels, a real CMake fixture, private D-Bus sessions, and a GIO-launched
desktop entry. A subsequent real-source installer configure check selected the
private `~/.local/lib/opus-mc` payload prefix but hit the same
dependency-version blocker before the compatibility fix. These checks do not
verify a live KMail/opus-mc pair or real Akonadi startup and shutdown; see
[coexistence limitations](../CAVEATS.md#side-by-side-installation).

The original `build-install` directory now also passes `./install.sh --check`
with the installed released libraries, without cleaning the build tree or
modifying the normal installation.

Opt-in default-mail regressions also pass, including KDE email-profile key
restoration and a GIO `mailto:` launch from the published user desktop entry
with a quoted custom prefix. Active-session forwarding preserves literal compose
arguments and the private bus address. These use synthetic payloads, not a live
full-client compose window; Plasma default-applications UI and actual mail
delivery still need live desktop verification.

The message-format widget's focused tests pass through the project's
`messageformattabbartest` CMake/CTest target with the offscreen Qt platform, Qt
6.12.1, and KF6 I18n. The modified reader is included in the full Release build
above. These checks do not verify a running application's reader or a live
KDE/Akonadi session. All active project Markdown passes formatting, lint, and
local link/anchor checks; the archived handbook remains unchanged.

The root-file organization change preserved all six relocated build/tool files
and the logo byte for byte, as well as all 123 archived handbook files. Isolated
CMake checks produced identical version/configuration headers with feature flags
enabled and disabled; installer tests, the isolated reader compile, and focused
tab tests passed after relocation. The full application configure was blocked at
that time; the released-stack fix above removes that blocker. The inherited Snap
recipe was syntax-checked, not built or modernized.

The native-activation tests, compiled-client smoke check, and targeted client
and agent builds pass after removing the direct KontactInterface dependency.
This verifies the bounded activation slice, not normal-session global menus,
real backend lifecycles, external credential isolation, or clean packaging.

The subsequent desktop-runtime work fixes a configure error caused by mixing
plain and keyword `target_link_libraries` signatures. The original installer
tree passes configuration and a full Release build, including pinned private
dependencies. Actual staged artifacts pass the namespace preflight and reject
unpatched libraries; the original real installer manifest is restored after the
check. The runtime, metadata-policy, installer, and headless real-client
global-menu checks above pass. Real accounts, live panel/native Wayland
integration, and clean-package standalone acceptance remain separate gates.

Installer regressions also use unterminated CMake manifests and check exact
entries across the application, private-runtime, and launcher boundaries. These
must remain separate paths; concatenating them produces a false missing-file
error during staging.

Desktop-startup regressions retain the legacy migration/notifier records without
changing their configuration, while checking that their descriptors remain
excluded and unsupported account resources are still rejected. The compiled
client menu smoke includes these records. Installer fixtures also cover visible
preflight errors and accepting/cancelling the desktop-adoption dialog without
silently switching session modes.

Through December 2026, every feature pull request passed CI's lint,
static-analysis, and build jobs, including the full offscreen `ctest` run, on
the pull request and again on each promotion to `review` and `main`. Changes
were first built and tested locally in a Debian container with messagelib
24.12, and the isolated Akonadi tests for the feed and Nextcloud Notes resources
ran there too. `nextcloudnoteslivetest` passed read-only against a Nextcloud 34
server on 2026-12-25. The Nextcloud Deck and Online Accounts changes were built
and tested in a Fedora container with KDE Frameworks 6.33 and Akonadi 26.12,
including the isolated Deck resource test. None of this is a live Plasma
session check.

## Gaps and follow-ups

- Standalone acceptance must run without KMail, Kontact, or KOrganizer
  applications installed or running, allowing independently packaged Qt/KDE
  libraries and backend services. Verify enabled PIM workflows inside Opus MC,
  then repeat with those applications present to check identities, profiles,
  agents, and uninstall safety. The wrapper and synthetic installer tests do not
  establish this independence.
- After [native identity migration][standalone], verify `opus-fm` Activity/file
  workflows, wallet, and notifications on the normal Plasma session bus; the
  temporary private bus is not suite acceptance.
- Verify `--default-mail` selection, compose activation while open, and
  uninstall restoration with the full client in a disposable Plasma session.
  Exercise KMail present and absent. Register calendar/contact defaults only
  after their feature slices expose verified handlers.
- User-facing rebranding needs compatibility tests.
- KDE desktop, D-Bus, and Akonadi integration needs isolated verification after
  any identifier changes.
- Add application-level tests against the local Dovecot, Stalwart, Radicale, and
  Mailpit fixtures where the inherited client exposes a stable boundary.
- Use the static RSS and Atom feeds in the [local services](local-services.md)
  (`dev/feeds`) for manual checks of the M04 feed reader.
- Check newsgroup reading and posting against the local INN server in the
  [local services](local-services.md) if M04 adds that optional source. The
  server and seeded newsgroups exist, but the inherited client has no news
  support to check (see the [newsgroup inventory](../parity/newsgroups.md)).
- Add a disposable Nextcloud test server (M08 item 7) for the
  [Nextcloud integration](../integrations/nextcloud.md) to the local services,
  so the News and Notes resources and the sign-in can be checked end to end
  without a personal server; until then the opt-in live checks cover them.
- Run the "Verify" checks in [TODO](../TODO.md) in a live Plasma session; the
  workspaces have not run against real accounts yet.

[standalone]: ../development/architecture.md#standalone-suite-target
