"""D24V: the update check without the game: the signed file, the tool that
makes it, and the fetch against servers on this computer. Nothing here leaves
127.0.0.1 and every key is thrown away."""
import hashlib
import http.server
import importlib.util
import os
from pathlib import Path
import re
import shutil
import ssl
import subprocess
import sys
import tempfile
import threading
import time
import unittest

ROOT = Path(__file__).resolve().parents[2]
TTK, MONO = ROOT / 'src/ttk', ROOT / 'third_party/monocypher'
spec = importlib.util.spec_from_file_location('update_file', ROOT / 'tools/release/update_file.py')
update_file = importlib.util.module_from_spec(spec)
spec.loader.exec_module(update_file)
PAGE = 'https://example.org/download'

# The three SDL calls of update_fetch.cpp, so that this needs no SDL3.
SHIM = '''#pragma once
#include <dlfcn.h>
typedef void SDL_SharedObject;
inline SDL_SharedObject* SDL_LoadObject(const char* n) {return dlopen(n,RTLD_NOW|RTLD_LOCAL);}
inline void* SDL_LoadFunction(SDL_SharedObject* o,const char* n) {return dlsym(o,n);}
'''

FILE = bytes(range(256)) * 12000

# In place of Windows' call for saving downloads (update_save.cpp).
SAVE = '''#include "update_save.h"
#include <cstdlib>
#include <fstream>
bool ttk::update::save_download(const std::filesystem::path& f,const std::string& address,std::string& why) {
    const std::string how=std::getenv("SAVE") ? std::getenv("SAVE") : "";
    std::ofstream(std::getenv("SAVED"),std::ios::app)<<f.filename().string()<<" "<<std::filesystem::file_size(f)<<" "<<address<<"\\n";
    if(how=="objects") {why="0x80004005";return false;}
    if(how=="takes it") std::filesystem::remove(f);
    if(how=="objects and takes it") {std::filesystem::remove(f);why="0x800c000e";return false;}
    if(how=="changes it") std::ofstream(f,std::ios::app)<<"x";
    return true;
}
'''


