#!/usr/bin/env python3
"""Reject British spellings in the repository's own text (D69).

The project is written in US English: menus, console replies, notices,
launcher output, documentation, job files, code comments, test names and
messages. This check reads every tracked text file and reports words such as
colour, centre, behaviour, cancelled, grey or organise, with the US spelling.

What it reads:
- Markdown and plain text: prose. Fenced blocks, inline code spans, URLs,
  link targets and paths are skipped.
- Code (C/C++, Python, TOML, YAML, shell, CMake, JSON): comments and string
  literals only. Code itself is never read.
- The framework patch: only the lines it adds.

Identifiers are never words: a token with an underscore, a digit or camelCase
(`jewel_colours`, `KeycardRecolour`, `DNTTK_JEWEL_COLOURS`) passes. A name that
must keep a British spelling (a console alias, a data key, an environment
value, a historical quotation) goes in scripts/ci/spelling-allow.txt.

The word list is explicit, not a blanket -ise rule, so advertise, surprise,
exercise, cancellation and analyses pass.
"""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ALLOW_FILE = Path(__file__).with_name("spelling-allow.txt")

# Skipped entirely: applied patch history, captured game output, licenses.
SKIP_PREFIXES = ("recomp/patches/history/", "documentation/reports/", "game/")
SKIP_NAMES = {"LICENSE", "LICENSE.txt", "COPYING"}
PROSE_EXT = (".md", ".mdc", ".txt")
C_EXT = (".c", ".cpp", ".h", ".hpp", ".inc", ".def", ".glsl")
HASH_EXT = (".py", ".toml", ".yml", ".yaml", ".sh", ".cmake")
JSON_EXT = (".json",)

# Lowercase pattern -> replacement (string template or function). Applied
# inside one lowercase word segment, in order.
_RULES = [
    (r"colour", "color"), (r"behaviour", "behavior"), (r"armour", "armor"),
    (r"neighbour", "neighbor"), (r"(?<!d)favour", "favor"), (r"honour", "honor"),
    (r"vapour", "vapor"), (r"flavour", "flavor"), (r"humour", "humor"),
    (r"(?<![a-z])labour", "labor"), (r"harbour", "harbor"), (r"rumour", "rumor"),
    (r"(?<![a-z])odour", "odor"), (r"endeavour", "endeavor"),
    (r"centr(e|es)(?![a-z])", lambda m: "center" if m.group(1) == "e" else "centers"),
    (r"centred", "centered"), (r"centring", "centering"),
    (r"(?<![a-z])metre", "meter"), (r"millimetre", "millimeter"),
    (r"centimetre", "centimeter"), (r"kilometre", "kilometer"),
    (r"(?<![a-z])litre", "liter"), (r"theatre", "theater"), (r"(?<![a-z])fibre", "fiber"),
    (r"calibre", "caliber"), (r"(?<![a-z])sabre", "saber"), (r"spectre", "specter"),
    (r"(?<![a-z])sombre", "somber"), (r"(?<![a-z])grey", "gray"),
    (r"judgement", "judgment"), (r"artefact", "artifact"),
    (r"catalogu(e|es|ed|ing)(?![a-z])",
     lambda m: "catalog" + {"e": "", "es": "s", "ed": "ed", "ing": "ing"}[m.group(1)]),
    (r"analogue", "analog"), (r"(?<![a-z])licence", "license"),
    (r"(?<![a-z])defence", "defense"), (r"(?<![a-z])offence", "offense"),
    (r"(cancel|label|model|travel|level|signal|panel|equal|fuel|channel|tunnel|dial|marshal"
     r"|swivel|shovel|unravel|counsel|rival|total|jewel)l(ed|ing|er|ers)(?![a-z])", r"\1\2"),
    (r"(?<![a-z])maths(?![a-z])", "math"), (r"(?<![a-z])kerb", "curb"),
    (r"(?<![a-z])storeys(?![a-z])", "stories"), (r"(?<![a-z])storey(?![a-z])", "story"),
    (r"(?<![a-z])programme(s?)(?![a-z])", r"program\1"),
    (r"(?<![a-z])whilst(?![a-z])", "while"), (r"(?<![a-z])amongst(?![a-z])", "among"),
    (r"acknowledgement", "acknowledgment"), (r"anticlockwise", "counterclockwise"),
    (r"manoeuvr(e|es|ed|ing)",
     lambda m: {"e": "maneuver", "es": "maneuvers", "ed": "maneuvered", "ing": "maneuvering"}[m.group(1)]),
    (r"(?<![a-z])fulfil(s|ment)?(?![a-z])",
     lambda m: {None: "fulfill", "s": "fulfills", "ment": "fulfillment"}[m.group(1)]),
    (r"(?<![a-z])ageing", "aging"), (r"sizeable", "sizable"), (r"moveable", "movable"),
    (r"useable", "usable"), (r"focuss(ed|ing)", r"focus\1"), (r"(?<![a-z])learnt(?![a-z])", "learned"),
    (r"(?<![a-z])jewellery", "jewelry"),
    (r"(organ|recogn|real|normal|initial|final|optim|minim|maxim|priorit|synchron|serial|custom"
     r"|summar|emphas|categor|visual|util|stabil|random|penal|apolog|author|critic|memor|special"
     r"|standard|character|general|material|neutral|symbol|sanit|capital|local|central|harmon"
     r"|rational|equal|token|quant|parameter|parametr|discret|ideal|energ|digit|vector|linear"
     r"|personal|legal|modern|raster|polygon|tessell|triangul|regular|privat|dramat|familiar"
     r"|theor|fantas|scrutin|vapor|pressur|magnet|immun|steril|glob|atom|margin|compartmental"
     r"|container|item|motor|color|anonym|minimal)"
     r"is(e|es|ed|ing|er|ers|ation|ations|able|ability)(?![a-z])", r"\1iz\2"),
    (r"(anal|paral|catal)ys(e|ed|ing|er|ers)(?![a-z])", r"\1yz\2"),
]
RULES = [(re.compile(p), (lambda t: (lambda m: m.expand(t)))(r) if isinstance(r, str) else r)
         for p, r in _RULES]
