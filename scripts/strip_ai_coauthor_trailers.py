# SPDX-License-Identifier: GPL-2.0-or-later

"""Drop AI co-author trailers from a commit message.

Run as a commit-msg hook. Removes `Co-authored-by:` trailers that name a known
AI tool, so the tool is not credited as a contributor. Human co-authors are
kept, and the message is left untouched when nothing matches.
"""

import re
import sys
from pathlib import Path

AI_TOOLS = (
    "aider",
    "anthropic",
    "chatgpt",
    "claude",
    "codex",
    "copilot",
    "cursor",
    "devin",
    "gemini",
    "openai",
)

# The name part is matched up to "<" so that an email address alone
# does not hide a human co-author.
AI_TRAILER = re.compile(
    r"co-authored-by:[^<\n]*\b(?:" + "|".join(AI_TOOLS) + r")\b", re.IGNORECASE
)


def strip_ai_trailers(message: str) -> str:
    lines = message.splitlines(keepends=True)
    kept = [line for line in lines if not AI_TRAILER.match(line)]
    if len(kept) == len(lines):
        return message
    cleaned = "".join(kept).rstrip("\r\n")
    if message.endswith("\r\n"):
        return cleaned + "\r\n"
    return cleaned + "\n" if message.endswith("\n") else cleaned


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print("usage: strip_ai_coauthor_trailers.py COMMIT_MSG_FILE", file=sys.stderr)
        return 2
    path = Path(argv[1])
    message = path.read_text(encoding="utf-8")
    cleaned = strip_ai_trailers(message)
    if cleaned != message:
        path.write_text(cleaned, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
