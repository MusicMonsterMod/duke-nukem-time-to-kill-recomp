#!/usr/bin/env python3
"""D24V: the small signed file that tells players of a newer version.

    update_file.py new-key FILE            make a signing key (kept secret), print its public half
    update_file.py public FILE             print the public half again
    update_file.py make --page URL --key FILE [--key FILE2] [--out FILE] [--date YYYY-MM-DD]
                        [--download KIND FILE URL RELEASE]...
    update_file.py check FILE --public HEX  is it whole and signed by this key?

`make` takes the version from recomp/VERSION and what is new from
src/ttk/update_news.h, the lines WHAT'S NEW shows in the game, so they are
written once. Upload the file last, when the downloads it speaks of are there:
from then on players are told. To take a version back, upload the file of the
one before again.

--download adds what UPDATE can install by itself (step 2): KIND is appimage, tar
or windows, FILE the finished download, URL where players will find it and
RELEASE the folder pack_release.py made it from. Its size and SHA-256 go into the
file, so upload exactly this file. Without --download UPDATE opens the page.

The secret key never belongs in this repository, a release or a cloud folder.
Two keys: the second waits on a stick in a drawer. The game believes either, so
losing one does not end the updates. OpenSSL 3 does the signing.
"""
import argparse
import datetime
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

RECOMP = Path(__file__).resolve().parents[2]
HEAD = 'DNTTK-UPDATE 1'
LIMIT, NEWS, LETTERS = 16384, 8, 56          # update_rules.h
VERSION = re.compile(r'(0|[1-9]\d{0,5})\.(0|[1-9]\d{0,5})\.(0|[1-9]\d{0,5})(-(alpha|beta)\.(0|[1-9]\d{0,5}))?')
PAGE = re.compile(r'https://[a-z0-9][A-Za-z0-9._~/:?#=&%+-]{3,191}')
DER = bytes.fromhex('302a300506032b6570032100')   # an Ed25519 public key's fixed head


class Wrong(Exception):
    pass


def openssl(*words, data=None):
    try:
        r = subprocess.run(['openssl', *map(str, words)], input=data, capture_output=True)
    except FileNotFoundError:
        raise Wrong('openssl is not installed') from None
    if r.returncode:
        raise Wrong('openssl: ' + (r.stderr or r.stdout).decode(errors='replace').strip().split('\n')[0])
    return r.stdout


def outside(path):
    path = Path(path).expanduser().resolve()
    if path.is_relative_to(RECOMP.parent):
        raise Wrong('keep the secret key outside this folder: it must never be committed')
    return path


def public(key):
    der = openssl('pkey', '-in', outside(key), '-pubout', '-outform', 'DER')
    if len(der) != 44 or not der.startswith(DER):
        raise Wrong(f'{Path(key).name} is not an Ed25519 key')
    return der[-32:].hex()


def new_key(path):
    path = outside(path)
    if path.exists():
        raise Wrong(f'{path.name} is there already; a key is never written over')
    pem = openssl('genpkey', '-algorithm', 'ed25519')
    path.touch(mode=0o600, exist_ok=False)
    path.write_bytes(pem)
    return public(path)


def news(header=None):
    text = (header or RECOMP / 'src/ttk/update_news.h').read_text()
    version = re.search(r'news_version="([^"]*)"', text).group(1)
    return version, re.findall(r'^ {4}"((?:[^"\\]|\\.)*)",?$', text, re.M)


KINDS = ('appimage', 'tar', 'windows')


def download(kind, path, url, release, test=False):
    """The line for one download."""
    path, app = Path(path), Path(release) / 'app'
    version = (app / 'VERSION').read_text().strip()
    good = PAGE.fullmatch(url) or (test and url.startswith('http://127.0.0.1:') and PAGE.fullmatch('https' + url[4:]))
    if kind not in KINDS or not good:
        raise Wrong(f'the download: one of {", ".join(KINDS)} and a plain https address')
    if version not in path.name and not test:
        raise Wrong(f'{path.name} is not of {version}, the release folder is')
    size = path.stat().st_size
    unpacked = sum(f.stat().st_size for f in Path(release).rglob('*') if f.is_file() and not f.is_symlink())
    if not 0 < size <= 1 << 30 or not 0 < unpacked <= 1 << 30:
        raise Wrong('the download: at most 1 GiB')
    code = json.loads((app / 'parts.json').read_text())['code'] + '-' + (app / 'game-code-key').read_text().strip()   # setup_engine.wanted_parts
    with path.open('rb') as f:
        digest = hashlib.file_digest(f, 'sha256').hexdigest()
    return f'file {kind} {size} {unpacked} {digest} {code} {url}'


