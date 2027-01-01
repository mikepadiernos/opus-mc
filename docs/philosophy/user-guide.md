# Current user guidance

This page records user-facing behavior verified in the current source. It is not
a complete KMail handbook.

Every section is verified against the current source only. None has been tested
in a live KDE session, so the steps describe what the code does, not tested
instructions. Account-provider instructions are not documented yet. Add them
only after verification against the current implementation and a live KDE
session.

## Account and identity setup

This section is source-verified only. It has not been run in a live KDE
session, so labels and behavior may differ in a real Plasma session. The
account configuration page has four tabs: **Identities**, **Receiving**,
**Sending**, and **LDAP server**. See the
[account configuration page](../../src/configuredialog/configureaccountpage.cpp).

### Provider setup

**Add Mail Account…** in the **Receiving** tab starts the separately installed
`accountwizard` application. If that executable is missing or cannot start,
KMail shows an error. **Custom Account…** in the same menu uses KMail's built-in
account-add flow instead. This repository does not provide provider-specific
server settings, OAuth steps, or presets. They cannot be verified from source,
so use your provider's documentation and the wizard's own help. See the
[launcher](../../src/util.cpp).

On the first start, the app offers to import from another mail program it
finds, or starts the mail account wizard, and then opens the Accounts window,
where calendar, contact, and feed accounts can be added too. **Accounts…** on
the **Settings > Misc > Features** page opens the same window.

### Identities

The **Identities** tab lists identities. Its buttons and right-click menu offer:

- **Add…** creates an identity from **With empty fields**, **Use System Settings
  values**, or **Duplicate existing identity**. The last option copies an
  identity chosen from a list.
- **Modify…** edits the selected identity in the identity dialog.
- **Rename** edits the selected identity's name in the list.
- **Remove** asks for confirmation, then removes the selected identities.
- **Set as Default** makes the selected identity the default. It is disabled
  when that identity is already the default.

When the list grows from one identity to several, KMail turns on the identity
field in the composer headers. Going back to one identity turns it off. The
**Show only identity on current activity** checkbox appears only when Plasma
activity support is enabled.

The context menu hides **Remove** when only one identity exists, but the
**Remove** button stays enabled whenever an identity is selected. Removing the
last identity logs `Attempted to remove the last identity!` and the code then
continues. This review did not trace whether the identity manager refuses that
change, so do not rely on the menu to keep one identity. See the
[identity page](../../src/identity/identityngpage.cpp),
[identity page UI](../../src/ui/identityngpage.ui), and
[new identity dialog](../../src/identity/newidentitydialog.cpp).

### Receiving accounts

Each account on the **Receiving** tab has an options menu with three checkable
items:

- **Include in Manual Mail Check** is on by default.
- **Switch offline on KMail Shutdown** is on by default for POP3 accounts, whose
  resource identifiers begin with `akonadi_pop3_resource`, and off for others.
- **Check mail on startup** is off by default.

**Customize account order** opens a dialog for reordering accounts. See the
[account configuration page](../../src/configuredialog/configureaccountpage.cpp).

### Sending accounts

The **Sending** tab lists outgoing accounts, and its label asks you to add at
least one. Below the list:

- **Confirm action**, under **Before sending**, is stored as
  `ConfirmBeforeSend`. When it is on, the prompt reads "About to send email…"
  with **Send Now** and **Send Later** buttons. Cancel sends nothing. A send
  started with the send shortcut can show the prompt too, when a separate
  setting is on. See the
  [composer send path](../../src/editor/kmcomposerwin.cpp) and the
  [undo send delay list](../../src/undosend/undosendcombobox.cpp).
- **Check spelling** is stored as `CheckSpellingBeforeSend`.
- **Send messages in outbox folder** offers **Never Automatically**,
  **On Manual Mail Checks**, and **On All Mail Checks**.
- **Default send method** offers **Send Now** and **Send Later**.
- **Enable Undo Send** turns on a delay selector with 10, 20, 30, 40, and 50
  seconds, and 5 minutes.

See the [account configuration page](../../src/configuredialog/configureaccountpage.cpp).

## Mail workflows

