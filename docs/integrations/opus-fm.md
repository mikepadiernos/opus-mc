# Plasma Opus File Manager integration

Use Opus MC together with
[Plasma Opus File Manager](https://github.com/mikepadiernos/opus-fm)
(`opus-fm`). Both belong to the Plasma Opus Application Suite: independent
applications that should feel like one.

> [!IMPORTANT]
>
> The workflows under
> [What works through the desktop](#what-works-through-the-desktop) use standard
> interfaces that exist today. They were checked by reading both projects'
> source; the two applications have not been tested together. Everything under
> [Proposed integration](#proposed-integration) is proposed, not implemented.
> [M08](../ROADMAP.md#m08-integrations) owns that work.

## Requirements and boundaries

Each kind of data has one owner:

- **Messages, drafts, accounts and sending:** Opus MC.
- **Calendars, contacts, tasks and news:** Opus MC.
- **Files, folders, tags and remote drives:** `opus-fm`.
- **Nextcloud files and shares:** `opus-fm`.
- **Markdown notes:** The folder; either application may edit them.

Both applications keep these limits:

- Each application works without the other. Hide suite entries while `opus-fm`
  is missing and use the default file manager instead.
- Never read `opus-fm`'s configuration, workspace catalog, or tag library.
- Attaching, saving, linking, and uploading are always user actions that name
  the destination.

## Setup and usage

1. Install both applications.
2. In System Settings, under **Default Applications**, choose Plasma Opus Mail
   Client as the email client and Plasma Opus as the file manager. Installing
   Opus MC changes the mail default only with `--default-mail`.
3. Open Opus MC once and finish any setup question before using it from another
   application.

### What works through the desktop

- **Send files as attachments:** choose **File › Send and Share › Send by
  Email…** in `opus-fm`. It opens the default mail client with a `mailto:` link,
  and Opus MC attaches the files named by its `attach` parameters. The message
  stays unsent.
- **Drag files into a message:** the composer accepts the file URLs that
  `opus-fm` drags provide.
- **Preview a saved message:** `opus-fm` previews `.eml` files and lists their
  attachments.
- **Edit the same notes:** Opus MC's local notes are `.md` files in a folder, by
  default `Notes` in the documents folder. In `opus-fm`, assign that folder to a
  workspace and choose **Use as Editor Vault**. Opus MC follows changes on disk
  and keeps a conflict copy when a note changed in both places.

An `attach` parameter works in a `mailto:` link opened from another application.
A `mailto:` link clicked inside a message ignores it.

## Interfaces and data

- `x-scheme-handler/mailto` (from Opus MC): compose, including `attach`.
- `--attach`, `--composer`, `--view` (from Opus MC): compose or view from a
  command line.
- `org.freedesktop.FileManager1` (from `opus-fm`): show folders or select files.
- `opus-fm <location>` (from `opus-fm`): open a location.
- `opus-fm --workspace <id>` (from `opus-fm`): open a saved workspace.
- Plasma Activity identifier (from Plasma): the only shared context key.

The `io.github.mikepadiernos.opus_mc.p…` D-Bus service forwards command lines
between Opus MC processes of one profile. It is internal and its name depends on
the profile, so other applications must not call it.

`opus-fm` answers `FileManager1` while it is the default file manager. Call the
standard interface, not `opus-fm` by name, so other file managers also work.

## Proposed integration

In suggested order:

1. **Verify current handoffs** with both applications, including several
   attachments and names with spaces or non-Latin characters.
2. **Show in Folder** after saving an attachment, through `FileManager1`.
3. **Save To…** for attachments, with recent and favorite locations and a clear
   answer for files that already exist.
4. **Open at an area:** documented desktop-file actions for Mail, Calendar,
   Contacts, News, Notes, and Tasks, so `opus-fm` can link to each one.
5. **Files in the feature selector:** an entry that opens or raises the file
   manager, shown only while one is installed.
6. **Choose the notes folder:** pick or reuse the `opus-fm` vault, as planned
   for the [shared Markdown vault](../philosophy/design.md#notes).
7. **Linked files:** links from notes, events, and tasks to files, and a
   documented interface that lets `opus-fm` open a linked message or task. See
   [connected records](../philosophy/design.md#connected-records-across-the-suite-proposed).
8. **Shared Activities:** follow the
   [workspace and Activities plan](workspace-activities.md).
9. **Nextcloud links:** choose between attaching a file and sending a share link
   that the user reviewed, following the [Nextcloud plan](nextcloud.md).

## Behavior and limitations

- If no file manager answers, keep the saved file and show its location.
- If a file cannot be attached, name it and keep the draft open.
- A private-session Opus MC (`OPUS_MC_SESSION_MODE=private`) cannot reach the
  desktop's session services, so handoffs that use D-Bus are unavailable there.
- Whether dragging an attachment into an `opus-fm` pane delivers the file has
  not been checked.

## Verification and tracking

Test on a Plasma session with `opus-fm` installed, missing, and closed, and with
another default file manager. Use synthetic files and a disposable profile.
Confirm that no message is sent and no file is overwritten without a choice. No
combined test has been recorded.

Issues [#39](https://github.com/mikepadiernos/opus-mc/issues/39) and
[#128](https://github.com/mikepadiernos/opus-mc/issues/128) track the workspace,
file handoff, and linked-record work.

[Plasma Opus Candies](plasma-opus-candies.md) |
[Workspace and Plasma Activities](workspace-activities.md) |
[KDE integration](kde.md) | [Nextcloud](nextcloud.md) | [Roadmap](../ROADMAP.md)
