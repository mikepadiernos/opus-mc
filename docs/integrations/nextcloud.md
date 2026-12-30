# Nextcloud integration

Make a Nextcloud server a native source for Opus MC's mail, calendar, tasks,
Deck boards, contacts, notes, and news workflows, all set up from one account
([#374](https://github.com/mikepadiernos/opus-mc/issues/374)). Data is managed
locally, with an offline copy, per-service sync state, and explicit management
of server collections. It stays in step with the user's Nextcloud on the same
computer, on the local network, or over the internet.

> [!IMPORTANT]
>
> This is a proposed integration, not implemented behavior.
> [M08](../ROADMAP.md#m08-integrations) owns it; each feature workspace
> (M01–M06) owns its own behavior on top of it. The integration is optional and
> off by default, and no feature depends on Nextcloud.

## Suite baseline

The companion file manager, `opus-fm`, already ships Nextcloud accounts, file
browsing, previews, search, and shares. Its [Nextcloud plan][companion plan]
(reviewed at `b004bc03`) signs in with Login Flow v2, keeps the app password in
KDE's credential store, checks server capabilities, and leaves calendar, tasks,
and notes editing to the suite's PIM client. Opus MC is that client:

- **opus-fm** owns Nextcloud files: browsing, previews, shares, and the desktop
  client's folders.
- **Opus MC** owns Nextcloud PIM data: calendars, tasks, Deck boards, address
  books, notes, and news, and the mail workflows that use them.
- Neither app reads the other's settings or private data. Each app has its own
  account entry, or both read the same KDE Online Accounts entry.

## Requirements and boundaries

- **Optional and gated:** the integration is an M00 feature flag that is off by
  default. With it off, Opus MC registers no Nextcloud handlers, requests no
  scopes, and starts no Nextcloud jobs.
- **Local-first through Akonadi:** every service syncs through an Akonadi
  resource, which keeps the local copy, offline changes, and change tracking.
  Opus MC adds no second sync engine, database, or queue. Where no resource
  exists, Opus MC builds its own Akonadi resource rather than syncing in the
  interface.
- **One account, every service:** one Nextcloud account sets up every service
  the server offers that Opus MC has a feature for. Sign-in lists them all,
  selected, and nothing syncs until the user confirms. Any service can be
  unticked then or turned off later, and a service the server adds later is
  offered, never turned on silently.
- **App ownership:** each Nextcloud app owns its data. Creating, renaming, or
  deleting a calendar, address book, note category, or news feed needs an
  explicit, confirmed action that names the server-side effect.
- **Capability-driven:** read the server's capabilities and each app's version.
  Report missing apps, unsupported versions, and denied permissions instead of
  showing an empty view.
- **Credentials:** store the app password in the KDE wallet, never in settings,
  URLs, logs, or workspaces. Settings hold only account references.
- **Transport security:** require HTTPS, except for a server on the same
  computer. Verify certificates and never downgrade TLS between addresses.

## Accounts and addresses

**Current state:** **Add Account > Nextcloud Account…** in the Accounts window
replaces the per-service **Nextcloud News Account…** entry
([#374](https://github.com/mikepadiernos/opus-mc/issues/374)). Adding an account
stays the user's choice, as the integration is off by default.
`KMail::NextcloudSignIn` runs Login Flow v2 to an app password, refuses
addresses without https except on this computer, and checks the server's
version and services from its capabilities, probing News, which publishes none.
The dialog lists Calendar and Tasks, Contacts, News, Notes, and Deck; the ones
Opus MC can sync start selected, and the others say why they cannot be chosen.
For calendars, tasks, and contacts the window writes the app password to the
system keychain under the keys KDE's DAV resource reads (`url,CalDav,user` and
`url,CardDav,user`), creates one DAV resource, and sets its name, user, and
`/remote.php/dav` addresses over D-Bus, keeping every event offline. For News,
Notes, and Deck it creates that service's resource, or hands the new app
password to the one that already syncs the same server and user. Removing an
account keeps the sign-in while another account for the same server and user
uses it; removing the last one offers to revoke the app password on the
server, and deletes the keychain entries the window wrote. Revoking needs a
connection; when it fails, the account is still removed and the message says
how to revoke it in Nextcloud.

KDE Online Accounts ([#455]) is optional at build time: with KAccounts found
(`find_package(KAccounts6)`, `OPUS_MC_WITH_ONLINE_ACCOUNTS`), the window adds
**Add Account > Nextcloud from Online Accounts…**. Nothing is read until the
user agrees once; then `KMail::OnlineAccounts` lists the enabled `nextcloud`
and `owncloud` accounts with an https address from their `server` setting,
and reads the chosen one's user and password with KAccounts'
`GetCredentialsJob`. The Nextcloud dialog then checks that server and lists
its services as after a browser sign-in. The resources keep their own copy of
the password, so later changes in Online Accounts are not followed. Sign-ins
taken from Online Accounts are remembered, and removing their accounts never
offers to revoke the password, which the desktop account still uses. The
second address remains.

1. **Add an account** in the M00 Global Accounts window: enter the server
   address, then sign in through Nextcloud
   [Login Flow v2](https://docs.nextcloud.com/server/latest/developer_manual/client_apis/LoginFlow/index.html)
   in the browser. Nextcloud and ownCloud accounts from KDE Online Accounts are
   listed too, after the user opts in.
2. **Check the server:** show the product version, the signed-in user, and which
   apps are available (Calendar, Tasks, Contacts, Deck, Notes, News), with their
   versions, from the
   [capabilities API](https://docs.nextcloud.com/server/latest/developer_manual/client_apis/OCS/ocs-api-overview.html#capabilities-api).
   Report expired or revoked access, maintenance mode, unreachable servers, and
   certificate problems as separate states.
3. **Confirm services:** every available service is selected. The user can
   untick any before syncing starts, and turn each on or off later in the
   Accounts window. Turning one off asks whether to keep or remove its local
   copy; it never deletes server data.
4. **Existing accounts:** a Nextcloud News account added before the Nextcloud
   account existed ([#297](https://github.com/mikepadiernos/opus-mc/issues/297))
   is adopted into the Nextcloud account for the same server and user, keeping
   its local copy, instead of being duplicated.
5. **Local and remote addresses:** an account may add an optional second address
   for the same server, such as a local network address at home and a public
   address elsewhere. Use whichever responds, after confirming it is the same
   server and user. Show which address is in use. A private address never
   replaces HTTPS for a remote one.
6. **Remove the account:** ask first, and offer to revoke the app password on
   the server. Local copies are removed with the account; server data is not.

## Services

Each service names its Nextcloud app, interface, local backend, and owning
milestone.

- **Calendar and tasks** (Calendar and Tasks apps; CalDAV; M02 and M06): reuse
  the Akonadi DAV resource, which ships a Nextcloud server profile. Calendars
  and task lists show in the Calendar and Tasks workspaces with Nextcloud named
  as their source. Invitations and replies follow the server's CalDAV
  scheduling.
- **Contacts** (Contacts app; CardDAV; M03): the same DAV resource provides
  address books. Nextcloud contacts feed recipient completion, and the message
  Contacts panel names Nextcloud as their source.
- **Notes** (Notes app; Notes API v1 or WebDAV; M05): no Akonadi resource exists
  yet. The
  [Notes API](https://github.com/nextcloud/notes/blob/main/docs/api/v1.md)
  exposes notes, categories, and favorites. Notes are Markdown files in the
  folder the `notes_path` capability names, so they stay readable in Nextcloud
  and in opus-fm. Detect concurrent edits by ETag and never overwrite a note
  silently. The API client is in `agents/nextcloudnotes/` ([#455]): listing
  notes with or without their content, and pruned to their ids when unchanged
  since the last sync; reading, creating, changing, and deleting a note; and
  the Notes settings. It sends a change with the note's ETag in `If-Match`, so
  a note edited elsewhere is reported as a conflict, and follows the News
  client's rules for https, the app password, and redirects. The resource is
  `akonadi_opusmc_nextcloud_notes_resource`: the account is the root
  collection, categories are collections below it, and notes are
  `text/markdown` items with path-shaped remote ids, as in the Markdown notes
  resource, so the Notes workspace shows them unchanged. Every note is kept
  locally; a sync lists the notes without content and downloads only those
  whose ETag changed. Changes made offline are replayed in order, each with
  the ETag it was based on; on a conflict the local version is saved as a
  separate note and the server's comes back. The Accounts window's Nextcloud
  sign-in creates it, or hands the new app password to the one for the same
  server and user.
- **News** (News app; News API v1.3; M04): no Akonadi resource exists yet. The
  [News API](https://nextcloud.github.io/news/development/api/api-v1-3/) syncs
  folders, feeds, items, and read and starred state. It is an optional source
  for M04's feed reader, alongside local feeds, and uses the same folders,
  feeds, and read and starred model. The API client the resource will use is in
  `agents/nextcloudnews/` ([#182]): every folder, feed, and item request,
  conversion of items to the reader's articles, https only (or plain http on the
  same computer), the app password only in the Authorization header, redirects
  reported instead of followed, and errors that separate an unreachable server,
  rejected credentials, a missing News app, and refused changes. Item queries
  took about 40 seconds on a real server, so the client waits up to two minutes
  and the resource syncs changed items with `/items/updated` rather than listing
  everything. The resource is `akonadi_opusmc_nextcloud_news_resource` ([#189]);
  it follows the [News source contract](../development/news-sources.md) and the
  [offline scenario](../philosophy/scope.md#offline-scenario): it declares that
  it needs the network, keeps every article locally, and replays changes made
  offline in order. Its isolated Akonadi test runs it against an in-process News
  server. `akonadi-sqlite-nextcloudnewsresourcelivetest` is an opt-in, read-only
  check of the resource against a real server with the same variables as the
  client's live check: it mirrors every feed and compares one feed's unread
  count with the server's. It has not been run yet.
- **Mail** (IMAP and SMTP; M01): Nextcloud's Mail app is a web client, and
  mailboxes stay on an IMAP server. Opus MC keeps its own IMAP and SMTP
  accounts. Nextcloud adds contacts for completion, calendars for invitations,
  and files for attaching, linking, and saving.
- **Files** (Files app; WebDAV through KIO; M08): attach, link, and save only.
  Browsing and managing files stays in opus-fm.
- **Deck** (Deck app; Deck REST API; M06): boards are task lists, shown in the
  Tasks workspace's Kanban view with the board's stacks as its columns and its
  cards as tasks. A card's title, Markdown description, due date, labels (as
  tags), assignees, and done state map onto the task, and moving a card between
  stacks moves it on the server. The resource is
  `akonadi_opusmc_nextcloud_deck_resource` in `agents/nextclouddeck/` ([#455]),
  built on the [Deck API](https://deck.readthedocs.io/en/latest/API/) v1.0 with
  the News and Notes clients' rules for https, the app password, and
  redirects. The account is the root collection; each open board is a
  collection of `application/x-vnd.akonadi.calendar.todo` items with the
  board's color and the user's rights on it. Each card is a
  `KCalendarCore::Todo`: title, description, due date, labels as categories,
  and done from the card's `done` field, or on servers before Deck 1.12 from a
  stack named Done. The stack's id and title are kept as custom properties;
  changing the id moves the card. A sync reads each board's stacks with their
  cards in one request and stores only cards whose revision changed, keeping
  what Deck has no place for, such as priority. Deck does not check versions
  on updates, so before a change the resource reads the card and compares its
  `lastModified`; when it changed meanwhile, the local version is saved as a
  separate card and the server's comes back, as for Notes. Changes made
  offline are replayed in order. New categories become board labels, and
  boards can be created, renamed, and deleted. Archived cards and boards are
  not shown, and assignees are not mapped yet. The Tasks board's columns by
  stack remain. Deck can also publish boards to CalDAV; that path is not used.
- **Not mapped yet:** Talk and Bookmarks have no Opus MC feature to show them.
  Photos and Files stay in opus-fm.

## Local management

- **Status per service:** each Nextcloud collection shows its last successful
  sync, pending local changes, and conflicts, next to the affected view and in
  the operations center. A local save is never reported as a server sync.
- **Offline work:** edits made offline stay queued in Akonadi and sync when the
  server returns. Conflicts offer keep mine, keep theirs, or keep both, where
  the item type allows. See [Available offline](#available-offline).
- **Cache control:** show the local storage each account uses. **Clear Local
  Copy** removes cached data and downloads it again; it never touches the
  server.
- **Server collections:** create, rename, and delete calendars, task lists, Deck
  boards and stacks, address books, note categories, and news folders and feeds,
  where the server's permissions and the resource allow. Each change is
  confirmed and names who else sees it when the collection is shared.
- **Sync control:** sync each account or service on demand, through M07's Sync
  button, or on a schedule where the resource supports one. Pause a service
  without removing it.

## Local storage

The local copy needs no new database or cache in Opus MC. KDE PIM's Akonadi is
already a local database and cache that mirrors remote data, and Opus MC already
uses it, so the data path is: Nextcloud server, then an Akonadi resource, then
the Akonadi store on disk, then Opus MC's models and views. Checked against the
Akonadi and kdepim-runtime sources on 2026-12-20:

- **Database:** Akonadi stores items and collections in a database. Upstream
  builds default to SQLite, and Arch's package does not change that; MariaDB and
  PostgreSQL are optional backends. Content over 4 KiB is stored as files under
  `file_db_data`. Each Opus MC profile has its own Akonadi instance, so its data
  is kept apart from KMail's and from other profiles.
- **Cache policy:** each collection's `Akonadi::CachePolicy` decides which parts
  stay local (`localParts`), how long other parts are kept (`cacheTimeout`, `-1`
  for always), and how often the resource checks the server
  (`intervalCheckTime`). The DAV resource sets its collections to keep `ALL`
  parts with no expiry and to check on its refresh interval, so calendars,
  tasks, and address books are fully mirrored by default.
- **Offline changes:** `Akonadi::ChangeRecorder` records changes while a
  resource is offline, saves them to a journal file so they survive restart, and
  replays them in order when the resource goes back online. Resources use it
  already, so the app does not need its own change queue.
- **Conflicts:** resources keep the server's ETag on each item as its remote
  revision, which the DAV resource uses to fetch only changed items and to
  detect concurrent changes.
- **Mail:** the IMAP resource's "cache all data locally" option
  (`DisconnectedModeEnabled`) is on by default.
- **Search:** the Akonadi indexing agent keeps a local full-text index of mail,
  contacts, and calendars, so offline search covers the local copy.

The Notes, News, and Deck resources follow the same pattern: an Akonadi resource
that sets an `ALL`, no-expiry cache policy, uses `ChangeRecorder` for offline
changes, and stores each item's ETag as its remote revision.

A separate database or cache in Opus MC is not recommended. It would duplicate
Akonadi's storage, its offline change queue, and its change notifications, and
it would compete with Akonadi to own the data. App preferences and view state
stay in KConfig. Two points need measurement before support is claimed:

- **Performance:** SQLite has one writer at a time. Measure sync and browsing
  with large mail and news volumes as part of the M00 baselines ([#36]) before
  recommending MariaDB or PostgreSQL to anyone.
- **Protection at rest:** Akonadi does not encrypt its database or files. Rely
  on disk encryption, owner-only file permissions
  ([R22](../philosophy/inspirations.md#r22-outgoing-mail-and-link-safety)), and
  the wallet for credentials, and say so in the settings.

## Available offline

**Available offline** is an option for each account, with an override for each
service and collection. When it is on, every sync with the server pulls the
complete data into the local copy instead of only what has been opened, so the
data stays usable and as current as the last sync without an internet
connection. Changes and new items made offline are kept and synced when the
connection returns.

- **What is pulled:** every event and task with its recurrences, reminders, and
  attachments; every Deck card with its stack, labels, and attachments; every
  contact with its photo; every note with its attachments; and news items with
  their article text. Remote images in news and notes are not downloaded unless
  the user's remote-content choice allows it.
- **Defaults:** on for calendar, tasks, Deck, contacts, and notes, which are
  small. For calendar, tasks, and contacts this matches the DAV resource, which
  already mirrors everything (see [Local storage](#local-storage)). For news, it
  keeps items from the last 30 days and every starred item, and the period can
  be changed or removed. News retention removes old items in the resource; a
  cache policy only drops content, not the items themselves.
- **How it is kept:** the collection's Akonadi cache policy keeps all parts
  locally without expiry and syncs on a schedule rather than only on demand. The
  DAV resource already sets this; the Notes, News, and Deck resources set it
  too.
  Whether a per-collection override that turns it off survives resource
  reconfiguration needs to be verified before the option is offered for DAV
  collections.
- **Keeping it current:** while online, sync on the schedule, after the network
  returns, and after the computer wakes. Show "current as of" with the last
  successful sync time, so offline data is never presented as live.
- **Offline changes:** creating, editing, completing, and deleting items work
  offline in every service. Each change is kept in Akonadi's change queue,
  survives restart, and shows as **Pending sync** with a count per collection.
  Collection changes on the server, such as creating a calendar, wait for a
  connection and say so.
- **When the connection returns:** send pending changes first, in the order they
  were made, then pull server changes. A change the server rejects stays local
  with the reason and a **Retry** or **Discard** choice; it is never dropped
  silently.
- **Conflicts:** when an item changed both locally and on the server, detect it
  by ETag and offer keep mine, keep theirs, or keep both. An item deleted on the
  server but edited locally asks whether to recreate it or discard the edit.
- **Network choices:** on a connection marked expensive in M01's network state,
  send pending changes but delay the full pull until a normal connection, unless
  the user syncs now. With a second address, sync over whichever is reachable.
- **Storage:** show the space each account and service uses offline, and warn
  before turning the option on for a large collection. Turning it off asks
  whether to keep the local copy or free the space; pending changes are synced
  or kept first, never discarded.
- **Mail:** Nextcloud holds no mailboxes. The IMAP account's own option to
  download all messages for offline use covers mail, where the IMAP resource
  offers it.

## Failure and recovery

- An unreachable server leaves local copies readable and editable, with changes
  queued. The status says which address was tried and when the data was last
  synced.
- Expired or revoked access shows **Sign In** for that account in the status bar
  and the operations center. Other accounts and services keep working.
- A missing or disabled Nextcloud app disables that service with the reason. A
  server update that adds the app offers to turn it on.
- A failed or partial sync names the collections and items affected. Retry never
  repeats a change the server already accepted.
- Mail and the other features keep working when Nextcloud is unavailable.

## Delivery and verification

1. **Test server:** add a disposable Nextcloud server with Calendar, Contacts,
   Tasks, Deck, Notes, and News to the
   [local services](../testing/local-services.md), with synthetic accounts and
   data. Never use a real account in automated tests.
   - **Opt-in live check:** `nextcloudnewslivetest` runs against a real server
     only when `OPUS_MC_NEXTCLOUD_URL`, `OPUS_MC_NEXTCLOUD_USER`, and
     `OPUS_MC_NEXTCLOUD_PASSWORD` (an app password) are set, so CI skips it. It
     only reads unless `OPUS_MC_NEXTCLOUD_ALLOW_WRITES=1`; then it creates an
     _Opus MC test_ folder, subscribes to `OPUS_MC_NEXTCLOUD_TEST_FEED` (default
     `https://kde.org/index.xml`) there, renames and moves them, stars and
     unreads one item and restores it, and deletes both, also when a check
     fails. Keep the variables in a file only you can read, outside the
     repository, and pass it with `docker run --env-file` or
     `set -a; . file; set +a`; never commit it. Use an app password you can
     revoke. On 2026-12-21 it passed read-only and with writes against Nextcloud
     34.0.7 with News 30.0.0-beta.2, leaving the account's folders, feeds, and
     starred count unchanged. `nextcloudnoteslivetest` takes the same
     variables: it reads the Notes settings, lists the notes without content,
     downloads one, and checks that unchanged notes come back pruned. With
     writes, it creates a note in an _Opus MC test_ category, changes it,
     checks that an update with the old ETag is refused, and deletes the note.
     On 2026-12-25 it passed read-only against the same server, whose Notes
     app offers API versions 0.2, 1.3, and 1.4. `nextclouddecklivetest` takes
     the same variables and only reads: it lists the boards, reads one board's
     stacks and cards, and maps each card to a task. It has not been run yet.
2. **Account:** Login Flow v2, the capability check, every available service
   selected for confirmation, adopting an existing News account, removal with
   revoke, and the optional second address.
3. **Calendar, tasks, and contacts:** configure the DAV resource for an account,
   then verify each workspace, recipient completion, offline edits, conflicts,
   and shared collections.
4. **Notes, news, and Deck:** Opus MC's Akonadi resources for the Notes,
   News, and Deck APIs are built. Verify API version negotiation, ETag and
   `lastModified` conflicts, read-state sync, and moving Deck cards between
   stacks against a real server.
5. **Local management:** status, cache control, server collection changes, and
   pause or resume.
6. **Available offline:** pull everything, then disconnect and create, edit, and
   delete items in each service. Reconnect and verify that pending changes sync
   in order, that server changes arrive, and that conflicts, rejected changes,
   restart while offline, and server-side deletions are handled.

Check missing apps, older app versions, read-only shares, expired credentials,
an offline server, switching between addresses, concurrent edits from the web
interface, and cancellation. Real-server and real-Plasma checks gate each
service's support claim. Nothing in this document has been verified.

## Related documentation

[Roadmap: M08 Integrations](../ROADMAP.md#m08-integrations) |
[Workspace and Plasma Activities](workspace-activities.md) |
[Global account manager](../development/feature-services.md#global-account-manager)
| [Plasma Impresario carryover](../parity/plasma-impresario.md#nextcloud) |
[Plasma Opus suite](../philosophy/design.md#plasma-opus-suite)

[companion plan]:
  https://github.com/mikepadiernos/plasma-opus/blob/b004bc035a306fc1443feb543b0d7e5c9fd06775/docs/integrations/nextcloud.md
[#36]: https://github.com/mikepadiernos/opus-mc/issues/36
[#182]: https://github.com/mikepadiernos/opus-mc/issues/182
[#189]: https://github.com/mikepadiernos/opus-mc/issues/189
[#455]: https://github.com/mikepadiernos/opus-mc/issues/455
