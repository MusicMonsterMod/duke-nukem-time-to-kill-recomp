# 591 - D19F1 device-following prompts, D19F2 menu polish

Both build on the D19F prompt path ([note 590](590-d19f-pc-prompt-icons.md)).

## D19F1: prompts follow the device

**Device.** `recomp/src/ttk/pc_input.cpp` keeps the prompts' device apart
from the gameplay `device` field (which only gameplay input moves):

- keyboard: a non-repeat key, a mouse button, the wheel, or mouse travel of
  more than 24 px within 300 ms (a resting hand's twitch never switches);
- pad: a newly pressed button or a stick (or trigger) newly past half travel
  on either sampled seat, typed by `SDL_GameControllerGetType`: PS3, PS4 and
  PS5 are PlayStation, every other pad is Xbox.

**Sets.** `prompt_set()` (`game_menu.cpp`) is the PROMPT ICONS choice, or on
AUTOMATIC the device: PlayStation draws the disc's own buttons (no retarget),
keyboard the D19F keys, Xbox the new set. The Xbox set uses the same six
cells as the keys (only one set draws at a time) with its own palette:
Y Triangle, B Circle, A Cross, X Square, the D-pad with Left/Right marked for
CHANGE and Up/Down for SELECT. Art: round buttons in the disc buttons' shape
and bevel, one-pixel letters in the Xbox colours; the D-pad in the SELECT
sprite's flat greys. A change of device shows on the next image.

**PRESS START.** On the keyboard the title's text 0xdd reads PRESS ENTER: at
the text routine's entry, when its string is that text's, the pointer moves
to a copy in the D19 sound slider object's memory (unused since D19F2).

**Setting.** AUTOMATIC (default), KEYBOARD, PLAYSTATION, XBOX; profile schema
87 (schema 86's default `keyboard` becomes `automatic`), `run.py
--prompt-icons`.

**Testing without the pad.** `tools/local/virtual_pad.py` makes a uinput pad
with an Xbox 360 or DualSense identity; SDL types it like the real pad. A
virtual DualSense needs `SDL_JOYSTICK_HIDAPI=0` (HIDAPI claims Sony's IDs and
then skips the evdev node).

Evidence, offscreen lab with private settings and cards: OPTIONS showed the
keys, then A / Y and the D-pad after an Xbox D-pad tap (log: seat 1 type 2,
Xbox 360), the keys again after a key; with a virtual DualSense the disc
buttons (type 6, PS5) and back. The title read PRESS ENTER, and PRESS START
after an Xbox stick push.

## D19F2: menu polish

- WALL BACKFLIP: NO BACKWARDS LAUNCH OFF STEEP SLOPES AND OBJECTS.
- KEY BINDINGS is the second CONTROLS row.
- **Headings** (settings pages and KEY BINDINGS) in a neutral silver: their
  glyph packets point at palette (1008,216), built each page from the
  lettering's live palette by brightness onto a silver ramp. A steel-blue
  first try read too close to the highlight blue. Since D19B (note 592) the
  headings are Stats beige and the silver is the descriptions' colour.
- **Sliders**: the disc's slider (its 96x96 disc sprite squeezed onto a
  line) is replaced on our pages by original art at the lettering's density
  (`recomp/assets/ui/menu/`): a 6-texel track, gold up to the knob and a dark
  groove after it, blue on the highlighted row by palette swap, and the title's
  radiation disc redrawn as a 12x12 knob (original pixels: a lit rim, three
  light blades, the hub in the fill colour). A first bevelled knob was
  replaced at the user's request. Pieces are drawn by the game's sprite call from records of
  our own; the knob is added first (in OT slot 0 the first primitive added is
  drawn last, on top).
- **Scroll bar**: the SELECT scroll mark became a bar on the right, the D19F
  Up/Down keys at its ends, a groove and a thumb sized to the visible share,
  on the settings pages, KEY BINDINGS and LOAD / SAVE GAME. Sliders end clear
  of its column.
- **VRAM**: cells in the HUD sheet block rows 96-107, x 993-1011, palettes
  (1008,214) gold and (1008,215) blue, loaded once a page in front of
  everything. With PS1 prompts the block and rows 214-216 read zero in the
  title, play and pause. Runs stop one texel short of a cell edge: the
  renderer sampled the next cell's first column and left seams.

Tests: 300 local tests OK (Xbox set and menu art equal to the generator and
packed without overlap; schema 87 migration and flags).

Remaining: the user's look on the real display at 180 Hz, a real Xbox pad
(only the emulated one was tested), and the death and statistics screens
(same helper path, not captured).
