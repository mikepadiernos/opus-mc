# SPDX-FileCopyrightText: 2026 Opus MC contributors
# SPDX-License-Identifier: BSD-3-Clause

import configparser
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HELPER = Path(__file__).resolve().parents[1] / "packaging" / "runtime-data.py"
POLICY = HELPER.parent / "runtime/agents.json"


class RuntimeDataTest(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.source = self.root / "system share"
        self.payload = self.root / "private payload"
        self.home = self.root / "profile data"
        self.view = self.root / "view"
        for directory in (self.source, self.home, self.view):
            directory.mkdir()

    def descriptor(self, source, name, executable):
        destination = source / "akonadi/agents" / name
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(
            "[Desktop Entry]\nType=Application\nName=Test provider\n"
            f"Exec={executable}\nX-Akonadi-Identifier={executable}\n"
        )
        return destination

    def run_helper(self, check=True):
        result = subprocess.run(
            [
                sys.executable,
                str(HELPER),
                str(self.view),
                str(self.home),
                str(self.payload),
                str(POLICY),
                str(self.payload / "share"),
                str(self.source),
            ],
            env=os.environ,
            text=True,
            capture_output=True,
            check=False,
        )
        if check:
            self.assertEqual(result.returncode, 0, result.stderr)
        return result

    def test_curates_agents_without_losing_desktop_data(self):
        self.descriptor(self.source, "imapresource.desktop", "akonadi_imap_resource")
        for name, executable in (
            ("ewsresource.desktop", "akonadi_ews_resource"),
            ("ewsmtaresource.desktop", "akonadi_ewsmta_resource"),
            ("graphresource.desktop", "akonadi_graph_resource"),
            ("custom.desktop", "unknown_resource"),
            ("migrationagent.desktop", "akonadi_migration_agent"),
            ("newmailnotifieragent.desktop", "akonadi_newmailnotifier_agent"),
        ):
            self.descriptor(self.source, name, executable)
        icons = self.source / "icons/test-theme"
        icons.mkdir(parents=True)
        (icons / "index.theme").write_text("test theme")
        (self.source / "akonadi/other-data").mkdir()
        result = self.run_helper()
        views = [Path(path) for path in result.stdout.strip().split(":")]
        self.assertTrue(all(path.is_absolute() for path in views))
        descriptors = [
            path.name for view in views for path in view.glob("akonadi/agents/*")
        ]
        self.assertEqual(descriptors, ["imapresource.desktop"])
        self.assertTrue((views[-1] / "icons/test-theme/index.theme").is_file())
        self.assertTrue((views[-1] / "akonadi/other-data").is_dir())
        self.assertTrue((self.source / "akonadi/agents/ewsresource.desktop").is_file())

    def test_owned_agent_uses_absolute_private_executable(self):
        self.descriptor(
            self.payload / "share", "snoozeagent.desktop", "akonadi_snooze_agent"
        )
        self.descriptor(self.source, "snoozeagent.desktop", "akonadi_snooze_agent")
        executable = self.payload / "bin/akonadi_snooze_agent"
        executable.parent.mkdir()
        executable.write_text("#!/bin/sh\nexit 0\n")
        executable.chmod(0o755)
        result = self.run_helper()
        views = [Path(path) for path in result.stdout.strip().split(":")]
        descriptors = [path for view in views for path in view.glob("akonadi/agents/*")]
        self.assertEqual(len(descriptors), 1)
        config = configparser.ConfigParser(interpolation=None)
        config.read(descriptors[0])
        self.assertEqual(config["Desktop Entry"]["Exec"], str(executable))
        self.assertEqual(
            config["Desktop Entry"]["X-Akonadi-Identifier"], "akonadi_snooze_agent"
        )

    def test_profile_local_metadata_is_rejected(self):
        self.descriptor(self.home, "ewsresource.desktop", "akonadi_ews_resource")
        result = self.run_helper(check=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("profile-local agent metadata", result.stderr)

    def test_approved_filename_cannot_hide_another_executable(self):
        self.descriptor(self.source, "imapresource.desktop", "akonadi_ews_resource")
        result = self.run_helper(check=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("unexpected agent executable", result.stderr)

    def test_native_copy_of_owned_agent_is_not_enabled(self):
        self.descriptor(self.source, "snoozeagent.desktop", "akonadi_snooze_agent")
        result = self.run_helper()
        views = [Path(path) for path in result.stdout.strip().split(":")]
        self.assertEqual(
            [path for view in views for path in view.glob("akonadi/agents/*.desktop")],
            [],
        )


if __name__ == "__main__":
    unittest.main()