# Words the rules would touch that are correct US English.
US_WORDS = {"analyses", "cancellation", "cancellations", "emphasis", "realism",
            "specialist", "generalist", "capitalist", "totalled"}
# Quick per-line prefilter: a line without any of these stems is skipped.
STEMS = re.compile(
    r"(?i)our|centr|metre|litre|theatre|fibre|calibre|sabre|spectre|sombre|grey|judgement|artefact"
    r"|catalogu|analogue|licence|defence|offence|ll(?:ed|ing|er)|maths|kerb|storey|programme|whilst"
    r"|amongst|acknowledgement|anticlockwise|manoeuvr|fulfil|ageing|eable|focuss|learnt|jewellery"
    r"|is(?:e|ed|es|ing|er|ation|able|ability)\b|ys(?:e|ed|ing|er)\b")

_cache: dict[str, str] = {}


def us_spelling(word: str) -> str:
    """US form of one alphabetic word, keeping its case; the word itself if fine."""
    if word in _cache:
        return _cache[word]
    low = word.lower()
    new = low if low in US_WORDS else low
    if low not in US_WORDS:
        for pattern, repl in RULES:
            new = pattern.sub(repl, new)
    if new == low:
        result = word
    elif word.isupper():
        result = new.upper()
    elif word[:1].isupper():
        result = new[:1].upper() + new[1:]
    else:
        result = new
    _cache[word] = result
    return result


TOKEN = re.compile(r"[A-Za-z0-9_]+")
# Kept as written: URLs, paths, file names, environment variables, flags.
PROTECTED = re.compile(
    r"https?://\S+|www\.\S+|[\w.\-]*/[\w./\-*]*|[\w\-]+\.(?:md|inc|cpp|h|c|py|json|toml|txt|png"
    r"|wav|oga|photon|lights|ptil|blend|patch|sh|exe|mdc|html)\b|\$?[A-Z0-9]+_[A-Z0-9_]+"
    r"|-{0,2}[a-z]+(?:-[a-z0-9]+)+=\S*")


def prose_words(text: str):
    """(offset, word, suggestion) for British words in a prose fragment."""
    spans = []
    for m in PROTECTED.finditer(text):
        if re.fullmatch(r"[A-Za-z]+(?:/[A-Za-z]+)+", m.group(0)):
            continue  # word/word is prose
        spans.append((m.start(), m.end()))
    for m in TOKEN.finditer(text):
        tok = m.group(0)
        if "_" in tok or any(c.isdigit() for c in tok) or re.search(r"[a-z][A-Z]", tok):
            continue
        if any(a <= m.start() < b for a, b in spans):
            continue
        fixed = us_spelling(tok)
        if fixed != tok:
            yield m.start(), tok, fixed


def markdown_fragments(lines: list[str]):
    """(line number, prose fragment) outside fences, code spans and link targets."""
    fence = False
    for n, line in enumerate(lines, 1):
        if re.match(r"^\s*(```|~~~)", line):
            fence = not fence
            continue
        if fence or not STEMS.search(line):
            continue
        line = re.sub(r"`[^`]*`", " ", line)
        line = re.sub(r"\]\([^)]*\)", "] ", line)
        yield n, line


