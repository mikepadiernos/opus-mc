# Local integration services

The opt-in [`dev/compose.yaml`](../../dev/compose.yaml) stack provides local
mail and PIM protocol endpoints for development and manual integration checks.
It is a test fixture, not evidence that the application supports every protocol
the servers expose. Ordinary builds and tests do not start containers.

## Safety and data

- Every published host port binds to `127.0.0.1`.
- The Compose network is internal, so containers cannot deliver mail or make
  other connections to external hosts.
- Accounts and passwords are synthetic and test-only. Never reuse them.
- Sample messages, one calendar event, one contact, and three newsgroup
  articles are in `dev/seed/`; static feeds for the News reader are in
  `dev/feeds/`.
- The INN news server lets any client that reaches it read and post without a
  login. It is reachable only through the internal network and the loopback
  port.
- The containers persist test state in Compose-named volumes. `down -v` removes
  those volumes; it does not touch the user's KMail profile or mail.
- Pulling the images requires access to the configured container registries.
  The INN image is built locally from `debian:trixie-slim` and Debian's `inn2`
  package, which also requires access to the Debian archive.

## Start and stop

Run these commands from the repository root with Docker Compose or a compatible
Podman Compose implementation:

```sh
docker-compose -f dev/compose.yaml config
docker-compose -f dev/compose.yaml up -d
docker-compose -f dev/compose.yaml logs -f seed
```

The seed job waits for the local services, creates the Stalwart test domain and
accounts, adds the sample mail to Stalwart and Dovecot, uploads calendar and
contact fixtures to Radicale, and posts the sample articles to INN's empty test
newsgroups. It is safe to rerun:

```sh
docker-compose -f dev/compose.yaml run --rm seed
```

Stop the services and preserve their state with:

```sh
docker-compose -f dev/compose.yaml down
```

To discard and recreate only the test-server data:

```sh
docker-compose -f dev/compose.yaml down -v
docker-compose -f dev/compose.yaml up -d
docker-compose -f dev/compose.yaml logs -f seed
```

Set the matching `OPUS_MC_*_PORT` variables in your shell to override host
ports. The default credentials are `alice@example.test` and `bob@example.test`,
both with password `opus-mc-dev`; the Stalwart admin login is `admin` with the
same test password.

## Services

- **Dovecot** provides IMAP/POP3 and submission against a common mail server:
  IMAP `127.0.0.1:20143`, TLS IMAP `127.0.0.1:20993`, and submission
  `127.0.0.1:20587`.
- **Stalwart** provides IMAP, POP3, SMTP submission, ManageSieve, JMAP, CalDAV,
  and CardDAV test endpoints: TLS IMAP `127.0.0.1:10993`, TLS submission
  `127.0.0.1:10465`, and web/admin `http://127.0.0.1:18080`.
- **Radicale** provides CalDAV and CardDAV fixtures at `http://127.0.0.1:5232`.
- **Mailpit** provides an SMTP sink at `127.0.0.1:1025` and a captured-message
  viewer at `http://127.0.0.1:8025`.
- **INN** (InterNetNews 2.7) provides NNTP reading and posting at
  `127.0.0.1:10119`, or `inn:119` inside the stack, with the newsgroups
  `opus.test.general` (a two-article thread) and `opus.test.announce`. It is the
  fixture for the optional newsgroups source in M04, not for the feed reader;
  add it to a disposable profile as a news account without a login.

## Static feeds

`dev/feeds/` holds synthetic RSS 2.0 and Atom feeds, web pages that advertise
two feeds, one feed, or none, and an OPML subscription list, for trying the News
feed reader without the internet. Serve them on the loopback address from the
repository root:

```sh
python3 -m http.server 18090 --bind 127.0.0.1 --directory dev/feeds
```

- `http://127.0.0.1:18090/rss.xml`: three articles, one with a script, an event
  handler, a frame, a remote image on a `.invalid` host, a relative link, and a
  `javascript:` link that the reader must neutralise, and one without a date.
- `http://127.0.0.1:18090/atom.xml`: two entries, one with only an update time
  and a summary.
- `index.html`, `single.html`, and `not-a-feed.html`: pages for feed discovery
  in the Subscribe dialog.
- `subscriptions.opml`: the blog at the top level, the notes and a missing feed
  in the _Opus Tests_ folder, and an empty folder, for OPML import.

The files point only at `127.0.0.1` and reserved `.invalid` or `.test` hosts.
They are served directly rather than from a container: on the development Mac,
published loopback ports of containers on the stack's internal network refused
connections (see the INN note below). Edit a feed while
it is served to try updates. Check them with:

```sh
python3 -m unittest discover -s tests/dev -p test_feed_fixtures.py
```

CI runs this check.

