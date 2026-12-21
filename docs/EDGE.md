# Edge-case checklist

This checklist lists edge cases to test in `opus-mc`. Each item comes from a
limitation that the archived Plasma Impresario project recorded as a caveat. The
source issues are in [plasma-impresario][caveat-issues].

Impresario's limitations are not `opus-mc` limitations. Each item is a test
candidate until it has been run against this repository. Items are grouped by
topic, not by milestone.

> [!NOTE]
>
> Every item here is Planned. None has been run against `opus-mc`. Impresario
> ran its tests offscreen or in containers, not in a Plasma session, and that
> gap is still open here.

## How to use this file

- Pick one caveat, run its items against a current build, and record the command
  or test that covered each item in the pull request.
- An item that fails is a confirmed bug. Record it in `BUGS.md`, not here.
- An item that behaves as documented and is a real limit belongs in
  [CAVEATS.md](CAVEATS.md), not here.
- Check whether an item still applies before testing it. Some Impresario
  behavior was rebuilt or changed when the code was ported.

## Resolved upstream

These Impresario caveats were closed. Check whether the limit still applies
before testing it here.

- [#262](https://github.com/mikepadiernos/plasma-impresario/issues/262) Multiple
  accounts: background errors, removed-account cache and repeated certificate
  prompts.
- [#264](https://github.com/mikepadiernos/plasma-impresario/issues/264) Related
  messages and message details panels are limited to loaded, MIME-level data.
- [#444](https://github.com/mikepadiernos/plasma-impresario/issues/444) Load on
  demand: unavailable content is retried only on reconnect or Try Again.
- [#459](https://github.com/mikepadiernos/plasma-impresario/issues/459) Outgoing
  headers and Bcc.

## Mail

### #312 Mail operations

Source: [#312](https://github.com/mikepadiernos/plasma-impresario/issues/312).

#### Folders and destructive operations

- [ ] Special folders are found from SPECIAL-USE attributes or English names. A
  localized folder without an attribute is not recognized.
- [ ] Only the first name match of each special-folder kind is used.
- [ ] A configured archive folder overrides the server's `\Archive` folder. A
  changed archive name applies after reconnecting.
- [ ] Go to Folder lists only folders already loaded in the tree.
- [ ] Undo after a move is offered only when the server returns `COPYUID`.
  Without it, the notice offers to open the destination instead.
- [ ] Copies cannot be undone.
- [ ] Undo and Empty Trash/Junk may select another folder briefly, then return
  to the open folder.
- [ ] Counts in confirmations are checked against the synced folder. The Expunge
  count covers loaded messages only.
- [ ] Renaming a folder re-lists only that folder. Renaming the archive or Sent
  folder does not update those settings.

#### Quick actions

- [ ] Move To and Copy To share one recent-folder list. A failed operation and a
  deleted folder both stay in that list.
- [ ] Menus show full IMAP names, such as `INBOX.Lists.KDE`, not a path.

#### Filters, selection and feedback

- [ ] Filters are kept per account. The old global hide-read setting only seeds
  them.
- [ ] A thread is shown whole when any message in it matches.
- [ ] With a multi-message selection, only the current message stays visible
  after the other messages stop matching.
- [ ] On a large folder, Flagged and Unread filters hide messages until their
  flags load.
- [ ] "Showing X of Y": X includes the quick search, and Y is the server total.
- [ ] Bulk actions report their result when the command is sent, not when the
  server confirms it.
- [ ] After removal, the next selection is chosen heuristically when the server
  expunges only some messages. Rows hidden by filters or collapsed threads are
  not considered.
- [ ] The reader keeps the old message when the list becomes empty.
- [ ] A failed mark-as-read from the reader is not reported.
- [ ] The `?` shortcut depends on the keyboard layout. The shortcut overview can
  list stale shortcuts for windows not yet opened.

#### Power-user workflows and views

- [ ] Select Similar and Show Related use loaded envelopes only.
- [ ] Mailing-list matches use `List-Post`, because the message model exposes no
  `List-Id`.
- [ ] While the dense layout is on, its density and hidden panels persist after
  a restart.
- [ ] The default sort and threading for new folders come from the message list
  header's state.
- [ ] Group By has not been tested against a live server.
- [ ] A folder's saved position is restored only after its message UIDs load.

#### Message rows

- [ ] Two-line rows show no preview text.
- [ ] There are no contact photos. Show Sender Initials draws a badge from the
  sender's name.
- [ ] In the Unified Inbox, Two Lines names each message's account. Columns show
  it only in the row tooltip.
- [ ] All rows share one height, so date group headings are as tall as a
  two-line row.
- [ ] In Two Lines, the column header is hidden, so the column chooser and
  click-to-sort are unavailable.

#### Folder sync and triage

- [ ] Check for New Mail re-asks each online account for known counts and
  resynchronizes the open folder. It does not list new folders or download
  closed folders.
- [ ] Accounts refresh every five minutes, or immediately in the open folder
  when the server supports IDLE.
- [ ] Account headers show only the INBOX unread count.
- [ ] Go to Next Unread Folder skips folders whose count has not arrived, so the
  first use after connecting may skip some.

#### Unified Inbox

- [ ] The Unified Inbox lists the INBOX of each included account only.
- [ ] It has no threads, Group By, drag and drop, quick search or Show Related.
- [ ] Sorting happens on the client, not on the server.
- [ ] Moving or copying messages of several accounts at once is refused.
- [ ] Notifications about different accounts replace each other.
- [ ] An account added while the Unified Inbox is shown appears only after the
  Unified Inbox is turned off and on again.
- [ ] Offline accounts still list cached messages, and the status line names
  them.

### #445 Reader action bar

Source: [#445](https://github.com/mikepadiernos/plasma-impresario/issues/445).

The Impresario caveat only points to a section of its `CAVEATS.md` and lists no
edge cases here. Read that section before adding items.

### #449 Conversations

Source: [#449](https://github.com/mikepadiernos/plasma-impresario/issues/449).

- [ ] A quick search or Show Related in a threaded list threads only the
  matching messages. Non-matching replies are not shown with their thread.
- [ ] In a flat list, a conversation is built only from messages loaded in the
  current folder. A common subject can join unrelated mail.
- [ ] Next and Previous in Conversation do nothing in the Unified Inbox.

### #450 Composing and sending

Source: [#450](https://github.com/mikepadiernos/plasma-impresario/issues/450).

- [ ] The Sent copy is stored before the outgoing server is asked, so every
  refused attempt leaves another copy in Sent.
- [ ] Sending a forward before the original has downloaded is refused with "some
  parts are not available", and works once it arrives.
- [ ] Forward attaches the original message. There is no inline forward.
- [ ] Drafts do not keep attachments.
- [ ] Delivery through a real SMTP server has only offscreen coverage.

### #454 Search

Source: [#454](https://github.com/mikepadiernos/plasma-impresario/issues/454).

#### Dates and headers

- [ ] A date range compares the calendar day in each message's Date header, in
  the sender's time zone. A message near midnight in another zone can fall
  outside the range its listed date is inside.
- [ ] A message with a wrong or missing Date header is handled consistently by
  the server and the client.
- [ ] `has:attachment` finds only `multipart/mixed` top-level messages. It
  misses attachments inside signed, encrypted or `multipart/related` messages.

#### Searching several places

- [ ] A search of several folders selects each folder in turn on the account's
  own connection. The shown folder is selected again afterwards.
- [ ] An account that is not shown stays on the last folder it searched.
- [ ] A broad search of many large folders waits for each folder's headers.
- [ ] Results show the full mailbox name, such as `Archive/2024`.
- [ ] Selected Folders lists only folders the sidebar has loaded.
- [ ] Retry after a rejected password reports the failure again. It does not ask
  for a new password.
- [ ] A stopped search cannot be resumed.

#### Query syntax

- [ ] The check before sending knows only the common extension keys. Other keys
  go to the server, and its answer is shown.
- [ ] Dovecot accepts `FUZZY` without advertising `SEARCH=FUZZY`, so a raw
  `FUZZY` query is explained as unsupported there.
- [ ] Words without quotes must each match separately.
- [ ] Text before a colon is read as a field name, so a web address or
  `name:value` text must be quoted.
- [ ] Field names and operators are English in every language.
- [ ] A nested or negated query cannot be opened in the search builder. A raw
  `:=` query is replaced and shown read-only.
- [ ] A builder value with spaces is searched as a phrase.
- [ ] `list:` matches part of a `List-Id` or `List-Post`, so overlapping list
  IDs can match each other's messages.

#### Search builder and history

- [ ] Clear All restores the selection only in a single folder. Not in the
  Unified Inbox, and not for a result opened in another folder during a search
  of several places.
- [ ] Filters left on from an earlier session have no position to return to.
- [ ] Folder suggestions cover only the shown account's folders the sidebar has
  listed. Choosing one replaces the Search In places.
- [ ] Contact suggestions come only from the address book plugin, and complete a
  plain word as `from:`.
- [ ] Tag suggestions cover only favorite tags.
- [ ] Saved-search runs, Show Related, field filters, and date or place changes
  are not kept in history.
- [ ] The Up/Down history of the search field is replaced by the suggestion
  list. The two options apply to every profile; history is per profile.

#### Saved searches

- [ ] A virtual folder's counts are only as fresh as its last run.
- [ ] A search of several places keeps its counts only when every folder was
  searched.
- [ ] A search saved for the shown folder runs in whatever folder its account
  shows.
- [ ] A chosen folder is reported missing only after its account's folders, down
  to the parent, were listed this session. Until then the search fails when it
  runs.
- [ ] Choosing a folder, switching accounts or opening another saved search ends
  an edit without saving it or asking.
- [ ] Moving a search to another account forgets its counts. It is refused while
  that account has a search of the same name.

#### Offline search index

- [ ] The index answers offline searches, and online searches of several places
  or the Unified Inbox, from the offline cache.
- [ ] Search Server adds the server's results by hand.
- [ ] A folder renumbered on the server has its indexed matches dropped.
- [ ] Terms shorter than three characters fold ASCII case only.
- [ ] Message text is cut at 512K characters per message.
- [ ] Attached messages are indexed by name. Attached files are indexed by name,
  and by text only when the account opts in, within a size limit.
- [ ] Decrypted text is indexed only for messages opened and decrypted in the
  reader. Inline PGP stays encrypted in the index.
- [ ] The index is not encrypted, and deleting it does not overwrite the freed
  space.
- [ ] Excluded folders are searched online only, with Search Server.
- [ ] Flags are as of the last sync. Keys the index does not keep, such as
  `FUZZY`, fail with an explanation.
- [ ] Download Message Text for Offline Search fetches only the main text part
  of messages the index already holds.
- [ ] Offline Search Index shows only the shown account and its cached folders.
  A folder is Partly indexed while some cached messages have no headers yet.
- [ ] Pausing mid-update leaves the folder unconfirmed until a later update
  finishes it.

#### Results and facets

- [ ] Snippets appear only in rows of several lines, and make every row three
  lines tall during a search.
- [ ] Snippets use only downloaded text parts, never attachment text.
- [ ] Relevance does not score body text. Descending puts the best matches last.
- [ ] The relevance choice is remembered across searches.
- [ ] Facets narrow only loaded results. A message without loaded headers has no
  sender, date or attachments, so such a facet hides it.
- [ ] Facet counts are taken when the menu opens, reset when the search or list
  changes, and are not kept with saved searches.
- [ ] Mailing Lists offers only the lists of loaded messages.
- [ ] The header cache is emptied once by this change.
- [ ] List actions open a message or web page rather than unsubscribing in one
  click.

#### Panels, keyboard and other search paths

- [ ] While a result outside the shown folder is open, the message list keeps
  its own selection. Its actions apply to that selection.
- [ ] Mailbox > Sorting does not sort the Search Results panel.
- [ ] The quick search stays above the message list until its designed header
  exists. From an embedded panel, Ctrl+F moves to the quick search.
- [ ] Finding saved files reads File Search's settings, not its index. Recently
  saved files may not be found yet, and exclude filters are not checked.
- [ ] Opening by Message-ID ignores the Content-ID part of a `mid:` URL and
  opens the first of several copies.
- [ ] Opening by Message-ID searches every folder of every online account in
  turn. Offline accounts are skipped, and a stale index entry opens its folder
  without saying why.
- [ ] The query syntax is shared with Plasma Opus by convention only. `-` before
  a parenthesis negates a group here but is a plain minus there.
- [ ] `size` needs a comparison and stops at 4 GB. File fields such as `name:`
  are refused. `Content:` or `Tags:` followed by a space is read as an empty
  field.

### #491 Mail rules

Source: [#491](https://github.com/mikepadiernos/plasma-impresario/issues/491).

- [ ] An account that is not shown keeps its INBOX open for rules.
- [ ] The shown account's INBOX and other folders are checked only while open in
  the window, or when reopened.
- [ ] Mail that arrives while closed is checked when the folder is next opened,
  if it is unread and newer than the last check.
- [ ] Only IMAP accounts are covered. POP3 and JMAP accounts are not watched.
- [ ] Rules can check senders, recipients, subject, attachments, folder, tags
  and junk. Message text, dates and sizes cannot be checked on arrival.
- [ ] A preview and Apply Now look only at the shown folder's loaded messages.
- [ ] A rule made from a search keeps the search text only. Other search fields
  are dropped.
- [ ] Body text, dates, sizes, message states and nested groups make a search
  unusable for a rule.
- [ ] A rule made from a search is previewed when added, which counts as its
  review. A moving rule made that way runs on its own once saved.

### #497 Mail tabs

Source: [#497](https://github.com/mikepadiernos/plasma-impresario/issues/497).

- [ ] Subjects are not written to the state file. A restored message tab shows
  its folder name until the message opens again.
- [ ] A vertical tab bar in the header or footer aligns left and is as tall as
  its tabs.
- [ ] Ctrl+Tab and Ctrl+Shift+Tab are added to Next Tab and Previous Tab at
  start. After those shortcuts are changed, the extra keys are gone until the
  next start.

### #505 Read state and unread counts

Source: [#505](https://github.com/mikepadiernos/plasma-impresario/issues/505).

- [ ] A read, unread or flag change appears only after the server answers.
  Folder, sidebar, Unified Inbox and task manager counts change at the same
  time.
- [ ] On a slow connection the change appears late.
- [ ] A change cut off by a lost connection is not replayed after reconnecting.
  It stays in the activity log with Retry.
- [ ] Read and flag actions are disabled while offline.
- [ ] Consistency across two accounts, overlapping changes from other clients,
  expunges and arrivals has been tested only against fake IMAP servers. Run it
  against several real servers at once.

### #508 Persistent outbox

Source: [#508](https://github.com/mikepadiernos/plasma-impresario/issues/508).

- [ ] A message sent from the outbox does not set `\Answered` or `$Forwarded` on
  the message it replies to or forwards.
- [ ] The outbox never asks for a password. With no stored password, or an IMAP
  password not yet known, the attempt fails and is retried later.
- [ ] A message refused by the server returns as a draft without attachments.
- [ ] Only SMTP 5xx replies other than 530 count as permanent. JMAP and sendmail
  errors retry with growing delay, up to 30 minutes, even when retrying cannot
  help.
- [ ] Accounts that send through the IMAP SENDMAIL extension cannot queue
  messages. An offline send fails with no Send Later.
- [ ] A message interrupted during sending, or with no server answer, waits as
  Interrupted until sent again or moved to drafts.
- [ ] A message whose attachments are still on the server cannot be queued while
  offline.

### #509 Background header loading

Source: [#509](https://github.com/mikepadiernos/plasma-impresario/issues/509).

- [ ] Only the open folder in each account is filled. Other folders load headers
  when opened or scrolled.
- [ ] Loading waits while the network is set to expensive and stops when the
  account goes offline.
- [ ] Expensive to online resumes where it left off. Offline to online starts
  again once the folder syncs.
- [ ] At most 5,000 headers are fetched per folder sync. Cached headers do not
  count toward the limit. Older messages load when scrolled into view.
- [ ] "Recent" means the server's `SINCE` search, which uses INTERNALDATE, not
  the Date header. Imported or moved messages count as recent.
- [ ] A message the server omits stays loading until the next folder sync.
  Neither the loader nor scrolling asks for it twice.
- [ ] There is no setting to turn it off or change the limit, and no progress is
  shown.

## Accounts and providers

### #362 OAuth sign-in

Source: [#362](https://github.com/mikepadiernos/plasma-impresario/issues/362).

- [ ] Signing in is available only from Account Settings, IMAP. A missing or
  revoked grant takes the account offline with a message. The browser is not
  reopened automatically.
- [ ] OAuth is refused with the cleartext password backend.
- [ ] Microsoft accounts use the `common` tenant only. There is no tenant
  setting.
- [ ] No client ID is built in unless one is set at build time. The optional
  client secret is stored unencrypted in the account's settings file.
- [ ] Signing out or removing the account deletes the local grant but does not
  revoke it at the provider.
- [ ] SMTP requests a fresh token for every send. IMAP and SMTP refresh
  independently, so a provider that rotates refresh tokens can fail one of them
  until the next sign-in.
- [ ] The provider fields are on the IMAP page only. SMTP reuses them.
- [ ] Cancelling Account Settings after signing in leaves a grant for a client
  ID that was not saved.
- [ ] A server that advertises `LOGINDISABLED` still requires STARTTLS before
  OAuth.

### #466 Server settings discovery

Source: [#466](https://github.com/mikepadiernos/plasma-impresario/issues/466).

- [ ] The autoconfig request sends the full address to `autoconfig.<domain>`.
  The ISPDB request sends only the domain.
- [ ] With MX-based ISPDB lookups, the provider domain is the last two labels of
  the MX host. This fails for suffixes such as `co.uk`, and falls back to
  guessed host names.
- [ ] DNS replies count as signed only when the resolver sets the
  authenticated-data bit. Most resolvers do not validate, so SRV or MX servers
  outside the mail domain usually need confirmation.
- [ ] Servers without encryption are ignored. Single-label domains such as
  `localhost` are rejected.
- [ ] Guessed host names are probed only by TCP or TLS. The IMAP or SMTP
  greeting and STARTTLS are not checked, and a server with a certificate error
  still counts as reachable.
- [ ] Only nine providers are built in. The Apple help link has not been
  checked.
- [ ] Cancelling the account settings that open after Add Account keeps the
  account and the settings found.
- [ ] Settings are found only when adding an account, not for an existing one.

### #473 Provider setup and Gmail behavior

Source: [#473](https://github.com/mikepadiernos/plasma-impresario/issues/473).

- [ ] The provider guide has not been tried with real provider accounts. Tests
  use a fake network and local Dovecot servers.
- [ ] On Gmail, Archive moves messages to a folder named `Archive`, which
  becomes a new label, unless Archive Folder Name is set. `All Mail` is not
  used.
- [ ] Gmail keeps a copy of each message sent through its SMTP server, so Save
  Outgoing Mail (on by default) uploads each message again.
- [ ] Gmail labels appear as folders. A message with several labels appears in
  each. Removing it from one removes only that label.
- [ ] Only Google and Microsoft offer OAuth. Yahoo, iCloud and AOL need app
  passwords.
- [ ] POP3 and JMAP accounts cannot connect yet.

### #478 POP3 accounts

Source: [#478](https://github.com/mikepadiernos/plasma-impresario/issues/478).

- [ ] Mail removed from the server exists only locally. Removing the account
  deletes it, and nothing backs it up.
- [ ] The window shows a single inbox. Folder management, move, archive, junk
  and tags are hidden.
- [ ] POP3 has no offline search index. In-window search works on the local
  store, but Plasma Search and the widgets do not cover these accounts.
- [ ] SMTP cannot reuse the POP3 password or sign in with OAuth. No sent copy is
  kept.
- [ ] Sign-in uses USER and PASS, or AUTH PLAIN when offered. APOP and other
  SASL mechanisms are not used.
- [ ] A certificate the system does not trust is offered only when the check was
  asked for, not during background checks.
- [ ] A password typed at the prompt is kept for the session only.
- [ ] Tests ran against Dovecot in the development container, not real
  providers.

### #488 JMAP accounts

Source: [#488](https://github.com/mikepadiernos/plasma-impresario/issues/488).

- [ ] There is no push. New mail arrives when the account opens, its folders
  reload, at the chosen interval, or after a local change or send.
- [ ] Local changes made during a sync reach the server with the next sync.
- [ ] Messages download one at a time, so the first sync of a large mailbox is
  slow.
- [ ] Folders that existed locally before the first sync, with no server match,
  stay local. Moving a message into one removes it from the server.
- [ ] Renaming a special folder (Inbox, Sent, Drafts, Trash, Junk, Archive) is
  undone at the next sync.
- [ ] A `/` in a server mailbox name becomes `_` locally.
- [ ] JMAP has no offline search index. Plasma Search and the widgets do not
  cover these accounts.
- [ ] Sending through JMAP needs a sending identity on the server for the
  sender's address.
- [ ] An untrusted certificate is offered for trust only when a sync was asked
  for, not in background checks. A typed password is kept for the session only.
- [ ] Tests ran against Stalwart in the development container, not Fastmail or
  other hosted providers.

## Security and privacy

### #442 Message security

Source: [#442](https://github.com/mikepadiernos/plasma-impresario/issues/442).

- [ ] PGP/MIME and S/MIME are verified and decrypted through GpgME.
- [ ] Inline PGP (`-----BEGIN PGP SIGNED MESSAGE-----` or `-----BEGIN PGP
  MESSAGE-----` in the body) is not processed. The armor shows as plain text.
- [ ] The details panel labels inline PGP at the start of a line in loaded,
  non-attachment `text/plain` parts. It does not download parts to look for it.
- [ ] The panel reports only the outermost signature and encryption.
- [ ] Signatures inside an attached `message/rfc822`, or in a later signed part,
  are shown in the reader only.

### #443 Reading privacy

Source: [#443](https://github.com/mikepadiernos/plasma-impresario/issues/443).

- [ ] Link warnings are heuristics. The reader asks before opening http or https
  links whose text is a web address on another site, whose address has a user
  name before the host, whose host is an IP address, or whose host has punycode
  labels.
- [ ] Sites are compared by name only, without the public suffix list. A
  subdomain counts as its parent's site.
- [ ] Links whose text is not an address, such as "Sign in", never warn. Their
  target shows only in the hover tooltip.
- [ ] Newsletters that route links through a tracking server warn on every link.
- [ ] Remote content consent is all or nothing for the open message. It is not
  remembered, and there is no per-sender or per-server allow list.
- [ ] The bar lists servers of requests tried so far. Content requested later,
  such as from a style rule after a resize, adds its server when requested.

### #458 Local data and opened attachments

Source: [#458](https://github.com/mikepadiernos/plasma-impresario/issues/458).

- [ ] The cache, including the offline search index and any decrypted text, is
  not encrypted by the application. Removed files are not overwritten.
- [ ] Existing caches are tightened once at each start. Files SQLite creates in
  between can be readable by others until the next start.
- [ ] A copy of an opened attachment is kept for a day. A copy still open after
  a day is removed while in use, and files the other application writes beside
  it are removed too.
- [ ] Opened copies are read-only. An application that edits an opened
  attachment must save elsewhere.
- [ ] Drafts saved with Save Draft and attachments saved with Save Attachment
  are not tightened.

### #474 Junk verdicts and attachment safety

Source: [#474](https://github.com/mikepadiernos/plasma-impresario/issues/474).

- [ ] The junk verdict comes only from IMAP keywords (`$Junk` or `Junk`,
  overridden by `$NotJunk`, `NotJunk` or `NonJunk`). `X-Spam-Status` is not
  read, so mail the server files into Junk without a keyword is not marked.
- [ ] Mark as Junk and Not Junk change keywords only. Neither moves the message.
- [ ] No virus scanner is connected. Every attachment reads "not scanned". The
  clean, infected, failed and unavailable texts exist but are unused until the
  ClamAV hook.
- [ ] Only Open asks first. Saving or dragging an attachment of junk mail does
  not.
- [ ] With column rows, the junk mark replaces the replied and forwarded icon in
  the subject column.
- [ ] Closing the reader's junk banner hides it until another message is shown.

### #475 External services and outbound calls

Source: [#475](https://github.com/mikepadiernos/plasma-impresario/issues/475).

- [ ] The outbound-call check works per file and by known calls. A new outbound
  call in an already listed file passes without a register change.
- [ ] Calls made through other means, such as QML `XMLHttpRequest` or sockets
  opened by a library, are not found.
- [ ] GnuPG's configuration is not changed by the application. With
  `auto-key-retrieve` in `gpg.conf`, verifying a signature can fetch the key
  from a key server.
- [ ] The IMAP `ID` command and `User-Agent` include version and OS by default.
- [ ] An allowed remote image still tells its server the time and the reader's
  network address.
- [ ] Nothing has been checked in a Plasma session: notifications, Plasma Search
  and portals.

## Desktop integration

### #457 Background running and login start

Source: [#457](https://github.com/mikepadiernos/plasma-impresario/issues/457).

- [ ] Closing the window quits unless Run in the background is on, even when the
  tray icon is shown.
- [ ] The close notice reuses the earlier "don't show again" choice, so a user
  who dismissed the old tray notice is not told the application keeps running.
- [ ] With the tray icon off, a window closed while running in the background
  reopens from the launcher. Nothing on screen shows the app is still running.
- [ ] Run in the background and Start after login apply to every profile. The
  autostart entry starts the profile it was turned on from. Turning it on from
  another profile replaces it.
- [ ] In Flatpak or Snap, Start after login asks the XDG Background portal. The
  option is saved once the request is sent, so a refusal warns but leaves the
  option checked.
- [ ] `--background`, the tray icon in a hidden start, and autostart at login
  are not checked in a Plasma session.

### #460 Saved files in the file manager

Source: [#460](https://github.com/mikepadiernos/plasma-impresario/issues/460).

- [ ] The Show in Folder notice appears only in the main window's notice bar.
  Attachments saved from a message in its own window offer no Show in Folder.
- [ ] Without `org.freedesktop.FileManager1`, KIO opens the folder in the
  default application, which may not select the file.
- [ ] Not checked with Dolphin or Plasma Opus in a Plasma session. Tests replace
  the file manager.
- [ ] A later notice in the same bar, such as a download error, replaces the
  offer.

### #461 Files handed over by file managers

Source: [#461](https://github.com/mikepadiernos/plasma-impresario/issues/461).

- [ ] Not checked with the XDG Email portal, Dolphin or Plasma Opus in a Plasma
  session. Tests build URLs the way KDE's email launcher does.
- [ ] Hidden files, files in hidden folders, and `/proc`, `/sys`, `/dev`,
  `/etc`, `/boot` and `/root` are refused by a fixed list the user cannot
  change.
- [ ] Files named with `--attach` only need to be readable regular files.
- [ ] Remote files are covered in #462.
- [ ] Handed-over files must be attached again after reopening a draft or
  recovering an unsent message.

### #462 Files fetched from other computers

Source: [#462](https://github.com/mikepadiernos/plasma-impresario/issues/462).

- [ ] Only HTTP is tested, against a loopback server. SFTP, SMB and WebDAV are
  untested, as the development image has no KIO workers for them.
- [ ] Not checked in a Plasma session: KDE's file dialog browsing remote places
  from Attach, drags from Dolphin or Plasma Opus, and KIO password prompts.
- [ ] Fetched files are not kept by a draft and must be attached again.
- [ ] Files fetch one at a time, with no size limit or warning before a large
  file is fetched.
- [ ] Web links dragged into the message text stay links. They attach only when
  dropped on the attachment list or chosen with Attach.

### #463 Plasma Search mail

Source: [#463](https://github.com/mikepadiernos/plasma-impresario/issues/463).

- [ ] Results appear only while the application runs. KRunner does not start it.
- [ ] Only the default profile answers. A profile started with `--profile` is
  not asked.
- [ ] Matching uses subject and sender only. Words shorter than three characters
  are ignored, and accounts without an offline index are never searched.
- [ ] KRunner lists the plugin as enabled but returns nothing until Settings >
  General > Show indexed mail in Plasma Search is on.
- [ ] Not checked with KRunner or in a Plasma session: the KF6 desktop-file
  keys, the second line (`subtext`), and whether the window comes forward on
  Wayland.

### #467 Window activation for requests

Source: [#467](https://github.com/mikepadiernos/plasma-impresario/issues/467).

- [ ] Automated tests run on Qt's offscreen platform, where no activation token
  is applied. Check on Wayland and X11.
- [ ] On first launch, the token goes to the first window Qt activates. For a
  `mailto:` launch, that is probably the main window, so the composer may only
  be marked as wanting attention.
- [ ] The address book window (`--addressbook`) does not take a token.
- [ ] The tray icon relies on Qt to pass the click's token. Not checked.
- [ ] On X11 the startup notification is not ended, so launch feedback can
  linger until it times out.
- [ ] Handing a token from a second launch over the session bus, and the token
  of a notification's Open Account, have no automated test.
- [ ] Plasma Search hands its token only to the default profile.
- [ ] A token unused for 20 seconds (for example during account setup) is
  dropped. Plasma may then only mark the window as wanting attention.

### #468 Saving unsent messages at session end

Source: [#468](https://github.com/mikepadiernos/plasma-impresario/issues/468).

- [ ] The test saves directly. Neither the X11 session manager's request nor
  SIGTERM is exercised.
- [ ] On Wayland, if Plasma closes windows before ending the process, a composer
  with changes asks Save Draft? and can hold up logout.
- [ ] Attachments are not saved with drafts, so a recovered message is missing
  them.
- [ ] A message opened from a saved draft is written back to that draft. It does
  not reopen at the next start, and opens through Edit Draft.
- [ ] A message still being sent at session end is saved as a draft, so it can
  reopen even if the server accepted it.
- [ ] Only composers come back. Other state comes from settings, not Plasma's
  session restore.

### #470 Portal file chooser

Source: [#470](https://github.com/mikepadiernos/plasma-impresario/issues/470).

- [ ] Not tried in a Plasma session or with Plasma Opus. Tests use a fake portal
  on a private D-Bus connection.
- [ ] On Wayland, handing the window to the portal needs KDE Frameworks 6.28 or
  later. Without it the dialog may not stay over the app window.
- [ ] Only the window that asked is disabled while the portal dialog is open.
- [ ] Save dialogs (attachments and messages) still use the KDE dialog directly.
- [ ] The portal returns local files. Remote locations work only when the
  desktop exposes them as local paths, such as through kio-fuse.
- [ ] If the portal says it cannot show a dialog, the KDE dialog appears, so the
  user may see two dialogs.

### #471 Unread count on the task manager

Source: [#471](https://github.com/mikepadiernos/plasma-impresario/issues/471).

- [ ] Not tried in a Plasma session. Tests receive the signal over a private
  D-Bus connection.
- [ ] Only each account's INBOX is counted. The tray icon counts the watched
  folders of the current account, so the two numbers can differ.
- [ ] Offline or not-yet-connected accounts add nothing until their count is
  known, so the number can grow after start.
- [ ] Plasma matches the signal to an installed desktop entry. A build run
  without installing shows no count.
- [ ] The count is not split by account and does not show errors.

### #476 System sleep and account notifications

Source: [#476](https://github.com/mikepadiernos/plasma-impresario/issues/476).

- [ ] No logind sleep-delay inhibitor is taken, so IMAP LOGOUT may not reach the
  server before sleep. The server then drops the connection on its own timeout.
- [ ] Without logind or a system bus (systems without systemd), sleep is not
  noticed. Connections recover through timeouts and the normal reconnect.
- [ ] Account notifications close when the application quits.
- [ ] KDE Online Accounts is not used. Accounts are not shared with the system
  or other applications.
- [ ] Nothing has been checked in a Plasma session.

### #477 Plasma widgets

Source: [#477](https://github.com/mikepadiernos/plasma-impresario/issues/477).

- [ ] The Mail Status and Mail Ticker widgets have not been loaded in a Plasma
  session. Only their shared views and D-Bus client are tested, outside Plasma.
- [ ] Senders and subjects come only from accounts with an offline index, and
  follow its last pass. A message read elsewhere can stay in the ticker.
- [ ] Unread counts cover each account's INBOX only.
- [ ] The application is found under its legacy D-Bus name,
  `net.flaska.trojita`.
- [ ] With the application not running, the widgets have no data. The status
  widget keeps the last counts, marked as out of date.
- [ ] The ticker shows either unread messages or per-account counts, not both.

### #492 New-mail notifications and activity

Source: [#492](https://github.com/mikepadiernos/plasma-impresario/issues/492).

- [ ] An account that is not shown is announced from its INBOX as mail arrives.
  Other folders are announced from unread counts, checked every two minutes, so
  they give a count rather than senders and subjects.
- [ ] Mail a rule moves to another folder is announced by count.
- [ ] Mail that arrived while closed is announced only if it is unread and
  arrived after the folder's last check, less ten minutes.
- [ ] POP3 and JMAP accounts are not announced. Their connection state is still
  listed in the activity log.
- [ ] Notification decisions are tested without a desktop. The notification
  itself is untried in a Plasma session.

## Integrations

### #464 Contacts from the address book

Source: [#464](https://github.com/mikepadiernos/plasma-impresario/issues/464).

- [ ] The Akonadi address book plugin has been compiled but not run against an
  Akonadi server.
- [ ] The default abook address book has no organization field. It reads only
  photos kept as local files.
- [ ] Photos come only from the address book. Nothing is fetched from a URL,
  Gravatar or a server.
- [ ] Not checked in a Plasma session: photo size, theme icons, and how Akonadi
  dialogs are parented on Wayland.

### #465 My Day calendars and follow-up mail

Source: [#465](https://github.com/mikepadiernos/plasma-impresario/issues/465).

- [ ] The Akonadi calendar source is compiled but not run against an Akonadi
  server.
- [ ] Every calendar Akonadi offers is shown. The calendar selection in
  KOrganizer or Merkuro is not followed.
- [ ] Multi-day events show only if they started in the last 14 days.
- [ ] Follow-up mail comes from each account's local index and the shown folder
  only, newest first, up to 50 messages.
- [ ] The follow-up keyword is `$TODO`, which other clients may not set.
- [ ] Open in Calendar starts KOrganizer or Merkuro but does not select the
  event or task.
- [ ] Opening a follow-up message from another folder may stop a search across
  folders in progress.
- [ ] Join accepts only `https`, `http`, `sip`, `sips` and `tel` links.

### #499 Messages to calendar and notes

Source: [#499](https://github.com/mikepadiernos/plasma-impresario/issues/499).

- [ ] The notes folder is chosen in settings. It is not read from Marknote's
  configuration.
- [ ] Encrypted messages are saved without their text, as subject, sender and
  date only.
- [ ] The event file is written to the cache and removed after a day.
- [ ] The actions use the message open in the reader, not a multi-message
  selection.
- [ ] The hand-off is tested offscreen. The calendar application and Marknote
  are not exercised in a Plasma session.

### #515 Nextcloud files and share links

Source: [#515](https://github.com/mikepadiernos/plasma-impresario/issues/515).

- [ ] Without a connection, browsing, attaching from Nextcloud, saving
  attachments and Insert Links fail with "The Nextcloud server could not be
  reached". The send confirmation still lists each link but says its shares
  could not be checked.
- [ ] Transfers hold the whole file in memory and are kept only while the window
  that started them is open. Activity entries, including Retry, are lost on
  quit.
- [ ] Insert Links uses a file's existing public link. It does not create one.
- [ ] Only public `/s/` links are recognized in a message. Links of other users
  or servers show as not the user's own.
- [ ] The KDE Online Accounts backend (`WITH_KACCOUNTS`) is compile-verified
  only. Its user ID comes from the WebDAV storage path, or else the login name,
  which fails when the two differ.
- [ ] Tested against Nextcloud 34.0.6 in the development container, not hosted
  providers or a Plasma session.

## Settings and appearance

### #472 Accessibility and theming parity

Source: [#472](https://github.com/mikepadiernos/plasma-impresario/issues/472).

- [ ] Nothing has been tried with a screen reader such as Orca. Tests use Qt's
  accessibility interfaces offscreen.
- [ ] High-contrast schemes, scaled displays and right-to-left layouts are not
  checked.
- [ ] There is no `.po` catalog for the `plasma-impresario` domain yet.
- [ ] Icons at 24 pixels or less prefer `-symbolic` variants by name only. Icons
  built elsewhere stay full color.
- [ ] The protocol log inserts each source label without HTML escaping.

### #496 Settings and workspaces

Source: [#496](https://github.com/mikepadiernos/plasma-impresario/issues/496).

- [ ] Without the Activity Manager, the activity list is empty, workspaces do
  not follow activities, and the Workspaces group says why.
- [ ] A workspace covers accounts, a notes folder and an activity. Contacts and
  address books are shared by every workspace.
- [ ] Turning the offline index on or off takes effect when the account next
  connects.
- [ ] An account's Folder shown first opens when the window switches to the
  account, not at application start.
- [ ] The Activity Manager and a Plasma session are not exercised.

### #498 Vim mode and shared shortcuts

Source: [#498](https://github.com/mikepadiernos/plasma-impresario/issues/498).

- [ ] In the HTML message reader, Vim mode cannot tell whether an editable
  element has focus, so keys there are taken as commands.
- [ ] Vim bindings are kept in the Keyboard settings group, not as window
  actions. The shortcut settings do not list them.
- [ ] Pending keys and the Vim indicator show only in the status bar.
- [ ] Vim mode has been tested offscreen with simulated keys, not in a Plasma
  session.

### #502 Themes and appearance

Source: [#502](https://github.com/mikepadiernos/plasma-impresario/issues/502).

- [ ] Translucency is set before a window is created. Turning window opacity or
  blur on or off applies when the window next opens. Opacity and blur strength
  change live.
- [ ] The appearance options are drawn by a proxy around the widget style chosen
  at startup. Changing the widget style while running drops the proxy until the
  next start.
- [ ] Buttons, combo boxes and scroll bars keep the widget style's own corner
  radius.
- [ ] Message cards appear only in the two-line layout, with no hover quick
  actions. The single-line layout keeps rows.
- [ ] When a workspace overrides the message list style, choosing Cards or Rows
  from the menu is replaced by the workspace's choice on the next apply.
- [ ] Workspace appearance overrides come from saved global values, not an
  unapplied preview.
- [ ] The reader column's tint covers embedded panels placed in it.
- [ ] Unified-inbox columns in the single-line layout show no account color dot.
- [ ] With the style's own tab shape, the None indicator cannot hide the
  selected tab marking, and Line is drawn by the style.
- [ ] A symbolic tray icon shows no unread count. The count is only in its
  tooltip.
- [ ] Appearance has been tested offscreen at 200% scale. Breeze, KWin blur and
  high-contrast schemes are not tried in a Plasma session.

### #503 Project naming and compatibility

Source: [#503](https://github.com/mikepadiernos/plasma-impresario/issues/503).

- [ ] Some Trojita names stay on purpose: the settings location, the
  `bin/trojita` launcher, the desktop file, plugin targets and
  `trojita_plugins`. Check that existing installs still start and read their
  settings.
- [ ] `x-trojita` MIME types, plugin interface IDs, `x-trojita-*` cache keys and
  URL schemes, and the `trojita_qt` catalog still work.
- [ ] `TROJITA_PROFILE` is still read when `PLASMA_IMPRESARIO_PROFILE` is not
  set.
- [ ] NSIS installer file names and license headers keep historical names.

### #564 Followed Plasma Opus theme file

Source: [#564](https://github.com/mikepadiernos/plasma-impresario/issues/564).

- [ ] A file missing when chosen is not picked up when created later. It is
  followed only after the user chooses it again or the app restarts.
- [ ] A deleted file keeps the current appearance. If recreated, it is not
  followed until Stop Following and Follow Plasma Opus File are used again.
- [ ] Choosing the same path while it is followed does nothing.
- [ ] Atomic saves (write a temporary file, then rename) are followed, because
  the path is added back to the watcher after each change.

## Quality and release

### #506 Performance and resource use

Source: [#506](https://github.com/mikepadiernos/plasma-impresario/issues/506).

- [ ] Removing many messages one `EXPUNGE` at a time (no QRESYNC) keeps the
  window responsive. Removing 10,000 of 50,000 messages takes about 0.8 s, and
  40,000 of 200,000 takes about 14 s.
- [ ] Removal reported as one `VANISHED` range (QRESYNC) blocks the window
  throughout: about 0.5 s for 10,000 of 50,000, and 8 s for 40,000 of 200,000.
- [ ] The Unread quick filter blocks the window about 1.2 s on a 200,000-message
  folder, and about 0.1 s at 50,000.
- [ ] Each synced message costs about 0.9 KiB before headers load.
- [ ] An opened attachment is held in memory at about 2.3 times its decoded
  size.
- [ ] These numbers came from fake IMAP servers in a Debug build in a Linux
  container, not real servers or a Plasma session.

### #507 ThreadSanitizer is not run

Source: [#507](https://github.com/mikepadiernos/plasma-impresario/issues/507).

- [ ] ThreadSanitizer has not been run. Tests run clean under AddressSanitizer,
  LeakSanitizer and UndefinedBehaviorSanitizer (#481).
- [ ] Data races in GpgME verification and decryption, and in startup cache
  maintenance, are not checked.
- [ ] The dev container's Fedora Qt is not built with TSan, and the image has no
  `libtsan`.

### #511 Release gate

Source: [#511](https://github.com/mikepadiernos/plasma-impresario/issues/511).

- [ ] The release gate (#482) is a script run by hand. It is not run on pull
  requests or pushes, so a break can go unnoticed until the next release.
- [ ] Reproducibility builds twice in the same directory, container and
  toolchain. A build in another directory or machine is not compared.
- [ ] Formatting is enforced only outside `tools/release/format-baseline.txt`,
  which lists 763 inherited files that `clang-format` would still change.
- [ ] Tests skip `test_Cryptography_PGP`, because two decryption rows fail with
  the container's GpgME.

[caveat-issues]:
https://github.com/mikepadiernos/plasma-impresario/issues?q=label%3Acaveat
