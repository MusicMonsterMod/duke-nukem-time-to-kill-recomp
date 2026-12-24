#!/usr/bin/env python3
"""A virtual gamepad (Linux uinput) for tests that need a pad the machine lacks.

D19F1: the menu prompts follow the pad's type, which SDL reads from the
device's USB identity. `xbox` reports a Microsoft X-Box 360 pad (045e:028e),
`dualsense` a Sony DualSense (054c:0ce6), `switch` a Nintendo Switch Pro
Controller (057e:2009, D19AG), with the usual evdev buttons and axes, so SDL's
gamepad database types them as XBOX360, PS5 and NINTENDO_SWITCH_PRO.

    python3 tools/local/virtual_pad.py xbox            # then type commands:
    tap a | tap dpad_down | hold b | release b | stick lx 30000 | stick lx 0 | quit

Needs write access to /dev/uinput (run with sudo if it is root only). The
device disappears when the process ends. Uses python-evdev (system Python).

D09C: the pad also has two rumble motors, so a test can record what a real pad
would be told to do. `pad.rumble` lists (seconds, strong, weak), one entry per
change as the kernel's force feedback calls arrive (0..65535; strong is the
slow heavy motor, weak the fast light one). At exit the command-line tool
prints them.
"""
import select
import sys
import threading
import time

from evdev import AbsInfo, UInput, ecodes as e

KINDS = {
    'xbox': dict(vendor=0x045e, product=0x028e, version=0x0110, name='Microsoft X-Box 360 pad'),
    'dualsense': dict(vendor=0x054c, product=0x0ce6, version=0x8111, name='Sony Interactive Entertainment DualSense Wireless Controller'),
    # D19AG: a Switch Pro pad (057e:2009), so its own letters can be tested.
    'switch': dict(vendor=0x057e, product=0x2009, version=0x8111, name='Nintendo Switch Pro Controller'),
}
BUTTONS = {'a': e.BTN_SOUTH, 'b': e.BTN_EAST, 'x': e.BTN_WEST, 'y': e.BTN_NORTH, 'lb': e.BTN_TL, 'rb': e.BTN_TR,
           'back': e.BTN_SELECT, 'start': e.BTN_START, 'guide': e.BTN_MODE, 'ls': e.BTN_THUMBL, 'rs': e.BTN_THUMBR}
HAT = {'dpad_up': (e.ABS_HAT0Y, -1), 'dpad_down': (e.ABS_HAT0Y, 1), 'dpad_left': (e.ABS_HAT0X, -1), 'dpad_right': (e.ABS_HAT0X, 1)}
STICKS = {'lx': e.ABS_X, 'ly': e.ABS_Y, 'rx': e.ABS_RX, 'ry': e.ABS_RY, 'lt': e.ABS_Z, 'rt': e.ABS_RZ}


class VirtualPad:
    def __init__(self, kind='xbox'):
        stick = AbsInfo(value=0, min=-32768, max=32767, fuzz=16, flat=128, resolution=0)
        trigger = AbsInfo(value=0, min=0, max=255, fuzz=0, flat=0, resolution=0)
        hat = AbsInfo(value=0, min=-1, max=1, fuzz=0, flat=0, resolution=0)
        caps = {e.EV_KEY: list(BUTTONS.values()),
                e.EV_ABS: [(e.ABS_X, stick), (e.ABS_Y, stick), (e.ABS_RX, stick), (e.ABS_RY, stick),
                           (e.ABS_Z, trigger), (e.ABS_RZ, trigger), (e.ABS_HAT0X, hat), (e.ABS_HAT0Y, hat)],
                e.EV_FF: [e.FF_RUMBLE, e.FF_PERIODIC, e.FF_SQUARE, e.FF_TRIANGLE, e.FF_SINE, e.FF_GAIN]}
        k = KINDS[kind]
        # D19Z9: Linux's xpad reports the Xbox X / Y buttons as BTN_X / BTN_Y
        # (BTN_NORTH / BTN_WEST), and SDL's mapping for that pad follows it:
        # send those codes so `x` and `y` arrive as the buttons they name.
        self.buttons = dict(BUTTONS, x=e.BTN_NORTH, y=e.BTN_WEST) if kind == 'xbox' else BUTTONS
        self.ui = UInput(caps, name=k['name'], vendor=k['vendor'], product=k['product'], version=k['version'], bustype=e.BUS_USB, max_effects=16)
        self.rumble, self._effects, self._playing, self._closing = [], {}, None, False
        self._motors = threading.Thread(target=self._motor_loop, daemon=True)
        self._motors.start()   # before SDL opens the pad: an upload waits for an answer
        time.sleep(1.0)   # let udev and SDL see it

    def _motor_loop(self):
        while not self._closing:
            if not select.select([self.ui.fd], [], [], 0.05)[0]:
                continue
            for event in self.ui.read():
                if event.type == e.EV_UINPUT and event.code == e.UI_FF_UPLOAD:
                    upload = self.ui.begin_upload(event.value)
                    r = upload.effect.u.ff_rumble_effect
                    self._effects[upload.effect.id] = (r.strong_magnitude, r.weak_magnitude)
                    upload.retval = 0
                    self.ui.end_upload(upload)
                    if self._playing == upload.effect.id:   # changed while it plays
                        self._note(self._effects[upload.effect.id])
                elif event.type == e.EV_UINPUT and event.code == e.UI_FF_ERASE:
                    erase = self.ui.begin_erase(event.value)
                    erase.retval = 0
                    self.ui.end_erase(erase)
                    if self._playing == erase.effect_id:
                        self._playing = None
                        self._note((0, 0))
                elif event.type == e.EV_FF and event.code in self._effects:
                    self._playing = event.code if event.value else None
                    self._note(self._effects[event.code] if event.value else (0, 0))

    def _note(self, motors):
        if not self.rumble or self.rumble[-1][1:] != motors:
            self.rumble.append((time.monotonic(), *motors))

    def _set(self, code, value, kind=e.EV_KEY):
        self.ui.write(kind, code, value)
        self.ui.syn()

    def press(self, name, down=True):
        if name in self.buttons:
            self._set(self.buttons[name], 1 if down else 0)
        elif name in HAT:
            axis, v = HAT[name]
            self._set(axis, v if down else 0, e.EV_ABS)
        else:
            raise SystemExit(f'unknown button {name}')

    def tap(self, name, hold=0.12):
        self.press(name, True)
        time.sleep(hold)
        self.press(name, False)

    def stick(self, name, value):
        self._set(STICKS[name], int(value), e.EV_ABS)

    def close(self):
        self._closing = True
        self._motors.join(1)
        self.ui.close()


def main():
    kind = sys.argv[1] if len(sys.argv) > 1 else 'xbox'
    pad = VirtualPad(kind)
    print(f'{kind} pad ready', flush=True)
    for line in sys.stdin:
        w = line.split()
        if not w:
            continue
        if w[0] == 'quit':
            break
        if w[0] == 'tap':
            pad.tap(w[1])
        elif w[0] == 'hold':
            pad.press(w[1], True)
        elif w[0] == 'release':
            pad.press(w[1], False)
        elif w[0] == 'stick':
            pad.stick(w[1], w[2])
        print('ok', flush=True)
    for at, strong, weak in pad.rumble:
        print(f'rumble {at - pad.rumble[0][0]:8.3f}s strong {strong:5d} weak {weak:5d}')
    pad.close()


if __name__ == '__main__':
    main()
