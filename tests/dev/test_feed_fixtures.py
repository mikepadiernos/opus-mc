# SPDX-License-Identifier: GPL-2.0-or-later
"""Checks the static feed fixtures that the News feed reader is tried against."""

import functools
import http.server
import re
import threading
import unittest
import urllib.request
import xml.etree.ElementTree as ET
from pathlib import Path
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parents[2]
FEEDS = ROOT / "dev" / "feeds"
BASE = "http://127.0.0.1:18090/"
ATOM = "{http://www.w3.org/2005/Atom}"
# Hosts that can never reach a real server.
SAFE_HOSTS = {"127.0.0.1"}
SAFE_SUFFIXES = (".invalid", ".test")


class QuietHandler(http.server.SimpleHTTPRequestHandler):
    def log_message(self, format, *args):
        pass


def alternate_feeds(page):
    html = (FEEDS / page).read_text(encoding="utf-8")
    return re.findall(
        r'<link rel="alternate" type="application/(?:rss|atom)\+xml"[^>]*href="([^"]+)"',
        html,
    )


class FeedFixturesTest(unittest.TestCase):
    def test_rss_feed_has_distinct_articles(self):
        channel = ET.parse(FEEDS / "rss.xml").getroot().find("channel")
        self.assertEqual(channel.findtext("title"), "Opus Test Blog")
        guids = [item.findtext("guid") for item in channel.findall("item")]
        self.assertEqual(len(guids), 3)
        self.assertEqual(len(set(guids)), 3)

    def test_rss_feed_carries_content_the_reader_must_neutralise(self):
        content = (FEEDS / "rss.xml").read_text(encoding="utf-8")
        for marker in (
            "<script>",
            "onclick=",
            "<iframe",
            "tracker.invalid",
            "javascript:",
            'href="/posts/related.html"',
        ):
            with self.subTest(marker=marker):
                self.assertIn(marker, content)

    def test_atom_feed_has_distinct_entries(self):
        feed = ET.parse(FEEDS / "atom.xml").getroot()
        self.assertEqual(feed.tag, f"{ATOM}feed")
        ids = [entry.findtext(f"{ATOM}id") for entry in feed.findall(f"{ATOM}entry")]
        self.assertEqual(len(ids), 2)
        self.assertEqual(len(set(ids)), 2)

    def test_pages_advertise_the_expected_feeds(self):
        self.assertEqual(alternate_feeds("index.html"), ["/rss.xml", "atom.xml"])
        self.assertEqual(alternate_feeds("single.html"), ["atom.xml"])
        self.assertEqual(alternate_feeds("not-a-feed.html"), [])

    def test_opml_lists_the_fixture_feeds_in_folders(self):
        body = ET.parse(FEEDS / "subscriptions.opml").getroot().find("body")
        top = [
            outline.get("xmlUrl")
            for outline in body.findall("outline")
            if outline.get("xmlUrl")
        ]
        self.assertEqual(top, [BASE + "rss.xml"])
        folders = {
            outline.get("text"): outline
            for outline in body.findall("outline")
            if not outline.get("xmlUrl")
        }
        self.assertEqual(set(folders), {"Opus Tests", "Empty folder"})
        nested = [
            outline.get("xmlUrl")
            for outline in folders["Opus Tests"].findall("outline")
        ]
        self.assertEqual(nested, [BASE + "atom.xml", BASE + "missing.xml"])
        self.assertFalse((FEEDS / "missing.xml").exists())
        self.assertEqual(list(folders["Empty folder"]), [])

    def test_fixtures_point_only_at_local_or_reserved_hosts(self):
        for path in sorted(FEEDS.iterdir()):
            for address in re.findall(
                r"https?://[^\s\"'<>]+", path.read_text(encoding="utf-8")
            ):
                host = urlsplit(address).hostname or ""
                with self.subTest(file=path.name, address=address):
                    if "w3.org" in host or "purl.org" in host:
                        continue  # XML namespace names, never fetched.
                    self.assertTrue(
                        host in SAFE_HOSTS or host.endswith(SAFE_SUFFIXES), host
                    )

    def test_directory_serves_over_http(self):
        handler = functools.partial(QuietHandler, directory=str(FEEDS))
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            url = f"http://127.0.0.1:{server.server_address[1]}/rss.xml"
            with urllib.request.urlopen(url, timeout=10) as response:
                self.assertEqual(response.status, 200)
                self.assertIn("xml", response.headers.get("Content-Type", ""))
                self.assertIn(b"Opus Test Blog", response.read())
        finally:
            server.shutdown()
            server.server_close()


if __name__ == "__main__":
    unittest.main()
