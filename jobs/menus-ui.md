# Time to Kill jobs - Menus and UI

Job descriptions and work logs for D19-D21, D26, D29, D42, D43 and D78. Status and
dependencies are on [the job board](../MODERNIZATION_JOBS.md); the dated
session log is in the `log-YYYY-MM.md` files beside this one. Moved verbatim
from the board on 2026-11-10 (D58), one section per job in ID order.

## Jobs

### D19 — Modern in-game menus, settings and input prompts

**Done (user-accepted 2026-10-18).** Remaining items continue in D19G (key bindings, live display/camera changes), D19F/D19F1 (PC prompt icons) and D09 (controller navigation). **Stage 1 implemented 2026-10-18.** OPTIONS on the title
menu and in the pause menu lists SOUND, CONTROLLER, GAME SETTINGS, PC
CONTROLS, DISPLAY and MODERNIZED. The three new screens are drawn entirely by
the game's own text, sprite, slider and sound code (no host drawing), on an
unused screen slot with no handler, so they match the originals and the D17
interpolation redraws them. Confirmed settings are saved to the profile
(`<profile>.menu-settings`, folded in by run.py); crosshair, aim assist, red
dot, jump, jump walls, landing, dynamite and view bob apply at once, the rest
say NEXT LAUNCH. Not yet: key bindings in PC CONTROLS, live display/camera
changes, PC prompt icons (D19F). Executable
`fb169a561aa15a979b4b10b4903dbd5758b17708ebe24b669f58966faf16760b`. Note [145](documentation/145-d19-game-menu.md).

**Direction revised by the user 2026-10-18:** Sonic 3 A.I.R. is no longer the
template. The modern menu replicates the existing TTK menu: the same font,
colors, layout, sliders and button prompts, with the PC/Modernized options as
extra screens in that style. An interactive HTML mockup (private artifact
https://claude.ai/artifact/6FxFwzfzdCp2doDjSesfHA, not tracked: it uses
disc-derived glyphs) was well received by the user. It shows the original screens plus
proposed PC CONTROLS, DISPLAY and MODERNIZED screens under OPTIONS. Measured
from the captures: the menus draw the big italic font (`/DATA/FONTS.RAW`, CLUT
225 gold, 226 blue highlight, 224 gray) squeezed horizontally to 0.725 of its
height scale, each glyph overlapping the previous one by about 3 px (the
captures fit 5 px; 3 px reads better, user 2026-10-18). EDuke32
(`research/eduke32-menu.odt`) remains an optional reference only. The
PC prompt icons are D19F.

**Direction set by the user 2026-09-29 (backlog; not started).** The target
is a customization menu in the spirit of Sonic 3 A.I.R.: one aesthetically
pleasing place to pick Modernized options (control schemes such as the D08R
jetpack scheme, camera, aim, crosshair, display, audio and later
customizations), with clear per-option descriptions and good defaults.
Preferred approach: hack the original TTK in-game menu rather than bolt on a
separate host screen, and give it a responsiveness overhaul (see D19B) as part
of the same work. Until then, new options ship as persisted profile settings
with `run.py` CLI switches. **Menu toggles already requested (user
2026-09-29):** first-person near clipping (D11B: `conservative` default,
`off` = Vanilla rendering via `DNTTK_NEAR_CLIP=0`; the subdividing `full`
mode stays a developer/research option, not a player choice) and the
first-person occluder fade (D11B: off by default in the eye view;
`DNTTK_FP_OCCLUDER_FADE=1` restores the original see-through props).
**Before any implementation:** design in plan
mode and publish a design artifact (menu structure, option list, visual
style, navigation and how it hooks the original menu) for user review. There
is a lot to consider; this is a dedicated future session, not a side task.

Build a modern in-game menu system, using EDuke32 as a design reference for navigation, option organization and customization. Investigate reuse of suitable open-source menu code, recording its exact revision/license and compatibility with this runtime before adopting it; source availability alone does not establish integration suitability. Preserve the original menus as an option and support safe pause/resume, keyboard/mouse and controller navigation. Build an accessible Time to Kill settings surface for mode, implemented controls, display and audio options. Show actual bindings in help and prompts; provide reset and safe handling of display changes. Avoid exposing developer terminology in normal player flows.

**Acceptance:** a player can select a mode, change bindings/display settings and recover defaults without editing files. Keyboard/controller navigation works. The root [game manual](GAME_MANUAL.md) matches the shipped build and labels planned features separately.

### D19A — Duke font assets for host messages and modern UI

**Done (2026-09-27), bounded existing-renderer message pass.** Both font styles,
asset fallbacks and OpenGL/Software captures verified; see
[implementation evidence](documentation/40-feedback-implementation.md). Replace the generic host pixel font with the supplied Duke-style assets,
starting with cheat confirmations and extending shared modern message/prompt
rendering consistently. Small/message font for ordinary text; Atomic menu font
for suitable headings. Do not silently replace original TTK/Vanilla presentation.
No D13 dependency for the bounded existing-renderer message pass; coordinate later
menu work with D19. Inspect actual glyph coverage, spacing, transparency and palette
before selecting an asset path. Preserve provenance/credits and original archives.

Sources exist locally: `research/fonts/DukeNukemSmallFont.pk3`,
`DukeNukemAtomicFont.pk3`, the PNG sprite ZIP in that directory, and `DUKE3D.GRP`.
The PK3 metadata describes Doom-paletted glyphs, not a drop-in TTF; PNG sprites or
an atlas extracted from owned GRP tiles may be easier. EDuke32 names identify font
tiles; its engine source alone is not proof it bundles those art assets. See the
[inspected asset inventory](documentation/39-next-iteration-brief.md).

**Acceptance:** deterministic glyph mapping/atlas generation, intentional case and
missing-character fallback, correct colors/transparency, readable spacing/scaling,
and original cheat wording (D08G1) shown in the selected Duke font. Review gameplay
captures in supported OpenGL/software paths, representative punctuation/digits and
window sizes, no clipping/blur regressions, packaged asset loading and clean fallback.
Do not silently download substitute assets or remove original credits.

### D19B — Responsive modern menu navigation and transitions

**Done (user-accepted 2026-12-01), [note 592](../documentation/592-d19b-menu-response.md).** User accepted. Follow-up: D19AD (GAME SPEED).
Measured our menu pages (title, OPTIONS, pause) per route and fixed uneven
held repeat, the missing controller repeat and a lost title tap; press-to-screen
latency stays at the guest's image pace (budgets in the note). Earlier status:
Todo; deferred with D19 menu design. The user wants the responsiveness
overhaul done on the hacked original in-game menu as part of the D19 design
(2026-09-29). User reports the menu system is clunky,
laggy and has terrible responsiveness. Profile navigation, selection, back,
opening/closing and screen transitions separately from gameplay performance.
Measure event receipt, guest processing, presentation delay, repeat/debounce and
animation pacing before assigning a cause. Investigation can precede D13; final
modern-menu integration belongs with D19.

**Acceptance:** baseline and improved input-to-visible-response measurements plus
repeatable keyboard/mouse/controller routes; taps register once, held repeat is
predictable, rapid navigation/back works, and modern transitions do not impose
avoidable dead time. Define budgets from measurements, not an unsupported FPS
promise. Preserve safe pause/resume, focus handling, settings, audio/FMV and the
original-menu option. No global simulation-speed change to make menus feel fast.

#### Work log 2026-12-01 - measured, even repeat, no lost taps

- Diagnostics: `menu_latency.cpp` times every visible change of our pages
  (press, read, drawn, first present showing it; replay redraws and the paused
  game's own images), `render_replay` -> `plugin.frontend.latency`;
  `tap_drops`, `title_gap_taps`, `DNTTK_MENU_TRACE`. Harness
  `recomp/analysis/d19b-menus` (local): steer-file keys stamped on SDL's
  clock, a virtual Xbox 360 pad (uinput) for the controller route.
- Baseline at 120: title taps 106 ms mean (70-127), one tap in 16-24 lost;
  pause taps 82 ms (72-105); held repeat uneven (pause steps shown 67 / 100 ms
  apart in turn, title images moving two rows or none); a held controller
  D-pad gave one step in 2 s.
- Fixes (`game_menu.cpp`): repeat in fields, 21 then every 6 (100 ms), at most
  one step per drawn image; the held D-pad joins the held keys (stale after
  30 fields); in the frontend's state 6 / 8 / 9 gap before `title_entry` makes
  the page ours again, keys stay ours and taps wait (at most 12 fields). An
  early version called the identity check before init and kept the original
  menus; fixed before the measurements below.
- After, at 60 / 120 / 180: title taps 138 / 99-131 / 103 ms, pause taps
  89 / 87 / 79 ms, every tap one step (16/16, 24/24, 12/12; three traced
  180 Hz runs: every key-down that arrived moved the cursor once), held repeat
  100 ms per step (pause exactly, title within one present), controller taps
  95 ms 16/16 and its hold 18 steps 100 ms apart. Vanilla keeps the original
  main menu. Unit tests (300) and `ttk-input-test` pass.
- Not changed: the guest's pace. Proposed follow-ups in the note: tick the
  paused loop every field while our pages are up (about -30 ms), and a title
  menu layer redrawn at the present rate (frame replay).
- Not verified: the real display and the user's feel; death list, LOAD / SAVE
  GAME and statistics share the path but were not measured; mouse is the
  wheel only (D19Z).

#### Work log 2026-12-01 - playtest; red headings, silver descriptions

- The user found the menus highly responsive and asked, before closing, for
  the settings section headings in the title red and descriptions in another
  color than the rows.
- Headings now use the Title red ramp (D43, font picker "Title red
  (project)"); descriptions on the settings pages and KEY BINDINGS use the
  D19F2 silver (added to the font picker as "Menu silver (project)") at the
  free palette (1008,217). Generated through `draw_pc_prompt_icons.py --inc`.
  Offscreen shots of ADVANCED, CONTROLS and KEY BINDINGS; 300 tests pass.
  Note 592.
- The user found the red wrong for those titles and kept the silver
  descriptions: headings now use the font picker's Stats beige (D20I), its
  steps in brightness order. Offscreen shots of ADVANCED and KEY BINDINGS.
  The page titles stay gold (user choice).
- Closed out 2026-12-01: User accepted. Filed D19AD (GAME SPEED).

### D19C - Interim: more responsive original menus

**Accepted (2026-10-18), demo-backed menus.** The user found the menus more responsive while the demo plays but less responsive while the loading spinner plays, and accepted the work at that point. The loading-spinner case and a sweep of every menu screen continue in D19E. Note [142](documentation/142-d19c-menu-response.md). **Opened 2026-10-18.** User request after D17T: improve responsiveness
on the original menus themselves, before our own menu system (D19/D19B).
D17T smoothed motion and held short taps, but the frontend logic still runs
one tick per 6 fields (the flip `0x8001fcbc`), so the cursor, screen changes
and confirmations react at 10 Hz and menu text changes only 10 times a second
(note 140).

The attract demo is recorded input and desyncs if the frontend ticks faster,
so a faster menu must not change the demo. Investigate options such as: a
faster tick only while a menu (not the demo) owns input, if the menu code
and its animations tolerate it (check what is frame-counted, e.g. the
`0x800bdea0` counter, versus delta-timed); host-side drawing of the menu
cursor/text at present rate; lower input-to-screen latency (sample input
nearer the tick, shorter frontend world delay while a menu is open). Measure
input-to-screen latency before and after.

**Acceptance:** measured lower input-to-screen latency on the title menu and
its sub-menus with no missed or doubled inputs; the attract demo unchanged;
menu animations at their original speed; Vanilla unchanged; the user judges
the feel.

**Result (2026-10-18, implemented):** the attract demo plays behind every
menu screen (main menu, LOAD GAME), so the 10 Hz tick must stay. Of the
220 ms average press-to-screen time on the main menu at 120, the D17T
interpolation delay contributed a constant 131 ms (in-betweens were drawn
from the older image of each pair). In-betweens are now drawn from the newer
image with the world blended back toward the older poses: menu text,
highlight and screen changes arrive one image (about 100 ms) sooner, the
motion is unchanged. Measured: 220 -> 124 ms mean (range 71-171), 24 of 24
taps one step each, smoothness unchanged (119 distinct presents/s), demo,
gameplay start, 60 and Vanilla unchanged. The guest's own one-tick wait
(about 88 ms with its frame work) remains. Executable
`1e1a4795ab8af038f9c95b50d2159cab10bfb1f4a363d84b1ac741025e3d6828`. Details in note 142.

### D19D - Interim: Esc backs out of sub-menus; PC-friendly menu navigation

**Done (accepted 2026-10-18).** User accepted. Note [144](documentation/144-d19d-menu-keys.md). **Opened 2026-10-18.** User request: allow Esc to exit sub-menus, and
improve navigation where the mapped PS1 controls fall short (for example
having to know which PS1 button means Back or Confirm on the keyboard).
Interim for the original menus, before D19.

Map out the frontend menus (title, options, load game, difficulty and any
others, plus the in-game pause menu) and which PS1 button each uses for back
and confirm. Then give Modernized PC keys consistent meaning: Esc backs out
of a sub-menu (and does what Back does at the top level, never quitting the
game by surprise); Enter confirms; arrow keys move; consider Backspace as an
alias for Back and mouse wheel/click where it is safe. Keep the existing Esc
behavior in gameplay (D04A pause/mouse release) and the escape-hatch keys.
Show the correct key names if prompts are drawn by us.

**Acceptance:** in every frontend menu and sub-menu, Esc goes back one level
and Enter confirms (tested per screen); no regression of Esc in gameplay,
pause or the F7 savestate menu; Vanilla unchanged; `GAME_MANUAL.md` lists the
menu keys.

### D19E - Menu responsiveness close-out: loading spinner and a full menu sweep

**Done (accepted 2026-10-18).** User accepted. Note [143](documentation/143-d19e-menu-closeout.md). **Opened 2026-10-18.** User report after D19C: menus are more
responsive while the attract demo plays behind them, but **less responsive
while the loading spinner plays** (the D17U spinning-logo screen between demo
scenes, which the frontend draws while a menu can be open). Fix that case,
then sweep the entire original menu system for the best responsiveness and
close out the interim menu work before our own menus (D19/D19B).

Starting points: D19C drew frontend in-betweens from the newer image of each
pair; D17U loading images still use their own path (`submit_job`'s loading
branch draws from the older image with the logo angle interpolated, world
delay `newest_frontend()` from the loading interval), and the tap hold
(`frontend_input.cpp`) applies in mode 0 only. Measure first: use the D19C
`render_replay` -> `plugin.frontend.menu` latency diagnostic (it only pairs
frontend images today; extend it to loading images and gameplay-mode loads)
and compare D17T/D19C/D17U off switches (`DNTTK_FRONTEND_NEWEST`,
`DNTTK_LOADING_INTERP`, `DNTTK_FRONTEND_INTERP`). Find out what the menu
does while the spinner shows (does the tick still read the pad, does the
state handler run, is the menu drawn at all, are presses lost or delayed by
the load), and whether the loading delay or the logo path adds latency.

Sweep: every frontend screen and transition - PRESS START, main menu, ONE
PLAYER / difficulty and the path into gameplay, TWO PLAYER, LOAD GAME
(empty and with a private test card save), OPTIONS and each sub-screen, the
in-game pause menu and its sub-menus, the statistics/level-end screens -
measuring press-to-screen latency, missed or doubled inputs, and repeat
behavior on held keys, at 120 and 180 and at 60/Vanilla. Fix what can be
improved without changing the guest's pace while the demo or a load runs;
record what cannot. Keep D19D (Esc/Enter mapping) separate unless the user
merges it.

**Acceptance:** menus over the loading spinner at least as responsive as
before D17U/D19C (measured) and ideally as responsive as over the demo; a
per-screen latency table for the whole menu system with no missed or
doubled inputs; smoothness, the attract demo, loading time, gameplay, 60 and
Vanilla unchanged; the user judges the feel and closes out the menu work.

**Result (2026-10-18, implemented):** while a demo scene loads behind a menu
the tick first blocks in the CD load for about 1.8 s (the original hides the
menu), then runs with gaps of up to 45 fields under the spinning logo. The
D17T 6-field tap hold lost taps there (24 of 30 landed), and it lost 11 of 11
Cancel taps on LOAD GAME with a saved game (card polling starves pad reads).
Loading images were also redrawn from the older image (191-220 ms press to
screen). Now a Modernized frontend press is held until the guest's pad
history `0x800d1aa4` shows the tick read it. Taps made meanwhile are queued
(up to 6) and delivered with a read release between them, and contact bounce
is ignored. Menu loading images are drawn from the newer image. Result: 90
of 90 taps over the spinner at 120 (and 30/30 at 180 and 60), 100-113 ms
press to screen over the spinner. Every screen in the sweep (main, difficulty,
two player, options, sound, controller, game settings, LOAD GAME with a save,
PRESS START, pause, statistics, SAVE GAME) took every tap, one step each.
Demo-backed menus, smoothness, load timing, gameplay entry and Vanilla are
unchanged. Executable
`0092e2b261b333e0f1848e77b6a6a824079efbaba886e2fb158b3b9023e51aaf`. Per-screen table in note 143.

### D19F - PC button icons in the exact style of the original prompts

**Done (user-accepted 2026-12-01), [note 590](../documentation/590-d19f-pc-prompt-icons.md).** The user
playtested the title, LOAD GAME, OPTIONS, DISPLAY and in-game menus on the
real display: the PC keys show throughout. User accepted. Follow-ups: the
automatic device choice and controller glyph sets (D19F1), the menu polish
from the same playtest (D19F2).

**Opened 2026-10-18.** User request after the D19 menu mockup. The
original prompts (SELECT, CONFIRM, CANCEL, CHANGE, DEFAULT...) show PS1 button
sprites: 16x16, 16-color, from the HUD sprite table in `SLUS_005.83`
(Up/Down `0x800c4474`, Cross `0x800c4414`, Square `0x800c4424`, Circle
`0x800c4404`, Triangle `0x800c43f4`; cells and CLUTs in `/DATA/FONTS.RAW`,
extracted by `tools/local/build_ttk_fonts.py` `ui_pack()`). CHANGE is the
Up/Down sprite turned sideways; the L1/R1/L2/R2 bars on CONFIGURE CONTROLLER
are not yet identified. Since D19D a Modernized player presses Enter, Escape,
Backspace, V, C, the arrows and the wheel, but the prompts still show PS1
buttons.

Make a PC set replicated in the absolutely exact style of the originals:
same 16x16 cell and baseline, the same light direction, bevel, outline,
metal finish and color count, readable at the game's prompt scale. At
least: Enter, Escape, Backspace, Space, the arrow keys (up/down pair and
left/right pair, matching SELECT and CHANGE), V, C, left/right mouse
button and the wheel, plus a generic keycap that can carry a key name for
bindable actions. Draw them with the Photon Studio plugin (photon
vector/edit skills) and export indexed PNGs; the user may draw some
themselves.

Provenance decides where they live: art drawn fresh by the project can be
tracked in `recomp/assets/ui/` (like `item-frame.png`, with a README row);
anything built from disc pixels (for example the original round button
base) must instead be composed at build time from the player's disc, like
D24A. Decide this before drawing.

Then use them: Modernized menu prompts show the PC icons for the keys D19D
maps (a setting can keep the PS1 icons, and D09 controllers keep them),
and the D19 menus use the same set. Vanilla keeps the original prompts.

**Acceptance:** the user approves the set side by side with the original
sprites at 1x and at in-game scale; every Modernized menu prompt shows the
key that actually does that action; Vanilla and the controller prompts
unchanged; provenance and license recorded.

**Work log 2026-12-01 - art draft 1 (In progress).** Provenance decided:
the set is original project art, every pixel computed by
`tools/local/draw_pc_prompt_icons.py` (no disc pixels read; legends for named
keys in the tracked CC0 3x5 Microfont), so once approved it is tracked under
`recomp/assets/ui/prompts/`. The disc sprites were studied from the build's
`ttk-ui.pack`: 16x16 cells, outline `#080808` with a one-pixel bottom-right
shadow, an eight-step gray ramp `#41`-`#9c` lit from the top left, faint grain,
a flat one-pixel legend in one color (11 colors); Up/Down is a flat
three-gray shape with no outline. Draft 1 has Enter, Escape, Backspace,
Delete, Space, the Up/Down and Left/Right pairs, four arrow keys, X/C/Z/V, the
left/right mouse buttons and the wheel, and a generic keycap that widens for
names (TAB, F7, CTRL, PGUP, SHIFT); Esc and Del are 18x16. Two legend
variants: A, each key in the color of the PS1 button it replaces, and B, white.
In-game scale was measured from captures (2.25x in a 1024x576 window, 24x16 in
the native 512x240 frame) and the set composited into the pause and title
prompt bars for review in a private artifact. The menus' prompt map: SELECT
Up/Down, CHANGE Left/Right, CONFIRM Enter, CANCEL/RETURN/RESUME Escape,
DEFAULT V. Remaining: the user's choice of art, then the runtime draw path,
a setting for the PS1 icons, Vanilla and controller prompts unchanged.

**Work log 2026-12-01 - in the game (Needs playtest).** User approved the
draft-1 set (legend variant A) and asked for an F11 key as well; F11 (18x16) is
in the set though nothing shows it yet. The 24 PNGs are tracked in
`recomp/assets/ui/prompts/` (`draw_pc_prompt_icons.py --assets`, a README row);
`--inc` compiles the six the menus use into `src/ttk/prompt_icons.inc` (4bpp
cells, one 15-color palette). Runtime, no new hook and no regeneration: the
prompt helper `0x8008411c` (69 call sites) draws its button and then its label
through the text routine the menu already hooks; at that call (return address
`0x800841a8`, s0 = record * 16) and after our own pages' sprite calls,
`Guest::pc_icon` retargets the button's POLY_FT4 to the PC cell (UVs, palette,
an 18-texel key widened to the left) and links a VRAM load of the cell and
palette in front of it (OT slot 0, the D08A7 method). Cells at rows 54-69,
x 995-1019 of the HUD sheet, palette (1008,213): the first choice (1008,212)
turned out to be the D08A32 ammo palette, found by a live survey; with PS1
icons the block and row 213 read zero in the title, 20 s of play and the
pause menu. Setting: OPTIONS > CONTROLS > PROMPT ICONS, KEYBOARD (default) or
PLAYSTATION, live after CONFIRM; profile schema 86 `prompt_icons`,
`run.py --prompt-icons`, Vanilla `playstation`. Offscreen lab on private
settings and cards: title, OPTIONS, SOUND (original handler), CONTROLS,
CHOOSE DIFFICULTY LEVEL, the pause menu and MISSION BRIEFING show the keys,
pixel-exact; PLAYSTATION and Vanilla show the PS1 buttons. Tests: 298 OK
(new PcPromptIcons and PromptIconsTest). [Note 590](../documentation/590-d19f-pc-prompt-icons.md).
Remaining: the user's look on the real display at 180 Hz; the death and
statistics screens use the same helper path but were not captured; no Delete
prompt on LOAD GAME yet; controller prompts are D19F1.

### D19F1 - Prompt icons follow the input device in use

**Done (user-accepted 2026-12-01), [note 591](../documentation/591-d19f1-d19f2-device-prompts-and-menu-polish.md).**
The user saw the prompts switch live between the keyboard and a PlayStation 5
pad on the real display. User accepted. The Xbox set was tested only with an
emulated pad; a real one is D19F3.

**Opened 2026-10-18.** User request: once controller support (D09)
can tell keyboard/mouse input from controller input, the menu and in-game
prompts switch icons automatically, like any modern game: the D19F PC
icons after a key, click or mouse move, the PS1 button sprites (or the
connected pad's own layout, if D09 adds one) after a controller press or
stick move. Switch on the last device actually used, with a small dead
zone so a resting stick or a stray mouse twitch does not flicker the
prompts; change between images, never mid-draw. A fixed choice
(automatic / keyboard / controller) stays available as a setting.
Vanilla keeps the original PS1 prompts.

**Acceptance:** with a keyboard and a controller both connected, every
Modernized prompt shows the device last used and changes within one image
of switching; no flicker from idle devices; the fixed settings hold;
Vanilla unchanged.

**Scope extended 2026-12-01** (user playtest of D19F): tell a PlayStation pad
from an Xbox pad and show that pad's own glyphs, the PlayStation set for
DualShock / DualSense pads and a new Xbox set (A, B, X, Y and the rest,
original art in the D19F style) for Xbox pads, switching live between
keyboard/mouse and either pad as the user moves between them in the same
menu. The title's PRESS START names the device's key (Enter on the keyboard).
The PROMPT ICONS setting gains the automatic choice. No Xbox pad is at hand:
tests use an emulated Xbox controller (a virtual input device reporting an
Xbox pad's identity) so screenshots show the Xbox set as a real pad would.

**Work log 2026-12-01 (Needs playtest).** The prompts' device is tracked in
`pc_input.cpp` (a key, click, wheel or 24 px of mouse travel in 300 ms is the
keyboard; a new pad button or a stick past half travel is that pad, typed by
SDL: PS3/PS4/PS5 PlayStation, others Xbox). PROMPT ICONS gains AUTOMATIC
(default) and XBOX (profile schema 87; schema 86's default keyboard becomes
automatic; `run.py --prompt-icons`). The Xbox set (A, B, X, Y as round
buttons in the disc buttons' bevel with one-pixel letters in Xbox colors, a
D-pad with the used arms marked) shares the prompt cells with its own
palette; a PlayStation pad shows the disc's own buttons. On the keyboard the
title's PRESS START reads PRESS ENTER. Tests without the pad:
`tools/local/virtual_pad.py` (uinput Xbox 360 / DualSense identities;
`SDL_JOYSTICK_HIDAPI=0` for a virtual DualSense). Offscreen lab: keys, Xbox
and PlayStation sets switched live in OPTIONS, PRESS ENTER / PRESS START on
the title. 300 tests OK. [Note 591](../documentation/591-d19f1-d19f2-device-prompts-and-menu-polish.md).
Remaining: the user's real-display look and a real Xbox pad.

### D19F2 - Menu polish: headings, order, scroll bar and new sliders

**Done (user-accepted 2026-12-01), [note 591](../documentation/591-d19f1-d19f2-device-prompts-and-menu-polish.md).**
User accepted the silver headings, the scroll bar and the new sliders with
the radiation-disc knob on the real display.

**Opened 2026-12-01.** The user's D19F playtest notes for the
Modernized settings pages:

- Section headings inside a page (CAMERA AND AIM, ITEMS, ADVANCED and the
  rest) in a clearly different color scheme from the option rows, which
  they are hard to tell apart from today.
- WALL BACKFLIP's description says it launches off steep cars and slopes
  (the car was only the test case): a generic wording for steep slopes and
  objects.
- CONTROLS: KEY BINDINGS right below CONTROL SCHEME.
- The arrow-pair scroll mark on the right overlaps the sliders: a proper
  scroll bar on the right built around the D19F arrow-pair icon, sliders
  shortened to make room.
- The sliders do not fit the menu's look (their pixel density is far from
  the menu lettering's): a new slider drawing at the right density, original
  art.

**Acceptance:** the user approves the new heading colors, scroll bar and
sliders on the real display; the order and wording changes are in; Vanilla
and the original pages' own sliders unchanged unless the user chooses
otherwise.

**Work log 2026-12-01 - first version (Needs playtest).** WALL BACKFLIP now
reads NO BACKWARDS LAUNCH OFF STEEP SLOPES AND OBJECTS; KEY BINDINGS is the
second CONTROLS row. Section headings (settings pages and KEY BINDINGS) are
drawn in a neutral silver ramp: the heading's glyph packets point at palette
(1008,216), built each page from the lettering's live palette by brightness
(a steel-blue first try was too close to the highlight blue). The disc's
slider (its 96x96 disc sprite squeezed onto a line) is replaced on our pages
by original art in `recomp/assets/ui/menu/`: a 6-texel track filled in the
lettering's gold up to a knob (the title's radiation disc redrawn at 12x12
in original pixels, at the user's request; a bevelled knob came first), a dark groove after it, blue on
the highlighted row by palette swap, drawn at the prompt icons' density by
the game's sprite call from our own records. The SELECT scroll mark became a
scroll bar on the right (the D19F Up/Down keys at its ends, a groove and a
thumb sized to the visible share) on the settings pages, KEY BINDINGS and
LOAD / SAVE GAME, and the sliders end clear of it. Cells in the HUD sheet
block rows 96-107, x 993-1011, palettes rows 214-216, loaded once a page in
front of everything (OT slot 0); with PS1 icons the block and rows read zero
in the title, play and pause. Runs stop one texel short of a cell edge (the
renderer sampled the next cell: seams). Offscreen captures of SOUND,
CONTROLS, KEY BINDINGS, GAMEPLAY and ADVANCED. Remaining: the user's look on
the real display.

### D19F3 - Real Xbox pad beta test

**Done 2026-12-30: testers have played with many kinds of gamepad. Opened 2026-12-01.** The D19F1 Xbox prompt set
(A, B, X, Y and the D-pad, AUTOMATIC switching) was tested only with an
emulated Xbox 360 pad (`recomp/tools/local/virtual_pad.py`); there is no Xbox
controller on the project's machines. Before release, have it checked on a
real one: send a build to a friend with an Xbox controller for a beta test,
or present a pad to the game as an Xbox pad through Steam Input.

**Acceptance:** on a real Xbox controller (or Steam Input's Xbox
presentation), every Modernized menu prompt shows the Xbox set after a pad
press and the keys after a key press, PRESS START names the pad's key, and
the pad navigates every menu; findings fixed or filed.

### D19G - In-game OPTIONS stage 2: key bindings and live display/camera

**Done (user-accepted 2026-10-20).** PC CONTROLS > KEY BINDINGS: 43 actions in
five amber-headed groups; Enter, then a key or mouse button binds it at once
and saves it (a taken key swaps, Escape cancels, Backspace clears, V asks
RESTORE DEFAULT KEYS?). Now live on CONFIRM: mouse sensitivity and invert,
display mode, widescreen (a plain window takes the new shape), camera, view,
shoulder, camera distance, weapon aim, and frame rate unless launched at 60.
Design approved from a mockup made of the disc's own font, CLUTs and button
sprites over a live capture, composed in Photon (local, retail-derived:
`recomp/analysis/d19g-bindings/`). Executable
`0d42f4523da0c8ec32abd470a6ccc03f1e84ec7dc5bc905265ea33cd3f3b03da`,
[note 159](documentation/159-d19g-options-stage-2.md). Not verified: the real
display (borderless / exclusive, window reshape under a window manager) and
the user's feel. **Opened 2026-10-18.** Follow-up to D19 stage 1 (note 145). Add a KEY
BINDINGS screen under PC CONTROLS in the same style (pick an action, press a
key or mouse button, swap on conflict, DEFAULT restores; bindings saved like
`run.py --bind`), and apply the NEXT LAUNCH options live where safe (camera,
view, shoulder, distance, weapon aim, mouse, widescreen, frame rate, display
mode).

**Acceptance:** bindings changed and restored in game take effect at once and
persist; each newly live option changes without a restart; Vanilla
unchanged; the user judges the feel.

**Revised 2026-10-20 (user review):** labels follow what the keys do: the
`inventory` action is **CROSSHAIR** (I toggles the crosshair; the inventory
screen is Right Shift), **USE ITEM** shows **ENTER / U** (Enter always uses
the item), the weapon keys are named after the first weapon of each group
(MIGHTY BOOT ... FREEZER), PREVIOUS / NEXT ITEM show **[** and **]** (built
from the menu font's own I and hyphen; the font has no brackets), and a
one-line hint explains GRAB 2 (a second grab key, Alt by default), CROSSHAIR,
USE ITEM and the stacked weapon groups. New backlog from the same review:
D07F, D10C, D19G1.

### D19G1 - FRAME RATE live after a 60 launch

**Done (user-accepted 2026-10-20).** FRAME RATE in the in-game
OPTIONS now starts replay presentation mid-session from a 60 launch, and 60
stops it from any launch (back to the original present path); software
renderer rows say NEXT LAUNCH. Executable
`bbfaf117ca261268335c0c19847663a3c02ac7185d24c77fda9ca81f38eecc29`, note
[164](documentation/164-d19g1-live-frame-rate.md).

Opened 2026-10-20. A game started at 60 has no replay
presentation, so FRAME RATE says NEXT LAUNCH there (D19G). Start replay
presentation (and its render workers) mid-session when the player picks
another rate, and stop it again at 60, without a hitch or a change to the
60 Hz baseline.

**Acceptance:** from a 60 launch, 120 / 144 / Display apply without a restart
and back to 60; the 60 presentation is unchanged until a change is made;
Vanilla unchanged.

### D19H - In-game pause menu rebuilt like the title menus

**Done (user-accepted 2026-10-19).**
Follow-ups: D19I (dimmed text), D19J (main menu), D19K (integrated LOAD
GAME), D19L (menus during demo loads). Implemented 2026-10-19. Layout B chosen by the user
(2026-10-19). In Modernized, Escape opens RESUME / MISSION BRIEFING / OPTIONS
/ LOAD GAME / RESTART LEVEL / MAIN MENU under the level name; the death screen
lists CONTINUE / LOAD GAME / RESTART LEVEL / QUIT (challenge stages: REPLAY
LEVEL / GIVE UP), all drawn by the game's own calls on the free screen values
8 and 9, with YES / NO prompts. Every choice runs exactly what the original's
handler and main loop do with it (no one-frame flash of the old screen); the
original LOAD screens are used as they are. Menu taps are counted from key
events, so short taps register on the slow death screen. Also fixed: D19's
glyph-table guard covered two menu variables, so the D19 menus fell back to
the originals in some states. Offscreen: every choice, the challenge
variants, Vanilla and the title OPTIONS match the originals. Executable
`681ae485de9d04bbd91949f4811c7d62c65859d486414a51e94371ef5adc1ca2`. Note
[147](documentation/147-d19h-pause-menu.md). Not verified: the real display,
the death list from captured play with a real mouse, LOAD with a save.

**Continues (user 2026-10-19):** CONTINUE keeps the original's confirmation
(CONFIRM CONTINUE, YES first) for now. The user expects to scrap the
continues system later; when that happens, update the death list, its
heading and this job's note.

**Opened 2026-10-19.** User 2026-10-19: the menus
before gameplay now work well because D19 rebuilt them from the game's own
calls; the menu Escape opens during gameplay must work the same way and is
unusable without modern controls. Today the pause menu
(mode 1, screen `0x800be56a` = 12) is the mission briefing with four
PlayStation prompts and no cursor (Cross RESUME, Circle LOAD, Square OPTIONS,
Triangle QUIT, then a RESTART / MAIN MENU / CANCEL prompt). A PC player must
know that C is LOAD and V is OPTIONS (D19D), and Escape means RESUME there
rather than "back". The death screen (`0x800be56a` = 15: CONTINUE / LOAD /
RESTART / QUIT with confirmation prompts) has the same problem.

Scope:

- A pause menu drawn like OPTIONS (note 145: the game's own text, sprite and
  sound calls, on an unused screen slot, no host drawing): a vertical list
  with the blue highlight, held-key repeat, mouse wheel, SELECT / CONFIRM /
  RETURN prompts. Items: RESUME, OPTIONS, LOAD GAME, RESTART LEVEL, MAIN MENU.
  Each item reaches the original's own path (RESUME, `0x800be56a` 2 / 5, the
  QUIT prompt's restart and main-menu code), so saving, loading and quitting
  stay the game's.
- The mission briefing (level name, story text, goals) stays available.
  Layout chosen from the design artifact.
- RESTART LEVEL and MAIN MENU ask before acting (NO highlighted). Escape on
  the pause list resumes, and inside any sub-screen or prompt it goes back
  one level. Enter confirms. Fixed keys that do not depend on bindings or on
  modern-control capture (F10 on or off, Legacy controls or Modern controls).
- The death screen gets the same list: CONTINUE (with the remaining count),
  LOAD GAME, RESTART LEVEL, MAIN MENU. Escape does nothing at the top level
  (there is nothing to resume) and cancels in prompts.
- Vanilla keeps the original pause and death screens. A code-identity check
  falls back to the originals on a mismatch, as D19 does.

**Before implementation:** an interactive design artifact (layout, items,
prompts, keys, death screen) for user review.
Published 2026-10-19 as a second artboard, "D19H in-game pause and death
menus", on the D19 mockup canvas (private,
https://claude.ai/artifact/6FxFwzfzdCp2doDjSesfHA, not tracked: disc-derived
glyphs). Tweaks: layout A (briefing above the list) or B (list first,
MISSION BRIEFING as an item), death screen, PC-key prompts. The user chose
layout B and kept CONTINUE's confirmation.

**Acceptance:** from captured play, F10-released play and Legacy controls,
Escape opens the list with RESUME highlighted; every item works with arrows,
Enter and Escape only (no PlayStation-button knowledge); OPTIONS and its
screens, LOAD with a saved game, RESTART and MAIN MENU reach the same
results as the originals; the death-screen list continues, loads, restarts
and quits; taps register once at 60/120/180; savestates taken on the new
screens load safely; Vanilla unchanged; the user judges it on their display.

### D19I - In-game menu text dimmed

**Done (user-accepted 2026-10-19).** Implemented 2026-10-19. Cause confirmed: our pages were
drawn at the view composition, into the world's drawing chain, so the paused
world's darkening quad (`0x80025f28`, drawn in the chain after it) covered
them and nearer world polygons (Duke) were drawn over them. In gameplay they
are now drawn in the pause-dispatch tick, after the quad, where the original
draws its pause text; a final choice draws the page before acting, so RESUME
never shows an image without the list. The title menus still draw at the
composition. Measured (brightest tenth of the text pixels): pause list
135, 101, 42 -> 255, 187, 68; briefing 135, 95, 25 -> 255, 176, 34, the
original briefing's exact value; prompts, pause OPTIONS, settings, death
list and CONFIRM CONTINUE all at 255 red like the original; paused world
darkening unchanged. 120 Hz present sequences: no image without the text.
Executable
`f99b46632c62d1ce43a674b3a494c8246dc5513c0c1b2651d3692db12a557f9c`, note
[148](documentation/148-d19i-menu-brightness.md). The user judged it on
the real display.

**Opened 2026-10-19.** User at D19H acceptance: the text is dimmed and
needs some work to look right.

Research (2026-10-19, D19H screenshots at 16:9, 4x): the brightest tenth of
the text pixels averages RGB (133, 101, 58) on our pause list, death list,
briefing and the D19 pause OPTIONS, against (254, 190, 74) for the
original's pause text in the same scene and (252, 208, 107) for D19's title
OPTIONS. So the same text calls give full brightness on the title and half in
gameplay. Leading cause, to be confirmed: before the pause dispatch the main
loop calls `0x80025f28`, which sets up a full-screen quad (`0x800be4f8`) and
inserts it into the ordering table at depth 1 (`0x8002bc18`), the darkening
over the paused world. The original's pause text is drawn inside the
dispatch, after that quad. Ours is drawn at the composition hook
(`0x80026164`) earlier in the tick, so it ends up under the quad.
Experiments: draw the gameplay pages from the dispatch tick hook (after
`0x80025f28`, before the D17 capture, once per image), or put our text at the
original's ordering-table depth. Check the D17 redraws keep the result.

**Acceptance:** text on the pause list, death list, briefing, prompts and
pause OPTIONS and its settings screens matches the original pause text's
brightness and color (measured and judged on the real display); the paused
world stays darkened; title menus unchanged; Vanilla unchanged.

### D19J - Title main menu re-implemented

**Done (user-accepted 2026-10-19).** Implemented 2026-10-19. In Modernized, PRESS START
leads to our main menu in the original's look: ONE PLAYER, TWO PLAYER, LOAD
GAME, OPTIONS, QUIT GAME (QUIT GAME? YES / NO, NO first; YES closes the
program). CHOOSE DIFFICULTY LEVEL, TWO PLAYER OPTIONS and CHOOSE CHARACTER
are ours too, drawn with the originals' calls, text ids and positions on
state 12 with the free sub-screen 12, keeping their state in the originals'
variables. A new entry hook on the frontend tick (`0x80022324`) replaces
states 6-9 before their handlers draw. Starting a game hands the last page
to the original handler with one Cross press; it draws the same image and
starts the game itself. CHOOSE CHARACTER lets one keyboard choose for both
players (player 1, then player 2: the PC build has no second pad, so the
original could not get past it). LOAD GAME stays the original screen
(D19K). Idle timeout back to PRESS START kept. Framework fix found on the
way: a savestate admitted at an interrupt return inside a plugin's guest
call longjmped out of it and crashed the run; saves and loads now wait for
`psx_mod_host_call_end()`. Offscreen: every page, both game starts (same
stored results as the original handlers), LOAD with a save, OPTIONS, QUIT
GAME exit 0, idle, taps 23/23 and 31/31 through demo loads at 60/120/180,
no original-menu image, 12 saves / 4 loads on our pages, Vanilla original.
Executable `a0246cadbcdb5ee4719dc6e5b08bfa8a0945cf696e47dd22e4a1af27e6873a3d`,
[note 150](documentation/150-d19j-title-menu.md). Not verified: the user's
display; two player past its start. Seen in both builds: D19O.

**Opened 2026-10-19.** User request: replace the main menu completely with a
re-implementation, as done for OPTIONS and the in-game menu.

Scope: the frontend's PRESS START / main menu (ONE PLAYER, TWO PLAYER, LOAD
GAME, OPTIONS), CHOOSE DIFFICULTY LEVEL, the TWO PLAYER OPTIONS and CHOOSE
CHARACTER screens, drawn with the game's own text, sprite and sound calls
(notes 145 and 147) over the attract demo. Each choice runs the original
handler's own result: no handler draw for a frame, nothing host-drawn, and
the code-identity fallback to the originals.

Research (2026-10-19): the frontend tick `0x80022324` dispatches the state
`0x800d24e4` through table `0x800131b0` (13 states: 5 PRESS START over the
demo, 6 opening the menu, 7 main menu with cursor `0x800d24e6`, 8 ONE PLAYER
/ difficulty (`0x800c3d7c`), 9 CHOOSE CHARACTER (`0x800dd1b0`), 10 LOAD GAME,
12 OPTIONS with sub-screen `0x800d24d2`; handlers `0x80022394`-`0x80023240`).
D19 already owns state 12 through the hook at `0x800220f4`. The main menu
needs a free state or sub-state that the frontend leaves alone, and the
transitions (6 -> 7, the difficulty start into mode 1, two-player setup)
reproduced from the handlers, as D19H did for the pause menu. The attract
demo must keep running behind (D17T, D19C: it desyncs if the frontend ticks
faster). Escape, Enter and the wheel follow D19D.

**Acceptance:** every title choice works with arrows, Enter, Escape and the
wheel and reaches the same result as the original (one player at each
difficulty, two player, LOAD GAME, OPTIONS), plus D19M's QUIT GAME (QUIT
GAME? YES / NO, the same `SDL_QUIT` close); taps are never lost (D19E
numbers or better); no frame of the original screen shows between screens;
the attract demo is unchanged; Vanilla keeps the original; the user judges it.

### D19K - LOAD GAME from our savestate menu, inside the menus

**Done (user-accepted 2026-10-20).**
Executable `37966f924ec6348e1dfcb4a8ce17c5ad320c8b3535c40c4f8610a542abd2afe9` is the regression baseline. Follow-ups: D19Q (SAVE
GAME screen), D19R (startup card probe hang).

Implemented 2026-10-20; [note 169](documentation/169-d19k-load-game.md).
Design: layout A of the private D19K mockup canvas (the user chose A,
2026-10-20). LOAD GAME on the title, pause and death lists opens our LOAD
GAME page: the 12 savestate slots in the main menu's font (number and level
name; EMPTY and saves from another build grayed), opening on slot 01 (revision 2),
and beside it the chosen slot's thumbnail (a host image placed on the game
picture), era and save time. Enter asks LOAD THIS GAME? (thumbnail, SLOT NN -
LEVEL, and in game UNSAVED PROGRESS WILL BE LOST, revision 1); Enter loads
the slot as F7 does, Escape goes back (to the list on LOAD GAME). Defaults
taken for the open questions: details are LEVEL / ERA / SAVED only (no
difficulty, health or armor); memory card saves stay Vanilla's; the
statistics screen's SAVE GAME is left for D20. Framework: a thumbnail draw in
both present paths, and `boot_state_check_buffer` no longer reports every
slot compatible when the caller passes no reason buffer. Offscreen (private
cards and savestates, 120 Hz, 16:9 and the 4:3 title): pause, title and death
lists open the page and load (pause and death: level 0 from slot 03; title:
mode 1 level 0); an edited codegen hash shows CANNOT LOAD and Enter does
nothing; a body-damaged slot fails, keeps the game and shows THIS SAVE COULD
NOT BE LOADED; a fresh save shows its level name and is selected; keys behind
the LOAD GAME press are kept; Escape returns on LOAD GAME; Vanilla reaches the
original memory card LOAD. Python 160 OK (12 skipped), `ttk-input-test`,
`ttk-live-env-test`, `check_repo.py`; pristine pin plus the exported patch
reproduces all 47 framework files. Executable
`2856af4971e912b38805cf51e43fa949c65f197e721abbcf147a410cd31c9d46`. Not verified: the user's display,
real mouse capture after a load from the title, two-player.

**Work log (2026-10-20, revision 2, Needs playtest).** The user confirmed
everything works as intended and asked for slot 01 to be selected by default.
LOAD GAME now always opens on slot 01 (it opened on the newest save, slot 10
in the user's list). Offscreen: pause and title open on 01. Executable
`37966f924ec6348e1dfcb4a8ce17c5ad320c8b3535c40c4f8610a542abd2afe9`.

**Work log (2026-10-20, revision 1, Needs playtest).** The user
approved the loading-screen work; three asks: (1) the
date / time in Console steel TTK Medium Italic, (2) remove the startup memory
card checks from Modernized without losing real initialization, (3) a new
SAVE GAME backlog job (D19Q, below); plus, mid-turn, the in-game
warning that progress since the last save will be lost should also be Console steel (it looked dark).
- (1) The save time and the in-game warning are drawn by the host in the
  console's set (TTK Medium Italic, Console steel, navy drop shadow), one pixel
  of extra letter spacing, at 2x in a 960x720 composition of the 4:3 menu area
  (a third larger than the console's own size, so it reads beside the menu
  font). The warning is now UNSAVED PROGRESS WILL BE LOST (the long line was
  wider than the menu area at that size). Thumbnail and text are one host
  image (alpha-blended in GL). Without the font pack the guest text stays.
- (2) Investigation: frontend state 1 shows CHECKING MEMORY CARD and probes
  the card (`0x80082e6c`); state 2 shows CHECKING SAVE GAME FILE, reads the
  file (`0x80083490`) and unpacks the saved settings (`0x80083070`: GORE,
  STATUS BARS, GAME SPEED and pad layouts, which D19N keeps on the card);
  state 3 is the no card / not formatted / no free block message, left with
  CONTINUE for state 4 (PRESS START). In Modernized the card work runs
  unchanged, both CHECKING texts are not drawn (an entry hook on the text call
  `0x8008b454` points those two strings at their empty end, only from states 1
  and 2; hook added to `game.local.toml`, regenerated, codegen hash unchanged
  `0x8bab543c`), the original's tick waits before the probe and the read are
  skipped, and state 3 continues at once as its CONTINUE does. The title
  heading stays, as on PRESS START that follows. Cold boot with the private
  card: no CHECKING text, the settings unpack ran (`card_loads` 1), state 1 to
  PRESS START 2.4 s (state 1, the card probe, is about 1.8 s of black screen,
  the emulated card itself, as before). Blank (unformatted) card: no message,
  PRESS START 0.6 s after state 1; Vanilla shows the original NOT FORMATTED
  message with CONTINUE.
- Regression: pause, title and death loads; incompatible slot; tests (Python
  160 OK, `ttk-input-test`, `ttk-live-env-test`, `check_repo.py`); the pin plus
  the exported patch reproduces all 47 framework files. Executable
  `2856af4971e912b38805cf51e43fa949c65f197e721abbcf147a410cd31c9d46`.

**Opened 2026-10-19.** User request: access to our load game menu, more
integrated into this menu rather than a separate
screen. It is expected to replace the memory card based load game
entirely, which the user considers safe.

Scope: LOAD GAME on the title menu (D19J), the pause list and the death list
(D19H) opens a load screen in the same menu style that lists our savestates
(the D24B F7 slots: thumbnail, slot, level name, time), drawn as part of
these menus rather than as the separate F7 panel. Choosing a slot loads it
(the existing savestate path); Escape returns to the list on LOAD GAME.
In Modernized the memory-card LOAD GAME (`0x80086e8c`, frontend state 10,
pause screen 5, death prompt 3) is no longer offered.

Research (2026-10-19): all three LOAD GAME entries call the same original
handler `0x80086e8c` (from `0x80023200`, `0x800260e8` and `0x80086af0`).
Savestates already restore from any mode (F7, level select). To settle:
- how saving fits: the statistics screen's SAVE GAME still writes the memory
  card; whether it should write a savestate slot instead (see D20, save
  management);
- how existing memory-card saves stay reachable (keep them in Vanilla only,
  or an import);
- drawing the thumbnails inside the guest-drawn menu (host overlay or
  VRAM upload) without breaking the D17 redraws.
Never touch the player's own cards or savestates in testing.

**Acceptance:** LOAD GAME on the title, pause and death menus lists the
savestates in the menu style and loads the chosen one; empty and incompatible
slots are handled; the memory-card LOAD is gone from Modernized and still
works in Vanilla; the user judges it.

### D19L - Menus stay up while demo scenes load

**Done (user-accepted 2026-10-19 with D19O; implemented with D19O round 2, [note 155](documentation/155-d19o-menu-flashback.md#round-2-the-users-playtest-2026-10-19)).** User request: menus work seamlessly during load
screens between demos, like the Modernized menu; expected to follow
partly from D19J.

Research (D19E, note 143): when a demo scene ends behind an open title menu,
the frontend loads the next scene in sub-state `0x800d24e2`: in sub-state 0
(about 1.8 s) the load setup `0x8002334c` blocks in the CD load and only the
loading logo is drawn (no tick, no pad read, **the menu disappears**); in
sub-state 1 (about 6 s) the menu shows over the spinning logo but some ticks
are 10-45 fields apart. D19E made presses wait rather than vanish, but the
menu still vanishes for sub-state 0 and lags over the spinner. With our own
menus (D19J), the host can keep drawing the current screen from the
loading-logo hook (`0x80025554`, already used by D19) and handle navigation
there; only actions that change the guest state wait for the next tick.
Alternatives to measure: keep the current demo scene looping (or paused)
while a menu other than PRESS START is open, so no load happens.

**Acceptance:** with the title menu open across demo scene loads, the menu
never disappears, the cursor moves at the D19E menu rate during the load and
spinner, and choices made then act as soon as the guest can; the demo and its
timing are unchanged; Vanilla unchanged.

### D19M - QUIT GAME closes the program

**Done (user-accepted 2026-10-19).** Implemented 2026-10-19. QUIT GAME is the last item of
the pause list (after MAIN MENU) and of the death list (after QUIT, or GIVE
UP in the challenge stages). It asks QUIT GAME? with NO highlighted; NO and
Escape return to the item; YES pushes `SDL_QUIT`, the window close button's
own event, so the main loop runs its usual shutdown (exit 0) and run.py
folds in the confirmed settings. User choices 2026-10-19: the death list gets
QUIT GAME and keeps its QUIT (game over); the title main menu gets the item
in D19J's re-implementation, not as an interim patch on the original menu.
Evidence (offscreen, private profile/cards/savestates,
`recomp/analysis/d19m-quit`): pause YES exit 0 in 0.23 s, death YES exit 0
in 0.18 s, Escape and NO back on QUIT GAME, a setting confirmed in PC
CONTROLS kept in the profile after QUIT GAME; regressions MAIN MENU YES
(mode 3), challenge GIVE UP (statistics, then the game goes on), Vanilla
original pause. Executable
`de5a152192ba04979e408a436c5f5541f72c6c36aade7e96d4091c86a7937d43`,
[note 149](documentation/149-d19m-quit-game.md). Not verified: the real
window on the user's display. Remaining: the title main menu item (D19J:
accepted 2026-10-19).

**Opened 2026-10-19.** User request: a quit menu option that closes the
entire program. Today the only menu exits are MAIN MENU (pause list) and
QUIT on the death list, which goes to the original game over screen; closing
the program needs the window's close button (D19D made Escape never quit).

Scope:

- A QUIT GAME item at the end of the pause list (after MAIN MENU) and on the
  title main menu (in D19J's re-implementation, or as an interim item on the
  original main menu). Optionally on the death list: decide with the user
  (its QUIT already means "give up to game over").
- REALLY QUIT? style YES / NO prompt with NO highlighted, as the other
  destructive choices.
- YES runs the same clean shutdown as closing the window: confirmed settings
  written (D19 `DNTTK_MENU_SETTINGS_FILE`, folded in by run.py), audio and
  renderer shut down, no crash trace. Never touches saves or memory cards.
- Vanilla keeps the original menus (no item there unless the user asks).

**Acceptance:** from the pause list and the title main menu, QUIT GAME, YES
closes the program cleanly within a moment (exit code 0, settings kept), NO
and Escape return to the item; the death list as decided; Vanilla unchanged.

### D19N - One OPTIONS screen; the rest under ADVANCED

**Done (user-accepted 2026-10-20).** Layout A built as approved: OPTIONS is
SOUND (original), CONTROLS, DISPLAY, GAMEPLAY and ADVANCED (one list under
amber headings). AUTO AIM (profile, default OFF; ADVANCED > ORIGINAL GAME
beside RED DOT) replaces AIM ASSIST and is written into the game; GORE, STATUS BARS and GAME SPEED are the original's
values in game memory (card as before); the original CONTROLLER is gone from
Modernized, which forces the default pad layout; DISPLAY row is WINDOW;
dependent rows are dimmed with what they need. A card copy keeps Vanilla's
AUTO AIM and pad layout in saves made in Modernized. Two hooks regenerated
(`0x80082F64`, `0x80089920`). Executable
`6b7f5415dd0f18044358548e80661ca8aa91606a44ea8b1ad4e1417a40cd7a33`,
[note 166](documentation/166-d19n-options-layout.md). Opened 2026-10-19. User request: consolidate some of the existing vanilla
menus into the Modernized menu (likely unnecessary
or conflicting crossovers), so the result is no longer called the Modernized
menu but an options screen, with everything else
under advanced.

Current OPTIONS (D19, note 145): the original SOUND, CONTROLLER and GAME
SETTINGS screens, then our PC CONTROLS, DISPLAY and MODERNIZED.

Research (2026-10-19, first pass):

- GAME SETTINGS (original): AUTO AIM, GORE, STATUS BARS, GAME SPEED slider.
  AUTO AIM overlaps MODERNIZED WEAPON AIM / AIM ASSIST / RED DOT (D07B-D07D):
  with view aim, the original auto aim and our AIM ASSIST ORIGINAL LOCK may
  fight or mean the same thing. STATUS BARS overlaps our HUD work (D08A
  boxes). GAME SPEED is the original's own speed setting, unrelated to CPU
  SPEED or FRAME RATE but easy to confuse with them.
- CONTROLLER (original): CONFIGURE CONTROLLER assigns PlayStation buttons;
  with PC CONTROLS and the key bindings planned in D19G, two places set
  controls. Keep the original only for gamepads (D09) or fold it into one
  CONTROLS screen.
- SOUND (original): volumes; D21 plans more sound settings. No conflict found
  yet.
- MODERNIZED mixes everyday choices (CAMERA, VIEW, CROSSHAIR) with
  per-feature original/modern switches (JUMP WALLS, LANDING, DYNAMITE,
  STEROIDS, JETPACK). DISPLAY mixes everyday choices (RESOLUTION, DISPLAY,
  WIDESCREEN, FRAME RATE) with technical ones (CPU SPEED, CPU TIMING,
  GEOMETRY, TEXTURES, RENDERER).
- Write-back paths differ: the original screens store into game RAM (and the
  memory card's settings), ours into the profile. Merged rows must keep one
  source of truth.

Scope:

- Before implementation: a full table of every setting (original and ours),
  what it controls, overlaps and conflicts, and a proposed layout, published
  as a design artifact for the user to choose from. Likely shape: OPTIONS
  (SOUND, CONTROLS, DISPLAY, GAMEPLAY with the everyday rows) and ADVANCED
  (per-feature original/modern switches, renderer and CPU rows, PROFILE).
  "MODERNIZED" no longer appears as a screen name.
- Conflicting settings resolved (one row, or one disabled by the other with a
  description saying why), never two rows silently fighting.
- Same menu style and keys as D19; title and pause OPTIONS both.

Design for review (2026-10-20): private artifact
https://claude.ai/artifact/4a4rvMENnieMK9VGNX4Uzr (no retail assets). It lists
all 39 settings, three layouts (A: SOUND / CONTROLS / DISPLAY / GAMEPLAY /
ADVANCED list, recommended; B: ADVANCED as four screens; C: minimal
reshuffle), conflicts C1-C7 and five decisions. New findings: the original
SOUND is SOUND EFFECTS / MUSIC / SPEECH sliders plus MODE; AIM ASSIST
ORIGINAL LOCK only works with the original AUTO AIM on (note 24); Modernized
keyboard play sends fixed PS1 buttons, so a changed CONFIGURE CONTROLLER
layout probably breaks it (code reading, not tested); STATUS BARS vs our HUD
boxes and GAME SPEED's exact effect still need checking in game.

**Acceptance:** the user approves the layout; every setting from the old
screens is reachable or deliberately removed (listed in the note); no two
rows control the same thing; values persist as before (profile and the
original's settings); Vanilla keeps the original OPTIONS.

Work log 2026-10-20 (build): user choices from the design page: 1a layout
A, 2a AUTO AIM in the profile default OFF (card value overridden), 3a
CONFIGURE CONTROLLER removed and the default layout forced, 4a GAME SPEED in
ADVANCED > ORIGINAL GAME, 5a WINDOW. Decoded GAME SETTINGS (word `0x800c3f9c`:
bit 0 AUTO AIM, bits 1-2 GORE, bit 3 STATUS BARS, bit 4 vibration; GAME SPEED
`0x800c3fa0` applied by `0x80089920` to Duke `0x800c3c80` and enemies
`0x800c3d14`), the pad layouts (`0x800d1b60`, default `0x800bda7c`) and the
card pack / unpack (`0x80082f64` / `0x80083070`). STATUS BARS already hides
our HUD boxes (they hook the status bar call the game skips). The gray CLUT
row drew boxes, so dimmed rows lower the glyph modulation instead. Offscreen
(`recomp/analysis/d19n-options`): every screen, SOUND round trip (title and
pause), ADVANCED scroll and headings, dimmed RED DOT / WEAPON AIM, GAME SPEED
40 (Duke 4530, enemies 5280), GORE NONE + STATUS BARS OFF + AUTO AIM ON (no
HUD after resume, profile `original-lock`), statistics SAVE (card gets AUTO
AIM ON, play restored to OFF), death-screen LOAD of it (card copy ON kept),
`--vanilla` untouched. Python 158 OK (12 skipped), `ttk-input-test`,
`ttk-live-env-test`. Not verified: AUTO AIM ON in play, GAME SPEED feel, a
Vanilla pad layout round trip end to end; the user's look on the real display.

Work log 2026-10-20 (review pass): user found the title CONTROLS screen blank
and ADVANCED vanishing at GAME SPEED (title only, at 120). Cause: slider
objects in framework GPU-DMA memory, outside the D17 frontend replay's copy;
now the original SOUND screen's slider objects in guest RAM. Slider rows take
two places in long lists (GAME SPEED no longer overlaps ORIGINAL GAME). AUTO
AIM moved to ADVANCED > ORIGINAL GAME beside RED DOT. USE ITEM is Enter only
(default Unbound; profile schema 36 clears the old U). User note: Duke 3D's U
toggles mouse aiming; keep U free until a closer EDuke32-like use is chosen.
Offscreen at 120 (title and pause) and tests pass; note 166.

### D19O - Frontend redraws flash back to the previous menu image

**Done (user-accepted 2026-10-19; opened 2026-10-19, found in D19J).** On the title, after a menu
change the screen shows the new image, then the previous real image again
for up to one guest image, then the new one. Measured at 120 Hz offscreen
(`recomp/analysis/d19j-title`, note 150): PRESS START -> main menu shows the
menu for 6-7 presents, PRESS START again for 13, then the menu, in the
original menus (`DNTTK_GAME_MENU=off`) and in D19J alike. A cursor move on
the original main menu: the new highlight, then the old one for 13 presents;
on D19J's menu one present. Likely cause, to be confirmed: the D19C
newest-image redraws (`frame_replay.cpp`) present the newer captured image
before the older image's real present.

**Acceptance:** after a menu change no present shows the older image again
(present sequences at 60/120/180 over the demo and the loading spinner);
menu latency no worse than D19E; the attract demo's motion unchanged;
Vanilla unchanged.

**Implemented 2026-10-19 ([note 155](documentation/155-d19o-menu-flashback.md)).**
Cause: the flash follows a replay timeline reset, not every menu change. D19J
measured it straight after the 0.8 s stall its own back-to-back dumps cause;
steady play is clean. A reset happens after a host stall and at every switch
between demo and loading-logo images. It dropped every image, so for about
100 ms the presenter showed the real image, which shows a menu change one to
two guest images after the D19C/D19E redraws (a cursor move 22 presents
later). `frame_replay.cpp` now redraws the newest menu image on its own until
a pair exists and keeps the last redraw across such a reset (mode 0 only;
`DNTTK_MENU_ALONE=off` restores the old fallback; `plugin.frontend.kept` /
`.alone`). Framework diagnostic: `replay_dump <base>-seq96` (96 presents, one
sequence, no stall inside it). Evidence (executable `22671989...5161`): SIGSTOP
stalls at the menu change, 8 runs at 120/180 on both menus, no flash and no real
image (off: 6 of 6 flash); dump-stall method 0 vs 13 presents; demo scene load
switches 0-3 real presents outside the hidden-menu load (off: 9-34); steady
PRESS START and cursor moves clean at 120/180 (60 has no redraws); latency
106 ms mean press to screen (off 112, D19E 110); 118-120 / 178-179 distinct
presents a second; gameplay and Vanilla unchanged; tests pass. Not verified:
the user's display.

**Round 2 2026-10-19 (user playtest: judder at scene changes and loading
screens; held Down stops when the demo scene changes).** Measured on D19J's
menu: at the blocking load -> logo and logo -> demo hand-overs the guest
builds an image twice and our menu drew only the first pass (menu gone 12-13
and 24 presents); the logo paused more than 15 fields there and the real
image came back; held keys did nothing for the 1.9 s blocking load (no pad
read) and then ran several items at once. Fixed in `game_menu.cpp` (draw per
call site; keys read and title moves run at the load loop; repeat goes on
from now), `pc_input.cpp` (`input_menu_poll`) and `frame_replay.cpp`
(`menu_hold`). This is also D19L's acceptance (menu never disappears, cursor
moves during the load, choices act at the next tick, load timing unchanged);
recorded there. Executable `114a7753...38b2`; a permanent held-key stop did
not reproduce (X11 auto-repeat on Xvfb, 5 minutes from a cold boot). Not
verified: the user's display.

### D19P - Death screen: QUIT TO MENU and QUIT GAME

**Done (user-accepted 2026-10-19).** The death list reads CONTINUE, LOAD GAME,
RESTART LEVEL, QUIT TO MENU, QUIT GAME. QUIT TO MENU asks QUIT TO MENU? (NO
highlighted); YES goes through the game over screen to the title (user
choice). MAIN MENU, GIVE UP and QUIT GAME unchanged (user choice). Found
while testing and fixed: a D19 identity guard covered the selected item
`0x800c3f94`, so a session whose first menu use came with an item selected
kept the original menus. Evidence: level 0 (slot 8 and a fresh death) full
flow to the title; level 1 shows the new list after the guard fix.
Executable `959bc0d76db2f1af64b666e84a9a57046394cea10ac36305877f3bfc9594fa63`,
[note 153](documentation/153-d19p-quit-to-menu.md). Not verified: YES in
level 1 and in first person (harness keys), the user's playtest.

**Opened. User request, 2026-10-19:** the death screen has QUIT and
QUIT GAME; rename QUIT to QUIT TO MENU beside QUIT GAME.

The death list (D19H, D19M) reads CONTINUE, LOAD GAME, RESTART LEVEL, QUIT,
QUIT GAME. QUIT keeps the original's meaning (give up: the game over screen,
then the title; user choice for D19M), but beside QUIT GAME the two read as
the same action. Rename it **QUIT TO MENU**, in the TTK menu font, and make
the action match the name: decide with the user whether it still passes
through the original game over screen or goes straight to the title main
menu (as the pause list's MAIN MENU does), and whether it asks YES / NO like
MAIN MENU and QUIT GAME. The challenge stages' GIVE UP and the pause list's
MAIN MENU stay as they are unless the user asks; consider one consistent
wording across both lists.

**Acceptance:** the death list shows QUIT TO MENU and QUIT GAME; QUIT TO MENU
reaches the title menu (with or without the game over screen, as agreed) from
first and third person, in at least two levels; QUIT GAME still closes the
program; Vanilla keeps the original death screen; the user confirms.

### D19Q - SAVE GAME screen to match LOAD GAME

**Done (user-accepted 2026-10-20),
[note 171](documentation/171-d19q-save-game.md).** SAVE GAME on the
pause list (beside LOAD GAME) opens LOAD GAME's page with every slot open: an
empty slot saves at once, a used one asks OVERWRITE THIS SAVE? (NO first);
SAVED TO SLOT NN or THE GAME COULD NOT BE SAVED (slot unchanged: the framework
now writes slots atomically). The thumbnail is the game when the pause opened,
not the menu; LOAD GAME on such a save resumes play at once. Also fixed: the
menu identity guard no longer covers GAME SETTINGS' card-restored values (an
early F7 load could disable every modern menu). Executable
`15e3d7b2c761613f7f3999d107b0ae251fc333ad5322d85bf377f44daffe999b`.

**Opened 2026-10-20.** User request: there is a Load Game option but
no corresponding Save Game option; add a Save Game screen that
matches the new Load Game interface, so the two form a coherent
pair that feels like one
system. Depends on D19K (its page, slot list, host image and steel text are
the design and code to reuse). Not implemented yet.

Intended behavior (Modernized; Vanilla keeps the original saves):
- SAVE GAME in an appropriate menu place (candidates: the pause list beside
  LOAD GAME; the statistics screen's SAVE GAME between levels, which today
  writes the memory card).
- A SAVE GAME page in D19K's layout, fonts, highlighting and keys: the 12
  slots with level name, thumbnail, era and save time; empty slots offered
  as NEW SAVE (or similar).
- Enter on an empty slot saves; on an occupied slot asks OVERWRITE SLOT NN?
  (NO first, as the other destructive prompts). Escape goes back to the list it
  came from on SAVE GAME.
- Clear feedback: SAVED (slot, level) on success; a visible failure on a
  refused or failed save, the slot unchanged.

Existing systems to reuse (investigated 2026-10-20 during D19K):
- Framework savestates: `savestate_request_save(slot)` staged for the next
  safe point, `savestate_pending()`, `savestate_take_save_failed()`,
  `savestate_status_json()` (generation, last_ok), the slot thumbnail
  captured after a successful save, `savestate_slot_compatible()` (fixed in
  D19K to answer without a reason buffer). Saves already wait while a plugin
  guest call is open (D19J).
- `ttk_savestate_saved()` (D24B) writes the level sidecar after a successful
  save, gameplay only.
- D19K's slot reading, list drawing, host overlay (`ttk_menu_thumb_image`)
  and Console steel text.
- The original memory card SAVE GAME (statistics screen) and the D19N card
  settings pack (`0x80082f64`), which must stay intact for Vanilla.

Questions to settle first:
- What state a save from the pause menu should hold: the paused state with
  our list open (a load then reopens the pause list, as F7 saves taken there
  do today) or the moment before pausing, resuming straight into play.
- The thumbnail: the framework captures the presented image after the save,
  which on a menu page is the menu (D19K's test slot 12 shows the death list).
  It likely needs the last gameplay image from before the menu opened.
- Whether the statistics screen's SAVE GAME becomes ours in Modernized, and how
  that relates to D20 (save management, quick saves) and the memory card's
  settings, which still load at startup (D19K).
- Saving where the original cannot (cutscenes, loads, two-player): which
  states are refused, and how the page says so.
- Failed writes (disk full, permissions) and a slot saved by another build:
  overwrite allowed after the prompt, with what wording.

**Acceptance:** SAVE GAME opens a page that reads as LOAD GAME's pair; saving to
an empty slot and overwriting (after its prompt) both produce a slot that
LOAD GAME lists with the right level name, a gameplay thumbnail and time, and
that loads back to the saved moment; a refused or failed save says so and
leaves the slot unchanged; Escape backs out without saving; Vanilla saves
unchanged; the player's own cards and savestates are never used in testing;
the user judges it.

### D19Q1 - SAVE GAME thumbnail shows the save screen

**Done (user-accepted 2026-10-20).** Cause found and fixed in the framework:
`savestate_grab_thumb` read CPU VRAM without a sync. The OpenGL renderer
presents from its own framebuffer, and CPU VRAM only catches up on a readback.
A savestate write does one, so the picture kept at pause entry was the image
at the **previous save**: after one SAVE GAME, the next one got that save's
OVERWRITE THIS SAVE? page. First person was not the cause. Fix: the grab
syncs first (`gl_renderer_sync_cpu` / `vk_renderer_sync_cpu`, skipped on
depth24 scanout, as screenshots do). F7 saves and the rewind thumbnails share
`gpu_display_pixel_argb`. F7's capture follows the save's readback and was
already correct; rewind (`psx_rewind.c capture_thumb`) is unchanged.

Evidence (offscreen, OpenGL, 4x, 16:9, 120 Hz, private profile and
savestates `recomp/analysis/d19k-load/cards-q1`, `k.py`; local). Executable
`92178369fc5153178009edf801bd5c07299fee5d6d9bab927ea6ca2b6fc3e043`:
- Two SAVE GAME saves in one session (slot 01, resume, move, slot 02):
  without the fix, slot 02's picture was slot 01's OVERWRITE THIS SAVE? page
  with YES highlighted, the player's report reproduced. With the fix, slot 02
  shows the new position with no menu text.
- First person (captured play, eye view): the picture is the eye view, no
  menu.
- Overwrite after LOAD GAME (play resumed, then pause, then save): fresh
  picture of play.
- Vanilla F7 save: picture of play; Vanilla play is unchanged (no gameplay
  code touched).
- Python 160 OK (2 skipped), `ttk-input-test`, `ttk-live-env-test`. A
  pristine pinned framework plus the exported patch reproduces all 48
  modified framework files. No hashed header touched.

Remaining: the user's judgment in their own game. A save after an F7 load
into the pause menu still has no picture of play (note 171 limits). The
player's existing slot 1 keeps its old picture until it is saved again.

**Opened 2026-10-20 (brief research).** The user reported that saving
from the new save screen stored a preview screenshot
containing the save screen's own text (the overwrite prompt), seen
in slot 1, the player's
real game.

Evidence (read only; the player's files untouched): player UI slot 1
(`saves/local-play/openbios/state_800AB6FC_slot00.*`, level 3 GOLD AND GUNS,
sidecar `level 3` / `resume 1`) has as its thumbnail SAVE GAME's
OVERWRITE THIS SAVE? page (SLOT 01 - GOLD AND GUNS, YES highlighted, prompts)
over a darkened third-person view of Duke. Local copies:
`recomp/analysis/d19q1-thumb/`.

Brief findings:
- `resume 1` proves `ttk::game_menu_saved` ran for SAVE GAME's own save, but
  the picture kept at pause entry was not written over the framework's
  capture: `savestate_write_thumb` was skipped (`pause_thumb_ok` false, or
  one of `owned` / paused / `pause_screen == ours_sub` false at that moment)
  or failed, or the kept picture was itself a menu image.
- The D19Q tests that passed were all in third person. With the player's
  profile in **first person**, the pause screen draws the world from a
  third-person camera (Duke visible behind the list,
  `first-person-pause.png`), which is what the slot 1 picture shows under the
  prompt. So in first person the image grabbed at pause entry
  (`sub == pause_top`) may already be a pause image, or the grab is skipped on
  that path. Not yet run: SAVE GAME end to end in first person (the
  harness's captured-input mode did not move the menu cursor; drive it
  uncaptured after switching view, or through the debug pad).
- Other paths that leave no picture of play by design: a save after an F7
  load into the pause menu (note 171 limits).

Direction: take the picture of play from the last gameplay presentation
before the pause (first and third person), not from whatever the guest
displays at pause entry; never fall back to a capture of our own pages (a
plain darkened world without the menu text would be the minimum).

**Acceptance:** SAVE GAME in first and third person, new and overwritten
slots, from a fresh pause and after a LOAD GAME, always stores a picture of
play with no menu text; LOAD GAME and F7 show it; Vanilla unchanged; the
user judges it.

### D19Q2 - Saves restore paused

**Todo (2026-10-22), user-requested investigation.** During D17M intake, the current UI slot 10 restored to the pause menu through the debug savestate loader. The user reports saves while paused have occurred more than once and suspects a small regression. Do not assume the diagnostic load path proves a player LOAD GAME regression.

**Acceptance:** use private save/card copies to compare SAVE GAME, quicksave and relevant legacy/debug save/load paths from gameplay and menus. Establish which paths preserve or clear pause and menu state; verify intended player loads resume reliably with working controls and mouse capture. Preserve deliberate pause behavior and Vanilla; no player saves/cards modified. Record reproduction evidence and fix only a confirmed regression. Deferred until selected; D17M remains the active job.

### D19Q3 - Every Modernized gameplay load resumes immediately

Status: Done (user-confirmed 2026-10-26). [Note 256](documentation/256-d19q3-always-resume.md). User reports slot 9 remains paused after D37A and explicitly
requests that games never start paused (2026-10-26). This supersedes D19Q2's
intentional pause preservation in Modernized loads. Use the successful load
generation, independent of sidecar and load route, to resume living gameplay
through the existing guarded native sound/music and pause-reset path. Preserve
normal later Escape pauses, death/statistics screens and Vanilla behavior.
Test slot 9, repeat loads, LOAD GAME/quickload/F7-equivalent debug loads,
metadata-free paused saves, already-running saves and ordinary pause/resume.
No automatic acceptance closeout, commit or push.

### D19Q4 - Intermittent UI flashes on load

**Status: Done (user-accepted 2026-10-27).**

Both symptoms reproduced and fixed in the candidate. Private 60/120 FPS load-route
checks, inventory/controls and D37A regressions pass. [Note 279](documentation/279-d19q4-load-ui-flashes.md)
records causes, evidence and limits. User accepted and authorized closeout, commit
and push.

User report, 2026-10-26: sometimes text resembling the save screen's overwrite prompt
(exact wording unconfirmed) briefly blinks on screen while loading.
Sometimes the inventory selector operated with [ / ] also appears upon loading.
Record these as two symptoms of load-time UI presentation; a shared cause is not
established. No particular slot, load route, timing or reproduction frequency has
yet been established. Do not assume a save was overwritten or inventory changed.

When explicitly selected, reproduce using private settings/cards and save copies;
compare LOAD GAME, quickload and F7, including paused/running and repeated loads.
Trace menu confirmation rendering, input edges and inventory-overlay lifetime
across the load boundary. Preserve D19Q3's immediate resume and D37A's animation
recovery. Acceptance: neither unrelated overwrite text nor the inventory selector
flashes on load; deliberate overwrite confirmations and [ / ] inventory selection
still work, with ordinary pause/resume and Vanilla preserved.

The original intake did not authorize implementation. User selected D19Q4 on
2026-10-27; candidate work is recorded above.

### D19R - Startup card probe hang

**Done (2026-10-20; the user delegated testing and closeout), [note 170](documentation/170-d19r-card-wait.md).**
The card probe and file read (states 1 and 2) now run their VBlanks unpaced
with the framework idle skip on for that window only (new mod API
`psx_mod_request_unpaced`): 1.5 s + 0.4 s of black became about 0.24 s, the
same guest fields, saved settings still loaded; blank and fresh cards continue;
Vanilla unchanged (paced, texts shown). Executable
`2fb1bd3cc0e8ee78fd94c41da6c66c39a5fe7d5ff4eddd813e321bc2f2833408`.

**Opened 2026-10-20.** The user reported after D19K that where the
checking memory card message used to be, startup now hangs briefly
with nothing shown, and asked whether that hang can be removed
entirely. Depends on D19K (which hid the CHECKING texts and skipped the
original's waits, but kept the card work).

Research (2026-10-20, `recomp/analysis/d19k-load/hang.py`, local; cold boot
offscreen, Modernized, private card with a save):
- The pause is frontend state 1's card probe `0x80082e6c(0,1)`: card status
  `0x80020b44` (via `0x80020a74`), the card check `0x80020d78`, then the
  directory listing `0x80021754` and a name compare per file (`0x800bb73c`)
  for the game's save. Settings are read afterwards in state 2 (`0x80083490`,
  then `0x80083070`), which is short.
- State 1 lasted 1.5 s (90 fields). Sampled guest PCs were almost all in
  kernel RAM `0x354c` / `0x3530` (the BIOS card routines waiting), with the SIO
  registers (`0x1F801040`...) in hand. The game's main loop is blocked inside
  the probe, so no image is presented: the screen stays black.
- The raw transfer is not the cost: a directory read is about 2 KB, roughly
  70 ms at the framework's card byte timing (`SIO_BAUD_CYCLES_DEFAULT` 1088,
  `sio.c`). The BIOS card driver appears to advance about once per VBlank
  (90 fields for the probe), so the wait is paced by frames, not bytes.
- Not yet measured: which BIOS card call takes the fields (fntrace on the
  `0x80020b44`, `0x80020d78`, `0x80021754` calls), and whether Vanilla takes
  the same time (it should: same code; the text was simply on screen then).

Options to evaluate (no change made yet):
- Run the emulation unpaced while the guest waits in the BIOS card driver at
  startup and nothing new is presented (a general "fast card wait", like the
  CD-ROM acceleration after savestate loads); game logic unchanged, the wait
  takes a fraction of a second.
- Keep the last presented image (the title backdrop) up during the wait
  instead of black, so the pause reads as part of the title appearing.
- Move the probe off the critical path: start PRESS START at once and run the
  card probe and settings read later (risky: the original orders them; the
  settings must be in place before play).
- Read the settings block from the card file on the host and skip the probe
  (an HLE of the game's own check; least faithful, last resort).

**Acceptance:** after the intro movies (or Escape) Modernized goes to the title
with no visible hang or black gap from the card check; the saved settings
(GORE, STATUS BARS, GAME SPEED, pad layouts) still load from the card; a blank
or missing card still continues; memory card saving in Vanilla and the
statistics screen are unaffected; Vanilla startup unchanged; the user judges it.

### D19S - Delete saves from the LOAD GAME screen

**Done (user-accepted 2026-10-21), [note 175](documentation/175-d19s-delete-saves.md).**
Delete on a used slot of LOAD GAME (title, pause, death) or SAVE GAME asks
DELETE SAVED GAME: with the slot's name in quotes, in Console steel lettering
(user request), under its picture, YES / NO with NO first. YES removes that
slot's file, thumbnail and level sidecar through new framework call
`savestate_delete_slot`; the list shows EMPTY at once and says DELETED SLOT
NN, or SLOT NN COULD NOT BE DELETED with the slot intact. Delete is a fixed
menu key (like Enter / Escape), not a KEY BINDINGS row, and has no prompt in
the bottom bar yet (D19F). Executable
`64e051548f31702e0509e9d9cb0131ef749e438c345ab2ca50ea4ee51a4d5974`.
Offscreen tests on private savestate copies passed (note 175). Follow-up:
D19T (real double quotes in the menu font).

**Opened 2026-10-21.** User request: saves can be deleted from the LOAD GAME screen;
with modern keyboard controls, Delete on a save
opens a DELETE SAVED GAME: prompt with the save's name. Depends on D19K (the LOAD GAME page and slot list) and
D19Q (its prompts, atomic slot writes and SAVED / failure messages).

Intended behavior (Modernized; Vanilla keeps the original memory card saves):
- On LOAD GAME's page (title, pause and death lists), Delete on a used slot
  opens a prompt in the page's style, two lines:
  `DELETE SAVED GAME:` then the save's name in quotes, e.g.
  `"SLOT 03 - <LEVEL NAME>"` (the name as the list shows it; slots have no
  player-given names today).
- YES / NO with NO first, as OVERWRITE THIS SAVE? and the other destructive
  prompts. Enter on YES deletes; Escape or NO goes back to the list with the
  same slot selected.
- After a delete the slot shows EMPTY at once (thumbnail, era and save time
  cleared); a short DELETED confirmation, or a visible failure with the slot
  unchanged if the files cannot be removed.
- Delete on an EMPTY slot does nothing. Grayed saves from another build can
  be deleted (they cannot be loaded, so this is how to clear them).
- Decide during the job whether SAVE GAME's page (D19Q) offers the same key,
  and whether the Delete key should be rebindable in KEY BINDINGS (MENU) and
  shown as a prompt (ties to D19F).
- Removes only the chosen slot's savestate files (and its thumbnail) through
  the framework's slot API, never memory cards or other slots. Rewind and F7
  saves keep working.

**Acceptance:** Delete on a used slot shows the two-line prompt with the
right name; NO / Escape changes nothing; YES empties exactly that slot, the
list updates, LOAD GAME and SAVE GAME stay correct afterwards and across a
restart; failure is reported; title, pause and death lists all work; tested
on private copies of savestates only; Vanilla unchanged; the user confirms.

### D19T - Real double quote marks in the menu font

**Done (user-accepted 2026-10-21), [note 176](documentation/176-d19t-menu-double-quotes.md).**
Any `"` in a Modernized menu string now draws as a real double quote in both
menu sizes: two of the font's own apostrophes, closing as they are, opening
turned half round (texture flipped on both axes), alternating open / close.
Widths and alignment count the quotes. Offscreen checks passed in both
sizes. First playtest: the steel name line on DELETE SAVED GAME: still showed
the fallback quotes; the font pack (Big / Medium Italic) now has the same
quotes, alternating, and that line shows them. Identity guard passes,
Vanilla boots, tests pass. Executable
`52f5f1a3ae67040f6e9d52d544ba914e7115c1e38985a23ce066937c22aea29c`.

**Opened 2026-10-21.** The user, accepting D19S, asked for a
backlog job for real opening and closing double quotes in this font. The game's menu
text call (glyph call `0x8008b210`, `font_small` / `font_menu` in
`game_menu.cpp`) has no double-quote glyph: `"` comes out as a single quote
mark (seen in D19S's DELETE SAVED GAME: prompt before its name line moved to
Console steel, which has real quotes).

Intended behavior (Modernized; Vanilla unchanged):
- Opening and closing double quotes in the menu font,
  drawn in the disc font's own style (gold, outline, size and spacing of its
  apostrophe and letters), for both the small and the large menu sizes.
- Usable by every Modernized menu string that wants quotes; nothing in the
  original's own text changes.
- Find first how the glyph table maps characters (D19 glyph tables from
  `0x800c3f38`, the identity guard in `game_menu.cpp`) and whether a new
  glyph can come from the existing font pack / host overlay path or needs
  pixels added to the font texture page in VRAM.

**Acceptance:** a test string with " and " in both menu sizes shows real
double quotes that match the font; no other glyph changes; menu identity
guard still passes; Vanilla unchanged; the user judges it.

### D19T1 - No quotes around the name on DELETE SAVED GAME:

**Done (user-accepted 2026-10-21).**
Opened 2026-10-21. User request (ad hoc): on the LOAD GAME menu, remove
the quotes around the name when deleting a slot; with the glyphs
seen in place, it looks cleaner without them.

Implementation: `draw_delete_ask` in `recomp/src/ttk/game_menu.cpp` builds the
name line as `SLOT nn - <name>` (or `SLOT nn`) with no surrounding `"`, in
both the Console steel path and the menu-font fallback. The D19T quote glyphs
(menu font and font pack) are untouched and remain available to any string
that contains `"`. Same prompt on SAVE GAME's Delete. Incremental build links;
not launched (one-string change). Executable
`95c420cfcfe6e4e25945f29405a14890f0892bb1f4096dc93c012f49c748db19`.

**Acceptance:** Delete on a used LOAD GAME / SAVE GAME slot shows DELETE SAVED
GAME: with the name line unquoted; nothing else changes; the user judges it.

### D19U - Live minus/plus status-bar controls

**Status: Done (user-accepted; closeout authorized 2026-10-28).**

User request, 2026-10-26: Duke3D-style live HUD adjustment using `-` and `+`.
Initial implementation: `-` hides the status bars, exactly equivalent to the current
STATUS BARS OFF setting; `+` restores them, equivalent to STATUS BARS ON. Apply
immediately during Modernized gameplay without opening a menu or restarting.
This is status-bar visibility, not shrinking the rendered game viewport.

When selected, integrate with the existing action/binding system and status-bar
setting so menu and keyboard state agree. Inspect number-row minus/plus/equal and
keypad handling and existing conflicts before finalizing bindings. Keep these
shortcuts out of console/text entry, binding capture and menu navigation. Preserve
crosshair, aiming and unrelated HUD behavior according to existing STATUS BARS
semantics, rather than hiding additional elements arbitrarily. Vanilla unchanged.

Acceptance for this initial job: live hide/show through `-`/`+`, identical to the
existing OFF/ON behavior; repeat presses at either endpoint are harmless; menu
state remains synchronized; pause/load/level transitions do not introduce a
conflicting HUD state. Document implemented bindings and verify user playtest.
D19U can complete independently of the later D19U1 borderless enhancement.

### D19U1 - Borderless status bars and three-level HUD selection

**Status: Done (user-accepted; closeout authorized 2026-10-28, following D19U foundation).**

User request: add a clean borderless intermediate presentation that removes all
status-bar borders while retaining their useful contents. Once implemented, the
ordered HUD levels are:

| Level | Presentation |
| --- | --- |
| Full | Current status bars with their borders |
| Borderless | Status-bar contents retained, all their borders removed |
| Hidden | Existing STATUS BARS OFF behavior |

`-` moves Full -> Borderless -> Hidden. `+` reverses that sequence:
Hidden -> Borderless -> Full. Clamp at the endpoints, without wrapping. Thus the
first minus press from Full removes only the borders, and the second hides the
bars. This adds an intermediate state to D19U's initial two-state behavior.

When selected, inventory the native and modern status-bar components, distinguish
borders from contents, and establish consistent borderless presentation. Keep
values/icons readable and aligned at supported window sizes and aspect ratios;
use D08A22's completed fitted-picture scaling work as a reference and coordinate
with D07G where relevant. Preserve the existing Full and Hidden appearances.
Expose/synchronize the three levels through the settings and binding behavior
established by D19U, with coherent save/load and level-transition behavior.

Acceptance: both directions step immediately through exactly these three levels;
Borderless retains status information with no status-bar borders; Full and Hidden
match existing behavior; no stale frames, accidental text-entry shortcuts or
Vanilla changes. Visual review and gameplay acceptance required.

No investigation, source changes, build or launch for either job until selected.

### D19U2 - Borderless HUD: no black squares behind icons

**Status: Done (user-accepted 2026-11-01; [note 350](documentation/350-d19u2-borderless-icons.md)). Dependencies: D19U1.** In Borderless (D19U1, `-` from Full)
the box borders are removed (`widescreen.inc` zero-width box record
`0x800c44a4`), but icons such as the health cross and the jetpack gadget icon
still sit on an opaque black square; the ammo icon has none (offscreen
check, fixture slot 10, `recomp/analysis/d17ar3p4/hud-b-crop.png`). The
[ / ] switcher already draws the jetpack, Bio Mask and night-vision icons
with transparent backgrounds, so suitable art is likely available. Inventory
every Borderless element (native and our own boxes: health, armor, ammo,
gadget, power-up and steroids countdowns, challenge item), find whether each
square comes from the icon cell (CLUT color 0 opaque, a filled cell) or a
separate fill, and draw the contents without it, reusing switcher art where
the native art has no transparent version. Full and Hidden unchanged; Vanilla
unchanged. Visual review at the player's window sizes.

**2026-11-01 implementation (Needs playtest; note 350).** The squares are in
the icon cells: each native HUD icon's background is an opaque black palette
entry (`0x8000`); the ammo strip's is transparent and the air icon is a full
water tile. In Borderless the cross, armor, jetpack, Bio Mask, goggles and
counter are drawn from keyed copies built each frame from live VRAM: black
connected to the cell edge becomes the palette's transparent entry (the
switcher's rule; black inside an icon stays), loaded through OT slot 1 into
the empty band x 984-1007 row 205, with the records pointed at the copies only
inside the HUD scope. Own art (medkit, steroids, power-ups, challenge) was
already transparent. Verified offscreen at 60 and 120 Hz (slots 10 and 7,
gadgets on/off, 12 consecutive replay presents), Full/Hidden/Vanilla
unchanged, native controls suite with a new D19U2 group. Not seen: counter
(levels 21-26), air under water, 21:9, the player's 180 Hz display.

**2026-11-01 size fix (Needs playtest).** User: the cross seemed one pixel
smaller in Borderless. Confirmed (28 vs 30 screen pixels wide): the original
sprite routine clamps the right texture edge at 255, so cells at x 1020 (cross,
Bio Mask) draw 15 columns stretched over 16; the copies drew at true size.
Their copies now keep column 1020 (blank sheet rows 54 and 100), and the
cross matches Full pixel for pixel. Pause-menu fonts unchanged; native suite
passes.

**2026-11-01 accepted and closed.** User accepted after the size
fix. D19U2 is Done. Commit/push as MusicMonsterMod
authorized. Retained limits: counter (levels 21-26), air icon under water,
21:9 and the 180 Hz display were not seen in testing.

### D19U3 - Borderless HUD by default

**Status: Done (user-accepted 2026-12-22). Dependencies: D19U1.** User request, 2026-12-22: new
Modernized players start with STATUS BARS on BORDERLESS instead of FULL.
Acceptance: a fresh profile and the menu's Defaults give BORDERLESS; a saved
FULL, BORDERLESS or HIDDEN stays; Vanilla unchanged.

**2026-12-22 - implementation.** `player_profiles.DEFAULT_CONTROLS` and the
STATUS BARS row's default in `game_menu.cpp`. No schema change: profiles store
the value, so a saved FULL stays FULL (a default never changed cannot be told
from a choice); a profile without a stored value gets BORDERLESS. Vanilla is
still launched with `native`. Offscreen new game on fresh defaults: health and
ammo without their boxes; Vanilla keeps its boxes. The menu's Defaults action
was not driven in a lab run.

**2026-12-22 - accepted.** User accepted. Done.

### D19V - Remove redundant Advanced Settings view toggles

**Status: Done (user-accepted; closeout authorized 2026-10-28).**
Remove the user's "Use interaction" and "Mirror" options from Advanced Settings.
First trace each setting's consumers and defaults. Preserve intended default
play and underlying interaction/rendering functionality; remove obsolete UI
descriptions and gracefully normalize or migrate existing saved configurations.
Read the accepted D36 audit before changing action perspective ownership.
Acceptance: options/descriptions removed, fresh and existing configurations
behave correctly, interactions/mirrors and accepted first-person behavior remain
intact, Vanilla unchanged.
Historical intake observation: `recomp/src/ttk/game_menu.cpp` defined these as
USE INTERACTION VIEW (`use_view`) and MIRROR VIEW (`mirror_view`) under ACTION
PERSPECTIVE. They are view selectors; this does not establish all consumers or
migration requirements. Do not mistake MIRROR VIEW for a rendering enable switch.
Accepted result removes both rows and makes Use/Mirror follow global VIEW. Schema 57
removes old overrides without resetting other valid preferences. Player build,
105 profile tests and native controls/input/aim/near suites pass. User accepted.
Implementation, tests and
documentation commit/push closeout authorized.
[note 295](documentation/295-d19v-action-view-cleanup.md) preserves evidence
limits separately from user acceptance.

### D19W - Separate keyboard and gamepad bindings pages

**Status: Canceled, superseded by D19AG (2026-12-02). Related: D19G, D09/D09A.**
Rename KEY BINDINGS to KEYBOARD KEY BINDINGS and add a GAMEPAD KEY BINDINGS
category beside it. Place both categories immediately below CONTROL SCHEME
and before MOUSE LOOK on the Controls page. Provide gamepad binding controls
consistent with the existing keyboard page; inspect existing input mapping,
conflicts, persistence and defaults before implementation.
Acceptance: requested order/names, usable pad navigation and rebinding, settings
persist/reload, keyboard bindings preserved, relevant Legacy/Modern and device
assignment behavior verified. Resolve any unsupported bindings explicitly.

2026-12-02: Closed as superseded. D19AG delivered separate keyboard and
gamepad binding lists, chosen by device icons on the KEY BINDINGS row
instead of two category rows, with every action rebindable on the pad, one
map for every pad and persisted settings (note 596). No further work.

### D19X - First-person FOV slider in Gameplay settings

**Status: Done (user-accepted; closeout authorized 2026-10-28). Dependencies: D14A, D19G, D19N.**
After D14A is complete, add "First-person FOV" directly after "View Bob" in
Gameplay settings, matching the existing menu style. Display degrees using
D14A's established convention and validated range. Support keyboard, gamepad
and mouse adjustment; apply live where practical, persist the value, and include
it in the screen's Defaults action. Preserve the existing view as the default.

Acceptance: correct placement/style and degree display; all three input methods;
live behavior and any limitations documented; Defaults restores the original
view; setting survives a full restart; switching first/third person preserves
the value while leaving third-person projection unchanged. Test migration of
existing settings and invalid values using D14A's configuration contract.

### D19Y - Convert third-person Camera Distance to a slider

**Status: Done (user-accepted; closeout authorized 2026-10-28). Dependencies: D19G, D19N. Related: D06, D14A, D19X.**
Convert Gameplay's existing "Camera Distance" choice control into a slider,
matching the existing menu style. Make its third-person scope clear in the
label or description. This controls camera distance, not first-person FOV;
it does not depend on implementing D14A or D19X.

When selected, inspect the existing distance preference, Original behavior and
Alt + mouse-wheel adjustment before choosing slider units, limits and step.
Preserve the current default and existing saved distances, including the
meaning of Original; do not assume that Original means a literal zero-distance
camera. Support keyboard, gamepad and mouse adjustment, apply live where
practical, persist the setting and include it in Gameplay's Defaults action.

Acceptance: usable slider with clear third-person scope; safe range and step;
correct live adjustment, existing shortcut synchronization, Defaults and restart
persistence; existing settings migrate without losing intended distance.
Verify first/third-person switching retains the distance preference without
changing first-person projection or eye placement. Preserve camera obstruction
handling, scripted camera ownership and Vanilla. No implementation authorized
by this intake.

### D19Z - Full mouse support for the menu UI

**Status: Done (user-accepted and closeout authorized 2026-12-02, [note 593](../documentation/593-d19z-menu-pointer.md)). Dependencies: D19. Related: D19B, D19F/F1, D19W/X/Y. The top-left Back icon (D19Z1) and the custom cursor (D19Z2 / D19Z3) remain separate jobs.**
Implement genuine pointer navigation in Modernized menus: hover feedback,
clicking the intended row/control, choosing options, clicking and dragging
sliders, scrolling lists and operating visible actions and confirmation dialogs.
Retain the working wheel, keyboard and gamepad navigation; avoid stale pointer
position overriding deliberate keyboard/gamepad selection. Cover title, pause,
settings and bindings, save/load, death, statistics and their reachable submenus;
inventory the actual screens when selected and explicitly resolve any exception.
Expose mouse-operable equivalents for necessary keyboard-only actions such as
Defaults and save deletion, preserving existing confirmation semantics. Binding
capture must not accidentally bind the click that opened it, and must offer a
mouse-operable cancel route. Do not require keyboard shortcuts to finish normal
menu navigation and settings use.

Inspect pointer coordinates against the actual presented menu rectangle,
letterboxing, scaling, window size and DPI. Own pointer presses/releases across
screen changes so clicks do not activate a newly opened screen or leak into
shooting on resume. Preserve focus handling and automatic gameplay mouse capture.
D19B remains the separate responsiveness job; D19F/F1 remain prompt-art/device
jobs, not substitutes for pointer hit testing.

Acceptance: complete mouse-only menu routes with accurate hover/click targets,
option changes, slider dragging, scrollable lists and confirmations; keyboard
and pad coexist correctly; windowed/fullscreen, aspect/DPI scaling and focus
transitions work; no click-through or gameplay input leakage; Vanilla unchanged.
Full feature closeout includes D19Z1 and D19Z3. Core pointer work can be verified
with a temporary standard cursor while custom art is pending.

Minimal source evidence: `game_menu.h`'s `MenuKeys` and
`pc_input.cpp:menu_owns_keys` carry directional/confirm/back actions and wheel
input; `game_menu.cpp:game_menu_input` maps wheel steps to list movement. These
inspected interfaces do not carry absolute pointer coordinates or hover/drag
state. This is source evidence, not an exhaustive runtime UI audit or a claim
that the framework cannot support a pointer.

#### Work log 2026-12-01 - pointer navigation on every Modernized page

- Design (note 593): each page records hotspots while it draws (rows, slider
  tracks, scroll arrows and grooves, prompts, DELETE) in menu units, widths
  from the game's own width call; the presenter notes its picture rect
  (`host_osd_note_picture`, GL and SDL paths, framework patch) and the
  pointer, kept as window fractions, maps into the picture's 4:3 menu area.
  A list is used only while it matches the page, screen, first row and
  KEY BINDINGS wait state on screen.
- Input (`pc_input.cpp`): uncaptured motion, left presses / releases with
  their place and right click (Back) reach `MenuKeys::pointer`. Hover arms
  after 8 window points of travel and disarms on any menu key, pad press or
  capture change, so the warp on capture release and a resting hand never
  move the selection. KEY BINDINGS' capture keeps the click's place: a click
  on CANCEL cancels, anywhere else binds that button. A held left click is
  Enter on the intro and PRESS START only.
- Menu (`game_menu.cpp`): hover selects with the arrow keys' sound (title
  pages through `Cmd::Pick`); a press starts slider and thumb drags and steps
  the arrows (held: the keys' repeat); a release over the hotspot pressed, on
  the same page, acts: list rows confirm, settings rows take their next value
  (draft; CONFIRM applies, CANCEL discards), prompts do their key. Prompt
  labels light blue under the pointer; DELETE shows under a used slot while
  the mouse is in use.
- Evidence: offscreen mouse-only runs (harness `analysis/d19z-mouse`, real
  SDL events from the steer file) through the intro, PRESS START, main menu,
  difficulty, TWO PLAYER and character select, OPTIONS and all five settings
  pages (MASTER drag, ADVANCED thumb drag and arrow, CANCEL and right click),
  KEY BINDINGS (cancel click, bind LEFT MOUSE, DEFAULT and YES, thumb drag),
  pause, briefing, MAIN MENU prompt (NO), SAVE GAME with OVERWRITE and DELETE,
  death list into LOAD GAME and LOAD THIS GAME?, statistics SAVE GAME,
  RETURN, CONTINUE; hotspot outlines matched the text at 16:9 and 21:9.
  Vanilla ignored moves and clicks. `ttk-input-test` gained a D19Z block;
  300 unit tests pass.
- Exceptions: the debug LEVEL item changes level with Left / Right only;
  clearing one binding stays Backspace (DEFAULT restores all); the D42 death
  scene opens its list with the USE binding, as play input.

#### Work log 2026-12-02 - the wheel does one thing

- The user found the wheel on long pages moving the highlight and, at the
  list's edge, the scroll bar too, which felt jarring, and asked for one or
  the other.
- `wheel_input`: on a page with a scroll bar the wheel now scrolls the list a
  row a notch (`list_set_top`, shared with the thumb drag) and the selection
  becomes the row under the pointer once redrawn (pointer off the list: the
  selection stays, kept in view). Over FIELD OF VIEW / CAMERA DISTANCE it
  adjusts that slider (before: the selected view slider wherever the pointer
  was). Short pages keep D19D's wheel: it moves the selection.
- Offscreen (`t7.py`): title main menu, two notches moved the highlight 1 to 3;
  ADVANCED with the pointer on a row, four notches scrolled top 0 to 4 with
  the highlight following the row under the pointer; pointer off the list,
  three notches scrolled top 2 to 5 and kept the highlight (row 5).
- Then, at the user's choice, the wheel does nothing on our pages with no
  scroll bar (title main menu, pause and death lists, OPTIONS, YES / NO
  prompts): the pointer selects by hovering, the keys and pad by moving.
  Offscreen: two notches on the title main menu left the highlight on row 1;
  ADVANCED scrolled as before. The original frontend screens keep D19D's
  wheel (they are not ours).

#### Work log 2026-12-02 - settings sliders in line with the rows

- The user found DISPLAY out of line with the other menus (the FOV and
  CAMERA DISTANCE rows reached over the scroll bar and were misaligned) and
  asked that the wheel never move a slider.
- Every settings slider (DISPLAY, CONTROLS, SOUND) is now laid out as the
  other rows: label with a colon right-aligned at -10, the bar from the value
  column, its value (90 DEG, ORIGINAL, a volume, a sensitivity) just after it;
  all bars end at one place, the widest value clear of the scroll bar. FOV
  and CAMERA DISTANCE take two row places like the other sliders (were three,
  label on its own line). The settings scroll bar counts first rows
  (`settings_max_top`), so its thumb reaches the end with the list; before,
  it stopped short on DISPLAY.
- The wheel only scrolls, over sliders too (D19X's wheel adjustment is gone;
  Left / Right, a click or a drag set them). The two descriptions no longer
  say the wheel adjusts them.
- Offscreen: DISPLAY, CONTROLS and SOUND shots; thumb dragged to the end shows
  FPS; FOV dragged to 111; a notch over the FOV slider scrolled top 8 to 7.
- Then the user found the inline bars too short for fine control on the two
  DISPLAY sliders. FIRST-PERSON FOV (61 steps) and CAMERA DISTANCE (43) now
  put a wide bar on the line under their label, the value at its right end,
  clear of the scroll bar (three row places). The user chose to keep every
  other slider inline (volumes, PAD LOOK, DEADZONE, MOUSE LOOK): same art and
  columns, the wide bar only where the steps are fine. Offscreen: FOV dragged
  to 107 on the wide bar; the thumb still reaches the list's end.
- The user saw a small gap between a slider's right end cap and its bar. The
  last track run stopped exactly at the cap's left edge with no overlap, and
  the cap lay under the track, so the rounding of texels to units could open
  a seam. Both caps are now queued before the track (on top) and the track
  runs a texel under the right cap and a unit under the left one. Traced
  screen x on a SOUND bar: right cap 84-88, last run 83-86; left cap 16-19,
  first run from 18.

#### Closeout 2026-12-02

User accepted after a playtest; closeout authorized. Done: pointer navigation
on every Modernized page, the wheel only scrolling lists with a scroll bar,
the settings sliders in line with the rows (wide bars for FOV and CAMERA
DISTANCE), the scroll bar reaching the list's end and the slider caps joined
to the bar. D19Z1 (Back icon) and D19Z3 (custom cursor) stay open as their own
jobs; the system cursor is the pointer until then.
- Not verified: the real display (feel, fullscreen, resizing), the TV PC's
  scaled Wayland, the software renderer path, click-through on a real
  capture (the button is up before recapture by construction). D19Z1 (Back
  icon) and D19Z3 (custom cursor) remain for the full closeout.

### D19Z1 - Design and implement the top-left menu Back control

**Status: Canceled, settled by D19Z (2026-12-02). Related: D19F.**
Design a Back icon matching the established TTK menu art and place a clickable
control at the top left of the presented menu area, with suitable padding and
hit-target size. Use it consistently wherever Back/Cancel is valid so the user
can navigate entirely with the mouse. Define root-menu and pause-root behavior
explicitly; do not invent a parent or turn Back into an unexpected quit action.
Reuse the existing context-sensitive back/cancel semantics, including draft
settings and dialogs. Provide clear hover/pressed feedback and readable scaling.

Acceptance: approved icon appearance, correct top-left placement across menu
layouts/aspects, reliable target and feedback, mouse-only return/cancel routes,
correct root behavior, and no bypass of confirmations or changed save/apply
semantics. Record original-art or disc-derived provenance before integration.

2026-12-02: Closed as settled by D19Z. The prompt bar already is the mouse's
Back: on every page where Back is valid the CANCEL / RETURN / RESUME prompt
is clickable (acts on release, as Escape; target covers icon and word; label
blue under the pointer), right click is Back on every page, and root pages
(title main menu, death list, statistics) show no back prompt, with RESUME
as the pause list's exit. A top-left icon would split one action across two
places for the mouse only, could not say what it does (a CANCEL that drops a
settings draft against a RETURN), and adds chrome the original menus never
had. The user chose to close it with no code or art. If the CANCEL prompt
ever proves hard to hit in play, the fix belongs in the bar (wider target,
hover sound), not in a second control. Discussion in the D19F prompt icons
review page (private artifact).

### D19Z2 - Design a Time to Kill mouse cursor

**Status: Done (user-accepted and closeout authorized 2026-12-02, the font dart in Stats red, [note 597](../documentation/597-d19z2-menu-cursor-design.md)). Related: D19Z, D19Z1, D19F; installed by D19Z3.**
Create a cursor design consistent with the game's established menu fonts, art
and palette. Present candidates and a recommended design over representative
light, dark and busy menu backgrounds at native and scaled sizes. Define the
precise click hotspot, dimensions, transparency, outline/contrast and scaling
rules; specify any additional pointer states only where useful. Keep the tip
unambiguous and the pointer readable without obscuring small controls.

Acceptance: user-approved design and preview evidence, editable source and
export assets, documented hotspot/scaling/state specification and provenance.
Original project art may be tracked; retail-derived pixels must follow the
existing owned-disc extraction rules. This design job does not install a cursor
or change runtime input. No art creation is authorized by this intake.

Work log, 2026-12-02 (In progress, [note 597](../documentation/597-d19z2-menu-cursor-design.md)):
the cursor grid is the 320x240 menu area (one texel = picture height / 240,
the lettering's and prompt icons' texel). `recomp/tools/local/draw_menu_cursors.py`
draws five original candidates in the D19F prompt icons' style, using only
existing ramps (Gold, Blue, prompt grays, Stats beige): gold arrow
(recommended, 9x13, the menu font's height), compact gold arrow, steel arrow,
notched dart and a pointing glove with a drag fist. It also draws the
crosshair as an EDuke32-style study. A private review page lets each one be
used live over six menu captures, with the real D19Z hotspots driving hover,
press and drag, and shows 1:1 sizes from 720p to 4K. The note documents the
proposed hotspot, 1-bit transparency, outline, whole-pixel OS-cursor scaling
and states, plus the EDuke32 crosshair-cursor code and the reasons it is not
taken. Waiting for the user's choice; export to `recomp/assets/ui/cursor/`
follows it.

Work log, 2026-12-02 (continued): review page fixes (full-screen stage and 4x
loupe, since a narrow viewer shrinks the cursors to about 1.5 px a texel; the
crosshair study is the literal `crosshair.png` at its in-game scale with no
fade; the steel arrow's hover is Menu silver). Part 2 of the page is a research
gallery of 66 real cursors from Doom mods, Build ports (BuildGDX tile 9217),
Unreal Gold, System Shock and classic PC games, extracted locally or sourced
online, for research only (note 597). Next: a louder, themed second round in
Photon.

Work log, 2026-12-02 (continued): the three arrows' tails (gold, compact,
steel) now run down the head's axis, halfway between the vertical left edge
and the 45-degree right edge, instead of parallel to the right edge. The
arrow is 10x14 texels (11x15 with the shadow), the compact one 8x11.
Then, on review, each tail was moved one texel right, keeping its slope;
the sizes are unchanged.
Next review: the large arrow's lobe left of the tail now tapers to a point
down the left edge (it was blunt), and the compact arrow's tail steps every
two rows like the large one (it read as bent); the compact is 8x12.
Added a palette arrow: the large arrow as shading levels, with a page
dropdown that swaps in any of the 13 TTK font picker palettes by brightness,
the darkest step taking the outline and shadow.
The arrows' tail end no longer drops to a lone dark pixel: a fill corner open
both below and to the right (it takes both rim darkenings) is floored one step
above the shading's low end, so it matches the shadow pixels above it.
The palette arrow's outline and shadow take the palette's second-darkest
step (one above the darkest).
Added a palette dart (the notched dart as levels), swapped by the same
dropdown with the same second-darkest edge.
A rounded palette-dart tip (its top pixel removed) was tried and reverted.
Added an italic dart: the notched dart redrawn in TTK Big Italic's style
(the letters' lean, outline, shading and texture, the picker's navy drop
shadow), in the font's palette indices, recolored by the same dropdown.
Its leaning left edge was evened out: the three step corners (open above and
to the left) take only a trace of the top highlight, two or three levels
darker than before; the tip and the rest of the texture are unchanged.
That read as too subtle on review, so the three leftmost fill pixels of
each row below the tip are also pulled halfway toward the median of their
band neighbors: seven pixels differ from the first italic dart, shown in a
before/after figure on the page.
Added a font dart: the palette dart's upright shape (vertical left edge) in
the italic dart's Big Italic style, 11x14 with the shadow; the generator's
font-dart routine now takes any silhouette.
The font dart's tip has a three-texel outline cap (one texel either side of
the point); the hotspot is its top-left texel.
Then one texel was added above the cap's left end, so the left edge rises
to a point (11x15; the hotspot is that texel).
A second texel beside it evens the point out (two texels wide).
Left-edge fill of the Big Italic darts is floored at level 4 in normal (the
press state keeps its lower floor, the spur's last row is exempt): two
font-dart pixels at level 3 read as holes in the outline; they are 4 now,
and hover, press and the italic dart are unchanged.

Work log, 2026-12-02 (accepted): the user chose the font dart in Stats red.
`draw_menu_cursors.py --assets` writes it to `recomp/assets/ui/cursor/`
(`font-dart-normal/hover/press.png`, 11x15 with the navy shadow, hotspot
(0, 0), and `cursor.json` with the spec and the index grids), listed in the UI
art README; `tests/local/test_ui_art.py` (MenuCursor) keeps the PNGs and the
spec equal to the generator and checks the opaque hotspot and 1-bit alpha.
Note 597 records the decision and the final specification. Remaining for
D19Z3: install it (the host overlay path) and validate it on the real display.

### D19Z3 - Implement the approved custom menu cursor

**Status: Done (user-accepted and closeout authorized 2026-12-02, [note 598](../documentation/598-d19z3-menu-cursor.md)). Dependencies: D19Z2, D19Z core pointer support. Follow-up: D19Z5 (no cursor over the intro).**
Integrate the approved cursor using the appropriate existing host/UI path after
inspecting its capabilities. Apply the specified hotspot, scaling and any
approved states. Show the pointer when menus accept mouse input, avoid duplicate
OS/game cursors, and hide/release or capture it appropriately on gameplay,
focus and window transitions. Define mixed-input visibility behavior without
flicker or interference with keyboard/gamepad navigation. Keep cursor position
and hit testing aligned through window resizing, DPI and aspect changes.

Acceptance: approved art rendered clearly, hotspot matches activation position,
consistent movement and visibility across supported menus, windowed/fullscreen
and scaling checks, correct focus/resume behavior, no duplicate cursor or leaked
clicks, and Vanilla unchanged. Validate with D19Z1's Back target and D19Z's
sliders/lists; record platform coverage and any unverified cases.

Work log, 2026-12-02 (Needs playtest, [note 598](../documentation/598-d19z3-menu-cursor.md)):
the font dart is drawn by the host overlay (note 597's path 2) in both
present paths, OpenGL (`gl_swap_with_osd`, after the tint) and the software
renderer (`host_osd_draw_sdl`), in menu texels (presented picture height /
240, nearest) with the hotspot texel's center on the latest pointer sample,
through D19Z's own picture transform. States: hover over any D19Z hotspot
of our pages, press while the left button is held. `draw_menu_cursors.py
--assets` also writes `src/ttk/menu_cursor_art.inc`, checked against the
PNGs by `test_ui_art.py`. `pc_input.cpp` hides the system cursor exactly
while a pointer menu is up (our pages, PRESS START and the intro; Modernized,
focused, uncaptured, console closed) and shows it again otherwise; the drawn
cursor follows the D19Z arming rule and hides while KEY BINDINGS waits.
An `s_osd_overhang` flag lets it clip at the right and bottom edges instead
of being squeezed. Offscreen checks (`t12.py`, every opaque texel compared
by color): OpenGL 16:9 11/11 exact across title, pause, KEY BINDINGS, play
and RESUME; 21:9 and the software renderer 6/6; Vanilla draws nothing.
Unit tests 316 pass, `ttk-input-test` and CI's runtime tests pass, the patch
applies to the pinned framework. Remaining: the real display (feel at 180 Hz,
fullscreen, resizing), the TV PC's scaled Wayland session, Windows.

Work log, 2026-12-02 (Done, user-accepted): the user played the build on the
TV PC (KDE Wayland at 145 %, borderless fullscreen, OpenGL) and found the
cursor working well. The intro showing the cursor goes to D19Z5 (PRESS START
keeps it). The first TV session drew the run mode notice and the F7 menu in
the framework font: only the binary had been copied, and the TV PC's
18 Nov font pack (TTKFONT2) is rejected by this binary (TTKFONT3); its
animation and sky packs were older and three packs were missing. With the
desktop's current packs copied beside the binary the fonts were right. A
deployment gap, not a game defect. Not seen: Windows, and the desktop's real
display at 180 Hz.

### D19Z4 - A light square behind the mouse cursor (the TV PC, Wayland?)

**Status: Done (user-accepted and closeout authorized 2026-11-24, [note 557](../documentation/557-d19z4-cursor-square-wayland-scale.md)). Dependencies: none.**

User, 2026-11-16, after playing TIME TO KILL (level 0) on the TV PC, the TV
PC (Ryzen 3 3200GE, Vega 8, CachyOS with a KDE session, possibly Wayland),
reported that whenever the mouse cursor is shown, an unusual
lighter square sits behind it, with the cursor in the
square's top left. Not seen on the desktop or the field laptop (X11
sessions).

Work: confirm the TV PC's session type (Wayland or X11, SDL's video driver,
XWayland or native), then find who draws the square: the system cursor
image (an SDL cursor surface whose transparent area shows, a cursor theme or
scale mismatch under the compositor) or a game-drawn pointer or OSD image
(a host cursor with an opaque background). Compare with
`SDL_VIDEODRIVER=x11` on the same machine. Acceptance: the pointer shows
without a box on the TV PC in menus and paused gameplay, unchanged on the
desktop and the field laptop, Vanilla unchanged.

#### Work log 2026-11-24 - cause found and fixed

- **Board.** The D20K closeout (2026-11-20) had set this section's header
  to Done by mistake; no D19Z4 work had been done. Corrected.
- **Cause.** The TV PC runs the game as native Wayland (SDL 3.4.10's default)
  at KDE's 145 % scale. The window was created without
  `SDL_WINDOW_HIGH_PIXEL_DENSITY`, so the game drew a 1324x745 logical-size
  buffer. KWin put that buffer straight on the primary plane, scaled by the
  hardware to 1920x1080, with its own pointer on the 256x256 cursor plane
  (debugfs atomic state). Over the scaled plane the pointer showed its
  whole 256x256 buffer as a light square. The pointer image is KWin's own
  (cursor-shape protocol); the game sets none. Why amdgpu draws it that way
  is not established.
- **A/B on the TV** (user, same session): the unchanged build with SDL's
  `SDL_VIDEO_WAYLAND_SCALE_TO_DISPLAY=1` (a 1920x1080 buffer): no square;
  without it: the square returned; the fixed build, normal launch: clean, no
  square.
- **Fix** (`recomp/psxrecomp/runtime/src/main.cpp`, window creation, SDL3):
  `SDL_WINDOW_HIGH_PIXEL_DENSITY`. On scaled Wayland screens the game now
  draws at the screen's real pixels and is presented unscaled, which also
  makes it sharper. Only SDL's Wayland backend reads the flag: X11 (desktop,
  field laptop) and Windows are unchanged, and so is Vanilla.
- **Cost** (the TV PC, real screen, lab `cad` on UI slot 1, interleaved
  old/new/new/old): 60.0 fps and 60 pictures a second in all four runs,
  emulation thread 55-56 %, GPU busy 65/68 % old vs 70/70 % new (about +3.5
  points for the larger final picture).
- **Checks.** Local tests 270 OK (2 skipped); the patch reproduces the tree
  from the clean pinned framework; six framework runtime tests fail when run
  standalone, with or without this change (already failing, outside CI).
  Desktop LTO+PGO rebuilt with the existing profile and installed.
- **Installed on the TV PC** (user request): the fixed executable replaces
  the TV PC's build (the old one kept as `.old-1118`, the player's settings
  backed up first), and a desktop icon like the field laptop's launches it
  (`recomp/analysis/play/play.sh`, local).
- **Accepted.** User accepted. Done.

### D19Z5 - No cursor during the intro and splash screens

**Status: Done (user-accepted and closeout authorized 2026-12-02, [note 599](../documentation/599-d19z5-no-intro-cursor.md)). Dependencies: D19Z3.**
D19Z3 counts the intro (the opening movies and splash screens, game mode
0xffff) as a pointer screen with PRESS START, because a click there is Enter,
so the menu cursor appears over the intro once the mouse moves. Before D19Z3
the system cursor showed there. The user wants no cursor at all during the
intro: hide the system cursor and draw no menu cursor there, keep a click as
Enter (skip), and keep the dart on PRESS START and every menu after it.

Acceptance: no cursor of either kind over the intro movies and splash
screens with the mouse moving, a click still skips as Enter, the dart shows
on PRESS START and the menus as in D19Z3, Vanilla unchanged. When the intro
is later rebuilt natively, its player owns this rule.

Work log, 2026-12-02 (Needs playtest, [note 599](../documentation/599-d19z5-no-intro-cursor.md)):
`pc_input.cpp` gains a `cursor_intro` flag: the boot screen (mode 0 before the
frontend first reaches PRESS START's state), the intro (mode 0xffff) and the
title's loading splash (PRESS START's state while `0x800d24e2` is not 2, the
radiation wheel) keep the system cursor hidden and draw no dart; the click
path is unchanged, so a click still skips as Enter; PRESS ENTER and the menus
keep the dart. A `DNTTK_POINTER_TRACE` line logs each system cursor change.
Offscreen (`t13.py`, local): 15 shots over boot, intro and splash with the
pointer moving show no cursor, six left clicks reach PRESS ENTER, the dart
there is exact, and the system cursor is hidden once at the first pad read and
never shown. D19Z3's `t12.py` 11/11, Vanilla draws nothing. Unit tests 316,
`ttk-input-test`. Remaining: the real display.

Work log, 2026-12-02 (Done, user-accepted): User accepted. Not seen: the
real display and the TV PC, the loading splash after quitting to the title.

### D19Z6 - The Time to Kill cursor wherever a cursor shows

**Status: Done (user-accepted 2026-12-03, [note 605](../documentation/605-d19z6-cursor-everywhere.md)). Dependencies: D19Z3. Follow-up: D41AE (the software renderer crash found here).**
The system cursor still shows on the loading screen after CONTINUE on the
statistics screen and when the backtick console opens, instead of the Time to
Kill dart. Sweep every situation in which a pointer can show (loading
screens, the console, the statistics screen, pause, death, cutscenes, any
other host page) and make each show the dart, or no cursor where no pointer
is needed (the loading screen is a candidate for none, as the intro in
D19Z5). Vanilla unchanged.

**Acceptance:** a list of pointer situations with the cursor each one shows;
no system cursor in any of them in Modernized; the user's check on the real
display.

Work log, 2026-12-03 (Needs playtest, [note 605](../documentation/605-d19z6-cursor-everywhere.md)):
the list is note 605's table. In Modernized with the window focused the system
cursor never shows. The dart: our pages, PRESS ENTER, the backtick console
(drawn over it; the console takes the mouse) and uncaptured play waiting for a
click. None: captured play, the boot screen, intro and title splash (D19Z5),
the level loading screen (mode 1 while the play phase `0x800ce1b0` is not 2,
measured after a new game and statistics CONTINUE), the F7 / settings / rewind
host pages and other screens without pointer input. System: an unfocused
window and Vanilla. `pc_input.cpp` `cursor_show` replaces `cursor_context`;
the sync also runs every host frame, in the F7 / settings / rewind loops and on
console and focus changes; the console's dart follows SDL's own mouse state; a
failed capture no longer forgets the pointer. Framework: the dart is drawn
after the console in the OpenGL and software present paths. Offscreen
`t16.py`: OpenGL 18/18 (title, console over title and play, two loading
screens, play, pause, statistics, next level) and the system cursor hidden once
and never shown; software title, console and loading screen exact. Xvfb with
real XTest motion and capture (`z6x.py`): captured play none, the console's
dart (press state too) over title and captured play, pause dart, none after
RESUME. D19Z3's `t12` passes except `resumed` (offscreen capture fails, so play
stays uncaptured and now shows the dart; Xvfb covers the real recapture),
D19Z5's `t13` passes, Vanilla draws nothing; unit tests 316, `ttk-input-test`
and CI's runtime tests pass; the patch applies to the pinned framework. Found,
not changed: the software renderer crashes as play begins (null GL function in
`gl_set_lights`, dynamic lights). Remaining: the user's check on the real
display; F7 and a real focus return were not shot.

Work log, 2026-12-03 (Done, user-accepted): User accepted. The software
renderer crash found during the checks is filed as D41AE.

### D19Z7 - The cursor moves at the display rate

**Status: Done (user-accepted 2026-12-03, [note 604](../documentation/604-d19z7-cursor-display-rate.md)). Dependencies: D19Z3.**
The menu cursor feels as if it runs at about 30 frames per second, much less
smooth than gameplay. D19Z3 draws the dart through the host overlay on each
present, at the latest pointer sample (note 598), but the menus only present
when the guest delivers a picture: the title ticks at about 10 Hz and the
paused loop at 30 Hz (note 592's measurements), so the dart moves at that
pace however fast the display is. Likely fix: while a pointer menu is up,
present the last menu picture again with the dart at the display rate (or
draw the dart on a host layer that presents on its own), without making the
guest run faster, keeping D19Z's hit testing on the same sample. Check the
software present path too, and measure the GPU cost at 180 Hz.

**Acceptance:** the dart moves at the display rate (180 Hz on the desktop) on
the title, pause, death, load / save and statistics pages, with no tearing,
lag or hit-testing drift and no extra guest ticks; GPU cost measured;
Vanilla unchanged; the user's check on the real display.

Work log, 2026-12-03 (Needs playtest, [note 604](../documentation/604-d19z7-cursor-display-rate.md)):
measured first. The menus already present at the display rate (offscreen at
180: title 179 presents/s with 9.9 guest images/s, pause 180/s with 30). The
dart's position came from the SDL event sample, which is pumped once per
guest field. Under Xvfb with real pointer motion at about 640 Hz, the dart
reached a new position 24-26 times a second on the title and pause pages.
`pc_input.cpp` `live_pointer`: when the dart is drawn, on the thread that
pumps events, it pumps SDL and peeks the queued motion for the window, as the
late camera does, and draws the newest one. The events stay queued, so
hover, clicks and drags keep their event sample. No guest, framework or
renderer change; the GPU work is unchanged (the same quad per present).
After the change the dart moves on every present: title 110-120/s and pause
147/s (llvmpipe caps presents there). The pump costs about 40 us per present
while the mouse moves. D19Z3's `t12` passes: OpenGL 11/11, software 6/6,
Vanilla draws nothing. Unit tests 316 pass, `ttk-input-test` passes.
`DNTTK_MENU_CURSOR_LIVE=0` (developer) restores the old sample. Remaining:
the user's check on the desktop's real display at 180 Hz; the death, LOAD /
SAVE and statistics pages share the path but were not measured.

Work log, 2026-12-03 (Done, user-accepted): the user played the build on the
desktop's real display and found the cursor moving smoothly. User accepted.

### D19Z8 - The menus at the display rate

**Status: Done (user-accepted 2026-12-03, [note 607](../documentation/607-d19z8-menu-layer.md)). Dependencies: D19Z7, D19B.**
After D19Z7 the dart moves at the display rate, but the rest of the menu still
feels as if it runs at a lower frame rate. Our pages are drawn with the game's
own calls once per guest image: about 10 Hz on the title (the frontend tick,
held for the attract demo) and 30 Hz over the paused game (note 592). The
present repeats or interpolates those images at 180 Hz, so the highlight,
hover, sliders, scrolling and page changes move in 100 ms or 33 ms steps under
a dart that glides. D19B measured press to screen at about 100 ms on the
title (70-170 ms) and about 80 ms over the pause.

Goal: the menu's own response and motion at the display rate, without
changing the guest's pace (the attract demo desyncs if the frontend ticks
faster) or gameplay, Modernized only, Vanilla unchanged.

**Acceptance:** on the title, pause, death, LOAD / SAVE and settings pages a
key, pad or pointer change reaches the screen on the next present or two at
180 Hz, measured with the D19B harness (press to screen, before and after);
hover, sliders and scrolling move at the present rate; the pages look the same
as now; no guest pace change; OpenGL and software present paths; GPU and CPU
cost measured at 180 Hz; Vanilla unchanged; the user's check on the real
display.

Work log, 2026-12-03 (In progress): the user chose the host menu layer from
four options (host layer, live state in the redraws, quick wins, measure
first), with mouse hover as the worst spot.

Work log, 2026-12-03 (Needs playtest, [note 607](../documentation/607-d19z8-menu-layer.md)):
with OpenGL and replay presentation the pages leave the guest picture. Their
packets are kept out of ordering-table slot 0 (`0x800d27a0`) and become an
RGBA atlas of opaque textured triangles (VRAM loads applied in order, the
shared PS1 uv model). The renderer (`gl_draw_menu_layer`, framework patch)
lays them over every present, as the primitive shader would draw them, at the
internal scale with the picture's own filter and rect.
- **Hover.** Variants of the page for every pointer-selectable row are cached
  in one persistent atlas, drawn a few at a time only when the content
  changes. Each present shows the row under pointer motion the menu has not
  taken yet, or the selection the menu will show next, so hover and key moves
  reach the screen on the next present.
- **Look, same frozen frame.** Pause 40 pixels differ by more than 8 (max 25);
  OPTIONS, SOUND and LOAD GAME 29-147, all at world or gun pixels.
- **Hover to screen.** Title 4-8 ms mean (baked: the game's draw alone,
  125-227 ms). Pause 15-17 ms with steer-file pointer events (baked 82-122 ms).
- **Cost at 180 Hz.** 180 presents/s either way, no measurable GPU
  difference, 6-7 us a present on the emulation thread. Variants were drawn in
  5 of 912 pause page draws (about 3.5 ms each).
- **Paths.** The software renderer, FRAME RATE 60 and Vanilla keep the pages
  in the picture. Developer switches: `menulayer 0|1`, `DNTTK_MENU_LAYER=0`.
- **Checks.** Unit tests 318 pass; CI runtime tests pass.

Remaining: the user's check on the desktop's real display at 180 Hz. The
death list, KEY BINDINGS and the ask pages share the path but were not
compared pixel by pixel. The statistics screen stays in the picture.

Work log, 2026-12-03 (Needs playtest, note 607): the user played the build.
The main menu, OPTIONS and ADVANCED felt right; LOAD GAME and TWO PLAYER
still lagged a little (the known gap).
- **DIFFICULTY and TWO PLAYER.** Their selection lives in the original's
  cursors (`0x800c3d7c`, `0x800dd1b0`), which the variants now set and
  restore.
- **LOAD / SAVE.** Now have variants. Each captures its thumbnail and
  save-time overlay instead of showing it, and the presenter shows the overlay
  of the variant on screen.
- **Thumbnail reads.** Each slot's picture is read once per save stamp;
  reading it for every variant had stalled the emulation thread (82 ms
  outliers).
- **Inside a page draw.** A present that lands there keeps the selection on
  screen.
- **Hover to screen (title side).** DIFFICULTY 6-8 ms mean, TWO PLAYER 5-7 ms,
  LOAD GAME 4.8 ms (max 9.2), against the game's own 162-265 ms draw.
- **Checks.** Same-frame look unchanged (LOAD 22 pixels beyond noise). Unit
  tests 318 and CI runtime tests pass.

Remaining: the user's check.

Work log, 2026-12-03 (Done, user-accepted): the user played the build on the
desktop's real display and found every menu page responding at the display
rate. User accepted.

### D19Z9 - Gamepad Start closes the pause menu

**Status: Done (user-accepted 2026-12-04; closed out). Dependencies: D19H.**
Source: the user's playtest notes on 2026-12-04, during D70.

User, 2026-12-04: on the pause menu, pressing Start on the gamepad only
makes the menu blink; in nearly every game Start closes the pause menu.
Work: find why Start reopens or redraws the page (likely the press that
closes is taken again as the press that opens); make Start a resume on the
pause menu, keyboard Escape unchanged. Acceptance: Start opens and closes
the pause menu cleanly, no blink; other pages keep their back behavior.

Work log, 2026-12-04 (Needs playtest):
- Cause: on our pause list a controller's Start counted as confirm
  (`game_menu.cpp`, the controller's taps), so it picked RESUME, or the
  highlighted row. At the next pad poll our page no longer owned the pad,
  Start was still held, and the original's Start check (0x800269a0) took it
  as a new press and paused again: the list closed and reopened. The
  keyboard never did this because `menu_owns_keys` keeps keys still held at
  the handback released until they are pressed again.
- Fix (title code only, no framework edit): on the pause list Start is back
  (resume) from any row; Cross still confirms. Elsewhere Start keeps
  confirming (title pages, OPTIONS and its screens, SAVE / LOAD, the death
  list's CONTINUE). `game_menu_controller` records the buttons a seat still
  holds when our page hands the pad back, and `game_menu_pad_handback`
  (applied to player 1's word in `frontend_pad_hold`) shows them released
  to the game until they are let go, the keyboard's rule for the pad. Vanilla
  never owns the pad, so its mask stays empty.
- Evidence (dev build, offscreen lab on the real GPU, private profile and
  cards, emulated Xbox 360 pad over uinput, the machine's own pad hidden,
  `recomp/analysis/d19z9`, local only): new game, first level. Old build:
  Start opens the list, Start again leaves the game paused at every 20 ms
  sample for 2.5 s, 3 of 3 (0.12 s and 0.6 s holds). Fixed build: Start
  resumes and the game stays unpaused for 2.5 s, 3 of 3; Start with
  OPTIONS or SAVE GAME highlighted resumes instead of opening the row; A on
  RESUME resumes; Triangle (Y) backs out of OPTIONS and SAVE GAME to the
  list; keyboard Escape opens and closes the list. `python3 -m unittest
  discover -s recomp/tests/local`: 321 tests OK (2 skipped).
- Tooling: `tools/local/virtual_pad.py xbox` sent BTN_NORTH for `y`, which
  Linux's xpad mapping reads as X (Square); it now sends BTN_WEST / BTN_NORTH
  for `y` / `x` so they arrive as the buttons they name.
- Manual: the pause menu entry and the controller table say Start resumes
  from the pause list.
- Not covered: the second controller's seat in a two-player game (the mask
  is applied to player 1's word only).

Closeout, 2026-12-04: User accepted. Done.

### D19Z10 - Mouse hover is silent in the menus

**Status: Done (user-accepted 2026-12-04; closed out). Dependencies: D19Z8.**
Source: the user's playtest notes on 2026-12-04, during D70.

User, 2026-12-04: moving the mouse over menu items plays the move sound
for every item, which EDuke32's menus do not: there, hover is silent, while
keyboard and gamepad navigation make the sound. Clicks and back (Escape)
keep their sounds. Work: play the move sound only for keyboard and gamepad
moves, not for a selection change from the mouse (title and pause menus,
OPTIONS pages, LOAD and SAVE). Acceptance: hover is silent; clicks, back,
keyboard and gamepad sound as now.

Work log, 2026-12-04 (Needs playtest):
- Cause: `pointer_select` (`game_menu.cpp`), shared by every page, queued
  the move sound for each selection change under the pointer, and the title
  pages' pointer command `Cmd::Pick` (main menu, DIFFICULTY, TWO PLAYER)
  returned the move sound too.
- Fix (title code only, no framework edit): both are silent. The selection
  still follows the pointer. Keys and pad moves (`move`, `Cmd::Up` /
  `Cmd::Down`), clicks (confirm), back, slider value changes (keys, click or
  drag) and the scroll arrows keep their sounds. A list scrolling under a
  resting pointer selects its new row silently too.
- Diagnostics: `game_menu` json `menu_sounds` [confirm/back, move] counts
  the menu sounds our pages play.
- Evidence (dev build, offscreen lab on the real GPU, private profile and
  cards, steer-file pointer, emulated Xbox 360 pad over uinput,
  `recomp/analysis/d19z10-hover`, local only), sounds played per step:
  title hover over all rows and onto row 4, 0 (selection moved to row 4);
  title Down x2, pad D-pad down x2, Up x2, 2 each; OPTIONS hover, 0 with 8
  selection changes, Down 1; SOUND hover over rows and sliders, 0 with 10
  changes, Down 1, Escape 1 back; pause hover, 0 with 14 changes, Down x2
  and pad D-pad up x2, 2 each; SAVE GAME hover, 0 with 16 changes, Down 1,
  Escape 1 back; clicks on OPTIONS, SOUND and SAVE GAME 1 each. Unit tests
  321 OK (2 skipped).
- Manual: the mouse-in-menus entry says pointing is silent.
- Not covered: KEY BINDINGS, the death list and the ask pages were not
  hovered in the lab (same `pointer_select` path).

Work log, 2026-12-04 (Needs playtest, robustness pass): the user's play
found it working, with an occasional extra thud on the first main menu and
now and then on LOAD GAME, not reliably reproduced. A lab that keeps the
pointer moving from boot through the first main menu and LOAD GAME, with
every guest sound call traced (`DNTTK_SOUND_TRACE`, `fuzz.py`, several
seeds), found two sources, neither in the pointer code:
- **The attract demo's run click.** The demo behind the title and LOAD GAME
  runs Duke's walk/run toggle (0x8004194c..0x800419c8), which clicks sound 1,
  the menu move sound, whenever +0x27b differs from the state it computes; a
  demo that starts resets it. Seed 1 heard it just before the first main
  menu and twice while hovering LOAD GAME (ra 0x800419d0, 0x8004199c). D27A's
  presync (`run_click.inc`) kept gameplay silent but needed play (mode 1); it
  now runs for the demo too (mode 0, Modernized, code identity), where the
  original's event is always 2. `run_click` json `demo_syncs` counts it.
- **The PRESS START press reaching the main menu.** Seed 2: the Enter that
  left PRESS START (the original's Start, its sound 0) was read in D19B's
  title gap, carried into our new main menu and confirmed 1 PLAYER there 12
  fields later (sound 1 and DIFFICULTY). A click takes the same path (press
  and release carried together). Confirms and pointer presses read at PRESS
  START or within 12 fields of leaving it are now dropped
  (`game_menu_input`; json `start_exit_drops`). Other carried taps keep
  D19B's rule.
- Evidence: after both fixes, seeds 1-5 trace only the deliberate menu
  sounds (Enter at PRESS START, the click on LOAD GAME, Escape) and no demo
  run click; seed 2 now reaches LOAD GAME. The step script repeats the
  earlier counts exactly (hover 0 on every page; keys, pad, clicks, back as
  before) and Enter still starts a game. Unit tests 321 OK (2 skipped).
- Unchanged by design: the mouse wheel moves the selection with the move
  sound, as the arrow keys do. A second Enter within 12 fields (200 ms) of
  leaving PRESS START is ignored.

Closeout, 2026-12-04: User accepted. Done.

### D19Z11 - Gamepad prompts name the pad, not the keyboard

**Status: Done (user-accepted 2026-12-04; closed out). Dependencies: D42, D19Z9.**
Source: a user report on 2026-12-04, while testing D19Z9 with a gamepad.

Report: after dying with a gamepad, the line at the top still read PRESS E
TO OPEN MENU. Requested: PRESS START TO OPEN MENU while a gamepad is in use
(one wording for every pad type), and a sweep of other places that ask for a
keyboard key while a gamepad is in use, fixed as found.

Work log, 2026-12-04 (Needs playtest):
- Death line (`game_menu.cpp`, `death_prompt_show`): names START while the
  prompts' device (`input_prompt_device`, the device used last, D19F1) is a
  pad, the USE key otherwise. The line is rebuilt every update, so it follows
  the device both ways.
- Start on the death scene: before, a pad's Start reached the original's
  pause check and opened the pause list (RESUME, LOAD, OPTIONS, QUIT), not
  the death list. Now `game_menu_controller` takes player 1's fresh Start
  press there as an Open press (as USE is) and keeps it from the game until
  it is let go (the D19Z9 handback mask), so the death list opens and the
  pause list does not. Keyboard Escape still opens the pause list; the pad's
  USE button still opens the death list. Start on the death list keeps its
  original CONTINUE.
- Sweep of text that names keyboard keys during play or on pad pages:
  - Grab hint `HOLD %s TO GRAB` and `W/S PUSH/PULL - RELEASE %s TO LET GO`
    (`pc_input.cpp`): with a pad last, the pad's Grab button (LT / L2 / ZL by
    default) and STICK; with no pad button for the action (original weapon
    aim takes the primary Grab), the key, which is then the only way.
  - Ladder and wall top `%s TO CLIMB DOWN`: the pad's USE button (X / SQUARE /
    Y by default).
  - KEY BINDINGS, gamepad list, waiting for a button: `START CANCELS,
    BACKSPACE CLEARS` names Backspace only after a key press (no pad button
    clears a binding).
  - `input_pad_name` (moved from `game_menu.cpp`'s `pad_name`) names a pad
    code for its pad type.
  - Left as they are: OPTIONS descriptions of keyboard and mouse settings
    (MOUSE SENSITIVITY, F11 fullscreen, Shift in water), the keyboard
    KEY BINDINGS list (a keyboard page), the title's PRESS ENTER (already
    keyboard-only, D19F1), the F7 save-state panel and the console (keyboard
    tools), and the original's own prompts (D19F icons).
- Evidence (dev build, offscreen on the real GPU, private profile and cards,
  `recomp/analysis/d19z10/death.py`, local only): new game, health written
  to 0. Emulated Xbox 360 pad: keyboard last, PRESS E TO OPEN MENU; a d-pad
  press, PRESS START TO OPEN MENU; Start (0.12 s and 0.6 s) opens the death
  list (page 2, menu 15), never the pause list; Y backs out to the death
  scene, line back; a key, PRESS E again; Escape opens the pause list and
  closes it; E opens the death list; Start on the death list continues (Duke
  up). Emulated DualShock 4 and Switch Pro pads: the line turns to START,
  but under SDL these emulated identities never report Start at all (an SDL
  probe confirms; the Switch one also holds a phantom left trigger), so
  their Start was not testable this way; the game sees the same PS1 Start
  bit from every pad. `python3 -m unittest discover -s recomp/tests/local`:
  321 tests OK (2 skipped).
- Not covered: the grab and climb-down hints were not triggered in a run
  (string changes only); the second controller in a two-player game.
- Manual: the death entry, the controller table (Start), the gamepad
  KEY BINDINGS paragraph and the climb-down hint.

Closeout, 2026-12-04: User accepted. Done.

### D19Z12 - Cursor on the game over screen after MAIN MENU

**Status: Done, user-accepted 2026-12-10. Filed 2026-12-08. Dependencies: D19Z6.** Choosing MAIN MENU
from the pause list in a running game shows artwork with a CONTINUE prompt on
the way to the title, and the mouse cursor is not available there (no dart, no
click).

Research, 2026-12-08 (code and notes, not captured yet): the pause list's MAIN
MENU sends the original's own main-menu code (`game_menu.cpp`,
`pause_screen=main_menu_code`), which passes through the original game over
screen, game mode `0x800bcbb0` = 3, before PRESS START (note 150's table:
Pause MAIN MENU YES, mode 3, Enter: PRESS START; note 153 kept the death
list's QUIT on the same route). The pointer policy is `pc_input.cpp`:
`cursor_show()` shows the dart only when `cursor_menu` is set (our own pages,
or the `front` screens in `input_pad()`: the intro and PRESS START) or in
running play; mode 3 is neither, so it is None, and the left click is read as
Enter only on `front` screens. The key path already treats mode 3 as a menu
(`menu_screen()`: game over, CONTINUE on Enter / Cross); the pointer path does
not.

Likely fix: in `input_pad()` treat mode 3 as PRESS START is treated (the dart,
a click as Confirm). Check first that mode 3's movies (VICTRY, CREDIT, KILT,
note 281) stay cursor-free. Acceptance: the dart shows and a click continues on
that screen, from the pause MAIN MENU and the death list's QUIT TO MENU;
movies keep no cursor; Vanilla unchanged.

#### Work log 2026-12-10 - the dart and a click on the game over screen

- `pc_input.cpp` `input_pad()`: mode 3 now counts as a click-as-Enter screen,
  as PRESS START does. The dart shows (`cursor_menu`) and a held left click
  is the Confirm key, which `menu_screen()` already makes Cross there
  (CONTINUE). While an MDEC movie decodes (`mdec_recently_active(30)`, 30
  fields without a decode; a movie decodes at least 15 images a second), the
  screen counts as an intro (`cursor_intro`): no dart, and a click still
  skips as Enter, as D19Z5 does over the opening movies. Vanilla returns
  before this code, so it is unchanged.
- Found while checking the movies: the campaign ending (VICTRY, KILT,
  CREDIT) plays from the statistics screen's exit, `0x80028124`, in mode 2,
  and then goes straight to the title (mode 0); it never enters mode 3. So
  in normal play the ending movies are not on the mode 3 path. The MDEC
  guard covers the mode 3 replay selector (`0x800c3d80`, note 281), in case
  anything plays a movie there.
- `ttk-input-test`: a held click on mode 3 is Cross, with and without a
  movie decoding. The test target had stopped linking since D71 / D61
  (`wall_press_*`, `level_current` missing from its stubs); stubs added.
- Offscreen (private profile and cards, test input uncaptured;
  `recomp/analysis/d19z-mouse/t18.py`, `t19.py`, local): pause MAIN MENU YES
  -> game over art (mode 3): the dart matches exactly at two positions; a
  click there reached PRESS START in 7.8 s. Ending: `goto 29`, `endlevel`,
  statistics CONTINUE: no dart in 5 of 5 shots over VICTRY / CREDIT (mode 2),
  then PRESS START. Regressions: D19Z5's `t13.py` (no cursor over the boot,
  intro and splash; clicks reach PRESS ENTER) and D19Z3's `t12.py vanilla`
  (nothing drawn) pass.
- Not checked in game: the death list's QUIT TO MENU route. The offscreen
  lab could not kill Duke (the `hurt=` test word did not land uncaptured,
  and a health write does not start a death). By code it ends on the same
  screen: `Final::DeathQuit` sends the original's quit event, which note 153
  recorded as game over (mode 3) then the title, and the new rule reads only
  the mode. Not checked on the real display.

#### Work log 2026-12-10 (revision 2) - the game over screen is our own page

- Playtest of revision 1: the dart and click worked, but CONTINUE did not
  light blue under the pointer (the original drew it). The user decided that
  menu changes always make the screen one of our pages (now in `AGENTS.md`):
  our pages are what removed the original menus' input latency.
- Mode 3's handler `0x800283a0` read from the owned executable: a nonzero
  movie selector `0x800c3d80` plays that movie and returns; otherwise a set
  leave flag `0x800beb1c` is cleared and starts a 300-field wait
  `0x800d2674`, the art is drawn (`0x8001fe60`), and once the wait is over
  the CONTINUE prompt (prompt helper `0x8008411c`, Cross, text `0x19`) is
  drawn and a Cross press read from the pad records sets the flag and
  returns 1 (the title follows); the flip `0x8001fcbc` ends the tick.
- `game_menu.cpp`: `Page::GameOver`, opened at the handler's flip (return
  address `0x8002856c`), as the statistics page (D20B). It takes over the
  wait and holds the original's, so the original never draws its prompt or
  reads the pad; if its prompt comes first (no wait left), the text hook
  blanks it and the held wait, read again right after, skips the pad read.
  Our page draws the same prompt through the original helper (the PC key,
  blue under the pointer, a hotspot); Enter or a click on CONTINUE sets the
  flag and returns the original's 1 from the flip. Escape does nothing, as
  Triangle in the original. Only functions listed in the game config take
  entry hooks, so the page uses the hooked flip and text call; no codegen
  change, savestates stay valid. The movie replay path (selector set) is not
  ours: there `pc_input.cpp`'s mode 3 rule from revision 1 still applies (no
  dart while a movie decodes, a click skips).
- Offscreen (`t20.py`, local): our layout (page 16, one prompt hotspot); the
  dart is plain off CONTINUE and in its hover art on it; the label blue under
  the pointer and gold off it (shots); a click on CONTINUE and Enter each
  reach the title at once. A click elsewhere on the art no longer continues,
  as on our other pages. D19Z5 `t13.py` and Vanilla `t12.py` pass.

#### Work log 2026-12-10 (revision 3) - the art restored under the prompt

- Playtest of revision 2: after switching to a PlayStation controller the
  Cross button drew over the Enter key. Cause: the game over screen draws
  into one buffer that is never cleared (draw context 2, VRAM (0, 0),
  512 x 240; the art is drawn once), so anything drawn there stays. The
  original never changes its prompt; ours does (device, hover), and the
  wider Enter key showed around the Cross. Confirmed offscreen: with the
  prompt left out after 30 images, CONTINUE stayed on screen.
- `game_menu.cpp`: when the page opens, the art under the prompt (a band of
  208 x 30, menu units -104..104, 76..106) is kept from VRAM
  (`gpu_vram_peek`, before any prompt reaches it), and each image it is
  loaded back just before the prompt draws (`Guest::vram_load`: GPU load
  packets in the glyph ring, 2 rows each for the 255-word packet limit,
  linked after the prompt so they run first).
- Offscreen: with the prompt left out after 30 images the art is whole again,
  no seam; hover (dart and blue label), a click and Enter on CONTINUE pass as
  before. The controller switch itself was not reproduced offscreen (no pad
  there); the restore covers any change of the prompt.
- Closed out 2026-12-10: User accepted.

### D19Z13 - True proportions and an orange frame for the save, load and level pictures

**Status: Done (user-accepted 2026-12-23). Dependencies: D19Q (SAVE GAME), D08A60 (the frame), D08G10 (LEVEL SELECT).**
The user reported that the preview on SAVE GAME and LOAD GAME makes Duke look
short and wide, and asked for the accepted mission inventory border around
the picture there and on LEVEL SELECT, in the orange of the menu text. Modernized only.

**2026-12-23 - built.**
- **Cause of the stretch:** since D17AR3 a preview taken while redraws are shown
  is cut from the presented image, 4/3 of its height wide. The game's pixels are
  not square (512 columns by 240 lines across 4:3), so that kept 5/8 of the 4:3
  width and drew it across the whole picture: 1.6 times too wide. The cut now
  goes by columns (`gl_renderer_grab_presented_argb`), and a new preview
  carries a 4-byte mark after its pixels, which older builds ignore.
- **Existing saves:** `slot_picture.h` corrects an unmarked preview as it is
  read; no file is rewritten. The lost sides cannot come back, so it shows the
  full width and the lower 5/8 of the height. Previews in the game's own 15-bit
  colors came from the other path, were always right and stay whole. Used by
  LOAD GAME, SAVE GAME, their questions, the picture kept from a loaded slot,
  and the F7 panel. LEVEL SELECT's pictures were already right.
- **Also found:** a quick save in widescreen after a load could store a picture
  from before that load (the read used an old attachment of a texture made
  again). Now it shows the saved moment.
- **Frame:** `hud_frame.h` gained a bare box and an orange sampled from the menu
  font. It goes round the page between heading and prompts and round the
  picture, on SAVE GAME, LOAD GAME, OVERWRITE, DELETE, LOAD THIS GAME?, LEVEL
  SELECT, GO TO and the difficulty page opened from LEVEL SELECT (a new game's
  is unchanged). LEVEL SELECT's list moved 9 units right and its picture is
  slightly smaller to make room.
  The user wanted the picture framed, not the page: the page frame is removed, and
  with it every layout change (list, picture sizes, difficulty page) is back as before.
- **Checked (first build, with the page frame):** every page in private runs at 16:9 (1024x576) and 4:3 (640x480);
  hover, DELETE and the scroll arrow by pointer; menu and quick saves
  matched the screen at 1.0 wide in both shapes (1.6 before); page cost
  unchanged. `ttk-slot-picture-test` (new, portable, in CI) passes.
- **Not checked:** a window larger than 1024x576 (the offscreen display's
  limit; the frame is placed by fractions of the picture), and the F7 panel by eye.
- After the page frame came off: the same pages again at both sizes, nothing overlaps.

2026-12-23: user accepted.

### D19AC - Crash on opening OPTIONS from the pause menu

**Status: Done (user-confirmed 2026-10-30, [note 328](documentation/328-d19ac-options-crash.md)). Related: D19AB.**
User (2026-10-30, 07:23): after an F7 load of UI slot 11 (also slot 2),
Escape then OPTIONS crashes the game, every time, even after waiting about
30 seconds. Cause: five SIGSEGV core dumps, all in `game_menu_input` at the
mouse-wheel slider check. On the OPTIONS list `screen` is -1, and D19AB's
`view_slider(screens[screen].rows[cursor])` dropped the old `screen==2`
short-circuit, so every menu tick read `screens[-1]`, heap memory before the
vector; it crashed whenever that memory held an invalid pointer. Fix: guard
with `screen>=0`. Reproduced offscreen on the previous build (5 of 6 runs
died, same stack); fixed build 10 of 10 survived on UI slots 11 and 2 with
the OPTIONS list confirmed open. Remaining: user playtest.

### D19AD - GAME SPEED out of the Modernized menus

**Done (user-accepted 2026-12-01).** User accepted. Opened 2026-12-01 during the D19B playtest. The user found the
GAME SPEED slider (ADVANCED > ORIGINAL GAME) had no visible effect. Read from
the original's apply routine `0x80089920`: with d = GAME SPEED - 50 it sets
Duke's animation rate base `0x800c3c80` = 4600 + 14d (read into `player+0xb0`
at `0x80041478`, plus `player+0x8a2`; a fixed 0x1000 in the frontend and the
attract demo, flag `0x800bda74`) and the enemies' `0x800c3d14` = 5350 + 14d
(doubled on difficulty 3, capped at 7168; into each enemy's `+0xb0` / `+0xb2`
at `0x80065138`). So it scales animation playback about 13-15% either way, not
the game clock. In Modernized, Duke's movement runs at its own pace, so the
row promises more than it does, and values away from 50 would put
animation-timed Modernized work (the held-fire clock, mantles, ladders,
landings, jumps) out of step. The user chose to take it out of Modernized.

Scope: measure first (Duke's rate and run distance, an enemy's rate, at 0 /
50 / 100 in Modernized and Vanilla); remove the row from the Modernized
ADVANCED page; hold the value at 50 in Modernized as the original controller
layout is held (a card saved at another value must not apply there); Vanilla
keeps the original GAME SETTINGS slider and the card's value.

**Acceptance:** measured effect recorded; no GAME SPEED row in the Modernized
menus; Modernized plays at 50 whatever the card holds; Vanilla's slider and
saved value unchanged; GAME_MANUAL updated.

#### Work log 2026-12-01 - removed from Modernized, held at 50

- Measured offscreen (level 1, private cards; the setting and the two rates
  written as `0x80089920` leaves them for 0 / 50 / 100): Vanilla Duke's
  `+0xb0` 3900 / 4600 / 5300 and his run distance over a fixed hold
  2534 / 2517-2572 / 3442 forward (1807 / 1744-1772 / 2465 back): about a
  third faster at 100, barely different at 0. Modernized before the hold
  would have changed only animations: its run distance stayed about 2400 at
  every value (its own pace).
- `game_menu.cpp`: the GAME SPEED row is gone from ADVANCED > ORIGINAL GAME
  (now RED DOT only; its apply / read paths and `pending_speed` removed).
  `hold_game_speed` (every image, from `game_menu_frame`): when the setting
  `0x800c3fa0` is not 50 or Duke's base `0x800c3c80` is not 4600 (a memory
  card applies its own value through the same call), the setting is written
  50 and the original's `0x80089920(50)` is called, so the enemies' rate and
  its difficulty-3 doubling come from the original code. The card copy keeps
  the card's value and `card_pack_entry` writes it back for a save, so
  Vanilla keeps it. `game_menu.speed_holds` counts the holds.
- Checked: written 0 and 100 returned to 50 and 4600 at once (3 holds), run
  distance unchanged; Vanilla still 3900 / 5300 and the faster run at 100;
  ADVANCED ends with RED DOT (offscreen shot). GAME_MANUAL updated.
- Not checked: a memory card actually saved at another value (the unpack
  path is the same call the hold answers).
- Closed out 2026-12-01: User accepted.

### D19AE - Menu text that fits and reads whole

**Status: Done, user-accepted 2026-12-02,
[note 594](../documentation/594-d19ae-menu-text.md). Dependencies: none.
Related: D69 (US English), D19N, D19F2.** Intake 2026-12-02. Some menu text reads as cut
off or abbreviated, which is jarring: the user named the DISPLAY row FPS as
reading that way.

Sweep every Modernized menu page (title pages, OPTIONS and every settings
page, KEY BINDINGS, pause and death lists, LOAD / SAVE GAME and their
prompts, statistics, notices the menus raise) for:

- labels, values and descriptions that are clipped, wrap past the two
  description lines, overlap another element or the scroll bar;
- wording that looks truncated or cryptic even when it fits (abbreviations
  such as FPS, short value names, descriptions cut to fit);
- descriptions that no longer say what the row does.

Replace each with plain wording that fits the row and the two description
lines at the narrowest guest screen the page is drawn on, in the menu fonts
(capitals, the glyphs the font has). Keep the row's meaning, setting keys,
saved values and console names unchanged; label changes that a manual, note
or console help quotes are updated there too. Coordinate spelling with D69
(US English) if both are open.

Acceptance: a list of every string found and what it became (with the page);
offscreen screenshots of each changed page showing the text whole; the user
reviews the wording; `check_jobs.py`, `check_repo.py` and the unit tests pass.
No behavior changes.

Work log, 2026-12-02: a test-only text audit (`text_audit()` in
`game_menu.cpp`, `DNTTK_MENU_TEXT_AUDIT=<dir>`) measures every settings row's
label, values and description (with NEXT LAUNCH), every KEY BINDINGS label and
hint, and candidate strings from a file, in the menu's own font on the 512 x 240
guest screen (the same at 16:9 and WIDESCREEN OFF). Found: RESOLUTION and DRAW
DISTANCE (NEXT LAUNCH) descriptions lost their last line; five KEY BINDINGS
hints were wider than the description width, FREE LOOK's wider than the whole
screen (cut at 4:3); many abbreviated or cryptic strings. 59 entries changed
(the full list is in note 594): FPS is PERFORMANCE STATS, FIRST-PERSON FOV is
FIELD OF VIEW (value 90, no DEG), VSYNC is VERTICAL SYNC, PAD LOOK STICK LOOK,
DEADZONE STICK DEADZONE, MASTER MASTER VOLUME, MODE SOUND MODE, JUMP WALLS
WALLS MID-JUMP, HELD CROUCH CROUCH TOGGLE, GRAB 2 SECOND GRAB, the monitors'
TTK ORIGINAL, the ACTION PERSPECTIVE descriptions say they apply in first person
play, and the TWO PLAYER hints drop P1 / P2. Keys, saved values and console
names unchanged; GAME_MANUAL.md updated. Evidence: final audit 482 ok;
before/after offscreen shots of every row (135 each) and 4:3 shots, all text
whole; unit tests 300 OK (2 skipped). Open: PREVIOUS MISSION ITEM and ORIGINAL
STRAFE RIGHT pass the label margin but draw whole (kept); the TWO PLAYER hints
were measured, not seen. The user reviews the wording.

Closed out 2026-12-02: User accepted. The two long KEY BINDINGS labels stay as
they are.

### D19AF - Wider inline menu sliders

**Status: Done, user-accepted 2026-12-02. Dependencies: D19Z, D19F2. Related: D19X, D19Y.**
Intake 2026-12-02. The inline sliders on SOUND, CONTROLS and DISPLAY are
about 100 px long at 1024 wide (a tenth of the screen): every row reserves
the widest value, ORIGINAL, after its bar. The user wants them wider, not
thicker: art, thickness and knob stay.

Option A (first try, the user's choice): the value goes in the value column,
right-aligned in one slot shared by every inline slider (sized to the widest
number they show), and the bar runs from just after it to the rows' right
edge, clear of the scroll bar. Bars on every page start and end at one place.
FIELD OF VIEW and CAMERA DISTANCE keep their wide line; MUTED stays as it is.

Option B (fallback if A does not read well, the user's design): label and
value on the slider's first place, a full-width bar on its second; FIELD OF
VIEW and CAMERA DISTANCE take the same two-place layout.

Acceptance: matched before/after offscreen shots of SOUND, CONTROLS and
DISPLAY; mouse drags follow the new bar; keys and wheel unchanged; Vanilla
unchanged; the user judges the look on the real display.

Work log, 2026-12-02: option A in `game_menu.cpp` (settings page draw). The
inline slider's value is drawn right-aligned in the value column inside a
slot shared by every inline slider (`number_slot()`: three of the font's
widest digit, or that digit as d.dd, whichever is wider), and its bar runs
from 8 units after the slot to the rows' right edge (where ORIGINAL used to
end, clear of the scroll bar). The mouse target follows the bar. FIELD OF
VIEW and CAMERA DISTANCE keep their wide line; MUTED, art, thickness, keys
and wheel unchanged. Evidence: matched offscreen before/after shots at
1024 x 576 of SOUND, CONTROLS (top and end) and DISPLAY's end
(`research/before-after/d19af/`, local): the bars grew from about 100 px to
about 190 px; a drag to a quarter of MASTER VOLUME's target set 20. Not
verified: the real display at 180 Hz, 21:9 and 4:3. Option B remains the
fallback.

Work log, 2026-12-02 (alignment pass): an inline slider takes one row place,
as every other row (the original's tall disc needed two; the 12-line knob fits
one), and FIELD OF VIEW and CAMERA DISTANCE two (label line, bar line), so the
empty lines under the sliders are gone; SOUND and CONTROLS now fit on one page
without a scroll bar. The value slot is measured once per page from every value
its inline sliders can show (`slider_value()`), so on SOUND "100" starts at
the value column and the bar starts 9 units earlier; the gap before the bar is
6 units. The slider's mouse target stays inside its row. Evidence: offscreen
shots at 1024 x 576 of SOUND, CONTROLS and DISPLAY with hotspot outlines (no
overlap), a drag to a quarter of MASTER VOLUME set 20.

Tried and reverted, 2026-12-02: FIELD OF VIEW and CAMERA DISTANCE inline as
well. CAMERA DISTANCE's ORIGINAL set DISPLAY's value slot, which left both
bars about 120 px long at 1024 wide; the user chose to keep their wide line
(option 4 of: steps 0-48, 0 for ORIGINAL, keep ORIGINAL, wide line).

Closed out 2026-12-02: User accepted. Option B was not needed.

### D19AG - Gamepad bindings in KEY BINDINGS, chosen by device icon

**Status: Done, user-accepted 2026-12-02, [note 596](../documentation/596-d19ag-gamepad-bindings.md); opened 2026-12-02. Dependencies:
D19G, D09, D19F1. Related: D09A (two-player seats), D19F3 (real Xbox pad).**
User request: OPTIONS > CONTROLS > KEY BINDINGS only lists the keyboard and
mouse; the gamepad must be rebindable there too. Today the pad's map is fixed
in `pc_input.cpp` `controller_frame()` (Cross / A jump, Circle / B crouch,
Square / X use, Triangle / Y holster, R2 / RT fire, L2 / LT grab, L3 walk,
R3 quick kick, L1 / R1 weapons, D-pad items and jetpack, SELECT / VIEW
first or third person).

The KEY BINDINGS row's `>` is replaced by two device icons, original art
in the D19F style: a keyboard and one gamepad. The gamepad icon follows the
pad type D19F1 already reads from SDL: the original gray PlayStation pad
(the first model, no sticks) for PS3 / PS4 / PS5 pads, an Xbox pad for any
other (Xbox pads, and Steam controllers and the Steam Deck, which Steam
Input presents as an Xbox pad); with no pad connected, the type used last,
Xbox if none. CHANGE (Left / Right) picks keyboard or gamepad; the device
last used is picked when CONTROLS opens; CONFIRM opens that list, and a
click on an icon opens it directly. The unpicked icon is drawn in a dimmed
palette; on the highlighted row the picked one is underlined in the row's
blue.

One gamepad list and one map for every pad (decided 2026-12-02): SDL
reports buttons by position, so a binding means the same button on any pad,
and only the glyphs change, live, with the pad connected. The list holds the
same actions and sections as the keyboard list. Each row shows the connected
pad's own button glyph: a PlayStation pad the disc's symbol buttons and new
L1 / R1 / L2 / R2 / L3 / R3 / SELECT / START, an Xbox pad the D19F1 A B X Y
and new LB / RB / LT / RT / LS / RS / VIEW / MENU; the D-pad arms are
shared. The second player's pad (D09A) uses the same map unless the user
wants the seats to differ.

Switch Pro pads (added 2026-12-02): SDL3 reports buttons by position, so the
bottom button jumps on a Switch Pro pad as on any other and the one map
holds; only the letters differ. SDL3 reports a Switch Pro or Joy-Con pair
as its own pad type, and those pads get their own glyphs: the letters
Nintendo prints at each position (B bottom, A right, Y left, X top) in plain
white on the round buttons, L / R, ZL / ZR and + / - (for START / SELECT);
sticks and D-pad shared. Their gamepad icon is a Switch Pro variant of the
Xbox icon (same shape and dark body; face buttons plain light gray, - / +
beside the center button), since the two outlines are nearly the same. The
prompts (D19F1) switch to this set too. Tests use `tools/local/virtual_pad.py`
with a Switch Pro identity. Movement stays on the left stick and the look on the right
stick (shown, not rebindable); an unbound row shows a dash. CONFIRM, then
press the new button; a conflict swaps like the keyboard list; DEFAULT
restores the D09 map. START / MENU always pauses and is not bindable. The
heading carries the device icon of the list shown. Vanilla unchanged.

Row pitch: the keyboard list's 14 units, as in the approved mockups (16
remains possible if the glyphs feel crowded on the real display).

**Acceptance:** the user approves the icons and the mockups; every pad action
rebinds, saves, swaps on conflict and plays as bound on a PlayStation pad and
an (emulated) Xbox pad, one map shown with each pad's glyphs; an emulated
Switch Pro pad shows its own letters in the list and the prompts; DEFAULT restores the D09 map; the keyboard list and
Vanilla unchanged.

Work log, 2026-12-02 (mockup, In progress): draft art by
`recomp/analysis/d19ag/draw_d19ag.py` (local until approved; it reuses the
D19F generator's palette, outline, bevel and grain): the three 20 x 13 device
icons with dimmed versions, and 28 pad glyphs (shoulders, triggers, stick
clicks, stick directions, D-pad arms, SELECT / START, VIEW / MENU). Mockups
composited into offscreen captures of the dev build (a paused level, so the
backdrop is identical in every frame; the value column repainted from a
backdrop plate built from 77 captures; prompt bars from the same pages
captured with PROMPT ICONS on PLAYSTATION and XBOX) at the game's sprite scale.
Published to the D19F artifact for review.

Work log, 2026-12-02 (art revisions): the stick, VIEW and MENU glyphs use
the round buttons' circle (flat runs on every side, no corner points);
PlayStation SELECT is a plain rectangle and START a right-facing triangle,
no legends, about the size of L1 / R1.

Tried and reverted, 2026-12-02: the pad icons redrawn as 25 x 14 hand-drawn
silhouettes (dipped top and long grips; rounded top, lower belly, round
offset sticks), with the keyboard resized to match. The Xbox one read as a
different console's pad; the user preferred the earlier pads and keyboard,
which are back.

Work log, 2026-12-02 (one gamepad entry): the separate PlayStation and Xbox
entries were dropped. The row shows the keyboard and one gamepad icon in the
connected pad's look; one list and one map; mockups updated.

Work log, 2026-12-02 (Switch Pro): ten draft glyphs (A B X Y, L R, ZL ZR,
+ -) in `draw_d19ag.py`; the gamepad list mocked with a Switch Pro pad (its
prompt bar built from the Xbox capture with each glyph replaced by the
letter printed at that position).

Work log, 2026-12-02 (Switch Pro icon): `dev-switch` (and its dimmed form)
drawn from the approved Xbox icon; the KEY BINDINGS row and the gamepad list
heading mocked with it.

Work log, 2026-12-02 (built, Needs playtest): the art is tracked
(`draw_pc_prompt_icons.py`, 42 new PNGs in `assets/ui/prompts/`, compiled into
`prompt_icons.inc` with a palette each and the Switch prompt set); the pad map
(`pad_bindings.def`, `pad_binds[]` read by `controller_frame()`, presses doing
what their keys do), schema 88 `pad_bindings` (`pad_input.py`, run.py
`DNTTK_PAD_BINDINGS`, the menu side file), the row's icons, the gamepad list,
button capture (fresh presses only; the menu ignores the pad meanwhile and for
20 fields after), swap, DEFAULT, and Switch Pro detection in prompts and list.
`virtual_pad.py` gains a Switch Pro identity. Offscreen with emulated Xbox,
DualSense and Switch Pro pads (the machine's own Sony pad hidden from the lab
launch so the emulated one held the gameplay seat): binding JUMP to East
swapped CROUCH to South (message and side file), Start canceled, the stick
row refused, DEFAULT restored; the Switch Pro list and prompt bar showed its
letters, CONTROLS opened on GAMEPAD after a pad press. The text audit, extended
with the list's strings, passes for every new string (the PREVIOUS MISSION ITEM
and ORIGINAL STRAFE RIGHT keyboard labels were already over and stay). Tests:
312 unit tests OK; `ttk-input-test` with a D19AG block. Not seen: the real
display, a real Xbox or Switch Pro pad. [Note 596](../documentation/596-d19ag-gamepad-bindings.md).

Work log, 2026-12-02 (mouse hover): the user's look found the row's icons did
not answer the mouse as the other values do. Hovering an icon now selects the
KEY BINDINGS row (its label blue) and that icon stands out (bright, underlined,
the other dimmed) until the mouse leaves; checked offscreen with the pointer.

Closed out 2026-12-02: User accepted.

### D19AH - SIDEARM RETURN help line names climbing

**Status: Done (user-accepted and closed 2026-12-02). Dependencies: D08J7C.**
The OPTIONS > ADVANCED > ITEMS row SIDEARM RETURN (D08J7C, D66E) sits among
the item options, and nothing on it says that it only acts after climbs:
ladders, chains, poles, climbing walls, ledge hangs, armed drops, pull-ups and
mantles. The user asked for the climbing use to be clear while keeping the
phrase.

Acceptance: the row keeps the label SIDEARM RETURN, its help line names
climbs and fits the menu; settings key, variable, launcher flag, terminal
`--settings` and the manual unchanged. Vanilla unchanged (the row is
Modernized only).

#### Work log

- 2026-12-02: first tried the label CLIMB SIDEARM RETURN with the new help
  line; the user chose to keep the label SIDEARM RETURN and the new help line.
- 2026-12-02: help line AUTO: ON CLIMBS, YOUR WEAPON COMES BACK WHEN YOU STOP
  FIRING (`recomp/src/ttk/game_menu.cpp`). Evidence (offscreen, real GPU,
  private profile and cards): the D19AE text audit, 556 strings: the help
  line wraps to two lines, widest 362/384 units, no new failures; a 16:9
  screenshot shows the ITEMS group. Unit tests 316 pass (2 skipped);
  check_repo passes. Not verified: the real display.
- 2026-12-02: User accepted. Closed.

### D19AI - Sound test page

**Status: Done (user-accepted 2026-12-10). Dependencies: design artifact approved first (done).**
A Modernized page that lists the game's sounds and plays each one, cycled
with Left / Right (and the mouse), so the player can browse and listen to the
whole set. It starts as a design: a private artifact mock-up of the page
(where it lives in the menus, layout, what each entry shows: bank and index,
a name where one is known, length) for the user to approve before any
runtime work. Research input: the console's `sfx ID` (bank<<12|index) already
plays any effect; the hidden developer sound-test level (index 31, D61B)
shows what the developers had; level-specific banks may only be resident in
their own level, which decides whether the page lists every bank or the
loaded ones. Retail audio stays local: the page plays the owned disc's
sounds and the design artifact carries no audio.

Acceptance: the user approves the design artifact; the page then plays every
listed sound with correct volume through the SOUND settings, returns cleanly,
and does not disturb a game in progress; Vanilla unchanged.

Waiting use (2026-12-06): D36Q's time slip stays silent until this page
exists; its sound is chosen here. Candidates already recorded (local,
`recomp/analysis/d36q/clips/`): 0x7005 (leading contender), 0x7001,
0x700a, 0x3000, 0x000f; 0x7009 is a Duke death sound, ruled out. Survey lessons: one id per savestate reload (a looping sound masks
the rest), `PSX_TRACE_HISTORY=1` for the audio tap dump, one dump per 95 s.

**2026-12-07 - design artifact (for approval).**

- Private design canvas "D19AI - Sound test page (design)" with three
  artboards: A, the recommended page (the current level's loaded sounds:
  id, group and index, a name where known, length; Left / Right a sound,
  Up / Down or a group chip a group, Enter replays, mouse on the arrows and
  chips); B, the same with a LEVEL selector that loads another level's bank
  (title menu only); and the entry as the last row of OPTIONS > SOUND. No
  audio in the artifact.
- Research input (`recomp/analysis/d19ai/table.py`, offscreen, the live
  table at `*0x800c39c4`: 29 groups of {count, entries}, 16-byte entries,
  byte 4 bit 0x80 disabled): groups 0-7 are in every level (108 sounds; the
  boss level THE REAPER keeps 0, 1, 2, 6, 7); each level adds two or three
  groups of its own (8-25) and the gadget group 28 (11 entries, some
  disabled per level). Totals: TIME TO KILL 141, DUKE HILL 149, GOLD AND GUNS
  and RESISTANCE IS FEUDAL 135, CHALLENGE STAGE 1 121, THE REAPER 101.
- Open for the user: A or B; whether disabled ids are listed (dimmed) or
  skipped; names (only the menu group, the gadget group and 0x7009, a Duke
  death, are known).

**2026-12-10 - playable design artifact; choices made.**

- Private artifact "D19AI - Sound test, playable menu": OPTIONS > SOUND >
  SOUND TEST drawn at the menu's own 683x240 with the game's fonts (TTK Big
  and Medium Italic, CLUT 225 / 226, the heading and hint ramps), our prompt
  keys, slider and scroll-bar art. Local sources:
  `recomp/analysis/d19ai/menu-sim/` (`make_fonts.py`, `make_icons.py`).
- Choices: the list layout (KEY BINDINGS style); moving is silent apart from
  the menu click, Space (the prompt; Enter too) or a click plays; sounds switched off in the
  level are listed dimmed; menu sounds on.
- Way in: the last row of OPTIONS > SOUND, SOUND TEST, with a new 20x13
  speaker icon in the KEY BINDINGS device-icon style, on the row only (`dev_speaker`, drawn
  with `draw_pc_prompt_icons.py`'s helpers; not yet in the tool).
- Page: columns ID, NAME, SECS, VOL (% of 16383), FLAGS (L loops,
  3 positional, X off), the whole list and its scroll bar inside the 4:3
  menu area (512 wide; program and tone move to the hint); no icon beside the
  SOUND TEST title; S sorts by ID, name or length
  (or a click on the column); V stops; Left / Right jump a group; the wheel
  scrolls a row a notch with the selection under the pointer (D19Z), the
  thumb drags, the arrows repeat; two-line hint with rate, loop and 2D / 3D
  with its hearing distance.
- Table facts from TIME TO KILL's `SND.DAT` (16-byte entries): byte 0
  program, 1 tone, 2 the note played (center 64; note 40 = 11025 Hz),
  4 flags (0x80 off), 6-7 the volume (the D12C `+0x6a` value; note 560
  called it a rate), 12 = 1 for 2D sounds, 13-14 a hearing distance on
  positional ones (8186, 16372 or 32744). 23 of 141 samples loop; no two
  ids share a sample in this level. 13 names given from traced callers.
- Space prompt key redrawn (`draw_pc_prompt_icons.py` `key_space`, re-exported
  `assets/ui/prompts/space.png`): ESC's 18-px cap, the bracket 11 px wide
  and centered (x 3-13, as ESC's legend), its bar a pixel lower (y 6-8); every
  other prompt and menu icon re-exported byte-identical. The game does not
  draw it yet: the build that brings this page adds it to `prompt_icons.inc`
  (`--inc`) and draws the PLAY prompt with it, replacing the old 16-px key.
- Still open: design B (LEVEL selector from the title menu) and a recording
  fingerprint in the hint.

**2026-12-10 - built (Needs playtest),
[note 630](../documentation/630-d19ai-sound-test.md).** The user approved the
playable design artifact.

- Page: `Page::SoundTest` in `recomp/src/ttk/game_menu.cpp`, drawn with the
  game's own text, sprite and menu-art calls like KEY BINDINGS. Way in: the
  new last SOUND row, SOUND TEST, its value the speaker icon; RETURN comes back
  to that row with the SOUND drafts kept.
- List: read when the page opens from the live table (`0x800c39c4`) and the
  bank load's sample addresses (`0x800da730`, set by `0x8006a3ac`); length from
  the sample size and rate, loop from the sample's end flags in SPU RAM. All
  136 enabled TIME TO KILL sounds match the design's disc-derived table.
- Play: `0x8006bbd8(id)` from the menu tick (SOUND EFFECTS and MASTER VOLUME
  apply); stop: `0x8006af44(handle)` only while the handle's object is busy
  with the same id; leaving the page stops it. Five new identity guards.
- Keys: Space / Enter / click play, V stop, S or a column click sort (ID, NAME,
  SECS), Left / Right a group, Page Up / Down, Home / End, the wheel and scroll
  bar, Escape / right click return. New menu keys in `pc_input.cpp` (Space, S,
  Page Up / Down, Home, End) and the pad's Circle for SORT: the pad keeps
  Triangle / Y as RETURN, so SORT is not on Y as in the design.
- Art: `dev-speaker` and `key-s` added to `tools/local/draw_pc_prompt_icons.py`
  (identical to the artifact's), with `space`, as pad pieces in
  `prompt_icons.inc`; the PLAY and SORT prompts draw them on the keyboard's
  prompts. Names without underscores (the font has none).
- Evidence: `recomp/analysis/d19ai/lab/` (local, offscreen): pause > OPTIONS >
  SOUND > SOUND TEST on TIME TO KILL, 141 sounds; Space plays (an SPU key-on);
  loop `1009` plays until V; sorting keeps the selection; Page Down, Right,
  End; Escape returns to SOUND on the SOUND TEST row; play resumes. Lab 2: the
  title's page, mouse row click and column click, scroll arrow, and Escape with
  a loop playing stops it.
- Limits: not heard offscreen (dummy audio): listening, volume and the real
  display are the playtest. Design B (LEVEL selector) and a recording
  fingerprint stay open.

**2026-12-10 - closed out.** User accepted. Done.


### D19AI1 - Sound test: music, voice lines and our own audio

**Status: Done, user-accepted 2026-12-18.** Dependencies: D19AI.


The D19AI SOUND TEST page lists the sounds of the bank the level has loaded
(the sound table, `0x800c39c4`). The music, Duke's voice lines and the audio
the recomp adds itself are not on it.

Scope: search the whole game for audio the page leaves out (music tracks,
voice lines, movie sound if it fits, sounds of other levels' banks, and our
own sounds such as the D36Q time slip and the menu sounds), then add them to
the page in the D19AI style: grouped so they read at a glance, each played
through the path the game uses for it. Retail audio stays local; nothing is
extracted into the repository.

**2026-12-17 - built (Needs playtest),
[note 658](../documentation/658-d19ai1-sound-test-sources.md).** Selected and
worked through to a playtest build; the user added the movies' sound to the
scope during the work.

- Search: music (`MUSIC1.IDF` channels 1-5 through the table at
  `0x800c26b8`; channels 6-8 are digital silence), the eight movies' XA sound
  (table `0x800c6764`; all on file 1 channel 1, ten sectors a frame), Duke's
  396 lines (table `0x800c0dac`, DISM01-50), the other levels' banks (32
  `SND.DAT`, 332 distinct samples, 199 beyond TIME TO KILL's) and the
  recomp's own cues (night vision, bio mask, piano). The D36Q slip is silent
  (its sound is chosen with this page); the menu move sound is bank `0001`.
- Page: six sections (LEVEL, MUSIC, MOVIES, VOICE, RECOMP, OTHERS) in a row
  under the title; Tab / Shift+Tab, pad R1 / L1 or a click; new `key-tab` pad
  piece at the row's ends (`draw_pc_prompt_icons.py`, re-exported
  `prompt_icons.inc`). VOICE headed by file, NAME the one level that plays a
  line or NO CALLER FOUND (note 560's static pass), R for repeatable lines;
  OTHERS headed by level, the loaded bank's samples left out. Seven rows
  (the section row took the eighth).
- Play: the level's bank through the game's call as before; the rest through
  one host voice (`src/ttk/sound_test_audio.cpp`): XA from the owned disc via
  the runtime's XA decoder at the MUSIC / SPEECH slider or the movie player's
  fixed `0x2ccc`; other banks' ADPCM with the framework SPU's decoder and
  Gaussian interpolation at the game's voice volume; our cues at SOUND
  EFFECTS. No CD command, SPU voice or guest write. `ttk_audio_add_mix`
  replaces the single extra mixer slot (D19AJ's click and this voice).
- Lab (`recomp/analysis/d19ai1/`, local, offscreen): 752 sounds; every
  section plays and V stops it; Escape with a line playing stops it within
  one mix call; section wrap, sorting, Left / Right; the title: the same
  bank, no native music (drive state 0), sections by click, the STOP prompt.
  All 17 native tests pass (`ttk-controls-test` given two link stubs for
  D19AM's `title_vista_live` and `loading_logo_shows`).
- Limits: not heard offscreen (dummy audio); listening, levels and the real
  display are the playtest.

**2026-12-18 - playtest fix: the music under the title's vistas.** The user
reported a track glitching or cutting out when the title's vistas changed
level (a loading screen) behind the page. Cause: the test voice was mixed
into the game's own mix, clocked by the emulated machine; a vista load
fast-forwards the machine with its audio held or resynchronizes its audio
clock, which reset the voice. The voice now has its own SDL 3 stream (SDL
mixes it with the game's in real time), decoded up to 8 s ahead from the menu
tick, its gain following the sliders and MASTER VOLUME each tick (the SPU main
volume left out). Also: the list is read again when the loaded bank changes
under the page (held 30 fields), keeping the selection and the playing sound.
Lab 3 (title, vistas every 4 s, 90 s of track 1 through 6 level loads): never
under 7.8 s queued, 5 bank re-reads; lab 1 again passes in a level.

**2026-12-18 - the title's sound fades under the page.** User request: opened
from the main menu, the page fades out the background (the vista level's
sounds) and fades them back in on leaving. Framework: a host page gain in the
SPU mix (`spu_set_page_gain` / `spu_set_page_keep`, `runtime/src/spu.c`), a
second glide beside D19AM's voice gain. It covers the voices and their
reverb send, except the voices the page's own LEVEL sound keyed on (read
from the key-on latch). It fades over 400 ms on the title only (game mode 0).
At gain 1 the mix is unchanged. Patch exported; a clean pinned checkout plus
the patch matches all 94 framework files. Lab 4 (SPU output peak): title mean
1,400, down to 0 in 400 ms, under 70 on the page; a LEVEL sound at full
level (mean 10,400); back to 1,400 after leaving.

**2026-12-18 - closed out.** User accepted. Done.

### D19AI2 - A complete sound test

**Status: Done, user-accepted 2026-12-19.** Dependencies: D19AI1.

The SOUND TEST page (D19AI, D19AI1; notes 630 and 658) still leaves sounds out
or plays them differently from the game, so it cannot be trusted as the full
list. Found on 2026-12-19: HOLY TERROR's nave choir is the level's ambient
loop `16003` (LEVEL GROUP 22: 2D, loops, a 1.9 s held chord), which the level
plays at SPU pitch `0x100`, while the page's row carries the bank's note 7
(about `0x98`, some 9 semitones lower), so on the page it is likely heard
lower and slower than in the church and is hard to recognize. The user
reported not finding it among the looped entries.

Scope:

- A true sound test: every sound of the game listed, from every level's bank
  as well as the shared groups, the music tracks, the movies' sound, Duke's
  lines and the recomp's own cues; one entry per distinct sound, with where it
  plays (level, and room or situation where traced) and a name where the code
  that plays it is known.
- Each sound played the way the game plays it: the pitch, volume and loop the
  level's own code uses (ambient loops, positional sounds, pitch-varied
  sounds), not only the bank's default note. Measure the in-game pitch of each
  level loop (SPU voice state in the lab) and check the page against it.
- Page Up / Page Down repeat while held, at the page's arrow repeat speed
  (D19AJ), as well as single presses.
- Retail audio stays local; nothing is extracted into the repository.

**2026-12-19 - built (Needs playtest),
[note 661](../documentation/661-d19ai2-complete-sound-test.md).**

- Cause: the game's pitch is linear. The voice setup `0x80068690` writes
  the SPU pitch register (`0x800bb2cc`) with (note + value) * 23. Value
  `0x40`, the default every call but `0x8006b73c` stores, is 4 plus a random
  0-7. The page used 44100 * 2^((note - 64) / 12) Hz, right only near note
  40. LEVEL rows played through the game's call (right pitch, wrong SECS),
  but OTHERS' host voice used the formula. Outside HOLY TERROR the choir
  (`16003`, note 7) is an OTHERS row, and it played at about `0x98` instead
  of `0xFD`-`0x104`. In the nave the level's choir voice measured `0x100`;
  no traced sound call starts it (an ambient keyed from level data, at the
  default pitch).
- Pitch: rates and SECS from the linear pitch; OTHERS at (note + value) *
  23. A static pass over the executable and the 25 level overlays found the
  sounds the code plays at its own value through `0x8006b73c` (table
  `test_pitches`: `101e` -20 / -23, `6009` +15, random spreads for `6001`
  and the footsteps, and others). A sound the code never plays at the default
  plays at its value: from LEVEL through the host voice, its sample read from
  SPU RAM. The hint names the value.
- A LEVEL sound the game's call refuses (one instance at a time: the choir
  already looping in the nave) plays from SPU RAM at the same pitch.
- Every sound: OTHERS keyed by sample and note (a shared sample at another
  note is its own sound; 372 sounds from 332 samples on the disc): 238 at
  TIME TO KILL (was 199), 791 on the page in all. The hint gives ONLY HERE,
  ONLY THERE, IN n LEVELS or IN EVERY LEVEL.
- Page Up / Page Down: a system key repeat is one more page
  (`note_menu_repeat`), as D19AJ's arrows.
- Diagnostics: `sound_test_sel` (selected id and group, host voice pitch) in
  the menu JSON; `DNTTK_SOUND_TRACE` lines carry a2 / a3; `atlas.Game`
  takes `display=` for a private Xvfb.
- Evidence (`recomp/analysis/d19ai2/`, local, offscreen): LEVEL `16003` in
  the nave plays at `0x103`; LEVEL `101e` (note 40) at `0x1CC`; OTHERS
  `16003` at TIME TO KILL at `0xFE`-`0x101` over four plays. Xvfb at the
  desktop's 500 ms / 33 Hz repeat: Page Down held 2 s reaches the end of
  OTHERS (row 237), Page Up held 1 s climbs 18 pages, one tap one page.
  D19AI1's lab passes again; native suite 17 of 17; local unit tests pass.
- Limits: not heard offscreen (listening is the playtest); where a sound
  plays is per level, not per room; no new names; calls that compute the id
  are left out of the pitch table, `9004`'s state-driven value is drawn at
  random in its range, and pitch bends of a playing sound are not reproduced.

**2026-12-19 - closed out.** User accepted. Done.

### D19AJ - Arrow navigation at EDuke32 speed

**Status: Done (user-accepted 2026-12-05; closed out). Dependencies: D19Z10, D19Z8.**
Source: the user's comparison with EDuke32's menus on 2026-12-04, after
D19Z10. Latency is solved (D19Z8), but stepping through the menus with the
arrow keys feels heavy next to EDuke32, which runs through a list as fast as
the keys repeat; ours seems held to the length of the move sound. Work:
measure EDuke32's arrow navigation (key repeat, the move sound and whether it
stacks) and ours side by side, then give our pages EDuke32's feel: the same
repeat timing for held arrows and the D-pad, every tap a step at once, and the
move sound behaving as EDuke32's does. Scope: every Modernized page that the
arrows step (title, OPTIONS, pause, LOAD / SAVE, KEY BINDINGS, death list,
sliders). Vanilla keeps the original's menus.

Acceptance: side-by-side with EDuke32, held and fast-tapped arrows step our
lists at the same rate and every step sounds; nothing else in the menus
changes (mouse hover stays silent, clicks, back and sliders keep their
sounds); Vanilla unchanged.

Work log, 2026-12-05 (Needs playtest), [note 613](../documentation/613-d19aj-menu-arrows.md):
- EDuke32 (source): a held arrow steps on every system key repeat (its
  menu clears the key and waits for the next key-down); a pad repeats at
  500 ms, then 60 ms; every step plays KICK_HIT as a new instance, up to 8,
  the one furthest along stolen, so fast steps stack.
- Ours before: held arrows used D19B's 350 ms, then a step every 100 ms, one
  per drawn image; title steps and the move sound waited for the guest's
  menu tick (10 a second on the title). The thud (sound 1) has no
  one-instance flag; its voices already stacked, but on that tick's grid.
- Change (title code, no framework edit): arrow key repeats from the system
  are menu steps (`note_menu_repeat`, `MenuKeys::*_reps`; a key held when a
  page opens never steps); the D-pad repeats at 500 / 60 ms; title Up / Down
  act at once; the move sound starts at each step as a host voice
  (`menu_click.cpp`): the original's sample, address, pitch and envelope
  learned from one silent call of its own (effects slider at 1 for that
  call), its volume formula with the live SOUND slider, the framework SPU's
  decode, Gaussian, ADSR and volume math, 8 voices with EDuke32's stealing.
  Slider steps from key repeats do not accelerate. Developer A/B:
  `DNTTK_MENU_CLICK=guest`.
- Evidence (`recomp/analysis/d19aj`, local; Xvfb with the desktop's 500 ms /
  33 Hz autorepeat, the same XTest keys for both games; EDuke32 r10669 with
  only KICK_HIT audible): 3 s hold 84 steps and 84 voices on the title and
  the pause list (before 10); 30 taps 50 ms apart 30 / 30; 18 taps 83 ms apart
  18 / 18; first repeat 501 ms after the press, then a median of 33 ms per
  step. D-pad (virtual Xbox pad, offscreen): tap 1, 1 s hold 10, 3 s hold 43,
  12 taps 12. SOUND slider: a 1 s hold 18 steps, holds stop at the ends.
  Host voice against a guest-played thud: same peak (10188), correlation
  0.997-0.9999 over the attack and body (the original's random pitch draw
  differs by about 1 percent). D19Z10 lab repeated: hover 0 sounds on every
  page, keys, pad, clicks and back as before. Unit tests 321 OK (2 skipped);
  `ttk-input-test`, `ttk-audio-test` pass.
- Limits: one learned pitch (no per-call jitter); real-display feel and the
  side-by-side with EDuke32 wait on the user.

Closeout, 2026-12-05: User accepted. Done.

### D19AK - NEW GAME and SELECT AN EPISODE

**Status: Done (user-accepted 2026-12-10). Filed 2026-12-08.
Dependencies: D19J, D26D.** The title main menu's ONE PLAYER becomes NEW GAME, and it opens
a new screen, SELECT AN EPISODE, listing the three episodes: THE OLD WEST,
MEDIEVAL, ANCIENT ROME.

Research, 2026-12-08:
- The item is `{"ONE PLAYER",Act::OnePlayer}` in the D19J main list
  (`game_menu.cpp`), but the screen draws the game's own string `text_one`
  (0x57) through `say_id` / `hot_id`; the rename draws our label with `say` /
  `hot_label`, as QUIT GAME already does.
- Today it sets one player and opens CHOOSE DIFFICULTY LEVEL
  (`enter_difficulty`, `draw_difficulty`, heading string 0x21), whose Confirm
  hands off to the original difficulty handler that starts the game at
  `level_choice` (`0x800bdeaa`, reset to 0 by the title; the hidden debug LEVEL
  item steps it and takes the same path; that the handler starts at
  `level_choice` is read from that shared path, to confirm live).
- Episodes (note 628, D26D): each opens with a present-day level, then three
  era levels and a boss. E1 THE OLD WEST starts at index 0 (TIME TO KILL),
  E2 MEDIEVAL at 5 (OBEY OR DIE), E3 ANCIENT ROME at 9 (PIG FACTORY); the
  next-level routine `0x80027fc0` carries the campaign on (3 -> 27 -> 5,
  8 -> 28 -> 9). The eras are already named in `savestate_panel.cpp`
  (`level_era`), `level_select.cpp` and the console's episode headings.
- Shape: a new title page (`Page`, `title_page()`), styled as the other D19J
  pages; Confirm writes `level_choice` (after `title_enter` reset it) and
  opens CHOOSE DIFFICULTY LEVEL; Escape returns to the main list; mouse as
  D19Z.

Decision, 2026-12-09: the episodes play out as the level select's episodes
do (D26D, note 628): each starts at its present-day opening (E1L1 index 0,
E2L1 index 5, E3L1 index 9) and the campaign carries on from there. Still to
settle at the start of work: whether episodes 2 and 3 are gated (the original
has no episode lock). Vanilla keeps ONE PLAYER and the original flow.

Work log, 2026-12-10: design mock-up before any game change, in a private
playable artifact (title list -> SELECT AN EPISODE -> CHOOSE DIFFICULTY
LEVEL, keys and mouse). Every label is drawn with the game's own glyphs: the
texture rects from the glyph table at `0x800c3f30` (font 1 menu, 17 rows;
font 0 small, 11 rows) over the disc's FONTS.RAW with CLUT 225 (gold) and 226
(blue), no letter gap, space 15 (menu) and 10 (small), scaled 1.47 x 2.12 to
the 1024x768 presenter shot; fitted to the captured CHOOSE DIFFICULTY LEVEL,
difficulty and title rows within about 1 pixel. The backdrops are offscreen
captures of the live title: the debug port's `wide_shot` leaves out the menu
layer (D19Z8), so it gives a clean picture; the prompt row is lifted from a
matched present/wide pair. Lab scripts in `recomp/analysis/d19ak/` (local).
The episode page reuses the difficulty page's layout (heading at -76, rows
19 apart from -47). Open: episode gating; rows at the difficulty positions or
centered; Escape on the difficulty page returns to the episode page.
Revision 2: the mock-up also shows name options for the second item
([D19AL](#d19al---two-player-renamed-multiplayer)): MULTIPLAYER, DUKEMATCH,
VERSUS and the current TWO PLAYER, drawn the same way.

Decisions, 2026-12-10: the second item is MULTIPLAYER (D19AL); episodes are
not locked (all three open from the start, as in the original). The
mock-up now shows only these choices. Escape on the difficulty page returns
to the episode list (the episode still selected). Vanilla has no change at
all (ONE PLAYER, TWO PLAYER and the original flow). Then open: rows at the
difficulty positions or centered; whether TWO PLAYER OPTIONS and the TWO
PLAYER INPUT settings row follow the new name. Settled the same day: the
three episode rows are centered in the difficulty page's four-row space (half
a row lower, rows from y -37.5 in its units); the two-player names stay (see
D19AL). The design is complete; implementation next.

Work log, 2026-12-10 (built, with D19AL): `game_menu.cpp` gains our pages
`Page::Episode` and `Page::Multi` (appended to `Page`, so the diagnostics'
page numbers stay; 18 and 19). The main list draws NEW GAME and MULTIPLAYER
as our labels. NEW GAME sets one player and opens SELECT AN EPISODE (the
difficulty page's prompts and heading position, rows 19 apart from -38);
Confirm writes the episode's opening index (0, 5, 9) to `level_choice`
`0x800bdeaa` and opens CHOOSE DIFFICULTY LEVEL, whose Confirm hands off to
the original handler as before. Escape there returns to the episode list,
the episode kept; from the hidden debug LEVEL item it still returns to the
main list. Pointer rows, D19Z8 layer variants and D19AJ immediate arrow
steps cover the new pages. Note 150 section D19AK / D19AL; manual updated.
Evidence (offscreen, private profile and cards, `recomp/analysis/d19ak/`):
`lab.py keys 0|1|2` by keys: the episode page, Escape back with the
episode kept, and play started at level 0, 5 (OBEY OR DIE on screen) and 9;
`mouse.py`: a click on NEW GAME, on ANCIENT ROME (level 9), RETURN on the
difficulty page back to the episode page with ANCIENT ROME kept, then
MEDIEVAL (level 5); `lab.py vanilla`: the original ONE PLAYER / TWO PLAYER
title. Not yet seen: a full campaign handoff from an episode's last level
(the next-level routine is the original's, as for the level select).

Closed out, 2026-12-10: User accepted. Done, with D19AL.

### D19AL - TWO PLAYER renamed MULTIPLAYER

**Status: Done (user-accepted 2026-12-10, with D19AK). Filed 2026-12-08.
Dependencies: D19J.** The title main menu's TWO PLAYER becomes MULTIPLAYER.

Research, 2026-12-08: the list entry is in the D19J main list
(`game_menu.cpp`), drawn as the game's string `text_two` (0x58) through
`say_id`; the rename draws our label (`say` / `hot_label`), as D19AK does.
It opens TWO PLAYER OPTIONS (`enter_two`, `draw_two`, heading string 0x2c:
LEVEL among the six arenas, indices 15-20, TIME, KILLS, SPLIT), then CHOOSE
CHARACTER. Decide with the user whether the heading (TWO PLAYER OPTIONS) and
the settings row TWO PLAYER INPUT follow the new name. Vanilla unchanged.
Decision, 2026-12-10: the user chose MULTIPLAYER over DUKEMATCH and VERSUS
(D19AK mock-up). MULTIPLAYER opens a new MULTIPLAYER page (styled as the
D19AK episode page) whose one item today is TWO PLAYER, which opens the
existing TWO PLAYER OPTIONS page unchanged; the page leaves room for other
multiplayer modes later (none are planned on the board). TWO PLAYER OPTIONS
and the TWO PLAYER INPUT settings row keep their names. The MULTIPLAYER
page keeps SELECT, CONFIRM and RETURN like the other pages, even with one
item. Vanilla unchanged.

Work log, 2026-12-10: built with D19AK (see its log): `Page::Multi`, heading
MULTIPLAYER, one row TWO PLAYER at -47, SELECT, CONFIRM and RETURN. Confirm
sets two players and opens TWO PLAYER OPTIONS; its Escape returns to
MULTIPLAYER, and MULTIPLAYER's Escape to the main list on MULTIPLAYER.
`lab.py multi` walked it both ways offscreen.

Closed out, 2026-12-10: User accepted. Done, with D19AK.

### D19AM - Title screen vista shots

**Status: Done (user-accepted 2026-12-16), [note 656](../documentation/656-d19am-title-vistas.md). Dependencies:
D19J, D19L; coordinate D20L; research first.** Today the title menu sits over
the attract demo: recorded gameplay of Duke loaded behind the menu (D19L).
The user wants Half-Life or Quake style vista shots there in Modernized:
composed, slow views of the game's own levels behind the title menu, in the
manner of Half-Life 2's menu background maps
([Valve wiki, Menu Background Map](https://developer.valvesoftware.com/wiki/Menu_Background_Map)).

- **Shared backdrop with D20L:** the level-end screen wants the same kind of
  shot of the finished level. Build one vista backdrop (a level loaded or
  kept resident, a fixed or slowly moving camera, the level's ambience, the
  picture at the player's frame rate) that both screens use; whichever job is
  selected first builds it and the other reuses it.
- **Research:** how the demo scenes load a level behind the menu today
  (D19E, D19L, note 143) and whether a level can load there with no demo
  input and our camera; what is drawn (Duke, enemies, idle actors, the HUD
  hidden); load time and memory against the menu's responsiveness; whether
  the title music plays over the level's ambience or replaces it.
- **Picking the shots:** a mock-up gallery of candidate vistas from each
  episode for the user to choose from, with the camera and any slow drift;
  the order or rotation between them.
- The title menu stays our own page (D19Z12): only the backdrop changes,
  its input and drawing unchanged. Vanilla keeps the original attract demo.

Acceptance: the user chooses the shots from the research mock-ups; in
Modernized the title menu shows them at the player's frame rate with the
menus as responsive as now; Vanilla unchanged.

**Work log, 2026-12-16 (Needs playtest).** Selected with the direction that
the recorded demos must not play at all in Modernized: they are third-person
play recorded for the original controls, and under the Modernized movement
and camera code Duke came out wrong in them. The D20L vista shots (already
chosen by the user for the level end) are used now; recorded action footage
in an exportable demo format stays a possible later step.

- Research (note 656): the frontend's demo branch, its scene table
  `0x800bde80` (four rows, signed halfwords), the load through the gameplay
  loader `0x80024fdc`, the demo start `0x8001e6d4`, the recorded pad words
  read by `0x8001ce04`, the scene clock `0x800d1420` (599).
- `recomp/src/ttk/title_vista.inc` (game_menu.cpp): each scene load reads a
  row of ours (a campaign level with spots, shuffled once a round, its own
  files); the demo buffer is set to no button; the scene clock is held; the
  vista camera shows each of the level's spots for 20 s with a fade through
  black between, then the next level loads behind the spinner with the menu
  up. Duke left out of the picture, unseen, never idle; the spawner works
  around the eye. The first scene loads right after the intro movie (the
  original's 10 s backdrop wait cut). `frame_replay.cpp`: the live frame
  draws from the vista on the title too, and the title vouches for 16:9.
  `screen_flash.cpp`: `screen_fade_ready` / `screen_fade_phase`.
  `goto.inc`: `vista_spot_list`.
- Offscreen: three levels in rotation (FAMILY JEWELS, GOLD AND GUNS, PIG
  FACTORY), PRESS ENTER and the main menu over the vistas, NEW GAME from a
  vista into normal TIME TO KILL play (the vista off), first vista 7.4 s
  after the title; Vanilla still plays the original demos. 352 local tests
  OK.
- Open: the real display, 180 Hz and sound; actors move at the frontend's 10
  updates a second (a 30 Hz title tick is now possible, a separate change);
  about 9 s of spinner between levels; enemies can walk close past an
  eye-level camera (GOLD AND GUNS' cave); the challenge and boss stages are
  not in the rotation.

**Work log, 2026-12-16, second pass (Needs playtest).** The user's first
look, left on PRESS ENTER: the title text flickered before a scene's
fade-out and again on the loading screen; at times the shot froze and the
ambience cut out before the loading screen; many shots looked down at the
ground; and the rotation went through nearly every level, showing too much of
the game. The user asked for every transition from the title card on to be
smooth, for wide, lively shots (the OBEY OR DIE shot as the example), and for
the rotation to keep to the levels the original demos used.

- Rotation: only the original demo levels (TIME TO KILL, MINER 69ER, FAMILY
  JEWELS, HOG HEAVEN), read from the original scene rows.
- Shots: a title-only list, `recomp/assets/atlas/title_vistas.txt` (eleven
  shots, raised eyes at 6 to 16 degrees down, along streets, courtyards and
  caverns), found offscreen from atlas candidates and refined around the
  best; console `vista title N` previews them. The title draws the world
  through the player's eye-view FOV instead of the frontend's narrow 45-degree
  lens (`modern_controls.cpp` / `first_person.inc`
  `title_vista_projection`), so the shots read as framed. The level-end spots
  are unchanged.
- Transitions: fades now run under the menu through a new framework hook
  (`psx_mod_set_present_under`, `gpu_gl_renderer.c`; patch exported and
  checked against the pinned commit), so the title stays steady; the title
  overlay lasts 2.5 s in the frontend (it dropped out between slow ticks);
  D19O's menu hold no longer holds a vista frame; the black is held through
  the blocking load until the spinner is up (`screen_fade_wait`), and the
  level's sounds fade with the picture; out of the spinner the shot fades in.
- Offscreen: 30 s burst, 384 screenshots, the title in every one, every cut a
  dip through black, no frozen shot; all eleven shots photographed in the
  title as the rotation reached them. 352 local tests and the framework's
  runtime tests OK.
- Open: the real display, 180 Hz and sound; MINER 69ER's shots stay dim (the
  mine's own light); enemies can still walk through a shot.

**Work log, 2026-12-16, third pass (Needs playtest).** The user reported
FAMILY JEWELS' sky moving at a low frame rate behind the title and the shots
looking under-lit. Both were real: the lamps, the lamp bake and the dynamic
lights only ran in play (mode 1), and the frontend ran the level's world 10
times a second (its flip's 6-field minimum), so the clouds and the actors
stepped three times coarser than in play.

- Lighting: `world_lit_context()` (play, or a title vista showing a level)
  for the lamp, bake and light updates; title and play at the same pose now
  match.
- Pace: while a title scene runs, the flip's entry moves libetc's VSync stamp
  `0x800c68ac` 4 fields back, so the flip ends 2 fields after the last one,
  as in play; the next tick writes the step for the true elapsed fields (the
  flip's own arithmetic). Cloud phase at real speed (300 a second at both
  paces), the game at 93% of a core against 90% in play at the same view.
  `DNTTK_TITLE_VISTA_PACE=10` (developer) keeps the old pace.
- Offscreen: 341-shot burst with the title in every frame and clean dips;
  menus and NEW GAME over a 30 Hz vista; 352 local tests OK. A run while the
  desktop was busy stalled; back-to-back A/B runs under the same load did not
  (host contention).

**Work log, 2026-12-16, fourth pass (Needs playtest).** The user reported
PRESS ENTER stopping its blink while the title changed level, the black
between levels lasting far too long, and MINER 69ER's green gas tunnel shot
having a flying tentacle creature pass straight through the camera.

- Blink: PRESS ENTER blinks on the host clock (the original's 2 s cycle,
  1.5 s shown), from the page's entry; the menu layer carries the page with
  and without the prompt and the presenter picks one every present, so the
  blink no longer stops when the frontend does not tick. The layer stays up
  to 150 fields between page draws in the title (was 30), never past a
  change of game mode.
- The black: the blocking load's own loading screen now shows (live, not
  redrawn: its redraws replayed the torn-down scene and were held under
  black), fading up at its first image; the spinner's blank first images
  keep the load's picture (`screen_fade_title_hold`), with our coin turning
  over it. A level change is now about 0.4 s of black (was about 3.5 s); the
  fade wait is removed. Framework: the present-under hook is asked before
  the loading logo (copy and held picture) and after it (tint); patch
  exported and checked against the pinned commit.
- MINER 69ER: the green tunnel shot replaced by the timbered tunnel with a
  torch either side (room 53), watched 25 s with nothing near the camera.
- Offscreen: 408-shot burst, the title in every frame, the blink steady
  through a load; menus up and answering during a load; Vanilla unchanged;
  352 local tests and the 9 runtime tests OK.

**2026-12-16 - Done.** User accepted.

### D20 - EDuke32-style quick save and quick load

**Done (user-accepted 2026-10-21), [note 177](documentation/177-d20-quick-save.md).**
Scoped with the user on 2026-10-21: mirror Duke 3D / EDuke32
exactly (F6 quick save updates
the last used save slot, F9 quick load, and `quicksave` and
`quickload` console commands that do the same). EDuke32's source
was read for the behavior; the user approved the
recommended choices: the quick slot is the slot last saved to or loaded
from (EDuke32's load-resets-last-save quirk not copied), not kept across
launches, no level-start autosave, Modernized only, and the original memory
card half of this job split to D20B.

Implementation: F6 saves over the quick slot without pausing (GAME SAVED), or
opens SAVE GAME with no slot yet; dead: CAN'T SAVE WHILE DEAD. F9 loads it at
once (a SAVE GAME save resumes play), or opens LOAD GAME with no usable slot;
it works on the death list too. F2 / F3 open SAVE GAME / LOAD GAME straight
from play; Escape returns to play and a save there closes the page with GAME
SAVED. Console `quicksave` / `quickload`. KEY BINDINGS section SAVES (QUICK
SAVE, QUICK LOAD; F4, F5, F6, F9, F12 bindable); launcher schema 38. The
framework's F6 port swap is off in Modernized (F1 menu keeps it). Code:
`pc_input.cpp` (`quick_press`, `input_quick`), `game_menu.cpp`
(`game_menu_quick`, `quick_poll`, direct pages), `level_select.cpp`
(console), framework `main.cpp` (help, port-swap gate; exported patch).

Evidence: offscreen private runs (note 177 table): F6 and F9 round trip on
slot 05 with identical start and loaded frames, console commands, F2 / F3
pages and Escape, save to an empty slot from F2, F9 fallback with the slot
deleted, death-list F3 / F6 / F9, a new game from the title (F6 opens SAVE
GAME), KEY BINDINGS rows. `ttk-input-test` D20 cases, Python 164 OK, patch
verified against the pristine pin. Executable
`20f8edc1d1d6260e59747df7d31ae4a438f4081a8eb19ee402ea9924f1b3e930`.

Limits: found a pre-existing framework bug, D20A: a savestate taken within
about 1.5 s after a load can halt the emulator when loaded after a restart
(F7 and SAVE GAME too). The manual tells players to play a moment after a
load before saving until it is fixed. Not run in a visible window; the user's
playtest judges the feel.

**Acceptance:** F6 / F9 / F2 / F3 and the console commands behave as above in
one-player Modernized play; quick saves restore the saved scenario and other
builds' saves are refused (LOAD GAME opens); Vanilla unchanged; the user
judges it in play.

### D20A - Savestates taken shortly after a load halt when loaded after a restart

Found during D20 (2026-10-21), [note 177](documentation/177-d20-quick-save.md#d20a-savestates-taken-shortly-after-a-load-framework-pre-existing).
A save taken about 0.3-1.5 s after a savestate load can load fine in the
session that made it but halt the emulator after a restart: `FATAL: GPU GP0
unknown command 0xFA (word 0xFA000045)`, DMA channel 2 linked list at
`0x80F40BD0`. Reproduced with the framework's own save path (F7), the console
and F6, Modernized and Vanilla, 60 and 120 Hz; saved DMA state is idle and the
CPU is in libetc VSync. Find what the snapshot misses after a load (CD-ROM
streaming state is a candidate) and fix it in the framework.

**Acceptance:** saves taken at any time after a load (0-3 s sweep) load after
a restart; existing good savestates still load; patch exported.

**Done (user-accepted 2026-10-21 with D20C), fixed with D20C, [note 178](documentation/178-d20c-savestate-mod-memory.md).**
Same cause as D20C: the halting list address `0x80F40BD0` is in the mod
GPU-DMA aperture (the near clip's packet arena, region 2), which savestates did
not carry; in a fresh process the arena was not yet allocated and the link
folded into main RAM. Evidence: the 0-3 s sweep (nine delays) loads after a
restart 36 / 36 (Modernized and Vanilla, two source saves); D20A's four
recorded bad saves now load and run in a fresh process; existing saves load
(codegen hash unchanged); patch exported and verified. The manual's "play a
moment after a load before saving" warning is replaced.

### D20B - Statistics screen rebuilt; SAVE opens our SAVE GAME

Split from D20 (2026-10-21). Rescoped with the user on 2026-10-21 (option B
of the statistics screen page): the user preferred to remove the
built-in save feature entirely rather than keep two places to
save, and chose option B. Part 1 (this job): rebuild the
statistics screen as our own, in the original's look, with SAVE opening our
SAVE GAME; nothing in Modernized writes a game save to the memory card.
Part 2 is D20D (richer lines), with the counters that need research in D20E.
Vanilla keeps the original screen and card save. The card's settings
(D19N) are unaffected.

**Acceptance:** after a one-player level the statistics screen looks as the
original (lines, positions, wait, prompts); CONFIRM continues to the next
level; SAVE opens SAVE GAME, a save there returns to the statistics screen
and its slot loads back onto it; no memory card save is reachable in
Modernized; two-player and Vanilla unchanged; the user judges it in play.

**Done (user-accepted 2026-10-21; the user confirmed it works and is positioned correctly with the overlap, and closed it to break the task down), [note 179](documentation/179-d20b-statistics-screen.md).** Follow-ups opened by the user: D20F (selectable CONTINUE / SAVE GAME) and D20D (richer statistics, already opened).

First implementation (2026-10-21):
Implementation: `game_menu.cpp` Page::Stats. The original mode 2 screen
(0x800277dc, challenge stages 0x80027214) still runs underneath: its timer
0x800d2670 is held at 300 so it never shows its prompts or reads the pad, and
its text call is pointed at the string's end. Our page is drawn at the flip
0x8001fcbc called from the run handler (new hook), with the original's own
text ids, flags and arithmetic, after the original's 300-field wait.
CONFIRM writes the original's Cross result (-1, its sound) at that flip;
SAVE (V) opens SAVE GAME (D19Q's page; Escape back, a save returns with
GAME SAVED). The picture is the level's last image, taken at gameplay's exit
0x800270e8 (new hook; by mode 2's first flip the screen is already black).
The slot sidecar records `level N` and `complete 1` (no `resume`); LOAD
GAME shows LEVEL COMPLETE instead of the era, and loading it opens the
statistics screen with its prompts at once. Identity guards added for mode 2
and the mode 1 exit. Two hooks regenerated; codegen hash 0x8bab543c
unchanged.

Evidence (offscreen, private cards and savestates
`recomp/analysis/d20b-stats`, slot 5 with the level ended by end code 4):
no prompts and X ignored during the wait; CONFIRM / SAVE after it, glyph for
glyph as the original's capture; V -> SAVE GAME; save to an empty slot and
over a used one (OVERWRITE THIS SAVE?) -> back with GAME SAVED; CONTINUE ->
DUKE HILL (level 1); F3 LOAD GAME shows TIME TO KILL / LEVEL COMPLETE with
the level's last picture, and loads onto the statistics screen, prompts
showing; CONTINUE from there -> level 1. Variants drawn by rewriting the
level index on screen: boss (no secrets row), challenge stage FAILED /
COMPLETED, final level (CONTINUE only), level 1 (no challenge row). Vanilla:
the original screen, Square opens the memory card SAVE GAME, Triangle
cancels. Python 164 OK; `ttk-input-test`, `ttk-near-test`, `ttk-sky-test`,
`ttk-aim-test`. Executable
`b217e8898cbfa52a2baabe0efa01d13a3cbea83d9b016950fff636a6757bbbf4`.

Testing aid: console `endlevel` (one-player play) ends the level as its exit
does (end code 4), refused where `level N` is; listed in `help` (framework
`main.cpp`, patch exported and verified against the pristine pin, 50 files).
Executable with it:
`c4bc40729ab7a1efaf7ac90b3ec8492bbdc7bd2a7ad2c9cf123c574a182bc82a`.

First playtest (2026-10-21, user): works; on SAVE GAME from the statistics
screen the date overlapped the line under the picture in a 1444x1020 window
(`research/screencaps/overlap.png`). Cause: the host image (picture, steel
date) was placed in the display-aspect (16:9) fit, but menu frames outside
gameplay are presented fitted at 4:3; in a window taller than 16:9 the two
differ (in a 16:9 window they match, hence not seen offscreen). Fix
(framework `gpu_gl_renderer.c`): the image follows the rect of the last
present that showed a picture. Checked in a real 1444x1020 window: aligned on
the statistics SAVE GAME (4:3) and the pause SAVE GAME (16:9). The title LOAD
GAME in tall windows had the same cause. Patch exported, verified (50 files),
codegen hash unchanged. Executable
`f9687072f1387bb2b343cc291aa0d2bbb6501ad87f5f53fdcdf681d0888d2866`.

Limits: offscreen only, the level ended by writing its end code (not by
reaching an exit in play); the challenge-stage and boss variants were checked
for drawing only. The original's 5-second wait before the prompts is kept
(part 1 is faithful); whether to shorten it can go with D20D. Two-player
statistics are the original's (they had no SAVE).

### D20C - Colors sometimes wrong after loading a savestate

Opened 2026-10-21 (user, after accepting D20): when loading, the
colors are sometimes wrong; try loading several times (seen while
testing with the save in slot 1). Intermittent; seen with quick load / LOAD
GAME of the player's UI slot 1. Not investigated yet. Reproduce on a private
copy of a comparable save (never the player's own files): load repeatedly,
capture the bad frames, and find which state the load leaves wrong (palette /
CLUT VRAM, texture page, renderer cache, D17 replay presentation). Check
whether F7 loads show it too and whether it relates to D20A.

**Acceptance:** repeated loads of the reported kind of save show correct
colors every time; the cause is recorded; Vanilla unchanged.

**Done (user-accepted 2026-10-21; the user repeated the steps and the artifacting no longer appears on load), [note 178](documentation/178-d20c-savestate-mod-memory.md).**
Reproduced on a private level 3 mine save with the player's settings (first
person, 120 Hz, OpenGL 4x): F6 once, then walk/turn and F9 repeatedly. Before
the fix, load 4 showed scrambled textures, load 7 wrong textures and colors
that persisted, and load 8 halted (`GP0 unknown command 0xF4`). Third-person
debug loads with no play in between were always clean.

Cause: mods can allocate guest-addressable memory (Expansion 1 and a GPU-DMA
aperture). The first-person near clip links its host packets (an arena in the
aperture) into the game's ordering table, but savestates did not save that
memory. A loaded ordering table then linked into whatever this process had
written there since; walking it drew garbage and uploaded into VRAM (textures
and CLUTs stayed wrong) or halted.

Fix: framework savestate section `BS_SEC_MODMEM` (both regions, allocation
records, bytes; restored on load when the layout matches; any unrestored part
of the aperture, and the whole aperture for older saves without the section,
is filled with end-of-list packet headers so stale links end the list).
`near_clip.cpp` reserves its arena at startup and mirrors its current region
in the saved memory, moving past the loaded region after a load. Codegen hash
unchanged: all existing saves load.

Evidence: 20 / 20 F9 loads of a new-format save and 20 / 20 loads of an
old-format save clean in first person (no FATAL, shots match); D20A sweep and
bad saves pass (above); `ttk-near-test`, `ttk-input-test`, Python 164 OK,
framework savestate guards; pristine pin + exported patch reproduces all 50
framework files. Executable
`03bbe5f438a99b402b07e18ce25ade8685da787b6584d93f0950d8f711ebb0e5`.

Limits: offscreen only; the player's own slot 1 was not used. An old-format
save's first frame after loading may be partly drawn (its packets are gone);
saving again stores the new format.

### D20D - Richer statistics screen

Opened 2026-10-21 (option B, part 2); confirmed as its own job by the user
when D20B was accepted. Builds on the D20F list layout. Add the lines
already known to our code: level name and difficulty, health and armor
carried, mission items found of total (D08A5), and a best time per level and
difficulty kept in our own file beside the savestates (never the card), with
NEW BEST when beaten. Possibly the cheats used this level (D08G). Layout in
the game's fonts; mock-up first, as the user approved the D19 menus.

**Acceptance:** a user-approved layout; every value matches the game; best
times persist across launches and are per difficulty; Vanilla unchanged.

**Done (user-accepted 2026-10-21).** D11G opened from the same message.

**Work log (2026-10-21, Needs playtest; [note 181](documentation/181-d20d-richer-statistics.md)).**
Mock-up drawn in the game (real fonts and values); the user approved the layout,
asked not to mention cheats, accepted the game timer (rewound by savestate loads),
and asked for the real `%` and `!` as in the font picker.
Implementation (`game_menu.cpp`, `draw_stats`): level name, DIFFICULTY:
(`0x800c3d7c`, the game's difficulty names), then 13 apart ENEMIES KILLED,
TIME TAKEN, BEST TIME, CONTINUES REMAINING, SECRETS FOUND, MISSION ITEMS
(D08A5 table via new `mission_tally`, held or used; levels that have them),
CHALLENGE FOUND, HEALTH / ARMOR (`62% / 0%`); the D20F list keeps its place.
Best times: `ttk-best-times.txt` beside the savestates, `level difficulty ms`;
a finished level records a first or shorter time and shows NEW BEST! (blue);
a savestate loaded onto the screen shows the stored best only. `!` and `%` in
the game's small font: the shipped D24C / D24E glyphs drawn as 1-row runs
copied from the font's own I, '.' and '/' (`Guest::say_runs`, D19T-style
alignment). Font picker: '(' ')' '%' and double quotes added from the
shipped builders, new section 16 (user request).
Evidence (offscreen, `recomp/analysis/d20d-stats/t1.py`): record, slower,
faster, other difficulty, persistence across launches, load onto the screen
(no NEW BEST!), CONTINUE -> level 1, mission 2 OF 5 with one used, 137% / 50%,
boss / challenge / final / level 1 variants, Vanilla original and file
untouched. Python 164 OK, `ttk-input-test`, `ttk-near-test`, `check_repo.py`.
No hook or framework change. Executable
`076f949136de1f29bd0675da8cefd3a1fd7222a73468880c6014e888ad803d5d`.
Limits: offscreen only; values set by memory writes, not a real level exit.

### D20E - Statistics research: enemy total, accuracy, damage

Opened 2026-10-21 with D20D. Find (or count in our hooks) the level's enemy
total for "kills X of Y" (difficulty and scripted spawns can change it),
shots fired and hit, and damage taken. Show a value only once verified
across several levels.

**Acceptance:** each counter is documented with its source and checked on at
least three levels; unverified ones stay off the screen.

**Done (user-accepted 2026-10-22).**

**Work log (2026-10-22, Needs playtest; [note 183](documentation/183-d20e-statistics-research.md)).**
User (during the work): accuracy need not be included; it
can be mentioned in passing; no backlog job for it. Damage taken is
parked with it (the original has no counter; it would need our own hook and a
savestate sidecar).
Kills `+0x3b6` come from the credit routine `0x8003d8a4` (Duke as killer
only). The enemy total is the level load's own rule for its enemies-left
count `0x800d253c` (`0x800242b0`: kind-1 placements, type flag bit 0, not
Duke, not 11 excluded types), applied to the placement table `*0x800de720`.
The live count is not used: the strip-club dancers (922, 1013) are counted
and credited as kills but never subtracted. Implementation: `game_menu.cpp`
`enemy_total`; ENEMIES KILLED reads `X OF Y` (plain count if the table does
not read sensibly). No hook, guard or framework change.
Evidence (offscreen, private cards `recomp/analysis/d20e-stats`): rule equal
to the game's count on levels 0, 1, 2, 5, 6, 9, 21 (60, 58, 47, 59, 44, 30,
18) and the same on difficulty 0 and 3 (levels 0, 1, 5, 9); real kills with
the original auto-aim on levels 0, 1, 5, 9 (each enemy kill: kills +1, left
-1; dancers: kills +1, left unchanged); death + Continue keeps kills and the
total; the table intact on the statistics screen; Modernized screen shows
`1 OF 60` (level 0 after a kill) and `0 OF 59` (level 5). Shots `+0x3b2` =
ammo used, weapon slots 1-11; hits `+0x3b4` count pellets, splash, props and
self-damage but not flyers (note 183). Python 164 OK, `ttk-input-test`,
`ttk-near-test`, `check_repo.py`. Executable
`156b7e93695588bf65a8e1ed64957a1dbe1686d07adea819665668c2d79f61ef`.
Limits: no level was fully cleared (X = Y not seen in play); dancers are part
of Y as the game counts them; levels ended with `endlevel`.

### D20F - Statistics screen choices as a selectable list

Opened 2026-10-21 (user, after accepting D20B): the statistics screen
uses V, a legacy control that is not clear to
a mouse and keyboard player as the way
to open the save screen; make CONTINUE and SAVE GAME
selectable. Replace the PS1 prompt pair (Cross CONFIRM / Square SAVE) with
a highlighted list in the style of the pause and death lists: CONTINUE and
SAVE GAME (CONTINUE first), Up / Down and the wheel move, Enter / X choose.
CONTINUE only where the original offers no SAVE (before the final ending,
two-player keeps the original). V may stay as a shortcut. Keep the
original's wait before the choices appear, or settle with the user whether
it should be shorter. Layout to agree with the user first (the five lines
may need to move up for the list).

**Acceptance:** with only a keyboard and mouse the player can see and reach
both choices; CONTINUE and SAVE GAME behave as in D20B; the user approves the
layout; Vanilla unchanged.

**Done (user-accepted 2026-10-21), [note 180](documentation/180-d20f-statistics-list.md).**
Implementation (`game_menu.cpp`, Page::Stats): the five lines sit 25 higher;
under them, at a fixed place (row + 95, 19 apart, menu font, blue
highlighted) CONTINUE and SAVE GAME, with SELECT / CONFIRM at the bottom
(the death list's prompts). Up / Down and the wheel move, Enter / X chooses;
V still opens SAVE GAME. Escape on SAVE GAME, or a save there, returns with
SAVE GAME highlighted (as the pause list returns to its item). CONTINUE only,
already highlighted, where the original offers no SAVE (before the final
ending, or a Vanilla card save on the page). The list appears after the
original's wait, unchanged; keys during the wait do nothing. Correction to
D20B: that wait is about 1 s, not 5 s (300 fields at 10 per tick, measured
in Vanilla and ours alike).

The user offered a simpler alternative while this was built (Enter for
CONTINUE, F2 for SAVE GAME as prompts); the list was already working, so it
is presented for the layout decision.

Evidence (offscreen, private cards `recomp/analysis/d20b-stats`, `f1.py`,
`f2.py`, `f5.py`): Down, wheel up / down move; Enter on SAVE GAME opens
SAVE GAME, Escape returns on SAVE GAME, Up + Enter on CONTINUE -> DUKE HILL;
save to slot 9 -> back on SAVE GAME with GAME SAVED (sidecar `level 0`,
`complete 1`); level 29 -> CONTINUE only, Down does nothing; V still opens
SAVE GAME; Down / Enter / X during the wait ignored. Vanilla (`v1.py`):
original screen, Square card SAVE GAME, Triangle back. Python 164 OK,
`ttk-input-test`, `ttk-near-test`, `check_repo.py`. No hook or framework
change; codegen hash unchanged. Executable
`3e1b96bc8faab8834e9c9e2ed3ffaceb236ed72de7e4c2fcd7142b1be13be496`.

Limits: offscreen only; the user judges the layout in a window.

### D20G - UI slot 11 reload fatal GPU halt: regression assessment

**Done (user-accepted 2026-10-24).** Investigation closed, not a claimed fix.
User requested retaining the lessons for any similar recurrence. 41 private
restores per build (32 diagnostic, eight menu plus setup), no fatal on accepted
D08T7 or pre-D08T7 D08T5. Cause and regression origin remain unresolved. No
behavioral fix justified; concrete packet/aperture diagnostic follow-up in
[note 213](documentation/213-d20g-slot11-load-halt.md). If another savestate
reload produces a GPU halt, bad colors or scrambled geometry, consult this
Done job and its recurrence checklist before investigating anew. D08T8 remains Todo.

At 08:46:44 BST, UI slot 11 (internal/file index 10) restored successfully, then
halted on GPU GP0 opcode 0x1F, word 0x1F20161D. Same slot loaded earlier in the
session. Preserved evidence and exact facts:
[note 213](documentation/213-d20g-slot11-load-halt.md).

Scope: determine whether this is a D08T7/recent regression, a pre-existing
save/load defect, or presently unreproduced; decide whether a fix is necessary.
Compare the same private save copies and relevant session/load sequence on the
accepted D08T7 build and pre-D08T7 D08T5 baseline. Review D20A/D20C restore fixes,
GPU/DMA state and host history. Do not infer causation from opcode alone or
silently suppress it. Preserve player files and Vanilla.

Acceptance:
- Report reproducibility and baseline/candidate results with hashes, settings,
  actual load sequence, and which findings are observations versus hypotheses.
- Explain the best-supported failure path and whether a fix is justified. A
  non-reproduction is not proof of absence or proof that a save is corrupt.
- If unresolved, preserve a concrete diagnostic next step; if a fix is needed,
  scope a bounded follow-up with regression tests rather than guess a patch.
- Record a reviewable investigation result before returning to push/pull work.

### D20H - Slot-5 intermittent extreme color corruption on load

**Status: Done (user-confirmed 2026-10-30; earlier: cause found and fixed in D17AM4, [note 326](documentation/326-d17am3-am4-unified-default.md)). Related: D20C, D37A.**
D17AM4: reproduced on a private level-2 pose pair (load mid-frame state,
captures, load another): corrupted colors, then a GP0 0x1F halt. A load
resumes the saved frame, whose OT links into the mirrored host packet
region, but the near path kept this process's cursor until the next frame
boundary and could overwrite those packets. Now re-synchronized at every
hook: the rest of a loaded frame goes to the next region. HEAD unified 3
corrupted captures and 1 halt in 27 cycles; fixed 0 in 50.
Private current UI slot 5, repeated loads and screencaps/crazy-colors.png. Record attempts/outcomes and transient versus persistent corruption; inspect restore/resource/state lifecycle independently until a shared cause is proven.

Reproduction/fixture: pending inventory. Cause: unconfirmed. Changes: none at
registration. Validation: pending. Remaining: reproduction, diagnosis, correction
and appropriate visual/regression evidence; preserve player originals.

### D20I - LEVEL STATS (time, kills, secrets) in the bottom-left corner; LEVEL STATS and FPS toggles in DISPLAY

**Status: Done (user-accepted 2026-11-03; [note 376](documentation/376-d20i-level-stats.md)). Dependencies: D20E, D20D, D24A.** EDuke32 shows three
small lines above its status bar in the bottom-left corner: `T: 3:03.39`,
`K: 12/36`, `S: 2/7`, the letters red and the values a light gold-beige
(reference: `research/screencaps/level-stats.png`). The user wants the same
in Modernized play, positioned similarly (bottom left, above the HUD,
following the presented 4:3 / 16:9 rectangle and the HUD scale).

Initial research: the values already exist from the statistics screen work
([note 179](documentation/179-d20b-statistics-screen.md),
[note 181](documentation/181-d20d-richer-statistics.md),
[note 183](documentation/183-d20e-statistics-research.md)): the level timer
is player `+0x398` in ms (a savestate load rewinds it), secrets found are
`+0x3b0` of `0x800beb18` with the total the statistics screen shows (levels
27-30 have no secrets row), and kills X OF Y use the D20E level-load enemy
rule. Font: the console `fps` block uses TTK Medium Italic with the project
palette "Console steel" and a drop shadow (GAME_MANUAL, console section); the
D24A font picker (`research/TTK-UI-and-Font-Research.html`, local) documents
how disc fonts take a palette and how a project palette was added. Plan: the
same font, a red palette for the letters and a gold palette for the values;
if the disc's red is too dark at this size, add a bright red project palette
the way Console steel was added. Show the user swatches before building.
Settings (user, 2026-11-02): the feature is called LEVEL STATS. It gets an
ON / OFF row in OPTIONS > DISPLAY (`game_menu.cpp`, the DISPLAY page beside
WINDOW, RESOLUTION, FRAME RATE), saved in the Modernized profile with the
usual schema migration, applied at once. In the same job, add an FPS row to
DISPLAY that turns the compact statistics block on and off, the one the
console `fps` command toggles today (framework console, `main.cpp`); the row
and the console command must stay in step and the choice is saved. Open
questions: the time format (EDuke32 shows minutes:seconds.hundredths), levels
without secrets, whether LEVEL STATS hides with the HUD levels (D19U1), and
where LEVEL STATS sits when the FPS block is also on (FPS is top left).

User advice (2026-11-02): in EDuke32 the kill total is dynamic; it can go up
during a level when enemies are added after the start. Do the same, clean
room (from observed behavior, not EDuke32's source): Y counts enemies that
exist or have existed this level, so a spawned enemy raises it. D20E's Y is
the level-load rule over the placement table and is fixed; it found one
runtime increment of the game's own enemies-left count (challenge stage 25,
type `0x7f`) but did not survey mid-level spawns (spawners, triggers,
reinforcements). The job must find where the game creates enemies after the
load and count those that pass the same rule, keep the dancer / non-hostile
exclusions consistent with D20E, and decide whether the statistics screen's
`X OF Y` follows the same dynamic total so the two never disagree.

**Acceptance:** three lines in the bottom-left corner during Modernized
gameplay that match the statistics screen values (time, kills X/Y with the
dynamic total, secrets X/Y), readable red and gold in the TTK font, correct in
4:3 and 16:9 and at every HUD size, no effect on frame rate; OPTIONS > DISPLAY
has LEVEL STATS and FPS rows that apply at once and persist across launches,
FPS in step with the console command; GAME_MANUAL updated; Vanilla unchanged;
the user's playtest.

### D20J - LEVEL STATS make room for status panels (oxygen meter and others)

**Status: Done (user-accepted 2026-11-06; [note 406](documentation/406-d20j-air-box-right.md)). 2026-11-06: the user chose to move the air box to the right with the other countdowns instead of moving LEVEL STATS; see the work log. Dependencies: D20I.** User (2026-11-05): the oxygen meter
goes behind the stats panel; the stats panel should act dynamically, as
the other HUD elements do, and move up for the oxygen meter or any other status panel
that appears there. Reference screenshot named
`stats-oxygen.png` (screencaps folder); not yet on disk as of 2026-11-05, so
ask the user for it before starting. The D20I `T:` `K:` `S:` block (bottom
left, above the HUD, [note 376](documentation/376-d20i-level-stats.md)) is
drawn over the oxygen meter underwater. Find every native panel that can
appear in that bottom-left band (oxygen meter first; also check the jetpack
fuel, the held item / inventory panel, boss or mission meters, and the
status-bar styles) and lift the LEVEL STATS block above whichever is showing
that frame, through the same placement the other HUD elements use, following
the presented 4:3 / 16:9 rectangle and the HUD scale. Move it smoothly or in
one step as the user prefers, never hidden by a meter. Test underwater with
the oxygen meter, then with the others, at 60 and 180 Hz; LEVEL STATS off
and Vanilla unchanged.

### D20K - Grayed-out options flicker while navigating the menu

**Status: Done (user-accepted and closeout authorized 2026-11-20). Dependencies: none.**

User, 2026-11-16: when lighting, live shadows and similar are grayed out, the options
blink or flicker while navigating the menu. The rows a setting
disables are drawn gray (game_menu.cpp, D19N: "a row with no effect now:
dimmed (its label blue under the cursor)"); moving the cursor makes them
blink.

Work: reproduce in OPTIONS > DISPLAY with a setting that grays rows out
(for example a GRAPHICS grade, or LIGHTING off graying LIVE SHADOWS), with
matched shots across cursor moves; find whether the gray rows are redrawn
in their normal color for a frame (the dim decided after the draw, or per
row only while the cursor is on it), drawn twice, or alternate between the
original menu's palette and the host's gray CLUT. Acceptance: grayed rows
stay steady while the cursor moves, the cursor row's highlight unchanged,
at 60 and 120, Vanilla menus unchanged.

#### Work log 2026-11-20 - cause found and fixed

- **Cause.** `say_dim` (and `say_clut`, the amber headings) recolor the
  glyph packets a text call just added, between the ring cursor before and
  after the call. The glyph routine `0x8008b210` takes its 40-byte packets
  from the render ring shared with the world draw (cursor `0x800d67a8`, start
  +4, end +8, 139744 bytes) and moves the cursor to the start when a packet
  would pass the end (disassembly: `end < cursor+0x28`). The ring does not
  restart per frame. When the wrap fell inside a grayed string, the cursor
  after the call was below the cursor before it; the old code treated that as
  "leave it lit" and drew that row at full brightness for one frame. In
  OPTIONS > DISPLAY the menu uses about 7.3 KB of ring a frame, so it wraps
  about 3.3 times a second at a drifting point; cursor moves change the
  description text and shift that point, hence the blinking during navigation.
- **Fix** (`recomp/src/ttk/game_menu.cpp`, `each_glyph`): walk the packets
  across the wrap with the original's own rule - from the cursor before to the
  last whole packet before the end, then from the start to the cursor after.
  Both `say_dim` and `say_clut` use it. A diagnostic `glyph_wraps:[dim, clut]`
  in the debug port's `game_menu` JSON counts strings that crossed the wrap.
  Modernized only: the host menu is not used in Vanilla.
- **Evidence** (offscreen, private fixture copy, draw distance ORIGINAL so
  LIGHTING, LIVE SHADOWS, MODEL SHADOWS and GLOWS are grayed; local probe
  `recomp/analysis/d20k/probe.py`):

  | Run | Grayed strings across the wrap |
  | --- | --- |
  | 60, 30 s on DISPLAY, cursor still | 15 |
  | 60, 48 cursor moves | 6 |
  | 120, 30 s on DISPLAY, cursor still | 8 |
  | 120, 48 cursor moves | 6 |

  Each of those was a lit frame before the fix and is dimmed after it.
  Matched bursts of 300 presented frames, LIGHTING-area brightness: old build
  median 80.5, one frame 134.4 (MODEL SHADOWS label full orange, saved in
  `research/before-after/d20k/`); fixed build 80.5 in all 300. Cursor row
  highlight (blue label) unchanged.
- **Remaining.** Player confirmation on the real display at 180, with a
  setting that grays rows.

#### Work log 2026-11-20 - accepted and closed out

User playtest on the real display: fixed. User accepted.
Done.

### D20L - Level-end screen over the level, not black

**Status: Done (user-accepted 2026-12-14). Dependencies: D20D, D20F; research first; coordinate D19AM.**

**Direction (2026-12-10):** the user is leaning toward Half-Life or Quake
style vista shots for this screen and for the title screen alike
([D19AM](#d19am---title-screen-vista-shots)): a composed view of the finished
level rather than only a held, blurred last frame. Both screens share one
vista backdrop; whichever job is selected first builds it. The options below
stay in the research for comparison.
Today the statistics screen after a level cuts to a silent black screen with
the level name small and blue (note 179). Modernized should present it over
the level that was just finished:

- **Backdrop:** the last view of the level, or a fixed spot in it (the exit or
  teleporter room is fine), blurred or dimmed behind the statistics, in the
  manner of Half-Life 2's level transitions. Valve's loading screen is a static
  blurred screenshot, and its menu background maps fade from that still into
  the live 3D scene ([Valve wiki, Menu Background Map](https://developer.valvesoftware.com/wiki/Menu_Background_Map)).
  Options to compare: a held, blurred copy of the last presented gameplay
  frame (smallest); the world redrawn live from a fixed camera behind the
  blur (the D17U loading-screen capture and Polymorph redraw jobs are
  starting points); a looped gameplay recording (local only, never shipped
  as retail-derived video). The result must read as elegant, not as a frozen
  bug.
- **Sound:** the level's own ambience continues under the screen (Half-Life 2
  plays the level ambience, no music). A level-end music track may come
  later, once the user chooses one: build the screen so a track can be added
  without rework. Duke Nukem 3D's single end-of-level tune is the reference
  for that later step.
- **Title:** the level name large and red at the top, in the style of the text
  the game shows when a level starts, instead of the small blue line.

Research first: what the statistics screen (mode 2) still has resident from
the finished level (world, camera, ambient voices), which backdrop option the
renderer supports at the player's frame rate, and a mock-up for the user to
pick from. Vanilla keeps the original black screen.

Acceptance: the user chooses the backdrop and title from the research
mock-ups; in Modernized the statistics screen shows them with the ambience
playing, at the player's frame rate, on every campaign level and the
challenge stages; CONTINUE and SAVE GAME behave as now (D22F handoffs
unchanged); Vanilla unchanged.

Research, 2026-12-12 (in progress). Kickoff report: a private artifact with an
interactive mock-up (backdrop A held frame, B frozen vista, C live vista with
Quake's sway or a slow drift; nine levels; large red or original blue title),
Quake captures and the level-end trace.

- Quake reference: real intermissions captured offscreen in Ironwail by
  stepping into each map's exit (E1M1, E1M2, E2M2, E3M1, E4M2). From the GPL
  source: designer-placed `info_intermission` cameras (position plus
  pitch/yaw/roll), a random pick among the first four, player start as the
  fallback; the server keeps simulating; idle sway forced on (about 0.3
  degree yaw and pitch, 0.1 roll); CD track 3; exit after 2 s. The 30
  episode maps carry 94 such cameras (1 to 5 each). Quake 2 holds its spot
  still; Duke 3D uses fixed art (BONUSSCREEN) and its bonus tune.
- Our level end: the level is fully alive during the exit countdown (state 7,
  0.83 s or 0.7 s in Modernized, `teleport.inc`). Gameplay's exit then calls
  `0x80026f90`, which frees the actor and scene lists, runs the level cleanup
  and keys off every sound voice; mode 2 silences sound again each tick and
  draws only text. Geometry and VRAM are probably still resident (not
  confirmed). So a live, audible backdrop cannot simply be drawn behind mode 2.
- Routes: A, the held last frame blurred (no blur pass exists yet); B, a
  redraw job on the last snapshot through a vista camera after the teardown
  (D53A's security-monitor feed is the precedent; world frozen, silent);
  C, our page opens at the end of the countdown with the level still running
  and the view on a vista camera, Duke hidden and untouchable, the countdown
  released on CONTINUE and the original statistics run unseen (SAVE GAME
  must keep the D22F handoffs). C is recommended: the only route with the
  level moving and its ambience playing.
- Shot choice: 48 automatic picks (the four biggest rooms of each campaign
  level, `goto`'s longest clear view) land as usable backdrops about 4 in 10;
  proposal: 1 to 4 authored spots per level stored as data (as Quake's
  intermission points), the automatic rule as fallback for levels without
  any (custom levels, D36R). There is no free camera yet: the mock-ups are at
  Duke's eye height; a developer vista camera in the console is the next
  step for an elevated gallery shared with D19AM.
- Waiting for the user's choices: route, camera motion, authored shots,
  title treatment, enemies living or held during the screen.

Decisions and vista camera, 2026-12-13 (in progress). The user accepted the
report's recommendations: route C (our statistics page over the live level at
the end of the exit countdown, the original statistics run unseen), Quake's
idle sway, chosen vista spots per level with the automatic rule as fallback,
the level name large and red; enemies keep living as in Quake. Built the
developer vista camera: redraw jobs drawn from a vista pose in place of
Duke's camera (`vista_camera.h`, `frame_replay.cpp` `apply_vista`), Duke left
out of the job's copy, Quake's sway; the console's `vista` command (`goto.inc`)
frames shots. Framed 24 spots, two per campaign level, from 129 raised
candidates and their variations: `recomp/assets/atlas/vistas.txt`; MINER 69ER's
are the weakest. [Note 645](../documentation/645-d20l-level-end-vistas.md).
Next: the screen itself on the spot list.

The level end over a vista, 2026-12-13 (Needs playtest). Modernized, one
player, a level with spots: when 200 ms of the exit countdown are left (the
slip is near black) `teleport.inc` holds it (`vista_hold`), the view cuts to a
random spot and fades up, Duke is left out and untouchable (god mode,
restored after), TIME TAKEN stops, the HUD, level-stats lines, crosshair and
every other tint are hidden, and our statistics page is drawn over the live
level through the menu layer at each gameplay composition (`vista_draw`,
which also polls the menu keys). The prompts follow after 2 s. CONTINUE cuts
to black and releases the countdown; the original statistics (mode 2) are
passed unseen. SAVE GAME opens our SAVE GAME list over black in mode 2 and
returns to the statistics as before. The level name is large and red (the
text call's red, its glyph colors brightened). Redraws keep the vista through
camera cuts and game-owned cameras. Spots moved to
`recomp/assets/atlas/vistas.txt`; `vista spot N` previews them. Offscreen:
RESISTANCE IS FEUDAL to HOLY TERROR with CONTINUE, and HOLY TERROR's
teleporter exit with SAVE GAME, worked as described; the hit flash over the
vista found on the way is removed. Not yet seen on the real display.
[Note 645](../documentation/645-d20l-level-end-vistas.md).

First playtest, 2026-12-13: the user found Duke playing his idle fidgets
and knuckle crack behind the screen, and asked for the title in TTK Big
Italic, title red with its shadow. The hold now keeps the native idle
countdown full and the idle owner off (30 s on the page offscreen: no
holster, no fidget); the title is TTK font set 13 (the level title card's
style) on the page's host overlay, in both places the page shows.


Full playtest of every level end, 2026-12-13 (Needs playtest). The user
reported, and this round fixed:
- Enemies stood still in the shots (E1L1, E3L2) while those at the exit kept
  firing under the screen (E2L4, E3L3, E3L4). While held, the enemy
  spawner tick takes the vista's eye as Duke's position, so enemies at the
  shot spawn, wake and move; any enemy nearer Duke than the shot is dormant.
- The exit pads in a shot were dark (E3L4): pads keep their look from before
  the exit.
- An elevator's crank (E1L2) and gunfire went on: the level's sounds carry on
  2 s, then fade over 3 s (a new general capability, D73).
- The console's `level` typed at the screen left the page over play: the page
  and vista now close when the held exit ends under them.
- The title: the level title card's size (fits 4:3; MOLOCH THE GATEKEEPER was
  cut off), and title red on the pause and briefing pages, our main menu and
  PRESS START. PRESS START is now our own page (D20L section of
  `game_menu.cpp`; the original's states 4 and 5 replicated).
- Boss levels (E1L5, E2L5, E3L5) had a black screen: two spots each.
- Spot heights for E1L3, E1L4, E2L2, E2L3, E3L4.
- The next level sometimes opened with one shot after the player had left
  the window during the screen: a capture now takes a fresh mouse press.
Checked offscreen (note 645). E3L1 waits on D26O (`dnunlock`, which should
also drain the water at its end section; implemented 2026-12-23, note 675).

Work log 2026-12-13 (second playtest): the enemies in the shot moved with
still legs and the screen looked less smooth: the vista only moved the redraw
jobs' camera, so the game itself still drew (and posed) only what Duke saw.
Now each live composition while the vista is on is drawn from it
(`frame_replay.cpp` `live_vista_begin`/`live_vista_end`: the composition's
camera gets the vista, restored at the chain close); the live frame drew 41
actors on HOG HEAVEN instead of 1. `DNTTK_VISTA_LIVE=0` compares. The sounds
now fade from the page's opening over 2.5 s (DUKE HILL's lift ran under the
2 s hold). The pause title leaves with the menu (it lingered until its
overlay timed out). `goto end` finds a level's exit in its own code when no
landmark exists (`goto.inc` `goto_find_exit`: exit room, exit pad, exit
switch's handler, or an enemies-left gate, which ends the level at once, as
for the bosses); checked offscreen on DUKE HILL (the lever: walk and use
ended the level), FAMILY JEWELS (outside room 27: walking in ended it) and
levels 27-29 (ended). New spots: FAMILY JEWELS courtyard lower with the sheep
in view, PIG FACTORY's atrium (the great shaft) in place of the crate store,
MOLOCH's two from above. Still open: the boss health bar shows under the
page on boss levels (a screen-space bar drawn before the weapon, not gated by
the status-bars bit; its drawer is not found yet).

Work log 2026-12-13 (third playtest): the user reported clipped walls at the
corners of PIG FACTORY's atrium and MOLOCH's hall, the screen dropping to 4:3
with pillars at times, the mouse and arrows lost on the page until Escape, a
stray shot as the next level began, Enter and the mouse dead at PRESS START
after the ending, the lift still heard under DUKE HILL's page, one enemy
standing still in HOLY TERROR's library and the boss bar's outline under the
page; MINER 69ER's corridor and OBEY OR DIE's factory spots replaced by the
user's own lines. Done: a clearance guard on every vista pose (the game's
segment query along the 21:9 frustum edges; an eye in the solid or near a
wall moves forward and down to the nearest clear place; PIG FACTORY's eye was
inside the corner wall and MOLOCH's two above the roof, all three fixed in
the data too, every other shipped spot checked clear at 21:9); gameplay
compositions vouch for the widescreen classifier (a view with no actor
projected dropped to 4:3); no input capture while the page is up, the level is
ending or outside gameplay, and mouse buttons cleared as a level begins; the
sound fade also fades the SPU voices sounding (DUKE HILL's lift loop, outside
the game's sound list); Duke invisible to enemies under the page; the boss
bar found (`0x80026a6c`) and suppressed under the page. Checked offscreen:
MINER 69ER's corridor shot 16:9 with the vouch, 4:3 without; the lift voice
faded to 0 (private lever savestate); the boss bar gone on MOLOCH; the
three moved spots and every other spot at 21:9. Not checkable offscreen (no
window focus, so no automatic capture): the input faults; they wait on the
playtest. Details in note 645.

2026-12-13, fourth playtest fixes. THE REAPER's real kill corrupted the GPU
list (lines, 1-2 frames a second): the third round's boss-bar fix handed the
bar routine a packet copy in mod memory the DMA walker refuses. Now the
bar's two packets (`0x800be518`, `0x800be538`) are flattened in place under
the page and restored after; THE REAPER's kill was then reported clean.
WING'ED DEATH and MOLOCH still showed the bar for the player with the
intermediate rule, never in the lab: each page now logs the bar draws it
hid. Teleporter pads no longer flare as the page opens (MOLOCH, BLOOD BATHS).
CONTINUE and SAVE GAME drawn at once, input after 0.4 s. SAVE GAME opens over
the live vista in the player's aspect (was over black in 4:3, staying 4:3
after Escape); the save keeps Duke's own god flag and its load reopens the
page. HOG HEAVEN's town spot replaced by the courtyard; FAMILY JEWELS tilted
down. New `recomp/tools/local/level_end_lab.py` ends each level as a player
does (exits walked into, bosses shot dead) in a private offscreen game and
checks the page, the save round trip and CONTINUE. Details in note 645.

2026-12-13, fifth playtest. The boss bar was confirmed gone on all three
bosses. BLOOD BATHS' pads (and the one Duke steps into) no longer go dark as
the level ends: they keep their play look once the exit starts. Vista mode:
the console's `vista` in play now leaves nothing over the picture (HUD, level
stats, title card, overlays, crosshair, flashes, boss bar, toasts, fps
block), fades the game's sounds (the jetpack hum) and keeps Duke unseen;
`vista off` restores it all. Toasts also hidden under the level-end page.
FAMILY JEWELS' second spot is the user's line. The ridge artifact seen from
it is the same with the original sky geometry: filed D17CF. Checked
offscreen: vista mode on and off (HUD, stats, fps, sounds at volume 0,
invisibility held then restored), BLOOD BATHS and MOLOCH pages with lit pads.
Filed D17U1, D17U2, D45B; DUKE HILL's and PIG FACTORY's manual endings are
in GAME_MANUAL.md. Details in note 645.

2026-12-13, vista mode follow-up. The jetpack could be heard in vista mode
after F11 (a fullscreen switch: focus lost and regained while Duke flew on).
The list fade only reached sounds in the game's list and voices sounding
when it began; a sound keyed later outside the list played at full volume.
Vista mode now uses a framework voice gain instead
(`spu_set_voice_gain`, the emulated SPU's 24 voices and their reverb send,
never the CD bus): every game sound, whenever it is keyed, glides to
silence in 0.4 s and back on `vista off`; music and Duke's streamed lines
play on. Leaving play (title, load screen) restores the gain. Lab
(offscreen, TIME TO KILL, jetpack on, thrust and forward held, the voice
tap per phase): play rms 1645, vista mode 0 through 8.5 s of flying and a
capture drop and regain, after `vista off` 2292. The level-end page keeps
its own list fade. Filed D17CG (the LA lamp posts' untextured tops).

2026-12-14: User accepted; closed out. Follow-up for the challenge stages
filed as D20L1.

### D20L1 - End-screen vistas for the challenge stages

**Status: Done (user-accepted 2026-12-14). Dependencies: D20L (Done).**

D20L gave every campaign level a level-end screen over a vista shot; the
challenge stages (E1C1-E3C2, levels 21-26) have no spots and still end on
the black statistics screen. Give each its own.

- First establish how each stage ends (the timer, an exit, a teleporter;
  the D36Q level-end standard, note 622) and that D20L's hold, page and
  CONTINUE path runs there: the challenge timer (D20M) and the stage's
  own end code may skip the exit countdown the hold waits on.
- Frame two spots per stage in `recomp/assets/atlas/vistas.txt` with the
  console's `vista` (D20L's look: wide, lit, the stage's character, no
  walls in the eye; the clearance guard passes), at 16:9 and 21:9.
- Extend `recomp/tools/local/level_end_lab.py` to the stages (end each the
  way a player does) and run it with `--save`; a stage the lab cannot end
  is listed with the reason, as MINER 69ER and PIG FACTORY are.
- The black page stays for Vanilla and for any stage that cannot hold.
  Update note 645 and the manual's level-end paragraph.

2026-12-14 (Needs playtest). The stages end like HOLY TERROR's beam-out
(exit pad once the enemies-left count is 0, state 6, then the state 7
countdown), so D20L's hold runs there as is: its refusal of the stages is
removed. The game sets the stage's COMPLETED bit before the hold and stops
the stage timer at the exit, so the page reads COMPLETED and the timer stays
still. A stage whose time runs out never reaches the exit (REPLAY LEVEL /
GIVE UP over play; GIVE UP's FAILED screen stays black). Two spots per stage
in `recomp/assets/atlas/vistas.txt`, framed offscreen from 112 candidates,
96 variations and two hand rounds (the crate warehouse, the cave hall and its
exit pad, the banner courts, the well room and the sewer maze, the two crate
stores, the sand arena from its stands); all clear at 16:9 and 21:9. Fixed on
the way: the stage's in-play messages (ALL ENEMIES DESTROYED) overlapped
COMPLETED under the page and, with the stage timer, stayed over the picture
in vista mode: both hidden there, in the live frame and in the redraw
workers (the quiet flag now travels in RenderState). `level_end_lab.py
--levels challenges` ends each stage at its pad and checks COMPLETED and the
still timer: 6 of 6 at 21:9 and at 16:9 with SAVE GAME, save and load;
campaign sample (1, 8, 12, 28) 4 of 4. Vanilla not run offscreen (the
developer goto is refused there); the change acts only in Modernized. Not
seen on the real display. [Note 645](../documentation/645-d20l-level-end-vistas.md).

First playtest (2026-12-14): the user ended CHALLENGE STAGE 1 with the
console `endlevel` and got FAILED on a black page. Cause: `endlevel` wrote
the level-complete end code directly, skipping the exit (no exit countdown,
so no vista) and the stage pad's completion bit (so FAILED). Fix (Modernized):
`endlevel` queues the game's own exit call 0x80094a38(3) on the game thread,
as `goto end` does for a boss level, and on a challenge stage sets the bit
0x800d79f7 |= 1 << (level - 21) after it, as the pad routine 0x8009501c does.
Vanilla keeps the raw end code. Offscreen: stage 1 `endlevel` held over its
vista, COMPLETED, timer still, CONTINUE to the next level; DUKE HILL
`endlevel` held over its vista and moved on.

User accepted (2026-12-14): every challenge stage tested on the real display.

### D20L2 - Failed challenge stage statistics over a vista

**Status: Done (user-accepted 2026-12-14; closed 2026-12-14). Dependencies: D20L, D20L1, D42.** [Note 647](../documentation/647-d20l2-challenge-rewards-and-failed-screen.md).

The user let E2C1 time out and saw the original statistics screen (FAILED)
over black, the screen D20L replaced for every completed level. The user also
reported keeping the Laser Gatling after one failed run and not after
another, and asked whether clearing the enemies grants the reward without
the exit.

**Investigation (2026-12-14):** the reward is the stage's done bit, which is
also the upgrade mask (`player+0x85f`); only the exit pad sets it
(`0x8009501c`, after the enemies are cleared). In the lab, with every enemy
of E2C1 killed and the timer run out, GIVE UP and FAILED gave nothing, and
the next level began without the weapon. The run that kept it was a replay
of a stage already won in that game (its flags show the record already
owned at the start): the bit is permanent once earned, the original's
design. No reward change is needed. The failed stage is the one remaining
one-player route to the statistics on black (sweep in note 647).

**Proposed:** GIVE UP on a stage (Modernized) keeps the level running as
D20L's hold does, cuts to one of the stage's D20L1 vista spots and opens our
statistics page over it with FAILED; CONTINUE sends the original's `0xfe`
and passes the original statistics unseen; SAVE GAME over the vista as in
D20L. Vanilla unchanged.

**Acceptance:** every challenge stage, timed out and given up, shows FAILED
over a vista of the stage, never black; CONTINUE goes on to the next level
with the stage's weapon taken away as before; SAVE GAME and loading it work
as on the D20L page; the lab (`level_end_lab.py`, extended with a timeout
route) passes on all six stages; Vanilla keeps the original screen; the user
confirms.

2026-12-14 (Needs playtest). GIVE UP on a challenge stage (REALLY QUIT? YES,
after a timeout or a death) now opens D20L's statistics page over one of the
stage's D20L1 spots, reading FAILED, with the level running under it
(Modernized, one player). The death list closes as before (sound and music
resumed, unpaused) but sends no event; CONTINUE cuts to black and sends
GIVE UP's own `0xfe`, so the original statistics run unseen and the stage's
exit code takes the weapon away as before. The stage timer check
(`0x80025db0`) reopens the death screen every unpaused tick while the time
is at or under one tick, so the timer is held at 0 under the page (put back
for a save, so a save is the original's state). SAVE GAME over the vista as
D20L's; loading the save reopens the page, either at the next composition or,
when the timer check opens the death screen first, by a silent GIVE UP at
that screen. `level_end_lab.py --route timeout` runs each stage's timer out
and gives up: 6 of 6 stages with `--save` (FAILED, unpaused, timer held,
aspect, vista drawn, god and unseen, smooth, SAVE GAME, save, load reopens
the page, CONTINUE to the next level, stage bit still clear there).
Regression: the exit route on stage 2 and on level 8
with `--save`, 2 of 2. Vanilla (offscreen, pad presses): the original death
screen, REALLY QUIT?, the black FAILED screen. Not seen on the real display.
[Note 647](../documentation/647-d20l2-challenge-rewards-and-failed-screen.md).

2026-12-14, playtest: the user played the stages through on the real
display. Won stages gave their weapons at the exit pad; a given-up stage gave
none (CHALLENGE STAGE 6 given up after a timeout: BLOODBATH without its
weapon); the FAILED page over the vista as intended; the timeout's frozen
frame under REPLAY LEVEL / GIVE UP is kept. User accepted. One change from
the playtest: GIVE UP's confirmation asked the original's REALLY QUIT?, which
reads as quitting the game; our page now asks REALLY GIVE UP? (Vanilla keeps
the original). Offscreen, stage 6 timeout route: 1 of 1, prompt shot
checked. Filed from the same playtest: D20L4 (a death on a stage plays out
like a campaign death), D63A2 (the RPG flickers on CHALLENGE STAGE 6), and a
costume note on D18E.

### D20L4 - Challenge stage death plays out like a campaign death

**Status: Done (user-accepted 2026-12-15; closed 2026-12-15). Dependencies: D20L2, D42.** [Note 647](../documentation/647-d20l2-challenge-rewards-and-failed-screen.md#d20l4-a-death-stops-the-stage-clock).

Report (D20L2 playtest, 2026-12-14): when Duke dies on a challenge stage the
game cuts to a frozen frame under REPLAY LEVEL / GIVE UP. In the campaign a
death keeps the level running and the camera follows the enemy that killed
Duke. The user wants the stage death to play out the same way, then offer
the stage's choices (REPLAY LEVEL / GIVE UP). The frozen frame after a
timeout stays as it is (liked in the same playtest).

To find: how the stage death differs from the campaign's (the challenge
death path pauses at once, as the timer check does), where the campaign's
death camera and the death list take over, and that GIVE UP then still opens
the FAILED page over a vista (D20L2) and REPLAY LEVEL restarts the stage.
Modernized only; Vanilla keeps the original.

2026-12-14 (Needs playtest). Cause: the stage death already plays out as in
the campaign (D42's held scene: live level, killer turn, PRESS E TO OPEN
MENU), but the stage clock (`0x800d82e0`) kept counting under it. When it
reached its end, the timeout check (`0x80025db0`) put Duke in the waiting
state, paused and opened REPLAY LEVEL / GIVE UP over the frozen frame. In
the original the death screen opens about 1.5 s after the fall, so the clock
never ran out under a death. Reproduced on a private copy of the playtest's
CHALLENGE STAGE 6 savestate (38 s left): killed at once, the scene cut to the
frozen list 38 s later. Fix (`game_menu.cpp`, `death_update_entry`, Modernized
one player): on a stage the time left at the death is kept while Duke is
dying; it runs again once he is up (REPLAY LEVEL, dnkroz). Lab on the same
copy: the scene stays live and unpaused for 50 s with the clock unchanged; E
opens the list; GIVE UP opens FAILED over a vista and CONTINUE reaches the
next level; REPLAY LEVEL restarts the stage with a full, running clock.
Regression: `level_end_lab.py --levels 21,26 --route timeout`, 2 of 2 (the
timeout's frozen frame and FAILED page unchanged). Vanilla does not run the
hook. Not seen on the real display.

2026-12-14, second round (Needs playtest): the user asked for the level to
stay live under REPLAY LEVEL / GIVE UP too, rather than the paused frame. On
a stage, E on the death scene now opens the death list as our own page over
the running level (`death_live`, drawn into the menu layer at each
composition as D20L's page is; the original's death screen, which pauses,
never opens). The dying count and the stage clock stay held under it; no
gameplay capture is offered meanwhile (`death_list_live`, `pc_input.cpp`).
REPLAY LEVEL and GIVE UP put Duke in the waiting state the original's screen
leaves him in, then act as before (REPLAY LEVEL's event `0xfd` with the death
screen's reset and the resume flag; GIVE UP opens FAILED over a vista).
Escape returns to the scene; the closing key is held from the game until
released (it opened the pause menu in the lab). The campaign's death list
and the timeout's list are unchanged (paused). Lab, private copy of the
stage 6 save: list over the live level (unpaused, about 95 updates in 1.5 s,
clock unchanged), Escape back to the scene and E again, a prompt's Escape
keeps the list, GIVE UP to FAILED and the next level without the weapon,
REPLAY LEVEL restarts with full health and a running clock; a fresh stage 6
killed by an enemy: the picture keeps changing under the list as the view
follows the killer. Regression: `level_end_lab.py --levels 21,26 --route
timeout`, 2 of 2. Not seen on the real display.

2026-12-15 (Needs playtest): the user gave up CHALLENGE STAGE 3 after a
death and the page read COMPLETED. The game played had already won that
stage (its stage byte `0x800d79f7` was `0x14`: stages 3 and 5), and the page
read the stage's bit, as the original's statistics screen does. A given-up
stage's page now always reads FAILED; the bit (the stage's weapon) is left
as it was. Lab on a private copy of the same save: travel to the stage, die,
GIVE UP: FAILED, CONTINUE to the next level with the byte still `0x14`; a
stage won at its exit pad still reads COMPLETED (`level_end_lab.py --levels
23`, pass).

2026-12-15: User accepted. Done.

### D21 - Reworked SOUND menu and configurable C held crouch

**Status: Done (user-accepted and closeout authorized 2026-10-27).**
Rework SOUND in the existing TTK menu style: MASTER, SOUND EFFECTS, MUSIC,
SPEECH and stereo/mono MODE. Reuse existing audio owners and confirmed-settings
persistence. C is HELD CROUCH: press to keep crouching, press again to stand.
Ctrl or Space cancels the toggle without immediately crouching or jumping;
release and press again for the normal action. It is configurable in KEY
BINDINGS; Left Ctrl remains momentary. Custom mappings
are preserved. This supersedes the initial mistaken secondary-hold implementation.

User explicitly rejected the accessibility panel. No new accessibility screen,
view-bob relocation, text sizing or subtitle work in this job. The user later
clarified that the requested C binding is a crouch toggle.
Concurrent voice/music remains D18B, not a prerequisite for this menu redesign.
[Note 282](documentation/282-d21-accessibility-sound-design.md) records the current
scope, source findings, preview and verification requirements.

**Acceptance:** correct channel/action behavior, confirm/cancel and persistence;
original-style title/pause menu at 60/120; configurable held C crouch with safe
migration and overlapping inputs; existing options and Vanilla preserved.

### D21A - Momentary crouch takes over the C toggle

**Status: Done (user-accepted; closeout authorized 2026-10-27). Dependency: D21 (Done).**
User confirms D08K12 works, then requests this focused D21 correction: while
C-toggle crouch is active, pressing the configured momentary crouch action
clears the toggle but keeps Duke crouched for the entire hold. Release requests
standing through existing clearance checks. Preserve Space cancellation,
ordinary momentary crouch, repeated input, custom keyboard/mouse bindings,
save/load behavior and D08K12 crouch running. Acceptance: no standing on Ctrl
press/hold; stand on release where there is room; low clearance stays safe.
User accepted the correction and authorized closeout, commit and push.

### D26 — Backtick debug console (fps and helpers)

**Done — explicit user acceptance (2026-09-28).** Console look and behavior signed
off: scrollback echo, multi-line `help`, unknown/errors in console only, `fps`
persistent top-left debug block, `clear` / `quit`. F unbound; Scroll Lock is holster.

**Acceptance met:** backtick open/close; scrollback; persistent fps overlay;
gameplay/capture/menus intact.

### D26A - Debug level-select panel for whole-game testing

**Accepted - 2026-10-04.** User accepted. Backtick console `levels` lists the 21 levels
the original title level-select cheat offers (game names from `0x800c3d2c`);
`level N` ends the current level with the pause menu's restart code (0xfd) and
switches the index inside the original mode 1 init, which loads level N.
Offscreen: all 21 levels load in one session with their own overlay, Old West
round trips, savestate save/travel/load, Vanilla, pause/title refusals. Candidate
`58f4fb3532f384edb74291b398b992c066364912a40edd07cfe04f3560804851`. See
[note 101](documentation/101-d26a-level-select.md).

User request, 2026-10-04: testing infrastructure so the user can
travel through the whole game, find problems, make savestate reproductions and
stand up small jobs without replaying normal progression.

Required: open a debug level selector, see the available levels, select one,
enter it quickly, then play normally and use savestates.

- Keep the UI simple: the cheapest reliable debug list (D26 console, a host
  overlay or an existing PSXRecomp/runtime debug menu primitive). Proper menu
  style is D19, much later.
- Use the game's own level identifiers/data and its own level-start path where
  possible (LEVELxx/DBxx tables, the level index at `0x800be570`); avoid
  duplicated hard-coded lists.
- Development-only shortcut: it must not change normal progression, saves or
  memory cards, and is opened by an explicit debug hotkey or console command.
  Document how to open it in the manual.

**Acceptance:** every selectable level loads into normal play from the panel,
savestates work there, normal progression and saves are untouched, and the
user can use it to survey the game (enabling D22B, D11D, D12B and D17R
verification).

### D26B - Own view and control selections across transitions

**Done (user-accepted 2026-10-23).** Implementation and verification: [note 207](documentation/207-d26b-view-ownership.md). Expanded by the user from the console report to
ownership of first/third-person view and Modern/Legacy controls across console,
menus, focus, saves/loads and gameplay transitions. Investigate all writers and
separate persistent player intent, temporary input suspension, and authenticated
camera/state support. Preserve explicit selections and identity guards; do not
silently substitute Legacy controls when input capture is temporarily absent.

**Acceptance:** console/menu/focus and save/load routes preserve the selected
view and control scheme, with reliable automatic recovery and no unintended
third-person flash caused by input suspension. Explicit settings changes still
work. Test first/third person and Modern/Legacy, paused and gameplay saves,
repeated/rapid transitions and supported traversal. Explain genuine scripted or
unsupported camera overrides and verify return to the selected view. Vanilla
remains unchanged. User gameplay confirmation required.

### D26C - Console command history

**Accepted (2026-10-06).** Built the same
evening the user asked again (Up in the console recalls
the last command typed, plus a history command):
Up/Down recall (newest first; Down past the newest clears the line) and a
`history` command (64 kept, consecutive duplicates once), in the framework
`main.cpp` console. Checked through the real console: Up recalled
`spawn steroids` and Enter ran it; `history` listed both commands. See
[note 111](documentation/111-d26e-debug-spawn.md).

**User request, 2026-10-05.** Up Arrow recalls the
previous command, Down Arrow the next, like a standard shell. Do not
over-design it.

**Acceptance:** Up/Down walk the session's entered commands; editing and Enter
behave as before.

### D26D - Level select: authoritative order, numbering, names and categories

**Done (user-accepted 2026-12-08).** Levels are numbered in campaign play order
from the game's own next-level routine and shown as Duke 3D style episode
codes: `level e1l4` is GOLD AND GUNS, `level e1c1` a challenge stage (level
takes codes only); `goto 3` travels by the internal index (goto takes indices
only; `goto list` is the index grid); hidden levels open only with
`level force #N`. See
[note 628](documentation/628-d26d-level-numbering.md) and the work log below.

**User request, 2026-10-05 (most important tooling issue from the
game-wide playtest).** The D26A list follows the title cheat's level indices
(0-3, 5-12, 21-29), which do not match the game's campaign numbering: there are
gaps (no 4) and odd numbering later on, so "Level 12 has this bug" is
ambiguous. Do not fill gaps by guessing.

Use the game's own data as the authority: level index and overlay tables
(`0x800be570`, file id `0x1ad + index`), the name table (`0x800c3d2c`), the
next-level function `80027fc0` (campaign order, challenge-stage and boss
branches), the title cheat cycle `80022d48` and any other level-select or
indexing structures the original has; reuse them rather than an invented
numbering. Cross-check the campaign progression with the complete guide
<https://gamefaqs.gamespot.com/ps/197177-duke-nukem-time-to-kill/faqs/3834>,
which also documents the original's cheat level select (regular levels,
bosses, challenge stages).

The console should distinguish campaign levels (gameplay order, campaign
number and name), boss levels (chronological position or clearly marked),
challenge stages (separate or clearly labeled), and other valid maps
(multiplayer, test, unused, special) that load safely, listed separately.
For each entry record the display/campaign number, name, internal level/map
ID, category and chronological order. Keep the UI simple; correctness and
reproducibility matter, not styling. Keep a way to address the internal
index so existing notes stay usable.

**Acceptance:** the list matches the game's own progression data and the
guide, every entry loads as before, earlier reports that used console indices
(D22C, D23C, D23D, D08T2) are re-mapped to the new numbering; the user
confirms.

#### Work log 2026-12-08 - campaign numbers from the next-level routine

The user chose campaign numbers for typed levels, with the internal index kept
as `#N`.

- **Authority.** `0x80027fc0` (jump table `0x800135c4`) disassembled from the
  owned EXE; its cases match note 600's table. `level_select.cpp` ports it
  exactly (`game_next`, the statistics exit's call) behind two SHA-256 guards
  (routine 0x164 bytes, table 0x74 bytes). The campaign is the chain from
  index 0 to the level whose next is past the levels (29): 15 levels, bosses at
  5, 10 and 15. Challenge stages C1-C6 are the levels whose challenge-item
  branch differs. Guards failing: labels fall back to `#N`.
- **Guide cross-check.** Seth Paul's GameFAQs FAQ (faqs/3834; archive.org copy
  of 2010-06-15, the live site refuses agents) numbers Level 1 Time to Kill to
  Level 15 Moloch the Gatekeeper in the same order, bosses at 5, 10, 15, and
  the challenge stages from levels 1, 3, 6, 9, 11 and 13. Its "9" for
  Resistance is Feudal is its own slip (its level 8); the game sends index 7
  to stage 24.
- **Console.** `levels`: campaign in play order, one row per run of an era,
  cells `4 GOLD AND GUNS #3`; CHALLENGE STAGES (`C2 from 3 #22`); hidden levels
  as `#N`. `level N` / `cN` / `#N`; a hidden index answers `goto #N`
  (Modernized) or `level force N` (Vanilla); `level force` keeps the raw index.
  `goto` takes the same words (alone or before room/object/at); landmarks keep
  the index as data, replies show the number. Savestate panel slot line and
  `lamp` listings show the number. The console highlighter colors `C2`, `#13`
  and the trailing `#N`. `atlas.py`, `pgo_train.py`, `performance_audit.py` now
  send `level #N`.
- **Re-mapped** in their entries: D22C Level 11 = 13 LET THE GAMES BEGIN; D23C
  Level 6 = 7 FAMILY JEWELS; D23D Level 9 = 11 PIG FACTORY; D08T2 first
  medieval level = 7 FAMILY JEWELS. Live examples in the manual and handoff
  moved to the new numbers; older notes stay in index form (note 628).
- **Evidence (offscreen, private card copies, lab `recomp/analysis/d26d/`,
  player files hash-checked unchanged).** Modernized: from a new game,
  `level 1`-`15` and `c1`-`c6` each arrived at the expected index (6-8 s) with
  its own overlay resident (byte-equal to the disc except level 0's two known
  data bytes, note 600); `level #3`, `goto 2`, `goto #13`, `goto c1` and
  `level force 4` arrived; `goto 4` in GOLD AND GUNS: "Already in level 4";
  `goto rooms`/`goto here` show the number (here also `#3` and the landmark
  index); `level 4` then `endlevel` and CONTINUE reached index 27 (5 THE
  REAPER). Refusals: `level 16`, `0`, `c7`, `#99`, `x`, `goto 16` (no such
  level), `#4`/`#14` (hidden, with the right command). No dispatch misses,
  fallbacks or refusals in the logs. Vanilla (`--vanilla`, game started with
  pad presses): `levels` with the Vanilla hints, `level 2`, `c3`, `#27`, `1`
  all arrived.
- **Not verified:** the console grid's colors and the savestate panel's
  label on screen (no screenshot taken); the user's own use for reports.

#### Work log 2026-12-08 - episode codes (option E), hidden levels by force only

The user asked for alternative layouts; a private design canvas drew the
built version and four options (chapters, timeline, table, Duke 3D episodes).
The user chose the episodes plus the hidden levels as the current version
lists them (option E), then decided that hidden levels open only with
`level force #N` so nobody opens one by accident, and dropped the explanatory
lines under the episodes.

- **Codes.** The order is split into episodes at each boss: E1L1 TIME TO KILL
  to E1L5 THE REAPER, E2L1 OBEY OR DIE to E2L5 WING'ED DEATH, E3L1 PIG FACTORY
  to E3L5 MOLOCH; challenge stages E1C1/E1C2 (from E1L1, E1L3), E2C1/E2C2
  (E2L1, E2L3), E3C1/E3C2 (E3L1, E3L3). `level_label` gives the code
  everywhere (console, `goto`, savestate panel, `lamp`); `level_parse` takes
  `e1l4`, `e1c1`, the play-order number, `c4` and `#3`.
- **List.** One block per episode (rows labeled `EPISODE 1`, then its era),
  three cells a row, bosses marked `boss`, the episode's stages last; then the
  hidden levels as before under "Hidden levels: type level force #N".
- **Hidden levels.** `level #N`, `goto #N` and `goto #N room R` refuse a
  hidden index and name `level force #N`; `level force` now requires the `#`.
  `goto room R` works inside a hidden level once opened. `atlas.py` sends
  `level force #N`. The highlighter colors leading codes (`E1L4`, `E1C1 E1C2`).
- **Re-mapped** to codes: D22C E3L3, D23C E2L2, D23D E3L1, D08T2 E2L2; manual,
  handoff and status examples use codes.
- **Evidence (offscreen, lab `recomp/analysis/d26d/`, player files
  unchanged).** Modernized: `level e1l1`-`e3l5` and the six stage codes each
  arrived at the expected index with its own overlay; `level 7`, `level c4`,
  `level #3`, `goto e1l2`, `goto e1c1` and `level force #13` arrived; `goto
  rooms` worked inside #13; `level e1l4`, `endlevel`, CONTINUE reached E1L5
  (index 27). Refusals: `e4l1`, `e1l6`, `e1c3`, `c7`, `16`, `0`, `#99`, `x`,
  `level force 4` (usage), `level #4`/`#14`, `goto #13` and `goto #13 room 2`
  (hidden: use `level force #N`). Vanilla: `level e1l2`, `e2c1`, `#27`,
  `level force #4`, `level 1` arrived. Final build: `levels` without the
  removed lines; `goto #13` wording checked.

#### Work log 2026-12-08 - the list laid out like the design

The user found the first episode list too tight and asked for the canvas's
spacing, with `EPISODE 1` in the heading color and the era in a new color.
Each episode now has a header line (`EPISODE 1   OLD WEST`), its levels three
to a row under it, and a blank row between blocks (a one-space line: an empty
one has no height, and one untabbed line keeps a tabbed block aligned); cells
are padded three spaces. New console color `Syn::era`, ember orange
`#ff9f5a`, for the era (added to the local font picker as Console ember);
`boss` gold and `challenge` cyan as on the canvas. Offscreen screenshot with
the console open (`console_ui`, lab `shot.py`): the blocks, colors and gaps
match the canvas. The canvas's option E uses the same era color.

#### Work log 2026-12-08 - level by code, goto by index

The user decided each command has one job, to keep them from overlapping:
`level` takes the episode codes only, `level force #N` any internal index,
and `goto` the internal index only, with `goto list` bringing back the index
grid by era from before D26D.

- `level_parse` now accepts only `eXlY` / `eXcY`; `level 4`, `level c2` and
  `level #3` answer "no such level ... Type a code like level e1l4".
- `goto N`, `goto N room R`, `goto N object K` and `goto N at X Y Z` take the
  index (0-31); a code or `#N` after `goto` answers "Goto takes a level
  number: goto 3 (goto list shows them). Codes go to level: level e1l4".
  Hidden indices still refuse with "type level force #N". Replies read
  "Traveling to level 6 FAMILY JEWELS..." and `goto here` gives the index.
- `goto list` (`level_index_list`): the D26L4 rows PRESENT DAY, OLD WEST,
  MEDIEVAL, ANCIENT ROME, BOSSES, CHALLENGE STAGES, then the hidden rows.
- `atlas.py`, `pgo_train.py` and `performance_audit.py` send
  `level force #N`. Manual, note 628, status/handoff horde commands
  (`goto 1`, `goto 9 room 25`, `goto 3 room 16`) and the re-maps use the new
  forms.
- **Evidence (offscreen, lab `split.py` / `room.py`, player files unchanged).**
  Refused as designed: `level 4`, `level #3`, `level c2`, `level x`,
  `level force 4`, `goto e1l4`, `goto #3`, `goto 13`, `goto 13 room 2`,
  `goto 99`. Arrived: `level e1l4` (3), `goto 6`, `goto 27`, `level e2c1`
  (23), `level force #13`; `goto 3 room 12` placed Duke in level 3 room 12.
  `goto list` and `levels` checked in screenshots.

#### Work log 2026-12-08 - dnscotty

The user asked for Duke 3D's level-warp cheat. EDuke32's `cheats.cpp` and
`osdcmds.cpp` were read first (note 628, dnscotty section). `dnscotty###`:
the episode digit, then the level in two digits; 06 and 07 the episode's two
challenge stages (user choice); campaign levels only. Typed in play (digits
are taken while a code is being typed) or entered in the console. As in
Duke 3D, a bad number does nothing and shows nothing (user choice), and the
cheat works on the death scene (the user confirmed Duke 3D allows it): the
death hook takes it and the travel skips only its dying check.

- **Evidence.** Typing matcher compiled on its own: `dnscotty103`, `106`,
  `307`, `xxdnscotty205` match; `dnscotty10`, `dnscottyx`, the over-long code
  do not. Offscreen (lab `scotty2.py`, `dead.py`, player files unchanged):
  `dnscotty103` -> 2, `106` -> 21, `205` -> 28, `307` -> 26, `302` -> 10;
  `108`, `401`, `100` left Duke where he was with no notice; Duke killed in
  the GOLD AND GUNS lava (dead flag set), then `dnscotty205` from the death
  scene arrived in WING'ED DEATH at full health. A typed run under Xvfb
  reached the cheat (refused on the title, as expected) but did not reach
  play, so keyboard typing in play is not verified in game.


User accepted. Closed out 2026-12-08.
### D26E - Debug spawn console command

**Accepted (2026-10-06).** User request: a debug command that
summons one of these items in front of Duke, a `spawn` command,
pointing at EDuke32's `spawn`
(https://wiki.eduke32.com/wiki/Spawn). For the D24A icon work.

`spawn <item|type>` and `items` in the backtick console (Modernized only).
The item is created about 600 units in front of Duke by the original
`CreateObject` (`0x80095a74`), the routine a destroyed container or enemy uses
to drop its item. Types whose model the current level has not loaded are
refused. Details: [note 111](documentation/111-d26e-debug-spawn.md).

**Acceptance:** in Modernized gameplay, `spawn` puts a named or numbered item in
front of Duke, it is picked up normally, and refusals are clear (unknown item,
not in this level, Vanilla, not in gameplay). Vanilla and the level select are
unchanged. The user confirms it is useful for the icon work.

### D26F - Spawning in-game items, continued (mission items)

**Done on user acceptance (2026-10-07; the
crystals work).** Built as approved: `spawn 1761` / `2761` /
`3761` drop the real red / blue / green crystal, collected by walking over it.
Also the project's first custom-pickup contract (the user asked for it to be documented
heavily, since it shows how to make custom pickups): [note 117](documentation/117-d26f-crystals.md), "Custom pickups".
Research, as first logged: the user asked why, in the first level (reachable from slot
4), a spawned green crystal does not show in the
inventory while a spawned subway key does, guessing
that the crystals are palette-swapped copies of
the green crystal and the in-game items have special properties, and asked for
a logged research job (spawning in-game items,
continued).

**Findings (verified).** See [note 117](documentation/117-d26f-crystals.md).
- `spawn green energy crystal` makes type 761, a walk-over pickup whose original
  dispatcher case sets inventory item 14 (`+0x38c`) and shows message 115
  "GREEN ENERGY CRYSTAL". The level's crystals are items 11-13, so nothing named
  appears. In level 1 item 14 is the Scrap of Paper and in level 6 the first
  Family Jewel. Where a level loads 761's model, the same spawn would mark
  those as found (not tested).
- The real crystals are different objects: types 176 (red), 177 (blue) and 178
  (green). They are not walk-over pickups. Each sits in a holder (types
  180/181), and Duke takes it with the action button. The original routine
  `0x80091cec` puts it in his hand and then sets item 11, 12 or 13.
- Palette swap: correct. The three crystal models are the same mesh and texture
  page. Only each face's CLUT differs. Type 761 uses the green crystal's model.
- The subway key (153) works because its dispatcher case sets item 6, which
  level 0 names.

**Approved design (2026-10-07, user-approved).**
Spawnable mission crystals. It combines what the cheats show (a crystal counts
once its flag is set) with `spawn` (the real crystal object in front of Duke).
1. `spawn 1761` / `2761` / `3761` (or `spawn red/blue/green energy crystal`)
   creates the game's own crystal object, type 176 / 177 / 178, in front of
   Duke with the original `CreateObject`.
2. These types have no walk-over pickup, so our code supplies one:
   - touch: Duke within the original pickup range of a crystal we spawned;
   - collect: set item 11 / 12 / 13 (one item, as the cheat does);
   - feedback: the original message (113 / 114 / 115) and pickup sound
     (`0x7005`), written the way the original pickup does;
   - remove: the object leaves the world through the game's own routines.
3. The Select inventory, the D08A5 mission inventory and the receptacles read
   the flag, so they follow with no extra code.

Rules:
- `spawn 761` stays the original generic crystal (item 14). In crystal levels
  the console notes which item it really sets.
- 1761-3761 work only in levels 0, 5 and 9. Elsewhere they are refused clearly.
- If the crystal is already found, the spawn still works and says so.
- Console only (Modernized). Vanilla is unchanged.

Open points for the build: pickup range and the original sound, message and
removal routines; crystal models in levels 5 and 9; receptacle acceptance in
play; a spawned crystal across savestate load or level change (forgotten).

**Acceptance.**
- In levels 0, 5 and 9, each of 1761 / 2761 / 3761 appears as the right color
  and is collected by walking over it, with the original message and sound.
- The crystal then shows in the Select inventory and the mission inventory, and
  the level's receptacle accepts it.
- Refusals and notes are clear (other levels, 761, already found).
- Other spawns, Vanilla and the level crystals' own take are unchanged.
- The user confirms in play.

### D26G - Console key repeat

**Done (user-accepted 2026-10-20).** Held Backspace and held characters now take
the OS key repeat (framework `main.cpp` `debug_console_event` no longer drops
SDL repeat events for them). Checked with real X keys; see the 2026-10-20 work
log. User request, 2026-10-08:** holding Backspace or other characters
in the console repeats them. Holding Backspace or a character key in the
backtick console should repeat it after the usual delay, like a desktop text
field (SDL key repeat or a host timer), without affecting gameplay input.

**Acceptance:** held Backspace deletes repeatedly and held characters repeat
in the console; gameplay keys and command history (D26C) unchanged; the user
confirms.

### D26H - Spawned weapons land far enough ahead of Duke

**Status: Done (user-accepted 2026-11-02). Dependencies: D26E (debug spawn).** User request: spawn
weapons a little in front of Duke, because a spawned flamethrower,
for example, was picked up at once. `spawn` places the item
`spawn_distance` (600 units) along the camera view (`recomp/src/ttk/spawn.inc`),
then it bounces and settles like a dropped item; a weapon such as the
flamethrower can end up within Duke's pickup reach straight away.

Initial notes (not researched): measure where spawned weapons settle versus
Duke's pickup radius, per weapon type; place weapons (and possibly all
pickups) far enough ahead that a standing Duke does not touch them, without
pushing them through walls or off ledges (fall back to the original distance,
or refuse, when the spot ahead is blocked).

**Acceptance:** spawning each weapon in front of a standing Duke leaves it on
the ground in view until he walks onto it; walls, ledges and other items still
behave; the user's playtest (flamethrower).

### D26I - Console: the numpad types

**Status: Done (user-accepted 2026-11-03). Dependencies: D26 (console), D26G (key repeat).** User request:
make the numpad work in the console. The console's key handler
(`debug_console_event` in the runtime `main.cpp`, a framework file tracked
through `recomp/patches/time-to-kill-accepted-source.patch`) maps only the
main-row letters, digits, space, `-` and `=`; keypad Enter already runs the
line, but keypad digits and other keypad keys type nothing.

Initial notes (not researched): map keypad 0-9 (with and without Num Lock, as
a desktop text field does), and decide on keypad `-`, `+`, `.`, `/`, `*`;
keep repeat (D26G) and make sure keypad keys still never reach gameplay while
the console is open. Framework edit: export the runtime patch afterwards.

**Acceptance:** `spawn 641` typed on the numpad spawns the freezer; keypad
keys repeat like the main row; nothing reaches gameplay while the console is
open; the user's check.

### D26J - Console keeps Duke's movement state (crouch, jetpack)

**Status: Done (user-accepted 2026-11-02; [note 362](documentation/362-d26j-console-input-hold.md)).
Dependencies: D26 (console), D26B (view ownership across the
console), D08K (crouch), D08Q (jetpack). Shares the console input path with
D26K.** Priority medium.

Observed (user): crouched Duke stands up when the console opens; Duke flying
the jetpack falls to the ground when the console opens. Expected: both states
continue unchanged while the console is open and after it closes.

Investigation:
- Confirm which of these causes it: the release itself (`input_release` /
  `clear`), the inactive frame (`frame.active`), the new epoch (jetpack fall
  grace, `jet_epoch`), or `crouch_toggle_context()` clearing `crouch_latched`
  in `input_frame()`.
- Separate toggle states (C crouch latch, jetpack on/off, altitude hold) from
  held inputs (Ctrl crouch, Space/climb, movement keys). A held key cannot
  stay held after its key-up is consumed by the console; decide whether it
  freezes or is released, and keep the C toggle and the jetpack itself.
- For the jetpack, decide how flight is kept while the console has focus:
  hold the current altitude (the D08Q6 hold) with no thrust, rather than
  losing the owner.
- Audit, without fixing beyond scope: swimming, ladders/poles, push-pull grab,
  precise aim and steroids.
- The frame should be "active, no new input" while the console is open, not
  "inactive"; console keys must still never reach gameplay.

Acceptance (private save copies; offscreen first, then the user's check):
1. Toggle-crouch with C, open the console, wait 10 s, close it: Duke stays
   crouched throughout, with no stand-up animation.
2. Fly the jetpack at a held altitude, open the console, wait 10 s, close
   it: Duke stays at that altitude (no fall), with the jetpack running and
   fuel use as the original's while hovering.
3. With the console open, type W, A, S, D, C, Space, E and the digits: none
   moves Duke, crouches, jumps, uses or switches anything.
4. After closing, the next gameplay input works on the first press, and the
   view/mouse capture returns as today (D26B).
5. Holding Ctrl (momentary crouch) or W while opening the console has a
   documented, consistent result (released, not stuck).
6. Vanilla unchanged; `ttk-controls-test` and `ttk-input-test` pass, with a
   new native group for the console keeping crouch and jetpack.

### D26K - No weapon holster while the console is open

**Status: Done (user-accepted 2026-11-02; [note 363](documentation/363-d26k-console-idle-hold.md)). Dependencies: D26 (console). Shares the console input path
with D26J (likely fixed together, tested separately).** Priority low-medium.

Observed (user, reported again after D08A33): with the console open, Duke
eventually goes idle and holsters his weapon. Expected: the equipped weapon
stays in its ready pose while the console is open, and closing the console
causes no draw or holster.

Known: during D08A33 this did not reproduce offscreen (slot 12 copy, about 25
s open, typing and clicks): equipment 2, the drawn weapon and the ready loop
did not change ([note 361](documentation/361-d08a33-equip-pickups.md), "Reported, not reproduced").
Get the user's exact steps (weapon, view, time open, mouse or pad).

Investigation:
- Find what holsters the weapon: the original idle timer/animation (an
  inactivity count), or a Modernized holster path that runs on an inactive
  frame or a new input epoch (`holster_pulse`, interaction and push state
  cleared by `clear()`).
- Determine whether console time counts as player inactivity, and suppress
  only the console's share without changing normal idle behavior.
- Check that opening/closing the console never resets the weapon animation
  (upper-body animation `+0x74`, equipment `+0x3b8/+0x3b9`).

Acceptance (private save copies; at least two weapon slots plus fists/a
gadget, first and third person):
1. Open the console for 60 s (longer than the idle holster time, measured
   first with the console closed): no holster, the weapon stays visible
   ready.
2. Close the console: no draw or holster animation; firing works at once.
3. With the console closed, the original idle holster still happens after
   the same time as before.
4. Vanilla unchanged; native controls tests pass.


### D26L - Console review: a rock-solid backtick console

**Status: Done (2026-11-27, user-accepted; D26L1-D26L5, shell-style blank lines on Enter and tab completion all Done; note 569). Dependencies: D26, D61.**
User, 2026-11-25, after the D61 `goto` help was redone: open a backlog
job to review the console and make it feel more
solid, possibly with a caret, and to add
missing characters such as the pipe to its font; not to be
worked on yet.

Starting points:

- **The model to follow:** D61's `goto` (`recomp/src/ttk/goto.inc`, note 559).
  - Its help is a list of examples, one per line, with what each does.
  - Its errors suggest a working example ("Try: goto room 12, ...").
  - Extras (`face N`, `quiet`, `safe`) go anywhere in the line.
  - `levels` lists the hidden levels, and `level 13` points to `goto 13`.
- **Review every command** for the same: help, spawn, items, enemies, warp,
  levels, quicksave, the option and lab commands. Unify their wording, their
  errors and their Modernized-only refusals.
- **A text caret,** with editing at the caret: left and right, Home and End,
  Delete. Built in D26L1 (2026-11-27), with mouse selection and copy and paste. The console is drawn in the framework
  (`host_osd.c`, the Quake-style console: 96-character lines, 512 history
  entries), so this is a framework edit plus the patch export.
- **Font glyphs.** The console draws with the game's font pack
  (`tools/local/build_ttk_fonts.py`): game glyphs, with a system fallback.
  Audit every printable ASCII character it can show, and add the missing ones
  in the same style. The pipe `|` is known to be missing. Done in D26L3
  (2026-11-27, note 566): every printable character in every set, and the
  keyboard types them with Shift.
- **A debug-port command to open the console**, so console screenshots can be
  checked offscreen. D61 could not show its help on screen in an offscreen
  run: the test-input keys do not reach the console. Done in D26L1: the
  debug-port `console_ui` opens the console and drives keys, mouse and paste
  (note 565); `present_shot` then captures it.
- Nice to have: tab completion of command and landmark names, and the line
  history (up and down) checked.

Work log:

- 2026-11-27 - tab completion (Done, user-accepted; D26L closed). Selected by the user (D26L
  tab completion). **Tab** completes the word at the caret, as bash
  does with show-all-if-ambiguous. One match completes the word and adds a
  space. Several extend to their common prefix. A Tab that cannot extend
  echoes `> line` and lists the matches in aligned tabbed rows (D26L4 tab
  stops).
  - **Candidates** come from the D26L2 table: commands, then each command's
    words, `goto` landmarks, `option` keys (live rows) then that key's values,
    and `spawn` item names with their spaces (in play, what `items` lists for
    the level). Numbers, `spawn enemy TYPE` and `lamp note` text get nothing.
  - **New run-time lists** `console_spawn_names` / `console_landmark_names`
    (`goto.inc`) and `console_option_keys` / `console_option_values`
    (`game_menu.cpp`).
  - **Framework (`main.cpp`, patch exported):** the Tab key, and outer spaces
    trimmed before a line runs. Before, `fps ` answered "Unknown command"; a
    completed word ends in a space. The echo stays as typed, history stores
    the line trimmed.
  - **Colors:** the listing's echo marks its last word as still being typed
    (plain, not a red typo). Listed keywords are cyan, spawn names and option
    keys violet. `help` gains a Tab footer line.
  - **Evidence:** `ttk-console-syntax-test` (29 Tab cases, the empty-line
    list, the 120 cap, colors) passes. The offscreen lab
    `recomp/analysis/d26l-tab/probe.py` (local; private copies, the player's
    files hash-checked; level 0, Modernized) completed and listed as designed,
    and `spawn armor ` spawned armor. Python suite (291, 2 skipped), the five
    CI runtime tests, and the patch checked against the pin.
  - **Limits:** no cycling or Shift+Tab; not yet seen on the real display.
    Shared by both profiles (the console is the same in Vanilla, where spawn
    names are not filtered).
  - See [note 569](../documentation/569-d26l-tab-completion.md) and the
    manual's "Tab completion in the console".
- 2026-11-27 - shell-style blank lines (Done, user-accepted). User request: as in a Linux
  shell, pressing Enter on a blank line
  adds a new line each time. Enter on an empty
  line now echoes the bare `> ` prompt into the scrollback (before, nothing
  happened), so repeated presses open space between commands. A line of only
  spaces is blank too: it echoes as typed and runs nothing (before:
  `Unknown command: .`). Blank lines are not added to `history` and reset the
  Up/Down recall. Framework edit in `debug_console_run` (`main.cpp`), patch
  exported. Evidence, offscreen (Xvfb, private profile and card copies, the
  player's files hash-checked; lab `recomp/analysis/d26l-enter/probe.py`,
  local): debug-port `console ''` gives `> `, `console '   '` gives `>    `
  with no error; `fps`, three Return presses, `history`, Keypad Enter and
  `zzz` showed three bare `>` rows, `history` listed only `clear` and `fps`
  and the Keypad Enter row. Shared by both profiles (the console is the same in
  Vanilla). Python suite (291, 2 skipped) and the five CI runtime tests pass.

### D26L1 - Console copy and paste

**Status: Done (2026-11-27, user-accepted). Part of the D26L console review; the
caret from D26L is built here at the user's request. See
[note 565](../documentation/565-d26l1-console-copy-paste.md).**
User, 2026-11-27, after testing `goto` lines from a report: open a backlog
job for copy and paste in the console, as part
of the wider console
review to come.

Today the console takes only typed keys: the framework console
(`recomp/psxrecomp/runtime/src/host_osd.c`) makes no clipboard calls, so a
command from a report or the manual has to be typed out by hand.

Wanted:

- **Paste:** Ctrl+V and Shift+Insert insert the system clipboard
  (`SDL_GetClipboardText`) at the caret, or at the end before the caret
  exists. Newlines split into separate commands run one after another (or
  stop at the first line: decide and document). Tabs become spaces, other
  control characters and characters the console font cannot draw are dropped,
  and the line keeps its 96-character limit with a clear note when a paste is
  cut short.
- **Copy:** Ctrl+C copies the current command line (`SDL_SetClipboardText`);
  a way to copy the last reply as well (for example a `goto here` landmark
  line), such as Ctrl+Shift+C or a `copy` command.
- Paste never reaches the game: no key reaches Duke's controls while the
  console is open (D26J, D26K rules kept), and pasted text goes into the line
  history like a typed command.
- Framework edit, so export the patch (`export_runtime_patch.py`) and run the
  runtime tests. Works on X11 and Wayland (SDL's clipboard), checked on the
  real display.
- `GAME_MANUAL.md` console section updated.

Acceptance: a `goto ... face 95 quiet safe` line copied from a report pastes
and runs; Ctrl+C then Ctrl+V of a typed line gives the same line; multi-line
and over-long pastes behave as documented; user playtest.

**Work log (2026-11-27, Needs playtest).** Discussed first, then a clickable
mock-up (private artifact) settled the behavior. The user chose: right click
pastes (no menu), no middle click,
drag, double and triple click as mocked up, the caret,
instant copy on select, multi-line paste running each
line, and Ctrl+W and Ctrl+U.

- Caret editing (Left / Right, Ctrl for words, Home / End, Delete, Ctrl+W,
  Ctrl+Backspace, Ctrl+U, Shift selection, Ctrl+A), click to place it.
- Mouse selection over scrollback and the line (drag, double-click word,
  triple-click line, Shift+click), copied at once on release to the clipboard
  and the X11 primary selection; Ctrl+C / Ctrl+Shift+C / Ctrl+Insert copy the
  selection or the line. Paste with Shift+Insert, Ctrl+V, Ctrl+Shift+V or a
  right-click; no middle-click. Multi-line pastes run each complete line.
- Paste tidying: lowercase, tabs and no-break spaces to spaces, a copied `> `
  prompt dropped, pipe / backtick / non-ASCII left out with a note naming
  them, the 95-character limit with a note.
- `ttk_font_layout` (shared wrap with `ttk_font_rasterize`, output unchanged)
  gives exact glyph positions; `host_osd.c` draws the caret, the highlight and
  a short `COPIED ...` note and hit-tests the mouse; `main.cpp` holds the
  editing, selection and clipboard. New debug-port `console_ui` drives the
  console offscreen (also D26L's "open the console" command).
- Evidence (offscreen, private settings and cards): editing, paste cleaning,
  multi-line and over-long pastes, mouse word / line / drag / Shift selection,
  right-click paste, screenshots of highlight, caret and note; X11 clipboard
  both ways with `xclip`. `ttk-font-test` (new layout checks),
  `ttk-inventory-test`, Python suite, runtime tests, `check_jobs.py`,
  `check_repo.py` pass; the pinned framework plus the exported patch matches
  all 99 files.
- Remaining: the user's playtest on the real display (GNOME Terminal
  Shift+Insert into the game, copy out into another app). Dragging above the
  top row does not auto-scroll.

**Closed out (2026-11-27, Done).** User accepted. Left for D26L: drag
auto-scroll above the top row, wider keyboard typing, the pipe glyph.

### D26L2 - Console syntax highlighting

**Status: Done (2026-11-27, user-accepted; part of the D26L console review). See
[note 567](../documentation/567-d26l2-console-syntax-highlighting.md).
Dependencies: D26L (font glyphs, the command review); best after D26L1.**
User request, 2026-11-27: syntax highlighting for the console.

Wanted:

- **As you type,** the command line is colored by what each word is: a
  known command, a known keyword of that command (`room`, `at`, `face`,
  `quiet`, `safe`, `object`, landmark names), a number, and an unknown or
  misspelt word (for example red), so a typo shows before Enter.
- **In replies,** the same colors for example commands in help text and
  "Try:" suggestions, and distinct colors for errors, warnings and the
  echoed command.
- **One table of commands and keywords** that the highlighter, the help and
  (later) tab completion share, so they cannot drift apart. This is the D26L
  command review's output; today each command parses its own words in the
  game side (`recomp/src/ttk/*.inc`) and the framework console only draws.
  Decide how the game hands its table to the framework console.
- **Color in the font path:** the console draws with the game's font pack
  (`build_ttk_fonts.py`) and a system fallback; per-character tint must work
  for both and stay within D23S's cost (the console image is uploaded only
  when it changes).
- Readable over every level's view and in night vision; Vanilla's console
  looks the same as Modernized's (the console is a developer tool in both).

Acceptance: commands, keywords, numbers and unknown words visibly distinct
while typing and in `goto help`; no extra GPU cost with the console open at
180 Hz (D23S measure); user playtest.

**Work log (2026-11-27, Needs playtest).**

- **Colors:**
  - Typing: gold commands, cyan keywords, green numbers, violet run-time
    names (spawn items, goto landmarks, option keys / values), red unknown
    words. The word at the caret stays plain while it can still become a
    known word.
  - Replies: the echoed command and `history` rows colored as typed;
    errors soft red, `Usage:` / `Try:` / warnings amber. Command examples
    in help, `goto help` and `Try:` lines colored, help placeholders dim
    blue.
- **One table** `src/ttk/console_syntax.cpp` holds every first word (45 with
  aliases, the framework built-ins included) and the words each knows. The
  game's names come from providers in `goto.inc` and `game_menu.cpp`.
  `help` / new `help all` are built from it; the hand-written list in
  `main.cpp` is gone. `test_console_syntax.py` fails when a handler parses
  a first word the table lacks, a table command has no handler, or the
  lamp styles, fpidle gestures and hangpose shapes are missing from their
  commands.
- **Drawing:** `ttk_font_rasterize_console` / `ttk_font_layout_console` take
  a tint per source byte (shading and alpha kept, shadow untinted, no bleed
  on the slant) and skip the Modernized gate. Vanilla's console now has the
  TTK font and scrollback like Modernized's; before, it drew only the
  command line in the 8x8 fallback. `host_osd.c` asks the game for tints
  (`ttk_console_tints`).
- **Cost:** tints are applied in the CPU rasterize that already runs only
  when the image changes, so uploads are unchanged (D23S). Classifying a
  25-row page takes about 35 us.
- **Evidence:**
  - New `ttk-console-syntax-test` (40 classifications, partial words, help
    fits, timing) and new `ttk-font-test` checks (untinted equals
    rasterize, a tint changes only its word, works in Vanilla).
  - Offscreen in game, Modernized, Vanilla and night vision (lab
    `recomp/analysis/d26l2/`).
  - Python suite, CI runtime tests, `ttk-inventory-test`, `check_jobs.py`
    and `check_repo.py` pass. Pinned framework plus patch matches all 99
    files.
- **Remaining:**
  - The user's playtest on the real display.
  - The D23S 180 Hz GPU figure (none added by construction).
  - Reply tones are read from wording (note 567, Limits).
  - Tab completion stays a D26L item; it can use the same table.

**Closed out (2026-11-27, Done).** User accepted. Left for D26L: the command review, tab completion (from this table), drag auto-scroll.


### D26L3 - Every printable character in the TTK fonts

**Status: Done (2026-11-27, user-accepted). Part of the D26L console review. See
[note 566](../documentation/566-d26l3-full-ascii-glyphs.md).**
User request, 2026-11-27, with D26L: update the TTK fonts document
with the expanded glyph set.

Acceptance: every printable ASCII character draws in the TTK style in the
console and the other host text (no 8x8 fallback, no `?`); the console takes
them typed (with Shift) and pasted; the D24A fonts page shows the new set; user
look on the real display.

**Work log (2026-11-27, Needs playtest).**

- Audit: the italic fonts lacked `# $ & * + [ \ ] ^ _ { | } ~` and a backquote
  (ten drawn from the 8x8 font, five as `?`); the 8x8 font's own `[ ]` are one
  bare bar and its `_` is blank, and it had no `` ` { | } ~``; the Microfont was
  read only to `_`.
- `build_ttk_fonts.py` `full_ascii()`: cut from the font's own strokes where it
  has a part (`|` narrowed I, `_` the hyphen re-lit below the baseline, `\` the
  slash mirrored, Medium `[ ]` from the L, `` ` `` the apostrophe turned, `$`
  the S with stem ends, `&` painted after the 8); the rest our own upright
  silhouettes leaned by the font's slant and lit by `style_shade()`, a model of
  the font's own colors fitted at build time. 8x8 additions `SYSTEM_EXTRA`;
  Microfont to `~`.
- Pack TTKFONT3 (96 glyphs; the opening double quote moved to 127 so `` ` `` is a
  real backquote); `ttk_font.cpp` reads it.
- Console (framework `main.cpp`, patch exported): typed keys use the layout's
  character with Shift; pastes keep the pipe and backtick.
- D24A fonts page: `make_picker.py` builds the glyphs with the shipping code;
  new section 17 (before/after, both fonts, the 8x8 additions, per-character
  sources), sheets and notes updated. Before/after showcase composed in Photon
  (`research/before-after/D26L/`, local).
- Evidence: Python suite 287 pass (new `test_full_printable_ascii`),
  `ttk-font-test`, `ttk-inventory-test`, the five CI runtime tests; pinned
  framework plus patch matches all 99 files; offscreen in game the pasted
  symbols ran and echoed in the new glyphs and Shift typing gave
  `| { } _ + ! @ # $ & * ( ) : " < > ?`.
- Remaining: the user's look on the real display (`&`, `*`, `^`, `~` at 11 px
  are the least certain).

**Revision (2026-11-27).** The user asked for a quick
look at ~ and ^, which looked very thin in the TTK italics,
and at { and }, whose look did not work. `^` and `~`
regenerated as thicker strokes in both fonts; `{ }` redrawn as classic braces
(straight sides, flat hooks, a short point); drawn Medium glyphs keep their
lit texels on thin diagonals. Font tests pass; page and showcase regenerated
(note 566 section 5).

**Closed out (2026-11-27, Done).** User accepted. Left for D26L: the command review (help, errors, Modernized-only refusals), tab completion, drag auto-scroll. Six runtime tests outside CI fail with or without
  this change (note 566).
### D26L4 - Console lists that read at a glance

**Status: Done (2026-11-27, user-accepted). Part of the D26L console review (its
command review). See [note 568](../documentation/568-d26l4-console-lists.md).
Dependencies: D26L, D26L2 (reply colors, the command table).**
User, 2026-11-27, selecting D26L: output such as `levels` reads
as a wall of text, and it lists the hidden and multiplayer levels
(possibly allowing a warp to the multiplayer levels from
the level command).

Wanted: lists in the console (`levels` first) that read at a glance instead
of a wall of text, and the D26L review's consistent help and errors.

Acceptance: `levels`, `help`, `items` and the other lists read clearly on the
real display; Vanilla unchanged in play; user playtest.

**Work log (2026-11-27, Needs playtest).**

- Cause found offscreen: the proportional console font never lined up
  space-padded columns, the shared wrap dropped every leading space, all text
  was one color, and scrollback rows were cut at 95 bytes.
- Elastic tab stops: replies separate columns with tabs and the framework
  console (`host_osd.c`) lines up each block of tabbed rows; console rows keep
  their indents, a wrapped tabbed row hangs under its cell, rows hold 191
  bytes. Copy keeps the tabs. Menus and cards lay out as before.
- Colors: a near-white heading tone (headings, row labels, `Levels:`), green
  numbers and violet names in list cells, the current level's `*` white.
- `levels` is an era grid (PRESENT DAY, OLD WEST, MEDIEVAL, ANCIENT ROME,
  BOSSES, CHALLENGE STAGES) with the hidden levels below as CUT LEVELS, TEST
  MAPS and 2-PLAYER ARENAS; `level N` on a hidden index names it and points to
  `goto N` (Vanilla: `level force N`). `help` / `help all` in sections,
  `items`, `enemies`, `goto help`, `goto landmarks` and `lamp help` tabulated.
- A known command without what it needs gives its usage (`warp`, `option`,
  `sfx`, `quicksave x`, `level force`); an unknown word suggests the nearest
  command.
- The user's question: yes, the arenas 15-20 are reachable since D61, with
  `goto 15` or `level force 15`, not `level 15`. Found here: they load
  `BASEOVR.OVR` (tag `0x12`, authenticated in D61 for the sound test), so they
  pass the identity check and play Modernized, unlike note 559's intent. Left
  unchanged for the user to decide.
- Evidence: native console-syntax and font tests, Python suite (291, 2
  skipped), CI runtime tests, inventory test, offscreen before/after replies
  and screenshots in Modernized and Vanilla, patch verified against the pinned
  framework (99 files). Not yet seen on the real display.

User playtest, 2026-11-27: accepted. Done.

### D26L5 - Bolder ^ and ~, and a redrawn ]

**Status: Done (2026-11-27, user-accepted). Quick follow-up to D26L3 (part of the
D26L console review). Dependencies: D26L3.**
User, 2026-11-27: ~ and ^ are still too
thin and need bolder strokes (the last revision widened them
horizontally, which should
stay as it is); ] looked
rough and should be redrawn.

Wanted: `^` and `~` in TTK Medium and Big Italic with heavier strokes at their
current widths; a clean `]`.

Acceptance: the glyphs keep their D26L3 widths; `^` and `~` read with the
weight of the letters and the hyphen; `]` is a clean mirror of `[`; user look
on the real display.

**Work log (2026-11-27, Needs playtest).** Quick job; details and
evidence in [note 566 section 6](../documentation/566-d26l3-full-ascii-glyphs.md#6-d26l5-bolder--and--a-redrawn--2026-11-27).

- `^` (Medium and Big Italic): widths unchanged (13, 21); one row taller, the
  arms 5 / 8 texels a row meeting in a solid apex, 4 lit texels and a dark
  edge per Medium arm row (was 2-3 lit).
- `~`: widths unchanged (13, 21); every column the hyphen's thickness (Medium
  3-4 rows, Big 6), was mostly one lit row.
- Medium `]`: drawn (a straight 3-lit stem with a dark right edge, bars like
  `[`) instead of the L-based `[` mirrored, whose stem came out ragged; now as
  wide as `[` (11). Big's `[ ]` and Medium's `[` unchanged.
- Verified: texel dumps, enlarged previews and offscreen in-game console shots
  before and after (`research/before-after/D26L5/`, local); font, inventory and
  console-syntax native tests and the Python suite pass. Remaining: the user's
  look on the real display.

Accepted by the user on 2026-11-27.

### D26M - Console chains and a straight exit

**Status: Done (user-accepted 2026-12-01). Dependencies: D26L.** Asked for during
the D17BF8A playtest setup: a multi-line paste stopped at the first command
that closes the console (`spawn`), so a test setup could not be pasted.

- **Chains.** `A; B; C` runs the commands in turn, and a trailing `xN` repeats
  one (at most 64), so a setup is one typed line:
  `goto 9 room 25; spawn enemy 57 x6; spawn enemy 95 x6`.
  - The next command waits until the game is ready: one-player play, no level
    travel or goto placement pending, not paused or ending. It also waits at
    least 0.35 s, as a typed command would.
  - Commands that close the console no longer cut the rest off.
  - `chain stop` cancels; a chain the game is not ready for within 90 s stops
    with a message.
  - Pumped from the gameplay event loop (framework `main.cpp`). Readiness
    comes from the title (`console_chain_ready`, `level_select.cpp`; `goto_busy`,
    `goto.inc`).
  - The debug port's console runs chains the same way.
- **`quit` and `exit`** end the process at once (`std::_Exit`), with no
  shutdown sequence. The debug port's `quit` is unchanged.

#### Work log

**2026-11-30 - implemented (Needs playtest).**
- Framework `main.cpp`: chain parse and queue, the pump, `chain` / `chain
  stop`, `exit` and the straight `quit`. Patch exported; a pristine pinned
  checkout plus the patch matched all 105 files.
- Title: `console_chain_ready` (`level_select.cpp`), `goto_busy` (`goto.inc`).
- Command table: `exit` (alias), `chain`.
- Lab (offscreen, private copies):
  - from level 0, `goto 9 room 25; spawn enemy 57 x3; spawn enemy 95 x2`
    traveled to level 9, placed Duke in room 25 and made all five spawns;
  - `exit` ended the process 0.12 s later.
- Tests: console syntax test, `ttk-console-syntax-test`, `ttk-controls-test`
  176 groups, Python 294 OK, the 9 CI runtime tests.
- Left: the user's try.

**2026-12-01 - closed out (Done).** The user pasted the level 9 setup chain in
the console (travel, room 25, both spawns) and ended the game with `exit`;
both worked. User accepted.

### D26N - A multi-line paste stops after `level N`

**Status: Done (user-accepted 2026-12-08). Dependencies: D26L1, D26M.** Found during the D08A56 playtest
setup. The user pasted three lines into the console (`level 7`, a cheat, then a
`goto` with a map point and `face`). Only `level 7` ran: Duke arrived at the
level start and the later lines did nothing. D26L1 runs each line of a
multi-line paste in turn, and D26M chains wait for level travel and survive
commands that close the console, so the rest should have run once the level
had loaded.

- Reproduce with a private copy: paste `level 7`, then a `goto` line, and
  compare with the same commands as one `;` chain.
- Check whether pasted lines go through the D26M chain queue, and whether
  `level N` travel (as against `goto N` travel) counts as pending for
  `console_chain_ready`.
- Also check what happens to a cheat word (such as `dnitems`) typed or pasted
  in the console.
- Done when a multi-line paste that starts with `level N` runs every line after
  the level has loaded, in both profiles where the commands exist.

#### Work log

**2026-12-08 - fixed (Needs playtest).**

- Cause: the D26L1 paste ran its lines itself, one after another in the same
  frame, and dropped the rest as soon as a line closed the console. `level N`
  closes it, so nothing after it ran; the D26M chain queue was never used for
  pasted lines. `level N` travel already counts as pending for
  `console_chain_ready` (the travel request until the level's init call, then
  `travel_refusal` until play resumes), so no readiness change was needed.
- A cheat code in the console was not a command: `dnitems` answered with a
  nearest-command suggestion and did nothing. Cheat codes are keys typed in
  play (`cheat_codes.h`, Modernized).
- Framework `main.cpp` `console_paste`: the first complete line runs at once
  as before and the later ones go onto the D26M chain queue, each run when the
  game is ready and at least 0.35 s after the last (`Paste: N more lines, each
  when the game is ready`). A pasted line that is itself a chain expands in
  its place, ahead of the lines pasted after it; a paste while a chain runs
  waits its turn. Patch exported; a pristine pinned checkout plus the patch
  matched all 106 files.
- Title: `cheat_console_command` (`pc_input.cpp`, called from
  `level_console_command`): a cheat code closes the console and goes into its
  own slot, taken by Duke's next update (or the death scene's, for `dnkroz`)
  with the usual refusals and confirmation. The typed code's slot is cleared
  whenever capture or the console changes, so the console's cheat does not
  use it, and a console cheat does not need the mouse captured (it may not be
  again yet right after a level change). Vanilla answers `Cheat codes are
  Modernized only`. The codes are in the console table (`help all`,
  highlighting, Tab).
- Lab (`recomp/analysis/d26n/repro.py`, offscreen, private profile and cards,
  the player's files hash-checked), from level 0:
  - Modernized, the three-line paste `level 7` / `dnitems` /
    `goto 809 7350 26150 face 180 air`: travel to RESISTANCE IS FEUDAL, then
    `Giving Everything!` with the D60 level-7 key grant, then Duke placed at
    809 7350 26150 facing 180 in room 17.
  - Modernized, the same three as one `;` chain: the same result in the same
    order.
  - Vanilla (`--vanilla`), the paste `level 7` / `dnitems` / `levels` /
    `fps`: travel to level 7, then all four in the history after the load;
    `dnitems` answers `Cheat codes are Modernized only`.
- Tests: Python suite 335 OK (2 skipped), `ttk-console-syntax-test`, the 9 CI
  runtime tests; `check_jobs.py`, `check_repo.py`.
- Left: the user's paste on the real display.

**2026-12-08 - closed out (Done).** The user pasted a setup in the console
and every line ran. User accepted.

### D26O - dnunlock: all locks toggled

**Status: Done** (2026-12-23, user-accepted). Dependencies: none. [Note 675](../documentation/675-d26o-dnunlock.md).

A debug cheat like Duke Nukem 3D's `dnunlock` (read EDuke32's cheat code for
its exact behavior and message): typing it toggles every lock in the level
and shows **ALL LOCKS TOGGLED** at the top of the screen, as the game shows
its other messages.

Ours goes further: the game's puzzle locks count as locks. The crystal
sockets, the FAMILY JEWELS jewel wheel and the guns on GOLD AND GUNS are set
to solved (their flags on), so the area they guard opens. Where setting a
puzzle's state is not possible, opening what it opens is enough (for
example the elevator door on GOLD AND GUNS), as Duke 3D would have. The
point is a developer tool: flip a level's state on the fly to reach any
area.

Keep the inventory rule for cheats (D60, AGENTS.md): no used mission item is
given back, and the mission inventory's USED markers stay consistent.

PIG FACTORY (E3L1), added 2026-12-13 from the D20L playtest: `dnunlock` must
also drain the water at the end section, so the level can be ended.
Modernized and the console; one-player games.

**2026-12-23, implemented.** `dnunlock`, typed or from the console
(`unlock.inc`, tables in `unlock_rules.h`). Each level's use handler was read
from its overlay for which lock, switch or puzzle opens which objects. A use
sets every lock solved once, moves crystals and jewels into their devices as
used items, and runs the doors with the game's own controllers: the shut ones
first, and with none shut it shuts them. EDuke32 toggles each door on its own;
here the first use always leaves the whole level open. PIG FACTORY's wheels
are turned (room 61 drains) and its portal lights.

Evidence: offscreen runs of the 11 levels with locks, three uses each (93
doors open, shut, open; nothing listed twice), and of BLOOD BATHS and a level
without locks; PIG FACTORY ended by stepping into the portal; keys in hand
kept, crystals and jewels marked used and not given back by `dnkeys`; four
quick uses; one HOLY TERROR lever pulled beforehand; savestate round trip;
Vanilla refuses it. New native test `ttk-unlock-test` (also in CI).

User accepted. Known limits are in the note.

### D26P - dnmonsters leaves OBEY OR DIE's tanks

**Status: Done (user-accepted 2026-12-15).** Dependencies: D26.

During the D20L playtest the user turned enemies off with `dnmonsters` on
OBEY OR DIE and two tank machines stayed. Establish what they are (an enemy
class the cheat's filter misses, or a level device) and hide them with the
other enemies if they are enemies; keep level devices the cheat must not
touch.

Work log, 2026-12-15 (Needs playtest). The two machines are the robotic
turrets, type 622 (class 15, 8000 health, rooms 1 and 2): enemies with the
hostile flag, which the cheat skipped because it took class 6 only. The
selection is now the D10H3 auto-aim enemy rule (note 403): hostile flag
`0x10000000` and a class other than 8, so the class 15 turrets, the flyers
(classes 7, 21, 27, 52) and the bosses (26, 28, 30) hide with the class 6
shooters; dancers, civilians and props stay. A second fault found on the way:
the cheat refused the whole toggle ("Enemy toggle unavailable") on any level
placing a type past 1023, the vest pig 1044 (MINER 69ER, GOLD AND GUNS) and
the flyer 1057 (CHALLENGE STAGE 3); the type table holds 1062 types, as
`spawn.inc` reads it. `cheats.inc` only. Lab (offscreen, private copies),
levels 0, 2, 3, 5, 7, 9, 12, 21, 23, 27, 28 and 29: every hostile row hidden,
every live actor back with its health on the second toggle, the boss levels
stay in play with the boss hidden. Note 38 and the manual updated.
Remaining: the user's check.

**2026-12-15 - Done.** User accepted.

### D19AN - DRAW DISTANCE on the DISPLAY page

**Status: Done (user-accepted 2026-12-12).** Dependencies: D17P.


The DRAW DISTANCE option (D17P) is on OPTIONS > ADVANCED. Move it to OPTIONS
> DISPLAY, beside the other picture settings, keeping its key, values and
help line. Update the manual.

Work log, 2026-12-12 (Needs playtest). DRAW DISTANCE is now on OPTIONS >
DISPLAY, after RENDERER and before LIGHTING, with its key, values and help
line unchanged, and live (D17P1), so it no longer says NEXT LAUNCH. The
ADVANCED > GRAPHICS heading keeps BACKEND, FILTER, GEOMETRY and TEXTURES.
GAME_MANUAL.md (Draw distance, Graphics grades, Dynamic lights, the OPTIONS
list and the apply-at-once list) and note 166 updated. A GRAPHICS grade now
changes DRAW DISTANCE at once too. Limits: the page was not drawn in a lab
run; the user's check.


### D19AO - Left stick too sensitive in the menus

**Status: Done (user-accepted 2026-12-30). Dependencies: D19B, D09D.**

A tester with an Xbox 360 controller on Windows found the menus very sensitive to the left stick: it changed many options, and only the d-pad was usable. In the game the stick was fine.

Likely cause, read from the code: in menus the stick is turned into d-pad presses in `recomp/psxrecomp/runtime/src/main.cpp` (`controller_source_pressed_h`) as soon as one axis passes the dead zone,
3277 of 32767 by default, or 10 percent. Both axes count separately, and there is no gap between press and release. A push down with a slight lean also presses left or right, which changes the value of
the highlighted row, and a stick near the limit presses again and again. STICK DEADZONE of D09D belongs to our own reading for the game, not to this path.

- One direction at a time, the stronger one; press at about half a push, release clearly lower (find the numbers by trying). A lean while going up or down never changes a value.
- The stick then repeats like the held d-pad. The rebound past center after a fast flick (D09F) must not step back.
- Ours to read, as the menu rule in AGENTS.md asks: menu pages only, both seats, the title, pause, death and statistics pages, the inventory and the setup window if they take the stick.
- The d-pad, keys, the pointer, the game's own controls and Vanilla stay as they are.

Acceptance: recorded and synthetic pushes (light, slanted, slow, a flick, a worn stick resting at 15 percent) give exactly the steps meant; no option changes while moving up or down; the user confirms
on a real pad.

Work log 2026-12-30: one direction at a time, pressed at half a push and released at 30 percent; left and right need a clearly sideways push; the spring back past the center counts as rest; a stick held as a menu
opens is ignored until it is let go. A stick resting at 15 percent made 26 unwanted steps and makes none; settings changed by accident went from 6.5 to 0 a run. The d-pad answers as fast as before. The setup window
takes the stick too. Known cost: a very quick 40 ms push answers about 13 ms later, because the stick has to travel further. One title flick in six gave two steps in one run and was right 20 times
out of 20 on a repeat. [Note 722](../documentation/722-d19ao-menu-stick.md). Open: a hand on a real pad.

### D19AP - Apostrophe too low in the small letters

**Status: Done (user-accepted 2026-12-30). Dependencies: D24A, D19T.**

The user saw the apostrophe sitting low, near a comma's place, in the small lettering, and asked for it to be raised everywhere.

Cause: the disc keeps the small font's apostrophe two rows down in its strip, and its glyph table reads it from there (row 98, the capitals beside it from 96), so the game's own text call draws it level with
the capitals. `build_ttk_fonts.py` cut the whole strip at row 96 and kept the gap. The large font was right in both.

- `raised()` moves the Medium Italic apostrophe up two rows before the double quotes and the backquote are made from it, so they rise too.
- Old and new pack compared: only the apostrophe, both double quotes and the backquote differ, and only in the Medium Italic sets (console, savestate slot titles, LEVEL STATS, list headings).
- `test_ttk_fonts`: the marks start at the capitals' top in every italic set.
- The disc's text calls and the game's memory are untouched.

### D19AQ - Credits page

**Status: Done (user-accepted 2026-12-30). Dependencies: D19J, D19AM, D19AP.**

The design was worked out on a mock-up and chosen by the user. Modernized only; Vanilla gets no new menu line.

- CREDITS is a new line in the title menu, between OPTIONS and QUIT GAME. It opens full pages turned with left and right, as in Duke Nukem 3D; Esc goes back.
- Six pages: this version, the 1998 team at n-Space (two), GT Interactive (two) and LICENSES. The mock-up had three, with a sample of the 1998 names; the film has about 70. The film itself is not played from here: it is the game's ending (user decision, 2026-12-30).
- The first page's title is DUKE NUKEM: TIME TO KILL in red with RECOMPILED in gold under it. The maker is credited as Music Monster.
- One layout for every screen shape: it fits 4:3, as the other menus do, and a wide screen shows more of the view at the sides.
- Background: the title's own live view (D19AM) goes on. The menu keeps its full brightness; the view darkens to 40 percent in about 0.4 s as the page opens and brightens again on the way back.
- One of our own pages in `game_menu.cpp`. The names come from one list, so the game, the README and the downloads' credits cannot differ.

2026-12-30, built:

- `credits_text.h` is the one list of names; `credits_page.inc` draws the pages as host text in the 4:3 menu area (`overlay_average.inc` keeps the small letters even at 4/3 width). `test_credits_page.py` fails when README.md, the source of the downloads' CREDITS.txt, lacks a name of the first page, or a column is too long.
- The darkening is `screen_dim` in `screen_flash.cpp`: black at 0.6 over the picture and under the menu layer, joined to the title's own fades.
- A first build could play the credits film from the 1998 pages; that was removed with all its code.
- The 1998 names were read from the film's own frames, decoded from the disc. The film's long thank-yous are only in the film.
- The comma sits on the line in the small letters, as the disc has it; not changed.

Checked in the running game: 16:9 and 4:3, keyboard, mouse and a virtual Xbox pad; all six pages and the turn past both ends; the darkening both ways. Vanilla starts a game. 642 Python tests pass (two after their version and reviewed-list entries were updated); the native programs pass except `ttk-scene-test`, whose crash dump is no longer kept.

Before release: each tester agrees to be named and to the spelling. Their names are now in `credits_text.h` and README.md.

### D19AR - F7 does nothing in play

**Status: Done (user-accepted 2026-12-30). Dependencies: D24B.**

The savestate slot browser on F7 was a quick way to the saves during development. Players have SAVE GAME, LOAD GAME, F6 and F9, on the same 12 slots.
F7 and a controller button set for it now do nothing, in Modernized and Vanilla. `run.py --state-menu` brings the browser back for one launch.

### D29 - Progression items and objectives legibility (research and design first)

**Canceled 2026-10-30 (user decision): covered by D08A5/D08A18/D08A19.** The
mission inventory on `,` / `.` answers the job's core questions: it lists every
mission item the level needs (papers included) with found/total, unfound items
as silhouettes, a name card with FOUND / NOT FOUND YET / USED, Enter to use the
browsed item at its lock and a green tick once used, all kept by saves. The
Level 2 papers are combo pieces the game consumes at the lock, not codes to
read, so "what information did it contain" does not apply. Not pursued: a
distinct pickup notification, rewritten objective text and a separate
campaign-wide legibility audit; D22H still verifies every progression item and
gate works. A concrete gap seen later becomes its own small job. The original
brief is kept below for reference.

**Opened 2026-10-06 from the user's Level 2 playthrough.** A gameplay
modernization and player-legibility job, not a conventional bug. Modernized
profile only; Vanilla keeps the original presentation.

**Use case (Level 2, bank vault).** Duke collects pieces of paper whose
contents are needed later to open the bank vault. The original game tracks
this well enough for the level to work, but in the user's playthrough:

- it was not clear that an important piece of paper had been collected;
- there was no lasting way to inspect what had been collected;
- nothing said the papers held information relevant to the vault;
- at the vault, little connected the earlier pickups to what the game
  expected.

The user needed an external walkthrough. The recomp should not require one
just because progression information is effectively invisible.

**Design principle: remove unnecessary obscurity without removing
discovery.** No quest markers, no automatic puzzle solutions, no reduction
of the game to following instructions. The player should have access to
information Duke has already acquired: if Duke picked up and read a note,
the player can inspect what was on it and make the connection themselves.
For example, "Picked up: Torn Note" (or whatever matches the real item),
then later inspect it and see its numbers. Do not say "this is part of the
vault combination" unless the original context or a carefully improved
objective genuinely warrants it.

**Phase 1 (this job): investigation and design. Do not build the full system.**
Design game-wide; Level 2 is the reproduction case, not a hard-coded target.
Verify addresses and the active overlay (LEVEL02.OVR) before any hook, and use
private profile and save/card copies with the level-select panel (D26A).

Document, in a new engineering note:

1. **How the Level 2 paper/code/vault progression works internally**: what
   happens when each paper is collected; whether the papers are inventory
   items, flags, pickups, level-state variables or scripted events; whether
   the code or numbers exist as data (and whether they vary per game); how
   the vault checks progression.
2. **What items and information the game currently tracks** (inventory
   slots, key items, per-level flags), and whether the game already holds
   item names or descriptions that are never shown.
3. **What feedback the original game gives** on pickup (message, sound, HUD
   change) for progression items versus ammo and health.
4. **Whether the game's own item/progression data can be the source** of
   the information (read original state rather than inventing a parallel
   record). This is about data only: the D08A1-A3 inventory switcher is
   **not** to be extended for progression items (user, 2026-10-06).
5. **Objectives**: how the original Objectives screen stores and selects its
   text; whether text can safely be changed, extended or updated as the
   player discovers things (and the save compatibility of doing so).
6. **Game-wide audit** of similar opaque progression: documents, codes, keys
   or unusual objects, switch sequences, discovered information, invisible
   progression state, things Duke has seen or read, pickups whose purpose is
   not communicated. List them with level and type; do not redesign them in
   this job.
7. **A proposed lightweight game-wide inventory/information model**: which
   items qualify as "progression/information" items, what the player can
   inspect (name, what it contained), persistence across saves, loads and
   level transitions, and how it is derived from original game state.
8. **Presentation options** (no final visual design yet): a brief pickup
   notification distinct from ammo and health (text, sound or HUD cue),
   persistent inspectable entries (HUD panel, pause-menu inventory or
   objectives screen section), or a combination. Must not be intrusive. Uses
   the Duke font assets (D19A); later visual language belongs with D19.
   The user is considering presentation options and will bring them to
   this job (2026-10-06); fold those in before proposing a design.
9. **Objective guidance recommendation**: how much extra guidance to add
   without spoiling puzzles. Favor goals ("Find a way into the bank vault.")
   over solutions ("Collect all three notes ... enter 1234."). Objectives may
   become slightly more specific after relevant discoveries, never revealing
   the full answer.
10. **The smallest sensible first implementation to build and playtest**,
    likely the pickup notification plus inspectable entries for the Level 2
    notes through a game-wide mechanism, scoped as a follow-up job.

At minimum the eventual system must let the player answer **"What important
things have I collected?"** and **"What information did those things
contain?"**

**Acceptance (phase 1):** the engineering note answers items 1-10 with
evidence (addresses, overlay, data, observed behavior in a test run), the
audit list covers the full campaign as far as the level select can reach,
and the user reviews and approves the proposed model, presentation options,
objective guidance level and first implementation scope. Implementation
jobs are added to the board from that approval; nothing player-facing ships
in this phase.

### D42 - Death state and menu: stay on the death scene, Open opens the menu, unlimited continues

**Status: Done (user-accepted 2026-11-03; [note 373](documentation/373-d42-death-scene.md)). Dependencies: D19H, D19P, D19M, D19K, D26 (console). Prerequisite of D08G9.**
Today a death in Modernized goes straight to the D19H death list under the
original's "N CONTINUES REMAINING" (`game_menu.cpp` `draw_death`, menu value
`0x800be56a` = 15, continues byte `0x800d7411`). The user wants Duke 3D /
EDuke32 behavior with TTK's own menu:

1. **Death scene.** Duke dies and the game stays on the death scene; no menu
   opens. Third person keeps the original death animation and camera.
   First person shows a floor-level view of the scene, as Duke 3D does (see
   decision 1). A short line at the top of the screen, in the existing
   notice style, reads like "PRESS <key> TO OPEN MENU", naming the key bound
   to USE / MANTLE (`interact`, D19G KEY BINDINGS), not a fixed E.
2. **Menu.** Open/Interact on the death scene opens the existing death list
   (D19H style, no EDuke32-style menu). Escape on the list closes it and
   returns to the death scene; Escape in its prompts still backs out one
   level (D19D). Duke stays dead throughout; opening, navigating and closing
   the menu changes nothing.
3. **Unlimited continues.** CONTINUE always works; the "N CONTINUES
   REMAINING" line and every other countdown go. Keep CONTINUE, LOAD GAME,
   RESTART LEVEL, QUIT TO MENU and QUIT GAME (and the challenge stages'
   REPLAY LEVEL / GIVE UP) with their established meaning (note 147 table:
   CONTINUE `0x800d71cd` = 2, RESTART `0x800c3f34`, QUIT TO MENU via the game
   over screen, note 153). Removes the 2026-10-19 "keep CONFIRM CONTINUE for
   now" interim recorded under D19H.
4. **Console and cheats.** The backtick console opens and closes on the death
   scene (and over the menu, or the menu yields to it; decide) without
   starting a respawn, restart or menu action. Typed `dnkroz` reaches the
   cheat system while dead; D08G8 currently refuses every cheat while dead
   with a message, which stays until D08G9 adds the revive.

Investigate first: how the original reaches menu 15 from death (the death
flag `0x800be55c`, the delay before the list, D35L's actor death flags that
drop the modern first-person view), what CONTINUE restores versus RESTART
LEVEL (checkpoint, inventory, health, timers), what happens today at zero
continues (game over), where else the count is read or decremented
(challenge REPLAY decrements it, `game_menu.cpp`; the statistics screen's
CONTINUES line reads the per-level used count at stats `+0x279`), and how
the Escape pause key, the D19 menu ownership and the death screen interact.
Pin the count instead of deleting it if that keeps savestates, card saves
and the statistics screen consistent.

**Acceptance:** no automatic death menu; first person keeps a visible
floor-level scene, third person its original animation; the top line names
the bound Open key and follows a rebind; Open opens the existing list,
Escape returns to the death scene, Duke still dead; unlimited continues, no
remaining-continues text anywhere; console opens and closes while dead with
no state change; CONTINUE, LOAD GAME, RESTART LEVEL, QUIT TO MENU, QUIT GAME
and the challenge choices behave as before; savestates from before the
change still load (dead and alive); 4:3 and 16:9, 120 and 180 Hz; Vanilla
unchanged (original death screen and continues).

**Open decisions (ask when selected):**
1. First-person death camera. D35L (user, 2026-10-25) accepted the current
   behavior, where death drops first person to the original third-person
   death presentation, and closed the DEATH VIEW research with no action.
   This request asks for a floor-level first-person death view: confirm it
   reverses D35L for first person (and whether gibbed/drowned deaths, where
   there is no body to lie with, use the same view).
2. Escape on the death scene. Recommendation: Escape also opens the death
   list (EDuke32 opens its menu on Escape; in TTK Escape already opens the
   pause list in life), and Escape on the list closes it.
3. The Open key opens the menu rather than EDuke32's restart / "LOAD LAST
   GAME" prompt; confirm CONTINUE stays the first highlighted item.
4. Whether the statistics screen keeps its CONTINUES used line once the
   count is unlimited.
5. Controller: which button stands for Open and how the line names it
   before D19F icons exist.

**Risks:** the original's death sequence may time out or advance on its own
(game over, demo, attract) if menu 15 is held back; the original continue
path may depend on the count (zero -> game over) and the challenge stages
reuse it; D19 identity guards cover the death handler (`0x8008647c`);
savestates taken on the old death list must still resume sensibly; D36M /
D39 death fades and D18D music after Continue must not regress.

### D43 - Level title card: the level's name over the start of play (Duke 3D style)

**Status: Done (user-accepted 2026-11-03; [note 374](documentation/374-d43-level-title.md)). Dependencies: none required (uses D19A fonts, D08A22 scaling, D19 menu text). Independent of D42.**
When a level begins, show its name prominently near the center of the
screen, as Duke 3D shows "HOLLYWOOD HOLOCAUST": over live play, no input,
gameplay never paused, then it fades out by itself (the reference holds
about 1.5 s and fades within about 2 s). Same in first and third person.

Initial research: level names are the game's own string ids at
`0x800c3d2c` (per level, read through the string table `0x800c60f4`);
`level_select.cpp` and `game_menu.cpp` `level_title` already draw them in
the menu font, so the text and the original UI text path exist.
`level_index` `0x800be570`; mode 1 level load `0x80025438` (guarded in
`level_select.cpp`) is a candidate level-entry event.

Investigate: the level-entry event for a new level, the next level after
statistics, RESTART LEVEL, CONTINUE and a savestate load; challenge stages
(21-26) and two-player arenas; any original loading card or mission
briefing on entry that already names the level; collisions with the D08A22
mission card, top-center notices and cheat confirmations, the HUD and
widescreen margins; scaling across 4:3 / 16:9 and window sizes (follow the
presented game rect as the native HUD does).

**Acceptance:** the correct name on every level entered; centered, large,
in a Duke 3D-like treatment in the game's own font and colors; gone after a
short interval with no input; play never interrupted; 4:3 and 16:9 at 120
and 180 Hz; first and third person; the defined load / restart / continue
rules tested; Vanilla unchanged.

**Open decisions (ask when selected):**
1. When it shows. EDuke32 shows it on a new level and on loading a save (the
   death reference shows it after LOAD LAST GAME). Recommendation: new
   level, RESTART LEVEL and savestate load; not on CONTINUE after a death or
   a quickload within the same level (decide).
2. Treatment: the red menu font as in Duke 3D or TTK's large title font;
   color, hold and fade times; an OPTIONS > DISPLAY toggle (as LEVEL STATS
   in D20I).

### D43A - Level title card stays on screen when Duke teleports out right after a load

**Status: Done (user-accepted 2026-12-07). Dependencies: D43; planned after D36P and before D20L.**

Loading a savestate taken beside a level's active exit teleporter and
walking straight onto it, with no pause after the load, leaves the level
title card (for example TIME TO KILL) on screen instead of fading by
itself: something holds it through the exit. Expected: the card fades out
normally, as it does in play.

Evidence: the user's save (UI slot 6, beside the TIME TO KILL portal pad) is
copied privately to `research/savestates/d43a/`. Suspects to check first: the
card's hold and fade clock pausing while the exit state runs (D36P cuts the
exit hold to 330 ms, the statistics follow at once), or the load's own
title trigger re-arming the card.

**2026-12-07 - reproduced and fixed (Needs playtest).**

- Reproduced offscreen with a private copy of the user's save
  (`recomp/analysis/d43a/repro.py`, slot 5, TIME TO KILL pad): walking onto
  the pad (about 2.8 s) leaves no card, since it has faded by then; running
  onto it (Shift+W, about 1.3 s) cut the card at full strength, and it then
  stayed drawn, half faded, behind the statistics screen.
- Cause: the card's clock and alpha are published once per gameplay
  composition (`level_title_tick` in `game_menu_frame`); a level exit (the
  D36P flare, the D36Q time slip, the statistics) stops calling it, so the
  presenter kept drawing the last published alpha. Not the load itself: the
  load only makes an exit within the card's 2.8 s likely.
- Fix (`game_menu.cpp`): the presenter drops a card that has not been
  published for 400 ms, and the card's clock counts as stopped once the
  level's end code (0x800be55e) leaves 1. Lab: the card shows after the load
  as before and is gone from the statistics; the time slip still moves the
  still frame it starts on, which can hold the card as it was on screen.

**2026-12-07 - accepted.** User accepted. Done.


### D20M - Challenge-stage timer: own it in the HUD

**Status: Done (user-accepted 2026-12-07).**

On the challenge stages the countdown timer still draws with its border and
background box when the game runs with the minimal HUD (the user's usual
setting), so it does not match the other HUD elements. It also looks out of
line with the rest of the HUD: the HUD was reworked for widescreen, and the
timer probably still sits in its 4:3 position.

Scope: find how the game draws the challenge timer (position, box,
digits), take it over as ours, follow the HUD style setting (no box with the
minimal HUD) and the widescreen layout, and line it up with the other
elements. Test it thoroughly: every challenge stage, 4:3 and widescreen,
each HUD style and size, first and third person, the last seconds and the
time running out.

**2026-12-07 - built (Needs playtest).**

- How the game draws it: not in the status bar but in the view composition
  (0x80026bf4..0x80026e00, levels 21-26): the time formatted "%02d:%02d"
  into 0x800dd358, then the text 0x8008b454 (x + 5, y + 3, red HUD digits)
  and one sprite record 0x800beb08 (frame and dark box in one cell) at x, y.
  One player: x is the 4:3 picture's left (-235), stored with y in
  0x800d2658 / 0x800d265c. So in widescreen it stayed in the 4:3 corner
  while the enemy counter opposite moved to the wide edge, and BORDERLESS and
  HIDDEN kept its box.
- `challenge_timer.inc` (Modernized, one player, levels 21-26): at the entry
  of the text call (ra 0x80026de4; 0x8008b454 is a mod entry point, the
  sprite routine is not and adding one would change the code hash) the digits
  and the box's x global move left by the widescreen margin, as the status
  bar's left elements do; with BORDERLESS or HIDDEN the box's y global goes
  far above the picture for its call, so only the digits show. The digits
  stay with HIDDEN (the countdown is the stage's rule). Both globals are
  recomputed by the game every frame. Two players and Vanilla keep the
  original; `DNTTK_CHALLENGE_TIMER=original` (diagnostics) too.
- Lab (`recomp/analysis/d20m/look.py`, offscreen): CHALLENGE 1 at 16:9 in
  BORDERLESS, HIDDEN and FULL, and CHALLENGE 4 at 4:3 in FULL and
  BORDERLESS: digits only in BORDERLESS and HIDDEN, the box in FULL; at 16:9
  the countdown sits at the left edge level with the enemy counter at the
  right edge.
- Not run: the last seconds and the time running out (the game's own beep and
  ending, untouched), first person, other HUD sizes; for the playtest.

**2026-12-07 - the challenge icon (Needs playtest).** The user accepted the
technical result and asked for the challenge icon on the timer, fitting the
HUD in both bordered and borderless styles. `challenge_timer.inc`: at the
timer's text call the D08A20 challenge icon is drawn in its cell (the box's
left cell, divider as its edge; `hud_box_draw` cell_only) where the timer's
box began, and the box and digits move right by the cell (18 columns,
sharing the divider). The left edge now lines up with the status bar's left
column (the health box, moved out by the widescreen margin as that box is;
the 4:3 corner sat 16 further in): box x -235 -> -331 at margin 85
(`DNTTK_CHALLENGE_TIMER_TRACE=1`). Full: icon cell and time box, as the kill
counter top right; Borderless: icon and digits; Hidden: the digits only.
Offscreen shots on stage 21 in each style (`recomp/analysis/d20m/look.py`).
GAME_MANUAL.md notes it.

**2026-12-07 - HIDDEN hides the timer.** At the user's request the empty HUD
(STATUS BARS HIDDEN) shows no timer at all, so players can take clean
screenshots on the challenge stages too: the timer's text is made empty for
its draw call (the game writes it afresh every frame); the icon was already
left out there. Full and Borderless unchanged. Offscreen shot on stage 21:
nothing in the top-left corner with HIDDEN.

**2026-12-07 - accepted.** User accepted. Done.

### D19Z14 - PLAY STYLE: MODERN, CLASSIC and CUSTOM

**Status: Done (user-accepted 2026-12-24). Dependencies: D08AH7.**
The fluid motion is a large change from the original, so the menu needs one clear choice for how Duke
moves, with room for more styles later. Designed in the D08AH1 browser demo as a clickable menu.

**Design:** the D08AH motion becomes MODERN itself, not a third style (user decision, 2026-12-24): it finishes what MODERN
started and suits mouse and keyboard. CLASSIC stays the original motion and suits a d-pad and a slower pace. Changing one row
gives CUSTOM, as GRAPHICS does (D23P2), and the custom mix is kept when another style is tried. The rows sit under
CUSTOMIZE STYLE: the MOVEMENT rows from ADVANCED, JETPACK from GAMEPLAY and the new D08AH7 rows. A style never
changes key bindings, perspective, graphics or sound. A profile on the old MODERN gets the new one.

**Decided (2026-12-24):** one PLAY STYLE row at the top of GAMEPLAY with CUSTOMIZE STYLE under it, not a page of its own.
New profiles start in MODERN without a question.

CLASSIC also selects CONTROL SCHEME LEGACY (original turning and aiming); that row is in CUSTOMIZE STYLE.

**Acceptance:** each style sets exactly its rows, live and saved; CUSTOM works both ways; old profiles move over
without losing rows changed by hand; Vanilla has no such row; the pages are our own (D19Z12).

**Built 2026-12-24** ([note 692](../documentation/692-d08ah-fluid-motion-build.md)): PLAY STYLE and CUSTOMIZE STYLE, profile schema 96 with migration. CLASSIC selects CONTROL SCHEME LEGACY; each scheme keeps its own aim rows.

### D19Z15 - Smooth wheel scrolling with the pointer over the list

**Status: Done (user-accepted 2026-12-31). Dependencies: D19Z.**

On a long page such as CUSTOMIZE STYLE the wheel felt rough with the pointer over the rows, and smooth with it beside them.

- **2026-12-31:** Cause: at every notch the list moved with its highlighted row, then the menu took the row under the pointer, so the highlight and the help text changed twice a notch
(measured on CONTROLS: row 5, row 6, row 6, row 7 over two notches). Now the highlight goes with its row while the wheel turns, wherever the pointer is, and the row under the pointer is taken
once the wheel has rested 180 ms (`wheel_turning`, `game_menu.cpp`; the presenter's own hover waits too). Clicks take the row under the pointer at once, as before. Every page with a scroll bar shares it.
Checked in game on CUSTOMIZE STYLE: eight notches, no change of row on the way, the pointer's row after the rest. User accepted.

### D19Z16 - SAVED TO SLOT over the statistics

**Status: Done (user-accepted 2026-12-31). Dependencies: D20D, D50F.**

After SAVE GAME on the statistics page, SAVED TO SLOT NN lay over the HEALTH / ARMOR row and stayed there. Reported at the end of PIG FACTORY.

- **2026-12-31:** Cause: the line stood 20 above CONTINUE, which was free until D20D added rows; on a level with seven rows the last one reaches it. Nothing took it away again. It now stands where SELECT / CONFIRM
are, for three seconds, then they come back (`stats_note_until`, `game_menu.cpp`). SAVE GAME's own page is unchanged. Checked in game with a real save at the ends of OBEY OR DIE (seven rows) and CHALLENGE STAGE 1:
no overlap, the prompts back after the three seconds. `level_end_lab.py --save` takes both pictures now; its log check reports the time a save's load takes ("host work; not counted"), as other runs before this change do.
PIG FACTORY's own end was not played: the lab cannot reach it. User accepted.

### D78 - RECOMPILED on the title, the version on the main menu

**Status: Done (user-accepted 2026-12-31). Dependencies: D19AQ, D24V.**
The user asked for the main menu to show which version is running, and for its title to say RECOMPILED as the credits do.

**Acceptance:** the version is in the lower right corner of the main menu, in the console's letters, and on no other screen; RECOMPILED stands under the title there and on PRESS START, in the credits page's letters; Vanilla unchanged.

**2026-12-31:** `title_words` adds RECOMPILED on PRESS START and the main menu (gold, the first CREDITS page's set and size). The version (`news_version`, which a test keeps equal to `recomp/VERSION`) is its own small
image, `ttk_version_image`, drawn by the console's own text code; the presenter places it in the corner of the picture itself (`host_osd_version_rect`), so it is right in every window shape. The first
start's line about updates moved up, above it. A developer's own launch shows the same number as a release. A first version was twice the console's size with wider spacing and did not read as
the same lettering; it is now the console's size and spacing (1280 font pixels across the picture, in every window shape). Checked in game at 16:9 and 4:3, with the cursor moved, and OPTIONS (not there).
Not checked in game: the SDL fallback renderer, 21:9, the first start's line over the number. User accepted.

### D78A - The update check asks once, on its own page

**Status: Done (user-accepted 2026-12-31). Dependencies: D24V, D78.**

The first start's line about the daily check stood close under CONFIRM on the main menu, was hard to read and could not be dismissed.

- **2026-12-31:** Three designs were shown (a page that asks once, a box in the corner, no notice); the user chose the page. Before the first main menu, UPDATES says what the check does and asks KEEP IT ON or
TURN IT OFF (`update_question`, `update_page.inc`); Escape and right click keep it on. The answer is kept in `updates.txt` (`answered`, in place of `told`), so players of an earlier version are asked once too,
unless they have turned the check off. No connection is made before the answer, nor in that session. The line on the main menu is gone. Checked in game at 16:9 and 4:3: TURN IT OFF, Escape, what is kept. User accepted.

### D78B - The download address on the NEW VERSION page

**Status: Todo (backlog; added 2027-01-01, user request; for the next update). Dependencies: D24V, D78A.**

When UPDATE has opened the browser, the hint line of the NEW VERSION page reads OPENED IN YOUR BROWSER and then the whole address of the GitHub release. It is far longer than the other hints, so
`credits_line` squeezes it to the width of the page: thin, crowded letters that do not fit the look of the page. NO BROWSER OPENED. THE PAGE IS has the same address (`update_page.inc`, `hint`). Released in v0.1.0-beta.1.

**Acceptance:** the line reads easily and keeps the proportions of the other hints at 16:9 and 4:3. A player whose browser did not open can still find the page. Designs are shown to the user
first, as an artifact with in-game pictures, and the user picks. Ideas to draw: no address when the browser opened; a short address; the address on lines of its own in small, unsqueezed letters.
