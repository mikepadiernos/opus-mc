# SPDX-License-Identifier: BSD-3-Clause
"""Opt-in, per-user mail defaults with scoped restoration on uninstall."""

import json
import os
import shlex
import shutil
import subprocess
import sys
import tempfile
import uuid
from dataclasses import asdict, dataclass
from pathlib import Path

DESKTOP_ID = "io.github.mikepadiernos.opus-mc.desktop"
MIME = "x-scheme-handler/mailto"


@dataclass
class KdeDefaults:
    profile: str
    previous_profile: str | None
    previous_client: str | None
    previous_terminal: str | None
    command: str


@dataclass
class MailDefaults:
    prefix: str
    previous_handler: str
    desktop_text: str
    copied_desktop: bool
    kde: KdeDefaults | None
    config_home: str
    applications_dir: str
    version: int = 1


def xdg_home(variable: str, fallback: str) -> Path:
    """Return an absolute user XDG directory; reject invalid environment paths."""
    directory = Path(os.environ.get(variable) or Path.home() / fallback)
    if not directory.is_absolute():
        raise ValueError(f"{variable} must be absolute")
    return directory


def state_path() -> Path:
    """Return the user's persistent installer-defaults record."""
    return xdg_home("XDG_STATE_HOME", ".local/state") / "opus-mc/default-mail.json"


def applications_path() -> Path:
    """Return the real desktop session's user application directory."""
    return xdg_home("XDG_DATA_HOME", ".local/share") / "applications"


def run(*arguments: str) -> str:
    """Run a desktop utility, returning stdout or raising on command failure."""
    return subprocess.run(
        arguments, check=True, text=True, capture_output=True
    ).stdout.rstrip("\n")


def atomic_write(path: Path, text: str) -> None:
    """Atomically write a private user file, raising on filesystem errors."""
    path.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
    descriptor, temporary = tempfile.mkstemp(prefix=".opus-mc-", dir=path.parent)
    try:
        with os.fdopen(descriptor, "w") as stream:
            stream.write(text)
        os.replace(temporary, path)
    finally:
        Path(temporary).unlink(missing_ok=True)


def load_state(path: Path) -> MailDefaults:
    """Read a versioned defaults record; reject unsupported or malformed JSON."""
    fields = json.loads(path.read_text())
    if not isinstance(fields, dict) or fields.get("version") != 1:
        raise ValueError(f"invalid default-mail state: {path}")
    if fields["kde"] is not None:
        fields["kde"] = KdeDefaults(**fields["kde"])
    return MailDefaults(**fields)


def read_kde(group: str, key: str) -> str | None:
    """Read a KDE email preference, distinguishing missing and empty values."""
    missing = f"opus-mc-missing-{uuid.uuid4()}"
    value = run(
        "kreadconfig6",
        "--file",
        "emaildefaults",
        "--group",
        group,
        "--key",
        key,
        "--default",
        missing,
    )
    return None if value == missing else value


def write_kde(group: str, key: str, value: str | None) -> None:
    """Set or delete one KDE email preference without replacing other keys."""
    arguments = [
        "kwriteconfig6",
        "--file",
        "emaildefaults",
        "--group",
        group,
        "--key",
        key,
    ]
    arguments.extend(["--delete"] if value is None else ["--", value])
    run(*arguments)
    if read_kde(group, key) != value:
        raise ValueError(f"KDE did not accept emaildefaults/{group}/{key}")


def require_tools(kde: bool) -> None:
    """Fail before changing preferences when required desktop tools are absent."""
    tools = ["xdg-mime", "update-desktop-database"]
    if kde:
        tools.extend(["kreadconfig6", "kwriteconfig6"])
    for tool in tools:
        if shutil.which(tool) is None:
            raise ValueError(f"required default-mail tool is missing: {tool}")


def require_context(defaults: MailDefaults) -> None:
    """Reject preference restoration or selection in a different desktop context."""
    if defaults.config_home != str(
        xdg_home("XDG_CONFIG_HOME", ".config").resolve()
    ) or defaults.applications_dir != str(applications_path().resolve()):
        raise ValueError(
            "registration belongs to a different XDG environment; "
            "use the original XDG_CONFIG_HOME and XDG_DATA_HOME"
        )


