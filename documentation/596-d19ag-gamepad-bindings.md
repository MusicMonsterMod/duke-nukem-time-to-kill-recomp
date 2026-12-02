# 596 - D19AG gamepad bindings in KEY BINDINGS

Status: Done, user-accepted 2026-12-02.

OPTIONS > CONTROLS > KEY BINDINGS now covers the gamepad as well as the
keyboard. Vanilla and classic split-screen are unchanged.

## What the player sees

- The KEY BINDINGS row's `>` is two icons: the keyboard and one gamepad. The
  gamepad is drawn as the connected pad's type: the original gray PlayStation
  pad for PS3 / PS4 / PS5 pads, a Switch Pro pad (the Xbox shape with a gray
  face-button diamond and - / +) for a Switch Pro pad or Joy-Cons, an Xbox pad
  for any other pad (Xbox pads, and Steam controllers and the Steam Deck, which
  Steam Input presents as an Xbox pad). With no pad yet, Xbox.
- CHANGE (Left / Right) picks one; the device used last is picked when CONTROLS
  opens; CONFIRM, or a click on an icon, opens its list. The unpicked icon is
  dimmed; under the cursor the picked one is underlined in the row's blue.
  The mouse over an icon selects the row and makes that icon the bright,
  underlined one while it stays there.
- The gamepad list has the keyboard list's actions and sections. Each row shows
  the connected pad's button: the disc's own Cross, Circle, Square and Triangle
  on a PlayStation pad, the D19F1 A / B / X / Y on an Xbox pad, and on a Switch
  Pro pad the letter it prints at that position (B bottom, A right, Y left, X
  top). Shoulders, triggers, stick clicks, SELECT / START, VIEW / MENU, + / -
  and the D-pad arms are new D19F-style glyphs. Movement (left stick) and look
  and turn (right stick) rows show the stick and its direction and cannot be
  changed; an action with no button shows a dash. The heading carries the
  device icon.
- CONFIRM, then a button: one another action had swaps (the message says which
  moved where, in the pad's own names), Start or Escape cancels, Backspace
  clears. DEFAULT asks RESTORE DEFAULT BUTTONS? and restores D09's map. Start is
  never bound (it pauses), nor is Guide.
- On a Switch Pro pad the menu prompts use the same Switch letters
  (PROMPT ICONS AUTOMATIC).

One map serves every pad: SDL3 reports pad buttons by position, so a binding is
the same physical button on any pad; only the glyphs follow the pad.

## Implementation

- `src/ttk/pad_bindings.def`: the defaults, D09's fixed map (South jump, East
  crouch, West use, North holster, L3 walk, R3 quick kick, shoulders weapons,
  D-pad items and jetpack, Back view, triggers grab and fire).
- `pc_input.cpp`: `pad_binds[]` replaces the hard-coded buttons in
  `controller_frame()`. A bound button holds its action (`controller_held`, read
  by `action_down` as keys are) and its press does what the key's press does:
  jump, crouch, crouch toggle, use, holster, crosshair, HUD steps, the command
  actions, the camera edges and quick save / load. Jump and crouch releases now
  clear their consumed / cancel flags as the keyboard does. Pad codes: SDL
  gamepad button + 1, 16 / 17 the triggers (past a quarter of travel), 0 none.
  `DNTTK_PAD_BINDINGS` (`1:` and one code per action) is validated: fixed
  actions 0, no Guide or Start, no button twice; an invalid payload keeps the
  defaults.
- Pad type (`input_pad_type`): SDL's type, set on a fresh press of any seat and
  when the gameplay pad is plugged in. `PromptDevice::Switch` is new.
- Capture: `input_capture_pad` takes the first fresh press of the gameplay pad
  (seat 0) on the input thread; buttons held when the wait began are ignored
  until released. The menu ignores pad navigation while it waits and for 20
  fields after, so the taken button never also steers the menu.
- Menu (`game_menu.cpp`): the row is a KEYBOARD / GAMEPAD choice drawn as icons
  (`Hot::Device` for clicks); `keys_pad` selects the list; `pad_pressed` binds
  with swap; `write_settings` adds `pad_bindings` (tokens) to the side file.
- Art: `tools/local/draw_pc_prompt_icons.py` draws the 42 new pieces
  (`assets/ui/prompts/`, original project art, no disc pixels) and compiles them
  into `prompt_icons.inc` with a palette each, plus the Switch prompt set in the
  prompt cells. `Guest::pad_piece` draws a piece the D19F way: the sprite call
  from our record, then a CPU-to-VRAM load of its cell and palette linked after
  it, so the GPU loads it just before drawing; all pieces share Escape's 5-word
  cell (995, 54) and the prompt palette slot (1008, 213). Dimming darkens the
  palette at run time.
- Profiles: schema 88 adds `pad_bindings` (`tools/local/pad_input.py`); older
  profiles get the default map; `run.py` passes `DNTTK_PAD_BINDINGS`; the menu
  side file carries the list's changes.
- `tools/local/virtual_pad.py switch`: an emulated Switch Pro pad (057e:2009).

## Evidence (2026-12-02, dev build, offscreen lab, private profile and cards)

- Emulated Xbox 360, DualSense and Switch Pro pads (uinput, `SDL_JOYSTICK_HIDAPI=0`;
  the machine's own Sony pad hidden from the lab launch with
  `SDL_GAMECONTROLLER_IGNORE_DEVICES` so the emulated pad held the gameplay seat):
  types read as xbox, playstation and switch; the row's gamepad icon and the
  list's glyphs followed each.
- Xbox pad: JUMP took East (B) and CROUCH moved to South (A), message "B WAS
  CROUCH: THAT IS ON A NOW"; the side file read `jump East`, `crouch South`.
  Start canceled a wait with nothing changed; the MOVE FORWARD row refused a
  change; DEFAULT restored South / East.
- Switch Pro pad: the list showed A on JUMP (East), B on CROUCH, X on HOLSTER,
  ZL / ZR on GRAB / FIRE; the prompt bar read B CONFIRM, X CANCEL, Y DEFAULT;
  CONTROLS opened with GAMEPAD picked after a pad press; the whole route was
  driven by the pad.
- Text audit (`DNTTK_MENU_TEXT_AUDIT`, extended with the gamepad list's
  strings): every new string fits at 512 x 240.
- `python3 -m unittest discover -s tests/local`: 312 OK (new PadBindingsTest,
  pad art tests). `ttk-input-test` passes, with a D19AG block: defaults, a
  rebind, press commands, fixed actions, Start unbindable, capture of a fresh
  press, Start and a trigger.

Not yet covered: the real display at 180 Hz, a real Xbox or Switch Pro pad, and
gameplay with a rebound pad on a real pad (the native test covers the input
path).