def code_fragments(text: str, hash_comments: bool, strings_only: bool = False):
    """(line number, fragment) for comments and string literals of a code file."""
    i, n, line = 0, len(text), 1
    out = []
    while i < n:
        c = text[i]
        if c == "\n":
            line += 1
            i += 1
            continue
        end = None
        if not strings_only and not hash_comments and text.startswith("//", i):
            end = text.find("\n", i)
        elif not strings_only and hash_comments and c == "#":
            end = text.find("\n", i)
        elif not strings_only and not hash_comments and text.startswith("/*", i):
            end = text.find("*/", i + 2)
            end = n if end < 0 else end + 2
        elif hash_comments and (text.startswith('"""', i) or text.startswith("'''", i)):
            end = text.find(text[i:i + 3], i + 3)
            end = n if end < 0 else end + 3
        elif c in "\"'":
            if c == "'" and not hash_comments and not strings_only and i and text[i - 1].isalnum():
                i += 1  # C++ digit separator
                continue
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            if c == "'" and not hash_comments and not strings_only and j - i > 4:
                i += 1  # an apostrophe, not a character literal
                continue
            end = min(j + 1, n)
        if end is None:
            i += 1
            continue
        if end < 0:
            end = n
        chunk = text[i:end]
        for k, part in enumerate(chunk.split("\n")):
            out.append((line + k, part))
        line += chunk.count("\n")
        i = end
    return out


def load_allow() -> tuple[set[str], list[tuple[str, str]], set[str]]:
    """Allowlist: whole files, (file, line substring) pairs, and single words."""
    files, lines, words = set(), [], set()
    for raw in ALLOW_FILE.read_text(encoding="utf-8").splitlines():
        raw = raw.strip()
        if not raw or raw.startswith("#"):
            continue
        if raw.startswith("word:"):
            words.add(raw[5:].strip())
        elif " :: " in raw:
            path, _, sub = raw.partition(" :: ")
            lines.append((path.strip(), sub))
        else:
            files.add(raw)
    return files, lines, words


def check_text(path: str, text: str, allow=None) -> list[str]:
    """Findings for one file: 'path:line: word -> suggestion'."""
    files, allow_lines, allow_words = allow or (set(), [], set())
    if path in files:
        return []
    lines = text.split("\n")
    if path.endswith(".patch"):
        added = "\n".join(l[1:] if l.startswith("+") and not l.startswith("+++") else "" for l in lines)
        frags = code_fragments(added, hash_comments=False)
    elif path.endswith(PROSE_EXT):
        frags = list(markdown_fragments(lines))
    elif path.endswith(C_EXT):
        frags = code_fragments(text, hash_comments=False) if STEMS.search(text) else []
    elif path.endswith(HASH_EXT) or path.endswith("CMakeLists.txt"):
        frags = code_fragments(text, hash_comments=True) if STEMS.search(text) else []
    elif path.endswith(JSON_EXT):
        frags = code_fragments(text, hash_comments=False, strings_only=True) if STEMS.search(text) else []
    else:
        return []
    found = []
    for n, frag in frags:
        if not STEMS.search(frag):
            continue
        full = lines[n - 1] if 0 < n <= len(lines) else frag
        if any(p == path and sub in full for p, sub in allow_lines):
            continue
        for _, word, fixed in prose_words(frag):
            if word not in allow_words:
                found.append(f"{path}:{n}: {word} -> {fixed}")
    return found


def tracked_files() -> list[str]:
    out = subprocess.run(["git", "-C", str(ROOT), "ls-files", "-z"], check=True,
                         capture_output=True).stdout.decode()
    return [f for f in out.split("\0") if f]


def check_repository() -> list[str]:
    allow = load_allow()
    findings = []
    for rel in tracked_files():
        if rel.startswith(SKIP_PREFIXES) or Path(rel).name in SKIP_NAMES:
            continue
        path = ROOT / rel
        if not path.is_file() or path.stat().st_size > 3_000_000:
            continue
        try:
            text = path.read_text(encoding="utf-8")
        except (UnicodeDecodeError, OSError):
            continue
        findings += check_text(rel, text, allow)
    return findings


def main() -> int:
    findings = check_repository()
    for f in findings:
        print(f"British spelling: {f}", file=sys.stderr)
    if findings:
        print(f"{len(findings)} British spellings; the project uses US English "
              f"(exceptions: {ALLOW_FILE.relative_to(ROOT)})", file=sys.stderr)
        return 1
    print("OK: US spelling in all tracked text.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
