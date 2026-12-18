# SPDX-License-Identifier: GPL-2.0-or-later

import json
import shutil
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
COMPOSE_FILE = ROOT / "dev" / "compose.yaml"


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
            {"dovecot", "mailpit", "radicale", "seed", "stalwart"}.issubset(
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


if __name__ == "__main__":
    unittest.main()