class Server(http.server.BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def file(self):
        data = FILE if self.path != '/file-bad' else FILE[:-1] + b'x'
        self.send_response(200)
        self.send_header('Content-Length', str(len(data)))
        self.end_headers()
        try:
            for i in range(0, len(data) // (2 if self.path == '/file-half' else 1), 65536):
                self.wfile.write(data[i:i + 65536])
                if self.path == '/file-slow':
                    time.sleep(0.1)
        except OSError:
            pass

    def do_GET(self):
        self.server.seen.append((self.path, dict(self.headers)))
        if self.path.startswith('/file'):
            return self.file()
        data = b'x' * {'/huge': 5_000_000, '/limit': 16384, '/over': 16385}.get(self.path, 100)
        if self.path == '/gone':
            return self.send_error(404)
        if self.path.startswith('/to?'):
            self.send_response(302)
            self.send_header('Location', self.path[4:])
            return self.end_headers()
        if self.path == '/hang':
            return time.sleep(6)
        self.send_response(200)
        if self.path != '/drip':        # over https an end without a length is a cut connection (curl 8.18)
            self.send_header('Content-Length', '500' if self.path == '/short' else str(len(data)))
        self.end_headers()
        try:
            if self.path == '/drip':
                for _ in range(60):
                    self.wfile.write(b'x')
                    self.wfile.flush()
                    time.sleep(0.1)
            else:
                self.wfile.write(data)
        except OSError:
            pass


def small_drives():
    """Ubuntu can allow the private room and still forbid to mount in it: only a mount tells."""
    if not shutil.which('unshare'):
        return False
    with tempfile.TemporaryDirectory() as d:
        return not subprocess.run(['unshare', '-rm', 'mount', '-t', 'tmpfs', '-o', 'size=1m', 'none', d], capture_output=True).returncode


@unittest.skipUnless(os.name == 'posix' and shutil.which('c++') and shutil.which('openssl'), 'needs c++ and openssl')
class UpdateCheck(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        d = cls.dir = Path(cls.temp.name)
        (d / 'save.cpp').write_text(SAVE)
        (d / 'psx_sdl.h').write_text(SHIM)
        for name in ('monocypher', 'monocypher-ed25519'):
            subprocess.run(['cc', '-O2', '-c', str(MONO / f'{name}.c'), '-o', str(d / f'{name}.o')], check=True)
        subprocess.run(['c++', '-std=c++17', '-Wall', '-Werror', '-fsanitize=address,undefined', '-I', str(TTK), '-I', str(MONO), str(ROOT / 'tests/local/update_rules_native.cpp'),
                        str(d / 'monocypher.o'), str(d / 'monocypher-ed25519.o'), '-o', str(d / 'rules')], check=True)
        subprocess.run(['c++', '-std=c++17', '-Wall', '-Werror', '-I', str(d), '-I', str(TTK), str(ROOT / 'tests/local/update_fetch_native.cpp'), str(TTK / 'update_fetch.cpp'),
                        '-ldl', '-pthread', '-o', str(d / 'fetch')], check=True)
        runtime = ROOT / 'psxrecomp/runtime'
        subprocess.run(['cc', '-O2', '-c', '-I', str(runtime / 'include'), str(runtime / 'src/psx_sha256.c'), '-o', str(d / 'sha.o')], check=True)
        subprocess.run(['c++', '-std=c++17', '-Wall', '-Werror', '-DTTK_UPDATE_TEST_ADDRESS="http://127.0.0.1:1/"', '-DTTK_UPDATE_TEST_KEY="x"', '-I', str(d), '-I', str(TTK),
                        '-I', str(runtime / 'include'), '-I', str(MONO), *map(str, (ROOT / 'tests/local/update_install_native.cpp', TTK / 'update_install.cpp', TTK / 'focus_handover.cpp', TTK / 'update_fetch.cpp', d / 'save.cpp',
                        d / 'sha.o', d / 'monocypher.o', d / 'monocypher-ed25519.o')), '-ldl', '-pthread', '-o', str(d / 'install')], check=True)
        cls.key, cls.other = d / 'key.pem', d / 'other.pem'
        cls.public = update_file.new_key(cls.key)
        update_file.new_key(cls.other)
        subprocess.run(['openssl', 'req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-days', '2', '-subj', '/CN=127.0.0.1', '-addext', 'subjectAltName=IP:127.0.0.1',
                        '-keyout', str(d / 'tls.key'), '-out', str(d / 'tls.crt')], check=True, capture_output=True)
        cls.servers = []
        for secure in (False, True):
            s = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Server)
            s.seen, s.daemon_threads = [], True
            s.handle_error = lambda *_: None
            if secure:
                c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
                c.load_cert_chain(d / 'tls.crt', d / 'tls.key')
                s.socket = c.wrap_socket(s.socket, server_side=True)
            threading.Thread(target=s.serve_forever, daemon=True).start()
            cls.servers.append(s)
        cls.http, cls.https = (f'{w}://127.0.0.1:{s.server_port}' for w, s in zip(('http', 'https'), cls.servers))

    @classmethod
    def tearDownClass(cls):
        for s in cls.servers:
            s.shutdown()
            s.server_close()
        cls.temp.cleanup()

    # ---- the file ----
    def verdict(self, data):
        f = self.dir / 'file'
        f.write_bytes(data)
        return subprocess.run([self.dir / 'rules', self.public, f], check=True, capture_output=True, text=True).stdout.strip()

    def signed(self, *keys, **change):
        v = dict(version='0.1.0-beta.2', date='2027-01-09', page=PAGE, lines=['ONE', 'TWO']) | change
        return update_file.sign(update_file.body(**v), keys or [self.key])

    def resigned(self, text):
        return update_file.sign(text, [self.key])

    def test_rules(self):
        self.assertIn('pass', subprocess.run([self.dir / 'rules'], check=True, capture_output=True, text=True).stdout)

    def test_a_good_file(self):
        good = f'good|0.1.0-beta.2|2027-01-09|{PAGE}|2'
        self.assertEqual(self.verdict(self.signed()), good)
        self.assertEqual(self.verdict(self.signed(self.other, self.key)), good, 'either key will do')
        later = update_file.body('0.1.0-beta.2', '2027-01-09', PAGE, ['ONE', 'TWO']) + b'file linux-x64 https://example.org/a 123 abc\n'
        self.assertEqual(self.verdict(self.resigned(later)), good, 'words of a later version are skipped')

    def test_bad_files(self):
        data = self.signed()
        self.assertTrue(self.verdict(self.signed(self.other)).startswith('the signature is not ours'))
        self.assertTrue(self.verdict(data[:data.index(b'signature')]).startswith('not signed'))
        self.assertTrue(self.verdict(data + b'x' * 20000).startswith('too big'))
        for at in range(16, data.index(b'signature'), 3):      # any changed letter
            if data[at] != 10:
                self.assertNotIn('good', self.verdict(data[:at] + bytes([data[at] ^ 1]) + data[at + 1:]))
        for n in range(0, len(data), 7):                        # cut anywhere
            self.assertNotIn('good', self.verdict(data[:n]))
        for junk in (b'', b'\n', b'<html>404</html>\n', b'\0' * 300, os.urandom(3000), data.replace(b'\n', b'\r\n'), data + b'more\n'):
            self.assertNotIn('good', self.verdict(junk))

    def test_signed_nonsense_is_still_refused(self):
        body = update_file.body('0.1.0-beta.2', '2027-01-09', PAGE, ['ONE'])
        for old, new in ((b'version 0.1.0-beta.2\n', b''), (b'0.1.0-beta.2', b'soon'), (b'https:', b'http:'), (b'https://example.org', b'file:///etc'),
                         (b'2027-01-09', b'tomorrow'), (b'new ONE', b'new ' + b'A' * 57), (b'new ONE\n', b'new A\n' * 9), (b'version', b'version 9.0.0\nversion')):
            self.assertTrue(self.verdict(self.resigned(body.replace(old, new))).startswith('not an update file'), new)

    # ---- the tool ----
    def test_the_tool_checks_what_it_signs(self):
        self.assertEqual(update_file.check(self.signed(), self.public), '0.1.0-beta.2')
        with self.assertRaises(update_file.Wrong):
            update_file.check(self.signed(self.other), self.public)
        for wrong in (dict(version='0.1'), dict(page='http://example.org/'), dict(lines=[]), dict(lines=['A' * 57]), dict(lines=['caf\u00e9'])):
            with self.assertRaises(update_file.Wrong):
                self.signed(**wrong)
        with self.assertRaises(update_file.Wrong):
            update_file.new_key(self.key)                       # never over an old one
        with self.assertRaises(update_file.Wrong):
            update_file.new_key(ROOT / 'secret.pem')            # never in the tree
        self.assertEqual(self.key.stat().st_mode & 0o77, 0)

    def test_the_command(self):
        out = self.dir / 'update.txt'
        tool = [sys.executable, '-B', ROOT / 'tools/release/update_file.py']
        subprocess.run([*tool, 'make', '--page', PAGE, '--key', self.key, '--key', self.other, '--out', out], check=True, capture_output=True)
        self.assertTrue(self.verdict(out.read_bytes()).startswith(f'good|{(ROOT / "VERSION").read_text().strip()}|'))
        self.assertEqual(subprocess.run([*tool, 'check', out, '--public', self.public], capture_output=True).returncode, 0)
        self.assertEqual(subprocess.run([*tool, 'check', out, '--public', '0' * 64], capture_output=True).returncode, 1)

    def test_the_news_belong_to_this_version(self):
        version, lines = update_file.news()
        self.assertEqual(version, (ROOT / 'VERSION').read_text().strip(), 'src/ttk/update_news.h: write what is new in this version')
        self.assertTrue(1 <= len(lines) <= update_file.NEWS)
        for line in lines:
            self.assertLessEqual(len(line), update_file.LETTERS)
            self.assertRegex(line, r'^[A-Z0-9 @_.,:\'"()&-]+$')

    def test_the_tree_holds_no_test_channel(self):
        text = (TTK / 'update_channel.h').read_text()
        address = re.search(r'channel_address="([^"]*)";', text).group(1)
        self.assertTrue(address == '' or address.startswith('https://'))
        for key in re.search(r'channel_keys\[2\]=\{"([^"]*)",\s*"([^"]*)"\}', text).groups():
            self.assertRegex(key, r'^([0-9a-f]{64})?$')

    # ---- the fetch ----
    def fetch(self, address, seconds=3, plain=True, authority='', stop=None, before=(), env=None):
        words = [*before, self.dir / 'fetch', address, seconds, int(plain), authority, *([stop] if stop else [])]
        r = subprocess.run([str(w) for w in words], check=True, capture_output=True, text=True, timeout=20, env=env)
        what, size, took, why = r.stdout.strip().split('|')
        return what, int(size), float(took)

    def test_fetch(self):
        self.assertEqual(self.fetch(self.http + '/')[:2], ('good', 100))
        self.assertEqual(self.fetch(self.http + '/limit')[:2], ('good', 16384))
        self.assertEqual(self.fetch(self.http + '/over')[:2], ('too big', 0))
        self.assertEqual(self.fetch(self.http + '/huge')[:2], ('too big', 0))
        self.assertEqual(self.fetch(self.http + '/gone')[:2], ('refused', 0))
        self.assertEqual(self.fetch(self.http + '/short')[:2], ('no answer', 0))
        self.assertEqual(self.fetch('http://127.0.0.1:1/')[:2], ('no answer', 0))
        self.assertEqual(self.fetch(self.http + '/', plain=False)[0], 'refused')

    def test_slow_answers_end(self):
        for path in ('/hang', '/drip'):
            what, size, took = self.fetch(self.http + path, seconds=2)
            self.assertEqual((what, size), ('no answer', 0))
            self.assertLess(took, 3)
        what, _, took = self.fetch(self.http + '/hang', seconds=10, stop=300)
        self.assertEqual(what, 'stopped')
        self.assertLess(took, 2, 'leaving the game does not wait for it')

    def test_https(self):
        self.assertEqual(self.fetch(self.https + '/', plain=False, authority=self.dir / 'tls.crt')[:2], ('good', 100))
        self.assertEqual(self.fetch(self.https + '/', plain=False)[:2], ('no answer', 0), 'an unknown certificate')
        self.assertEqual(self.fetch(f'{self.https}/to?{self.http}/', plain=False, authority=self.dir / 'tls.crt')[:2], ('no answer', 0), 'never down to http')
        self.assertEqual(self.fetch(f'{self.https}/to?{self.https}/', plain=False, authority=self.dir / 'tls.crt')[:2], ('good', 100))

    def test_no_network(self):
        room = ['unshare', '-rn']
        if not shutil.which('unshare') or subprocess.run([*room, 'true'], capture_output=True).returncode:
            self.skipTest('no private network room here')
        what, size, took = self.fetch('https://example.org/', plain=False, before=room)
        self.assertEqual((what, size), ('no answer', 0))
        self.assertLess(took, 4)

    def test_it_says_nothing_about_the_player(self):
        self.servers[0].seen.clear()
        self.fetch(self.http + '/')
        (path, headers), = self.servers[0].seen
        self.assertEqual(path, '/')
        self.assertEqual({k: v for k, v in headers.items() if k != 'Host'}, {'User-Agent': 'DNTTK', 'Accept': '*/*'})

    def install(self, path='/file', size=None, sha=None, cancel=None, limit='', kind='appimage', save=''):
        self.top = Path(tempfile.mkdtemp(dir=self.dir))
        self.file = self.top / 'place/.Duke.update'
        self.file.parent.mkdir()
        env = dict(os.environ, DNTTK_UPDATE_KIND=kind, DNTTK_UPDATE_FILE=str(self.file), DNTTK_UPDATE_PLACE=str(self.file.parent), SAVED=str(self.top / 'saved'), SAVE=save)
        command = [str(self.dir / 'install'), self.http + path, str(size or len(FILE)), str(len(FILE)), sha or hashlib.sha256(FILE).hexdigest(), *([str(cancel)] if cancel else [])]
        if limit:
            command = ['unshare', '-rm', 'sh', '-c', 'p="$1"; shift; mount -t tmpfs -o size="$0" none "$p" || exit 1; (sleep 0.5; cat /dev/zero > "$p/other" 2>&-) & "$@"; wait; ls -A "$p"', limit, str(self.file.parent), *command]
        return subprocess.run(command, env=env, capture_output=True, text=True, timeout=60).stdout.strip()

    def left(self):
        return sorted(f.name for f in self.file.parent.iterdir())

    def test_a_download_is_whole_or_not_there(self):
        self.assertEqual(self.install(), 'ready|')
        self.assertEqual(self.left(), ['.Duke.update', '.Duke.update.install'])
        self.assertEqual(self.file.read_bytes(), FILE)
        for path, more, words in (('/file-bad', {}, 'DAMAGED'), ('/file-half', {}, 'CONNECTION WAS LOST'), ('/gone', {}, 'NOT THERE'), ('/file', {'size': len(FILE) - 1}, 'DAMAGED'),
                                  ('/file', {'size': len(FILE) + 1}, 'DAMAGED'), ('/file', {'sha': '0' * 64}, 'DAMAGED')):
            with self.subTest(path=path, more=more):
                self.assertIn(words, self.install(path, **more))
                self.assertEqual(self.left(), [])
        self.assertEqual(self.install('/file-slow', cancel=400), 'canceled|')
        self.assertEqual(self.left(), [])
        self.assertEqual(self.install(kind='tar'), 'page only')

    def test_the_antivirus_program_has_its_say(self):
        self.assertEqual(self.install(), 'ready|')
        self.assertEqual((self.top / 'saved').read_text(), f'.Duke.update {len(FILE)} {self.http}/file\n')       # the whole, checked file under its own name
        self.install('/file-bad')
        self.assertFalse((self.top / 'saved').exists())         # a bad download never gets there
        for how in ('objects', 'takes it', 'objects and takes it', 'changes it'):
            with self.subTest(how=how):
                self.assertEqual(self.install(save=how), 'failed|WINDOWS OR YOUR ANTIVIRUS DID NOT ACCEPT THE FILE')
                self.assertEqual(self.left(), [])

    @unittest.skipUnless(small_drives(), 'no small drive can be made here')
    def test_a_full_drive(self):
        out = self.install(limit='20m')
        self.assertIn('NOT ENOUGH ROOM', out)
        self.assertNotIn('.Duke', out)
        out = self.install('/file-slow', limit='40m')       # room at first; another program fills it
        self.assertIn('IS THE DRIVE FULL', out)
        self.assertNotIn('.Duke', out)


if __name__ == '__main__':
    unittest.main()
