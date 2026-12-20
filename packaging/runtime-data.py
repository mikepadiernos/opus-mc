#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Opus MC contributors
# SPDX-License-Identifier: BSD-3-Clause

"""Preserve desktop data while exposing only approved Akonadi agent metadata."""

import configparser
import json
import os
import sys
from pathlib import Path


def project_data(destination, data_home, payload, policy_file, sources):
    for path in (destination, data_home, payload, policy_file, *sources):
        if not path.is_absolute() or ":" in str(path):
            raise ValueError(
                f"runtime data paths must be absolute without colons: {path}"
            )
    if any((data_home / "akonadi/agents").glob("*.desktop")):
        raise ValueError("desktop runtime cannot use profile-local agent metadata")
    if not destination.is_dir() or any(destination.iterdir()):
        raise ValueError("runtime data destination must be an empty private directory")
    policy = json.loads(policy_file.read_text())
    if not isinstance(policy, dict) or not policy:
        raise ValueError("invalid desktop runtime agent policy")
    for name, agent in policy.items():
        if (
            not isinstance(agent, dict)
            or not isinstance(agent.get("id"), str)
            or not isinstance(agent.get("private"), bool)
            or not isinstance(agent.get("disabled", False), bool)
        ):
            # A malformed policy file is bad input data, reported like the other
            # ValueErrors that main() turns into a clean error message.
            raise ValueError(f"invalid desktop runtime agent policy entry: {name}")  # noqa: TRY004
    views = []
    for index, source in enumerate(sources):
        view = destination / str(index)
        view.mkdir()
        views.append(view)
        if not source.is_dir():
            continue
        for entry in source.iterdir():
            if entry.name != "akonadi":
                (view / entry.name).symlink_to(
                    entry, target_is_directory=entry.is_dir()
                )
                continue
            akonadi = view / "akonadi"
            akonadi.mkdir()
            for child in entry.iterdir():
                if child.name != "agents":
                    (akonadi / child.name).symlink_to(
                        child, target_is_directory=child.is_dir()
                    )
            agents = akonadi / "agents"
            agents.mkdir()
            for descriptor in (entry / "agents").glob("*.desktop"):
                allowed = policy.get(descriptor.name)
                if allowed is None or allowed.get("disabled", False):
                    continue
                if allowed["private"] and descriptor.parent != (
                    payload / "share/akonadi/agents"
                ):
                    continue
                config = configparser.ConfigParser(interpolation=None, strict=False)
                config.optionxform = str
                config.read_string(descriptor.read_text())
                desktop = config["Desktop Entry"]
                if (
                    desktop.get("Exec") != allowed["id"]
                    or desktop.get("X-Akonadi-Identifier") != allowed["id"]
                ):
                    raise ValueError(
                        f"unexpected agent executable or identity: {descriptor}"
                    )
                if allowed["private"]:
                    executable = payload / "bin" / allowed["id"]
                    if not executable.is_file() or not os.access(executable, os.X_OK):
                        raise ValueError(
                            f"private agent executable is missing: {executable}"
                        )
                    # Akonadi's AgentProcess expects a raw path, not a quoted Exec command.
                    desktop["Exec"] = str(executable)
                with (agents / descriptor.name).open("w") as stream:
                    config.write(stream, space_around_delimiters=False)
    return views


def main():
    if len(sys.argv) < 6:
        raise ValueError(
            "usage: opus-mc-runtime-data DESTINATION DATA_HOME PAYLOAD POLICY DATA_DIR..."
        )
    views = project_data(
        *(Path(value) for value in sys.argv[1:5]),
        [Path(value) for value in sys.argv[5:]],
    )
    print(":".join(map(str, views)))


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, configparser.Error) as error:
        print(
            f"opus-mc: cannot prepare the desktop runtime data: {error}",
            file=sys.stderr,
        )
        sys.exit(1)
