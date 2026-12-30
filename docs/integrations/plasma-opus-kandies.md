# Plasma Opus Kandies integration

Use Opus MC with Plasma Opus Kandies (`opus-kandies`), the KDE Plasma part of
the Plasma Opus Application Suite: the A Mole Name Ed themes and icons, the
Starkly application style, Stark Launcher, and panel widgets.

> [!IMPORTANT]
>
> The connections under
> [What works through the desktop](#what-works-through-the-desktop) exist today
> and were checked by reading both projects' source, not in a combined session
> test. Everything under [Proposed integration](#proposed-integration) is
> proposed, not implemented. [M08](../ROADMAP.md#m08-integrations) owns that
> work.

## Requirements and boundaries

- Opus MC works with any Plasma theme, style, and launcher. Kandies is optional.
- Opus MC reads theme settings and never changes them. It must not write
  `starklyrc` or a widget's settings.
- Widgets and launchers must not open Opus MC's Akonadi data, configuration, or
  credentials. They use an interface that Opus MC provides, or none.
- Message subjects, senders, and note text appear outside Opus MC only after the
  user turns that on.

## Setup and usage

1. Install Kandies with its `setup.sh`, adding `--with-launcher` for Stark
   Launcher.
2. In System Settings, select the **A Mole Name Ed** global theme, which also
   selects the Starkly application style.
3. Restart Opus MC if it was running.

### What works through the desktop

- **Colors, accent and icons:** The launcher makes the desktop's color settings,
  color schemes and icons available.
- **Starkly:** The launcher makes the desktop's `starklyrc` available, so the
  style keeps its options.
- **Stark Launcher:** Finds and starts Opus MC as an application.
- **Plasma System Tray:** Can show Opus MC's optional tray icon.
- **Window Title and Buttons:** Show and control the active Opus MC window.
- **Plasma Workspaces:** Locks a Plasma activity with a password or fingerprint
  and hides the Opus MC windows in it. While they are hidden, Plasma
  Notifications also hides the content of mail notifications.
- **Online accounts data:** Adds account types to System Settings; Opus MC does
  not use them yet.

Opus MC keeps its own configuration folder, so its launcher links these settings
from the desktop each time it starts. The Plasma global menu has not been
confirmed with Opus MC; its check is still open on the [roadmap](../ROADMAP.md).

> [!NOTE]
>
> The Plasma Nextcloud widget and Opus MC connect to the server separately and
> keep separate copies. The widget opens notes and calendar entries in the
> browser, not in Opus MC.

## Interfaces and data

- Desktop entry and `mailto:` handler (from Opus MC): start Opus MC or a new
  message.
- KRunner provider (planned) (from Opus MC): search results for any KRunner
  launcher.
- `io.github.mikepadiernos.StarkLauncher` (from Kandies): open the launcher, or
  open it with a query.
- `X-PlasmaWorkspaces-Notifications` in the desktop entry (from Opus MC): the
  names under which Opus MC and its agents send notifications. Plasma Workspaces
  hides their content while Opus MC is in a locked activity. When an agent with
  its own notifications is added, add its name in `install.sh`.
- `kdeglobals`, `starklyrc`, icons and schemes (from Plasma): read-only
  appearance settings.

## Proposed integration

In suggested order:

1. **Check the pairing:** test Opus MC with Starkly at different radii, with
   dividers off, and with the A Mole Name Ed colors and icons.
2. **Application icon:** add an Opus MC icon to the A Mole Name Ed icon theme.
   Until then the theme falls back to Opus MC's own icon.
3. **KRunner provider:** search mail, contacts, events, tasks, and notes from
   the active profile. It then appears in Stark Launcher without extra code, and
   Kandies can add a prefix for it.
4. **Global menu:** confirm that the window's menus appear in Plasma Global
   Menu.
5. **Widget opens Opus MC:** let the Nextcloud widget open a note, event, or
   task in Opus MC when it holds the same account, and in the browser otherwise.
   This needs documented item links from Opus MC.
6. **Panel summary:** a widget with the unread count, next event, and due tasks,
   read through a documented, read-only Opus MC interface.
7. **One notification per event:** when both the widget and Opus MC could
   announce something, only Opus MC does.

## Behavior and limitations

- Opus MC links the appearance settings when it starts. Which later changes
  reach a running window has not been checked with Starkly.
- A launcher or widget that cannot reach Opus MC says so and offers to start it.
  It never falls back to reading files directly.
- Mail notifications are hidden only by Kandies' Plasma Notifications widget,
  and only while an Opus MC window is in the locked activity. The agents share
  their names with KMail's, so KMail's notifications are hidden with them.
- With several Opus MC profiles, results and counts must name their profile.

## Verification and tracking

Test on a Plasma session with Kandies installed, partly installed, and missing,
and with Breeze as a comparison. Check light, dark, and high-contrast schemes,
square and round corners, keyboard focus, and a locked screen, where private
content must stay hidden. No combined test has been recorded and no issue is
linked yet.

[Plasma Opus File Manager](opus-fm.md) | [KDE integration](kde.md) |
[Workspace and Plasma Activities](workspace-activities.md) |
[Branding](../BRANDING.md) | [Roadmap](../ROADMAP.md)
