# SPDX-License-Identifier: GPL-2.0-or-later

import base64
import imaplib
import json
import socket
import ssl
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

SEED_DIR = Path(__file__).resolve().parent
DOMAIN = "example.test"
USERS = ("alice", "bob")
SEED_USER = f"alice@{DOMAIN}"
PASSWORD = "opus-mc-dev"
STALWART_ADMIN = ("admin", PASSWORD)
STALWART_HTTP = "http://stalwart:8080"
RADICALE_HTTP = "http://radicale:5232"
NNTP_HOST = "inn"
NNTP_PORT = 119
INSECURE_TLS = ssl.create_default_context()
INSECURE_TLS.check_hostname = False
INSECURE_TLS.verify_mode = ssl.CERT_NONE


def log(message):
    print(f"seed: {message}", flush=True)


def wait_for(host, port, timeout=120):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            with socket.create_connection((host, port), timeout=2):
                return
        except OSError:
            time.sleep(1)
    raise SystemExit(f"seed: {host}:{port} did not become available in {timeout}s")


def basic_auth(username, password):
    value = f"{username}:{password}".encode()
    return "Basic " + base64.b64encode(value).decode("ascii")


def http_request(method, url, auth, body=None, headers=None):
    request = urllib.request.Request(url, data=body, method=method)
    request.add_header("Authorization", basic_auth(*auth))
    for name, value in (headers or {}).items():
        request.add_header(name, value)
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            return response.status, response.read()
    except urllib.error.HTTPError as error:
        return error.code, error.read()