> [!NOTE]
>
> A disposable Nextcloud server with Calendar, Contacts, Tasks, Notes, and News
> for the proposed [Nextcloud integration](../integrations/nextcloud.md) is
> planned under [#43](https://github.com/mikepadiernos/opus-mc/issues/43) and is
> not yet in the stack.

Dovecot submission relays to Mailpit. Stalwart's seed setup routes non-local
mail to Mailpit. Direct SMTP testing can also use Mailpit without
authentication. The test servers use self-signed certificates; accept them only
for these local accounts. Do not copy their certificate exception into a real
account.

Port defaults can be overridden with the matching `OPUS_MC_*_PORT` variables in
`dev/.env`: `STALWART_SMTP`, `STALWART_SUBMISSION`, `STALWART_IMAPS`,
`STALWART_POP3S`, `STALWART_SIEVE`, `STALWART_HTTP`, `STALWART_HTTPS`,
`DOVECOT_IMAP`, `DOVECOT_IMAPS`, `DOVECOT_POP3`, `DOVECOT_SUBMISSION`,
`DOVECOT_SIEVE`, `RADICALE`, `INN_NNTP`, `MAILPIT_SMTP`, and `MAILPIT_HTTP`.

## Offline scenario checks

`akonadi-sqlite-imapofflinescenariotest` runs the
[offline scenario](../philosophy/scope.md#offline-scenario) for mail with KDE's
IMAP resource against a test IMAP server. It syncs the INBOX, takes the resource
offline, flags a message and adds a new one, checks over IMAP that the server
has seen neither change, reconnects, and checks that both reached the server. It
skips itself unless the server is set, so CI only builds it. Use the synthetic
Dovecot account, which receives the test messages:

```sh
OPUS_MC_TEST_IMAP_HOST=dovecot OPUS_MC_TEST_IMAP_PORT=31143 \
OPUS_MC_TEST_IMAP_USER=alice@example.test \
OPUS_MC_TEST_IMAP_PASSWORD=opus-mc-dev \
  dbus-run-session -- ctest --test-dir build-dev -R imapofflinescenariotest
```

Run it from a container on the Compose network (or a host where the Dovecot
port reaches the server). Its isolated environment disables KDE Wallet, because
a headless run cannot answer wallet prompts: the IMAP resource then keeps the
password set over D-Bus in memory, but forgets it when it goes offline, so the
test hands it over again before reconnecting. On a desktop the resource rereads
it from the wallet.

On 2026-12-22 it passed in 9.5 s against Dovecot 2.4.5 with Debian's KDE PIM
24.12 IMAP resource.

It then checks conflicts on reconnect (#255): it flags two synced messages
offline while another client answers the first and deletes the second. After
reconnecting, the first has both flags on the server and here, the second is
gone here too, and the change journal is empty. On 2026-12-22 the whole test
passed in 12.5 s with the same server and resource.

`akonadi-sqlite-davofflinescenariotest` runs the same scenario for calendars and
contacts with KDE's DAV groupware resource against a test CalDAV/CardDAV server.
It creates a calendar and an address book for the run under the account's home
collection, syncs an event and a contact, takes the resource offline, changes
the event, adds a contact, and deletes the synced contact. It then checks over
HTTP that the server has seen none of it, reconnects, checks that all three
changes reached the server, and deletes both collections. It also checks that
the resource's change journal, which the Accounts window reads, counts the
waiting changes while offline and is empty after reconnecting. Use the
synthetic Radicale account:

```sh
OPUS_MC_TEST_DAV_URL=http://radicale:5232 \
OPUS_MC_TEST_DAV_USER=alice@example.test \
OPUS_MC_TEST_DAV_PASSWORD=opus-mc-dev \
  dbus-run-session -- ctest --test-dir build-dev -R davofflinescenariotest
```

The DAV resource reads its password only from the keychain and otherwise asks
for it in a dialog, so the test stores it in a Secret Service on the test bus
first. It starts `gnome-keyring-daemon` when no Secret Service is running and
skips when neither is available. KIO, which the resource uses for HTTP, also
needs `XDG_RUNTIME_DIR` set to a directory the test user owns.

On 2026-12-22 it passed in 74 s against Radicale 3.8.1 with Debian's KDE PIM
24.12 DAV resource.

When the build includes the conflict guard agent, the test then checks a
conflict (#281): it changes the event offline, replaces it on the server over
HTTP, reconnects, and checks that the server and Akonadi hold both the
server's version and the local one as a conflict copy, that the journal
is empty again, and that the conflict guard's file reports the conflict for
the account, as the Accounts window reads it. The test environment finds the agent in the build tree. On
2026-12-22 the whole test passed in 134 s against Radicale 3.8.1 with Debian's
KDE PIM 24.12 DAV resource.

`akonadi-sqlite-outboxofflinescenariotest` covers sending. It takes KDE's mail
dispatcher agent offline, queues a message in the local outbox, and restarts
the dispatcher. It checks that the message is still waiting and Mailpit has not
received it, then reconnects and checks that Mailpit received it and the outbox
is empty. It also checks the Bcc safety gate: a Bcc recipient gets the message,
the copy on the wire has no Bcc header, and the Sent copy keeps it:

```sh
OPUS_MC_TEST_SMTP_HOST=mailpit OPUS_MC_TEST_SMTP_PORT=1025 \
OPUS_MC_TEST_MAILPIT_URL=http://mailpit:8025 \
  dbus-run-session -- ctest --test-dir build-dev -R outboxofflinescenariotest
```

The dispatcher asks Opus MC's mail filter agent to filter each message before
and after sending, and gives up when the agent is not running. The test answers
in its place, so it does not need the agent installed.

On 2026-12-22 it passed in 6 s against Mailpit 1.31 with Debian's KDE PIM 24.12
mail dispatcher.

## Verification

Check the Compose contract, including required services, pinned image tags,
loopback-only published ports, and the isolated network, and that the news
fixtures are synthetic and thread correctly:

```sh
python3 -m unittest tests/dev/test_local_services.py
```

To check the news server alone, start INN and run only the news seeding twice;
the second run leaves the articles unchanged:

```sh
docker-compose -f dev/compose.yaml up -d --build inn
docker-compose -f dev/compose.yaml run --rm --no-deps -w /seed seed \
  python3 -c "import seed; seed.seed_news()"
```

This was run on 2026-12-20: both groups held their seeded articles (two and
one) after two runs, and the reply kept its `References` header. On the
development Mac, connections to the published loopback port were refused while
clients on the Compose network worked, so the host-port path is unverified
there.

These checks validate the stack and its fixtures; they do not exercise KMail
against the services. Use synthetic accounts and a disposable profile for manual
protocol checks. Add automated application-level tests only where the current
KMail/KDE PIM implementation exposes a stable integration boundary.
