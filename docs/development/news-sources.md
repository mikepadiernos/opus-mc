<!--
SPDX-FileCopyrightText: none
SPDX-License-Identifier: CC0-1.0
-->

# News sources

News is [offline first](../philosophy/scope.md#principles-and-constraints): it
works with no server and no account. **Local Feeds**, the
`akonadi_opusmc_feed_resource`, downloads the feeds the user subscribes to
directly and keeps everything in the local Akonadi store. Other sources, such as
a Nextcloud News account, are optional: the user adds them, and they appear
beside Local Feeds without changing how News works. Turning one off, or losing
its server, leaves Local Feeds and every article already stored readable.

The News workspace knows no particular source. Any Akonadi resource that follows
this contract appears in it as a section of its own ([#186]).

## Contract

- **Declare the article type.** The resource's agent description lists
  `application/x-vnd.opus-mc.feed-article` in `X-Akonadi-MimeTypes`. News counts
  as available when any installed agent type declares it.
- **One root per source.** The resource has one top-level collection, named for
  the source (for example _Local Feeds_ or the account's server). Its content
  types are `inode/directory` and the article type, so views filtered to
  articles show it, with its empty folders.
- **Folders and feeds below it.** Folders are collections without a
  `FeedAttribute`, with the same content types as the root; feeds are
  collections with a `FeedAttribute` (address and update status) and the article
  type as their content type. Folders are one level deep, as in Nextcloud News.
- **Articles are items** of the feed collections, with the article type and a
  payload written by `OpusMC::Feeds::encodeArticle()`; its `fullText`, the
  main text of the article's page, is filled only by a source that downloads
  pages ([#460]) and kept across updates. Read is `\SEEN` and
  starred is `\FLAGGED`; the resource stores both locally and keeps them across
  updates. An online source records changes made offline and sends them when the
  connection returns.
- **Rights decide what users may change.** Set `CanCreateCollection` where new
  folders or feeds may go, and `CanChangeCollection` and `CanDeleteCollection`
  where renaming and deleting are allowed. The workspace offers only what the
  rights allow. A feed moves within its own source with a collection move. To
  move or copy it to another source ([#463]), the workspace creates a feed
  with the same address there, and for a move deletes the original only after
  the destination gives the new feed a remote ID. A source that refuses the
  feed deletes the new collection, which leaves the original in place.
- **Refuse changes visibly.** Undo a change the source cannot accept, and report
  why with the agent's `warning()`; the workspace shows the message.
- **Keep it local.** Cache policies keep every article locally without expiry,
  so stored articles stay readable offline. Retention removes old read articles
  in the resource; starred and unread articles are kept.
- **Work through outages.** A source that downloads anything declares that it
  needs the network, so Akonadi takes it offline when the connection drops.
  While offline, reading, starring, subscribing, renaming, moving, and deleting
  still apply locally at once and are recorded; when the connection returns, the
  source sends the recorded changes in order, then updates. This is the
  [offline scenario](../philosophy/scope.md#offline-scenario). The feed tree
  marks a source "(offline)" or "(needs attention)" from its resource's online
  state and status ([#224]), so the user knows changes are waiting.

The shared pieces, `FeedAttribute`, the article type, and its payload, are in
`agents/feedresource` (`opusmcfeedcore`), which every source links.

## Sources

- **Local Feeds** (`akonadi_opusmc_feed_resource`): needs no server. It is the
  default source, created the first time News is opened.
- **Nextcloud News** (`akonadi_opusmc_nextcloud_news_resource`, [#189]): needs
  the user's Nextcloud server, and only when the user adds the account. It
  downloads every article on the first update and only changes afterwards, keeps
  everything locally, and sends changes made offline in order when the server is
  reachable again. **Add Account > Nextcloud Account…** in the Accounts window
  ([#57], [#374]) signs in with Login Flow v2 and, when News is chosen, hands
  the server, user, and app password to the resource's `configureAccount` D-Bus
  method, reusing an account with the same `ServerUrl` and `UserName`.
  **Settings…** ([#297]) asks for them by hand. The app password goes to the
  system keychain, and an empty one keeps the stored password. It talks to the
  server through the API client in `agents/nextcloudnews` ([#182]).

[#182]: https://github.com/mikepadiernos/opus-mc/issues/182
[#186]: https://github.com/mikepadiernos/opus-mc/issues/186
[#297]: https://github.com/mikepadiernos/opus-mc/issues/297
[#374]: https://github.com/mikepadiernos/opus-mc/issues/374
[#57]: https://github.com/mikepadiernos/opus-mc/issues/57
[#189]: https://github.com/mikepadiernos/opus-mc/issues/189
[#224]: https://github.com/mikepadiernos/opus-mc/issues/224
[#460]: https://github.com/mikepadiernos/opus-mc/issues/460
[#463]: https://github.com/mikepadiernos/opus-mc/issues/463
