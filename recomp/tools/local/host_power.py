"""D23AQ: hold the desktop's power-saver profile while the game runs (Linux).

Some laptops on a USB-C supply brake the whole processor to 400 MHz for a
moment when the processor and the graphics chip peak together, and the game
drops to half speed for a second (note 703). The power-saver profile keeps the
peaks down; the game needs well under half of such a processor.

The choice belongs to the computer, not to a player's profile: it is kept in
host-power.json beside the settings file (local, not tracked). Off by default.
"""
import json
import os
from pathlib import Path
import shutil
import subprocess

import held_files

FILE = 'host-power.json'
TOOL = 'powerprofilesctl'


def path_for(settings_file):
    return Path(settings_file).resolve().parent / FILE


def load(settings_file):
    try:
        return json.loads(path_for(settings_file).read_text()).get('power_saver') is True
    except (OSError, ValueError, AttributeError):
        return False


def save(settings_file, on):
    path = path_for(settings_file)
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + '.tmp')
    held_files.write(temporary, json.dumps({'power_saver': bool(on)}) + '\n')
    held_files.replace(temporary, path)


def command(pid):
    """The hold ends with process `pid` (this launcher), however it ends."""
    return [TOOL, 'launch', '--profile', 'power-saver', '--reason', 'Time to Kill is running',
            '--appid', 'time-to-kill', 'tail', f'--pid={pid}', '-f', '/dev/null']


def hold(settings_file):
    """Start the hold if this computer asks for it; None when it does not or cannot."""
    if not load(settings_file):
        return None
    if not shutil.which(TOOL) or not shutil.which('tail'):
        print('power saver: this computer has no powerprofilesctl; playing without it', flush=True)
        return None
    try:
        held = subprocess.Popen(command(os.getpid()), stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                                stderr=subprocess.DEVNULL, start_new_session=True)
    except OSError as error:
        print(f'power saver: could not start ({error}); playing without it', flush=True)
        return None
    print('power saver: held while the game runs (--power-saver off to stop)', flush=True)
    return held


def release(held):
    """End the hold now. The profile returns to what it was."""
    if held is None or held.poll() is not None:
        return
    import signal
    try:
        os.killpg(held.pid, signal.SIGTERM)
        held.wait(5)
    except (OSError, subprocess.TimeoutExpired):
        pass   # it still ends with this launcher
