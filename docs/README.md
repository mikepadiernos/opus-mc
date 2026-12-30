# Plasma Opus Mail Client documentation

This documentation describes `opus-mc`, the intended independent mail/PIM member
of the Plasma Opus suite alongside `opus-fm`, its inherited KMail baseline, and
its development priorities.

> [!NOTE]
>
> Rebranding and Opus MC behavior are work in progress; inherited behavior
> should be verified before it is documented as current `opus-mc` behavior.

[Start here](#start-here) | [Planning](#planning-and-tracking) |
[Development](#development-and-verification) |
[Reference](#reference-and-presentation)

## Start here

Start with the [project README](../README.md). The upstream inventory is in
[the parity reference](parity/reference.md). Work moving over from the archived
Plasma Impresario client is mapped in the
[Impresario carryover](parity/plasma-impresario.md).

## Organization

The documentation is organized by purpose:

```text
docs/
  development/    Contributor setup, architecture, contracts, and performance
  integrations/   Desktop, companion-app, and Nextcloud contracts
  parity/         Upstream KMail and archived Plasma Impresario references
  philosophy/     Product scope, inspirations, and proposed interface design
  specs/          Specifications that answer the planning issues
  testing/        Test guidance, results, and local integration services

  CAVEATS.md      Verified limitations
  EDGE.md         Planned edge-case test candidates
  ROADMAP.md      Verified direction and milestones
  TODO.md         Pending work and handoffs
  BRANDING.md     Project identity and assets
```

## Planning and tracking

[Roadmap](ROADMAP.md) | [Pending tasks](TODO.md) | [Caveats](CAVEATS.md) |
[Edge cases](EDGE.md) | [Global foundations](ROADMAP.md#m00-global) |
[Account manager](development/feature-services.md#global-account-manager) |
[Branding](BRANDING.md) | [Product scope](philosophy/scope.md) |
[Inspirations](philosophy/inspirations.md) |
[Interface design](philosophy/design.md) | [Specifications](specs/README.md)

## Development and verification

[Development guide](development/README.md) |
[Architecture](development/architecture.md) |
[Global foundations and feature services](development/feature-services.md) |
[Workspace layout](development/layout.md) |
[News source contract](development/news-sources.md) |
[Language and UI options](development/language-and-ui-options.md) |
[Build performance](development/performance.md) | [Testing](testing/README.md) |
[Local integration services](testing/local-services.md)

## Integration plans

Opus MC belongs to the Plasma Opus Application Suite.
[Plasma Opus File Manager](integrations/opus-fm.md) covers attachments, saved
files, and shared notes;
[Plasma Opus Kandies](integrations/plasma-opus-kandies.md) covers themes, the
launcher, and panel widgets. Both separate what works today from proposals.
[Workspace and Plasma Activities](integrations/workspace-activities.md) defines
the proposed companion workspace context and file handoffs, including ownership,
consent, recovery, and staged verification.
[KDE integration](integrations/kde.md) proposes deeper use of KDE Frameworks,
Plasma, KDE Gear applications, and KDE services under Opus MC's own identity.
[Nextcloud](integrations/nextcloud.md) describes the optional Nextcloud account:
one sign-in sets up calendars, tasks, and contacts over CalDAV and CardDAV, and
News and Notes through Opus MC's own resources, all kept locally through Akonadi
for offline use. KDE Online Accounts and Deck are still planned.

## User guidance

[Current user guidance](philosophy/user-guide.md) records behavior verified in
the current source. It is intentionally not a complete account or feature
manual; do not use archived material in `.old/` as current product
documentation.

## Reference and presentation

[Upstream reference](parity/reference.md) |
[Plasma Impresario carryover](parity/plasma-impresario.md)
