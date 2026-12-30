# Mail specifications

This page answers the M01 planning issues for accounts, synchronization, the
outbox, triage, unified views, and search. Each section has three parts:

- **What exists now** records behavior read in this repository's source, with
  the files, tests, and closed issues that show it. Nothing in it has been run
  in a live Plasma session unless it says so.
- **Specification** states the required behavior as rules. A rule is planned
  until code and tests for it exist.
- **Acceptance** lists the checks that show a rule works, marked as:
  - **offscreen**: a Qt test that runs in CI without Akonadi or a server.
  - **opt-in**: a test that runs against the local services in
    `dev/compose.yaml` and is skipped in CI.
  - **live**: needs a real Plasma session, and often a real account.

Some behavior lives in KDE components that this repository starts or calls but
does not contain: the IMAP, POP3, and DAV resources, the mail dispatcher agent,
the account wizard, the indexing agent, and messagelib. Where a rule depends on
them, it says so, and the behavior counts as unverified until checked.

## Inventory inherited KMail account and mail workflows

Tracking: [#9](https://github.com/mikepadiernos/opus-mc/issues/9).

The issue asks for verified behavior in accounts, synchronization, reading,
composition, search, and compatibility before replacements are proposed. The
roadmap's M01 item 1 lists the same areas.

### What exists now: inventory

Accounts and setup:

- **Accounts window.** `src/accounts/accountswindow.cpp` lists every Akonadi
  resource that serves an area, with its state from
  `src/accounts/accountlistmodel.cpp`: Not set up, Needs attention, Offline,
  Syncing, or Ready. It offers Sync Now, Work Offline or Online, Settings,
  Rename, Color, and Remove. Remove asks first and leaves the server alone;
  Local Folders cannot be removed. Covered by `accountlistmodeltest`.
- **Adding mail accounts.** **Add Account** starts the external
  `accountwizard`, or adds a Google account. **Custom Account…** in Settings
  uses the inherited add flow (`src/configuredialog/configureaccountpage.cpp`).
  Server checks before saving, if any, happen in the external wizard and were
  not traced.
- **Google.** `src/accounts/googleaccountsetup.cpp` creates KDE's IMAP
  resource and an SMTP transport that both use XOAUTH2, and
  `src/accounts/googlemailsignin.cpp` signs in through LibKGAPI (#500, #506).
  **Sign In Again…** renews the sign-in and restarts the resource. Covered by
  `googleaccountdialogtest`, `googlesignindialogtest`, and
  `akonadi-sqlite-googleaccountsetuptest`; a real sign-in is not tested.
- **Other providers.** No Microsoft, Outlook, or KDE Online Accounts code
  exists in `src/`. POP3 and generic IMAP come from KDE's resources.
- **Identities.** The Identities tab adds, edits, renames, removes, and sets a
  default identity (`src/identity/identityngpage.cpp`). Identities are shared
  across accounts; there is no per-account identity list.

Synchronization and network:

- **Work Offline.** `KMKernel::stopNetworkJobs()` in `src/kmkernel.cpp` takes
  the IMAP, POP3, dispatcher, and network-needing agents offline.
  `resumeNetworkJobs()` brings them back and, when sending immediately is on,
  sends a non-empty outbox.
- **Per account.** `OfflineOnShutdown` is on by default for POP3 only, and
  `CheckOnStartup` syncs an account at start (`verifyAccounts()`).
- **Offline changes.** `imapofflinescenariotest` (opt-in, against Dovecot)
  shows flags and new messages made offline reach the server after
  reconnecting, and that offline flag changes merge with server changes
  (#188). The IMAP resource keeps all mail locally by default.
- **Pending work.** The Accounts window counts changes waiting in each
  resource's change journal (`src/accounts/changejournal.cpp`, #255). The
  status bar shows Offline or No network, accounts needing attention (#339),
  changes to sync, messages to send, and failed or running jobs (#320), from
  `src/widgets/statusindicators.cpp`; covered by `statusindicatorstest`.
- **Not found in `src/`:** an expensive-connection or prefetch mode, use of
  server `THREAD` or BURL, and retry delays. Retries belong to the KDE
  resources and were not traced.

Reading:

- **Format tabs** choose HTML or plain text per message without saving a new
  default (`messageformattabbartest`). Loading external references is a
  separate setting (`src/ui/securitypagegeneraltab.ui`).
- **Attachments** open in a column beside the message; choosing one previews
  it and never opens it (#538, `attachmentcolumntest`). Temporary copies of
  opened attachments are removed after a day (#265).
- **Column keys.** Enter on a message focuses the preview, Enter in the
  preview starts a reply, and Space in the folders starts a new message; none
  of them sends (#532, `columnnavigatortest`).

Triage and undo:

- **Folder roles.** `src/widgets/folderroles.cpp` finds Inbox, Drafts, Sent,
  Archive, Junk, and Trash per account from configured folders and
  special-collection attributes, never from names (#268, `folderrolestest`).
  Archive comes only from the archive settings, because Akonadi has no archive
  type.
- **Unified mailboxes.** `agents/unifiedmailboxagent/` builds Inbox, Sent, and
  Drafts as virtual collections that link source messages (`LinkJob`), and lets
  users create custom boxes from chosen folders.
- **Commands.** Move, copy, move to trash, permanent delete, archive, status
  changes, and tags run through `src/kmcommands.cpp` and `src/kmmainwidget.cpp`
  (details under the triage section below).
- **Undo.** `src/kmundoredomanager.cpp` keeps an in-memory `QUndoStack` in
  `KMKernel`. Only `KMMoveCommand` and `KMTrashMsgCommand` push entries, one
  per source folder, so moves, moves to trash, and archiving (which uses
  `KMMoveCommand`) can be undone until the app quits. Permanent deletes,
  copies, and status or flag changes cannot: `KMUndoInfoChangeStatusItems`
  has empty `undo()` and `redo()` and is never created. No test covers the
  undo manager.
- **Undo send.** `src/undosend/` schedules a send through the send-later agent
  and shows a notification with **Undo send** (`undosendcreatejobtest`).
- **Selection commands.** Select Thread, Select Similar Messages, and Invert
  Selection (#89, `messagelistselectiontest`).
- **Unseen state.** Akonadi has one read state; there is no unseen state
  separate from unread (#355).

Composition and sending:

- **Send failure.** `KMComposerWin::slotSendFailed()` shows the error and
  re-enables the composer, which stays open. On success the composer closes
  and its autosave file is removed.
- **Autosave and crashes.** The composer autosaves on an interval
  (`autosaveInterval`). `KMKernel::dumpDeadLetters()` autosaves every composer
  from the crash handler and from `cleanup()` at quit, and
  `recoverDeadLetters()` reopens them at the next start (`src/main.cpp`). No
  handler for desktop session end was found.
- **Outbox.** The composer queues mail in the outbox, and KDE's mail
  dispatcher agent sends it. `outboxofflinescenariotest` (opt-in, against
  Mailpit) shows a queued message survives a dispatcher restart while offline
  and is sent once online, and that Bcc leaves the wire copy but stays in Sent
  (#265).
- **Answered state.** Marking the original answered or forwarded is not in
  `src/`; it happens in messagelib or the dispatcher and was not traced.

Search and rules:

- **Find Messages** (`src/searchdialog/searchwindowdialog.cpp`) searches all
  folders, one folder with or without subfolders, or several chosen folders.
  Remote search is always off. It warns when chosen folders are not fully
  indexed, skipping IMAP folders whose bodies are not kept locally, and offers
  Reindex or Search Anyway. Results go to a search folder (**Last Search** by
  default) and list each message's full folder path; **Jump to Folder** opens
  its folder.
- **Quick search** searches the current folder; **Lock Search** keeps it
  across folders. Status filters, saved filters, and filter tabs are actions
  over messagelib's row (#237; `statusfilteractionstest`,
  `filtertabbartest`, `searchfieldactionstest`).
- **Index check.** `src/search/checkindexingmanager.cpp` compares indexed and
  stored counts for each folder at most every seven days.
- **Rules** run in `agents/mailfilteragent/`. Create Filter offers subject,
  From, To, Cc, and mailing-list rules; Apply Filters runs on a selection or a
  folder. Rule ordering in the agent was not traced.

Compatibility boundaries:

- **Separate profile.** Opus MC runs its own Akonadi instance, named from the
  profile path, and its own D-Bus service; activation never targets KMail
  (`applicationactivationtest`, `docs/development/architecture.md`).
- **Credentials.** Adopting an older profile into desktop mode moves
  credentials to a new private namespace; old wallet entries are neither
  copied nor deleted, so accounts sign in again.
- **Agents.** `packaging/runtime/agents.json` runs the filter, snooze,
  send-later, unified mailbox, and archive agents privately, and disables the
  new-mail notifier and migration agents.
- **Settings files.** Inherited `kmail2` file names remain private to the
  Opus MC profile.

### Specification: inventory

1. The list above is the M01 baseline. Any change that replaces inherited
   behavior cites the baseline entry it changes, and follows the Classic
   model in `docs/philosophy/design.md`: the inherited behavior stays
   available as Classic behind one interface.
2. Each baseline entry has one status: source-verified, covered by an
   offscreen test, covered by an opt-in test, or verified live. Only live
   verification may be called "tested" in user documentation.
3. Behavior that depends on a component outside this repository is recorded as
   unverified until a live or opt-in check covers it. This applies to:
   - IMAP retries and back-off, POP3 retention, and wallet use by the KDE
     resources;
   - the dispatcher's handling of a refused message and the answered or
     forwarded update after sending;
   - server checks in the external account wizard;
   - messagelib's choice of the next message after a removal, and its choice
     of identity from recipients;
   - Microsoft OAuth for IMAP and SMTP.
4. Gaps found here become planned rules in the sections below, not silent
   fixes: status-change undo, permanent-delete recovery, session-end draft
   save, and missing unified roles.
5. The carryover in `docs/parity/plasma-impresario.md` is updated from this
   list, so no item is marked inherited without a source reference.

### Acceptance: inventory

- Every baseline entry names a file, a test, or an issue (offscreen review of
  this page).
- These offscreen tests pass in CI: `accountlistmodeltest`,
  `statusindicatorstest`, `folderrolestest`, `folderaccordiontest`,
  `messagelistselectiontest`, `statusfilteractionstest`, `filtertabbartest`,
  `columnnavigatortest`, `attachmentcolumntest`, `operationlogtest`.
- The opt-in scenarios pass against the local services:
  `imapofflinescenariotest` and `outboxofflinescenariotest`.
- Live checks still needed: a real Google sign-in; a refused SMTP send and
  where the message ends up; when the original is marked answered; IMAP
  reconnect after a password change; the account wizard's checks; and the
  "Verify" steps for folder navigation, status filters, and the operations
  center in `docs/TODO.md`.

## Define safe account setup, synchronization, and outbox recovery

Tracking: [#15](https://github.com/mikepadiernos/opus-mc/issues/15).

The issue owns mail service and scope checks, identities and transports, sync,
operations visibility, and outbox recovery. M00 owns the shared Accounts
window, KDE Online Accounts linking, and credential references (#57), and the
separate profile and credential namespace (#47).

### What exists now: setup and outbox

- **Setup paths:** the external account wizard, the inherited custom add flow,
  and the Google setup described in the inventory. None of the code in `src/`
  checks a server before saving. No KDE Online Accounts code exists.
- **Account state:** Ready, Syncing, Offline, Needs attention, and Not set up
  in the Accounts window; the status bar counts accounts that need attention
  while online (#339). The window has no authorization state or
  reauthentication yet (#57).
- **Secrets:** Nextcloud app passwords go to the system keychain through
  QKeychain (`src/accounts/accountswindow.cpp`). Google mail sign-ins go to
  LibKGAPI's store for this profile. IMAP and SMTP passwords are stored by the
  KDE resource and transport, not by Opus MC code.
- **Operations center (#291, #325, #417):** **Application > Activities** opens
  `src/operations/operationswindow.cpp`. `OperationTracker` records top-level
  progress items and Akonadi agent errors from startup, as Sync, Send, Rule, or
  Other jobs that are Running, Finished, Failed, or Canceled. An agent error
  fails the account's running job, or one that ended in the last 60 seconds.
  Actions are Retry (sync the account, or `dispatchManually()` for a send),
  Sign In (Google sign-in or the agent's settings), Review Rule, Cancel,
  Dismiss, Clear Finished, and Details. Failed jobs are saved to
  `operation-failures.json` and listed again after a restart. The list keeps
  at most 200 jobs. Covered by `operationlogtest` and
  `operationdetailsdialogtest`.
- **Outbox:** messages wait in the local outbox and survive a dispatcher
  restart while offline (opt-in `outboxofflinescenariotest`). The status bar
  counts them and opens the outbox. There is no record of whether a send was
  submitting, accepted, rejected, or interrupted.
- **Composer:** a failed send keeps the composer open; drafts in progress are
  autosaved and reopened after a crash or quit. A message already in the
  outbox is not reopened.

### Specification: setup and outbox

Setup and account state:

1. Mail accounts are added and changed only through the shared Accounts
   window. Mail adds no account form or credential store of its own.
2. Manual IMAP, POP3, and SMTP setup stays available whether or not KDE Online
   Accounts, a provider, or a desktop account service is present.
3. Before an account is saved, Mail checks the incoming server (connection,
   TLS, authentication, folder listing) and the outgoing server (connection,
   TLS, authentication), and names the step that failed. First confirm whether
   the external account wizard already does this; add checks only where it
   does not.
4. Discovered settings, such as Gmail's, are shown for review before use. TLS
   and authentication are never downgraded without the user choosing it.
5. A provider counts as supported only after a live check of IMAP and SMTP
   with its authentication. Google is implemented but not yet checked live.
   Microsoft is unsupported until verified.
6. Each account shows one state with a reason and an action:

   - Not set up: **Settings…**.
   - Sign-in needed (refused password, expired or revoked token, denied
     consent): **Sign In…**.
   - Certificate problem: show the certificate; trust only on an explicit
     choice, never automatically.
   - Server unreachable or no network: **Retry**, and retry by itself when the
     network returns.
   - Credential store locked or unavailable: say so and offer **Retry** after
     it is unlocked.
   - Sync failed for another reason: the server's message and **Retry**.
   - Offline by choice: **Work Online**.

7. No failure deletes or replaces stored credentials, drafts, outbox items, or
   changes waiting in the change journal. A failure is reported; recovery is a
   user action.

Authorization through Global Accounts:

1. Linking a KDE Online Accounts entry requires choosing the account and the
   mail service explicitly. A desktop login or a calendar grant is never taken
   as mail authorization.
2. Only verified mail scopes for verified providers are requested, and only
   when the user chooses Mail for that account.
3. Mail identities, transports, folders, and sync stay owned by Opus MC and its
   resources, not by the linked account.
4. Unlinking removes only the Opus MC binding. It never deletes the shared KDE
   account, changes its settings, or touches another application's
   credentials.
5. Token refresh, revocation, removed or disabled accounts, and an unavailable
   service lead to the Sign-in-needed state above, with drafts and queued mail
   kept.

Secrets:

1. Settings, logs, workspace exports, operation details, and **Copy** in the
   details window hold references to credentials, never secrets. Server
   messages are shown as received; any credential in them is masked.
2. Credentials stay in the profile's own namespace (#47). Opus MC never reads
   another profile's or KMail's credentials.

Synchronization and offline state:

1. One global state, online or offline, builds on the inherited Work Offline
   handling. Each account may also be offline on its own; the status bar shows
   which accounts are offline, not one state for all.
2. Offline, mail can still be read from the cache, composed, saved, and
   queued. Going offline holds sending; it never discards the outbox.
3. On reconnect, the outbox and the user's own changes go before background
   fetches, where the resources allow it. Check the IMAP resource before
   promising this ordering.
4. Per-account progress and the last successful sync appear in the operations
   center and the status bar (#458).

Operations center:

1. Keep the existing window, kinds, states, actions, and saved failures.
2. Add the outbox states below as Send jobs, one per message, with the
   account, identity, and transport.
3. Cancel never claims a rollback: the job says that work already done on the
   server is kept.
4. Quiet or do-not-disturb settings never hide an unresolved failure here.

Outbox states:

```mermaid
stateDiagram-v2
    [*] --> Waiting
    Waiting --> Submitting
    Submitting --> Accepted
    Submitting --> Rejected
    Submitting --> Unknown
    Rejected --> Waiting
    Unknown --> Waiting
    Accepted --> [*]
```

1. **Waiting:** in the outbox, not yet handed to the server, for example
   offline, on a send-later time, or held by sign-in. It sends when its
   condition clears.
2. **Submitting:** the transfer has started. If the app, dispatcher, or
   connection stops now, the message becomes Unknown.
3. **Accepted:** the server accepted the message. Only now is the Sent copy
   made and the original marked answered or forwarded.
4. **Rejected:** the server refused it with a reason. The message stays in the
   outbox with the server's reply. The user can edit it, which moves it back to
   Drafts and opens it, or send it again.
5. **Unknown:** the result cannot be known. The message is held, never sent
   again by itself. Review offers **Send Again** (with a warning that it may
   arrive twice), **Move to Drafts**, or **Delete**, and points to the Sent
   folder for checking.

Rules for these states:

1. Each outbox item keeps its message, attachments, identity, transport, and
   state in Akonadi with the item, so all of it survives a restart. Nothing is
   kept only in memory or app settings.
2. Retry in the operations center sends only Waiting and Rejected items.
   Unknown items need their own review.
3. If saving the Sent copy or the answered or forwarded flag fails after
   Accepted, that is a separate failed job with its own Retry, which repeats
   only that update. It never sends the message again.
4. Sending again keeps the original Message-ID, so receiving systems can spot
   a duplicate. Opus MC does not promise exactly-once delivery.
5. The dispatcher is KDE's agent. Before building these states, check what it
   reports for refusal, interruption, and acceptance. If it cannot tell these
   apart, the states need an Opus MC agent of its own; another queue in the
   app is not allowed.

Drafts:

1. Drafts are saved at desktop session end, as they already are on a crash and
   at quit.
2. While an account needs sign-in, its open composers, drafts, and outbox
   items are kept, and sending resumes after sign-in.

### Acceptance: setup and outbox

- Account state wording and actions for each failure class (offscreen, extend
  `accountlistmodeltest`).
- Operation kinds, states, actions, saved failures, and details (offscreen,
  existing `operationlogtest` and `operationdetailsdialogtest`).
- Outbox state changes, Retry choosing only Waiting and Rejected items, and a
  failed Sent copy never sending again (offscreen, with a stand-in dispatcher;
  to add).
- A queued message survives a dispatcher restart and sends once online
  (opt-in, existing `outboxofflinescenariotest`).
- To add as opt-in tests against Mailpit or Dovecot: a refused message stays
  in the outbox with the server's reply; stopping the dispatcher during a
  transfer leaves the message Unknown and unsent; reconnecting after offline
  changes sends the outbox and the changes.
- Nothing secret in settings, logs, saved failures, or copied details
  (offscreen, to add, by searching the written files for a test password).
- Live: Google and, once offered, Microsoft sign-in for IMAP and SMTP; a wrong
  password, then **Sign In…** and **Retry**; a certificate change; a locked
  wallet; token revocation with a draft and a queued message waiting; KDE
  Online Accounts linking and unlinking without changing the shared account;
  restart during a send.

## Define fast triage and recoverable bulk actions

Tracking: [#20](https://github.com/mikepadiernos/opus-mc/issues/20).

The issue covers single and bulk mark, move, archive, and delete; progress,
partial failure, cancellation, and undo; selection after an action; and the
planned preview-bound rules and quiet notifications (R17).

### What exists now: triage

- **Actions.** Move to Trash is the Akonadi standard action, routed to
  `KMMainWidget::slotTrashSelectedMessages()`; **Move Thread to Trash** is
  Ctrl+Delete. **Delete** (Shift+Delete) removes messages without Trash and
  asks first unless `DeleteMessageWithoutConfirmation` is set; the question
  gives the count and says they cannot be restored. **Move to** and **Copy
  to** use Akonadi's menus and a folder dialog that hides virtual folders.
  Status and tag changes use `KMSetStatusCommand` and `KMSetTagCommand`.
  **Empty Trash** and **Empty Junk** ask first (#268).
- **Archive.** `KMMainWidget::slotArchiveMails()` hands the selection to
  `src/folderarchive/`, which moves it with `KMMoveCommand` to the account's
  configured archive folder (one folder, or by month or year) and reports
  through a desktop notification. The action is shown only when the current
  folder's account has archive settings, so it is not offered in Unified
  Mailboxes.
- **Bound targets.** Each action captures the selection as a messagelib
  persistent set when it starts and marks those rows as about to be removed,
  so later selection changes do not change the target.
- **Across accounts.** Move to Trash from a virtual folder groups messages by
  their own account's trash (`KMTrashMsgCommand`). Move sends every message to
  one destination in one job and does not check the destination's account.
- **Results.** The status bar shows one line such as "Messages moved
  successfully." or "Moving messages failed." Each command also adds a
  cancellable progress item, which the operations center lists as an Other
  job with no account.
- **Partial failure.** In `KMTrashMsgCommand`, the first failed job kills the
  others and the result is one failure for the whole batch, with no count per
  account.
- **Cancel** marks the command Canceled; it neither stops jobs already sent
  nor reverses moved messages.
- **Undo.** Covered for moves, moves to trash, and archiving, in memory for
  the session. Entries are pushed when the move starts, before its result is
  known. Undo moves the items back to the recorded source folder with a new
  job and shows an error dialog if that fails. Permanent deletes and status
  changes have no undo.
- **Selection and keys.** Select Thread, Select Similar, and Invert Selection
  (#89); column keys that open, reply, or compose without sending (#532);
  Next and Previous Unread Folder wrap and focus the list (#268). Which
  message becomes current after a removal is messagelib's behavior and was not
  traced.
- **Rules.** Filters run in `agents/mailfilteragent/`. Create Filter builds a
  rule from a message; Apply Filters runs on a selection or folder. There is no
  preview before a rule acts.
- **Notifications.** The new-mail notifier agent is disabled in the Opus MC
  runtime (`packaging/runtime/agents.json`), so there are no new-mail
  notifications. Archive and undo send use desktop notifications.

### Specification: triage

Actions:

| Action | Confirm | Undo | Result offers |
| --- | --- | --- | --- |
| Mark read or unread | No | Yes | Undo |
| Flag or unflag | No | Yes | Undo |
| Move to folder | No | Yes | Undo |
| Copy to folder | No | No | Open Folder |
| Archive | No | Yes | Undo |
| Move to Trash | No | Yes | Undo |
| Delete Permanently | Yes, count | No | Nothing |
| Empty Trash or Junk | Yes, count | No | Nothing |

1. Every action in the table works on one message, a selection, or a thread,
   from the menus, the context menu, and the keyboard, and keeps its inherited
   shortcut.
2. Every action names its account and folder in the menu text or tooltip, the
   confirmation, and the result.
3. Delete moves to the account's Trash when it has one and the folder is not
   Trash; otherwise it marks messages deleted. This is a per-account choice,
   on by default. **Delete Permanently** stays a separate command.
4. "Do not ask again" takes effect only when the user accepts the question.
5. Actions on a selection that spans accounts are split per account. A move or
   copy of such a selection to one folder is refused with a reason, because a
   folder belongs to one account. Archive from a unified view uses each
   account's own archive folder and skips, with a reason, accounts without one.
6. Commands that use a server feature the account lacks are disabled with a
   reason, not hidden.

Progress, partial failure, and cancellation:

1. Progress shows only when an action takes longer than about half a second,
   as the design sets, and names the action, the count, and the destination.
2. Each batch is reported once, in a bar above the message list, with the
   count. A single read or flag change is not reported.
3. When a batch spans accounts, a failure in one account does not stop the
   others. The result gives the counts done, failed, and skipped for each
   account, with the server's message for failures.
4. Messages that failed stay in their folder and stay selected, so the user
   can try again.
5. Cancel stops work not yet started. The result says how many messages were
   already changed and that they stay changed, and offers Undo for them where
   the table allows.
6. Batch jobs appear in the operations center under their account, not as
   Other.

Undo:

1. Undo entries are added only after the server change succeeds, and only for
   the messages that succeeded.
2. Undo is a new server change through the same path, not a rollback. It acts
   only on messages still where the action put them; messages moved or deleted
   since then are skipped and named in the result.
3. Read and flag undo restores the previous state of each message only if its
   state has not changed since.
4. The result bar offers Undo for the latest batch until the next batch or a
   folder change. **Edit > Undo** keeps older entries for the session; the list
   is cleared at quit, and the size limit is set before release.
5. Undo send stays as it is; this section adds no undo for sending.

Selection and navigation:

1. After a move, archive, or delete of the current message, the next remaining
   message becomes current and the only selected one, or the previous one at
   the end of the list. Focus stays in the list.
2. The folder, scroll position, search, filters, and column focus stay as they
   were after any action.
3. Every action and its Undo are bound to the account and item identifiers
   captured when it started, never to the selection when the result arrives.
4. Enter and Space in the columns open, reply, or compose; they never send or
   move mail. Text fields and message controls keep their own keys.

Preview-bound automation:

1. A rule can be made from a search or Show Related term, extending Create
   Filter, with its order, conditions, account, and folder shown.
2. Each rule says whether it runs here or on the server (Sieve). A message is
   not processed by both.
3. A new or changed rule that moves, deletes, or forwards mail needs a preview
   of the current rule version before it is turned on. Changing the rule after
   the preview needs a new preview. Rules approved before stay as they are.
4. Selecting a folder or opening a section never runs a rule.
5. A rule run reports done, skipped, and failed counts; cancelling it is not a
   rollback.

Quiet notifications:

1. New-mail notifications are off today. Before turning the notifier back on,
   verify the KDE agent against these rules, or provide an Opus MC one.
2. One updatable notification per account, with optional folder overrides,
   quiet periods, and a choice to hide sender and subject.
3. No notification for mail already read, old mail moved into the Inbox, or
   the conversation open on screen.
4. Notification actions are bound to the messages announced. Dismissing a
   notification never marks mail read.
5. Failures stay in the operations center whatever the notification settings.

### Acceptance: triage

- Undo entries only for succeeded messages, skipping moved messages, and read
  and flag undo (offscreen, to add with a stand-in model).
- Split per account, refusal of cross-account moves, and archive skipping
  accounts without settings (offscreen, to add).
- Result bar wording, counts per account, and keeping failed messages selected
  (offscreen, to add).
- Selection commands (offscreen, existing `messagelistselectiontest`) and
  column keys (offscreen, existing `columnnavigatortest`).
- Next message after removal, through the `KMail::MessageListView` contract
  (offscreen, extend `messagelistviewtest`; #401).
- A rule changed after its preview cannot be turned on until previewed again
  (offscreen, to add).
- Against Dovecot (opt-in, to add): a move to trash across two accounts where
  one is offline; Undo after success; cancel during a long move.
- Live: keyboard-only triage of a large folder with a screen reader; result
  bar timing; notifications per account and dismissal leaving mail unread.

## Evaluate cross-account search and optional mail views

Tracking: [#24](https://github.com/mikepadiernos/opus-mc/issues/24).

The issue covers the Unified and account sections of the primary column,
unified role views, custom views, the visible scope of searches, and message
context such as mailing lists and Message-ID lookup. M07 (#12) owns the shell
interaction; M01 owns what the views contain.

### What exists now: views and search

- **Sections.** `src/widgets/folderaccordion.cpp` pins Unified Mailboxes,
  Snoozed, and Local Folders, found by resource identifier and Local Folders'
  root type rather than by name (`folderaccordionmodel_p.h`), above the
  accounts. Accounts reorder by drag, Alt+Up and Alt+Down, or the header menu,
  and cannot move above the pinned sections. Order is saved by each account's
  root collection ID (`AccountOrder`). One section is open at a time (#69),
  saved as `ActiveSection`. Sections can be hidden, and **View > Accordion
  Folder List** turns the Classic tree back on (#56). Covered by
  `folderaccordiontest`, including `exclusiveSectionsFillPane`,
  `dragReordersAccountsOnly`, and `accountOrderingLocalAndPersistence`.
- **Unified boxes.** The unified mailbox agent makes Inbox, Sent, and Drafts
  from folders marked with those special types, and custom boxes from folders
  the user picks (**Configure Unified Mailbox**). The boxes link messages; they
  do not copy or move them. There is no unified Spam or Junk, Archive, or
  Trash. The agent uses the special types only, while the Go menu also uses
  the identity's Drafts and Sent folders, so the two can disagree.
- **Account sections** show the folder tree the resource lists. The accordion
  has no subscription code; subscriptions change only through **Manage Local
  Subscriptions** or the resource's settings.
- **Actions in unified views:** see the triage section. Move to Trash goes to
  each account's own trash; Archive is not offered.
- **Search:** see the inventory. The dialog's scope is explicit, remote search
  is off, unindexed folders are reported, and results show their folder path.
  Quick search covers the current folder only. There is no search across
  accounts with per-account progress, and no facets or snippets.
- **Mailing lists.** The message menu lists a message's list actions (post,
  archive, help, owner, subscribe, unsubscribe) with the address as help text,
  and opens the address directly with `KIO::OpenUrlJob`. Folder mailing-list
  properties and Filter on Mailing-List exist.
- **Not found in `src/`:** Message-ID lookup, `mid:` links, Show Related,
  offline or partial-result notices in unified views, and relevance sorting.

### Specification: views and search

Primary column:

1. Order: Unified Mailboxes, Snoozed, Local Folders when shown, then accounts
   in the user's order. Accounts never move above the pinned sections.
2. Account order stays saved by each account's root collection ID. An account
   whose root is recreated goes last.
3. Activating a header expands or collapses it. It does not change the current
   folder, the message list, or open a message or composer.
4. Choosing a folder sets the message scope. Column and feature navigation
   stay as they are.
5. Expansion: the issue asks for independently expandable sections, but the
   accordion was made exclusive under #69 and its tests require that. Keep one
   open section until a product decision changes it (see Decisions needed).

Unified role views:

1. Unified contains, in order: Inbox, Drafts, Sent, Spam / Junk, and Archived.
   Trash, All Mail, and Flagged may follow where accounts have them.
2. Each account's folder for a role comes from `KMail::FolderRoles::find()`,
   the same lookup as the Go menu: the configured folder first, then the
   special-collection type, never the folder name.
   - Inbox: the `inbox` type.
   - Drafts and Sent: the identity's folder, else `drafts` or `sent-mail`.
   - Spam / Junk: the `spam` type, one category for both names.
   - Archived: the account's archive folder and its subfolders, from the
     archive settings.
3. Views show messages from their source folders by linking or by a proxy;
   creating, opening, or refreshing a view never copies or moves mail.
4. Users can leave accounts out of unified views; at least one stays in. The
   choice is restored at start.

Source context, gaps, and actions:

1. Each row and each action names its source account and folder. Opening a
   message from a unified view keeps that account for reply and forward.
2. A view whose role is missing in some accounts says which accounts and
   where to set the folder up, as the Go menu tooltips do. An empty view is
   never shown as complete when a source is missing.
3. Offline or unavailable accounts are named in the status line; their cached
   messages stay listed and are marked as possibly out of date.
4. Actions follow the triage rules: split per account, cross-account moves
   refused, and single-folder commands disabled with a reason.

Custom unified views:

1. Three kinds: a set of chosen folders (the existing custom unified box), a
   saved search across chosen accounts and folders, and the matching part of a
   global rule shown as a search.
2. A global-rule view evaluates only the rule's conditions. It never runs the
   rule's actions.
3. No custom views exist until the user makes one; there are no placeholders.
4. Custom views are saved in the profile by collection and account
   identifiers, in the user's order, and restored at start.
5. When a source folder or account is gone, the view stays and says which
   source is missing; it is not deleted or emptied silently. A view that fails
   to load shows the error and **Retry**.

Account sections:

1. An account section shows that account's subscribed folders in the provider's
   hierarchy and names, with role folders first.
2. Opening, closing, or scrolling a section never subscribes, unsubscribes, or
   syncs a folder. Subscriptions change only through an explicit command.

Search scope and coverage:

1. Every search shows its scope before it runs and with its results: the
   accounts, folders, subfolder choice, and active filters.
2. A search across accounts shows progress per account, can be stopped, and
   offers Retry for an account that failed. Results already found stay.
3. Results say which folders were searched from the local index, which were
   left out as unindexed or not kept offline, and which accounts were offline.
   Server search is used only when the user asks for it, per search.
4. Opening a search view or a result list never downloads message bodies that
   are not already stored.
5. Search uses Akonadi's search and index; Opus MC adds no index or sync of
   its own. Indexing of decrypted text and attachments, and search history,
   are separate choices, off unless the backend supports them and the user
   turns them on.
6. Saved searches are virtual folders with counts from stored statistics.
   Relevance sorting is offered only during a search.

Mailing lists and message context:

1. A list view is derived from `List-Id` and related headers and can be pinned
   as a saved search.
2. Before opening a list address, including unsubscribe, show the full
   destination and its type, web or mail. A mail action opens a composer; it
   never sends. Receiving list mail never triggers contact with the list.
3. Message-ID lookup searches the current account first. Searching other
   accounts or remote folders needs the user's choice. Duplicate IDs list each
   match with its account and folder. A moved, deleted, or offline target says
   so; nothing from an account the user did not choose is shown. External
   `mid:` handling belongs to M08.
4. **Show in Folder** opens the source folder and selects the message, as
   **Jump to Folder** does in the search dialog.

### Acceptance: views and search

- Pinned order, account-only reordering, persistence, header activation not
  changing the folder, and no subscription calls (offscreen, existing
  `folderaccordiontest`, extended for subscriptions).
- Role lookup matching the Go menu, Spam and Junk as one role, and Archived
  from archive settings (offscreen, extend `folderrolestest`).
- Unified views linking, not copying, and the Spam / Junk and Archived boxes
  (offscreen, extend `unifiedmailboxmanagertest` in the agent).
- Missing-role and missing-source notices, and custom views surviving a removed
  folder (offscreen, to add).
- Scope text, per-account progress, Stop, and partial results with a stand-in
  search (offscreen, to add).
- No body downloads when a search view opens (opt-in against Dovecot, to add,
  by counting fetches).
- Mailing-list actions showing the destination before opening (offscreen, to
  add).
- Live: unified views across a Google and a Dovecot or other IMAP account with
  one offline; a screen reader reading source account and folder on rows;
  Message-ID lookup with duplicates; reindexing a folder.

### Decisions needed: views and search

- **Section expansion.** Issue #24 asks for independently expandable sections;
  #69 made them exclusive, and `docs/philosophy/design.md` follows #69. One
  must be chosen, with #12.
- **Where unified roles are built.** Extending the unified mailbox agent keeps
  one mechanism, but the agent would also need the identity's Drafts and Sent
  folders and the archive settings. A client-side proxy sees those but is not
  visible to other tools. Choose before implementing.
- **Classic Unified.** Whether the inherited three-box Unified Mailboxes stays
  available as a Classic choice once the role views replace it.