def jmap(*calls):
    payload = {
        "using": ["urn:ietf:params:jmap:core", "urn:stalwart:jmap"],
        "methodCalls": [
            [name, args, str(index)] for index, (name, args) in enumerate(calls)
        ],
    }
    request = urllib.request.Request(
        f"{STALWART_HTTP}/jmap",
        data=json.dumps(payload).encode(),
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    request.add_header("Authorization", basic_auth(*STALWART_ADMIN))
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            raw = response.read()
    except urllib.error.HTTPError as error:
        raise SystemExit(f"seed: Stalwart management returned {error.code}") from error

    responses = [entry[1] for entry in json.loads(raw)["methodResponses"]]
    for (name, _), result in zip(calls, responses):
        if (
            result.get("type") == "error"
            or result.get("notCreated")
            or result.get("notUpdated")
        ):
            raise SystemExit(f"seed: Stalwart {name} failed: {json.dumps(result)}")
    return responses


def create_stalwart_accounts(domain_id):
    existing = jmap(
        ("x:Account/get", {"ids": None, "properties": ["name", "domainId"]})
    )[0]["list"]
    known_names = {account["name"] for account in existing}
    missing = [user for user in USERS if user not in known_names]
    if not missing:
        return

    accounts = {
        user: {
            "@type": "User",
            "name": user,
            "domainId": domain_id,
            "credentials": {"0": {"@type": "Password", "secret": PASSWORD}},
        }
        for user in missing
    }
    jmap(("x:Account/set", {"create": accounts}))


def configure_stalwart():
    wait_for("stalwart", 8080)
    domains = jmap(("x:Domain/get", {"ids": None, "properties": ["name"]}))[0]["list"]
    domain = next((entry for entry in domains if entry["name"] == DOMAIN), None)
    if domain is None:
        domain_result = jmap(
            (
                "x:Domain/set",
                {
                    "create": {
                        "opus": {
                            "name": DOMAIN,
                            "isEnabled": True,
                            "certificateManagement": {"@type": "Manual"},
                            "dnsManagement": {"@type": "Manual"},
                            "dkimManagement": {"@type": "Manual"},
                        }
                    }
                },
            )
        )[0]
        domain_id = domain_result["created"]["opus"]["id"]
    else:
        domain_id = domain["id"]

    create_stalwart_accounts(domain_id)
    jmap(
        (
            "x:SystemSettings/set",
            {
                "update": {
                    "singleton": {
                        "defaultDomainId": domain_id,
                        "defaultHostname": f"mail.{DOMAIN}",
                    }
                }
            },
        ),
        (
            "x:MtaStageAuth/set",
            {
                "update": {
                    "singleton": {
                        "saslMechanisms": {
                            "match": {
                                "0": {
                                    "if": "local_port != 25",
                                    "then": "[plain, login]",
                                }
                            },
                            "else": "false",
                        }
                    }
                }
            },
        ),
    )

    routes = jmap(("x:MtaRoute/get", {"ids": None, "properties": ["name"]}))[0]["list"]
    if not any(route["name"] == "mailpit" for route in routes):
        jmap(
            (
                "x:MtaRoute/set",
                {
                    "create": {
                        "mailpit": {
                            "@type": "Relay",
                            "name": "mailpit",
                            "description": "Local development mail sink",
                            "address": "mailpit",
                            "port": 1025,
                            "protocol": "smtp",
                        }
                    }
                },
            )
        )
    jmap(
        (
            "x:MtaOutboundStrategy/set",
            {
                "update": {
                    "singleton": {
                        "route": {
                            "match": {
                                "0": {
                                    "if": "is_local_domain(rcpt_domain)",
                                    "then": "'local'",
                                }
                            },
                            "else": "'mailpit'",
                        }
                    }
                }
            },
        ),
        ("x:Action/set", {"create": {"reload": {"@type": "ReloadSettings"}}}),
    )
    log("Stalwart accounts and local outbound relay are configured")


def connect_imap(server, host, port, use_tls):
    wait_for(host, port)
    for attempt in range(30):
        try:
            if use_tls:
                connection = imaplib.IMAP4_SSL(host, port, ssl_context=INSECURE_TLS)
            else:
                connection = imaplib.IMAP4(host, port)
            connection.login(SEED_USER, PASSWORD)
            return connection
        except (imaplib.IMAP4.error, OSError) as error:
            if attempt == 29:
                raise SystemExit(
                    f"seed: {server} IMAP login failed: {error}"
                ) from error
            time.sleep(1)
    raise SystemExit(f"seed: {server} IMAP login failed")


def seed_mail(server, connection):
    mail_root = SEED_DIR / "mail"
    for folder in sorted(path for path in mail_root.iterdir() if path.is_dir()):
        mailbox = folder.name
        status, count = connection.select(mailbox)
        if status != "OK":
            if mailbox.upper() == "INBOX":
                raise SystemExit(f"seed: {server} cannot open INBOX")
            status, _ = connection.create(mailbox)
            if status != "OK":
                raise SystemExit(f"seed: {server} cannot create mailbox {mailbox}")
            status, count = connection.select(mailbox)
            if status != "OK":
                raise SystemExit(f"seed: {server} cannot open mailbox {mailbox}")
        if int(count[0]) > 0:
            continue
        for message in sorted(folder.glob("*.eml")):
            raw = message.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
            status, _ = connection.append(mailbox, None, None, raw)
            if status != "OK":
                raise SystemExit(f"seed: {server} could not append {message.name}")
    connection.logout()
    log(f"{server} mail fixtures are ready")


def seed_mailboxes():
    seed_mail(
        "Stalwart",
        connect_imap("Stalwart", "stalwart", 993, use_tls=True),
    )
    seed_mail(
        "Dovecot",
        connect_imap("Dovecot", "dovecot", 31143, use_tls=False),
    )


def radicale_request(method, url, body=None, content_type=None):
    headers = {"Depth": "0"} if method == "PROPFIND" else {}
    if content_type:
        headers["Content-Type"] = content_type
    return http_request(
        method,
        url,
        (SEED_USER, PASSWORD),
        body,
        headers,
    )


def seed_dav_collection(base_url, collection, method, body, resource_dir, media_type):
    collection_url = f"{base_url}{collection}/"
    status, _ = radicale_request(
        method,
        collection_url,
        body,
        "application/xml",
    )
    if status not in (201, 405, 409):
        raise SystemExit(f"seed: could not create {collection}: HTTP {status}")
    for resource in sorted(resource_dir.glob("*")):
        url = collection_url + urllib.parse.quote(resource.name)
        status, _ = radicale_request(
            "PUT",
            url,
            resource.read_bytes(),
            media_type,
        )
        if status not in (201, 204):
            raise SystemExit(f"seed: could not upload {resource.name}: HTTP {status}")


def seed_radicale():
    username = urllib.parse.quote(SEED_USER, safe="")
    base_url = f"{RADICALE_HTTP}/{username}/"
    status, _ = radicale_request("PROPFIND", base_url)
    if status != 207:
        raise SystemExit(f"seed: Radicale principal lookup returned HTTP {status}")

    calendar = b"""<?xml version="1.0" encoding="utf-8"?>
<C:mkcalendar xmlns:D="DAV:" xmlns:C="urn:ietf:params:xml:ns:caldav">
  <D:set><D:prop><D:displayname>Opus MC test calendar</D:displayname>
  <C:supported-calendar-component-set><C:comp name="VEVENT"/></C:supported-calendar-component-set>
  </D:prop></D:set>
</C:mkcalendar>"""
    addressbook = b"""<?xml version="1.0" encoding="utf-8"?>
<D:mkcol xmlns:D="DAV:" xmlns:A="urn:ietf:params:xml:ns:carddav">
  <D:set><D:prop><D:resourcetype><D:collection/><A:addressbook/></D:resourcetype>
  <D:displayname>Opus MC test contacts</D:displayname></D:prop></D:set>
</D:mkcol>"""
    seed_dav_collection(
        base_url,
        "calendar",
        "MKCALENDAR",
        calendar,
        SEED_DIR / "calendar",
        "text/calendar",
    )
    seed_dav_collection(
        base_url,
        "contacts",
        "MKCOL",
        addressbook,
        SEED_DIR / "contacts",
        "text/vcard",
    )
    log("Radicale calendar and contact fixtures are ready")


class NntpSession:
    """A minimal NNTP client; Python 3.13 no longer ships nntplib."""

    def __init__(self, host, port):
        wait_for(host, port)
        self.socket = socket.create_connection((host, port), timeout=30)
        self.stream = self.socket.makefile("rwb")
        greeting = self.read_line()
        if not greeting.startswith("200"):
            raise SystemExit(f"seed: NNTP server does not allow posting: {greeting}")
        self.command("MODE READER", "200")

    def read_line(self):
        return self.stream.readline().decode("utf-8", "replace").rstrip("\r\n")

    def command(self, line, expected):
        self.stream.write(line.encode() + b"\r\n")
        self.stream.flush()
        response = self.read_line()
        if not response.startswith(expected):
            raise SystemExit(f"seed: NNTP {line.split()[0]} failed: {response}")
        return response

    def article_count(self, group):
        return int(self.command(f"GROUP {group}", "211").split()[1])

    def post(self, article):
        self.command("POST", "340")
        lines = article.replace(b"\r\n", b"\n").rstrip(b"\n").split(b"\n")
        # Dot-stuff lines that begin with a period (RFC 3977 section 3.1.1).
        body = b"".join(
            (b"." + line if line.startswith(b".") else line) + b"\r\n" for line in lines
        )
        self.stream.write(body + b".\r\n")
        self.stream.flush()
        response = self.read_line()
        if not response.startswith("240"):
            raise SystemExit(f"seed: NNTP article was rejected: {response}")

    def close(self):
        self.command("QUIT", "205")
        self.socket.close()


def seed_news():
    session = NntpSession(NNTP_HOST, NNTP_PORT)
    for group_dir in sorted(path for path in (SEED_DIR / "news").iterdir()):
        if session.article_count(group_dir.name) > 0:
            continue
        for article in sorted(group_dir.glob("*.txt")):
            session.post(article.read_bytes())
    session.close()
    log("INN newsgroup fixtures are ready")


def main():
    configure_stalwart()
    seed_mailboxes()
    seed_radicale()
    seed_news()
    log("done")


if __name__ == "__main__":
    main()
