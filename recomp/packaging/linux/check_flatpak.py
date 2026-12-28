#!/usr/bin/env python3
"""D24L: a Flatpak bundle on a small desktop, as a player has it. make_downloads.py
runs this in the container of test-systems/desktop.Containerfile; it changes the
system it runs in, so it refuses to run anywhere else.

    check_flatpak.py BUNDLE --disc FOLDER [--update BUNDLE]

The disc goes through the real xdg-desktop-portal; only the dialog itself is
played by this script. Checks what the sandbox can see, the icon and the name,
a chosen .cue, folder and file, the first start (setup, compiler and linker of
the package, play, save), the second start, and an update that only links.
The one difference to a player's start: the test needs the game's debug port,
so the starts have --share=network.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
import threading
import time

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parents[1] / 'tools/release'), str(HERE.parents[1] / 'tools/local')]
APP_ID = 'io.github.musicmonstermod.DukeTTKRecomp'
NAME = 'Duke Nukem: Time to Kill - Recompiled'
HOME = Path('/home') / 'player'
DATA = HOME / f'.var/app/{APP_ID}/data'
LOG = DATA / 'duke-ttk-recomp/logs/setup.log'
ANSWER, ASKED = Path('/tmp/answer'), Path('/tmp/asked')
PORTAL = 'org.freedesktop.impl.portal.desktop.ttktest'
CHOSEN = 'answer: '


def dialog():
    """The file dialog of this desktop: answers what the file /tmp/answer says."""
    import dbus
    import dbus.mainloop.glib
    import dbus.service
    from gi.repository import GLib
    dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)

    class Chooser(dbus.service.Object):
        @dbus.service.method('org.freedesktop.impl.portal.FileChooser', in_signature='osssa{sv}', out_signature='ua{sv}')
        def OpenFile(self, handle, app, parent, title, options):
            ASKED.write_text(f'{app} {"folder" if options.get("directory") else "file"}')
            uri = 'file://' + ANSWER.read_text().replace(' ', '%20')
            return dbus.UInt32(0), {'uris': dbus.Array([uri], signature='s'), 'writable': dbus.Boolean(False)}
    bus = dbus.SessionBus()
    name = dbus.service.BusName(PORTAL, bus)
    chooser = Chooser(bus, '/org/freedesktop/portal/desktop')
    GLib.MainLoop().run()
    return name, chooser


def out(*command, check=True):
    done = subprocess.run([str(c) for c in command], capture_output=True, text=True)
    if check and done.returncode:
        raise SystemExit(f'FAILED: {" ".join(map(str, command))}\n{done.stdout}{done.stderr}')
    return done.stdout + done.stderr


def inside(script):
    """A shell in the app's sandbox, with exactly the permissions the package has."""
    return out('flatpak', 'run', '--user', '--command=sh', APP_ID, '-c', script, check=False)


def need(good, text, seen=''):
    print(('PASS' if good else 'FAIL') + f' | {text}' + (f' | {seen}' if seen else ''), flush=True)
    need.failed += not good


need.failed = 0


def wait(what, test, limit=120):
    end = time.monotonic() + limit
    while time.monotonic() < end:
        got = test()
        if got:
            return got
        time.sleep(0.3)
    raise SystemExit(f'FAILED: no {what} after {limit} s\n' + (LOG.read_text(errors='replace')[-2500:] if LOG.is_file() else ''))


def new_text(at):
    return LOG.read_text(errors='replace')[at:] if LOG.is_file() else ''


def window():
    return [w for w in out('xdotool', 'search', '--onlyvisible', '--name', 'Duke Nukem', check=False).split() if w.isdigit()]


def press(*keys):
    win = wait('window', window)[0]
    out('xdotool', 'windowfocus', '--sync', win, check=False)
    time.sleep(1)
    for key in keys:
        out('xdotool', 'key', key)
        time.sleep(0.4)


def choose(path, folder=False):
    ANSWER.write_text(str(path))
    ASKED.unlink(missing_ok=True)
    press(*(['Right'] if folder else []), 'Return')
    wait('file dialog', ASKED.is_file, 30)
    return ASKED.read_text()


def start(*options, args=()):
    with open('/tmp/start.log', 'a') as log:
        return subprocess.Popen(['flatpak', 'run', '--user', *options, APP_ID, *args], stdin=subprocess.DEVNULL, stdout=log, stderr=log)


