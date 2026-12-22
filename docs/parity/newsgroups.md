<!--
SPDX-FileCopyrightText: none
SPDX-License-Identifier: CC0-1.0
-->

# Inherited newsgroup (NNTP) support

Inventory for [#10]: what the inherited KMail code offers for Usenet newsgroups,
checked on 2026-12-22 against this repository and the KDE PIM sources it builds
on.

## Findings

- **No news accounts in KMail.** No source file, settings schema, UI form, or
  test in `src/` or `agents/` mentions NNTP, newsgroups, `Newsgroups:`, or
  `Followup-To:`. KMail has never read or posted news; that was KNode, a
  separate KDE application retired in the KDE 4 era. The only mention in this
  repository is a sentence in the retired handbook under `docs/.old/`.
- **No NNTP resource in Akonadi.** KDE's resources (`kdepim-runtime`) cover
  IMAP, POP3, Maildir, mbox, DAV, EWS, Microsoft Graph, Google, iCal, and vCard,
  but not NNTP. There is nothing to configure, and Opus MC cannot add a news
  account through the account wizard.
- **Storage could hold articles.** Akonadi's mail serializer accepts the
  `message/news` MIME type as well as `message/rfc822`, so a future NNTP
  resource could store articles as ordinary mail items, and the existing message
  list, reader, and search could show them.
- **Composing has no news targets.** The composer has no newsgroup recipient
  field, and sending goes through mail transports (SMTP), not NNTP posting.
- **The test server is ready.** The local INN server in
  [local services](../testing/local-services.md) serves two seeded newsgroups,
  but no client has been run against it.

## Consequences for M04

Newsgroups are not inherited behavior to preserve; they would be new work, and
the [offline-first principle](../philosophy/scope.md#principles-and-constraints)
applies to them like any source. A newsgroup source would need:

1. An Akonadi NNTP resource (newsgroups as collections, articles as
   `message/news` items, read state as `\SEEN`), proposed to KDE PIM first, that
   downloads articles for offline reading and queues posts made offline.
2. A news account type in account setup, and subscription management.
3. Composer support for `Newsgroups:` and `Followup-To:`, posting through the
   resource.
4. Its own feature flag, off until verified against the local INN server.

This stays a P3 item in the [roadmap](../ROADMAP.md#m04-news); the feed reader
does not depend on it.

[#10]: https://github.com/mikepadiernos/opus-mc/issues/10