def snapshot_kde(prefix: Path, previous: KdeDefaults | None) -> KdeDefaults:
    """Preserve the latest user choice while retaining backups of our own values."""
    profile = read_kde("Defaults", "Profile")
    name = profile or "Default"
    client = read_kde(f"PROFILE_{name}", "EmailClient")
    terminal = read_kde(f"PROFILE_{name}", "TerminalClient")
    command = shlex.join([str(prefix / "bin/opus-mc")])
    if previous is not None and previous.profile == name and client == previous.command:
        return KdeDefaults(
            name,
            previous.previous_profile,
            previous.previous_client,
            previous.previous_terminal if terminal == "false" else terminal,
            command,
        )
    return KdeDefaults(
        name,
        profile,
        None if client == command else client,
        terminal,
        command,
    )


def prepare(prefix: Path, desktop: Path, pending: Path) -> None:
    """Snapshot defaults before publishing this installation's desktop entry."""
    is_kde = (
        "KDE" in os.environ.get("XDG_CURRENT_DESKTOP", "").split(":")
        or os.environ.get("KDE_SESSION_VERSION") == "6"
    )
    require_tools(is_kde)
    previous = load_state(state_path()) if state_path().exists() else None
    if previous is not None and previous.prefix != str(prefix):
        raise ValueError("another installation owns default-mail registration")
    if previous is not None:
        require_context(previous)
    destination = applications_path() / DESKTOP_ID
    copied = destination != prefix / "share/applications" / DESKTOP_ID
    if (
        copied
        and destination.exists()
        and (previous is None or destination.read_text() != previous.desktop_text)
    ):
        raise ValueError(
            f"refusing to overwrite an untracked desktop entry: {destination}"
        )
    handler = run("xdg-mime", "query", "default", MIME)
    if handler == DESKTOP_ID:
        handler = previous.previous_handler if previous else ""
    kde = previous.kde if previous else None
    if is_kde:
        kde = snapshot_kde(prefix, kde)
    defaults = MailDefaults(
        prefix=str(prefix),
        previous_handler=handler,
        desktop_text=desktop.read_text(),
        copied_desktop=copied,
        kde=kde,
        config_home=str(xdg_home("XDG_CONFIG_HOME", ".config").resolve()),
        applications_dir=str(applications_path().resolve()),
    )
    atomic_write(pending, json.dumps(asdict(defaults), indent=2) + "\n")


def remove_associations() -> None:
    """Remove only our mailto ID from per-user MIME preferences, preserving others."""
    config = xdg_home("XDG_CONFIG_HOME", ".config")
    for directory in (config, applications_path()):
        paths = {directory / "mimeapps.list", *directory.glob("*-mimeapps.list")}
        for path in paths:
            if not path.is_file():
                continue
            section = ""
            original = path.read_text()
            lines = []
            for line in original.splitlines(keepends=True):
                if line.strip().startswith("["):
                    section = line.strip()
                key, separator, value = line.partition("=")
                if section in ("[Default Applications]", "[Added Associations]") and (
                    separator and key.strip() == MIME
                ):
                    handlers = value.strip().split(";")
                    if DESKTOP_ID in handlers:
                        remaining = [
                            entry for entry in handlers if entry and entry != DESKTOP_ID
                        ]
                        if not remaining:
                            continue
                        line = key + "=" + ";".join(remaining) + ";\n"
                lines.append(line)
            updated = "".join(lines)
            if updated != original:
                atomic_write(path.resolve(), updated)


def restore_kde(kde: KdeDefaults, *, rollback: bool) -> None:
    """Restore still-owned KDE preferences, preserving a subsequently chosen client."""
    group = f"PROFILE_{kde.profile}"
    if not rollback and read_kde(group, "EmailClient") != kde.command:
        return
    preferences = (
        (group, "EmailClient", kde.command, kde.previous_client),
        (group, "TerminalClient", "false", kde.previous_terminal),
        ("Defaults", "Profile", kde.profile, kde.previous_profile),
    )
    for group, key, selected, previous in preferences:
        if read_kde(group, key) == selected:
            write_kde(group, key, previous)


