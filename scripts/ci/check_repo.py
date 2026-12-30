#!/usr/bin/env python3
"""Reject retail media, personal home paths, user quotes, private machine names,
oversized files, invalid JSON and British spellings (check_spelling.py)."""

from __future__ import annotations

import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

import check_spelling

ROOT = Path(__file__).resolve().parents[2]
MAX_BYTES = 2 * 1024 * 1024
# The one larger file, and only as it is: streamer mode's CC0 song (D76). MP2, the
# only music format the game decodes, is not clean at the 118 kbit/s that fit.
LARGER = {"recomp/assets/audio/streamer/intro-song.mp2": "ac0216ea3ee26404b63b61da551c4235705d5c2506541347babd1ba8e9faa56f"}
README_IMAGE_SUFFIXES = {".jpg", ".png", ".gif", ".svg"}
README_IMAGE_MAX = 400 * 1024

# Scan bytes so embedded paths in binary assets are covered too. Placeholder
# forms such as ~/ and /home/<redacted>/ do not contain literal account names.
PERSONAL_HOME = re.compile(
    rb"/(?:home|Users)/[A-Za-z0-9_.-]+|(?i:[A-Za-z]:[\\/]+Users[\\/]+[A-Za-z0-9_.-]+)",
)


def has_personal_home(data: bytes) -> bool:
    return PERSONAL_HOME.search(data) is not None

# The repository is public: documentation, comments and logs never quote the
# user (user rule, 2026-11-29). Acceptance is written "User accepted."; reports
# and decisions are paraphrased. These catch the attributed forms used before.
QUOTE = r'["\u201c]'
USER_QUOTE = re.compile(
    r"\b(?:[Uu]ser|U)(?:[- ]accepted)?(?: and closed out)?(?:,? 20\d\d-\d\d-\d\d)?: " + QUOTE
    + r"|\((?:[Uu]ser|U)(?:,? 20\d\d-\d\d-\d\d)?: " + QUOTE
    + r"|\b[Aa]ccepted(?: and closed out)?,? 20\d\d-\d\d-\d\d: " + QUOTE
    + r"|\b[Nn]ote \d+ \(" + QUOTE
    + r"|" + QUOTE + r"[^\"\u201d\n]{0,80}\b(?:lock (?:it|us|this|them|todays?|in)\b[^\"\u201d\n]{0,30}\bin|close (?:it|us|this|them) out)\b"
)
TEXT_SUFFIXES = {".md", ".txt", ".py", ".c", ".cpp", ".h", ".inc", ".yml", ".yaml", ".sh", ".patch"}


def user_quote_lines(text: str) -> list[int]:
    return [n for n, line in enumerate(text.splitlines(), 1) if USER_QUOTE.search(line)]


def private_names() -> list[str]:
    """Host names of the user's machines, from an untracked local list.

    One name per line in ~/.config/dnttk/private-names, or comma-separated in
    DNTTK_PRIVATE_NAMES. The names themselves never enter the repository; CI
    has no list and skips this check.
    """
    import os
    names = [n for n in os.environ.get("DNTTK_PRIVATE_NAMES", "").split(",") if n.strip()]
    local = Path.home() / ".config" / "dnttk" / "private-names"
    if local.is_file():
        names += local.read_text(encoding="utf-8").split()
    return sorted({n.strip().lower() for n in names if n.strip()})

FORBIDDEN_SUFFIXES = {
    ".img",
    ".sub",
    ".ccd",
    ".bin",
    ".cue",
    ".iso",
    ".chd",
    ".ecm",
    ".mds",
    ".mdf",
    ".nrg",
    ".pbp",
    ".grp",
    ".wad",
    ".pk3",
    ".rff",
    ".mcd",
    ".mcr",
    ".mcs",
    ".gme",
    ".vmp",
    ".exe",
    ".dll",
    ".so",
    ".dylib",
    ".pst",
    ".pack",
    ".rom",
    ".o",
    ".a",
}

FORBIDDEN_NAMES = {
    "duke3d.grp",
    "scph1001.bin",
    "scph5501.bin",
    "scph7001.bin",
}

FORBIDDEN_PREFIXES = (
    "research/",
    "recomp/disc/",
    "recomp/generated/",
    "recomp/analysis/",
    "recomp/saves/",
    "recomp/config/",
    "recomp/assets/fonts/",
    "duke nukem",
    "documentation/logs/",
)

GITIGNORE_NEEDLES = (
    "/research/",
    "/recomp/disc/",
    "/recomp/generated/",
    "/recomp/analysis/",
    "/game/*",
    "!/game/README.md",
    "/Duke Nukem",
)


