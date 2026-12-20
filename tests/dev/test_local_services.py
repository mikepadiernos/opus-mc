# SPDX-License-Identifier: GPL-2.0-or-later

import json
import re
import shutil
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
COMPOSE_FILE = ROOT / "dev" / "compose.yaml"
NEWS_FIXTURES = ROOT / "dev" / "seed" / "news"


def compose_command():
    if shutil.which("docker-compose"):
        return ["docker-compose"]
    if shutil.which("docker"):
        return ["docker", "compose"]
    if shutil.which("podman"):
        return ["podman", "compose"]
    raise RuntimeError("Docker Compose or docker-compose is required for this test")


def load_compose_config():
    command = compose_command() + [
        "-f",
        str(COMPOSE_FILE),
        "config",
        "--format",
        "json",
    ]
    result = subprocess.run(
        command, cwd=ROOT, capture_output=True, text=True, check=False
    )
    if result.returncode:
        raise RuntimeError(result.stderr.strip() or "Compose configuration failed")
    return json.loads(result.stdout)


class LocalServicesTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.config = load_compose_config()

    def test_protocol_services_and_fixture_seeder_are_present(self):
        self.assertTrue(
            {"dovecot", "inn", "mailpit", "radicale", "seed", "stalwart"}.issubset(
                self.config["services"]
            )
        )

    def test_published_ports_are_loopback_only(self):
        for service_name, service in self.config["services"].items():
            for port in service.get("ports", []):
                with self.subTest(service=service_name, port=port):
                    self.assertEqual(port.get("host_ip"), "127.0.0.1")

    def test_container_network_has_no_external_route(self):
        networks = self.config["networks"]
        internal_networks = {
            name for name, network in networks.items() if network.get("internal")
        }
        self.assertTrue(internal_networks)
        for service_name, service in self.config["services"].items():
            with self.subTest(service=service_name):
                self.assertEqual(set(service.get("networks", {})), internal_networks)

    def test_service_images_use_explicit_tags(self):
        for service_name, service in self.config["services"].items():
            image = service.get("image")
            if image:
                with self.subTest(service=service_name):
                    self.assertNotEqual(image.rsplit(":", 1)[-1], "latest")


def read_headers(article):
    header_block = article.read_text(encoding="utf-8").split("\n\n", 1)[0]
    return dict(line.split(": ", 1) for line in header_block.splitlines())


class NewsFixturesTest(unittest.TestCase):
    def test_each_test_group_has_articles(self):
        groups = sorted(path.name for path in NEWS_FIXTURES.iterdir() if path.is_dir())
        self.assertEqual(groups, ["opus.test.announce", "opus.test.general"])
        for group in groups:
            with self.subTest(group=group):
                self.assertTrue(list((NEWS_FIXTURES / group).glob("*.txt")))

    def test_articles_are_synthetic_and_posted_to_their_group(self):
        message_ids = set()
        for article in sorted(NEWS_FIXTURES.glob("*/*.txt")):
            with self.subTest(article=article.name):
                headers = read_headers(article)
                self.assertEqual(headers["Newsgroups"], article.parent.name)
                self.assertTrue(headers["Subject"])
                self.assertRegex(headers["From"], r"<[a-z]+@example\.test>$")
                self.assertRegex(headers["Message-ID"], r"^<[^<>@]+@opus\.test>$")
                message_ids.add(headers["Message-ID"])
        for article in sorted(NEWS_FIXTURES.glob("*/*.txt")):
            references = read_headers(article).get("References", "")
            for reference in re.findall(r"<[^>]+>", references):
                with self.subTest(article=article.name, reference=reference):
                    self.assertIn(reference, message_ids)


if __name__ == "__main__":
    unittest.main()
