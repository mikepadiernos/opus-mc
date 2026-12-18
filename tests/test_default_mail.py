# SPDX-License-Identifier: BSD-3-Clause

import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HELPER = ROOT / "packaging" / "default-mail.py"
DESKTOP_ID = "io.github.mikepadiernos.opus-mc.desktop"
MIME = "x-scheme-handler/mailto"


class DefaultMailTest(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.root = Path(self.directory.name)
        self.env = os.environ | {
            "HOME": str(self.root / "home"),
            "XDG_CONFIG_HOME": str(self.root / "config"),
            "XDG_DATA_HOME": str(self.root / "data"),
            "XDG_STATE_HOME": str(self.root / "state"),
            "XDG_CACHE_HOME": str(self.root / "cache"),
            "XDG_RUNTIME_DIR": str(self.root / "runtime"),
            "XDG_CONFIG_DIRS": str(self.root / "empty"),
            "XDG_DATA_DIRS": str(self.root / "empty"),
            "XDG_CURRENT_DESKTOP": "X-Generic",
            "KDE_SESSION_VERSION": "",
            "KDE_FULL_SESSION": "",
            "DBUS_SESSION_BUS_ADDRESS": "unix:path=/nonexistent-test-bus",
        }
        (self.root / "config").mkdir()
        (self.root / "runtime").mkdir(mode=0o700)
        self.applications = self.root / "data/applications"
        self.applications.mkdir(parents=True)
        self.prefix = self.root / "custom prefix"
        self.desktop = self.prefix / "share/applications" / DESKTOP_ID
        self.desktop.parent.mkdir(parents=True)
        self.desktop.write_text(
            "[Desktop Entry]\nType=Application\nName=Opus MC\n"
            "Exec=/usr/bin/true %u\nMimeType=x-scheme-handler/mailto;\n"
        )
        self.pending = self.root / "pending.json"
        self.state = self.root / "state/opus-mc/default-mail.json"
        for desktop in ("original.desktop", "other.desktop"):
            (self.applications / desktop).write_text(
                self.desktop.read_text().replace("Name=Opus MC", "Name=Other Mail")
            )
        self.command("xdg-mime", "default", "original.desktop", MIME)

    def command(self, *args, check=True):
        return subprocess.run(
            args, env=self.env, text=True, capture_output=True, check=check
        )

    def helper(self, *args, check=True):
        return self.command(sys.executable, str(HELPER), *map(str, args), check=check)

    def prepare(self):
        self.helper("prepare", self.prefix, self.desktop, self.pending)

    def apply(self):
        self.helper("apply", self.pending)

    def current(self):
        return self.command("xdg-mime", "query", "default", MIME).stdout.strip()

    def test_explicit_selection_is_discoverable_and_restores_original(self):
        self.prepare()
        self.assertEqual(self.current(), "original.desktop")
        self.apply()
        self.assertEqual(self.current(), DESKTOP_ID)
        self.assertTrue((self.applications / DESKTOP_ID).is_file())
        self.assertEqual(self.state.stat().st_mode & 0o777, 0o600)
        self.prepare()
        self.apply()
        self.helper("restore", self.root / "different-prefix")
        self.assertEqual(self.current(), DESKTOP_ID)
        self.assertTrue(self.state.exists())
        self.helper("restore", self.prefix)
        self.assertEqual(self.current(), "original.desktop")
        self.assertFalse((self.applications / DESKTOP_ID).exists())
        self.assertFalse(self.state.exists())

    def test_restore_keeps_later_choices_and_unrelated_associations(self):
        self.prepare()
        self.apply()
        self.command("xdg-mime", "default", "other.desktop", MIME)
        self.command("xdg-mime", "default", "other.desktop", "text/plain")
        self.helper("restore", self.prefix)
        self.assertEqual(self.current(), "other.desktop")
        self.assertEqual(
            self.command("xdg-mime", "query", "default", "text/plain").stdout.strip(),
            "other.desktop",
        )
        self.assertNotIn(DESKTOP_ID, (self.root / "config/mimeapps.list").read_text())

    def test_no_previous_handler_leaves_no_dangling_default(self):
        (self.root / "config/mimeapps.list").unlink()
        for desktop in ("original.desktop", "other.desktop"):
            (self.applications / desktop).unlink()
        self.assertEqual(self.current(), "")
        self.prepare()
        self.apply()
        self.helper("restore", self.prefix)
        self.assertEqual(self.current(), "")
        self.assertNotIn(DESKTOP_ID, (self.root / "config/mimeapps.list").read_text())

    def test_untracked_desktop_entry_is_not_overwritten(self):
        destination = self.applications / DESKTOP_ID
        destination.write_text("user-owned entry\n")
        result = self.helper(
            "prepare", self.prefix, self.desktop, self.pending, check=False
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("untracked desktop entry", result.stderr)
        self.assertEqual(destination.read_text(), "user-owned entry\n")
        self.assertEqual(self.current(), "original.desktop")

    def test_user_modified_registration_is_preserved(self):
        self.prepare()
        self.apply()
        destination = self.applications / DESKTOP_ID
        destination.write_text(self.desktop.read_text().replace("Opus MC", "My Client"))
        self.helper("restore", self.prefix)
        self.assertEqual(self.current(), DESKTOP_ID)
        self.assertIn("Name=My Client", destination.read_text())
        self.assertFalse(self.state.exists())

    def test_user_prefix_does_not_remove_the_installed_entry(self):
        self.prefix = self.root / "user-prefix"
        applications = self.prefix / "share/applications"
        applications.mkdir(parents=True)
        (applications / "original.desktop").write_text(
            (self.applications / "original.desktop").read_text()
        )
        self.env["XDG_DATA_HOME"] = str(self.prefix / "share")
        self.prepare()
        installed = applications / DESKTOP_ID
        installed.write_text(self.desktop.read_text())
        self.apply()
        self.helper("restore", self.prefix)
        self.assertEqual(self.current(), "original.desktop")
        self.assertTrue(installed.exists())

    def test_different_xdg_context_does_not_remove_tracked_registration(self):
        self.prepare()
        self.apply()
        self.env["XDG_CONFIG_HOME"] = str(self.root / "different-config")
        restored = self.helper("restore", self.prefix, check=False)
        self.assertNotEqual(restored.returncode, 0)
        self.assertIn("different XDG environment", restored.stderr)
        self.assertTrue(self.state.exists())
        self.assertTrue((self.applications / DESKTOP_ID).exists())

    def test_failed_registration_rolls_back(self):
        self.prepare()
        tools = self.root / "bin"
        tools.mkdir()
        real_xdg_mime = self.command("which", "xdg-mime").stdout.strip()
        fake = tools / "xdg-mime"
        fake.write_text(
            "#!/usr/bin/env bash\n"
            f'"{real_xdg_mime}" "$@" || exit $?\n'
            f'if [[ "$1" == default && "$2" == {DESKTOP_ID} ]]; then exit 1; fi\n'
        )
        fake.chmod(0o755)
        self.env["PATH"] = str(tools) + os.pathsep + self.env["PATH"]
        result = self.helper("apply", self.pending, check=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(self.current(), "original.desktop")
        self.assertFalse((self.applications / DESKTOP_ID).exists())
        self.assertFalse(self.state.exists())

    def test_kde_email_preferences_are_restored_without_touching_other_keys(self):
        self.env["XDG_CURRENT_DESKTOP"] = "KDE"
        self.env["KDE_SESSION_VERSION"] = "6"
        config = self.root / "config/emaildefaults"
        config.write_text(
            "[Defaults]\nProfile=Work\n\n[PROFILE_Work]\n"
            "EmailClient=original-mail\nTerminalClient=true\nFullName=Test Person\n"
        )
        self.prepare()
        self.apply()
        self.assertIn("opus-mc", config.read_text())
        self.assertIn("TerminalClient=false", config.read_text())
        self.helper("restore", self.prefix)
        self.assertIn("EmailClient=original-mail", config.read_text())
        self.assertIn("TerminalClient=true", config.read_text())
        self.assertIn("FullName=Test Person", config.read_text())
        self.assertEqual(self.current(), "original.desktop")

    def test_kde_new_client_keeps_its_profile_and_terminal_preference(self):
        self.env["XDG_CURRENT_DESKTOP"] = "KDE"
        self.env["KDE_SESSION_VERSION"] = "6"
        self.prepare()
        self.apply()
        self.command(
            "kwriteconfig6",
            "--file",
            "emaildefaults",
            "--group",
            "PROFILE_Default",
            "--key",
            "EmailClient",
            "user-selected-client",
        )
        self.helper("restore", self.prefix)
        config = (self.root / "config/emaildefaults").read_text()
        self.assertIn("EmailClient=user-selected-client", config)
        self.assertIn("TerminalClient=false", config)
        self.assertIn("Profile=Default", config)

    def test_kde_missing_preferences_are_removed_on_restore(self):
        self.env["XDG_CURRENT_DESKTOP"] = "KDE"
        self.env["KDE_SESSION_VERSION"] = "6"
        self.prepare()
        self.apply()
        self.helper("restore", self.prefix)
        config = (self.root / "config/emaildefaults").read_text()
        self.assertNotIn("EmailClient=", config)
        self.assertNotIn("TerminalClient=", config)
        self.assertNotIn("Profile=", config)
        self.assertEqual(self.current(), "original.desktop")

    def test_explicit_reselection_preserves_the_most_recent_kde_choice(self):
        self.env["XDG_CURRENT_DESKTOP"] = "KDE"
        self.env["KDE_SESSION_VERSION"] = "6"
        self.prepare()
        self.apply()
        self.command(
            "kwriteconfig6",
            "--file",
            "emaildefaults",
            "--group",
            "PROFILE_Default",
            "--key",
            "EmailClient",
            "new-user-choice",
        )
        self.command("xdg-mime", "default", "other.desktop", MIME)
        self.prepare()
        self.apply()
        self.helper("restore", self.prefix)
        self.assertEqual(self.current(), "other.desktop")
        self.assertIn(
            "EmailClient=new-user-choice",
            (self.root / "config/emaildefaults").read_text(),
        )


if __name__ == "__main__":
    unittest.main()
