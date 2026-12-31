# Inherited TODO and FIXME markers

Tracking: [#193](https://github.com/mikepadiernos/opus-mc/issues/193).

This file sorts every `TODO`, `FIXME`, and `XXX` marker in `src/` into one of
three decisions. The triage itself changed no code. Follow-up markers fixed
since are listed under [Fixed](#fixed).

## Method

- Search: `grep -rn -E "TODO|FIXME|XXX" src --include=*.cpp --include=*.h`
  on `develop` at `5f8c098`. The search includes `src/**/autotests`, as the
  issue does: it lists a marker in `historyclosedreadermanagertest.cpp`.
- The search returns 69 lines. Two are not markers:
  - `src/autotests/icstransfertest.cpp:26` holds `VTODO`, the iCalendar task
    component, in test data added by `0b173a5`.
  - `src/kontactplugin/kmail/kmail_plugin.cpp:84` holds `XXXXXX`, the
    `QTemporaryFile` name placeholder.
- That leaves 67 markers, the same count as the issue.
- `git blame -L N,N` was run on every one of the 67 lines, not just a sample.
  All 67 come from `ad832a5` (`chore: import KMail baseline`) and have not
  changed since.
- The issue's line numbers are from `5078987`. Later work moved some of them,
  mostly in `kmmainwidget.cpp`, `kmmainwin.cpp`, and `kmkernel.cpp`. The tables
  use the current numbers.

## Decisions

- **Keep:** the comment records upstream intent and does no harm. Leave it.
- **Obsolete:** the comment no longer matches the code. Remove it in a later
  cleanup; the reason is given for each.
- **Follow-up:** the comment points at a problem that affects Opus MC and is
  worth its own issue. The proposed issues are listed after the table.
- **Fixed:** a Follow-up marker whose problem has since been fixed. Its comment
  is gone, and it no longer counts as Follow-up.

The issue offers a third route, sending items upstream to KDE PIM. The
roadmap's [cross-cutting decisions](../ROADMAP.md#cross-cutting-decisions) say
Opus MC does not track upstream KMail or propose changes to KDE PIM, so no item
is marked for upstream. If that decision changes, the Keep items are the
upstream candidates.

## Files

The tables name files without their directory. Each name is unique in `src/`.

- `src/`: `kmmainwidget.cpp`, `kmmainwin.cpp`, `kmkernel.cpp`,
  `kmcommands.cpp`, `kmundoredomanager.cpp`, `kmail_part.cpp`,
  `mailserviceimpl.cpp`
- `src/editor/`: `kmcomposerwin.cpp`
- `src/editor/plugininterface/`:
  `kmailplugineditorcheckbeforesendmanagerinterface.h`,
  `kmailplugineditorconverttextmanagerinterface.cpp`
- `src/job/`: `fillcomposerjob.cpp`, `addemailtoexistingcontactjob.cpp`,
  `createfollowupreminderonexistingmessagejob.cpp`, `createtaskjob.cpp`,
  `removecollectionjob.cpp`, `clearcachejobinfolderandsubfolderjob.cpp`
- `src/searchdialog/`: `searchwindowdialog.cpp`
- `src/dialog/`: `archivefolderdialog.cpp`
- `src/collectionpage/`: `collectionmailinglistpage.cpp`
- `src/folderarchive/`: `folderarchiveagentcheckcollection.cpp`
- `src/historyclosedreader/`: `historyclosedreaderinfo.h`
- `src/historyclosedreader/autotests/`: `historyclosedreadermanagertest.cpp`
- `src/configuredialog/`: `configagentdelegate.cpp`
- `src/userfeedback/`: `plugininfosource.cpp`

## Keep

| Marker | Summary |
| --- | --- |
| `kmmainwidget.cpp:1400` | Intercept the Akonadi Move Item To menu |
| `kmmainwidget.cpp:1668` | Pass a text generator to the Sieve dialog |
| `kmmainwidget.cpp:1793` | Sort the New From Template list? |
| `kmmainwidget.cpp:2318` | Why trash uses its own command |
| `kmmainwidget.cpp:4818` | Expand all threads asynchronously |
| `kmmainwidget.cpp:4837` | Delayed action update can lag selection |
| `searchwindowdialog.cpp:327` | Better test for a search folder |
| `kmail_part.cpp:118` | Empty KParts `save()` |
| `historyclosedreadermanagertest.cpp:129` | Bare marker at the end of a test |
| `historyclosedreaderinfo.h:30` | Store the collection as well? |
| `kmkernel.cpp:1204` | Config sync is not delayed as documented |
| `archivefolderdialog.cpp:73` | Add an explanation label |
| `archivefolderdialog.cpp:122` | Add What's This and tooltips |
| `collectionmailinglistpage.cpp:77` | Add What's This to the handler box |
| `collectionmailinglistpage.cpp:92` | Drop Invoke Handler if actions exist |
| `folderarchiveagentcheckcollection.cpp:46` | Translate month folders? |
| `fillcomposerjob.cpp:86` | `setBody` or an encoded body |
| `fillcomposerjob.cpp:89` | Content-Disposition parameter |
| `addemailtoexistingcontactjob.cpp:42` | No error for a non-contact item |
| `createfollowupreminderonexistingmessagejob.cpp:87` | Refresh open dialog |
| `createtaskjob.cpp:92` | Add a task attribute |
| `removecollectionjob.cpp:129` | Empty branch after the error check |
| `clearcachejobinfolderandsubfolderjob.cpp:81` | Success flag unused |
| `kmcommands.cpp:301` | Smarter fetch check with ETM caching |
| `kmcommands.cpp:470` | Fold `createForward` into this command |
| `kmcommands.cpp:1044` | Use the send-later agent for redirect |
| `kmcommands.cpp:1573` | Progress crypto state for moves |
| `kmcommands.cpp:1708` | Same as 1573 |
| `kmcomposerwin.cpp:39` | Port the D-Bus adaptor |
| `kmcomposerwin.cpp:380` | LDAP activities for the From field |
| `kmcomposerwin.cpp:386` | LDAP activities for recipients |
| `kmcomposerwin.cpp:1226` | Port templates to `ComposerViewBase` |
| `kmcomposerwin.cpp:1392` | Default for delivery confirmation |
| `kmcomposerwin.cpp:1891` | Same setting when loading a message |
| `kmcomposerwin.cpp:2707` | Hide the HTML toggle toolbar action |
| `kmcomposerwin.cpp:2713` | Bare marker in `forceEnableHtml()` |
| `kmcomposerwin.cpp:2788` | Generate the message from plugins |
| `kmcomposerwin.cpp:2793` | Convert text if needed |
| `kmcomposerwin.cpp:2795` | Use the MDA online status |
| `kmcomposerwin.cpp:3976` | Handle a removed templates folder? |
| `kmailplugineditorconverttextmanagerinterface.cpp:31` | Report reformat |
| `kmailplugineditorcheckbeforesendmanagerinterface.h:29` | Pass the body |
| `plugininfosource.cpp:30` | Report the plugin list |

Notes on some Keep items:

- `kmail_part.cpp` is not in any `CMakeLists.txt`, and `src/kontactplugin` is
  not added to the build, so the stub is not compiled.
- `folderarchiveagentcheckcollection.cpp:46`: month folders are named
  `month-year` in digits. Translating the name would stop the agent from
  finding archive folders it made before.
- `plugininfosource.cpp:30` feeds telemetry, which
  [CAVEATS](../CAVEATS.md#rebranding-is-incomplete) says is compiled out
  unless a build supplies Opus MC's own server.
- `kmmainwidget.cpp:4818` and `4837`, `kmkernel.cpp:1204`, and
  `kmcommands.cpp:301` are speed or timing ideas. Act on them only with a
  measured cost from the
  [baselines](quality.md#establish-performance-and-reliability-baselines).
- `kmcomposerwin.cpp:1392` and `1891`: there is no separate setting for
  delivery confirmation, and the commented-out code reuses the MDN setting,
  which would be wrong.

## Obsolete

| Marker | Why |
| --- | --- |
| `kmmainwidget.cpp:2408` | Tag setters are not in `MessageActions` |
| `kmmainwidget.cpp:2457` | Status setters are not in `MessageActions` |
| `kmmainwidget.cpp:4699` | Text already uses `i18nc` |
| `kmmainwidget.cpp:4706` | Text already uses `i18nc` |
| `searchwindowdialog.cpp:115` | Sorting is off while a search runs |
| `searchwindowdialog.cpp:124` | Results use a model view, not items |
| `kmkernel.cpp:904` | Describes msgsender, DCOP, compaction |
| `archivefolderdialog.cpp:162` | Overwrite is already confirmed |
| `kmailplugineditorcheckbeforesendmanagerinterface.h:27` | In params |
| `kmailplugineditorcheckbeforesendmanagerinterface.h:28` | In params |

Details:

- `kmmainwidget.cpp:2408`, `2457`: `MessageActions` now only builds menus and
  holds no tag or status setters. The duplicate that remains is between
  `KMMainWidget` and `KMReaderMainWin`; see
  [code health](quality.md#plan-behavior-preserving-code-health-refinements).
- `kmmainwidget.cpp:4699`, `4706`: both strings are wrapped in
  `i18nc("@action", ...)` and are translatable.
- `searchwindowdialog.cpp:115`: sorting is turned off when a search starts
  and back on when it ends (lines 415 and 581).
- `searchwindowdialog.cpp:124`: `mLbxMatches` is an `Akonadi::EntityTreeView`
  over a model. There is no `QTreeWidgetItem` to subclass.
- `kmkernel.cpp:904`: the commented-out plan relies on a socket-based
  msgsender, DCOP, and folder compaction, none of which exist now.
- `archivefolderdialog.cpp:162`: `slotAccepted()` calls
  `MessageViewer::Util::checkOverwrite()` before it starts the backup.
- `kmailplugineditorcheckbeforesendmanagerinterface.h:27`, `28`:
  `KMComposerWin` passes the identity and the To, Cc, and Bcc addresses in
  `PluginEditorCheckBeforeSendParams`. The body is still not passed, so line
  29 stays under Keep.

## Follow-up

| Marker | What |
| --- | --- |
| `kmmainwidget.cpp:4077` | `expire` action label does not match it |
| `kmmainwidget.cpp:4083` | Same action is never disabled |
| `mailserviceimpl.cpp:120` | Attachment part is always added |
| `searchwindowdialog.cpp:350` | Foreign search folder shows no message |
| `searchwindowdialog.cpp:540` | Asserts instead of a handled error |
| `kmundoredomanager.cpp:160` | Status undo class is never used |
| `kmundoredomanager.cpp:165` | Same class |
| `archivefolderdialog.cpp:111` | Delete after archive looks harmless |
| `archivefolderdialog.cpp:124` | Archive of online IMAP may be partial |
| `configagentdelegate.cpp:215` | Fixed 22 px icon size |
| `kmcomposerwin.cpp:785` | `send(0)` ignores the send setting |
| `kmmainwin.cpp:340` | Status bar label reads rich text |
| `kmmainwin.cpp:402` | Plugin actions not restored on rebuild |

Proposed issues, one per item:

1. **Expire action** (`kmmainwidget.cpp:4077`, `4083`): the `expire` action is
   labeled **Expiration Settings** but expires the folder at once, after an
   optional warning. No `.rc` file places it, yet users can add it from
   **Configure Toolbars**, and nothing disables it for empty or read-only
   folders. Rename it or remove it, and verify with a test of its label and
   enabled state.
2. **D-Bus attachment part** (`mailserviceimpl.cpp:120`): the
   `/MailTransportService` `sendMessage` overload that takes a byte array
   always adds a base64 part with no type or file name, even when the array is
   empty. Add a test of the built message, then skip empty attachments and set
   a type.
3. **Foreign search folders** (`searchwindowdialog.cpp:350`): opening a search
   folder made by another client clears the pattern and only logs a warning.
   Show a message, or show results with editing disabled.
4. **Failed search folder creation** (`searchwindowdialog.cpp:540`): an
   invalid result is checked only by `Q_ASSERT`, so release builds go on and
   save its id. Report the failure and stop.
5. **Unused undo class** (`kmundoredomanager.cpp:160`, `165`):
   `KMUndoInfoChangeStatusItems` has empty `undo()` and `redo()` and is never
   created. Remove it, or implement status undo as a feature under
   [R21](../philosophy/inspirations.md#r21-undo-for-server-changing-moves-and-deletes).
6. **Archive and delete safety** (`archivefolderdialog.cpp:111`, `124`): the
   option to delete folders after archiving looks like any other checkbox.
   Check whether an archive of an online or cached IMAP folder includes
   messages not yet downloaded. Until it is verified, warn or confirm before
   deleting.
7. **Agent button icon size** (`configagentdelegate.cpp:215`): the icon size
   and the width sum use a fixed 22 px. Use the style's metric and check it at
   the scales in
   [accessibility](quality.md#define-accessibility-and-localization-acceptance-criteria).
8. **Default send method** (`kmcomposerwin.cpp:785`): `send(0)` always queues
   the message. Follow `MessageComposerSettings::sendImmediate()`, which the
   redirect command already reads.
9. **Status bar text** (`kmmainwin.cpp:340`): `mMessageLabel` uses Qt's
   automatic text format, so hover text such as a link or address can be read
   as rich text. Set plain text and check that `<user@example.com>` shows as
   typed.
10. **Plugin actions after a GUI rebuild** (`kmmainwin.cpp:402`):
    `slotUpdateGui()` clears plugin actions but does not plug them back, so
    they may vanish after **Configure Toolbars**. This was found by reading the
    code and has not been reproduced. Reproduce it, then add a test.

## Fixed

The line numbers are the triage's.

| Marker | Fix |
| --- | --- |
| `kmmainwidget.cpp:5822` | Full search maps or names quick search terms |

Details:

- **Quick search to full search** (`kmmainwidget.cpp:5822`), fixed in
  [#401](https://github.com/mikepadiernos/opus-mc/issues/401): **Search
  Messages** maps the quick search's terms with
  `KMail::fullSearchFromQuickSearch()`. `size:`, `larger:`, and `smaller:`
  become Size in Bytes conditions, in bytes or K, M, or G up to 2G.
  `older_than:` and `newer_than:` become Date conditions counted back from
  today, in days or d, w, m, or y. `date:` takes an ISO date. `is:unread` now
  becomes the Unread status; before, its condition was empty. The full search
  has no tag condition and cannot find encrypted messages, so `category:` and
  `is:encrypted` are left out, as is any size, period, or date it cannot read.
  The search window names each left-out term, as typed and with why, until the
  next search starts. `quicksearchtofullsearchtest` covers every term type.

## Summary

| Decision | Markers |
| --- | --- |
| Keep | 43 |
| Obsolete | 10 |
| Follow-up | 13, in 10 proposed issues |
| Fixed | 1 |
| Total | 67 |

The total matches the issue's count of 67. The search finds 69 lines; the two
extra are not markers, as described under [Method](#method).
