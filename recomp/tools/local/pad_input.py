"""D19AG gamepad bindings, shared with native input (src/ttk/pad_bindings.def).

Pad tokens name a button by its position, as SDL reports it, so one map
plays the same on PlayStation, Xbox and Switch Pro pads (only the glyphs
differ). The wire codes are pc_input.cpp's: an SDL gamepad button + 1, the
triggers 16 / 17, 0 none.
"""
from pathlib import Path
import re

import pc_input

DEFINITIONS = Path(__file__).resolve().parents[2] / 'src/ttk/pad_bindings.def'
TOKENS = {'Unbound': 0, 'South': 1, 'East': 2, 'West': 3, 'North': 4, 'Back': 5,
          'LStick': 8, 'RStick': 9, 'LShoulder': 10, 'RShoulder': 11,
          'DUp': 12, 'DDown': 13, 'DLeft': 14, 'DRight': 15, 'LTrigger': 16, 'RTrigger': 17}
# Guide (6) and Start (7, it pauses) are never bound.
# The sticks own these (movement, turning and looking): never bound to a button.
FIXED = ('move_forward', 'move_back', 'move_left', 'move_right', 'turn_left', 'turn_right', 'look_up', 'look_down')
_LISTED = dict(re.findall(r'TTK_PAD\((\w+), (\w+)\)', DEFINITIONS.read_text()))
DEFAULTS = {name: _LISTED.get(name, 'Unbound') for name in pc_input.DEFAULTS}


def validate(bindings):
    if not isinstance(bindings, dict) or set(bindings) != set(DEFAULTS):
        raise ValueError('Pad bindings must contain every listed action exactly once.')
    used = {}
    for action, token in bindings.items():
        if not isinstance(token, str) or token not in TOKENS:
            raise ValueError(f'{action}: unsupported pad button {token!r}.')
        if token != 'Unbound' and action in FIXED:
            raise ValueError(f'{action} is on a stick and takes no button.')
        if token != 'Unbound' and token in used:
            raise ValueError(f'{token} conflicts: {used[token]} and {action}; pad bindings unchanged.')
        if token != 'Unbound':
            used[token] = action
    return bindings


def wire(bindings):
    validate(bindings)
    return '1:' + ','.join(str(TOKENS[bindings[name]]) for name in DEFAULTS)


def complete(bindings):
    """A table from an older build with fewer actions: the new ones take their default when free."""
    if not isinstance(bindings, dict):
        raise ValueError('Pad bindings must be a table.')
    result = {name: bindings.get(name, 'Unbound') for name in DEFAULTS}
    taken = {t for n, t in result.items() if n in bindings and t != 'Unbound'}
    for name in DEFAULTS:
        if name not in bindings and DEFAULTS[name] not in taken:
            result[name] = DEFAULTS[name]
    return validate(result)
