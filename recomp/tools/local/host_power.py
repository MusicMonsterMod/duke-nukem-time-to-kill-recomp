"""D23AQ, D24W6: POWER SAVER, the choice to hold the processor back while the game runs.

Some laptops on a USB-C supply brake the whole processor to 400 MHz for a
moment when the processor and the graphics chip peak together, and the game
drops to half speed for a second (note 703). A slower clock all the time keeps
the peaks down; the game needs well under half of such a processor.

The game itself asks the system (src/ttk/power_request.cpp), so that OPTIONS >
ADVANCED > POWER SAVER acts at once and nothing outlives it. Here is only the
memory of the choice. It belongs to the computer, not to a player's profile: it
is kept in host-power.json beside the settings file (local, not tracked). Off
by default.
"""
import json
from pathlib import Path

import held_files

FILE = 'host-power.json'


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