def identity(which):
    """What the desktop knows about the window: enough to find the icon and the name."""
    for win in window():
        text = out('xprop', '-len', 20_000_000, '-id', win, 'WM_CLASS', '_NET_WM_NAME', '_NET_WM_ICON', check=False)
        need(APP_ID in text.split('\n')[0], f'{which}: the window belongs to the desktop entry', text.split('\n')[0])
        need(NAME in text, f'{which}: the window has the name')
        need(bool(re.search(r'_NET_WM_ICON\S* =\s*Icon \(', text)), f'{which}: the window has its icon', text.split('_NET_WM_ICON')[-1][:60].strip())
        return
    need(False, f'{which}: a window')


def sandbox():
    shown = out('flatpak', 'info', '--user', '--show-permissions', APP_ID)
    context = shown.split('[Session')[0].split('[Environment')[0]
    need('network' not in context and 'filesystems' not in context, 'permissions: no network, no files', ' '.join(context.split()))
    lines = inside('tail -n +3 /proc/net/dev | cut -d: -f1 | tr -d " "').split()
    need(lines == ['lo'], 'no network inside', ' '.join(lines))
    seen = inside(f'find {HOME} /home /run/host /mnt /media -name "private*" 2>/dev/null; ls -A {HOME}; cat {HOME}/private.txt')
    need('secret' not in seen and 'private.txt\n' not in seen.replace('private.txt: ', ''), 'the rest of the home folder is not visible',
         ' '.join(seen.split())[:120])
    seen = inside('command -v gcc cc ld as clang python3; true').split()
    need(all('python' in s for s in seen), 'no compiler in the runtime', ' '.join(seen))
    exports = Path(os.environ['XDG_DATA_HOME']) / 'flatpak/exports/share'
    entry = exports / f'applications/{APP_ID}.desktop'
    text = entry.read_text() if entry.is_file() else ''
    need(f'Name={NAME}\n' in text and f'Icon={APP_ID}\n' in text and f'StartupWMClass={APP_ID}\n' in text, 'menu entry with name and icon')
    icons = sorted(int(p.parts[-3].split('x')[0]) for p in exports.glob(f'icons/hicolor/*/apps/{APP_ID}.png'))
    need({48, 64, 128, 256} <= set(icons), 'icons for the menu', ' '.join(map(str, icons)))


def picker(discs):
    """The page without a disc: a .cue is explained, a folder with .cue and .bin is accepted."""
    cue, image = next(discs.glob('*.cue')), next(discs.glob('*.bin'))
    p = start()
    try:
        wait('question for the disc', lambda: 'page: Where is your disc?' in new_text(0))
        identity('setup')
        asked = choose(cue)
        need(asked == f'{APP_ID} file', 'CHOOSE FILE opens the file dialog', asked)
        text = wait('answer', lambda: 'only describes' in new_text(0) and new_text(0))
        need('or its folder' in text, 'a chosen .cue gets an explanation')
        at = len(text)
        time.sleep(1)
        asked = choose(discs, folder=True)
        need(asked == f'{APP_ID} folder', 'CHOOSE FOLDER opens the folder dialog', asked)
        text = wait('valid disc', lambda: 'disc: valid' in new_text(at) and new_text(at), 90)
        found = re.search(r'disc: valid.*', text)[0]
        need('/doc/' in found, 'a chosen folder is accepted, through the portal', found[:140])
    finally:
        out('flatpak', 'kill', APP_ID, check=False)
        p.wait(20)
    out('rm', '-rf', DATA)
    return image