def tracked_files() -> list[str]:
    result = subprocess.run(
        ["git", "ls-files", "-z"],
        cwd=ROOT,
        check=True,
        stdout=subprocess.PIPE,
    )
    return [path for path in result.stdout.decode().split("\0") if path]


def main() -> int:
    errors: list[str] = []
    gitignore = (ROOT / ".gitignore").read_text(encoding="utf-8")
    for needle in GITIGNORE_NEEDLES:
        if needle not in gitignore:
            errors.append(f".gitignore is missing required pattern: {needle}")

    if "/recomp/" in gitignore.splitlines():
        errors.append("blanket recomp exclusion would hide the implementation")
    files = tracked_files()
    required = ("recomp/src/ttk/frame_replay.cpp", "recomp/src/ttk/modern_controls.cpp",
                "recomp/tools/local/build.py", "recomp/tools/local/run.py",
                "recomp/patches/time-to-kill-accepted-source.patch", ".gitmodules")
    for relative in required:
        if relative not in files:
            errors.append(f"required implementation missing: {relative}")
    entries = subprocess.check_output(["git", "ls-files", "--stage"], cwd=ROOT, text=True)
    allowed_links = {"recomp/psxrecomp", "recomp/recomp-ui"}
    for entry in entries.splitlines():
        if entry.startswith("160000 ") and entry.split("\t", 1)[1] not in allowed_links:
            errors.append(f"unexpected nested-repository pointer: {entry}")
    if not files:
        errors.append("git ls-files returned no tracked files")
    names = private_names()
    name_re = re.compile(rb"(?i)\b(?:" + b"|".join(re.escape(n.encode()) for n in names) + rb")\b") if names else None

    for relative in files:
        lowered = relative.lower()
        path = ROOT / relative
        if any(lowered.startswith(prefix) for prefix in FORBIDDEN_PREFIXES):
            errors.append(f"forbidden path tracked: {relative}")
            continue
        if lowered.startswith("game/") and relative != "game/README.md":
            errors.append(f"player media directory tracked: {relative}")
            continue
        if lowered.startswith("recomp/build"):
            errors.append(f"build output tracked: {relative}")
            continue
        suffix = Path(lowered).suffix
        name = Path(lowered).name
        if suffix in FORBIDDEN_SUFFIXES or name in FORBIDDEN_NAMES or name.startswith("scph"):
            errors.append(f"forbidden media/binary tracked: {relative}")
            continue
        if not path.is_file():
            continue
        size = path.stat().st_size
        if has_personal_home(path.read_bytes()):
            errors.append(f"personal home path in {relative}; use a relative path or redact the account")
        if name_re is not None and name_re.search(path.read_bytes()):
            errors.append(f"private machine name in {relative}; say the desktop, the field laptop or the TV PC")
        if suffix in TEXT_SUFFIXES and relative != "scripts/ci/check_repo.py":
            lines = user_quote_lines(path.read_text(encoding="utf-8", errors="replace"))
            if lines:
                shown = ", ".join(str(n) for n in lines[:5])
                errors.append(f"user quote in {relative} (lines {shown}); write 'User accepted.' or paraphrase")
        if size > MAX_BYTES and LARGER.get(relative) != hashlib.sha256(path.read_bytes()).hexdigest():
            errors.append(f"oversized blob ({size} bytes): {relative}")
        # D31: README images are our own captures and compositions, small web
        # images only (never extracted asset files such as font sheets).
        if lowered.startswith(".github/readme/") and (suffix not in README_IMAGE_SUFFIXES or size > README_IMAGE_MAX):
            errors.append(f"README image must be .jpg/.png/.gif/.svg under {README_IMAGE_MAX} bytes: {relative}")
        if suffix == ".json":
            try:
                json.loads(path.read_text(encoding="utf-8"))
            except (OSError, json.JSONDecodeError) as exc:
                errors.append(f"invalid JSON {relative}: {exc}")

    # D69: the project writes US English (exceptions: spelling-allow.txt).
    for finding in check_spelling.check_repository():
        errors.append(f"British spelling {finding} (US English; see scripts/ci/spelling-allow.txt)")

    if errors:
        print("Repository hygiene checks failed:")
        for error in errors:
            print(f"  - {error}")
        return 1

    json_count = sum(1 for relative in files if relative.lower().endswith(".json"))
    print(
        f"OK: {len(files)} tracked files, {json_count} JSON reports valid, "
        f"no retail media, no file over {MAX_BYTES} bytes, US spelling."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
