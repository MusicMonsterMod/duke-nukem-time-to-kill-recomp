# D09C - Controller rumble

2026-12-24. Labels: measured (offscreen runs of the real game with a virtual gamepad that records its motor
commands, private settings and cards), read (from code), judgment. Research, rules and every effect drawn:
[artifact](https://claude.ai/artifact/YM7vt4sxtVhqsSHt8wNGov), [tracked copy](artifacts/controller-rumble.html).

## The original's vibration (now reaches the pad in Vanilla)

Cause (read, measured): the pad ran in digital mode and ignored the DualShock setup commands, so the game marked it
as having no motors (pad 0x800d1610 +0x216 = 0) and sent nothing. In Vanilla a real gamepad now answers them
(`player_config_capable`, `main.cpp`); its buttons and pad ID are unchanged and a keyboard stays a plain digital pad.

- `0x8001e840(port, bits)`: on/off bits for the small motor, one per tick. `0x8001e8a4(port, from, to, time)`: a
  ramp of the large motor. `0x8001e97c(port, level)`: a one-tick level. Tick `0x8001e764`, run from a timer.
- Measured: 32 bits last 0.115 s, about 3.6 ms each, so a pistol's two bits are about 7 ms, too short for a motor.
  Whether real hardware ran the timer at the same rate is not established. The relay holds the small motor for at
  least 50 ms, and `sio.c` keeps each motor's highest level since the last read so a pulse between two reads counts.

## Modernized: the title's own mixer

- `rumble.h`: 34 effects and 7 held beds, each a curve for the heavy and the light motor, and the mixer. No SDL or
  guest access, so `ttk-rumble-test` (portable, in CI) runs it alone.
- `rumble.inc`: the events. The three functions above are hooked (`game.local.toml`, regenerated; three added lines)
  and told apart by return address. Blasts, hits, kicks that touch, pickups, jetpack, streams, earthquakes,
  teleports, the time slip, boss stomps, the train and low health come from this port's existing hooks.
- `rumble.cpp`: settings, stops and output. `update_controller_rumble` asks `ttk::rumble_output(seat, low, high)`
  once a frame; in Modernized the guest's motor bytes are ignored. Each command expires after 100 ms.
- Rules: the strongest effect wins on each motor, never the sum; a hit on Duke holds his own gunfire to 40% for
  180 ms; blasts fade to nothing at 8000 units; beds settle to 45% and give way to events; long automatic fire eases
  by 30%; the heartbeat (health at 20% or less) plays only after 1.5 s of quiet, ten beats after each hit.
- Silent on purpose: steps, takeoffs, kicks and throws that touch nothing, weapon changes, other characters' shots, menus.
- Stops: pause, menus, a savestate load, OFF, and in one-player games when the keyboard or mouse is the device in use.
- EARTHQUAKES no longer writes the guest's motor latch; the mixer's quake bed replaces it.

## VIBRATION (OPTIONS > CONTROLS)

OFF, then 10 to 100 in steps of 10; default 100; each step plays a sample. Setting `vibration`, profile schema 98,
`DNTTK_VIBRATION`. A strength range from off to full is what Xbox Accessibility Guideline 110 and the Game
Accessibility Guidelines ask for. An active motor starts at 8% so low settings still turn it (judgment).

Console: `rumble` lists the effects, `rumble <name>` plays one. `DNTTK_RUMBLE_TRACE=1` prints every effect and level.

## Checks

| Check | Result |
| --- | --- |
| Vanilla, pad-fired pistol | before: nothing; now every recorded pulse is 49 ms or longer |
| Weapons | pistol, shotgun, rifle, Gatling, RPG, freezer, flamethrower: own effect, 40-90 ms after the trigger (rifle later, in its animation) |
| Hits (bullet, blast, gas, freeze, death) | own effects, first change 20-50 ms after the hit |
| Kick | wall: rumbles; air: silent |
| Pickups | item, weapon, power-up |
| Pause during an earthquake | still within 0.05 s |
| Keyboard fire, pad connected | silent |
| VIBRATION | sample weaker at each step, OFF silent and live at once |
| Level end | builds over 0.6 s, stops dead |
| Mixer, settings, routing | `ttk-rumble-test`; `test_player_profiles`; the D09C group of `ttk-controls-test` |

405 Python tests ran without a failure, and `ttk-controls-test` passes all 188 groups. It needs the clean overlays from
the disc and all four arguments (`EXE LEVEL00.OVR LEVEL01.OVR LEVELDIR`); with fewer it stops early.

User accepted after play on a real pad (2026-12-24). Not tested separately: a two-player game, the Laser Gatling, crossbow and Energy Weapon, teleporters, boss stomps and
the train in play (their effects were only played by console or unit test, if at all), old Vanilla quick saves, and
the framework's own `sio_dualshock_rumble_test` (disabled upstream).