def play(image, update, port, threads):
    import first_start as fs

    class Start(fs.Start):
        def __init__(self, a, data, number):
            self.port, self.input, self.number, self.name = port, data / 'input', number, None
            data.mkdir(parents=True, exist_ok=True)
            self.input.write_text('')
            limit = ['taskset', '-c', f'0-{threads - 1}'] if threads else []
            with (data / f'start{number}.log').open('w') as log:
                self.p = subprocess.Popen([*limit, 'flatpak', 'run', '--user', '--share=network', '--env=SDL_AUDIODRIVER=dummy',
                                           '--env=DNTTK_TEST_UNCAPTURED=1', '--env=DNTTK_TEST_EDGES=1', f'--env=DNTTK_TEST_INPUT={self.input}', APP_ID,
                                           '--debug-port', str(port)], stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT)

        def wait_port(self, limit):
            if self.number == 1:
                wait('question for the disc', lambda: 'page: Where is your disc?' in new_text(0))
                choose(image)
            super().wait_port(limit)
            program = [os.readlink(f) for f in Path('/proc').glob('[0-9]*/exe') if os.access(f, os.R_OK) and 'Recompiled' in os.readlink(f)]
            need(any(p.startswith(str(DATA)) for p in program), f'start {self.number}: the program runs from the data folder',
                 ' '.join(p.replace(str(DATA), 'DATA') for p in program))
            identity(f'start {self.number}')

        def kill(self):
            if self.p.poll() is None:
                out('flatpak', 'kill', APP_ID, check=False)
                self.p.wait(30)

    fs.Start = Start
    a = argparse.Namespace(port=port, limit=1500, patience=600, threads=threads)
    try:
        fs.run(a, DATA)
        text = new_text(0)
        need(all(f'setup: {s} ' in text for s in ('compile', 'link')), 'compiled and linked in the sandbox',
             '; '.join(re.findall(r'setup: ((?:compile|link|packs) [\d.]+ s)', text)))
        if not update:
            return
        at = len(text)
        out('flatpak', 'install', '--user', '--noninteractive', '--no-deps', '-y', update)
        game = Start(a, DATA, 3)
        try:
            game.wait_port(600)
            did = re.findall(r'setup: (\w+ [\d.]+ s)', new_text(at))
            need([d.split()[0] for d in did if d.split()[0] in ('compile', 'link')] == ['link'], 'an update with the same game code only links', '; '.join(did))
            game.boot(600)
            need(game.in_play(), 'the updated program plays')
            game.leave()
        finally:
            game.kill()
        need(any((DATA / 'duke-ttk-recomp/saves').glob('*/*slot*')), 'the save is still there')
    except (fs.Failed, RuntimeError, OSError, ValueError) as e:
        need(False, 'play', str(e))
        for f in [LOG, *sorted(DATA.glob('start*.log'))]:
            print(f'--- {f.name}\n' + '\n'.join(f.read_text(errors='replace').splitlines()[-12:]))


def main():
    if sys.argv[1:] == ['dialog']:
        return dialog()
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('bundle', type=Path)
    p.add_argument('--disc', type=Path, required=True, help='a folder with .cue and .bin')
    p.add_argument('--update', type=Path, help='a bundle with another program and the same game code')
    p.add_argument('--port', type=int, default=9870)
    p.add_argument('--threads', type=int, default=0)
    p.add_argument('--quick', action='store_true', help='only the sandbox and the dialogs')
    a = p.parse_args()
    if not Path('/run/.containerenv').is_file():
        p.error('only for the test container: it changes the system it runs in')
    if 'DBUS_SESSION_BUS_ADDRESS' not in os.environ:
        run = Path(f'/run/user/{os.getuid()}')      # as every desktop has it; the portal's files are below it
        run.mkdir(mode=0o700, parents=True)
        portals = Path('/usr/share/xdg-desktop-portal')
        (portals / 'portals').mkdir(parents=True, exist_ok=True)
        (portals / 'portals/ttktest.portal').write_text(f'[portal]\nDBusName={PORTAL}\nInterfaces=org.freedesktop.impl.portal.FileChooser\nUseIn=ttktest\n')
        (portals / 'ttktest-portals.conf').write_text('[preferred]\ndefault=ttktest\n')
        Path('/usr/share/dbus-1/services').mkdir(parents=True, exist_ok=True)
        Path(f'/usr/share/dbus-1/services/{PORTAL}.service').write_text(
            f'[D-BUS Service]\nName={PORTAL}\nExec=/usr/bin/python3 -B {Path(__file__).resolve()} dialog\n')
        HOME.mkdir(exist_ok=True)
        (HOME / 'private.txt').write_text('secret\n')
        env = {**os.environ, 'HOME': str(HOME), 'XDG_RUNTIME_DIR': str(run), 'XDG_DATA_HOME': str(HOME / '.local/share'),
               'XDG_CURRENT_DESKTOP': 'ttktest', 'DISPLAY': ':7'}
        screen = subprocess.Popen(['Xvfb', ':7', '-screen', '0', '1280x800x24', '-nolisten', 'tcp'], stderr=subprocess.DEVNULL)
        try:
            time.sleep(2)
            return subprocess.run(['dbus-run-session', '--', sys.executable, '-B', *sys.argv], env=env).returncode
        finally:
            screen.terminate()
    manager = subprocess.Popen(['openbox'], stderr=subprocess.DEVNULL)
    try:
        out('dbus-update-activation-environment', '--all')
        out('flatpak', 'install', '--user', '--noninteractive', '--no-deps', '-y', a.bundle)
        print(out('flatpak', '--version').strip(), flush=True)
        sandbox()
        image = picker(a.disc)
        if not a.quick:
            play(image, a.update, a.port, a.threads)
    finally:
        out('flatpak', 'kill', APP_ID, check=False)
        manager.terminate()
    print(f'{need.failed} failed' if need.failed else 'PASSED')
    return 1 if need.failed else 0


if __name__ == '__main__':
    raise SystemExit(main())
