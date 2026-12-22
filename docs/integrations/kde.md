# KDE integration

Make Opus MC feel like part of KDE: use KDE Frameworks for shared behavior,
appear in Plasma's panel, search, notifications, and task manager, hand off to
KDE Gear applications where they do the job better, and use KDE's services under
Opus MC's own identity.

> [!IMPORTANT]
>
> This is a proposed integration, not implemented behavior.
> [M08](../ROADMAP.md#m08-integrations) owns it, with identity work in
> [M00](../ROADMAP.md#m00-global). Each integration is optional, checks that the
> service or application is present, and fails without affecting mail.

## Inherited baseline

The KMail code base already integrates with KDE in many places. Verify each in
an Opus MC profile before building on it; inherited code is not proof that it
works under Opus MC's identity and Akonadi instance.

- **Frameworks linked today:** KIO, KNotifications and KNotifyConfig,
  KStatusNotifierItem (tray icon), Sonnet (spelling), KTextAddons (translation,
  autocorrection, text-to-speech, speech-to-text, and text generation), KParts,
  KCrash, KUserFeedback, KXmlGui, KWindowSystem, KCalendarCore, KContacts, and
  Plasma Activities.
- **KDE PIM:** Akonadi with Akonadi Search, Libkleo (OpenPGP and S/MIME with
  Kleopatra), KMailTransport, KIdentityManagement, and LibKGAPI.
- **Message add-ons** from `kdepim-addons`, loaded at runtime: invitations,
  vCards, Markdown, code highlighting, Apple Wallet passes, GnuPG key requests,
  and travel bookings. The travel plugin uses KDE Itinerary's extractor and
  offers **Add to Calendar**, **Import** into KDE Itinerary, and **Send to** a
  phone through KDE Connect.
- **Desktop:** desktop-file actions for **Composer** and **Check Mail**, the
  tray icon with start-hidden, the task-manager unread count, and Plasma
  Activities support.
- **Plasma calendar:** `kdepim-addons` provides a plugin that shows Akonadi
  events in the panel clock's calendar. It reads the default Akonadi instance,
  not Opus MC's per-profile instance, so Opus MC's calendars do not appear there
  today.

## Requirements and boundaries

- **KDE first:** prefer a Framework, Plasma, or desktop standard over a private
  mechanism, and reuse what the code base already links.
- **Own identity:** every KDE service sees Opus MC, never KMail: its desktop
  file, D-Bus names, notification and crash-report identity, telemetry product,
  and Akonadi instance. Fix the inherited KMail identities first (see
  [Identity and KDE services](#identity-and-kde-services)).
- **Per-profile data:** Opus MC runs its own Akonadi instance per profile. A
  desktop service that reads PIM data, such as the panel calendar or search,
  must read that instance, through an interface Opus MC provides, never by
  opening its store directly.
- **Optional and gated:** each integration sits behind the M00 feature flags
  where it adds behavior, checks that the service or application is installed,
  and explains when it is missing. Optional runtime dependencies stay optional
  in packaging.
- **Explicit handoffs:** sending to a phone, sharing, or importing into another
  application is always a user action that names the destination. Nothing is
  shared or uploaded in the background.

## KDE Frameworks

- **Purpose:** a **Share** menu for attachments, messages saved as files, notes,
  and events. It shows only the share targets installed on the system and
  previews what will be shared; message content is never shared without a
  choice.
- **KJobWidgets:** report sync, send, and download jobs to Plasma's progress
  notifications. The operations center stays the place to retry.
- **KGlobalAccel:** optional global shortcuts to compose, check mail, and show
  the window. Off by default, and never replacing in-app shortcuts.
- **Solid:** on battery or a metered connection, feed the expensive connection
  mode in
  [R18](../philosophy/inspirations.md#r18-network-access-state-and-offline-start):
  send pending changes, but delay large background fetches.
- **KHolidays:** public holidays and working days in the calendar and the date
  accordions.
- **KNewStuff:** download templates, theme profiles, and keymaps from the KDE
  Store, with a preview. Downloads are data only and are validated as the shared
  theme contract requires; nothing executable.
- **KPeople:** a merged, read-only view of one person across address books.
- **Prison:** QR codes for contacts and events; the inherited contact viewer can
  already show one.
- **KSyntaxHighlighting:** code blocks in notes and Markdown mail, matching the
  inherited message add-on.
- **Baloo:** **Find Saved Files** for saved attachments, with opus-fm.

In the CI build image, Purpose, Prison, Solid, KGlobalAccel, KNewStuff, and
KAccounts are already installed with the KDE PIM dependencies; KHolidays,
KPeople, KDE Itinerary, KDE Connect, and Baloo are not, so features that use
them stay optional at run time.

## KDE Plasma

- **Panel calendar:** show Opus MC's events and due tasks in the panel clock's
  calendar. The inherited plugin reads the default Akonadi instance, so either
  propose an instance setting to the plugin upstream or ship an Opus MC plugin
  that reads the active profile through a documented interface.
- **Notifications:** group new-mail notifications per account with actions bound
  to the announced messages (**Open**, **Mark as Read**, **Archive**, and
  **Reply**, which opens a composer). Respect Do Not Disturb and the privacy
  settings in
  [R17](../philosophy/inspirations.md#r17-preview-bound-automation-and-quiet-mail-notifications).
- **Task manager:** keep the unread badge and add jump-list actions for each
  feature (**New Message**, **New Event**, **New Task**, **New Note**,
  **Contacts**) as desktop-file actions.
- **System tray:** keep the tray icon optional, with the unread count, sync
  state, and quick actions.
- **Plasma Search:** the planned KRunner provider covers mail, and can add
  contacts, events, tasks, and notes from the active profile, each opening in
  Opus MC.
- **Portals:** use the XDG desktop portals for file choosing, opening links,
  screenshots, and background running, so sandboxed and non-Plasma sessions work
  the same way.
- **Activities and global menu:** continue the existing
  [workspace plan](workspace-activities.md) and the M00 global menu work.

## KDE Gear applications

Each handoff checks that the application is installed and falls back to a
standard handler when it is not.

- **KDE Itinerary:** keep the travel plugin's actions, and make **Add to
  Calendar** add to Opus MC's calendar instead of opening KOrganizer.
- **KDE Connect:** send attachments, files, and travel tickets to a paired
  phone. Optionally show the contacts KDE Connect syncs from a phone as a
  read-only address book source.
- **Kleopatra:** open key management and certificate details from message
  security results, through the inherited Libkleo integration.
- **Okular, Gwenview, Kate:** preview attachments in place through KParts where
  a viewer is installed, and open them in the full application on request.
- **Spectacle:** **Attach Screenshot** in the composer, through the screenshot
  portal or Spectacle.
- **Akregator:** import its feeds as an OPML file into News.
- **KOrganizer, KAddressBook, KNotes, and Kontact:** explicit, non-destructive
  import into Opus MC's profile, as the milestones already plan, and safe
  coexistence while they stay installed.
- **opus-fm:** the companion file manager, as in the
  [workspace](workspace-activities.md) and [Nextcloud](nextcloud.md) plans.

## Identity and KDE services

Two inherited identities sent data to KDE as KMail. Both now identify Opus MC
([#243](https://github.com/mikepadiernos/opus-mc/issues/243)):

- **Crash reports:** the about data sets the bug address to the project's
  [issue tracker](https://github.com/mikepadiernos/opus-mc/issues) and the
  product name to `opus-mc`. KCrash passes both to KDE's crash reporter, and
  **Help → Report Bug** opens the tracker, so a crash is no longer filed as a
  KMail crash at `bugs.kde.org`. The component name stays `kmail2`, because
  configuration, data, and XMLGUI paths derive from it; renaming it is part of
  the configuration-identity migration. KCrash's emergency draft save is
  unchanged.
- **Telemetry:** KUserFeedback is compiled out by default, which removes the
  **User Feedback** settings tab, the prompt to take part, and the `--feedback`
  option. A build turns it on only with `-DOPUS_MC_WITH_TELEMETRY=ON` and
  `-DOPUS_MC_TELEMETRY_SERVER=https://…` naming Opus MC's own server;
  configuration fails without a server or with a `kde.org` one. The provider
  then reports as `io.github.mikepadiernos.opus-mc`. No Opus MC server exists
  yet.

The crash-report identity is covered by `aboutdatatest`. Neither path has been
checked with DrKonqi or a telemetry server in a real Plasma session.

Other KDE services, each used under Opus MC's own identity:

- **KDE Online Accounts and KWallet:** account sign-in and credentials, as in
  the
  [Global Accounts](../development/feature-services.md#global-account-manager)
  plan.
- **Akonadi:** the per-profile store for every feature.
- **Translations:** Opus MC's own translation domain, part of the M00 rebrand.
- **KDE Store:** templates, theme profiles, and keymaps through KNewStuff, with
  Opus MC's own categories.

## Delivery and verification

1. **Identity first:** crash reporting and telemetry under Opus MC's identity
   (delivered; DrKonqi check pending).
2. **Inherited baseline:** verify each item in
   [Inherited baseline](#inherited-baseline) in an Opus MC profile, including
   which message add-ons load and whether the travel plugin's actions work.
3. **Plasma:** notifications with actions, jump-list actions, job progress, and
   the panel calendar reading the active profile.
4. **Frameworks:** Share, holidays, power-aware sync, and global shortcuts, then
   KNewStuff and KPeople.
5. **Gear handoffs:** Itinerary, KDE Connect, Kleopatra, KParts previews,
   Spectacle, and the Akregator import.

Check each integration with the service or application installed, missing, and
failing, in a real Plasma session, and in a non-Plasma session through portals.
Confirm that crash reports and telemetry, when enabled, identify Opus MC. Apart
from the crash-report identity test above, nothing in this document has been
verified.

## Related documentation

[Roadmap: M08 Integrations](../ROADMAP.md#m08-integrations) |
[Workspace and Plasma Activities](workspace-activities.md) |
[Nextcloud](nextcloud.md) | [Architecture](../development/architecture.md) |
[Interface design](../philosophy/design.md)
