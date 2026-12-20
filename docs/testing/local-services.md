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
- Sample messages, one calendar event, and one contact are in `dev/seed/`.
- The containers persist test state in Compose-named volumes. `down -v` removes
  those volumes; it does not touch the user's KMail profile or mail.
- Pulling the images requires access to the configured container registries.

## Start and stop

Run these commands from the repository root with Docker Compose or a compatible
Podman Compose implementation:

```sh
docker-compose -f dev/compose.yaml config
docker-compose -f dev/compose.yaml up -d
docker-compose -f dev/compose.yaml logs -f seed
```

The seed job waits for the local services, creates the Stalwart test domain and
accounts, adds the sample mail to Stalwart and Dovecot, and uploads calendar and
contact fixtures to Radicale. It is safe to rerun:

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

> [!NOTE]
>
> Two more servers are planned, not yet in the stack, under
> [#43](https://github.com/mikepadiernos/opus-mc/issues/43): an NNTP server so
> News can verify reading and posting, and a disposable Nextcloud server with
> Calendar, Contacts, Tasks, Notes, and News for the proposed
> [Nextcloud integration](../integrations/nextcloud.md).

Dovecot submission relays to Mailpit. Stalwart's seed setup routes non-local
mail to Mailpit. Direct SMTP testing can also use Mailpit without
authentication. The test servers use self-signed certificates; accept them only
for these local accounts. Do not copy their certificate exception into a real
account.

Port defaults can be overridden with the matching `OPUS_MC_*_PORT` variables in
`dev/.env`: `STALWART_SMTP`, `STALWART_SUBMISSION`, `STALWART_IMAPS`,
`STALWART_POP3S`, `STALWART_SIEVE`, `STALWART_HTTP`, `STALWART_HTTPS`,
`DOVECOT_IMAP`, `DOVECOT_IMAPS`, `DOVECOT_POP3`, `DOVECOT_SUBMISSION`,
`DOVECOT_SIEVE`, `RADICALE`, `MAILPIT_SMTP`, and `MAILPIT_HTTP`.

## Verification

Check the Compose contract, including required services, pinned image tags,
loopback-only published ports, and the isolated network:

```sh
python3 -m unittest tests/dev/test_local_services.py
```

This check validates the stack configuration; it does not exercise KMail against
the services. Use synthetic accounts and a disposable profile for manual
protocol checks. Add automated application-level tests only where the current
KMail/KDE PIM implementation exposes a stable integration boundary.
