# Plasma Impresario scope and objective

**[Documentation](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/README.md)**
·
**[Roadmap](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md)**
·
**[Caveats](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/CAVEATS.md)**
· **[Designs](designs.md)** · **[Inspirations](inspirations.md)** ·
**[Compatibility](compatibility.md)**

This page is the source of truth for what Plasma Impresario is for, what it
covers and which principles settle trade-offs. Statuses were re-verified against
`main` and the project board as of 2026-11-29; milestones and their order live
in the
[roadmap](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md).

Plasma Impresario is a KDE Plasma-only IMAP desktop mail client, forked from
Trojitá, for users who need reliable account management, fast triage and
readable conversations. Other desktop environments are outside the supported
product scope.

| Badge                                     | Meaning                                                               |
| ----------------------------------------- | --------------------------------------------------------------------- |
| ![Exists][exists]                         | Implemented in `main`, covered by offscreen or synthetic-server tests |
| ![Needs verification][needs-verification] | Implemented, not yet confirmed against a real provider or session     |
| ![Planned][planned]                       | Scheduled in a roadmap milestone, not started                         |
| ![Blocked][blocked]                       | Cannot start until a recorded blocker is resolved                     |
| ![Decided][decided]                       | Settled product decision                                              |

## Contents

- [Current baseline](#current-baseline)
- [Target experience](#target-experience)
- [Scope boundaries](#scope-boundaries)
- [Product principles](#product-principles)
- [Reference model](#reference-model)
- [Configuration model](#configuration-model)

> [!IMPORTANT]
>
> IMAP and SMTP reliability, account isolation and predictable message state are
> foundational. Provider-specific, workspace and desktop integrations expand the
> product after those fundamentals are complete.

```mermaid
flowchart TD
    F["Foundations M01–M04, merged: compatibility, shell and accounts, mail operations, reading"]
    X["Expansion M05–M12, merged: search, desktop and providers, rules and notifications, settings, themes, reliability, release, Nextcloud"]
    R["Refinements M13, Backlog"]
    MS["Microsoft accounts M15, Backlog and blocked"]
    V["Real Plasma session checks M14, runs alongside"]
    F --> X
    X --> R
    X --> MS
    X --> V
```

## Current baseline

The client is built with C++20, Qt 6.7 or later and KDE Frameworks 6.26 or
later; see [compatibility](compatibility.md#current-cmake-requirements). IMAP
mailboxes stay on the server; the application synchronizes metadata and fetches
message parts on demand, with an optional local cache. The
[backend parity guide](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/parity/backend.md)
describes the backend, [designs](designs.md#current-interface) describes the
current interface, and
[caveats](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/CAVEATS.md)
records security and platform limitations.

M01–M12 are merged into `main`. Live checks so far run against synthetic servers
in `tools/dev-container/`; nothing has been checked in a real Plasma session,
which
[M14](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319)) tracks.

| Capability                                                    | Status                                    | Notes                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                              |
| ------------------------------------------------------------- | ----------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| KDE / Qt 6 baseline (M01)                                     | ![Exists][exists]                         | Merged into `main`; see [compatibility](compatibility.md).                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| IMAP reading with on-demand fetching and local cache          | ![Needs verification][needs-verification] | Inherited from Trojitá. M04 ([#93](https://github.com/mikepadiernos/plasma-impresario/issues/93)) exercised the reading flow against the synthetic Dovecot server; not checked with a real provider or in a Plasma session.                                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| SMTP and other submission paths                               | ![Needs verification][needs-verification] | Inherited from Trojitá. M04 ([#41](https://github.com/mikepadiernos/plasma-impresario/issues/41)) exercised composing, sending and failed-send recovery through a local sendmail script, not an SMTP server; see [caveats](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/CAVEATS.md#composing-and-sending).                                                                                                                                                                                                                                                                                                                |
| Multiple simultaneous accounts, switched from the sidebar     | ![Exists][exists]                         | Merged in M02 ([#222](https://github.com/mikepadiernos/plasma-impresario/issues/222)); see [account sidebar](designs.md#account-sidebar-and-header).                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| Mail shell and embedded panels                                | ![Needs verification][needs-verification] | Merged in M02 ([#35](https://github.com/mikepadiernos/plasma-impresario/issues/35)); Plasma check in [#315](https://github.com/mikepadiernos/plasma-impresario/issues/315); see [designs](designs.md#shell-status).                                                                                                                                                                                                                                                                                                                                                                                                                                                                |
| Mail operations, sorting and the unified inbox                | ![Exists][exists]                         | Merged in M03, including the unified inbox ([#223](https://github.com/mikepadiernos/plasma-impresario/issues/223)), whose Group By was fixed in [PR #535](https://github.com/mikepadiernos/plasma-impresario/pull/535); see [mail operations](designs.md#mail-operations).                                                                                                                                                                                                                                                                                                                                                                                                         |
| Reading, conversations and account-aware replies              | ![Exists][exists]                         | Merged in M04 ([#39](https://github.com/mikepadiernos/plasma-impresario/issues/39), [#40](https://github.com/mikepadiernos/plasma-impresario/issues/40), [#224](https://github.com/mikepadiernos/plasma-impresario/issues/224)); see [reading and triage](designs.md#reading-and-triage).                                                                                                                                                                                                                                                                                                                                                                                          |
| OAuth account authentication                                  | ![Needs verification][needs-verification] | Merged in M02 ([#218](https://github.com/mikepadiernos/plasma-impresario/issues/218)); live sign-in in [#317](https://github.com/mikepadiernos/plasma-impresario/issues/317) and limitations in [caveats](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/CAVEATS.md#oauth-sign-in).                                                                                                                                                                                                                                                                                                                                         |
| Search across folders and accounts with an opt-in local index | ![Exists][exists]                         | Merged in M05 ([#324](https://github.com/mikepadiernos/plasma-impresario/issues/324)); server search stays the default and the index covers downloaded mail only; see [caveats](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/CAVEATS.md#search).                                                                                                                                                                                                                                                                                                                                                                          |
| Plasma desktop integration and mail providers                 | ![Needs verification][needs-verification] | Merged in M06 ([#7](https://github.com/mikepadiernos/plasma-impresario/issues/7)): session lifecycle, KRunner search, Plasma widgets, file-manager handoff, My Day and provider discovery. The real-session check is in [M14](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md#m14-real-plasma-session-verification).                                                                                                                                                                                                                                                                                              |
| POP3 retrieval with SMTP submission                           | ![Exists][exists]                         | Merged in M06.05 ([#216](https://github.com/mikepadiernos/plasma-impresario/issues/216)). Mail is downloaded into a store on this computer and shown as a single inbox, with no server folder synchronization; see [caveats](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/CAVEATS.md#pop3-accounts).                                                                                                                                                                                                                                                                                                                      |
| JMAP accounts                                                 | ![Exists][exists]                         | Merged in M06.05 ([#217](https://github.com/mikepadiernos/plasma-impresario/issues/217)). Mail is kept in a store on this computer and synchronized both ways; sending goes through the JMAP server or SMTP. There is no push yet; see [caveats](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/CAVEATS.md#jmap-accounts).                                                                                                                                                                                                                                                                                                  |
| Rules and notifications                                       | ![Exists][exists]                         | M07 ([#8](https://github.com/mikepadiernos/plasma-impresario/issues/8)) is merged in [PR #493](https://github.com/mikepadiernos/plasma-impresario/pull/493): mail rules with match preview, an activity view and new-mail notifications combined per account.                                                                                                                                                                                                                                                                                                                                                                                                                      |
| Settings, tabs, workspaces and Vim mode                       | ![Exists][exists]                         | M08 ([#9](https://github.com/mikepadiernos/plasma-impresario/issues/9)) is merged in [PR #500](https://github.com/mikepadiernos/plasma-impresario/pull/500): grouped settings, layout presets, optional mail tabs, workspaces and an optional Vim mode.                                                                                                                                                                                                                                                                                                                                                                                                                            |
| Themes and branding                                           | ![Exists][exists]                         | M09 ([#10](https://github.com/mikepadiernos/plasma-impresario/issues/10)) is merged in [PR #504](https://github.com/mikepadiernos/plasma-impresario/pull/504): app-local themes and theme profiles, exchange with Plasma Opus, workspace appearance and Plasma Impresario names in project code.                                                                                                                                                                                                                                                                                                                                                                                   |
| Outbox and background sync                                    | ![Exists][exists]                         | M10 ([#11](https://github.com/mikepadiernos/plasma-impresario/issues/11)) is merged in [PR #510](https://github.com/mikepadiernos/plasma-impresario/pull/510): a persistent outbox and older headers synchronized in the background.                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| Release readiness                                             | ![Exists][exists]                         | M11 ([#12](https://github.com/mikepadiernos/plasma-impresario/issues/12)) is merged; see the [release gate](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/quality/release-gate.md).                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| Nextcloud files and links                                     | ![Exists][exists]                         | M12 ([#31](https://github.com/mikepadiernos/plasma-impresario/issues/31)) is merged; see the [roadmap](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md#m12-nextcloud-and-digital-asset-management).                                                                                                                                                                                                                                                                                                                                                                                                               |
| Refinements                                                   | ![Planned][planned]                       | [M13](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md#m13-refinements) ([#15](https://github.com/mikepadiernos/plasma-impresario/issues/15)) is in the Backlog: toolbar customization, the designed header, sync progress, undo, spam handling and more.                                                                                                                                                                                                                                                                                                                                                          |
| Consumer Outlook, Exchange Online and Exchange Server         | ![Blocked][blocked]                       | [M15](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/ROADMAP.md#m15-microsoft-accounts-and-exchange) ([#388](https://github.com/mikepadiernos/plasma-impresario/issues/388)); see the [Microsoft guide](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/integrations/microsoft.md) and the [blocker](https://github.com/mikepadiernos/plasma-impresario/blob/7c69d639e56e539fb687a0dbe0f1d08faef70af4/docs/TODO.md#m15-microsoft-milestone). Exchange Online and on-premises Exchange Server differ in interfaces, authentication options and administrator policies. |

## Target experience

- Configure and manage multiple simultaneous accounts and mail identities.
- Triage selected accounts together in a unified inbox with visible message
  origins and account-aware actions.
- Synchronize folders and preserve unread and offline state.
- Read and organize threaded conversations.
- Search mail across folders and accounts, saving searches as virtual folders
  and optionally indexing downloaded mail for offline search.
- Compose and recover drafts without losing account context.
- Perform bulk actions with clear progress and failure recovery.
- Use Plasma-native notifications, credentials, files and settings.

## Scope boundaries

![Decided][decided] Only KDE Plasma is supported. Each in-scope area still needs
the validation in the right-hand column before it is claimed for a release.

| In scope                                                     | Requires explicit validation                                               |
| ------------------------------------------------------------ | -------------------------------------------------------------------------- |
| KDE Plasma desktop with Qt Widgets and KDE Frameworks        | Supported distributions, Plasma versions, sessions and dependencies        |
| IMAP, POP3, JMAP and SMTP workflows                          | Protocol and provider authentication, capabilities and storage differences |
| OAuth sign-in; planned Microsoft and Exchange accounts (M15) | Provider consent, supported interfaces and administrator policies          |
| Local cache and optional Maildir organization                | Cache retention, storage limits and migration behavior                     |
| Plasma and KDE desktop services                              | Session, notification and service availability                             |
| Nextcloud file and link handoffs                             | Permissions, shared-link visibility and server availability                |
| Accessibility, localization and keyboard workflows           | Screen-reader and scaled-display coverage                                  |

## Product principles

| Principle       | Meaning                                                                                                 |
| --------------- | ------------------------------------------------------------------------------------------------------- |
| Native          | Follow Plasma conventions and KDE facilities rather than duplicating desktop services.                  |
| Reliable        | Surface connection, authentication and partial-operation state; never imply that failed work completed. |
| Readable        | Keep default layouts compact but prioritize hierarchy, selection and focus visibility.                  |
| User-controlled | Make remote content, external services and destructive actions explicit.                                |
| Composable      | Separate account, mailbox, desktop and cross-app behavior so integrations remain optional.              |

## Reference model

Trojitá provides the IMAP-first, KDE-native baseline. Aqua Mail, Vivaldi Mail,
Thunderbird, eM Client, The Bat!, Kontact, ePim and E-Mail inform triage,
cross-account views, optional tabs, follow-up, dense power-user workflows,
Plasma integration and safe defaults; Plasma Opus is the shell reference. The
[inspirations](inspirations.md#design-synthesis) document lists what each
contributes.

## Configuration model

> [!NOTE]
>
> The YAML below is an illustrative product concept, not a supported
> configuration file. Today the client uses both `QSettings` and KConfig:
> profile and account settings go through `QSettings`; appearance, theme and
> embedded-panel preferences go in `plasma-impresariorc` through KConfig (see
> [designs](designs.md#current-embedded-panels)); session state such as the
> selected folder and message goes in KConfig state.

<details>
<summary>Illustrative configuration concept</summary>

```yaml
appearance:
  theme: "Plasma Default"
  accent: "blue"
  density: "compact"
  high_contrast: false

layout:
  left_pane: visible
  right_pane: visible
  preview_mode: "split"
  focus_mode: false

mail:
  threaded_view: true
  mark_read_on_click: true
  preview_text_lines: 2
  default_sort: "date-desc"

notifications:
  desktop_toasts: true
  sync_alerts: true
  badge_counts: true

productivity:
  quick_reply: true
  keyboard_nav: true
  bulk_actions: true
```

</details>

[blocked]: https://img.shields.io/badge/Blocked-cf222e
[decided]: https://img.shields.io/badge/Decided-1a7f37
[exists]: https://img.shields.io/badge/Exists-1a7f37
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[planned]: https://img.shields.io/badge/Planned-6e7781