def restore(prefix: Path, *, rollback: bool = False) -> None:
    """Restore still-owned defaults and registration; retain state on failure."""
    if not state_path().exists():
        return
    defaults = load_state(state_path())
    if defaults.prefix != str(prefix):
        return
    require_context(defaults)
    require_tools(defaults.kde is not None)
    destination = applications_path() / DESKTOP_ID
    modified = (
        defaults.copied_desktop
        and destination.exists()
        and destination.read_text() != defaults.desktop_text
    )
    owned = not modified and run("xdg-mime", "query", "default", MIME) == DESKTOP_ID
    if not modified:
        remove_associations()
    if owned and defaults.previous_handler:
        run("xdg-mime", "default", defaults.previous_handler, MIME)
        if run("xdg-mime", "query", "default", MIME) != defaults.previous_handler:
            raise ValueError(
                "could not restore the previous mail handler; state retained"
            )
    if defaults.kde is not None:
        restore_kde(defaults.kde, rollback=rollback)
    if defaults.copied_desktop and destination.exists():
        if destination.read_text() == defaults.desktop_text:
            destination.unlink()
        else:
            print(
                f"opus-mc: preserving modified desktop entry: {destination}",
                file=sys.stderr,
            )
    run("update-desktop-database", str(applications_path()))
    state_path().unlink()


def apply(pending: Path) -> None:
    """Publish a prepared default selection, rolling back expected setup failures."""
    defaults = load_state(pending)
    require_context(defaults)
    require_tools(defaults.kde is not None)
    atomic_write(state_path(), json.dumps(asdict(defaults), indent=2) + "\n")
    try:
        if defaults.copied_desktop:
            atomic_write(applications_path() / DESKTOP_ID, defaults.desktop_text)
        xdg_home("XDG_CONFIG_HOME", ".config").mkdir(parents=True, exist_ok=True)
        run("update-desktop-database", str(applications_path()))
        run("xdg-mime", "default", DESKTOP_ID, MIME)
        if run("xdg-mime", "query", "default", MIME) != DESKTOP_ID:
            raise ValueError("desktop did not accept Opus MC as the mailto handler")
        if defaults.kde is not None:
            kde = defaults.kde
            write_kde("Defaults", "Profile", kde.profile)
            write_kde(f"PROFILE_{kde.profile}", "EmailClient", kde.command)
            write_kde(f"PROFILE_{kde.profile}", "TerminalClient", "false")
    except (OSError, ValueError, subprocess.CalledProcessError):
        try:
            restore(Path(defaults.prefix), rollback=True)
        except (OSError, ValueError, subprocess.CalledProcessError) as error:
            print(
                f"opus-mc: default-mail rollback failed; state retained: {error}",
                file=sys.stderr,
            )
        raise


def main() -> None:
    """Dispatch installer-only actions in the invoking user's desktop context."""
    if os.geteuid() == 0:
        raise ValueError("run default-mail selection as your desktop user, not root")
    arguments = sys.argv[1:]
    match arguments:
        case ["prepare", prefix, desktop, pending]:
            prepare(Path(prefix).resolve(), Path(desktop), Path(pending))
        case ["apply", pending]:
            apply(Path(pending))
        case ["restore", prefix]:
            restore(Path(prefix).resolve())
        case _:
            raise ValueError(
                "expected prepare PREFIX DESKTOP STATE, apply STATE, or restore PREFIX"
            )


if __name__ == "__main__":
    try:
        main()
    except (
        OSError,
        ValueError,
        TypeError,
        KeyError,
        subprocess.CalledProcessError,
    ) as error:
        print(f"opus-mc: default-mail setup failed: {error}", file=sys.stderr)
        if isinstance(error, subprocess.CalledProcessError) and error.stderr:
            print(error.stderr.rstrip(), file=sys.stderr)
        sys.exit(1)
