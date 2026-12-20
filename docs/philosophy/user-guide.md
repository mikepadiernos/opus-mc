# Current user guidance

This page records user-facing behavior verified in the current source. It is not
a complete KMail handbook. Account-provider instructions and detailed workflows
should be added only after verification against the current implementation and a
live KDE session.

## Account setup

The account configuration page launches the separately installed `accountwizard`
application; KMail reports an error if that executable is missing. This
repository does not provide verified provider-specific setup steps. See the
[launcher](../../src/util.cpp) and
[account configuration page](../../src/configuredialog/configureaccountpage.cpp).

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
enabled. Leave that option off unless deleting the source folders is intended,
and verify the resulting archive before relying on it. See the
[archive dialog implementation](../../src/dialog/archivefolderdialog.cpp).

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
the choice is saved. **View > Show Local Folder Section** hides Local Folders in
accordion mode. See the
[folder accordion implementation](../../src/widgets/folderaccordion.cpp).

### Main toolbar

The main toolbar's default buttons are the hamburger menu, **Mail**,
**Calendar**, **Contacts**, **News**, **Tasks**, **Notes**, **Sync**, and the
**Application** menu. **Mail** and **Contacts** are available; the other feature
buttons are disabled with a tooltip saying the feature is not available yet.
**Contacts** replaces the mail view with the address book: address books on the
left, a searchable list of contacts and groups, and the selected entry on the
right. **Mail** returns to your mail as you left it. The address book here is
read-only; **Address Book** in the menus still opens the separate address book
application for editing. While Contacts is shown, mail keyboard shortcuts do
nothing, so they cannot act on mail you cannot see. **Sync** checks mail in
every account. The **Application** menu holds **Network**, **Activities**,
**Folder History…**, and, while debug logging is on, **Logs…**. The inherited
buttons, such as New Message, Reply, and Forward, are no longer on the toolbar
by default; add them back with **Settings > Configure Toolbars…**. See the
[toolbar actions](../../src/widgets/maintoolbaractions.cpp) and
[toolbar definition](../../src/kmmainwin.rc).

**Settings > Configure KMail… > Appearance > Layout > Sidebar** sets the
toolbar's icon size (16 to 64 px), **Show labels beside icons**, and **Restore
Default** (32 px icons without labels). Changes survive a restart; the toolbar's
position is not changed. See the
[sidebar settings](../../src/configuredialog/sidebarsettingswidget.cpp).

The Settings window's page list shows small symbolic icons without names by
default; hover over an icon to see the page name. Right-click the list, or use
**Appearance > Layout > Settings Sidebar**, to choose 16, 22, or 32 px icons,
show names beside the icons, or switch to the **Classic page list** with large
icons and names below them. **Restore Default** returns to 16 px icons without
names. Changing the list keeps the open page, the search text, and unsaved
changes, and right-clicking a page does not open it. See the
[page list](../../src/configuredialog/settingspagelist.cpp).

## Documentation status

Active documentation in `docs/` is the project documentation authority.
Historical material under `.old/` is not authoritative and is not built or
installed as the current handbook.