def body(version, date, page, lines, downloads=()):
    if not VERSION.fullmatch(version):
        raise Wrong(f'the version {version!r}: N.N.N, N.N.N-alpha.N or N.N.N-beta.N')
    if not PAGE.fullmatch(page):
        raise Wrong('the page: a plain https address')
    datetime.date.fromisoformat(date)
    if not 1 <= len(lines) <= NEWS or any(not 1 <= len(s) <= LETTERS or not s.isascii() or not s.isprintable() for s in lines):
        raise Wrong(f'what is new: 1 to {NEWS} lines of at most {LETTERS} plain letters')
    return '\n'.join([HEAD, f'version {version}', f'date {date}', f'page {page}', *(f'new {s}' for s in lines), *downloads]).encode() + b'\n'


def sign(data, keys):
    out = data
    for key in keys:
        with tempfile.NamedTemporaryFile() as f:      # openssl signs a file whole, not a pipe
            f.write(data)
            f.flush()
            out += b'signature ' + openssl('pkeyutl', '-sign', '-rawin', '-inkey', outside(key), '-in', f.name).hex().encode() + b'\n'
    return out


def check(data, public_key):
    """The version of a good file; Wrong otherwise."""
    mark = data.find(b'\nsignature ')
    if len(data) > LIMIT or not data.startswith(HEAD.encode() + b'\n') or mark < 0:
        raise Wrong('not a signed update file')
    signed = data[:mark + 1]
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        (d / 'key').write_bytes(DER + bytes.fromhex(public_key))
        (d / 'data').write_bytes(signed)
        for line in data[mark + 1:].decode('ascii').splitlines():
            (d / 'sig').write_bytes(bytes.fromhex(line.removeprefix('signature ')))
            try:
                openssl('pkeyutl', '-verify', '-rawin', '-pubin', '-keyform', 'DER', '-inkey', d / 'key', '-in', d / 'data', '-sigfile', d / 'sig')
            except Wrong:
                continue
            return re.search(rb'^version (.*)$', signed, re.M).group(1).decode()
    raise Wrong('no signature of this key')


def main(words=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest='command', required=True)
    for name in ('new-key', 'public'):
        sub.add_parser(name).add_argument('file', type=Path)
    m = sub.add_parser('make')
    m.add_argument('--page', required=True, help='where UPDATE leads: the page with the downloads')
    m.add_argument('--key', required=True, action='append', type=Path)
    m.add_argument('--download', nargs=4, action='append', default=[], metavar=('KIND', 'FILE', 'URL', 'RELEASE'))
    m.add_argument('--out', type=Path, default=Path('update.txt'))
    m.add_argument('--date', default=datetime.date.today().isoformat())
    c = sub.add_parser('check')
    c.add_argument('file', type=Path)
    c.add_argument('--public', required=True)
    a = p.parse_args(words)
    try:
        if a.command == 'new-key':
            print(new_key(a.file))
        elif a.command == 'public':
            print(public(a.file))
        elif a.command == 'check':
            print(f'good: {check(a.file.read_bytes(), a.public)}')
        else:
            version = (RECOMP / 'VERSION').read_text().strip()
            told, lines = news()
            if told != version:
                raise Wrong(f'src/ttk/update_news.h still speaks of {told}; this is {version}')
            for *_, release in a.download:
                if (packed := (Path(release) / 'app/VERSION').read_text().strip()) != version:
                    raise Wrong(f'{release} is version {packed}; this is {version}')
            data = sign(body(version, a.date, a.page, lines, [download(*d) for d in a.download]), a.key)
            for key in a.key:
                check(data, public(key))
            a.out.write_bytes(data)
            print(f'{a.out}: {version}, {len(data)} bytes, signed with {len(a.key)} key{"s" if len(a.key) > 1 else ""}')
    except (Wrong, ValueError) as e:
        print(f'FAILED  {e}', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
