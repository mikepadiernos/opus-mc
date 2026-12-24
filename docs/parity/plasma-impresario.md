# Plasma Impresario carryover

[Plasma Impresario](https://github.com/mikepadiernos/plasma-impresario) is
archived. Opus MC is now the only home for its mail work. This page maps every
feature in Impresario's
[feature list](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/FEATURES.md)
(revision `7c69d639`, last updated 2026-11-30) to this project: what the
inherited KMail code already offers, what to do with the feature, and which
milestone owns it.

> [!IMPORTANT]
>
> This is a transition plan, not a feature list. Every entry is **Planned** in
> Opus MC, as defined in
> [validation before claims](../philosophy/scope.md#validation-before-claims).
> Impresario's Verified and Offscreen-tested badges describe a different code
> base and do not transfer.

## How the transition works

Impresario is built on Trojitá: its own IMAP stack, cache, and Qt WebEngine
reader. Opus MC is built on KMail with Akonadi and KDE PIM. The two share ideas,
not code paths, so the transition moves **behavior**, not source files:

- Prefer the inherited KMail and Akonadi path. Where KMail already does the job,
  verify it and fix the presentation rather than rebuilding it.
- Reuse Impresario code only after a separate license and architecture review,
  as the
  [Impresario boundary](../philosophy/inspirations.md#plasma-impresario-boundary)
  requires. Protocol, parser, and cache code tied to Trojitá is not reused.
- Build protocol-level gaps, such as JMAP or header windows, in Opus MC's own
  Akonadi resources rather than in the interface.
- Impresario's caveats and test plans are useful as acceptance checklists. Its
  known limitations are not inherited.

Each entry below reads **Feature** (decision; destination milestone), followed
by the inherited code to check first. The decisions are:

| Decision      | Meaning                                                   |
| ------------- | --------------------------------------------------------- |
| **Inherited** | KMail already has an equivalent. Verify it.               |
| **Adapt**     | KMail has a partial path. Extend it to match the design.  |
| **New**       | No inherited equivalent was found. Build on KDE services. |
| **Defer**     | Blocked on a backend, provider, or later milestone.       |
| **Drop**      | Specific to Trojitá, Impresario, or an unsupported OS.    |

"None found" means a search of `src/` and `agents/` found nothing; it is not
proof that KDE PIM lacks the feature.

### Moving a feature

1. Pick an entry and verify the inherited code in a running build.
2. Open an Opus MC issue in the destination milestone. Name the Impresario
   source, such as "Carried from plasma-impresario#223", and link the design
   section.
3. Add the issue to the
   [project board](https://github.com/users/mikepadiernos/projects/5) and the
   milestone's checklist in the [roadmap](../ROADMAP.md).
4. Use the matching Impresario caveat as a list of edge cases to test. Its
   items are in [EDGE.md](../EDGE.md) until they are run.
5. Report the result as Implemented or Verified only with this project's
   evidence.

## Accounts and providers

- **Multiple IMAP accounts with their own settings and passwords** (Inherited;
  M00 [#57], M01): Akonadi IMAP resources and wallet storage.
- **Account state on sidebar headers and in the footer** (Adapt; M01, M07):
  Akonadi resource status and the accordion headers from [#56].
- **Unified Inbox row above the account sections** (Inherited; M01):
  `unifiedmailboxagent` and the accordion Unified section.
- **Sender identities per account, with No identity** (Adapt; M01):
  KIdentityManagement identities are shared across accounts.
- **Google and Microsoft OAuth for IMAP and SMTP** (Adapt; M00, M01): Akonadi
  IMAP resource sign-in. Verify Microsoft.
- **Hide actions the account's protocol cannot perform** (New; M01, [R19]): none
  found.
- **Server settings found from the address; Gmail setup** (Adapt; M01, [R20]):
  the KMail account wizard.
- **POP3 accounts with server retention settings** (Inherited; M01): Akonadi
  POP3 resource.
- **JMAP accounts** (Defer; KDE PIM): none found, and Akonadi has no JMAP
  resource. Build an Opus MC resource before offering it.
- **Next and previous account shortcuts** (New; M07): none found.

## Shell and navigation

- **Five regions, sidebar on either side, three layouts** (Adapt; M07 [#12]):
  KMail's folder-list and preview-position options.
- **Attachments, Details, Contacts, Related, Search Results, and My Day panels**
  (New; M07): none found as movable panels.
- **Layout, sizes, density, and selection restored at start** (Adapt; M07):
  window state and splitter saving.
- **Optional header with account, folder, and status** (New; M07): none found.
- **Special folders first, Go to Folder, Next Unread Folder** (Inherited; M01):
  `SpecialMailCollections`, `jump_to_folder`, and `go_next_unread_folder`.
- **F6 in screen order, Esc back to the list** (Adapt; M07):
  `focus_to_quickseach` and the folder focus actions.
- **Optional mail tabs in any region** (Adapt; M07, [R26]): message-list tabs
  through `slotCreateNewTab`.
- **Optional Vim keys with hints and a status indicator** (New; M07): none
  found.
- **Keymap export and import shared with Plasma Opus** (Adapt; M07, M08): KDE
  shortcut schemes.

Design:
[window regions](../philosophy/design.md#window-regions-and-layouts-proposed),
[contextual panels](../philosophy/design.md#contextual-panels-proposed), and
[region focus](../philosophy/design.md#region-focus-and-shortcuts-proposed).

## Mail operations and triage

- **Unified Inbox acting on each message's account** (Inherited; M01 [#24]):
  `unifiedmailboxagent`, which builds Inbox, Sent, and Drafts.
- **Group By in unified views and search results** (Adapt; M01 [#24]):
  message-list aggregations.
- **Unified Spam** (Adapt; M01 [#24]): not among the default unified boxes.
- **Archive, Move and Copy to recent folders, mark read and flagged** (Adapt;
  M01 [#20]): `archive_mails` and the move and copy actions. Verify recent
  destinations.
- **Unread, Flagged, and With Attachments filters; per-folder views**
  (Inherited; M01 [#20]): the quick-search status filter and per-folder
  aggregation and theme.
- **Relevance sorting** (New; M01 [#24]): none found.
- **Select Thread, Similar, and Invert; batch progress bar** (Adapt; M07 [#89],
  M01): Select All and the thread actions.
- **Show Related, dense layout, searchable shortcut list** (Adapt; M01, M07):
  `from_filter` and `subject_filter` create rules rather than views.
- **Two-line rows with initials and indicators** (Adapt; M01, [R24]):
  message-list themes.
- **Move to Trash with Undo, Delete Permanently, Empty, Rename** (Inherited;
  M01, [R21]): `kmundoredomanager`, expunge, and the folder actions.

Design:
[filters, views, and selection](../philosophy/design.md#filters-views-and-selection-proposed),
[deleting and results](../philosophy/design.md#deleting-confirmations-and-results-proposed),
and [fast triage](../philosophy/design.md#fast-triage-proposed).

## Reading and conversations

- **Reader action bar** (New; M01, M07): reader toolbar actions in
  `KMReaderMainWin`, but no bar in the main window.
- **Readable plain-text width; Space pages to the next unread** (Adapt; M07):
  reader scrolling. Space clashes with the
  [column keys](../development/layout.md#keyboard-workflow), so verify first.
- **Alt+Up and Alt+Down conversation steps; expand and collapse all** (Adapt;
  M07 [#88]): `expand_all_threads` and `collapse_all_threads`.
- **Filters keep whole threads and the open message** (New; M01): none found.
- **Replies without references join by subject within 30 days** (Adapt; M01
  [#24]): threading by references and subject.
- **Search term shown in the reader's find bar** (Adapt; M01): the reader find
  bar.
- **Remote-content bar naming servers; deceptive-link warnings** (Adapt; M01,
  [R22]): the external-reference setting and scam detection.
- **Unavailable parts reported, retried once, then Try Again** (New; M01,
  [R18]): none found.
- **Signature and decryption results with icons** (Adapt; M01): message viewer
  signature frames.
- **Dark-scheme handling of HTML mail** (Adapt; M01): message viewer colors.
- **Virus scanning, spam hooks, attachment warnings** (Adapt; M01, [R28]): none
  found in `src/`. Check the KDE PIM add-ons.

Design: [conversations](../philosophy/design.md#conversations-proposed) and
[reader display and safety](../philosophy/design.md#reader-display-and-safety-proposed).

## Composing and sending

- **Replies send from the receiving account and identity** (Inherited; M01):
  identity chosen from the recipients.
- **Composer account selector and send warnings** (Adapt; M01): identity and
  transport selectors.
- **Refused sends keep the composer; unsent mail reopens after a crash**
  (Inherited; M01 [#87]): composer autosave in `kmkernel.cpp`.
- **Header line-break cleanup, private Bcc, Message-ID domain** (Adapt; M01,
  [R22]): KMime.
- **Persistent outbox, no double sends, refused mail back to drafts** (Adapt;
  M01 [#15], [R15]): the Akonadi outbox and mail dispatcher.
- **Original marked answered only after delivery** (Adapt; M01, [R15]): verify
  when the inherited code marks it.

Design:
[accounts in reading and composing](../philosophy/design.md#accounts-in-reading-and-composing-proposed).

## Searching and saved searches

- **Scoped search with per-folder progress, Stop, and Retry** (Adapt; M01 [#24],
  [R16]): the `search_messages` dialog.
- **Query syntax with fields, dates, sizes, OR, and a builder** (Adapt; M01
  [#24]): quick search and the search dialog's rules.
- **Saved searches as virtual folders with counts** (Inherited; M01 [#24]):
  saved Akonadi searches.
- **Mailing lists shown, pinned, and unsubscribed after confirming** (Adapt; M01
  [#24]): `folder_mailinglist_properties`.
- **Opt-in local index answering offline searches** (Inherited; M01): the
  Akonadi search index. Verify coverage and controls.
- **Snippets, facets, Search Results panel, Show in Folder** (New; M01, M07):
  none found.
- **`mid:` links and `--message-id`** (New; M01, M08): none found.
- **Ctrl+F to search from the list, find bar in the reader** (Adapt; M07):
  `focus_to_quickseach`.
- **Recent searches and suggestions** (New; M01): none found.
- **Find Saved Files through Baloo** (Defer; M08): none found. Coordinate with
  opus-fm.

Impresario's query syntax matches the Plasma Opus file manager where it fits
mail. Keep that alignment as a suite goal under M08.

## Rules, notifications, and activity

- **Ordered rules per account and folder** (Inherited; M01): `mailfilteragent`
  and the filter dialog.
- **Moving rules wait for a preview; rules from searches** (Adapt; M01 [#20],
  [R17]): `create_filter` from a message.
- **One updatable notification per account, with actions** (Adapt; M01, [R17]):
  the new-mail notifier agent.
- **Activity window with Retry, Sign In, and Review Rule** (New; M01 [#15],
  [R15]): `filter_log_viewer` and `notification_history` cover only parts.

## Desktop integration

- **Tray icon; start hidden after login** (Inherited; M00, M08): `KMSystemTray`
  and `--startintray`.
- **Requests raise the running window with activation tokens** (Adapt; M00
  [#47]): single-instance activation.
- **Unread count on the task manager entry** (Inherited; M08):
  `UnityServiceManager`.
- **Plasma Search (KRunner) results from the index** (New; M08): none found.
- **Mail Status and Mail Ticker Plasma widgets** (Defer; M08): none found.
- **Composers saved as drafts at session end** (Adapt; M01 [#87]): composer
  autosave. Verify the session-end path.
- **Show in Folder, open with, KIO files, portal file chooser** (Adapt; M08):
  attachment and composer file handling.
- **My Day panel; address-book names and photos in Contacts** (New; M07, M03):
  none found as panels.
- **Private local data; opened attachments removed after a day** (Adapt; M01,
  [R22]): verify Akonadi and temporary-file permissions.

See the [workspace and Activities plan](../integrations/workspace-activities.md)
for Activity handoffs.

## Settings, themes, and accessibility

- **Grouped settings pages** (Inherited; M00, M07): the KMail configure dialog.
- **Settings per account or folder that explain inheritance** (Adapt; M07):
  folder properties.
- **Compact, Comfortable, and Focus presets** (New; M07): none found.
- **Workspaces tied to Plasma Activities** (Adapt; M07, M08 [#14]):
  `src/activities`.
- **Add to Calendar and Save as Note** (Adapt; M02, M05, M06): the create-event
  and create-to-do viewer plugins. Verify they load.
- **Plasma colors by default, presets, a color editor, own accent** (Adapt; M07,
  M09): `KColorSchemeMenu`.
- **Blur, opacity, and corner radii** (New; M09): none found.
- **Dividers, tree lines, cards, row styles, account colors** (Adapt; M07, M09):
  message-list themes and folder colors. See M07 item 7's
  [accordion appearance and account colors](../philosophy/design.md#accordion-appearance-and-account-colors-proposed).
- **Fonts per area, spacing, animation speed** (Adapt; M07): font settings under
  Appearance.
- **Versioned theme profiles shared with Plasma Opus** (New; M08): none found.
- **Accent corner on toolbar menu buttons** (New; M09): none found.
- **Impresario names and its profile variable** (Drop; M00 [#47]): replaced by
  the Opus MC identity work.
- **High contrast, 800x600 to 2560x1440, and 200% scale** (Adapt; M09 [#40]):
  nothing measured yet.
- **Accessibility audit** (Adapt; M00 [#40], M09): nothing measured yet.

Design: [theme layers](../philosophy/design.md#theme-layers-and-text-proposed)
and
[preferences and notifications](../philosophy/design.md#preferences-and-notifications-proposed).

## Nextcloud

All Nextcloud features are now **New**, planned under
[M08](../ROADMAP.md#m08-integrations) items 7 and 13, with sign-in under
[M00](../ROADMAP.md#m00-global) item 10. No inherited code was found:

- connecting with a browser sign-in or an app password in encrypted storage, and
  disconnecting;
- browsing folders without blocking mail;
- attaching files or inserting their existing public links;
- saving attachments to Nextcloud without overwriting files;
- transfer progress and **Retry** in the activity view ([R15]);
- the **Send Nextcloud Links?** check before sending;
- listing KDE Online Accounts and the `--nextcloud-share` handoff (also M00).

Nextcloud stays optional and complements opus-fm; see the
[suite boundaries](../philosophy/design.md#plasma-opus-suite). The
[Nextcloud plan](../integrations/nextcloud.md) extends these file workflows with
calendar, tasks, contacts, notes, and news under M08.

## Reliability and release quality

- **Retries with growing delays; offline and sign-in recovery** (Inherited;
  M01): Akonadi resource behavior. Verify.
- **Consistent folder and unread counts** (Inherited; M01): Akonadi collection
  statistics. Verify.
- **Last 30 days of headers first, then batches of 5,000** (Defer; KDE PIM,
  [R23]): the Akonadi IMAP resource cache policy.
- **Search index follows server changes and rebuilds** (Inherited; M01): Akonadi
  search and the IMAP resource. Verify.
- **Workload budgets for large folders and bulk actions** (Adapt; M00 [#36]):
  nothing measured yet.
- **Sanitizer runs** (Adapt; M00 [#36]): the `asan` CMake preset.
- **Every core workflow mapped to a test; AT-SPI scenarios** (Adapt; M00 [#43],
  M09): QtTest suites and the local test services.
- **Release gate, release criteria, caveat triage** (Adapt; M09): the CI lint
  and build jobs.
- **AppArmor profile on Ubuntu** (Drop): Ubuntu is not a supported platform.

Impresario's
[quality documents](https://github.com/mikepadiernos/plasma-impresario/tree/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/quality)
(accessibility, performance, sanitizers, end-to-end coverage, release gate) are
useful templates for the M00 and M09 baselines.

## Command line

- **`-m`, `--mainwindow`** (Inherited): the main window is the default.
- **`-p`, `--profile`** (Adapt; M00 [#47]): the runtime profile namespace.
- **`-c`, `--compose`, `mailto:`** (Inherited): `--composer` and the `mailto:`
  handler.
- **`--attach`** (Inherited): `--attach`.
- **`--message-id`, `mid:`** (New; M01, M08): none found.
- **`--nextcloud-share`** (New; M08 item 13): none found.
- **`-a`, `--addressbook`** (Adapt; M03): open the Contacts feature instead.
- **`-l`, `--log-to-disk`** (Drop): use the Akonadi debugging tools.
- **`--background`** (Inherited): `--startintray`.
- **`--reset-appearance`, `--no-workspace-appearance`** (New; M07): none found.
- **`-v`, `--version`** (Inherited): `--version`.

## Open Impresario issues

Impresario had 154 open issues when it was archived. They carry over by group,
not one by one:

- **M13 refinements:** the header (#306), sliding panels (#307), account checks
  (#382), undo (#383), OAuth grants (#428, #429), Plasma Opus sync (#486, #487),
  and the `pass` plugin (#533). Carry each into the entries above when its
  destination milestone starts.
- **M14 real Plasma session checks** (#315–#319, #469): fold into each
  milestone's acceptance. Drop the Ubuntu sandbox check (#512).
- **M15 Microsoft and Exchange** (#219, #220, #388–#417): defer, as the
  [carryover assessment](../philosophy/inspirations.md#milestone-carryover-assessment)
  decides.
- **Caveats** (labelled `caveat`): use as edge-case checklists; do not copy them
  as Opus MC caveats.
- **Trojitá parser and IMAP bugs** (#546, #548, #558): drop, because the code
  does not carry over.
- **Quality work** (#518, #524, #531): take the test ideas into M00 [#36] and
  M09.

The numbers refer to the
[Impresario issue list](https://github.com/mikepadiernos/plasma-impresario/issues).

## Related documentation

[Upstream KMail inventory](reference.md) | [Roadmap](../ROADMAP.md) |
[Interface design](../philosophy/design.md) |
[Inspirations](../philosophy/inspirations.md#plasma-impresario-refinements) |
[Product scope](../philosophy/scope.md)

[#12]: https://github.com/mikepadiernos/opus-mc/issues/12
[#14]: https://github.com/mikepadiernos/opus-mc/issues/14
[#15]: https://github.com/mikepadiernos/opus-mc/issues/15
[#20]: https://github.com/mikepadiernos/opus-mc/issues/20
[#24]: https://github.com/mikepadiernos/opus-mc/issues/24
[#36]: https://github.com/mikepadiernos/opus-mc/issues/36
[#40]: https://github.com/mikepadiernos/opus-mc/issues/40
[#43]: https://github.com/mikepadiernos/opus-mc/issues/43
[#47]: https://github.com/mikepadiernos/opus-mc/issues/47
[#56]: https://github.com/mikepadiernos/opus-mc/issues/56
[#57]: https://github.com/mikepadiernos/opus-mc/issues/57
[#87]: https://github.com/mikepadiernos/opus-mc/issues/87
[#88]: https://github.com/mikepadiernos/opus-mc/issues/88
[#89]: https://github.com/mikepadiernos/opus-mc/issues/89
[R15]:
  ../philosophy/inspirations.md#r15-inspectable-mail-operations-and-delivery-recovery
[R16]:
  ../philosophy/inspirations.md#r16-explainable-search-and-reusable-message-context
[R17]:
  ../philosophy/inspirations.md#r17-preview-bound-automation-and-quiet-mail-notifications
[R18]: ../philosophy/inspirations.md#r18-network-access-state-and-offline-start
[R19]:
  ../philosophy/inspirations.md#r19-capability-gated-server-behavior-and-submission
[R20]:
  ../philosophy/inspirations.md#r20-account-setup-verification-and-discovery
[R21]:
  ../philosophy/inspirations.md#r21-undo-for-server-changing-moves-and-deletes
[R22]: ../philosophy/inspirations.md#r22-outgoing-mail-and-link-safety
[R23]: ../philosophy/inspirations.md#r23-sync-strategy
[R24]:
  ../philosophy/inspirations.md#r24-scannable-message-rows-and-quick-actions
[R26]: ../philosophy/inspirations.md#r26-optional-mail-tabs-with-safe-placement
[R28]: ../philosophy/inspirations.md#r28-recoverable-spam-handling