This section is source-verified only. It has not been run in a live KDE
session. Send Later, snooze, follow-up reminders, filter execution, and
indexing run in separate Akonadi agents. This repository starts or calls them
but does not contain them, so their results are not verified here. For
archiving, see [Deletion and folder archives](#deletion-and-folder-archives).

### Reply and forward

The reply items are **Reply…**, **Reply to All…**, **Reply to Author…**,
**Reply to Mailing-List…**, and **Reply Without Quote…**. Their default
shortcuts are R, A, Shift+A, L, and Shift+R. **Forward** offers **Inline…**,
**As Attachment…**, and **Redirect…**. See the
[message actions](../../src/messageactions.cpp).

### Send later and undo send

The composer offers **Send Later** and **Send Later Via**. The Send Later
dialog is used only when the send-later agent is registered and enabled. See
`sendLaterRegistered()` in the
[composer](../../src/editor/kmcomposerwin.cpp).

When **Confirm action** is on under **Before sending**, KMail asks "About to
send email…" with **Send Now** and **Send Later**. **Cancel** sends nothing. A
send started with the send shortcut can show the same prompt when its separate
setting is on. See `confirmBeforeSend()` in the
[composer](../../src/editor/kmcomposerwin.cpp).

With **Enable Undo Send** on and the send-later agent registered and enabled,
a sent message is scheduled for the chosen delay: 10 to 50 seconds, or 5
minutes. Opus MC then shows a persistent desktop notification with an **Undo
send** action. Choosing it removes the scheduled send, and a timer closes the
notification. See the [undo send job](../../src/undosend/undosendcreatejob.cpp).
The notification depends on the desktop notification service, which has not
been verified.

If the agent is not registered, the composer saves the message to the Outbox
without a scheduled time, so no undo window applies. This is inferred from the
send path in the [composer](../../src/editor/kmcomposerwin.cpp), lines
2800-2812.

### Follow-up reminders

**Add Followup Reminder…** and **Followup Reminder Messages…** appear only when
the `akonadi_followupreminder_agent` is available. See the
[message actions](../../src/messageactions.cpp), lines 82, 92, and 111. The
reminder is created from a date, a to-do collection, the To address, and the
Subject. See the
[reminder job](../../src/job/createfollowupreminderonexistingmessagejob.cpp).
The reminder dialog and agent are external. Not verified: when a reminder
fires, and where it appears.

### Snooze

Snooze requires `akonadi_snooze_agent`. See the
[snooze utilities](../../src/snooze/snoozeutil.cpp). The **Snooze** menu offers:

- **One hour later** and **Eight hours later**, counted from now.
- **Tomorrow**, at 08:00 local time.
- **Next week**, at 08:00 on the next Monday. On a Monday, it is one week
  later.
- **Custom…**, which opens **Snooze Until** with a **Wake up on:** date and
  time field. See the
  [snooze menu](../../src/snooze/snoozemenu.cpp).

Messages cannot be snoozed in Drafts, Outbox, Templates, or the snooze folder.
A wake-up time that is not in the future does nothing. See
`canSnoozeInCollection()` in the
[snooze utilities](../../src/snooze/snoozeutil.cpp) and the
[message actions](../../src/messageactions.cpp).

Snoozed messages are hidden from normal folders until their wake-up time. That
comparison uses UTC. They appear in the **Snoozed** collection. See the
[snooze filter](../../src/snooze/snoozefilterproxymodel.cpp) and the
[collection pane](../../src/widgets/collectionpane.cpp). Not verified: whether
the agent moves messages back to their folder at wake-up time. This repository
does not show it.

### Filters

- **Configure Filters…** in the Settings menu opens the filter dialog.
- **Manage Sieve Scripts…** opens Sieve script management. It was not traced
  further.
- **Create Filter** offers **Filter on Subject…**, **Filter on From…**,
  **Filter on To…**, and **Filter on Cc…**. Message actions add **Filter on
  Mailing-List…**. See the [main widget](../../src/kmmainwidget.cpp), lines
  3285-3308, and the [message actions](../../src/messageactions.cpp), line 81.
- **Apply All Filters** runs on the selected messages. **Apply Filters on
  Folder** and **Apply Filters on Folder and All its Subfolders** run on a
  folder. See the [main widget](../../src/kmmainwidget.cpp), lines 3546-3567.
- **Filter Log Viewer…** starts an external component. See the
  [main widget](../../src/kmmainwidget.cpp), lines 3081-3085.

Rules are executed by the external `mailfilteragent`, which this repository
starts or calls. Its behavior has not been verified in a live session.

### Search

- **Find Messages…** opens the search dialog. On a search folder, the item is
  labeled **Edit Search…**. See the
  [main widget](../../src/kmmainwidget.cpp), lines 3151 and 4205.
- **Set Focus to Quick Search** moves focus to quick search. Its default
  shortcut is Alt+Q. See the [main widget](../../src/kmmainwidget.cpp), lines
  3694-3700.
- In the **Find Messages** dialog, the **Search** button changes to **Stop**
  while a search runs.
- Results go to a search folder named in the search folder field. The default
  name is **Last Search**. Choosing an existing search folder updates it as a
  persistent search. See the
  [search dialog](../../src/searchdialog/searchwindowdialog.cpp).
- A search folder made by another program opens read only: the dialog says it
  cannot edit that search, shows its results, and turns off the rules, the
  folders, the name, and **Search**.
- The **Search** toolbar above the message list holds the search field, with its
  clear button and **Show or Hide search command line**; the field searches the
  current folder, or the current tab's when tabs are on, as before. Every
  search and filter setting is in **Settings > Configure KMail… > Appearance >
  Message List > Search and Filters**, and in one menu besides: right-click a
  toolbar to move it below the list, change its icon size, show labels, edit
  its items with **Configure Toolbar…**, or restore its default; showing and
  hiding is in **View > Search and Filters**. **Show Search Toolbar**
  (**Ctrl+H**) is the one setting that shows and hides the search field;
  changing it in the menu or in Settings updates the other. It replaces KMail's
  **Show Quick Search Bar**: a quick search bar you had hidden stays hidden, and
  **Ctrl+H** moves to this setting, though a different shortcut you had given
  the old entry must be set again. Hiding the toolbar hides the field, and
  **Set Focus to Quick Search** (**Alt+Q**) shows it again. Removing the field
  from every toolbar puts it back above the list, where the same setting still
  hides it. The field can also be added to another toolbar, such as the Status
  Filters toolbar, which then shows it. **Lock Search**, which
  keeps the search when you change folders (also Alt+Shift+Q in the field), and
  **Saved Filters**, which applies, saves, or configures saved searches, are in
  **View > Search and Filters**. The status filters, **Unread** through **Ham**,
  are there too, and from there in a **Status Filters** toolbar, which is off by
  default: **Show Status Filters Toolbar** in that menu turns it on, between the
  Search toolbar and the list. Its menu offers the same choices. Moving,
  editing, or hiding either toolbar does not change the active search or
  filters. **Configure Toolbar…**, in a toolbar's menu or next to it in
  Settings, also while it is hidden, edits its items: add any action, a
  separator, or a spacer before the selected item, remove items, move them up or
  down, or choose **Restore Default**.
  See the [search field](../../src/widgets/searchfieldaction.cpp) and the
  [status filters](../../src/widgets/statusfilteractions.cpp).
- **View > Search and Filters > Show Filter Tabs** adds tabs below the message
  list: **All**, **Unread**, **Flagged**, and **With Attachments**. Choosing a
  tab sets the status filters to its own, so it only narrows the folder shown;
  it never moves mail or changes flags, and the tab follows when you set filters
  another way. While the tabs are on, they replace the Status Filters toolbar,
  which comes back as it was when you turn them off. Right-click the tabs, or
  use Settings, to move them above the list or hide their labels to show icons
  only; hiding the tabs keeps the active filter. **Save Current Filter as
  Tab…**, in that menu or in **View > Search and Filters**, keeps the current
  search text and status filters as a new tab; choosing it later puts both
  back. Right-click a tab other than **All** to rename or close it, drag tabs
  into another order, and choose **Restore Default Tabs** for the original
  four. Closing a tab does not change the list or any mail.
- Right-click a tab other than **All** and choose **Tab Color** to mark it
  with a color, or **None**, the default, to remove it. The color is a stripe
  at the tab's edge beside its icon and label, so tabs never differ by color
  alone. A light color gets a dark outline so it stays visible, and when the
  system asks for high contrast every stripe is outlined and wider.
- **View > Search and Filters > Next Filter Tab** (**Alt+Page Down**) and
  **Previous Filter Tab** (**Alt+Page Up**) step through the tabs, wrapping at
  the ends; mail tabs keep **Ctrl+Page Down** and **Ctrl+Page Up**. With the
  tabs focused, **Left** and **Right** step, and **Home** and **End** go to the
  first and last tab. When the tabs do not fit, arrow buttons at the end of the
  strip scroll it.
- Each folder remembers its filter tab: choose **Unread** in one folder and
  **Flagged** in another, and each shows its own tab when you come back.
  Choosing **All** clears the folder's choice. When a folder cannot use its tab,
  such as a tab with a search where the search field is not available, or a
  folder that holds only other folders, the folder shows **All** and the status
  bar says why; the folder keeps its tab for when it can be used again. While
  **Lock Search** is on, the search and filters stay as they are in every
  folder. Tabs are remembered only while they are shown. See the
  [filter tabs](../../src/widgets/filtertabbar.cpp) and
  [each folder's tab](../../src/widgets/filtertabmemory.cpp).
- **View > Search and Filters > Classic Search Row** puts the search field,
  **Lock Search**, **Saved Filters**, and the status buttons back together in
  one row above the list, as in KMail. The Search and Status Filters toolbars
  and the filter tabs are hidden meanwhile and their entries disabled, except
  **Show Search Toolbar**, which shows and hides the row; turning it off brings
  them back as they were. The menu's filters work either way.
- Remote search is disabled in this dialog.
- The dialog warns when no folders are selected, when no condition is defined,
  when the selected folders are empty or not indexed, and when a **Contains**
  condition has fewer than four characters.
- If some folders are not indexed, the **Incomplete index** dialog lists them.
  **Reindex** waits for the indexer to finish. **Search Anyway** continues
  without reindexing. See the
  [incomplete index dialog](../../src/searchdialog/incompleteindexdialog.cpp).

### Threads and selection

- **Go > Next Thread** (**Alt+Down**) and **Go > Previous Thread** (**Alt+Up**)
  select the first message of the next or previous thread, across date groups.
  In a list without threading they step by message. While an account header in
  the folder list has focus, **Alt+Up/Down** still reorders accounts.
- **Edit > Select Thread** selects every message of the current thread. **Edit >
  Select Similar Messages** selects every message with the current subject,
  ignoring **Re:**, **Fwd:**, and their common translations. **Edit > Invert
  Selection** flips the selection of the messages you can see; collapsed
  replies are left alone. These have no default shortcuts; set them in
  **Configure Keyboard Shortcuts**.
- See the [selection commands](../../src/widgets/messagelistselection.cpp).
  They are covered offscreen by `messagelistselectiontest` and not yet run in a
  live session.

## Message safety

The Security settings include a **Prefer HTML to plain text** option. KMail's
own UI warns that rendering HTML increases exposure to renderer security issues,
recommends preferring plain text, and allows a folder-level override. Loading
external references from the Internet is separately configurable; the UI
describes it as disabled by default. See the
[security settings UI](../../src/ui/securitypagegeneraltab.ui).

### Message format tabs

**HTML** and **Plain Text** tabs sit above the message instead of the old
vertical format control. The effective default format is first and initially
selected; folder preferences take precedence over the global setting. Switching
tabs keeps their order and does not save a new default. Opening another message
returns to its default. Messages with a calendar part also offer **Calendar**.

When a message has no HTML part, the **HTML** tab is hidden and only
**Plain Text** (and **Calendar**, if present) is shown. This is on by default.
To keep the **HTML** tab for every message, turn off **Hide the HTML tab for
plain-text messages** in **Settings > Appearance > Layout**, in the Reader
section. Messages that may gain HTML after decryption keep the tab.

The tabs use flat, centered labels with a darkened theme accent in dark themes,
and native styling in light or high-contrast themes. They support keyboard
navigation and do not enable loading external references when switching formats.

Security settings also expose warnings for sending unsigned or unencrypted
messages. These are configurable controls, so do not assume a warning is enabled
for every identity or installation. The same page explains that storing sent
messages encrypted can make them unreadable if a required certificate expires;
review that setting against your retention and recovery needs. See the
[encryption settings UI](../../src/ui/securitypageencryptiontab.ui).

## Deletion and folder archives

When message-deletion confirmation is enabled, KMail's confirmation warns that
deleted messages cannot be restored. Treat deletion as permanent unless you have
independently verified a recoverable copy. The warning is implemented in the
[message deletion flow](../../src/kmmainwidget.cpp).

KMail also warns that removing attachments from a cryptographically signed
message invalidates its signature. Preserve the original message when its
signature matters; see the
[attachment deletion flow](../../src/kmmainwidget.cpp).

The **Archive Folder** dialog writes a local archive in ZIP, TAR, TAR.BZ2, or
TAR.GZ format. It includes a **Delete folder and subfolders after completion**
option when the selected folder permits deletion and recursive archiving is
enabled. With that option on, **Archive** asks you to confirm first, and
**Cancel** is the default. For a folder on a mail server, such as IMAP, the
dialog warns that mail which reached the server since the folder was last
checked is not archived, so check it for new mail first. Message contents not
stored on this computer are downloaded while archiving; if the account is
offline, archiving stops with an error and deletes nothing. Deleting such a
folder also deletes it on the server. Leave the option off unless deleting the
source folders is intended, and verify the resulting archive before relying on
it. See the
[archive dialog implementation](../../src/dialog/archivefolderdialog.cpp).

**Expire Old Messages Now** deletes or moves the current folder's old messages
at once, as its expiry settings say, after asking you to confirm. No menu holds
it; add it to a toolbar with **Configure Toolbars…**. It is off for an empty
folder, a search folder, and a folder whose messages you may not delete. Set a
folder's expiry rules with **Expire…** in its context menu. See the
[expire action](../../src/widgets/expirefolderaction.cpp).

## Folder list and main toolbar

The behavior in this section is verified in source and covered by offscreen
tests only; it has not been checked in a real Plasma session.

### Accordion folder list

The folder list opens as accordions: **Unified Mailboxes**, **Snoozed**, and
**Local Folders** are pinned first, followed by accounts, and one section is
open at a time. Focus a header and press **Enter** or **Space** to open or close
it. Reorder accounts by dragging an account header onto another, with
**Alt+Up/Down**, or with **Move Account Up/Down** in the header's context menu.
Disable **View > Accordion Folder List** to return to the Classic folder tree;
the choice is saved, and **Settings > Configure KMail… > Appearance > Layout >
Show** lists it too. **View > Folder Sections** shows or hides **Unified
Mailboxes**, **Snoozed**, **Local Folders**, and each account section in
accordion mode; hiding the open section opens the next shown one. Hidden
sections keep their mail, folders, and counts, and stay hidden after a restart.
**Rename Account…** in an account header's context menu, or **F2** on the
header, changes the account's name on this computer; nothing on the server is
renamed. **Account Color** in the same menu fills the header with a color from
the palette or a custom one, with black or white text, whichever is easier to
read; **None**, the default, follows the theme. With high contrast turned on in
System Settings, the color shows as a stripe at the header's edge. See the
[folder accordion implementation](../../src/widgets/folderaccordion.cpp).

Calendar's calendars, Tasks' lists, Contacts' address books, Notes' folders,
and News' feeds use the same accordion: each account or source is a section
under its header, one open at a time, in its color and with its name from the
Accounts window. A header counts what it holds and how many are hidden, such as
**(3 calendars, 1 hidden)**. The keys are Mail's: **Up** and **Down** go
through the open section and on to the next header, **Left** on an entry at the
top goes to its header, **Enter** or **Space** on a header opens or closes it,
and **Left** on a header opens **Go To**. The **Menu** key, or a right-click, on
a header offers **Open Calendar** (or list, address book, or folder), **Show**
for a section that is itself a calendar or list, the section's actions,
**Rename Account…**, and **Account Color**. Each feature saves its open section
and account order on its own. To return to the plain tree, turn off
**Accordion Calendar List** in Calendar's **View Options**, **Accordion Task
Lists** or **Accordion Address Book List** in Tasks' or Contacts' **More**
menu, **Accordion Feed List** in News' **More** menu, or **Accordion Folder
List** in the menu of Notes' folder list. Calendar, Tasks, Notes, and Contacts
pin views above their sources, described under [Calendar](#calendar),
[Tasks](#tasks), [Notes](#notes), and [Main toolbar](#main-toolbar) for
Contacts; News pins All Unread and Starred.

### Going to folders

**Go > Go to Folder…** (**J**) searches all folders and opens one. Below it,
**Inbox**, **Drafts**, **Sent**, **Archive**, **Junk**, and **Trash** open that
folder of the current folder's account. The folders come from the account's
settings: the identity's drafts and sent-mail folders, the account's trash, its
archive settings, and folders the server marks, never from folder names alone.
An entry the account has no folder for is disabled, and its tooltip says where
to set it up. **Go > Next Unread Folder** and **Previous Unread Folder** wrap
around the folder list. Each of these moves the focus to the message list. Give
any of them a shortcut in **Settings > Configure Keyboard Shortcuts…**.

### Moving between columns

The folder list, the message list, and the preview are columns. **Right** moves
to the next column and **Left** back, once the selected entry has nothing to
open or close in place: a folder or thread with children still opens first and
closes last. Each column keeps its selection and scroll position. Calendar
(calendars, agenda or month, and details), Tasks (lists, tasks, and details),
Notes (folders, notes, and the editor), News (feeds, articles, and the reader),
and Contacts (address books, contacts, and the viewer) work the same way. With
**Go > Vim-Style Navigation Keys** on, **h**, **j**, **k**, and **l** act as
Left, Down, Up, and Right in these columns; while a list has focus they replace
single-key shortcuts such as **J**. Search fields and other text keep every key.
**Go > Navigation Letters…** chooses other keys for Left, Down, Up, and Right:
one letter, digit, or punctuation key typed without Shift for each, all
different, with **Restore Defaults** for h, j, k, and l. Choosing them turns
Vim-Style Navigation Keys on, and the **Go To** and **Write To** lists use them
too.
**F6** and **Shift+F6** go to the next and previous column from anywhere in
them, also from a search field, and wrap around from the last to the first.
**Escape** in the preview or details returns to the list.
In Mail, **Space** in the folder list starts a new message, as **New Message**
does; **Enter** on a message shows it in the preview and moves there, while a
double-click still opens it in its own window; and **Enter** in the preview
starts a reply, unless a link or button in the message has focus. With the
preview turned off, Enter opens the message's window as before, and in Drafts,
the outbox, and Templates it still edits or uses the message. These only open a
composer; nothing is sent until you send it.
**Space** in the preview opens **Write To**, the people on the message: each
From, Reply-To, To, and Cc address once, with its name, address, and roles.
**Up** and **Down** (or **j** and **k**) move, **Ctrl+Space** marks several
people, and **Enter** opens a message to the marked people, or to the chosen one
when none is marked, from the folder's identity; a double-click writes to one
person. **Escape**, **Left**, or **h** go back to the message. Nothing is added
to an address book, and a link or button in the message keeps its Space.
Right-clicking an address in a message offers **Edit contact…** when that
person is in an address book that allows changes. In a read-only address book
it offers **Show Contact** instead, which shows the contact without changing
it.
**Right** in the preview opens the message's attachments beside it, when it
has any. **Up** and **Down** (or **j** and **k**) choose one, and the pane to
its right previews it: pictures are shown, text and HTML appear as plain text,
and other files show their name, type, and size. Choosing an attachment never
opens it: **Open** (or Enter, or a double-click) opens it in its application,
and **Save As…** saves it; files that could run as programs are only saved.
**Left** goes back to the message, **Close** hides the attachments, and they
close when you choose another message. A message still loading, or not
available offline, says so.
With **View > Folder Columns** on, the folder list shows the accounts and their
folders without opening subfolders under them: choosing a folder that has
subfolders opens them in a column beside the messages, and choosing one of
those opens its own, to any depth, with the folder's path above them. **Right**
on a folder with subfolders moves into their column, and at a folder without
any it moves to the messages; **Left** goes back one column, choosing that
folder again. Each column keeps what you chose in it, choosing a folder higher
up replaces the columns after it, a folder chosen another way, such as with
**Go to Folder**, opens the columns along its path, and the columns slide
sideways when the window is narrow. It is off by default; turning it off opens
the folders in the folder list again as they were.
**View > One Column at a Time** shows only the column you are in, in every
feature, for small windows or reading without distraction. **Right** and
**Left** (or your navigation letters) slide to the next or previous column,
each keeping its selection and scroll position, and a bar above the columns
names them, such as **Folders > Messages > Message**, with the current one
marked; click a name to go there. A folder list or preview you turned off
stays off. Mail keeps its pane sizes from before, so turning it off brings the
usual layout back. It is off by default. **View > One Column When Narrow**
does the same by itself while the window is narrower than about 100
characters, and shows every column again once it is a little wider than that.
The other features follow the same pattern: **Space** in Contacts' address
books or Notes' folders starts a new contact or note, and **Enter** on a
contact, note, article, or task (in the list or table) moves to its viewer,
editor, reader, or details. In News, Space stays **Read On**. Buttons, boxes,
and check boxes keep their own Enter and Space, so Space still shows or hides a
calendar or task list.
**Left** in a feature's first column, once nothing there is left to close,
opens **Go To**, a list of the features with the current one chosen: **Up** and
**Down** (or **j** and **k**) choose without switching, **Enter** switches to
the chosen feature and focuses its first column, and **Escape**, **Right**, or
**l** go back where you were. Features that are not available are dimmed, and
choosing one says why.
**Settings > Configure Keyboard Shortcuts…** lists every shortcut, with a
search field.

In an account's Trash or Junk folder, **Folder > Move All Messages to Trash**
becomes **Empty Trash** or **Empty Junk**: after asking, it deletes the folder's
messages instead of moving them.

### Showing and hiding main window areas

The **View** menu shows or hides the **Menubar**, the **Main Toolbar** (the
sidebar), the **Folder List** with any favourite folders, the **Message
Preview**, and the **Statusbar**; every area is shown by default and choices
survive a restart. Hiding the message preview sets **Settings > Configure
KMail… > Appearance > Layout > Message preview pane** to hidden, and showing it
again restores the position it had. The same page's **Show** group lists the
menu bar, main toolbar, folder list, status bar, **Accordion Folder List**, and
the folder sections, which it enables, applied on **Apply** or **OK**. With the
menu bar hidden, use the hamburger menu or **Ctrl+M** to show it again.

| Area                      | Default shortcut |
| ------------------------- | ---------------- |
| Main toolbar (sidebar)    | Ctrl+Alt+1       |
| Folder list               | Ctrl+Alt+2       |
| Message preview           | Ctrl+Alt+3       |
| Status bar                | Ctrl+Alt+4       |
| Unified Mailboxes section | Ctrl+Alt+5       |
| Snoozed section           | Ctrl+Alt+6       |
| Local Folders section     | Ctrl+Alt+7       |
| Menu bar                  | Ctrl+M           |

Each shortcut shows a hidden area or hides a shown one. Change them, or give an
account section its own shortcut, in **Settings > Configure Keyboard
Shortcuts…**.

### Settings and their menus

Every setting is in **Settings > Configure KMail…**, and at most one menu
offers it too, with the same name:

- **View > Folder Icon Size** and **Appearance > Layout > Folder icon size**
  size the folder list's icons: 16 px by default, 22 px, or 32 px. The
  Classic folder tree's column header menu offers its columns, **Folder
  Tooltips**, and **Sort Folders**, but no longer an icon size.
- **View > Accordion Folder List** is also in **Appearance > Layout > Show**.
- **Configure Toolbars…** is in each toolbar's context menu and, for the main
  window, in **Appearance > Layout > Sidebar**; the Settings menu no longer
  lists it.
- In the composer, **View > Show Main Toolbar** and **View > Show Text
  Direction Toolbar** replace KDE's **Settings > Show Toolbar**; the HTML
  toolbar follows **Formatting (HTML)**. **Composer > General > Composer**
  lists the same toolbars, with **Configure Toolbars…**.
- A message opened in its own window has **View > Show Main Toolbar**, also in
  **Appearance > General > Message Window**, with **Configure Toolbars…**.
  These two pages act on the most recently opened composer or message window
  and say how to open one when none is open.
- **View > Use Fixed Font** (**X**) and **View > Disable Emoticons** are saved
  settings, also in **Appearance > General > Message Window** as **Use fixed
  font** and **Disable emoticons**.
- **View > Message List** chooses the **Opus MC** or the **Classic** message
  list, also **Appearance > Message List > Message list**; with the Classic
  list it also keeps the tab commands. Sorting, aggregation, and theme are in
  the Classic list's column header menu, and aggregation and theme in
  **Appearance > Message List** as **Aggregation** and **Theme**.

See [#408](https://github.com/mikepadiernos/opus-mc/issues/408).

### Finding actions

**Help > Find Action…** (Ctrl+Alt+I) lists the window's actions by name with
their shortcuts; type part of a name and press Enter to run it.

### Main toolbar

The main toolbar's default buttons are the hamburger menu, **Mail**,
**Calendar**, **Contacts**, **News**, **Tasks**, **Notes**, **Sync**, and the
**Application** menu. **Mail**, **Calendar**, **Contacts**, **News**,
**Tasks**, and **Notes** are available.
**Contacts** replaces the mail view with the address book: address books on the
left, a searchable list of contacts and groups, and the selected entry on the
right. **Mail** returns to your mail as you left it. **New Contact…** and **New
Group…** add an entry to the chosen address book, and **Edit…** (or a
double-click) and **Delete…** change the chosen one; changes are saved on this
computer at once and sent when the account is online again. **Write Email…**
opens a message to the chosen contact, or to everyone in the chosen group, and
right-clicking a contact also copies its email address or phone number, and
**Move To** or **Copy To** puts it in another address book that takes it,
such as from Local Address Book to a Nextcloud one.
Above the address books, **All Contacts** lists the contacts and groups of
every address book and **Favorites** the contacts you marked, each with its
count; the search still applies. Right-click a contact and choose **Add to
Favorites** or **Remove from Favorites**; favorites show a star and are kept on
this computer. Choosing an address book lists its contacts again, and **Down**
from **Favorites** goes on to the first address book header.
**More > Import vCard…** adds the contacts of a `.vcf` file to the chosen
address book, and **Export vCard…** saves the listed contacts to one.
**More > Find Duplicates…** looks through the chosen address book for contacts
with the same email address, the same phone number, or the same name, and
lists each set with why it matched. Tick the sets to merge; the contact in
bold is kept, the most complete one at first, and **Keep This One** or a
double-click keeps another. **Merge…** asks first, then saves a vCard of every
contact involved under `contact-merges` in the app's data folder, adds the
others' addresses, numbers, links, tags, and notes to the kept contact, fills
its empty fields, and deletes the others. Groups that listed them list the
kept contact instead. To undo a merge, import that file. Address books that do
not allow changing and deleting contacts cannot be merged.
**Address Book** in
the menus still opens the separate address book application. While Contacts
is shown, mail keyboard shortcuts do nothing, so they cannot act on mail you
cannot see. **Sync** checks mail in
every account. The **Application** menu holds **Accounts…**, **Network**,
**Activities**, **Folder History…**, and, while debug logging is on, **Logs…**.
**Accounts…** opens the Accounts window, as do **File > Accounts…** and
**Settings > Accounts…**. Accounts are added there, with **Add Account**; the
Settings menu no longer has an **Add Account…** entry. The window lists every
account, the areas it serves, such as Mail or Calendar, and whether it is ready,
syncing (with how far it is, such as **Syncing 45%**), offline, needs sign-in,
or needs attention, with how many changes made on this computer still wait to
be sent and how many conflicts it had. **Last Synced** says when the account
last finished syncing without an error, such as 10:42 or **Yesterday at
18:05**; it is kept on this computer, so it shows offline too. An account
whose server refused its sign-in has **Sign In Again…**, which opens its
settings and then syncs it; Gmail accounts always have it, and sign in through
the browser.
Areas that are off are marked, and their accounts stay listed. A calendar
account that keeps only recent events says so, with **Keep Everything Offline**
to download the whole calendar. For the selected account, **Sync Now** syncs it
at once, **Work Offline** or **Work Online** stops or resumes its syncing while
its changes wait on this computer, **Settings…** (or a double-click) opens its
settings, **Rename…** (or **F2**) changes its name on this computer, **Color**
sets its account color, and **Remove…** removes it after asking; the server is
not changed. **Local Folders**, **Local Feeds**, **Local Calendar**, **Local
Address Book**, and **Local Notes** need no account and cannot be renamed or
removed: they are where mail, feeds, events, tasks, contacts, and notes go when
no account is chosen. Local Calendar and Local Address Book are made the first
time Calendar, Tasks, or Contacts opens, keep their data on this computer, and
take over an existing local calendar file or Personal Contacts instead of making
a second one. If one cannot be made, the workspace says why; see
[Missing calendar or contacts backend](#missing-calendar-or-contacts-backend).
**Add Account** starts the mail account wizard, adds a Google or Nextcloud
account, or adds another kind of account. The window stays open beside the main
window and follows changes as they happen.

**Add Account > Google Account…** sets up Gmail and Google's calendars,
contacts, and tasks for one address. Enter the address, untick anything you do
not want, and choose **Add Account**. For calendars, contacts, and tasks a
settings window opens: choose **Configure…**, sign in in the browser, pick the
calendars and task lists, and confirm; cancelling adds nothing. A second window
then guides the mail sign-in, because Google grants the two separately: choose
**Open Sign-In Page**, choose the same address in the browser, and allow access
to your mail. The window waits for Google, and **Open Page Again** brings the
page back if you closed or missed it. The Gmail account is added once Google
confirmed the sign-in; cancelling adds no mail account. If Google later refuses
the account, for example after you changed your password, select it and choose
**Sign In Again…**; **Sign In…** in Mail Operations does the same.
Every message is downloaded for reading offline, and sending uses the same mail
sign-in. An outgoing account or identity the address already has is kept. A
service already added for the address cannot be chosen again. A Google account
in KDE's **Online Accounts** settings is not used: it gives no access to mail,
and the accounts made here do not appear there.

**Add Account > Nextcloud Account…** signs in to your Nextcloud once for every
service. Enter the server address and choose **Sign In in Browser…**; grant
access on the page that opens. The window then lists what the server offers,
all selected: **Calendar and Tasks**, **Contacts**, **News**, **Notes**, and
**Deck**. Untick any you do not want, then choose **Add Account**. Calendars,
task lists, and address books become one account that keeps every event
offline, and News, Notes, and Deck each become their own account; one you
already have for the same user and server is kept and takes the new sign-in.
Deck boards show in Tasks (see [Tasks](#tasks)). The password Nextcloud creates
for Opus MC is kept in the system keychain. Nothing is downloaded until you
add the account (see [Nextcloud](../integrations/nextcloud.md)).

If you added Nextcloud or ownCloud in KDE's **Online Accounts** settings,
**Add Account > Nextcloud from Online Accounts…** uses that account instead of
a new sign-in. The first time, it asks whether Opus MC may read those
accounts; nothing is read before you agree. Choose one, and the same service
list opens. Opus MC keeps its own copy of the password, and removing the
accounts made this way never revokes it, so the desktop account keeps
working. The entry is there only when Opus MC was built with KDE Online
Accounts support. Removing the last
account that uses a sign-in offers **Remove and Revoke Access**, which also
stops its password working on the server; **Remove Only** leaves that to you in
Nextcloud under Personal settings › Security.
**Activities** opens Mail Operations: syncing, sending, and filtering jobs,
newest first, with their account, progress, and outcome. A failed job keeps its
error until you choose **Dismiss**, also after a restart; **Retry** syncs the
account or sends the outbox again, **Sign In…** opens the account's settings,
and **Review Rule…** opens the filter log. **Cancel** stops a running job that
can be stopped; work already done on the server is kept. **Clear Finished**
removes the jobs that are done. **Details…**, a double-click, or the job's
context menu opens its details: what it does, its account, state and progress,
its full status or error, when it started and ended, and how long it took. The
details follow a running job, stay readable after the job leaves the list, and
**Copy** puts them on the clipboard, such as to report a problem. The menu entry
says how many jobs run or failed. This is unrelated to Plasma Activities. The
inherited buttons, such as New Message, Reply, and Forward, are no longer on the
toolbar by default; add them back with **Configure Toolbars…** in the toolbar's
context menu or in **Settings > Configure KMail… > Appearance > Layout >
Sidebar**. See
the [toolbar actions](../../src/widgets/maintoolbaractions.cpp) and
[toolbar definition](../../src/kmmainwin.rc).

**Settings > Configure KMail… > Appearance > Layout > Sidebar** sets the
toolbar's icon size (16 to 64 px), **Show labels beside icons**, and **Restore
Default** (22 px icons without labels). Changes survive a restart; the toolbar's
position is not changed. See the
[sidebar settings](../../src/configuredialog/sidebarsettingswidget.cpp).

Icons of the same size are drawn at the same visible size, whichever icon theme
draws them, so a toolbar's icons line up even where the theme draws some of
them larger. **Settings > Configure KMail… > Appearance > Layout > Icons**
turns this off with **Normalize icon sizes**, so every icon is drawn at its
native size, or limits it to the main toolbar and sidebar, other toolbars, the
status bar, menus, the folder list, the Settings page list, or everywhere else.
The message list's own icons are not changed. See the
[icon settings](../../src/configuredialog/iconnormalizationsettingswidget.cpp).

**Settings > Configure KMail… > Appearance > Colors > Color scheme** is
**Plasma (automatic)** by default: the app uses the color scheme and accent
color set for the whole desktop in System Settings, and follows them when they
change. Outside Plasma the same entry is called **Automatic** and picks Breeze
or Breeze Dark to match the system's light or dark preference. Choose any
installed scheme to give the app its own colors; this is the same choice as
**Settings > Window Color Scheme**, and each shows what the other chose. With a
chosen scheme, **Use the Plasma accent color**, on by default, keeps Plasma's
accent for the selection, focus and hover outlines, and links, as Plasma's own
color settings do, made lighter or darker where a link would be hard to read.
Turn it off for the scheme's own colors. When Plasma takes its accent from the
color scheme, or from the wallpaper, the app follows that too. See the
[accent](../../src/widgets/plasmaaccent.cpp).

**Settings > Configure KMail… > Appearance > Layout > Show > Lines, dividers,
and borders** is on by default. Turned off, the app stops drawing the lines that
separate and frame areas in every window: the calendar's month grid, the frames
around lists and panels, separator lines, splitter lines, and the frames of
group boxes, tabs, and the status bar. Only the drawing stops, so nothing moves
or changes size. Text fields, editable text such as the composer, buttons, focus
outlines, menus, and tooltips keep their borders. It works with any widget style
and stays applied when the Plasma style changes. See the
[line style](../../src/widgets/linevisibilitystyle.cpp).

Mail has two message lists, shown one at a time. **View > Message List**
chooses **Classic**, the inherited list with its tabs, themes, and
aggregations, which is the default in this release, or **Opus MC**, with one
row for each thread showing its latest message and how many it holds, under
Today, Yesterday, This Week, Last Week, This Month, and Older. **Appearance >
Message List > Message list** is the same setting. Switching keeps the
folder, the selected messages and the current one, the search text, the
status filters, **Lock Search**, and whether the list or its search field had
the focus; composer windows, and any unsaved edits in them, are not touched.
Switching to Classic opens its tabs again, with only the current one showing a
folder. The Opus MC list has the same search field, Search and Status Filters
toolbars, filter tabs, and **Classic Search Row**. It filters by the subject,
sender, and recipients it already has and by status, and clears the search
for another folder unless **Lock Search** is on. The current message stays
shown while it is current, also when the search or filters change, and snoozed
messages stay hidden until they wake, as in the Classic list. It cannot search
message bodies, filter by tag, or use **Saved Filters** yet; the status bar
says so when you try a saved filter. **Row spacing**, **Selected rows**, **Striped
rows**, and sender pictures apply to the Classic list; the Opus MC list draws
its own rows. Opus MC becomes the default only once it matches the Classic
list's commands, speed in large folders, and accessibility. See the
[Opus MC message list](../../src/widgets/opusmessagelist.cpp) and
[what a switch keeps](../../src/widgets/messageliststate.cpp).

**Appearance > Message List > Row spacing** sets the space added to each
message in the list: **Classic** as in KMail, **Default** with 2 pixels more,
and **Comfort** with 5 pixels more, split above and below the text with any
odd pixel below. **Default** is chosen until you change it,
and **OK** or **Apply** updates every open list. The space is added inside each
row: its color and selection fill it, and clicking anywhere in a row, including
its star and thread toggle, works as before. Only vertical space is added. See
the [row spacing](../../src/widgets/messagelistspacing.cpp).

Selected messages are filled with the accent color, the same on every row
whichever stripe it falls on, from the left edge, including a thread's
indentation, to the right edge, also while the window is not focused. Their
text is black on a bright accent and white on a dark one, whichever reads
better, and the thread arrows follow it. The accent is Plasma's, or the focus
color of a color scheme chosen for the app; see **Appearance > Colors**.
**Appearance > Message List > Selected rows** is **Accent** by default;
**Classic** draws the selection as the widget style does. See the
[selection style](../../src/widgets/accentselectionstyle.cpp).

**Appearance > Message List > Striped rows** shades every other message, as
KMail does, and is on by default. Turn it off to give every row the same
background; **OK** or **Apply** updates every open list, and new tabs follow.

Each message shows its sender's picture at the very left of the list: the photo
stored in the sender's contact in your address book, or else the sender's
initials on a color of their own. A person gets the first letters of the first
and last names, also when the name is written last name first, such as "Lima,
Ana"; a company, a role address such as noreply@, or a one-word name gets one
letter. In Sent, Drafts, and Outbox the first recipient is shown. Hover a
picture for the name and address, or click it to select the message. Photos are
never fetched from the network. **Appearance > Message List > Show sender
pictures** turns them off, and **Picture shape** chooses **Circle** (the
default), **Square**, or **Squircle**, a square with smoothly rounded sides. See
the [sender pictures](../../src/widgets/senderavatarstrip.cpp).

The Settings window's page list shows small symbolic icons with each page's
name beside its icon by default. Right-click the list, or use **Appearance >
Layout > Settings Sidebar**, to choose 16, 22, or 32 px icons, hide the names
(each name then shows as a tooltip), or switch to the **Classic page list**
with large icons and names below them. **Restore Default** returns to 16 px
icons with names beside them. Changing the list keeps the open page, the
search text, and unsaved changes, and right-clicking a page does not open
it. See the
[page list](../../src/configuredialog/settingspagelist.cpp).

### Status bar

The left side of the status bar shows the latest status message, such as the
address of a link under the pointer. It shows the text as typed, so an address
such as `<user@example.com>` keeps its angle brackets; a long message is cut
short, and its tooltip shows all of it.

The right side of the status bar shows these items only while they apply:

- The keys typed so far of a shortcut made of several keys, such as
  **Ctrl+K …**, while you type it. It goes away when the shortcut is complete,
  when you press **Escape** or a key that completes no shortcut, after two
  seconds without a key, or when you leave the window. A text field keeps the
  letters typed into it.
- **Offline** while the app is set to work offline. Everything stays readable,
  and changes are kept on this computer; click it to go online. **No network**
  shows instead while the computer has no connection. Its tooltip says when
  each account last synced, which is kept on this computer, so it shows
  offline and after a restart.
- **Sign In to** an account while its server refuses its password or
  authorization. Click it to sign in again: Gmail opens the browser sign-in,
  and other accounts open their settings in **Accounts**, then sync. It goes
  away once the account syncs. With several such accounts it reads **Sign In
  (N accounts)** and offers a menu of them.
- **N accounts need attention** while an account is not set up, or reports
  another problem while the app is online; its tooltip names them, and
  clicking it opens **Accounts**.
- **Syncing** with the account's name and how far it is, such as **Syncing
  Work (45%)**, or **Syncing N accounts**, while accounts sync. Its tooltip
  lists each one with what it is doing, and when each account last synced;
  clicking it opens **Accounts**.
- **N changes to sync** while changes made on this computer, such as edited
  events, tasks, contacts, or mail flags, wait to be sent to their accounts.
  They are sent in order when the accounts are online; click it to open
  **Accounts**, which lists them per account.
- **N messages to send** while mail waits in the outbox; click it to open the
  outbox.
- **N failed**, or **N running** while background jobs run; click it to open
  Mail Operations, as **Application > Activities** does.

See the [status bar items](../../src/widgets/statusindicators.cpp) and the
[status message](../../src/widgets/statusmessagelabel.cpp).

## Calendar

**Calendar** shows the calendars Akonadi keeps on this computer, from every
source, such as local calendar files and CalDAV accounts like Nextcloud. It
works from the local copy, so events can be read, added, changed, and deleted
offline; the changes are sent when the account is online again.

- **Calendars:** the left column lists them by source. Uncheck one to hide its
  events; the choice is kept across restarts, also while an account resyncs or
  goes offline. A calendar you can only read, such as a subscribed holiday
  calendar, reads "(read-only)", and its tooltip names its account.
- **Hiding:** right-click a calendar and choose **Hide Calendar**, or **Hide
  Account** to hide every calendar of its account, to leave it out of the list
  and the views. It keeps syncing. **Hidden Calendars**, in the settings
  button's menu or the right-click menu, shows one again, checked or unchecked
  as before, or all of them with **Show All**.
- **Pinned views:** above the calendars, **Today** opens today hour by hour in
  **Day** and counts today's events, and **Upcoming** opens the agenda and
  counts its events, and **Invitations** lists the events you are invited to
  that still wait for your answer, with their count. The one that matches the
  view shown is marked. Moving through them with **Up** and **Down** changes
  the view and keeps you in the column; **Down** from **Invitations** goes on
  to the first calendar header.
- **Views:** **Agenda**, **Day**, **Month**, **Week**, **Work Week**, a custom
  view, such as **3 Days**, and **Year** above the middle column switch between
  the views; the last one used is kept. The settings button beside them sets the
  **First Day of the Week**, your region's by default or any day, and the custom
  view's length: 2 to 14 days, or 2 to 6 weeks. In the views of several days,
  **Week**, **Work Week**, **Month**, the custom view, and **Year**, **Today**
  beside the settings button opens today in **Day**; Agenda and Day show
  today already, so it is hidden there.
- **Agenda:** lists the next 60 days from today, grouped as **Today**,
  **Tomorrow**, **This Week**, and **Later**, each with how many events it
  has. Recurring events appear once per occurrence, all-day events come first
  in a day, and an event that began earlier but goes on today is listed under
  Today.
- **Month:** shows a month as six weeks, starting on the first day of the
  week your language uses. Each day lists its events, all-day ones first and
  then by time, with "+N more" when they do not fit; an event that lasts
  several days appears on each of them. **Previous Month**, **Today**, and
  **Next Month** move between months, as do Page Up and Page Down. The right
  column lists the chosen day's events.
- **Week:** shows the chosen day's week hour by hour, as **Day** shows one
  day, with each day's name above its column and its whole-day events below
  the name. Click an event, or move to it with Tab, to see its day's events and
  its details on the right; double-click an empty hour to add an event on that
  day. **Previous Week**, **Today**, and **Next Week**, or Page Up and Page
  Down, move a week at a time. **Work Week** shows only its working days,
  Monday to Friday unless your region says otherwise. The custom view shows
  that many days from the chosen day, or that many weeks, as rows of days like
  the month view, and moves by its own length.
- **Day:** shows the chosen day hour by hour: whole-day events in a row at the
  top, and each timed event as a block from its start to its end, with events at
  the same time side by side. Click an event, or move to it with Tab, to see its
  details on the right; double-click it or press Enter to edit it. Double-click
  an empty hour to add an event there. **Previous Day**, **Today**, and **Next
  Day**, or Page Up and Page Down, move between days.
- **Changing events in the grid:** in **Day**, **Week**, and **Work Week**,
  drag a timed event to another hour, or in a week to another day, and drag
  its bottom edge to change when it ends; the times move in quarter hours and
  show on the event as you drag, and Escape puts it back. With an event
  chosen, Alt+Up and Alt+Down move it a quarter hour, Alt+Left and Alt+Right a
  day, and Alt+Shift+Up and Alt+Shift+Down change its end. To add an event,
  drag across empty hours, type its title, and press Enter, or press Escape to
  leave it out; it goes to the calendar chosen on the left, or Local Calendar.
  A repeating event asks whether to move **This Occurrence** or **All
  Occurrences**, and events in calendars you can only read stay put. **Undo**
  in the message above reverses the change, which is saved on this computer
  at once and sent when the account is online.
- **Year:** shows the twelve months of a year. Days with events are bold and
  underlined, and their tooltip says how many events they have. Click a day, or
  move to it with the arrow keys and press Enter, to open it in **Day**.
  **Previous Year**, **This Year**, and **Next Year** move between years.
- **First day of the week:** the month grid, the weeks, and the agenda's **This
  Week** all follow it, and so do the date pickers when you add or edit an event
  or a task.
- **Details:** the right column shows the chosen event's title, time, place,
  calendar, and description, as plain text. When the event is an online
  meeting, such as Nextcloud Talk, Jitsi, Zoom, Google Meet, Teams, Webex, or
  BigBlueButton, **Join** opens it.
- **Invitations:** an event that invites people lists its organizer and
  everyone invited, each with their answer. When it invites you, **Your
  answer** shows yours, and **Accept**, **Maybe**, and **Decline** change it,
  for the whole series of a repeating event. The answer is saved on this
  computer at once, also offline; a CalDAV server such as Nextcloud tells the
  organizer when the account syncs. Your addresses are those of your
  identities, and the buttons are shown only in a calendar you can change.
  To invite people, type their addresses under **Invite** in the event
  dialog, such as `Ada Lovelace <ada@example.org>, grace@example.org`, and
  press **Invite** or Enter; **Remove** takes the chosen people off, and the
  list shows each person's answer. Once an event invites people you are its
  organizer, as the identity with the organizer's address or else your
  default identity. In an event someone else organizes, the list only shows
  who is invited. Saving a change to who is invited asks first and names who
  will be told, such as "Send the invitation to Ada and Grace?". In a CalDAV
  calendar, **Send** saves the event and the server sends the invitations
  when the account syncs, also after you were offline; **Don't Send** goes
  back to the event. A calendar only on this computer has no server to send
  them, so it asks whether to save without telling them. Calendar sends no
  email itself.
- **Changing events:** **New Event…** below the view opens a dialog for the
  title, all-day, start and end, place, repeat, reminders, who is invited,
  description, and calendar; it
  starts at the next whole hour today, or at 09:00 on another day. In the agenda
  that day is the chosen event's later day; in the month view it is the chosen
  day, and Enter or a double-click on a day starts there too. **Edit…** (or a
  double-click) and **Delete…** act on the chosen event. For a repeating event
  they ask whether to change or delete **This Occurrence** or **All
  Occurrences**: a changed occurrence is kept on its own and the rest of the
  series stays as it was, and a deleted one leaves that date out of the series.
  In a calendar you can only read, **Edit…** and **Delete…** are disabled, and
  their tooltip names the calendar and its account; Enter or a double-click
  says the same in the message above.
- **Time zones:** the dialog shows times in this computer's time zone. An
  event made in another zone keeps that zone when you save it: times you did
  not change are left exactly as they were, and changed ones are saved in the
  event's zone at the moment you entered. Times without a zone stay without
  one, and all-day events stay on their dates wherever you are. Moving a
  repeating event in the grid keeps its time in its own zone, also across a
  daylight-saving change.
- **When a save fails:** the message above says why, keeps your changes, and
  offers **Edit Again**, which opens the dialog with them so you can save
  again. Only the last failed save is offered, until another message
  replaces it.
- **Repeating:** **Repeat** makes an event happen daily, weekly on the days
  you tick, monthly on the start's day, or yearly on its date, every so many
  days, weeks, months, or years; **Repeat ends** sets it to go on, stop on a
  date, or stop after a number of times. The details describe the rule, such
  as "Every 2 weeks on Tuesday and Thursday, 6 times". A rule set in another
  app that the dialog cannot show, such as "the second Tuesday", is kept
  unless you choose another.
- **Reminders:** **Reminders** in the dialog sets when you are reminded: at
  the start, or minutes, hours, or days before; for an all-day event, at
  09:00 on the day or days before. **Add Reminder** adds another, such as the
  day before and a quarter of an hour before. Reminders are kept with the
  event, so KDE's reminders show them even while the app is closed or
  offline, and the details list them. Reminders set elsewhere that the dialog
  cannot show, such as one at a fixed time, are kept unless you choose
  another.
- **.ics files:** the settings button beside the views has **Import .ics
  File…** and **Export .ics File…**. Import adds a file's events to the
  calendar chosen on the left, or asks which one when there are several. It
  never changes or replaces an event: one whose identifier is in the calendar
  already is skipped, so importing a file twice adds nothing the second time.
  Tasks and journal entries in the file are left out, and the message says how
  many events were added, skipped, or left out. The events are saved on this
  computer at once and reach the account when it is online. Export saves the
  chosen calendar's events, or every calendar's when none is chosen.
- **Subscriptions:** **Subscribe to Calendar…**, in the settings button's menu
  or when you right-click the calendar list, adds a calendar someone publishes
  at a web address, such as a school's or a team's `.ics` or `webcal://` link.
  Paste the address (a copied calendar link is filled in), change the name if
  you like, and choose how often it is fetched again, from every 15 minutes to
  once a day. The address is checked first, and one that is not a calendar is
  refused. The calendar is read-only, is fetched again while you are online,
  and its last copy stays on this computer, so its events show offline too.
  Right-click it for **Update Now** or **Unsubscribe…**, which removes it here
  and leaves the published calendar as it is.

Left and Right move between the columns, as in Mail.

Add a calendar account in **Application > Accounts…**. Turn Calendar off in
**Settings → Misc → Features** to hide it. See the
[Calendar workspace](../../src/calendar/calendarworkspace.cpp).

## Tasks

**Tasks** shows the to-do lists Akonadi keeps on this computer, such as local
calendar files and CalDAV task lists like Nextcloud Tasks. Every change is saved
on this computer at once and sent when the account is online again, so tasks
can be added, edited, and completed offline.

- **Lists:** the left column lists them by source. Uncheck one to hide its
  tasks; the choice is kept.
- **Pinned views:** above the lists, **All Tasks**, **Today** (open tasks due
  today or earlier), **Overdue**, and **Scheduled** (open tasks with a due
  date) each show how many open tasks they hold. Choosing one lists only those
  tasks in the list, the table, and the board, together with the tag filter;
  the choice is kept. **Down** from the last view goes on to the lists' first
  header, and **Up** from it comes back. New tasks still go to the chosen list.
- **Tasks:** the middle column groups them as **Overdue**, **Today**,
  **Upcoming**, **No Due Date**, and **Completed**, which starts closed. Just
  after midnight the groups, the pinned views, and their counts move on to
  the new day. A task's check box completes it, or reopens it; a repeating
  task moves on to its next due date instead. Type in the line above the
  tasks and press Enter to add one to the chosen list, or to the first list
  that takes tasks. End it
  with a due date, such as `today`, `tomorrow`, `friday`, `next friday`,
  `next week`, or a date, and a priority, `!1` high, `!2` medium, or `!3` low:
  "Call Ada tomorrow !1" adds "Call Ada", due tomorrow, with high priority.
- **Details:** the right column shows the chosen task. **Edit…** (or a
  double-click) changes its title, due date, priority, tags, reminder, and
  notes, and **Delete…** removes it after asking.
- **Due times:** a due date can have a time: check **Time** beside the date
  and set it. Without one the task is due all day. The list, the details, the
  table, and the board show the time when there is one. Changing other fields
  keeps the due date and time as they were, and a task from another app or
  time zone keeps its zone.
- **Tags and reminders:** **Tags** takes words separated by commas, such as
  `home, errands`; they are saved in the task, so Nextcloud Tasks and other
  apps show them too. With a due date, **Reminder** reminds you at 09:00 on
  the day or days before; with a due time, at it or minutes to days before
  it. Adding or removing the time moves the reminder to match, such as
  **The day before at 09:00** to **1 day before**. KDE's reminders show it
  even while the app is closed or offline. Once a task has tags, the box
  beside the entry line lists
  them: choose one to list only the tasks with that tag, or **All Tags** for
  every task.
- **Table:** **Table** beside the entry line shows the same tasks as a
  spreadsheet, with columns for the title, status, due and start dates,
  priority, progress, tags, and list; **List** goes back. Click a column's
  title to sort by it, drag columns to reorder or resize them, and right-click
  the titles to show or hide columns. The view and the columns are kept.
  **More > Export as CSV…** saves the table's tasks, as sorted, with the shown
  columns.
- **Editing in the table:** press F2, or start typing, to change the chosen
  cell: the title, status, due or start date, priority, progress, or tags; Enter
  saves and Escape cancels. A date takes the same words as the entry line, such
  as `tomorrow`, `friday`, or `next week`, or a date; clear it for no date.
  Tags are separated by commas. Setting the progress to 100% completes the task.
  To change several tasks at once, choose them with Ctrl or Shift and edit a
  cell in one of them: each chosen task takes the new value. Tasks in lists you
  can only read cannot be changed, and the **List** column is not edited here.
  Double-click a row to open the full edit dialog.
- **Board:** **Board** beside **Table** shows the same tasks as cards in
  columns; the box beside the entry line sets the columns: **By Status**
  (Needs Action, In Progress, Completed, and Cancelled), **By Priority**, or
  **By Tag**, with a column for each tag and **No Tag** last. A task with
  several tags is in each of their columns. Each card shows its title and due
  date, with the time when it has one, and cards are ordered by due date, then
  priority. Drag a card to
  another column, or press the Menu key, or right-click it, and choose **Move
  To**, to change its status, priority, or tag: moving between tags replaces
  that tag and keeps the others, and moving to **No Tag** removes its tags.
  **Undo** in the message above puts it back. Enter or a double-click edits
  the card. The tag box applies to the board too, tasks in read-only lists
  cannot be moved, and the columns and the view are kept. The board only
  arranges the tasks; the list and the table show and change the same tasks.
- **Nextcloud Deck:** with a Deck account, added with **Add Account >
  Nextcloud Account…** in the Accounts window, each open board is a list in
  its color, and each card a task: its title, description, due date, and
  labels as tags. Completing a task marks the card done, or moves it to the
  board's **Done** stack on servers before Deck 1.12. A new task goes to the
  board's first stack. Archived cards and boards are not shown. Changes made
  offline are sent in order when the account is online again; if someone
  changed a card in Nextcloud meanwhile, your version is kept as a separate
  card beside theirs. A task's priority, reminder, and start date stay on
  this computer, as Deck has no place for them.

Turn Tasks off in **Settings → Misc → Features** to hide it. See the
[Tasks workspace](../../src/tasks/tasksworkspace.cpp).

## Notes

**Notes** keeps notes as Markdown files in a folder on this computer, by
default **Notes** in your documents folder, so they work offline and other
Markdown editors can open them. **Folder…** chooses another folder, such as
one a sync program keeps up to date.

- **Folders:** the left column shows the folder and its subfolders.
- **Pinned views:** above the folders, **All Notes** lists every note from
  every folder, **Favorites** the notes you marked, **Recent** the notes
  changed in the past week, and **Journal** the daily notes, newest day first,
  each with how many notes it holds; the search and **Filter** still apply.
  **Journal** starts no note; **Today** opens or starts today's.
  Right-click a note, or press the **Menu** key, and
  choose **Add to Favorites** or **Remove from Favorites**; favorites show a
  star, and screen readers say "favorite". They are kept on this computer.
  Choosing a folder or a tag leaves the
  pinned view. **Down** from **Journal** goes on to the first folder header.
  With notes from more than one source, such as Local Notes and a Nextcloud
  account, the pinned views and a chosen tag show each note's source, dimmed
  after its title and in its tooltip; a folder's own list does not.
- **Tags:** below the folders, **Tags** lists the tags written in the notes,
  such as `#idea`, nested ones such as `#project/opus` under `project`, and
  those in a `tags:` line at the top of a note, each with how many notes carry
  it. Choosing a tag lists those notes from every folder; choosing a folder
  lists its notes again. **New Note** while a tag is chosen adds the tag to
  the note. Headings, code, and numbers such as `#1984` are not tags.
  Right-click a tag and choose **Rename Tag…** to rename it, and the tags
  below it, in every note; the notes that will change are listed first.
- **Notes:** the middle column lists the chosen folder's notes, newest first,
  titled by their first heading. Type in **Search notes…** to find words in
  titles and text. **Filter** beside it narrows the list further: under
  **Tags**, tick several tags and choose **Match All** for notes with every
  one, or **Match Any** for notes with one of them; **Open Checklist Items**
  lists notes with an unticked `- [ ]` item, **Links to Notes** those with a
  `[[link]]`, and **Changed** those changed today or in the past 7 or 30 days.
  Filters work together with the search and the tag chosen in **Tags**, the
  button shows how many are on, its tooltip how many notes match, and they
  are kept until **Clear Filters**. **New Note** starts one in the chosen
  folder. **Today**
  opens today's journal note, named for the date such as `2026-12-23`, or
  starts it in a folder called **Journal**, or in the notes folder when there
  is none.
- **Editor:** the right column shows the note's Markdown text. It saves by
  itself a moment after you stop typing, when you choose another note, and
  when the window closes; the line below it says whether it is saved.
  **Source**, **Preview**, and **Split** above it show the Markdown text, the
  formatted note, or both side by side, and the choice is kept. The preview
  shows images that are files in the notes folder and loads nothing from the
  internet; a link opens in your browser only when you click it. **Delete…**
  moves the note's file to the trash after asking.
- **Attachments:** **Attach File…** above the editor, or dropping files on it,
  copies them next to the note in the notes folder, under a new name when one
  is taken, and links them where the cursor is: images show in the preview,
  and clicking another file opens it in its usual app. They stay ordinary
  files that other Markdown editors see. Notes from another source, such as a
  Nextcloud account, cannot take attachments.
- **Links:** write `[[Plan]]`, `[[Plan|label]]`, or `[[Plan#Heading]]` to link
  to the note whose file name or title is Plan, in any folder. In the preview,
  clicking the link opens it, at the heading when it names one; a link to a
  note that does not exist yet offers to create it. `![[image.png]]` shows the
  image, and `![[Plan]]` or `![[Plan#Heading]]` shows that note, or that part
  of it, in place, under a link to it. **Linked from** below the
  note lists the notes that link to it, and **Links to** the notes it links
  to, as you type; choose one to open it. A note not created yet is in
  italics, screen readers say "not created yet", and choosing it offers to
  create it.

A note changed by another program while you typed is not overwritten: your
text is kept as a conflict copy beside it, and the editor shows the other
version. See the [Notes workspace](../../src/notes/notesworkspace.cpp).

With a Nextcloud account that includes **Notes**, its notes are listed below
Local Notes, with its categories as folders. They are all downloaded, so they
stay readable and editable offline; changes are sent when the connection
returns. A note changed on Nextcloud while you edited it here is not
overwritten: your version becomes a separate note beside it. A new folder
stays empty on Nextcloud until it holds a note, and notes you delete go to
Nextcloud's trash bin.

## News

**News** reads RSS and Atom feeds. It needs no server: feeds are downloaded to
this computer, and every article stays readable offline. A Nextcloud News
account can be another source: in **Application > Accounts…**, choose **Add
Account > Nextcloud Account…**, sign in in the browser, and keep **News**
selected. The password is kept in the system keychain, and the account's feeds
and articles stay readable offline after the first sync. **Settings…** on the
account changes the address, user, or app password; leave the password empty to
keep it (see [Nextcloud](../integrations/nextcloud.md)).

- **Subscribe:** **Add Feed…** takes the address of a feed, or of a web page
  that links to feeds, and finds them. Choose a name and a folder. For a feed
  that needs a password, check **This feed needs a user name and password**; the
  password is kept in the system keychain and only sent over a secure
  connection.
- **Read:** **All Unread** and **Starred** collect articles from every feed, and
  the tree lists each source with its folders and feeds and their unread counts.
  Opening an article marks it read; **Keep Unread**, **Star**, and **Open in
  Browser** act on it. The reader shows the article without scripts and loads no
  remote content.
- **Organize:** the feed tree's context menu adds folders, renames, moves, and
  deletes feeds, marks a feed or folder read, updates it, and changes a feed's
  **Credentials…**. **Pin to Top** lists a feed under All Unread and Starred.
  **Open Website** and **Open Feed Address** open the site a feed belongs to
  and the feed itself in the browser.
  With more than one source, **Move To** and **Copy To** also list the other
  sources and their folders: the other source subscribes to the feed and
  downloads its own articles, and a move unsubscribes the original once the
  other source has accepted the feed. Offline, that happens when the
  connection returns. Read and starred articles and a feed's password stay
  where they were.
  **Feed Settings…** shows the full article from its web page instead of the
  feed's summary, pauses a feed's updates, marks changed articles unread
  again, marks new articles older than a number of days read, and sets filter
  words: new articles that contain one arrive read and are shown in italics as
  filtered. These apply to the next updates. Its **Article order** lists the
  feed newest or oldest first whatever the View menu says; a Nextcloud News
  feed follows the order set on the server.
  **Mark All Read** above the article list marks the list read.
- **View:** **View** above the article list chooses **Default Rows**, with a
  short preview, or **Compact Rows**, **Newest First** or **Oldest First**,
  **Unread Only**, and **Mark Read When Scrolled Past**, which marks unread
  articles read as they scroll above the list. The choices are kept.
- **OPML:** **More > Import OPML…** and **Export OPML…** move a subscription
  list from and to Nextcloud News, Akregator, and other feed readers.
- **Keeping articles:** after each update, read articles the feed no longer
  lists are removed beyond the newest 200 of the feed. Unread and starred
  articles are always kept.
- **Keyboard:** while News has focus, **N** and **P** choose the next and
  previous article, **+** and **-** the next and previous unread one, and **F**
  and **D** the next and previous feed. **S** stars, **U** keeps unread, **O**
  opens in the browser, **Shift+A** marks the list read, and **F5** updates
  the feeds. **Space** in the article list or reader scrolls the article a
  page and, at its end, goes to the next unread article. **More > Configure
  Shortcuts…** changes them.

Turn News off in **Settings → Misc → Features** to hide it; its feeds and
articles are kept. See the [News workspace](../../src/news/newsworkspace.cpp).

## Sync conflicts

When an event, task, or contact is changed on this computer while offline and
also changed elsewhere before the change is sent, the server keeps its version.
Your version is not lost: it is saved next to the server's as a separate item
with "(conflict copy)" after its title, it is uploaded like any new item, and a
**Sync conflict** notification names it. **Application > Accounts…** also lists
it for the account until you choose **Dismiss**. Compare the two, keep what you
need, and delete the other. This covers calendar and contact accounts that use
CalDAV and CardDAV, such as Nextcloud. Turn the notification off or on in
**Settings > Configure Notifications…** under Opus MC Conflict Guard. See the
[conflict guard](../../agents/conflictguard/conflictguardagent.h).

## Troubleshooting

This section covers launcher startup errors, the mail filter log, and a
missing calendar or contacts backend. It comes
from the current source. None of these steps have been run in a live KDE
session, so treat them as source-verified only.

### Missing calendar or contacts backend

Local Calendar and Local Address Book use KDE's iCalendar and contacts
backends, `akonadi_ical_resource` and `akonadi_contacts_resource`, which come
with KDE PIM Runtime (`kdepim-runtime`). When one is not installed, Calendar
and Tasks, or Contacts, show a message at the top of the workspace, such as
"Local Calendar can't be created: the calendar backend
(akonadi_ical_resource) is not installed." Opus MC does not install anything
or start another application. Install the package, then restart Opus MC. See
`LocalSources::describeFailure()` in
[local sources](../../src/accounts/localsources.cpp).

### Debug logging and the mail filter log

KMail's logging category is `org.kde.pim.kmail`, declared in
[the CMake file](../../src/CMakeLists.txt). Qt logging rules choose which
categories print debug output. This repository does not document how to set
them, so use Qt's logging documentation for your environment.

The **Logs...** entry in the application menu opens the mail filter log. It
appears only when debug logging is enabled, and the window reads that setting
once at startup. Enable debug logging, then restart `opus-mc`. The filter log
is also available from **Filter Log Viewer**. See
[the toolbar actions](../../src/widgets/maintoolbaractions.cpp) and
[the window setup](../../src/kmmainwin.cpp).

Notification history calls the external `akonadi_newmailnotifier_agent` over
D-Bus. If that agent is not installed, a debug message reports that it was not
found.

### Launcher startup errors

The launcher prints each error to standard error with an `opus-mc:` prefix.
When you start from the application menu, it also shows the error in a
`kdialog` dialog. Run `opus-mc` from a terminal to see the full message.

The messages are grouped by cause below.

**Missing tools.** `required runtime tool is missing: <tool>` means one of
`dbus-run-session`, `dbus-send`, `flock`, `akonadictl`, `sha256sum`, or
`python3` is not on `PATH`. An application-menu start also needs `kdialog`.
Without it, the launcher fails with `application-menu startup requires kdialog;
install it or run opus-mc from a terminal`.

**Invalid settings.** `OPUS_MC_SESSION_MODE must be desktop or private` and
`OPUS_MC_PROFILE_ROOT must be an absolute path` mean an environment variable
has a value the launcher does not accept.

**Desktop session.** `the desktop session bus is unavailable` means the launcher
found no session D-Bus address. `the isolated desktop runtime is missing;
reinstall opus-mc` means packaged runtime files are missing. Preflight checks
can print their own message, which the launcher shows unchanged.

**Profile lock and a running copy.** The launcher locks
`state/launcher.lock` inside the profile. Copies that use the same profile
contend for this lock.

- `could not lock the profile` means the lock failed for a reason other than
  another running copy.
- `already running but not ready; retry after the opus-mc window opens` means
  a copy is starting and has not published its session bus yet.
- `already running in <mode> session mode; close it before changing modes`
  means a copy in the other session mode is still open. Close it first.
- `already running but its session is unavailable; retry after restarting
opus-mc` means the running copy's session no longer answers on D-Bus.

If the running copy is ready, a new launch opens its window instead.

**Backend stopped.** `The application or its backend stopped with status <n>.`
The number is the exit status. Run `opus-mc` from a terminal for details.

**Akonadi helper.** The session helper stops and starts the named Akonadi
instance, and it refuses to act on any instance whose name does not start with
`opus-mc-`. It reports:

- `could not inspect the named Akonadi instance`
- `could not stop the private Akonadi instance cleanly`
- `the named backend is already running outside this launcher; stop only
instance <name> before retrying`
- `could not start the isolated desktop backend`
- `the isolated desktop backend did not become available`

### Checking the Akonadi instance by hand

The launcher names the Akonadi instance `opus-mc-` followed by the first 16
hexadecimal characters of the SHA-256 hash of the profile root path. The
profile root is `OPUS_MC_PROFILE_ROOT` when set. Otherwise it is
`${XDG_DATA_HOME:-$HOME/.local/share}/opus-mc`. The launcher resolves it to a
full path with `realpath -m` before hashing.

To compute the name for a profile root, resolve the path the same way:

```sh
profile_root="$(realpath -m -- "/absolute/path/to/profile")"
instance="opus-mc-$(printf '%s' "$profile_root" | sha256sum | cut -c1-16)"
akonadictl --instance "$instance" status
```

Use only `akonadictl --instance <name>` with `status`, `stop`, or `start`.
Do not run bare `akonadictl stop` or `start`. Without `--instance`, it acts on
the default Akonadi instance, which may belong to another setup. Close
opus-mc before you stop the instance.

### Profile adoption and reauthentication

A profile that has `config/kmail2rc` or `config/akonadi/`, but no
`state/desktop-session-v1` marker for it, was created before desktop mode. In
desktop mode, the launcher then requires adoption. From the application menu,
it shows a dialog. From a terminal, run:

```sh
opus-mc --adopt-desktop-session
```

Adoption moves the profile to the desktop session. The launcher's dialog
lists the effects:

- Accounts must reauthenticate, because credentials are stored in a new
  private namespace.
- Old wallet entries remain untouched. They are not copied or deleted.
- The legacy migration and the new-mail notifier agents stay disabled.

To keep the old session, use `OPUS_MC_SESSION_MODE=private opus-mc`. A copy
running in one session mode must be closed before you start the other mode.

### Not run in a live session

Every message and step in this section was checked against the source. A
message may change in a later release, so check the source for your version if
a message differs.

## Documentation status

Active documentation in `docs/` is the project documentation authority.
Historical material under `.old/` is not authoritative and is not built or
installed as the current handbook.
