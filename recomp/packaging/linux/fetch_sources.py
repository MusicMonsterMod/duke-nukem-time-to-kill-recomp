#!/usr/bin/env python3
"""D24L: the exact source packages of the packed GNU programs, from Launchpad.

    python3 recomp/packaging/linux/fetch_sources.py --release FOLDER --output FOLDER

Reads app/toolchain/licenses/SOURCES.txt of a release folder, downloads each
package's .dsc and the files it names, and checks every one against the
SHA-256 in the .dsc. Proves that the source the downloads point to is there;
the folder can also be kept, or attached to a release beside the downloads.
The compiler comes from the Ubuntu toolchain team's archive, the rest from
Ubuntu. Linux is left out unless --all is given: only its C headers are packed,
and those are their own source.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import urllib.parse
import urllib.request

API = 'https://api.launchpad.net/1.0/'
ARCHIVES = ('ubuntu/+archive/primary', '~ubuntu-toolchain-r/+archive/ubuntu/test')
HEADERS_ONLY = {'linux'}


def get(url):
    with urllib.request.urlopen(url, timeout=60) as r:
        return r.read()


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument('--release', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--all', action='store_true')
    p.add_argument('--list', action='store_true', help='only ask whether the packages are there')
    a = p.parse_args()
    a.output.mkdir(parents=True, exist_ok=True)
    text = (a.release / 'app/toolchain/licenses/SOURCES.txt').read_text()
    packages = re.findall(r'^([a-z0-9][a-z0-9.+-]*) (\S*\d\S*)$', text, re.M)
    if not packages:
        raise SystemExit('SOURCES.txt names no packages')
    total = 0
    for name, version in packages:
        if name in HEADERS_ONLY and not a.all:
            continue
        query = {'ws.op': 'getPublishedSources', 'source_name': name, 'version': version, 'exact_match': 'true'}
        archive = ARCHIVES['~ppa' in version]
        entries = json.loads(get(f'{API}{archive}?{urllib.parse.urlencode(query)}'))['entries']
        if not entries:
            raise SystemExit(f'{name} {version} is not on Launchpad')
        urls = json.loads(get(entries[0]['self_link'] + '?ws.op=sourceFileUrls'))
        dsc = next(u for u in urls if u.endswith('.dsc'))
        description = get(dsc).decode()
        block = re.search(r'^Checksums-Sha256:\n((?: .*\n)+)', description, re.M).group(1)
        wanted = {f: (digest, int(size)) for digest, size, f in (line.split() for line in block.splitlines())}
        size = sum(s for _, s in wanted.values())
        total += size
        print(f'{name} {version}: {len(wanted)} files, {size / 1e6:.1f} MB', flush=True)
        if a.list:
            continue
        (a.output / urllib.parse.unquote(dsc.rsplit('/', 1)[1])).write_text(description)
        for url in urls:
            file = urllib.parse.unquote(url.rsplit('/', 1)[1])
            if file in wanted:
                data = get(url)
                if hashlib.sha256(data).hexdigest() != wanted[file][0]:
                    raise SystemExit(f'{file} is not the file its description names')
                (a.output / file).write_bytes(data)
        missing = [f for f in wanted if not (a.output / f).is_file()]
        if missing:
            raise SystemExit(f'{name}: not found: {", ".join(missing)}')
    print(f'{total / 1e6:.1f} MB in all')


if __name__ == '__main__':
    main()
