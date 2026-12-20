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
signature matters; see the [attachment deletion flow](../../src/kmmainwidget.cpp).

The **Archive Folder** dialog writes a local archive in ZIP, TAR, TAR.BZ2, or
TAR.GZ format. It includes a **Delete folder and subfolders after completion**
option when the selected folder permits deletion and recursive archiving is
enabled. Leave that option off unless deleting the source folders is intended,
and verify the resulting archive before relying on it. See the
[archive dialog implementation](../../src/dialog/archivefolderdialog.cpp).

## Documentation status

Active documentation in `docs/` is the project documentation authority.
Historical material under `.old/` is not authoritative and is not built or
installed as the current handbook.
