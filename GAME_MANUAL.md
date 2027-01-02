# Duke Nukem: Time to Kill - PC game manual, full reference

**Just want to play?** Read the [game manual](MANUAL.md). It is short, and it has pictures. This is the long list of every setting and detail.

This project brings your USA PlayStation copy of **Duke Nukem: Time to Kill** to PC. It is a development build: the opening level and movies are running smoothly, while full-game accuracy is still being checked. Modern controls are being implemented first for third-person play; first-person remains planned. Vanilla uses the original controls below. Modernized has a first-level preview of camera-relative WASD and an independent mouse camera. A guarded mouse-aiming and crosshair preview is now available; weapon and state coverage remains limited (see below).

## Start playing

The first time you run the launcher or build script, it creates `game/` in this folder (with a short README). Put your owned **USA SLUS-00583** dump there: the dump folder itself, or the image files. Europe/PAL (`SLES-01515`) is a different SKU and will not work.

Accepted dump layouts:

- Redump-style `.cue` + `.bin` (`TRACK 01 MODE2/2352`)
- CloneCD `.img` + `.ccd` + `.sub`
- A raw MODE2/2352 `.bin` or `.img`

Then open a terminal in this folder and run:

```sh
python3 recomp/tools/local/run.py
```

Click the game window to give it keyboard focus. Press **Enter** or **Escape** to skip the intro. Use the arrow keys in menus, **Enter** (or **X**) to confirm and **Escape** to go back (Modernized; see [menu keys](#menu-keys-modernized)). Choose a new game to start Duke's campaign.

If the executable is missing, follow [build and run](documentation/04-build-and-run.md). If the prepared disc is missing, the launcher searches `game/` for a known USA dump and copies it into ignored `recomp/disc/`. Original files are never overwritten.

The tools accept a dump whose image SHA-256 matches a known USA copy (CloneCD or Redump USA MODE2/2352) and whose boot EXE is `SLUS_005.83`. A Europe/PAL disc, or a USA image with a different hash, prints an error on the console with the accepted SHA-256 values and does not launch.

## Profiles and settings

Every launch starts in **Modernized**. To play the original game (Vanilla:
original controls, camera, menus and presentation), add `--vanilla`:

```sh
python3 recomp/tools/local/run.py --vanilla
```

`--vanilla` applies to that launch only; the next plain launch is Modernized
again. (Earlier builds remembered Vanilla; a saved Vanilla choice moves to
Modernized once, with a notice, and keeps your Vanilla settings.)

The terminal settings menu changes the profile you launch:

```sh
python3 recomp/tools/local/run.py --settings
python3 recomp/tools/local/run.py --vanilla --settings
```

Change OpenGL/software rendering, the display options, or restore that
profile's defaults. Save and return, then launch normally.
Each profile remembers its own renderer and resolution/display settings. Modernized also remembers its PC action bindings, camera selection, mouse sensitivity and inversion. Changes take effect on the next launch. In Modernized most of these can also be changed in the game, from OPTIONS ([in-game OPTIONS](#in-game-options-modernized)).
**Modernized movement and camera have passed user playtesting in the first-level preview.**
Supported first-map climbing uses the original traversal routines with Modernized
input. In the crystal-2 flooded turret corridor, waist-deep water uses the same
camera-relative movement, mouse look and Shift walk/run as dry ground - it is not a swim.
The deeper wade along the right-hand ledge (where the original slows Duke to a
forward-only wade) also moves at the original's walk or run pace toward where you look, strafes, and
jumps on Space. Wading straight into a wall stops Duke, as in the original:
turn the view and he moves again. Reaching that ledge no longer switches the
whole area to original controls (a level-script write used to fail the code
identity check).
Escape then resume recaptures, and keys you keep holding across that pause
(Shift, W, Ctrl…) stay held — releasing and re-pressing Shift is not needed.
F7 load of the turret-corner savestates (UI slots 2 and 3) also recaptures automatically,
again keeping held keys. Capture is not taken inside the original pause menu.
Modern controls never switch to tank movement when mouse capture or a guarded
control hook is temporarily unavailable. Capture returns automatically when
verified gameplay resumes. Unknown code still fails its identity checks; the
hooks are not forced onto it. Report any remaining loss of control with the
session log in `recomp/build-local/logs/`.
**F10 has no action.** **Tab** opens the level map (Modernized, see **Level map
(Modernized, D70)** below). Use Escape to pause and free the cursor, then resume to
recapture. In **OPTIONS > GAMEPLAY > CUSTOMIZE STYLE > CONTROL SCHEME**, choose **MODERN**
(default) or explicitly choose **LEGACY** and CONFIRM. The choice applies
immediately and survives relaunches; loading a save cannot change it.
Changing to **LEGACY** also sets **AUTO AIM ORIGINAL**, **RED DOT ON**,
**CROSSHAIR OFF** and **JUMP ASSISTED**. Changing back to **MODERN** sets
**AUTO AIM HITSCAN**, **RED DOT OFF**, **CROSSHAIR ON** and **JUMP MANUAL**. These are starting presets: you can
adjust the individual settings afterward. Manual adjustments survive restarts and
save loads. Each scheme keeps its own AUTO AIM, RED DOT and CROSSHAIR, and they come back with it.
Canceling the page changes none of them. JUMP follows the scheme at
once there, and you can change it before you confirm.

Legacy uses original turning and aiming with the configured action bindings:
W/S forward/back, A/D or Left/Right turn, Space jumps, left mouse fires/actions,
Ctrl crouches, right mouse aims, Scroll Lock draws/holsters, and I opens the
original inventory. Modernized menus and save features remain available.
Choose MODERN in the same settings panel to return to independent movement,
camera and aiming. Vanilla remains a separate one-launch option.

### Resolution and display

Each profile remembers its own picture settings. In `--settings`, choose **R**
and enter four values, for example `2 windowed 0 linear`:

- **Internal resolution** `1`-`4`, or `0` for AUTO: draws the 3D world at that
  many times the original resolution, so models and edges get sharper
  (textures keep their original look). `1` is the original. Vanilla starts at
  1. Modernized starts at **AUTO** (D23W): the first launch on a computer
  measures its graphics chip for about a second and picks the sharpest
  resolution it can keep at 60 pictures a second, for example 2x on an
  Intel HD Graphics 5500 laptop and 4x on a desktop graphics card. The
  measurement is kept and taken again only when the graphics chip, its
  driver or the game build changes; the launcher prints the choice
  (`AUTO resolution: 2x ...`) and `--show-settings` shows it. Higher values
  need the OpenGL renderer; with the software renderer the game always uses
  1 and keeps your choice for later. Settings saved before AUTO existed keep
  their resolution; choose AUTO with `--internal-scale auto` or in OPTIONS >
  DISPLAY > RESOLUTION. While GRAPHICS (below) is on a grade, the grade sets
  the resolution; choosing one yourself switches GRAPHICS to CUSTOM.
- **Display**: `windowed` (the default), `borderless` (fullscreen at your
  desktop resolution) or `exclusive` (true exclusive fullscreen). **F11**
  switches between a window and fullscreen in game, using the last
  fullscreen kind you chose. The game remembers how you left it: if you
  quit in a window (including one you resized), or in fullscreen, it opens
  the same way next time.
  On a Linux desktop with a compositor (Cinnamon, GNOME, KDE), a window is
  copied by the desktop at every refresh (180 times a second on a 180 Hz
  display), which costs graphics time on top of the game's own; borderless
  or exclusive fullscreen is shown directly and avoids that cost (D23L).
  A maximized window is still a window and is still copied; on a 180 Hz
  display the copy costs about 5% of a GTX 1080 Ti, the same as EDuke32's
  window of the same size.
- **Window width**: `0` fits the window to your screen; otherwise 640-7680
  pixels. The height follows the picture shape (4:3, or the widescreen
  shape below).
- **Output filter**: `linear` smooths the picture when it is enlarged to the
  window; `nearest` keeps hard pixels.

The same settings are available as launcher flags, for example
`python3 recomp/tools/local/run.py --internal-scale 3 --display borderless`
(or `--internal-scale auto`). Changes take effect on the next launch. If the
game slows down, lower the internal resolution.

### Graphics (Modernized)

**OPTIONS > DISPLAY > GRAPHICS** (D23P2) sets the four settings that cost the
graphics chip most in one go. Everything else stays as you set it, FRAME RATE
included (D23AF8: it is always your own choice, AUTO by default, and a grade
never changes it).

| GRAPHICS | Resolution | LIGHTING | LIVE SHADOWS | Draw distance |
| --- | --- | --- | --- | --- |
| SIMPLE | 2x | ORIGINAL | SIMPLE | original |
| BALANCED | 2x | ENHANCED | SIMPLE | extended |
| PRETTY | 3x | RELIT | SHARP | extended |
| ULTRA | 4x | RELIT | SHARP | extended |

- **AUTO** (the default for new settings) picks one of the four from the same
  one-second measurement of your graphics chip as resolution AUTO (taken once
  per chip, driver and game build). On an Intel HD Graphics 5500 laptop it
  picks BALANCED, which holds 60 there; PRETTY also plays at about 60 there
  with an occasional dip. A desktop graphics card gets ULTRA.
- **CUSTOM**: your own choices. Changing one of the four rows above by hand
  (in OPTIONS or with a launcher flag) switches GRAPHICS to CUSTOM. Settings
  saved before GRAPHICS existed start as CUSTOM, so nothing changes for you
  until you pick a grade. Settings saved before this change that used a grade
  (not CUSTOM) have FRAME RATE set to AUTO once, since the grade had chosen
  it; CUSTOM settings keep their FRAME RATE.

Confirming a grade changes LIGHTING, LIVE SHADOWS and DRAW DISTANCE at once;
resolution follows at the next launch. Launcher:
`python3 recomp/tools/local/run.py --graphics pretty` (or `auto`, `simple`,
`balanced`, `ultra`, `custom`); this updates your saved Modernized
preferences. Vanilla is never graded.

### Widescreen (Modernized)

Modernized opens in **16:9 widescreen** by default. You see more of the world
at the left and right; nothing is stretched, and the middle of the picture is
exactly what the original showed. The health and ammo boxes move to the screen
corners. Movies stay 4:3 with black bars at the sides. Loading backgrounds,
including those behind menus, repeat their artwork to fill the widescreen
picture; the spinning logo and menu text keep their original shape. Aiming
and the crosshair are unchanged. Unlike an emulator's
widescreen hack, text, the HUD and menus keep their original shape instead of
being stretched sideways.

Choose the shape with `--widescreen`, or with **W** in `--settings`:

- `16:9` (default), `16:10` or `21:9`: a fixed widescreen shape.
- `auto`: follows the window, from 4:3 up to 21:9. In borderless fullscreen it
  matches your monitor.
- `off`: the original 4:3 picture.

For example `python3 recomp/tools/local/run.py --widescreen 21:9 --display borderless`.
This updates your saved Modernized preferences. Vanilla always uses the
original 4:3 picture.

### Frame rate (Modernized)

The game keeps its original simulation speed at every setting: Duke, enemies,
weapons, physics and timers do not run faster when you raise the display rate.
Native scene updates normally run at 30 frames per second and can fall lower
in busy areas. High refresh draws additional pictures between those updates.

Every FRAME RATE number counts **new pictures a second** (D23AG): `60` shows
60 different pictures a second, what players call 60 FPS. The original look,
where the game shows each of its own pictures twice on a 60 Hz output (about
30 new pictures a second, the PlayStation's rhythm), is its own choice,
**ORIGINAL 30**. Before D23AG that look was called `60`, and 60 new
pictures needed `120` on a 60 Hz screen; a saved `60` from then becomes
ORIGINAL 30 once, so nothing you see changes after the update.

Choose it with `--frame-rate`, with **F** in `--settings`, or in game under
OPTIONS > DISPLAY > FRAME RATE, which applies as soon as you confirm, also
after a launch at ORIGINAL 30 (OpenGL renderer; with the software renderer it waits
for the next launch):

- `auto` (default for new Modernized settings): one picture for every
  display refresh, up to 240 FPS. Examples: 60 Hz -> 60 FPS, 120 Hz -> 120,
  144 Hz -> 144, 165 Hz -> 165, 180 Hz -> 180, 240 Hz -> 240; faster
  displays use an even fraction (360 Hz -> 180). Where a scene is too heavy
  for the computer to keep up, pictures drop evenly to every second or third
  refresh (180 Hz -> 90 or 60) instead of slowing the game, and return to the
  full rate once the view is lighter. Unknown refresh falls back to 60.
  Modernized launches keep the chosen rate fixed during play (D23AO, see
  below), so that drop does not happen there.
  On a computer with fewer processor threads AUTO also stays within what
  they can redraw (D23P): with 4 to 7 logical CPUs at most 120 pictures a
  second (180 Hz -> 90, 120 or 240 Hz -> 120), with fewer than 4 the original
  presentation. Eight or more (most desktop processors) are not limited. A processor
  with only 2 physical cores counts by its threads: with 4 (a laptop with
  hyper-threading) it takes up to 120 like a 4-core one, so on a 60 Hz
  screen it shows 60 fresh pictures a second with the newest camera
  (D23AE; where a scene cannot keep that, the original presentation takes
  over, D23AD); with only 2 threads it keeps the original presentation. A fixed
  choice below is never changed. `display` follows it only down to the original
  presentation; above that it is the full rate of the monitor.
  AUTO follows display changes and preserves fractional rates such as 59.94.
  Existing saved choices stay selected; choose AUTO explicitly to try it.
- `original` (**ORIGINAL 30** in game): the original presentation, the
  game's own pictures (about 30 new ones a second, fewer in busy areas), each
  shown twice at 60 Hz. Vanilla always uses it.
- `display`: your monitor's refresh rate (for example 180 on a 180 Hz screen).
  It follows the window if you move it to another monitor. On a monitor faster
  than 240 Hz it can stutter, and the menu says so; AUTO takes an even part of
  the rate there, at most 240.
- `30`: 30 new pictures a second, each new game image shown exactly once.
- `60`: 60 new pictures a second, with the newest camera in each. On a 60 Hz
  screen this is exactly what `120` gave there before (timed on the display's
  own refresh, D23Y6); on a faster display each picture is shown for several
  refreshes.
- `120`, `144`, `165`, `180`, `240`: that many new pictures a second. A rate
  above your display's refresh is shown at the display's rate (D23Y6): on a
  60 Hz screen `120` presents 60 evenly spaced pictures a second, the same as
  `60`, because pictures between two refreshes never reach the screen and
  drawing them only took processor time the game needed. On a 120 Hz or
  faster display you get the full 120. Your setting is not changed.
  A rate below your display's refresh shows exactly its number too (D23AG1):
  120 on a 180 Hz screen or 144 on a 240 Hz one used to show nearly as many
  pictures as the screen has refreshes. When the rate does not divide the
  refresh evenly, a picture stays for one refresh, the next for two, and
  each is drawn for the moment you see it, so movement keeps an even speed.
  For equal times choose AUTO or an even fraction (60 or 120 on 240 Hz, 60 on
  180 Hz). This needs VERTICAL SYNC on; with it
  off, the pictures keep the rate's own clock, as before.
- `unlimited` (UNLIMITED: TEST in the menu): the fastest paced redraw rate the
  scene can sustain. It is only for testing and can stutter; play with AUTO, or
  240 at most.

**Modernized: the frame rate never changes (D23AO).** The rate you choose (or
AUTO's choice at launch) stays the same all through play: there is no drop to
the original presentation and no step to every second or third refresh. Where
a scene is too heavy for the computer, the game itself runs a little slower
there instead (on the 2-core field laptop, 88-95% speed for a moment in the
heaviest spots of a playtest), and those spots are the optimization work. The
paragraph below describes the earlier behavior, still available for testing
with `DNTTK_REPLAY_FLOOR=1 DNTTK_REPLAY_SHED=1` (a developer A/B).

If the extra pictures (FRAME RATE 60 and up) slow the game itself down on your computer
(on a 120 Hz or faster display it first shows a picture at every second,
then every third refresh), the game drops to the original presentation
for a while instead, so Duke and the enemies keep their speed, and tries the
faster rate again after 15 seconds of play (then 30 seconds, one, two,
four and at most eight minutes if it still cannot; D23AK). On a 60 Hz display (a laptop panel, most TVs) there is no
in-between step: 30 evenly paced pictures a second looked rougher than the
original presentation, so it goes straight to the original presentation
(D23AD). A load or the
title screen no longer counts as the game falling behind. Your FRAME RATE
setting is not changed (D23Y1). With this, FRAME RATE 120 (now the same
as 60 there) showed 60 pictures a second in every measured scene on a 2-core laptop with a 60 Hz
screen (an i7-5600U with HD Graphics 5500, at 2x with LIGHTING ON or RELIT)
and on a 4-core TV PC (a Ryzen 3 3200GE with Vega graphics, at ULTRA), at
full game speed (D23AD).

**VERTICAL SYNC** (OPTIONS > DISPLAY, Modernized; `--vsync`; D23X, D17BH) applies to
every frame rate up to your display's refresh: `on` (the default) waits for the display's refresh,
so the picture never tears; `off` shows each picture as soon as it is ready,
about 10-15 ms less delay between a mouse move and the picture (in a window a
Linux desktop compositor still keeps it tear-free; in fullscreen it can
tear); `adaptive` waits like `on` but shows a late picture at once (where the
graphics driver offers it, otherwise `on`). It applies as soon as you
confirm. Since D17BH this includes the extra pictures above 60 (at 120 or
180 on a display of that rate): before, they never waited for the refresh,
and in exclusive fullscreen the tear lines stood almost still as faint
horizontal bands over the lower part of the picture. A frame rate above the
display's (240 on a 180 Hz display, UNLIMITED) still presents without waiting.

Delay between your mouse and the picture: the original game updates 30 times
a second and shows each update two updates after it reads the controls, so at
the original presentation a turn reaches the screen about 115-130 ms after
the mouse moves (measured on a laptop; EDuke32 about 20 ms, UZDoom about 40).
Modernized shows each new picture in the same refresh the game finishes it,
as the console does; with VSYNC OFF that saves about one refresh (with VSYNC
ON the picture still waits for the next refresh, a few milliseconds less). At FRAME RATE 60 and
above the camera of every extra picture takes your newest mouse look, which halves the delay
(about 65 ms at 60 new pictures a second, about 70 at 120); on computers where
those extra pictures are too slow, work continues (D23Y).

Above 60, the extra pictures in between are drawn by the game's own renderer
with the camera, Duke and moving objects placed part-way between two game
frames, so turning and movement look smoother. Each refresh of your display
gets its own picture where the PC keeps up (at 120 Hz, three in-between
pictures per game frame). This uses spare CPU cores (Linux); at very high rates
the busiest scenes get fewer in-between pictures and repeat one now and then.
Debris, fireballs, energy blasts and even the fastest tracer streaks fly
part-way too. Flashes, the flicker of animated sprites and the HUD still
update 30 times a second.

The title screen, the picture behind PRESS START and the main menu are smooth
too. The original game updates them only 10 times a second; above 60 they get
in-between pictures like gameplay, and the demo still plays exactly as
recorded. Menu text and the highlighted entry still change at the original
rate, but in Modernized above 60 the new highlight or screen appears about a
tenth of a second sooner than before. In Modernized, a quick tap on a menu key is held until the menu has
read it, so short presses are no longer lost, even while a loading screen
plays behind the menu or on LOAD GAME (where the memory card slows the
game's reading of the controller). Quick taps made while one is still
waiting are kept and carried out in order. While the next demo scene starts
loading, the original hides the menu for about two seconds; keys pressed then
take effect when it comes back. Over the spinning logo the menu responds as
quickly as over the demo. Holding a key repeats as before. The intro movie
and Vanilla are unchanged.

The ending movies after the last boss (and the credits) skip with **Enter**,
a click or **Escape** (Modernized, D22M).

### Credits (Modernized, D19AQ)

CREDITS in the title menu names everyone behind this version, the 1998 team at
n-Space and GT Interactive, and the licenses, on six pages over the title's
view, which darkens while they are up. **Left** and **Right** (or a click on
PAGE) turn the pages, **Escape** goes back.

### Updates (Modernized, D24V)

Once a day, while the title screen is up, the game asks one web address whether
a newer version exists. If there is one, a page opens on the main menu with its
number, date and what is new:

- **UPDATE** downloads the new version and starts the game again with it. **CANCEL** stops it. Your old version is
  kept until the new one has shown its title screen. If it does not get there, the old one comes back by itself.
  Saves, memory cards, settings and the `game` folder stay. A copy of the saves from before the update is in
  `saves-before-update`, in the folder of your settings and saves. Some versions set the game up again, which takes
  a few minutes; the page says so first. On Windows an antivirus program may test the new version before it lets it
  start. That can take some minutes; the page says so and goes on by itself.
- **LATER** (or **Esc**) asks again a day later. **UPDATE GAME** stays in the main menu.
- **SKIP THIS VERSION** hides it for good; the next version is offered again.

**OPTIONS > UPDATES** on the title screen has **CHECK FOR UPDATES** (ON or OFF),
**CHECK NOW** (also shows a skipped version) and **WHAT'S NEW** in the version you
have. With the check OFF the game makes no connection for it, except when you
choose CHECK NOW.

The first start makes no check. Before the main menu, one page asks whether to
**KEEP IT ON** or **TURN IT OFF**; **Esc** keeps it on. It is not asked again. The request holds nothing about you, your computer or your
version; the web server sees your internet address, as any web page does. The
file that comes back is signed; the game ignores one that is not. Without a
connection nothing happens and nothing waits.

If you play a finished version, only finished versions are offered. In an alpha
or a beta, newer alphas and betas are too. Vanilla has none of this, and neither
has the Flatpak, which its store updates. On Linux the check uses the system's
libcurl; without it the check finds no answer.

### Movies and pictures (Modernized, D18F)

In Modernized the recomp plays every movie and full-screen picture itself
instead of the PlayStation's movie player: the intro, the GT Interactive,
3D Realms and n-Space logos, the copyright screen, the picture shown when you
quit to the menu or the game ends (one of seven, never the same twice in a
row), and the ending (the victory movie, the extra movie on the hardest
difficulty and the credits). They look and sound as on the disc, with a few
changes:

- **Enter, Escape, Space, a click or the pad's Start, Cross or Circle skips
  at once.** Each press skips one movie; the copyright screen goes on the
  first press instead of after two seconds. Pressing Escape repeatedly from
  launch reaches the main menu in about 13 seconds, most of which is the
  title's own loading.
- The intro, the victory movie and the hardest difficulty's extra movie are
  wide cinema frames (8:3, about 2.67:1), fitted to the window with bars
  above and below. The PlayStation shows the intro the same way; it
  stretched the other two to 4:3. The logos and the credits keep the 4:3
  picture.
- Every movie is shown in full color. The PlayStation showed some of them
  with fewer colors.
- Movies and the copyright screen fade in from black and out to black. After
  the copyright screen, the screen stays black until the loading screen is
  ready and then fades it in once. The
  quit-to-menu picture fades in; Enter, Escape or a click leaves it after half
  a second, without waiting for CONTINUE.
- **Your own movies and pictures:** put a file named after the original in a
  `media` folder next to the game (or set `DNTTK_MEDIA_DIR` to another folder)
  and it plays instead. Movies are MPEG-1 video with MP2 sound (`.mpg`).
  Movies and pictures can be any size and are shown at their own shape,
  as large as the window allows (a 16:9 movie fills a 16:9 window). The names
  are `INTRO`, `GTLOGO`, `3DRLOGO`, `LOGO`, `VICTRY`, `KILT`, `CREDIT` and
  `RTOPEN` for movies, and `COPY` and `FAIL00` to `FAIL06` for pictures. For
  example, `ffmpeg -i mine.mp4 -c:v mpeg1video -q:v 2 -c:a mp2 -b:a 192k
  -ar 44100 media/INTRO.mpg`.
- `DNTTK_MOVIES=original` plays them the PlayStation way for one launch.
  Vanilla always does.
- With **STREAMER MODE** on (OPTIONS > SOUND), the disc's INTRO plays without
  its licensed song everywhere: at the start, on the title and from the console.
  SOUND TEST does not play its sound. Your own `media/INTRO.mpg` keeps its own
  sound. With `DNTTK_MOVIES=original` or the Classic renderer the INTRO is
  skipped instead, because the PlayStation player would play the song.
- **Watching a movie from the console:** `movies` lists the eight movies
  with their length, shape and where the game plays them. `movie VICTRY`
  plays one over everything at the title or with the game paused (Escape),
  with the game's sound muted; Enter, Escape, Space or a click ends it, and
  the menu underneath does not see that key. A shape after the name
  (`movie VICTRY 2.35`, `8:3`, `2.39:1`, `16:9`, `4:3`) also sets that
  movie's shape for the rest of the session, wherever the game plays it, so
  you can compare.
- **Pictures from the console:** `pictures` lists the copyright screen
  (`COPY`) and the seven game over pictures (`FAIL00` to `FAIL06`).
  `picture FAIL03` shows one the same way, at the title or paused, until
  Enter, Escape, Space or a click (yours, if you put one in the `media`
  folder).
- After every movie the screen stays black until the next movie or the
  loading screen, which then fades in once (from the copyright screen and
  from the end of the credits alike).

Loading screens (the spinning radiation logo) are smooth as well: above 60 the
logo turns evenly at your frame rate instead of stepping 10 times a second
(between demo scenes) or 30 times a second (level loads). Loading takes
exactly as long as before. When the game pauses its own drawing for a moment
during a load, the logo pauses too, as in the original.

In Modernized the loading screens no longer cut in hard (D17U1): after
CONTINUE on the level-end screen, NEW GAME, RESTART LEVEL and in the intro,
the last picture fades to black in a quarter of a second and the loading
screen fades up from black. The intro's loading screen fades out into the
attract demo the same way. A level still appears directly from its loading
screen. Vanilla keeps the original cuts.

In Modernized the title no longer plays the recorded attract demos (D19AM).
Behind PRESS START and the title menu the game shows vistas instead, as the
menu backgrounds of Half-Life and the intermission of Quake: slow, gently
swaying views of the four levels the original demos showed (TIME TO KILL,
MINER 69ER, FAMILY JEWELS and HOG HEAVEN), live, with their own enemies
going about their business (Duke is not in the picture). Each level shows
its own wide shots for about 20 seconds each, with a quick dip to black
between them under the title, then the next level loads behind the spinning
logo with the menu still up and PRESS ENTER blinking steadily throughout. Each of the four comes once before any repeats.
After the intro movie the first vista loads at once.
Vanilla keeps the original demos.

The sky keeps its original cloud layers and animation. The user-accepted D17O
fix keeps those layers centered on the current view during high-refresh turning.
It applies automatically. Original sky geometry and coarse animation steps remain.

A level with no sky of its own may close an opening with a painted sky picture
(GOLD AND GUNS's mine shaft). Modernized opens that skylight onto Duke Hill's
sunset sky, drawn like the game's own sky: it turns as you look around, never
moves as you walk, and its clouds drift. The same sky shows through the
cabin's open shaft in GOLD AND GUNS (an opening at the top of a shaft, found
from the level's shape, D17BJ); a gap in a cave roof is not a window: it is
closed with the roof's own rock (D17BP). Vanilla keeps the painted picture.

Some walls in DUKE HILL and HOG HEAVEN were laid wrongly in the original:
rooftop moldings with stray specks or a black background, a gable of the wrong
pieces, logs on the slant, brick courses and columns that broke halfway up,
and a wall tree with its top drawn twice. Modernized puts them right (D17CK).
The scrambled object in the shopping cart of TIME TO KILL is a human skull in Modernized (D17CM).
In HOG HEAVEN's bath hall the sun now falls through the two skylights in
visible shafts, with drifting dust and a pale patch where it lands (D41AG;
with LIGHTING set to ENHANCED or RELIT and PROP LIGHTS on). Vanilla keeps
both as shipped.

In PIG FACTORY, parts of the flooded room's pool are water you can swim in,
but the original never drew their surface: the two square shafts off the pool
(beside the brick pillar and across from it), where looking down from the
ledges showed dry walls, and the two corners of the sloping beach on the far
side. Modernized draws the pool's water across all four. Vanilla keeps them as
shipped.

When PIG FACTORY's valve floods the shaft, the small Atomic Health room off it
floods too in Modernized: you swim in and take the Atomic Health under water,
so it is no longer an air pocket on the way out. Should Duke ever be left
swimming where the water has gone, he drops to the floor after half a second
instead of freezing in the swim. Vanilla keeps the original.

Above 60, each redraw uses recent mouse movement for the view direction
(the eye position, Duke and other objects stay in step with the game).
Sampling is scheduled ahead of presentation to allow the worker to finish;
that lead adapts to recent slow redraws. This adds latency, especially in busy
scenes. Shots and aiming still follow the game's own camera updates.
Fixed-rate and Match Display modes retain the requested cadence. A missed
deadline can still repeat an image. **D17A and D17B are player-accepted.**
120 and 180 FPS are the primary quality/regression targets (AUTO on 120 Hz
and 180 Hz displays); 144 and 165 FPS are checked on every test save, 240
FPS is supported with even steps down in heavy scenes, and Unlimited is a
stress/debug mode. When a heavy view would slow the game enough to be heard
(the sound buffer running low, including just after loading a save), the
frame rate steps down at once instead of letting the sound crackle; it steps
back up when the view gets lighter.

The original-style 60 setting normally presents roughly 30 new game images
per second with repeated views. 120 is not secretly 60: it can render about
120 distinct intermediate views/s while gameplay keeps its original update
rate. Under load, some views can repeat. The overlay separates FPS (presents),
Unique (distinct submitted images including redraws), Game (compositions),
Guest (fields) and RT (realtime speed). See the
[accepted baseline and focused follow-ups](documentation/86-d17-acceptance-and-regression-baseline.md).
The FPS readout counts presentations, including any repeated images.

Holding fire with the weapon holstered draws it with a single tap of the
original holster button, so Duke never drops into the hold-to-select item
mode by accident. Holding your own holster key still opens it, as in the
original.

Modernized improves perspective and clipping for nearby walls, floors, tables
and props. The depth correction is player-accepted for the club furniture's
lower shelf and the apartment/strip-club closets. Ground blood and the tested tabletop props are also player-accepted.
Other isolated visual reports remain separate follow-ups.
The original PS1 character during movement is preserved; Vanilla keeps the
original presentation.

Since D17AM3 Modernized draws every wall, floor, prop and
character itself at every distance, with the game's own colors, textures and
drawing order plus a depth test, so distant scenery no longer overlaps in the
wrong order and nothing changes look at the distance where the old near and
far drawing paths met. The sky, water, effects, weapon, HUD and menus keep
their accepted handling. Wading through flooded areas, the water around Duke
is now drawn instead of vanishing. A cause of extreme color corruption (and
a rare stop) just after loading a savestate is fixed (D20H).

### Geometry and texture precision (Modernized, OpenGL)

D15's player-accepted options independently reduce geometry jitter and texture
perspective distortion. Choose **G** in `--settings`, or use
`--geometry-precision original|corrected` and
`--texture-precision original|corrected`. They apply on the next launch and
save your preferences. Both default to `corrected` (the stabilized
presentation); choose `original` for the console's look. Vanilla and the software renderer use Original.

For the accepted 120 Hz presentation:

```sh
python3 recomp/tools/local/run.py --renderer opengl --frame-rate 120 --geometry-precision corrected --texture-precision corrected
```

This updates saved preferences. Correction preserves the game's simulation
and collision, and some characteristic PS1 movement remains. The accepted
floor seams, idle settling and close-up opacity fixes remain in place.

With texture precision `corrected`, nearby walls, floors and ceilings are also
drawn as whole surfaces instead of the original's screen-space pieces, so
patterns and borders no longer bend along diagonal lines or shimmer while you
walk. With `original` textures the original pieces remain.

### Draw distance (Modernized)

The original game stops drawing a few rooms ahead, so long views such as the
subway corridor or the castle moat end in a black box, and thin black lines can
cross distant ceilings and floors. `extended` (the Modernized default) draws as
far as the PlayStation's depth range allows (65535 units, two to three times
the original) and closes those distant seams; with geometry or texture
precision `corrected` it also keeps thin distant surfaces.

Outdoors, the original only draws neighboring areas through their openings,
so flying high with the jetpack showed pieces of the level popping in and out
as you turned. With `extended`, outdoor areas you can see over the walls are
drawn whole. Some spots stay black because the level has no scenery there.
Over the walls you see only the open air you are in: from the moat or the
jetpack the whole moat and the outside of the castle, from inside a walled
courtyard just that courtyard and what its openings show. The two faces of a
castle wall belong to different areas and were built to be seen only from
their own side, so the far face no longer pokes up above the battlements as
stray spires and tips. A roofed room shows only through its openings, so its
ceiling no longer stands over a wall (D17CL, the first courtyard of LET THE
GAMES BEGIN). This holds for both renderers, Polymorph and Classic.
In wide views such as the castle from the jetpack, distant walls no longer
flicker with black holes while you turn: every distant piece now fits in the
frame instead of some being dropped from frame to frame.

With `extended` the game no longer decides which parts of the level are drawn
from the openings it can see through: every surface in view is drawn, in every
level, so scenery does not pop in and out or get cut off at the screen edges
as you turn, walk or fly. Enemies, doors and everything else still play as in
the original.

The original also creates enemies only when you come within its own short view
range and removes them past it, which `extended` would show in the open. With
`extended`, enemies are placed out to the new view limit, as in Duke 3D: a
distant enemy stands where it is and does not react until you come within the
original range, or until you hurt it (a shot, a kick or a blast wakes it for
good). Each level also has room for every enemy it places (for example 45
where the original had 12), so the distant ones and the ones you wake from
afar never have to give way to each other. Near you the game plays as the original: no more enemies come at
you at once than the original allowed; any more wait standing until one of
them falls or you hurt them.

Your own rounds fly as far as you can see (the original stopped them at about
32000 units, short of enemies far down a long view). Speed, spread and damage
are the original's. Enemy rounds and the flamethrower keep their own range.

Past the limit of live enemies, every other enemy the level places is shown
asleep where it waits: standing still, not yet in play, on security monitors
and in distant views alike. When the game brings that enemy into play it takes
the sleeping one's place. A round or rocket that hits a sleeping enemy wakes
it: the real enemy takes its place and the hit, and a far enemy you have not
hurt gives way for it. An enemy you have hurt stays, however far away it is.
The same goes for a blast or flames that reach a sleeping enemy (a rocket
bursting by it, the flamethrower's stream), a kick, AUTO AIM, which aims at
sleeping enemies too, and the Energy Weapon's beam, which locks on to one it
is aimed at. Console: `farhits off` turns these far hits off for the session,
`farhits on` or `farhits default` turns them back on.

`original` keeps the original limits and behavior. Its distant ceilings and
floors are closed the same way, so no line of sky shows across a far ceiling
while you walk (the subway at the start of TIME TO KILL, D17BZ); the view
still ends where the original's does.

**OPTIONS > DISPLAY > DRAW DISTANCE** switches it at once in game, both ways,
with no level reload (D17P1, D19AN): the view, the lighting and the enemies
follow from the next picture. Leaving `extended`, the enemies past the
original range go back to the original's own rules (it removes the far ones
as it always did); coming back, they are placed out to the new limit again
as you move. Room for more enemies (the 45 instead of 12 above) follows at the
next level start or load. Console: `option draw_distance original|extended`
for the session. Launcher: choose **D** in `--settings` or
`--draw-distance original|extended`; this saves your preference. Vanilla always uses the original. A very
long view can still end in black beyond 65535 units.

### Renderer: Polymorph or Classic (Modernized)

**Polymorph** is this project's renderer and the default: every wall, prop
and character is drawn through one geometry path at every distance, the PC
decides which parts of the world are in view (with Extended draw distance),
and at high refresh rates the game stops drawing frames nobody sees, so the
in-between pictures come faster. **Classic** keeps the game's own drawing
order and visibility, as before Polymorph, with this project's earlier fixes
for distant seams and for views over outdoor walls. First person and widescreen work
in both. Choose it in OPTIONS > DISPLAY > RENDERER: it switches as soon as you
confirm, mid-level, as in EDuke32, and saves your preference. The backtick
console's `renderer polymorph` / `renderer classic` switches for this session
only (`renderer` alone names the current one). `--world-renderer
polymorph|classic` saves the choice from the launcher. A screen flash in
progress stops when you switch to Classic. Vanilla always uses Classic.

### Prayer benches (Modernized, D22H10)

HOLY TERROR's prayer benches can be used with the action button (**E**). In
Modernized, Duke genuflects at the bench: he squares up to it, goes down on
his left knee with his right foot planted, rests his right hand on the bench's
top and bows his head, holds a breath, then rises the same way, in first and
third person. One press is one prayer of about three seconds; holding **E**
does not lengthen it, and Duke does not move, jump or draw his weapon until he
is back on his feet. Vanilla keeps the original quick crouch.

### Belfry bells (Modernized, D74)

HOLY TERROR's bronze bells ring when you hit them. The Desert Eagle, the
shotgun, the Buffalo Rifle, a thrown knife or axe, a crossbow bolt and a
direct RPG rocket hit toll the bell, with a short metal ping for every round
or blade (a rocket's toll has none). The Gatling Gun makes the ringing bell
swell with a patter of pings instead of restarting the toll on every round.
The Energy Weapon, the Laser Gatling, the Freezer, flames and explosions make
no sound on a bell, and a round into the wooden headstock only knocks. Struck
bells swing on their headstocks, their clappers swinging a beat behind. The
three bells in the belfry are tuned C, D sharp and F, so striking them in
the order you meet them plays a familiar three notes. The sound comes from
the bell, follows the SOUND effects volume, holds while the game is paused
and stops on a load. Vanilla keeps the original silent bells.

### Security monitors (Modernized, Polymorph, D53)

With **SECURITY MONITORS** set to **DUKE 3D** (the default), the game's
security monitors look and work like Duke Nukem 3D's: each is a larger TV in
the style of Duke 3D's own, with a warm gray bezel and a glass screen showing
SECURITY in olive letters, the feed's status and a blinking cursor. The
screen gives off a soft olive light onto the wall around it. Use a monitor
(the action button) and the camera view gets Duke 3D's camera frame: four
corner marks, REC and a blinking red record light, so you always know you are
looking through a security camera. Use it again (**E**, or **Space**) to step
back. As in Duke 3D,
the TV you used keeps showing that camera's live picture, small and blocky,
while you walk away; it goes back to SECURITY once you are far enough away (or
after a load or a new level), until you use it again. The live picture needs
a FRAME RATE other than ORIGINAL. The monitors work the same as before; only
their look changes. Keypads you can use are lit up
too, so the part you use stands out, and the lightning power sign beside a
power switch pulses with electric blue light on the wall (either setting). **ORIGINAL** keeps the original
monitors and camera views, with their red lamps turned down. A change applies at once, also while you play. Change it in **OPTIONS > GAMEPLAY > SECURITY
MONITORS** (it switches at once and saves) or with the launcher's
`--security-monitors duke3d|ttk`. The Classic renderer and Vanilla always
show the original monitors.

While you watch any camera view, Duke does not fidget or say his impatient
waiting lines (Modernized, either setting and renderer, D53B); his idle
behavior comes back as usual after you step back.

### Dynamic lights (Modernized, Polymorph, D41A, D41B, D41I, D41K, D41E)

**OPTIONS > DISPLAY > LIGHTING** has three settings (it switches at once and
saves):

Every lighting effect (ENHANCED, RELIT, the lamps' baked light, LIVE
SHADOWS, MODEL SHADOWS and GLOWS) works at both draw distances (OPTIONS >
DISPLAY > DRAW DISTANCE). With ORIGINAL the game's own view range and rooms
are kept and lit the same way; a lamp lights while its room is drawn.

- **ENHANCED** (the default): the dynamic lights below on top of the game's
  own painted lighting, which stays as it was. It is the fast setting, made
  for weak graphics chips such as a laptop's: the steady lamps' baked light,
  the lamps that flicker, pulse or break, blasts, shots, fires and the lights
  of props are all there, but there are no live shadows (whatever LIVE
  SHADOWS says; MODEL SHADOWS and GLOWS take their place), and the light is
  drawn the cheapest way for each part of the picture. It keeps the 8 most
  important moving lights at once (the brightest and nearest to Duke), and
  its light fades with distance the way Duke Nukem 3D's rooms darken toward
  their far end: whole up to about 5000 units from the camera, gone by about
  8000, where walls and floors keep the original light. Signs and other
  glowing parts keep their glow. On the HD Graphics 5500 test laptop it costs the
  graphics chip about what ORIGINAL does.
- **RELIT**: the painted lighting is turned down so the lamps, signs,
  lanterns, fires, shots and blasts carry the scene, with deeper shadows
  between the pools of light. The level's lamps are stronger and reach a
  little further. How far the painted light goes down depends on the room
  Duke's camera is in: rooms lit by lamps of their own the most, rooms
  without a lamp much less, and open-air areas only a little, so no place
  turns too dark to play. Dark corners keep more of their light than bright
  patches. Walking from one room into another, the view adjusts over about
  half a second.
- **ORIGINAL**: only the original lighting, no dynamic lights.

The launcher accepts `--lighting enhanced|relit|original` (saved; the older
`--dynamic-lights on|relit|off` still works) and terminal `--settings` uses
**I Lighting**. The Classic renderer and Vanilla keep the original lighting.

With LIGHTING on ENHANCED or RELIT, blasts and Duke's muzzle flash put
real light into the world: rockets, grenades, pipe bombs, dynamite, TNT
barrels and characters blown apart light the walls, floors, props and
characters around them in a warm flash that fades over about half a second,
and a chain of explosions (a row of barrels going off) is one fireball of light
that grows brighter and follows the chain through the room, each shot Duke fires lights the ground and walls around his gun for a
moment, and rockets, freezer and energy rounds carry their own light as they fly. Each
gun has its own flash at the point its round leaves: warm for the Desert
Eagle, shotgun, Gatling, Buffalo Rifle and RPG (the shotgun, rifle and RPG
bigger), violet-blue for the freezer, green for the energy weapon, and a
flickering fire light along the flamethrower's jet. In Modernized, a Combat Shotgun shot
fired with the gun lowered puffs and flashes at the barrel, like held shots;
the original put that first puff at Duke's left shoulder (D47). The flamethrowers'
flames light their surroundings as they fly, and anything that burns (an
enemy set alight, Duke himself) glows with a flickering fire light for as
long as it burns. Enemies' shots flash at their guns too: warm for the pig
cops, turrets, bosses and Moloch's gatlings, violet for the gunship's bolts,
and the robotic turret's rockets carry their light as Duke's do. A round
that hits a wall makes a short spark of light there. Thrown weapons and crossbow bolts make no flash; their blasts
light as before, the TNT barrel and dynamite the biggest. The light falls off with distance and faces the surfaces it reaches;
the game's own painted lighting stays underneath. Duke himself, his
first-person weapon, arms and legs take the light too (while a power-up
effect plays on him he keeps his original look). Light rounds smoothly over
characters and props instead of showing their flat facets, and lights only
the side of a figure that faces it. Props (consoles, tables, machines, the
subway train) brighten under a light as much as the walls beside them, and a
strongly colored light keeps its color on them instead of washing to gray.
LIGHTING ORIGINAL turns all of this off.

The backtick console's `light mode enhanced|relit|original` switches
LIGHTING for the session without saving it (to compare; the menu saves).
`light budget off` draws ENHANCED the old, slower way (live shadows and
all) for the session, to compare; `light budget on` goes back.
`light` places a warm test light above Duke where he
stands; `light <r> <g> <b> [radius]` picks its color (0 to 4 for each, 1 is
about as strong as a lamp) and reach (500 to 30000 units, 4000 by default),
and `light off` removes the test lights. `light at <x> <y> <z> <r> <g> <b>
[radius]` puts the test light at a world position instead (color up to 32,
reach 100 to 30000), for measuring. `light smooth off` shows the
faceted light on models for comparison until `light smooth on` (or the next
launch), and `light fire off` / `light fire on` turns the fire lights
(flames and burning) off and on for the session. `light bolts off` / `light
bolts on` does the same for the Necro's blast and the flyers' fireball lights.

**Glowing shots and pickups.** A Necro's blast (its violet ring) lights the
walls and floor violet as it flies, with a violet flash where the Necro fires
it and a burst where it hits, Duke, an enemy or a wall. The fireballs of the
red flyers (GOLD AND GUNS, RESISTANCE IS FEUDAL, LET THE GAMES BEGIN) do the
same in warm orange. An atomic health
glows: a soft cyan-blue light that breathes slowly around it, on every copy
in every level (also one an enemy drops or you spawn), and it goes dark the
moment Duke picks it up. The power-up coins do the same in their own colors:
invulnerability gold, invisibility violet, Double Duke rose. Each carries a
soft round glow that looks the same from every side, in place of the coin's
old halo that spun with it. `lamp pickups off` / `lamp pickups on` compares
without and with the pickup glow for the session; `lamp coins off` /
`lamp coins on` brings back the coins' original spinning halo.

**Shadows.** Walls stop the light: a lamp, a sign or a TV screen
lights only what it can see, so light no longer bleeds through a wall into
the next room, and pillars and doorways throw shadows. The strongest of
these lights near Duke (up to 16 at once) cast shadows. Lights that move -
rounds and bolts in flight (a Necro's blast, a rocket, freezer and energy
shots), flames in flight and burning enemies - and the short flash of a blast
glow without shadows, as
muzzle flashes and wall sparks always have, the way Doom 3 and Duke Nukem 3D's
Polymer treat their effect lights: a shadow for a moving light had to be
drawn again every frame, and a Necro fight cost more than twice the GPU time
for the same picture. The room walls cast shadows; props, enemies and Duke do not
yet. Live shadows come with LIGHTING RELIT on the Polymorph renderer (ENHANCED,
the fast setting, has none). In the
backtick console, `light shadows off` / `light shadows on` compares without
and with shadows for the session, `light shadows moving on` / `light shadows
moving off` gives moving lights shadows again for a comparison (not saved),
and `light shadows` shows their state.

**OPTIONS > DISPLAY > LIVE SHADOWS** (LIGHTING RELIT; with ENHANCED the row
is gray) sets how the edges of live shadows are drawn: the shadows of lamps that change while you play
(flickering, pulsing, traffic lights, lamps whose prop can break). The
level's steady lamps are baked (see Baked lamps below) and keep their slightly
soft edges whatever this says. It switches at once and is saved:

- **SHARP** (default): the edge follows the exact shape of the wall or pillar
  casting it, with straight lines, sharp corners and anti-aliasing, like the
  edges of the geometry itself.
- **SIMPLE**: a cheaper hard edge with visible steps. Use it if the game
  stutters on your computer.
- **OFF**: no live shadows at all, the fastest on a weak computer. Changing lamps
  then light through walls and pillars. The baked shadows of
  steady lamps on walls and floors stay as they are, and Duke, his weapon,
  enemies and props still take the steady lamps from the floor they stand on.

The launcher saves it with `--shadow-edges smooth|simple|off` (smooth is
SHARP), and the backtick console `light shadows sharp`, `light shadows simple`
or `light shadows off` switches it for the session without saving it.

With LIGHTING ENHANCED, or RELIT with LIVE SHADOWS OFF, two cheap effects in
the style of the Quake and Hexen II ports take the live shadows' place
(OPTIONS > DISPLAY, saved, both ON by default; they do nothing in RELIT with
SHARP or SIMPLE, with LIGHTING ORIGINAL or with the CLASSIC renderer):

- **MODEL SHADOWS**: a dark shadow on the floor under each enemy. **SHAPE**
  (default) is the enemy's own flattened shape, as Quake's model shadows;
  **ROUND** is a plain dark oval like the one under Duke, simpler and
  steadier; **OFF** draws none. Both follow sloped floors and stop at the edge
  of a ledge or a pit instead of hanging in the air. Changing it applies when
  you leave the screen (with a short pause). Duke keeps the game's own
  shadow; pickups and props cast none.
- **GLOWS**: a soft halo at flames and at glowing shots in flight (the
  flamethrower's fire, bolts, energy and freezer rounds), tinted by their
  light, as Hexen II's glows.

The launcher saves them with `--model-shadows on|round|off` (on is SHAPE) and
`--glows on|off`.

**Level lights.** Levels can also have placed lights of their own, "lamps":
neon signs, lamps and colored rooms cast real light on walls, props, enemies
and Duke, on top of the painted light. Every level has a first set, found
automatically: one lamp per colored pool of the painted light, and one at
each glowing prop (EXIT and SECURITY signs, neon, tube lights, lit panels,
lanterns) in its own color. Lanterns flicker like flames; where the original
light ripples (the game's own animated light), its lamps ripple with it.
Traffic lights light the street in the color they show and flash with it:
the amber lights on the curb and the red ones over the road blink in turn, on
the same frame as the lights themselves (levels 0, 5 and 9); the pulsing neon
of level 29 pulses its light the same way. The amber warning lamp on every
construction barricade lights its rails and the ground round it as it blinks,
with a soft glow on the lamp while it is lit. The small caged lamps on the
tunnel and corridor walls (levels 0, 5 and 9) light the wall and floor round
them in their own color, with a soft glow on the bulb. The two yellow globe
lamps on the posts at the top of the "Subway" stairs in level 0 cast a warm
light over the posts, railings and buildings round the entrance, with a soft
glow on each globe. The street lamp posts of the LA streets (levels 0, 5 and
9) burn with the orange-amber of sodium lamps: each throws a pool of light
down onto the road and pavement under its head, with darker road between the
posts, and its lens glows. The strip club (levels 0, 5 and 9) is a dark,
hazy nightclub: in RELIT its room light is turned well down and the club is
lit by its own fixtures, in pools with darkness between: warm amber light
falls on each dancer from her pole's canopy, the spot cans on the neon bars
throw magenta and blue pools with soft light shafts in the air, the tables
and the bar glow, and the neon tubes and the canopies' bulbs glow in the
haze. In ENHANCED the same lights sit on top of the club's own light;
ORIGINAL shows the club as the game drew it. The shaded table lamps (the
dressing room behind the club's stage, and a room off the LA street; levels
0, 5 and 9) give a warm light over the table, the wall behind and the room
round them, and their shades glow. The furnished apartment off the LA street
(levels 0 and 9, and its wrecked copy in level 5, where a bare bulb hangs
from the ceiling on its cord and gives a low, warm light with a hot glow on
the glass) is lit low and warm: its hanging lamp throws a dim rose pool
instead of a bright light from above, its table lamp glows warm, and in level
0 a faint orange glow from the street lamps comes in at the window; in RELIT
the room's own light is turned down so these carry it. Flick the light switch
and the hanging lamp goes out with the room while the table lamp stays on,
turned low and deep amber. In any room the game darkens this way, the
electric lamps go out with it and table lamps turn low. The subway train in
level 0 carries its lights with it: its bumper lamps glow amber and red at
both ends and the cyan beacon on its roof lights the tunnel round it,
flickering at random the way Duke Nukem 3D's broken lights do: it sits dim and
now and then flashes bright for a moment. When it
pulls away its headlight flickers on and throws a warm light down the tunnel
ahead of it; when it crashes, firelight flares over the car, the walls and the
floor while sparks fly from its wheels, the beacon dips and the headlight
blows. The wreck's smashed front lamps glow a little dimmer; its rear lamps
and beacon stay lit. Level 0 (Los Angeles) also keeps
its flickering pink lamp at the club sign. A
lamp lights only while its room is in view, so a sign behind a wall does not
tint the room in front of it. Break a prop that gives light (a traffic light,
a fire barrel, a neon sign, a red light) and its light sputters out with it
and stays out, also after loading a save made after the break; a save from
before brings it back. They come and go with LIGHTING (ENHANCED or RELIT).

**The drill pit (D45).** In MINER 69ER the giant drill churning into the
rock glows molten from the cut under its head, its top and the column lit
warm by the heat, while the rest of the pit sits in darkness: in RELIT the
pit's own light is turned far down so the drill carries the room, and the
round wall lamps throw short teal pools on the rock round them. Those wall
lamps light their walls wherever the game uses them (the mine's other rooms
too), and go dark when broken. Embers rise off the cut, hot points flicker where the cutter lobes bite
the floor and the game's own sparks fly from them. The open shaft at the
pit's far end, where the monkey bars lead, glows cold cyan with a faint
column of light rising from it. As Duke comes out onto the ledge, a charge
goes off high on the east wall: fire, sparks and a deep boom, the pit
shakes, grit falls, the drill flares and a red beacon turns on the column.
Every 20 to 30 seconds while Duke is in the pit the
cutter bites harder: its light flares, sparks fly, the grind swells and the
beacon turns. The drill is heard before it is seen: a low rumble of
machinery and drone grows from the mine corridor near the pit, builds down
the mineshaft and the ledge room into the full roar of the pit, and follows
Duke down the chute, fading away along the tunnel as the shaking stops.
Modernized only (Vanilla is unchanged);
the lights need LIGHTING ENHANCED or RELIT. Console: `lamp drill` shows the
rule, `lamp drill off` / `lamp drill on` compares without and with it for the
session, `lamp drill blast` and `lamp drill surge` start the events.

**Baked lamps (D41M).** The level's lamps light the walls, floors and
ceilings from a light map worked out once per level: every lamp lights its
surroundings all the time (no limit on how many, no lamps fading in and out
as Duke walks), and walls stop their light also with SHADOWS off; the edges of
those wall shadows are slightly soft (the map's grain, not LIVE SHADOWS). A lamp's
pool keeps the size it has in its own room (in RELIT it no longer widens or
narrows with the room Duke's camera is in); its strength still follows the
room as before. Candles, flickering and pulsing lamps, traffic lights and
lamps whose prop breaks still change live: traffic lights flash on the street
and the walls around them in their own color, in step with the light (D55A),
and a surface keeps up to six such lamps changing (the most any level needs).
The first visit to a level works
its map out in the background in a few seconds (the live lamps show
meanwhile) and keeps it beside the game, so later visits and loads take it
at once. Duke, his weapon, enemies and props take the level's lamps from the
same map, from the floor they stand on (D41P, as Quake lights its models), so
they brighten and darken as they walk through the pools of light, at almost
no cost to the graphics chip; blasts, shots and other live lights still
light them directly. Since D41P2 the steady lamps reach every surface only
through that map (they draw no live shadows of their own any more); a model
over a pit or beyond the level's floors takes its painted light.
The backtick console's `light bake off` / `light bake on` compares the live
lamps with the baked ones for the session.

The backtick console edits them:

- `lamp list` shows the level's lamps; `lamp off` / `lamp on` hides and shows
  them for the session (to compare).
- `lamp add [r g b [radius]]` puts a lamp where the crosshair meets a wall
  (`lamp here` at Duke); `lamp pick [n]` selects the lamp nearest the
  crosshair (or number n). The selected lamp blinks for a moment.
- On the selected lamp: `lamp move`, `lamp nudge dx dy dz` (y up is
  negative), `lamp color r g b`, `lamp radius R`, `lamp power K`, `lamp style
  steady|flicker|pulse|candle|strobe|broken|signal` (`signal`: the color
  and flash of the prop the lamp is bound to, for a traffic light), or `lamp
  style wave [phase]
  [depth]` to follow the game's own animated light (phase 0 to 31, depth 0
  to 1), or `lamp style duke [hitag] [lit shade] [unlit shade]` for Duke
  Nukem 3D's random light (its sector effector 4: lamps with different hitags
  flash apart; plain `duke` is hitag 0, lit shade 0, unlit shade 20), `lamp
  note text`, `lamp del`.
- `lamp save` writes the level's lamps (`recomp/assets/lights/levelNN.lights`),
  `lamp reload` goes back to the saved file, and `lamp clear` removes them all.
- `lamp scan [threshold]` replaces the lamps found from the painted light with
  a fresh set (170 by default; lower finds more); `lamp signs` replaces the
  lamps at glowing props. Each keeps the other's lamps and the ones you
  placed.
- `lamp gate off` lets every nearby lamp light through walls again for the
  session (to compare); `lamp gate on` restores the rule.
- In LIGHTING ENHANCED and RELIT, bright, strongly colored parts of light
  fittings (neon tubes, lamp shades, lenses) and of signs (EXIT boxes, neon
  signs, lit panels) keep their own glow
  in a dim room. Other models (Duke, his weapons, pickups, enemies, doors,
  plants, furniture) dim with the room, so Duke's red shirt or a medkit's
  cross no longer glows. `lamp emitters all` brings back the old rule for the
  session (any model could glow), to compare; `lamp emitters fixtures`
  restores the new one.
- `lamp bind` makes the selected lamp go out with the prop nearest the
  crosshair (for lamps you placed at a light fitting), `lamp unbind` undoes
  it, and `lamp bind all` binds every lamp whose note names a prop type. The
  scans bind their sign lamps themselves. `lamp breaks off` keeps lamps lit
  when their props break, for the session (to compare); `lamp breaks on`
  restores the rule.
- `lamp lava off` / `lamp lava on` turns the light from lava pools off and
  on for the session (to compare).
- `lamp props off` / `lamp props on` darkens and relights the woodburners,
  chandeliers (both kinds), fire barrels, barricade lamps, caged wall
  lamps, candle stands, the DeLorean and the subway train's lights for the session
  (to compare).
- `lamp ambient` tells how far RELIT turns down the painted light in the room
  the camera is in, and why. `lamp ambient P` (20 to 100 percent) sets it for
  the level's rooms with lamps of their own, `lamp ambient P unlit` for rooms
  without one, `lamp ambient P outdoor` for open-air areas, and `lamp ambient
  P here` (or `room N`) for one room; `lamp ambient clear here` hands a room
  back to the level's value. `lamp ambient lamps G` and `lamp ambient reach R`
  set how much stronger (percent) and how much further the level's lamps
  shine in RELIT. `lamp save` keeps these with the lamps.

**Woodburners and chandeliers.** In Modernized (Polymorph), every iron
woodburner burns: embers glow behind its grate and a fire light flickers on
the floor and walls in front of it. Every candle chandelier is lit: a small
flame dances on each candle, the ceiling around it glows warm and its light
falls softly on the room below (in the level 1 saloon, on the stage). The
five-candle iron-ring chandeliers (RESISTANCE IS FEUDAL's halls and towers)
light the same way: a soft glow round each candle, the vault and the ring
warm, and a broad light on the hall below. The
glow and flames show whatever LIGHTING is set to; the light they cast
needs LIGHTING ENHANCED or RELIT. If one is broken, its light goes out. Vanilla and
Classic keep the original look.

**Candles on iron stands (D57H).** The tall iron stands with a red candle
(LEVEL 8's halls) give light in Modernized (Polymorph) with LIGHTING ENHANCED
or RELIT: a small warm pool on the wall and floor round each candle that
flickers gently with its flame, and a soft glow round the flame. LIGHTING
ORIGINAL, Vanilla and Classic keep the original look; `lamp props off`
compares.

**Lava (D57A).** Lava lights its surroundings in Modernized (Polymorph) with
LIGHTING ENHANCED or RELIT: in GOLD AND GUNS the channel at the bottom of the
long hall's pit throws a warm orange glow up its walls that breathes slowly,
strongest near you. Found from the level itself (flat, glowing lava faces), so
any level's lava does the same. LIGHTING ORIGINAL, Vanilla and Classic keep
the original look; `lamp lava off` / `lamp lava on` compares (`lamp props
off` also turns it off). The pit's painted glow, which a few of its wall
panels had upside down (bright at the top), now runs bright at the lava on
every panel in Modernized (D57N). The atomic health glows cyan with a soft halo, so it still shows up against the lava's orange.

**The secret DeLorean (D57B).** Found it in GOLD AND GUNS? In Modernized
(Polymorph) with LIGHTING ENHANCED or RELIT it has its headlights on, a
warm-white pool on the bonnet and the rock ahead, and its rear vents glow
orange on the cave wall behind it, with a soft glow on the lamps. In RELIT
its cave is kept dark (the room's light and its wall torches turned down) so
the car is what you see. The crates it rests on reach the cave floor. LIGHTING
ORIGINAL, Vanilla and Classic keep the original look; `lamp props off`
compares.

**Fire barrels (D41X).** Every burning oil drum (TIME TO KILL, OBEY OR DIE and
any level that places one) is a real fire in Modernized (Polymorph) with
LIGHTING ENHANCED or RELIT: a warm, flickering light from the flames over its
rim on the floor, walls and Duke's gun around it. The warm patch the original
painted around it stays as it was. When the barrel blows up its light
sputters out with it. LIGHTING ORIGINAL, Vanilla and Classic keep the
original look.

Signs and neon keep their own look under any light: they give light, and
neon signs take none on their letters, so they stay as crisp as drawn. Only
the neon face itself is left out: the rest of the prop it sits on (a control
panel beside its screen, the bar's shelves) takes light. Lamps still shine through walls (shadows are a
later job).

### Explosion chains sound as one blast (Modernized, Polymorph, D41U)

When barrels set each other off, the chain sounds like one big blast rolling
through the room instead of a stack of identical bangs. The first barrel
bangs at once; barrels that go off near it within about half a second join
its sound instead of starting their own, and the chain's next wave adds one
deeper boom. A chain that keeps going for longer bangs again as it rolls on.
A barrel far enough away to explode on its own keeps its own bang. Rockets
fired one after another each bang as before; a rocket or pipe bomb that goes
off together with barrels joins their blast. This works in every level,
including custom ones, for black barrels and MINER 69ER's TNT barrels alike.
Before, a row of barrels started one sound per barrel: twenty barrels took
every sound channel the game has (so other sounds could not start) and the
mix distorted. Vanilla and the Classic renderer keep the original sound. The
backtick console's `chainsound off` / `chainsound on` compares the two for the
session (`chainsound default` returns to the profile's behavior).

### Portable steroids (Modernized)

With `portable` (the Modernized default), steroids work as in EDuke32: picking
them up shows STEROIDS as before but keeps them, and they appear in the **[ / ]**
switcher (right after the medkit) and the HUD item box with their own pill-bottle
icon at 100%. **R**, or **Enter** with steroids selected, takes them:
`USED STEROIDS` shows, the pickup sound plays and the original steroids effect
runs for its usual time. While it runs, the steroids box counts down (lit, with
the pill icon) and steroids stay selected, so the box you were looking at counts
down in place; if you select another gadget, the steroids box moves one row up
(above a jetpack that is on). The armor box on the left shows only armor. The
switcher shows them draining with the active mark.
Duke carries one at a time: while you hold one, more steroids stay where they
are until you have used it. Picking steroids up while they are already running
stops them and keeps the new ones at full, ready for R (as in Duke 3D); typing
`dnhyper` while they run refills them and they keep running. R with none held, while they run, or while
Duke is dead does nothing.

Steroids and armor are separate (D08A13). In the original, running steroids
were also a shield: every hit Duke took was canceled and cost the steroids
1500 of their 9000 units (about 5 seconds each), so a few shots ended them
early. With `portable`, steroids are only the timed effect: hits damage armor
and health as they would without steroids, and the countdown keeps its own
pace however often Duke is hit. Duke can now die while steroids run. Death
ends them, as in Duke 3D (D08A14): running steroids stop and any steroids you
were carrying are lost, so after Continue there is no countdown, no heartbeat
and nothing in **[ / ]**. `original` and Vanilla keep the original shield and
keep steroids through death and Continue.

Held steroids are kept like the jetpack: through savestates, level completion
and the save offered after a level (and loading it), but not through death. The
level-select travel (`level N`) restarts like the original Restart, which
clears every gadget, steroids included. The original Select inventory does not
list them. `original` keeps the original rule (steroids start on pickup and R
does nothing). Choose **S** in `--settings` or `--steroids portable|original`; it
applies on the next launch and saves your preference. Vanilla always uses the
original rule. See [notes](documentation/127-d08a4-portable-steroids.md).

**Heartbeat (experimental, D08A10).** With `portable`, the click Duke's walk/run
toggle makes (the click Shift used to make before D27A silenced it; Vanilla's
run button still makes it) repeats while steroids run,
about 225 beats a minute, like Duke 3D's steroids heartbeat. It follows game time, not the frame rate, and
stops when the effect ends, is cut by damage, or Duke dies. To silence it,
start the game with the environment variable `DNTTK_STEROID_BEAT=off`; to try
another game sound, `DNTTK_STEROID_BEAT=<id>` (for example `0x1012`, a low
thump). `original` and Vanilla have no heartbeat.

**Jumping on steroids (Modernized, D08Z12).** While steroids run, a whole jump
plays at the steroid pace, the end of the flight included, so bunny hopping
(Space held while running) keeps Duke's speed through every landing instead
of slowing just before touch-down. The arc and the distance of a jump stay
the same; it is simply quicker. Vanilla keeps the original timing.

### Power-up countdowns (Modernized, D08A17)

The three coin power-ups, **invincibility**, **invisibility** and **Double
Duke**, start the moment you pick them up and last 20 seconds, as in the
original. In Modernized each running one also gets its own lit box in the
right-hand HUD column, with its own coin icon, counting down in percent like
the steroids box: 100 at pickup, then down to 0, when the box goes with the
effect. Picking up the same coin again sets it back to 100. Running boxes stack
upwards above the selected gadget, a jetpack that is on and running steroids:
invincibility first, then invisibility, then Double Duke. There is no expiry
sound or blink.

Death ends all three (the original already does). After Continue the original
gives Duke about 5 seconds of invincibility while he gets back up; its box shows
that too, starting at 25. Savestates keep them; a level change ends them.
`dnkroz` is a separate god mode and shows no box. Vanilla has no boxes. See
[notes](documentation/132-d08a17-powerup-countdowns.md).

While a power-up runs, Modernized also gives the whole screen a light tint,
the way Quake colors the view for its power-ups (D36M), in each coin's own
color: gold for invincibility, violet for invisibility and the rose pink of
the Double Duke coin's aura, about an eighth of the way to the color
(`palfrom 8`). Two or three at once mix their
colors. A hit flashes over the tint and fades back down to it; pickups do
not flash while a power-up runs (the coin itself included). The tint ends the
moment the power-up does, including the Continue invincibility, and at once
when Duke dies. It follows **SCREEN FLASHES** (REDUCED halves it, OFF removes
it). Classic and Vanilla show no tint.

### Dynamite (Modernized, D08A12, accepted 2026-10-08)

In the original game drawing the dynamite lights its fuse at once: it has to be
thrown within about 4 seconds or it explodes in Duke's hand, and a weapon
switch waits for it. With `modern` (the Modernized default) selecting dynamite
only draws it: the stick stays unlit (no sparks, no fizz) for as long as you
hold it, and **6**, the other number keys, the mouse wheel, **X** or **E** put it
away again. Scrolling past it with the wheel is always safe. Fire lights it: the
sparks and fizz start, and releasing fire throws it as before (hold for a longer
throw). From that press the fuse is the original full fuse, so a thrown stick
explodes as in the original; damage, blast and ammo are unchanged. As in Duke 3D,
the next stick is drawn (unlit) as soon as the throw ends; with none left the
game picks another weapon as usual. Holding fire keeps throwing.

`original` keeps the original rule. Vanilla always uses it. Choose **T** in
`--settings`, or:

```
python3 recomp/tools/local/run.py --dynamite original --show-settings
python3 recomp/tools/local/run.py --dynamite modern --show-settings
```

See [notes](documentation/138-d08a12-modern-dynamite.md).

### Swimming (Modernized, D08AB)

**SWIMMING** in OPTIONS > ADVANCED selects water movement behavior.
`MODERN` (the Modernized default) is the D08AA pace: run, or walk with **Shift** held (the other way round with ALWAYS RUN off),
at the land speeds in shallow water, wading, on the surface and underwater.
`ORIGINAL` keeps the modern controls but restores the original water speeds:
shallow and waist-deep water always run, the surface strokes are the original
fixed speeds (fast forward, slower back, a slow sideways stroke) and
underwater thrust is the original fixed speed, whatever Shift says.
On the surface Duke swims exactly where the left stick or the movement keys point
(W+D is a true 45 degrees), and **E** or its pad button climbs out at a ledge in that
direction (D09E, D09E1). The view with the crosshair above his head keeps that gap in water and on climbs.
With `MODERN`, walking on the bottom uses normal land jumps, air control
and landing, following the selected JUMPING style. `ORIGINAL` retains the
older wade jumps and special ledge help. Deep-water diving, ascent and
swim-fire controls remain the same in both.
Wading and swimming change over at one depth both ways (D08AG): Duke wades
wherever the floor under him is shallow enough to stand, and swims only where
it is not, so walking out of water up a ramp or shelf is smooth, and stopping
at the foot of one never leaves him floating there (PIG FACTORY's flooded
room could hold him until a dive). Vanilla keeps the original.
A change applies at once, even mid-swim, and is saved. Vanilla always uses the
original speeds. Choose **U** in `--settings`, or:

```
python3 recomp/tools/local/run.py --swimming original --show-settings
python3 recomp/tools/local/run.py --swimming modern --show-settings
```

See [notes](documentation/157-d08ab-swimming-option.md).

**BREATH RESTORE** in OPTIONS > GAMEPLAY > CUSTOMIZE STYLE (Modernized, D08O6, beside
SWIMMING) chooses how air comes back after a dive. **INSTANT** (the default,
as in Duke Nukem 3D): the air is full again the moment Duke surfaces, and the
air box goes at once; a quick dip starts full every time. **CLASSIC**: Time to
Kill's original, the air refills gradually after surfacing. Air use under
water is the same in both. Launcher: `--breath-restore instant|classic`
(saved). Vanilla always uses CLASSIC.

**SWIMMING VIEW** in OPTIONS > ADVANCED > ACTION PERSPECTIVE is independent
of swimming pace. With global VIEW set to FIRST PERSON, Modern controls and
Independent camera, choose FIRST PERSON (default) to keep the eye view or
THIRD PERSON to use the existing third-person swim camera. CONFIRM
applies and saves the choice, including mid-swim. Leaving water follows the
current global VIEW; switching to third person during swimming stays third
person afterward. Water climb-outs still use the mantle's third-person view.

In first-person swimming, Duke's backpack is hidden from the eye view so it
does not swing across the screen during ascent and descent. It remains visible
in third person. With the weapon holstered, Duke's swimming arms reach in
from the screen edge as connected arms, the same as when climbing.
Space and Ctrl turn Duke's body smoothly toward the climb or dive (the
movement itself starts at once). Underwater, the first-person view does not
show Duke's legs. At the surface they stay below the view, and the eye stays
in place when you look down beside a wall.

The launcher also accepts `--swim-view first` or `--swim-view legacy-third`;
these update the saved preference. Add `--show-settings` to save without launching.


**JETPACK VIEW** in OPTIONS > ADVANCED > ACTION PERSPECTIVE selects
FIRST PERSON (default) or THIRD PERSON while flying with global VIEW set to
FIRST PERSON, Modern controls and Independent camera. CONFIRM applies and
saves it immediately, including during flight. Global THIRD PERSON always
wins. Leaving flight returns to the current global VIEW.

The choice is independent of JETPACK's EDuke32 / Classic movement
and fuel scheme. It does not change flight controls, hover or reflected flames.
The launcher accepts `--jetpack-view first` or `--jetpack-view legacy-third`;
these update the saved preference. Add `--show-settings` to save without launching.

### Teleporters and level exits (Modernized, D36P)

Every teleporter works like Duke Nukem 3D's: step on and you are there. The
pad flares, a quick blue-white flash covers the jump, and you arrive with full
control as the flash falls away (about a quarter of a second; the original
holds Duke for 1.6 s). In third person the game's own beam column plays, just
faster. The time-machine portals of TIME TO KILL, OBEY OR DIE and PIG
FACTORY stay in first person to the end.

Every level ends with a time slip (D36Q): the picture freezes and shears
into bands that slide apart, tinted time-travel blue, and collapses to black, then the
statistics screen fades up (about 0.9 s; the original waits 5 s). Leaving
on a teleporter flares blue-white first and the slip breaks the flash
apart; levels that end on an area (walking into the exit of FAMILY JEWELS
or MINER 69ER, the other exit rooms, a boss killed away from a pad) slip at
once. The flare follows SCREEN FLASHES; the slip itself is not a flash.
In Modernized the statistics then come up over the level itself, as Quake's
intermission does (D20L): the picture fades up out of the slip's black onto
one of the level's chosen camera spots, high over a street, a courtyard or a
hall, picked at random each time (boss levels included). The level keeps
running behind the statistics around the shot, drawn as in play: the enemies
there are awake, walk and animate, and none of them sees Duke, so none
fights on; the camera drifts slightly. The level's sounds (a lift still
running included) fade out over 2.5 s as the screen comes up; the music
plays on. Duke is out of the picture and nothing can hurt him; his idle
animations wait; the HUD, the crosshair and a boss's health bar are hidden;
teleporter pads keep their glow (no flare). CONTINUE and SAVE GAME are there
at once (keys and clicks count after 0.4 s, so a button still held from the
exit cannot skip the screen). The picture keeps your widescreen, 21:9
included. CONTINUE cuts to black and on to the next level; SAVE GAME opens
SAVE GAME over the same live shot, and Escape comes back to the statistics.
Loading a save made there brings you back to this screen. The challenge
stages end the same way when you beam out with every enemy down (D20L1): two
spots each (CHALLENGE STAGE 1's crate warehouse, the cave hall and its exit
pad, the banner courts, the well room and the mossy sewers, the crate stores,
the sand arena from its stands), the stage's timer stopped, COMPLETED on the
page, and the stage's own messages (ALL ENEMIES DESTROYED) gone from the
picture. A stage whose time runs out (or where Duke dies) offers REPLAY
LEVEL / GIVE UP as before; GIVE UP (after REALLY GIVE UP?) now opens the same
page over one of the stage's spots, reading FAILED (D20L2), with CONTINUE and
SAVE GAME as above. A failed stage still gives no weapon: only its exit pad
does. Levels without chosen spots keep the black statistics screen; Vanilla
keeps the original.
If Duke is in the middle of a line when the level ends, the level keeps
running until he finishes (up to 4 s), then the slip; meanwhile you can
look around and shoot, but Duke stays where he stands (on a teleporter the
beam holds you).

Pads you can use shimmer in Duke 3D's rhythm (the disc flashes white about
four times a second, and its light spills over the metal frame and onto the
floor around it, under a soft halo) and cast blue light around them. Pads that cannot be used
yet look switched off, their disc dark smoked glass: challenge-stage pads until
every enemy is dead, the portal pads until the portal opens. When one comes on
it flares white, then shimmers. The flash follows SCREEN FLASHES (reduced or
off). Vanilla keeps the original beam, hold and pads. Console (backtick):
`pad look original` shows the original disc for comparison (`pad look ours`
back), `pad spin 90` turns the disc (degrees a second; `pad spin 0` stops it),
`pad style frame`, `halo` or `disc` shows the other looks that were compared
(`pad style leak` back); all last the session.

### View bob (Modernized, first person)

Standing still, the first-person view settles into a substantially stable
image (the floor and walls no longer visibly breathe with Duke's idle animation). While you
walk or run, the PlayStation's slight geometry wobble is kept, and a view bob
in the style of Duke Nukem 3D gently dips the eye at one steady pace: running
dips deeper, not faster, and the view moves forward evenly rather than with
each stride. Choose its strength with
`--view-bob off|subtle|on|strong` (default `on`) or **B** in `--settings`.
Crouching, jumping, stairs and drops move the eye as before at every setting;
**off** keeps the eye fixed to Duke with no bob.

### Weapon motion (Modernized, first person)

In first person your weapon and both arms move together as one, with weight:

- **Turning and looking**, the gun trails the view a little and settles
  back without wobbling.
- **Walking and running**, it sways with your steps in Duke Nukem 3D's arc
  (lowest as it crosses the middle, rising to each side), deeper when running.
  It keeps the view bob's pace, so the eye and the gun step together.
- **Starting, stopping and strafing**, it lags behind for a moment and tilts
  into a strafe.
- **Jumping**, it lags low on the way up and floats up as you fall. A landing
  dips it quickly and it comes back up more slowly. Harder landings dip deeper.
- **Running**, it settles a little lower and turned in. Any shot brings it
  straight back up, and it stays up until you stop shooting.
- **While you fire**, the sway eases right down, so the muzzle holds still
  as shots leave.
- **Standing still**, there is a faint, slow breath. The idle gestures (IDLE
  ANIMATIONS) play as before.
- **Flying the jetpack**, the gun floats on a slow drift while you hover (less
  as you fly), lags low as you climb and floats up as you descend, and banks
  into a strafe. The arms hold as steadily in flight as on the ground.

**OPTIONS > GAMEPLAY > WEAPON MOTION** sets it: **ON** (default), **SUBTLE**
(half as much) or **OFF** (the gun is held still). It changes at once. To
save it when launching, use `--weapon-motion on|subtle|off`. Crouching,
swimming, climbing and one-handed climbs keep their own poses. Vanilla has no
first-person weapon.

Switching weapons in first person, the old weapon drops out of the bottom of
the view (about a sixth of a second, nose tipping down) and the new one rises
in from the lower right, turning into place and settling with a slight lift.
The new weapon is in your hands in about a quarter to a third of a second and
ready in under half a second, roughly twice as quick as before, and it is
always drawn at full size. Pressing fire while it rises brings it straight up
to fire. Drawing from holstered (left click, Scroll Lock) rises the same way;
after ladders, mantles, E and water the weapon comes back just as quickly.
Mantling with a two-handed gun (D66E, SIDEARM RETURN: AUTO, the default):
**W + E** at a ledge starts the climb at once and the Desert Eagle comes up in
Duke's free hand as he starts it (about a sixth of a second after E), so he
climbs armed and can shoot the whole way. Once he stands, the moment you let go
of fire (or at once if you are not firing) the gun you had rises in place of the
Eagle, ready about a quarter of a second later, standing still or moving. With the Eagle already out it simply stays in
his hand. With SIDEARM RETURN: NEVER, E puts the gun away for the climb as
before, and it comes back when Duke is up.
The next Pipe Bomb, grenade or stick of Dynamite after a throw keeps its own
hand animation. The RPG rises with its twin tubes pulled in and dipped; as it
comes into place the tubes swing up and slide out to the firing line and lock
with a small jolt, and putting it away pulls them in as it drops. It is ready
about a tenth of a second sooner than before; pressing fire while it rises
locks the tubes at once. An RPG drawn with no rockets stays folded until you
pick some up. A key card or mission item you use with E shows in Duke's hand
as in the original while the weapon is away. **OPTIONS > GAMEPLAY > WEAPON SWITCH** sets it: **MODERN**
(default) or **CLASSIC** (the original look, where the weapon grows into view
and the RPG unfolds after its draw, and the original speed). To save it when launching, use
`--weapon-switch modern|classic`. Third person and Vanilla keep the original.

The weapon models stay whole as they turn: parts that used to vanish for a
moment (the side of the Energy Weapon beside its green panel, while running,
turning or at the end of its idle gestures) are drawn at every angle, and
the Energy Weapon moves as freely as the other weapons.

The weapon and arms are also placed more finely than before, so slow movement
(a sway settling, a recoil returning, an idle gesture) is smooth instead of
moving in tiny steps.

If the busiest areas (for example the strip club with the dancers in view)
still feel heavy, the emulated CPU option (`--cpu-overclock 150`, or the
settings menu) keeps the game at 30 frames per second there; it does not change
game speed. The western town (for example walking the main street or
looking at the chickens and riders) is one of the busiest places: at the
original CPU speed (`--cpu-overclock 100`) and 16:9 it runs at about 15 frames
per second with uneven steps, while 150% keeps it at a steady 20 (the original
4:3 game runs it at 12-20). If your PC cannot draw every in-between picture
there and still emulate the faster CPU, the game now shows a picture on every
2nd or 3rd display refresh (evenly) instead of giving up the faster CPU, and
returns to every refresh a few seconds after the scene gets lighter.

**Fast CPU timing (Modernized default, D23F).**
Gameplay uses a lighter timing model for the emulated PlayStation CPU. It runs the game at the same emulated speed but uses
far less of your PC's processor, so at 150% and 120 Hz even the western town
keeps a picture on every display refresh. Menus, movies and loading always use
the accurate model. `--cpu-timing accurate` restores the original
model (`--cpu-timing fast` returns to the default); Vanilla always uses it. Savestates work with either setting. The developer
console's `fps` command (backtick) shows what reaches the screen above 60: FPS
(pictures shown per second), Unique (how many of them were different) and Game
(new game frames, normally 30).

For example `python3 recomp/tools/local/run.py --frame-rate display`. This
updates your saved Modernized preferences. Vanilla always uses 60.

Use `--show-settings` to inspect preferences without launching (add
`--vanilla` for Vanilla's), and `--reset-profile vanilla` (or `modernized`) to
restore only that profile's defaults. `--renderer software` remembers the
choice for the profile you launch (`--vanilla --renderer software` for Vanilla). Profile preferences live in `recomp/config/player-profiles.json`;
switching profiles keeps your existing memory-card location. Vanilla keyboard
and physical-controller bindings retain the runtime configuration.

## Modernized apartment secret

In Modernized mode, switching off the first apartment's lights can open the bed
secret without first talking to the woman. Dialogue remains available and the
secret is counted once. Vanilla keeps the original conversation prerequisite.
The user has confirmed the natural switch-first approach works.

## Modernized movement and camera preview

**Supported levels:** Modernized controls and the selected first- or
third-person view work in every level the original level select offers: the
campaign (TIME TO KILL, DUKE HILL through BLOOD BATHS), the six challenge
stages and the three bosses. They carry over by themselves through portals,
the statistics screen into the next level, the pause menu, savestate loads and
the debug level select. The apartment conveniences (light switch, bed pickup)
belong to the first map only. Duke's original dodge rolls keep the mouse
camera and your view; the roll itself plays out as in the original, and WASD
takes over again as soon as Duke is back on his feet. Sliding down a slope too
steep to stand on works the same way. In third person, jumps (including a
Space-only standing jump) keeps the mouse camera.

Modernized gameplay captures the mouse and enables PC actions automatically.
Pause, inventory, focus loss and host menus (including **F7** savestates) release it; verified gameplay can
capture again after returning. **Escape** pauses/resumes; the pause menu always frees the mouse cursor and
resuming captures it again. **Enter** uses the
currently selected inventory gadget (EDuke-style); it never opens the pause menu.
**F10 has no action.** Control scheme selection is only in
**OPTIONS > GAMEPLAY > CUSTOMIZE STYLE > CONTROL SCHEME**, followed by CONFIRM.
Loading an F7 savestate restores automatic capture once gameplay is live again.
In supported first-level standing/walking states,
mouse movement orbits the third-person camera. With view weapon aiming enabled,
Duke turns to face the view horizontally when holstered or using a supported weapon.

In Modernized third person, hold **middle mouse** and move the mouse to inspect
Duke and his surroundings. Walking, running, strafing and firing keep the heading
and aim you had before the inspection. The crosshair hides until the camera
returns. Release middle mouse to ease back; **V** also returns the camera (release
middle mouse before starting another orbit). Releasing immediately restores mouse
steering while the camera eases back. Shoulder and distance controls
remain available. **OPTIONS > KEY BINDINGS > CAMERA > FREE LOOK** can rebind or
unbind this action. An existing custom middle-button binding is preserved, with
Free Look initially unbound in that case.

Free Look is limited to supported ground locomotion. First person, swimming,
jetpack flight, attached traversal and scripted cameras retain their existing
controls. Entering an unsupported state, changing view, loading or releasing
capture clears the inspection. Vanilla is unchanged.

**Framing and follow (Modernized third person, D10I).** The view is centered
behind Duke with the crosshair just above his head, so he does not cover what
you aim at. The view and Duke's body turn with the mouse at once, without
swinging behind it. In a long fall or on the jetpack the camera keeps up so that
Duke stays in the picture. The crosshair comes down under a low ceiling; the
classic and shoulder views (H), climbing and swimming keep their own height. The Original
camera, first person and Vanilla are unchanged. The first launch with this
camera sets the centered view and the Original distance once; choose your own
again with H and Alt + wheel.

**Camera against walls (Modernized third person, D10F1, accepted 2026-11-04).** The
orbit camera stays on its own line behind Duke and never sits inside a wall or a
large piece of furniture such as the apartment wardrobe: when something solid
is in the way it moves in front of it at once, then eases back out (after about
a tenth of a second, over about a third of a second) when the way clears, so it
no longer jumps across a doorway. It comes as
close as the wall asks (D10J), so with his back to a wall Duke fades, his weapon
with him; the shoulder offset shrinks too. Closed solid doors, hatches and
shutters stop the camera like a wall; bars, grates and glass do not. Small objects such as crates still fade
out of the way as before, and Duke still fades when the camera is close. On the
monkey bars the camera stays below the grill, so looking down shows the floor
underneath. Free Look keeps Duke in view the same way. Your camera distance and
shoulder settings are not changed. The Original camera and Vanilla are
unchanged.

**Camera during doors and other use actions (D10F2, accepted 2026-11-05).** While
Duke kicks a door open, uses a switch, wheel, statue, toilet or mirror, or plays
an idle fidget, the third-person camera stays where it was and the mouse still
turns it, with the same wall handling as above. Before, it briefly swung away
to the original camera's position, which could put it behind a wall or the door
frame. Duke's own action, facing and timing are unchanged.

While captured, use **left mouse** to fire/action, **Space** to jump, **Scroll Lock** (tap) to
draw/holster, **hold Left Ctrl** to crouch and release to stand, or **tap C** to stay crouched and tap it again to stand (with W/A/S/D: crouch walk; standing requires overhead clearance, and if Duke ends up kneeling somewhere even lower than a crouch he can always crawl back out through space at least as roomy), **Left Shift** as the speed modifier,
**hold right mouse** (or **Alt**) to grab a pushable object, **comma/period** to browse the mission items (see Mission items below; the original sidesteps are unbound, A/D strafe),
and **I** for inventory. **E is interaction-only and never fires.** If necessary,
a tap automatically requests holstering and then interacts once that animation
finishes. Keep E held for continuous action while climbing. Your weapon is
automatically drawn again after the interaction ends and normal movement returns.
This temporary holster request survives pause and inventory. Supported ladder/ledge
states recapture automatically after pause.
**Wall humping (Modernized, D71).** As in Duke 3D, pressing **E**
where there is nothing to use keeps Duke moving with his weapon up: no holster,
no empty hands. Against a plain wall in front of him he gives a short grunt (as loud as
Duke 3D's, D71A), once per press (holding E does not repeat it). Where there is something to use or
climb (a door, a switch, a secret, a ladder, a crate, a ledge) E works as above.
Holding **E** while walking up to a ledge still climbs it.
**Sliding along walls (Modernized, D71B).** As in Duke 3D, walking, running or
strafing into a wall at an angle slides Duke along it at the part of his speed
that runs along the wall (nearly full speed at a shallow angle, about half at
60 degrees), instead of stopping or stuttering. Pressing almost straight into a
wall (within about 22 degrees) still stops him, crates and other objects still
block or push as before, and holding **E** at a ledge still climbs it.
**Playable piano (Modernized).** Tap **E** at the saloon piano to play
Music Monster's piano performance. Duke keeps his native interaction animation.
The sound comes from the piano: it fades as you walk away and becomes silent
outside its audible radius. Returning while it is still playing reveals the
current part of the tune. Holding E or pressing repeatedly will not layer or
restart an active performance. Pause/load stops it. Effects and master volume
apply; Vanilla retains its original behavior. Distance falloff does not model
walls or closed doors.

Short jump taps are buffered for about 130 ms in supported grounded movement.
Running jumps respond to your takeoff request instead of waiting for an edge. A fresh
run-start jump no longer waits for the first stride to finish. A six-input-frame
grace window also accepts late presses on supported small furniture drops (up to
768 world units), subject to original headroom and forward clearance. This does
not apply to large exterior falls and cannot supply a second jump.
**Directional jumps work in either input order, without a run-up:**

| Input | Result |
| --- | --- |
| W/A/S/D, then Space | Jump in that camera-relative direction, even from standing or walking |
| Space, then W/A/S/D during takeoff preparation | Pick up that direction and jump toward it |
| A diagonal plus Space, in either order during preparation | Jump diagonally |
| Space alone | Jump straight up |

Once a direction is chosen, releasing the key during preparation does not cancel
it. Preparation does not restart, and there is no midair steering after takeoff.
Original clearance checks can refuse a directional jump near an obstruction.
This input-order behavior was **accepted by the player on 2026-09-27**; see the
[controls record](documentation/34-standing-directional-jumps.md).

Backward, sideways and diagonal jumps (D08Z7, accepted 2026-11-03) take off
the same way as a forward jump, in the direction you hold, also when Space is
held through a landing, a hard landing or a bump against a wall: Duke never
jumps forward while you hold S. When something right behind Duke refuses the
jump, he hops straight up and drifts the way you pressed (into the obstacle),
not forward. Running backward or sideways gives the same
running jump as running forward. If the jump lands Duke on a slope too
steep to stand on, a jump from the slide also follows the keys you hold:
toward the slope he climbs it as before, any other way he jumps that way.
With the manual jump style, a jump started with Space alone can be steered
too: jump, then hold S and he comes down behind where he took off.

Armed airborne **E** requests accelerate only the required original stow
transition so the weapon can clear before ladder contact. Attachment still needs
valid original contact; safe exit restores the intended weapon automatically.
If you press E during a weapon switch, the request waits for the weapon to settle
before stowing it.

**E prepares a reach through the current running jump**: you can release it before
reaching the next ladder, then use W to climb once attached. The automatic holster
and redraw still apply; you do not need C for a transfer. Original collision and
traversal rules determine whether a surface can be caught.
If you deliberately holster with Scroll Lock, E leaves it holstered. In supported ground
states, settled jetpack flight and swimming, **left-click draws the selected weapon; keep holding to fire**. A quick
click released during drawing leaves it drawn without firing a delayed shot.
Boot retains its unarmed attack. Ordinary ground draw/holster animations run at
1.5x; E-owned airborne stow and its final blend use a bounded 4x animation budget; original firing speed is unchanged. On supported ladders and ledges, **W/S** feed
the original up/down controls, **A/D** feed left/right, and **E** keeps the action
held. The game controls the attached climbing motion and camera. In a settled
ledge hang, **W** pulls up when the landing is clear; **Space** or **S** releases.
Release Space and E before asking for a fresh grab. The apartment platform
pull-up correction (D08T8) is accepted.

**Moving along a ledge (Modernized, D08AJ).** In a ledge hang, **A** and **D** (or the left stick) move Duke hand over hand at a
steady pace, and he stops or turns round as soon as you do. A light push of the stick is slow, a full stick is faster. On the keyboard he goes at the fast pace with ALWAYS RUN on, and holding **Shift** slows him.
He goes round corners, outside and inside, while you hold the direction. **W** pulls up and **S** or **Space** lets go at
any moment, except that in the middle of a corner **W** waits until he is on the next wall. Held **left click** stops him and draws the
sidearm. He stops at the end of the ledge. The same pace and hand over hand apply under climbable ceilings.
**OPTIONS > GAMEPLAY > CUSTOMIZE STYLE > SHIMMY** switches between FLUID and ORIGINAL. Vanilla keeps the original steps.

**Jumping in shallow water (Modernized, D08AC).** With SWIMMING MODERN,
walking on the bottom uses the same movement, jumps and landings as dry
ground. Third-person walking and running retain their complete land animation
cycles through grounded mid-depth water (D08AD, accepted).
Space alone jumps vertically; W/A/S/D plus Space jumps in the held
camera-relative direction, a running jump while Duke runs. The selected
JUMPING style controls the arc and air steering. Water effects remain.
Use ordinary jumps to reach platforms; the older water-specific jump boost
and ledge help remain available only with SWIMMING ORIGINAL.
Deep-water entry resistance is restored (D08AE, accepted). D08AF
blends held movement into swimming as the downward plunge slows,
reducing the hesitation before ordinary swim control takes over (accepted).
Releasing movement retains native plunge deceleration.

**Grabbing a ledge in the air (Modernized, D08X, awaiting playtest).** Hold **E**
as you jump at a ledge within reach and Duke reaches for it from takeoff, catches
it and, with **W** (or E) still held, pulls himself up. Without E the jump
behaves as before, and in the original game a jump that close hits the wall and
bounces off. If a weapon is out, hold E a moment before jumping so the automatic
stow can finish; the game's own rules still decide whether a ledge can be
caught (height, facing and headroom). A jump with **E** held into a wooden
crate or similar climbable object climbs onto it mid-jump, also at an angle and
from one crate to a higher one beside it, as long as its top is within climbing
reach and nothing is stacked on it.
If a jump catches a crate in a stack where there is no room to climb, Duke lets
go straight away and drops back. Any other object he hangs from is a climbable
ceiling (see below). With E held, Duke catches a ledge even when he is not square to it (up to about
50 degrees more than before) and also reaches about an arm's length
higher than the original jump allows, easing up into the hang.

**Smoother busy scenes (Modernized, D08Y, awaiting playtest).** The Modernized
camera and widescreen show more of each level than the original camera, which
could make the emulated PlayStation run out of processing time and drop to 20
fps for a moment (felt as a freeze). Modernized now emulates a faster CPU (150%)
so those views stay at 30 fps; game speed, sound and movies are unchanged. It is
only used while you play in a level (loading, menus and movies run at the
original speed) and pauses itself if your PC cannot keep up.
`run.py --cpu-overclock 100` restores the original speed (125, 175 and 200 are
also available); Vanilla always uses the original speed.

**Running jumps at gaps (Modernized, D08Y, awaiting playtest).** As in the
original game, a running jump pressed in the last few steps before a gap or pit
waits for the edge and leaps from the lip, so you no longer have to time Space
to the last moment. A quick tap is enough. Near furniture and small steps the
jump still fires immediately.

**Play style (Modernized, D19Z14).**

**OPTIONS > GAMEPLAY > PLAY STYLE** sets how Duke moves, in one choice:

- **MODERN** (the default) is built for mouse and keyboard: jumps you steer, a
  long reach and fast climbs.
- **SOURCE** is MODERN with the footwork of Half-Life 2 and Counter-Strike:
  Duke gets up to speed and stops evenly and at once, a short tap is a small step,
  and the opposite key brakes. Jumps reach the same places but come down sooner,
  and he climbs what you walk into. See Source ground below.
- **CLASSIC** is the 1998 game: the original motion, and the original turning
  and aiming (**CONTROL SCHEME LEGACY**). It suits a d-pad.
- **CUSTOM** is your own mix. It is kept while you try another style and comes
  back when you choose CUSTOM again.

**CUSTOMIZE STYLE**, right under it, opens every row a style sets. Changing one
makes the style CUSTOM; rows that match MODERN, SOURCE or CLASSIC again show that name.
Everything applies on CONFIRM, also while you play; CANCEL changes nothing.
A row that needs another one is gray, and its description says which. A style never touches your keys, view, graphics or sound.

| Row | MODERN | SOURCE | CLASSIC |
| --- | --- | --- | --- |
| CONTROL SCHEME | MODERN | MODERN | LEGACY |
| GROUND | ORIGINAL | SOURCE | ORIGINAL |
| WALK | BRISK | SOURCE | ORIGINAL |
| JUMP ANIMATION | ORIGINAL | SOURCE | ORIGINAL |
| JUMP | MANUAL | MANUAL | ASSISTED |
| STANDING JUMP (also QUICK) | ORIGINAL | ORIGINAL | ORIGINAL |
| JUMP WEIGHT (also HEAVY) | ORIGINAL | SOURCE | ORIGINAL |
| JUMP MOMENTUM | ORIGINAL | KEEP | ORIGINAL |
| AIR PUSH | STRONG | STRONG | ORIGINAL |
| HIGH LEDGES | AUTO | AUTO | ORIGINAL |
| WALLS MID-JUMP | SLIDE | SLIDE | ORIGINAL |
| WALL BACKFLIP | MODERN | MODERN | ORIGINAL |
| GRAB (also AUTO, AUTO CLIMB) | HOLD KEY | AUTO CLIMB | HOLD KEY |
| GRAB REACH | LONG | LONG | ORIGINAL |
| MANTLE (also QUICK, FLOW, NO PAUSE) | CALM QUICK | CALM QUICK | ORIGINAL |
| SHIMMY | FLUID | FLUID | ORIGINAL |
| LADDER CLIMBING | MODERN | MODERN | CLASSIC |
| JETPACK | EDUKE32 | EDUKE32 | CLASSIC |
| JETPACK FALL | STEER | STEER | DROP |
| SWIMMING | MODERN | MODERN | ORIGINAL |
| BREATH RESTORE | INSTANT | INSTANT | CLASSIC |
| CROUCH | MODERN | MODERN | ORIGINAL |

A profile from before this setting becomes MODERN if you had not changed any of
the older rows. Rows you had changed stay as they were, and the style is CUSTOM.
From the terminal: `run.py --play-style modern|source|classic|custom`,
`--ground original|source`, `--walk brisk|source|original`,
`--jump-look original|source`, `--jump-weight original|heavy|source`,
`--jump-momentum original|keep`,
`--standing-jump original|quick`, `--air-push strong|original`,
`--high-ledges auto|original`, `--grab hold|auto|climb`, `--grab-reach long|original`,
`--mantle calm|quick|flow|nopause|original`, `--shimmy fluid|original`,
`--jetpack-fall steer|drop`;
`--settings` has them under **O**. Vanilla always plays the original motion.

**Source ground and heavier jumps (Modernized, D08AK, D08AL3, accepted 2026-12-30).** Two
rows of CUSTOMIZE STYLE, both part of SOURCE and usable in your own mix:

- **GROUND SOURCE**. In the original, and so in MODERN, a key pressed or let go
  while running counts only when Duke's stride ends: he runs on at full speed for up
  to a quarter of a second and then stops dead, and the shortest tap is a whole
  stride. With SOURCE every key counts at once. He is at full speed in 0.17 s,
  stands 0.17 s after you let go, and stops in 0.05 s if you tap the opposite key.
  The top speeds, running and on steroids, are the same as before (walking and crouched: WALK, below).
  Let go near an edge and he stops instead of sliding off.
  Jumps (with JUMP MANUAL) leave the ground the moment you press, from any stance:
  standing, stopping, crouched or just landed, with no wind-up. Press up to 0.2 s
  before you land, or keep the key held, and he jumps again on touch-down without
  losing speed; a press during a climb counts when the climb ends. A running jump
  is as long and high as before. The slower he is, the higher he jumps instead: from
  a stand it is the full standing jump, which goes where you push.
- **JUMP WEIGHT HEAVY** (needs JUMP MANUAL). The same height and the same reach, but
  up and down sooner, with quicker steering in the air. Falls off an edge
  are as before, and so is the damage from a high fall.
- **JUMP WEIGHT SOURCE**, the SOURCE style's own, goes a step further, to the gravity of
  Half-Life 2: a running jump takes about 0.8 seconds and a standing one about 1.1, where the
  original takes about 1.1 and 1.4. The path through the air is that of HEAVY, so
  you reach the same ledges and clear the same gaps. A profile on the SOURCE style moves to it
  once; a CUSTOM mix keeps the weight it has.

**Jump momentum (Modernized, D08AM).** One more row of CUSTOMIZE STYLE, KEEP in SOURCE
(needs JUMP MANUAL). Once you have jumped forward you can let go of **W** and steer with
**A** and **D** alone: the jump keeps its forward speed and leans to the side you hold, just as if
W were still down. Hop after hop, with jump held, works the same way. It adds no speed,
and you catch the same ledges. **S** still brakes, and a jump straight up or to the
side is as before. On a gamepad, a stick pushed sideways does the same. With ORIGINAL,
A or D alone turns the whole jump to the side, so W has to stay held.

**Faster walks and the compact jump (Modernized, D08AL, accepted 2026-12-30).** Two
more rows of CUSTOMIZE STYLE. Running keeps its speed, and so does the
slow wade in deeper water. Crouch walking, swimming and the EDUKE32 jetpack go at the WALK pace when he is not running; shallow water he walks through as on land.

- **WALK** is how fast Duke goes when he walks (**Shift** with ALWAYS RUN on). **BRISK**, in
  MODERN, is twice the original pace: a quick, upright walk. **SOURCE**, in SOURCE, is three
  times that pace, as in Half-Life 2, and looks like an easy jog. **ORIGINAL** is the
  1998 walk. Both new walks have their own animation for every direction: his hips turn the way
  he goes, his boots stay where he puts them, and a weapon is held as before. He stops at the
  same edges as with the original walk, and all three work with either GROUND. With GROUND
  ORIGINAL he finishes his step after you let go, so BRISK carries him a little farther than
  the slow walk did; choose GROUND SOURCE for short stops.
- **JUMP ANIMATION SOURCE** replaces the long leap with a compact jump: he pushes off, pulls
  his knees up and reaches for the ground with a short give in the legs. It is only
  how the jump looks. Height, reach, air time and every ledge he can catch are the same,
  and so is what you see in first person.

A profile with the style MODERN or SOURCE gets that style's walk and jump. CLASSIC and a CUSTOM
mix keep the originals until you change them.

**Manual jump style (Modernized default since D08Z10, 2026-11-13; D08Z, accepted
2026-10-01).** **OPTIONS > GAMEPLAY > CUSTOMIZE STYLE > JUMP**. With `assisted`, the original
style, near a gap the game picks the takeoff point, Duke winds up before a
standing jump, and once he is in the air the arc is fixed. The `manual` style,
the Modernized default, hands the jump to you:

- Duke leaves the ground the moment you press **Space**, also near gaps, so
  you time the takeoff yourself.
- Pressed a fraction of a second too late, just after running off an edge, the
  jump still happens (about 0.15 s of grace).
- In the air, **W/A/S/D** steer a walking or running jump relative to the camera: turn the jump with the
  mouse and W, brake or back out with S. Steering is capped at takeoff speed;
  with no key held he keeps his momentum. This also works while
  reaching for a ledge with **E**.
- When a run (**W**, or **Shift + W** with ALWAYS RUN off) is blocked against a dry step, keep it held and press
  **Space**. Once the rising jump clears the lip, forward steering can build
  toward normal running-jump speed instead of retaining the slower standing
  jump cap. Clearance and collision still apply; jump height is unchanged.
  A fresh Space tap also starts the jump during the brief grounded stopping
  animation; you do not need to wait for idle or press twice.
  D08Z6, including first-press response, was accepted on 2026-10-24.
- Standing and walking jumps leave the ground about three times sooner (a short
  crouch instead of a quarter-second wind-up).
- Jumping while pressed against something (D08Z13, accepted 2026-12-09): with
  **W** held into a bed, a minecart, a crate or a ledge, **Space** gives the
  same jump as from a step away. Where the walking jump reaches the top (up to
  about three and a half steps, a bed or a low ledge), Duke makes the quick
  walking jump, rising against the face until his feet clear and then going on
  at the walking jump's speed, and lands on it. Taller things such as the
  minecart keep the high standing jump, but he goes on over the top at the
  walking jump's speed instead of drifting.

- **AIR PUSH: STRONG** (D08AH3): **Space** from a standstill jumps straight up,
  and **W/A/S/D** then push Duke that way at once, on the way up too, up to two
  blocks in one jump. With no key he lands where he stood.
- **STANDING JUMP** (D08AH4) is **ORIGINAL** by default. **QUICK** is as high but
  over in 0.7 s instead of 1.4. Long drops fall and hurt as before.
- **HIGH LEDGES: AUTO** (D08AH8): push toward a ledge, crate or ladder that only the
  high jump can reach and Duke makes the high jump. Every other walking or
  running jump is as before, so gaps play the same.

**Grabbing in the air (Modernized, D08AH5, D08AH10).** **GRAB** is **HOLD KEY** by
default: hold **E** in the air to catch. With **GRAB: AUTO** Duke catches a
ladder, chain, pole, climbing wall or ledge, or climbs a crate, when you push
toward it in the air; **E** is not needed. Let go of the keys, or push away, and
he does not catch. A ladder that hangs over him is the exception: look at it and
jump straight up under it, no direction needed; pushed at it from close by, he
waits under it until his hands are there (D08AH11). A chain or pole you only fly past is left alone, and so is the
one he has just let go of until he lands or catches another. From the ground they
still need **E**. Holding **Space** from the jump does not let go of what he
caught; press it again to jump off. **GRAB REACH: LONG** lets him catch from
about half a block, drawn in over a moment. **ORIGINAL** puts that back. Both
need JUMP MANUAL. If he put a weapon away to catch something and did not, it
comes back in the next jump or when he stands; fire brings it back at once, in
the air too.
Every gun catches alike (D08AK9): a big one drops out of view while he already
climbs, then his sidearm comes up, and your gun is back at the top. Without sidearm
ammo it has to be put away first. Low things a jump lands on, such as curbs, are
not caught by themselves.

**Climbing without a key (Modernized, D24W5).** **GRAB: AUTO CLIMB** does all that
AUTO does and also works on foot: keep walking into a crate or ledge, straight
at it, and after about 0.2 s Duke climbs it, just as with **E**. A drawn weapon
is dealt with as for **E**. He climbs only what **E** would climb there. He does
not when you pass by, slide along the face, push the stick only a little, fire,
aim, crouch or hold **Grab** (to push or pull a block), nor onto an object he can
push, nor right after a jump, a
fall or a climb. Letting go of a ledge, a menu, a load or a new level needs a
new push. Beside a switch, a door or a pickup, and for ladders, chains, poles
and climbing walls from the ground, **E** is still the key. It is also `--grab climb`.

**Mantling without the stop (Modernized, D08AH6, D08AH9).** **MANTLE** has five
choices. **CALM QUICK** (the default) takes Duke up and over in one smooth pull of
about a second, without the hang or the crouch, and into his walk or run.
**QUICK** is the same in half the time. **FLOW** takes Duke over a ledge in one move of about
0.4 s and straight into his walk or run; run at a ledge with **E** held and he
starts it just before the wall. **NO PAUSE** is the original climb without the
crouch at the top when you hold a direction. **ORIGINAL** is the 1998 climb.
Where there is no room to stand, the original climb plays.

The gap help described below (low-lip scramble, E climb) still applies. Running
speed and the height of every jump are the original ones. New Modernized profiles
start on `manual`, and confirming **CONTROL SCHEME MODERN** selects it; a saved
`assisted` choice is kept. To choose from the terminal:

```
python3 recomp/tools/local/run.py --jump manual --show-settings
python3 recomp/tools/local/run.py --jump assisted --show-settings
```

(`--settings`, choice J, does the same.) Vanilla always uses the original jump.

**Jumping into walls (Modernized, D08Z1, accepted 2026-10-08).** In the original
game a jump that touches a wall bounces Duke back with a stagger and the jump is
lost. In Modernized (`slide`, the default) a wall only stops the part of his
motion that goes into it, as in EDuke32: jump straight at a wall and he stops
against it and drops down its face; jump at it at an angle and he slides along
it, keeping his height, arc and the rest of his speed. Bumping your head on a
ceiling stops the rise but keeps your forward speed. There is no stagger,
rumble or impact sound. Ledge grabs with **E** and the low-lip scramble still
catch a wall with a ledge in reach. Both jump styles use it. To get the
original bounce back:

```
python3 recomp/tools/local/run.py --jump-walls original --show-settings
python3 recomp/tools/local/run.py --jump-walls slide --show-settings
```

(`--settings`, choice K, does the same.) Vanilla always keeps the original
bounce.

**Wall backflip (Modernized, D08Z5).** In the original game a jump that lands
on a face too steep to stand on (the sloped body of a car, a steep slope) makes
Duke slip back in a backflip-like pose and then throws him several feet
backwards as he drops off it. In Modernized (`modern`, the default) he still
slips and slides down the steep face, but drops straight down where it ends,
so he stays next to the car or slope instead of being thrown away from it.
Pressing Jump while he slips makes the original do a backflip off the face.
In Modernized Duke jumps up the face instead: he rises and drifts uphill,
lands on it a little higher and slips again, so with well-timed jumps you can
work your way up (as in Duke Nukem 3D), and sometimes onto the car.
First and third person behave the same. Wall contact in the air is the
separate WALLS MID-JUMP setting above. In game: OPTIONS > GAMEPLAY > CUSTOMIZE STYLE >
WALL BACKFLIP. To get the original back:

```
python3 recomp/tools/local/run.py --wall-backflip original --show-settings
python3 recomp/tools/local/run.py --wall-backflip modern --show-settings
```

(`--settings`, choice P, does the same.) Vanilla always keeps the original.

**Landing (Modernized, D08Z3, accepted 2026-10-08).** In the original game some
landings stand Duke still for about 0.6 s whatever you press: a jump straight
up (Space alone, even if you steer it in the air) and a jump whose direction
key you let go before touching down. In
Modernized (`modern`, the default) Duke still settles into his landing pose
when you press nothing, but hold a direction as he lands (or press one while
he settles) and he walks or runs off at once; press Space as he lands and he
jumps again. Fire held with a weapon drawn ends the landing pose too, so a
held Flamethrower or Energy Weapon keeps streaming, and sounding, through a
landing (D49J); the other guns keep firing through it as well (D08AK7). With CROUCH MODERN, hold Ctrl in the air to enter the kneel or
crouch walk directly on a soft landing. Jumps that already landed straight into a run (a direction held
through a directional or running jump) are unchanged, and so are fall damage
and landings in water. **On the spot (D08Z14):** a jump straight up lands
where it took off, and crouching and standing up leave Duke where he was; in
the original each jump stepped him a little backwards (about 60 units) and
each crouch a little less. If a jump ever leaves Duke stuck inside an object (wedged
under a parked car, falling but never landing), he is set down beside it
within a fraction of a second. **Held Space (D08Z11, MANUAL jump, accepted 2026-11-25):**
keep Space and a direction held and Duke jumps again as soon as he lands, as in
Duke Nukem 3D (EDuke32), instead of running on for about 0.3 s first; a single
tap still gives one jump, and there is no jumping in mid-air. To get the
original landing back:

```
python3 recomp/tools/local/run.py --landing original --show-settings
python3 recomp/tools/local/run.py --landing modern --show-settings
```

(`--settings`, choice L, does the same.) Vanilla always keeps the original
landing.

**Jumping a gap that is slightly too long (Modernized, D08Y, awaiting playtest).**
When a running or directional jump reaches the far edge with Duke's feet just
below its top, he no longer bounces off and falls. If the lip is low (up to
about a foot and a half), he scrambles up onto it with a small mantle, with or without
**E** and even with a weapon out. With **E** held, he also climbs up from
lower, as long as the edge is within climbing reach (up to about hip height
above his feet), where the original game had only the bounce; a higher edge is caught
and hung from as before. Taller walls still bounce. Vanilla is unchanged.

**Climbing down a ladder from the top (Modernized, D08U).**
Stand on the platform at the top of a ladder, near the edge where it hangs, and
press **E**. The screen shows `E TO CLIMB DOWN` (on a gamepad, the USE
button's name, such as `X TO CLIMB DOWN`) when you reach one (at most
once every few seconds). Duke stows his weapon if needed, turns to face the ladder and lowers
himself onto it, then the game's own ladder climbing takes over. Hold **S** to
climb down: Duke climbs all the way to the bottom and steps off onto the floor
(the original game needs Down plus the action button for that last step, which
S now includes). Some ladders end above the floor; on those Duke stops on the last rung and
S lets go, so he drops cleanly to the floor (hold S to go straight down, or
tap S again on the last rung). **W** from the last rung climbs back up. His weapon comes back out once he is standing again, as with
other E climbs. Walking or running off the edge without E still drops or jumps
as before, and E away from a ladder top does its normal job. Vanilla has no top
mount, so there the only way down is to jump.
In Modernized, Duke and ladders take the light of the place they are in: a
ladder from a lit room into a dark one is lit at the top and fades on the way
down, where the original drew both in the light of the floor below (D41AF).

**Climbing down a wall from the top (Modernized, D35I1).**
At a reachable climbing-wall edge, `E TO CLIMB DOWN` offers a way back down.
Press **E** to stow your weapon and lower onto the wall, then hold **S** to
descend. **W/S** climb up/down, **A/D** move sideways, and **Space** releases.
Your sideways position is retained when mounting. The camera remains free;
after climbing back onto the platform, movement follows the view again.

**Grabbing a ladder that hangs high on a wall (Modernized, D08J1).**
Some ladders start well above the floor, out of reach from the ground (about
Duke's height up).
Hold **E** and run or walk at the ladder: when Duke is close enough he jumps
up by himself and grabs it, then the normal ladder climbing takes over (W
climbs). Standing under it, a press of **E** does the same. You do not need
Space, and Duke stows his weapon first if he is holding one. He lines himself
up with the ladder in the air if you were a little to one side. Without E
nothing changes: Duke stops at the wall as before. Vanilla is unchanged; there
you jump with E held.

**LADDER CLIMBING (Modernized, D08J10).** In OPTIONS > GAMEPLAY > CUSTOMIZE STYLE.
**MODERN** (the default): Duke gets onto a ladder with his normal hand-over-hand
climb. From the floor (W + E at the ladder) he reaches up, steps his left
foot onto the bottom rung while the right stays on the floor, and pulls
himself up at once, instead of the original slow step-up; he turns and steps
in from where he stood rather than jumping onto the ladder; after a jump
catch with E he hangs for a moment as his hands take his weight, then muscles
himself up into the climb, his legs hanging until his feet can reach the
rungs: hanging as he does from a ledge while he holds still, swaying a
little as he pulls himself up
(under a ladder that ends high above the floor he pulls himself up by
his hands for a few rungs first). The climb itself, stepping off at the bottom and
climbing down from the top (D08U) are unchanged. MODERN does the same on
climbing walls, poles and chains (D35I3): after a jump catch Duke takes his
weight with the same thud, then climbs on at once while you hold W (let go of
W and he holds on instead), and W + E from the floor puts him straight into
the climb, where the original took about a second (a second and a half on a
pole) before the first move. With MODERN, poles and chains also climb at
ladder speed with a new hand-over-hand climb, the feet pinching the pole
(D35I4), where the original climbed them about a sixth slower. Getting off
is as quick (D35I5): at the bottom of a ladder, pole, chain or wall Duke
drops the last bit onto his feet and you have him back at once (about half a
second, where the original took one to one and a half seconds standing up),
and climbing over the top of a ladder or wall pulls him straight up and over
without the long hang first; holding a direction through the exit walks
straight on (S at the bottom walks back, W over the top walks forward).
Letting go mid-climb (Space or Ctrl) is unchanged. **CLASSIC**:
the original ladder, wall, pole and chain start and exits and the original pole climb. The change applies at once on CONFIRM. Launcher:
`--ladder-climbing modern|classic` (saved). Vanilla always uses CLASSIC.

**Shooting while hanging from a ladder (Modernized, D08J11).**
With MODERN ladder climbing, in third person: if you draw the pistol
(left-click) while Duke still hangs below the rungs, he lets the climb go and
hangs from his free hand at full stretch, his body below the grip, instead of
holding half a pull-up while he shoots, and his body turns side-on toward
where you aim, swinging about the hand on the rung. Putting the pistol away
(W) eases him back into the climb. For tuning, the console (`` ` ``) still
offers the other trial poses for the session: `hangpose 1` hangs straight
under the hand without the turn, `hangpose 3` holds a slight one-arm pull,
`hangpose 2` is the default and `hangpose off` the previous half pull-up.

**Climbing off a ladder with an enemy at the top (Modernized, D08U2).**
In the original game an enemy (or other character) standing near the top of a
ladder keeps Duke on the top rung for as long as it stays there. In
Modernized, keep holding **W** at the top and Duke climbs off onto the platform
as usual. He stops short of the enemy rather than shoving it aside. Walls,
crates and other solid objects at the top still stop him. Vanilla keeps the
original behavior.

**Poles and chains (Modernized, D08J2).**
While Duke hangs on a pole or chain, **A** takes him round it to the left and
**D** to the right, as seen on screen. **W/S** climb up and down as before. The
original game's left/right buttons work the other way round, and Vanilla keeps
that.

**Climbing down chains and poles (Modernized, D08J5).**
Stand at the edge of a platform where a chain or pole hangs just below and
press **E** (the screen shows `E TO CLIMB DOWN`, as for ladders). Duke stows
his weapon if needed, grabs it, swings round to its far side and hangs there
facing the platform. Hold **S** to climb all the way down: where there is a
floor he steps off onto it; at an end with nothing below, S lets go and he
drops. **W** climbs back up (at the top he climbs off onto the platform).
**Ctrl** or **Space** lets go at any height. Near the top, S no longer pulls
Duke back up onto the platform beside the chain, as the original game does.
Vanilla is unchanged (no top grab; the only way on is a jump).

**Shooting while climbing (Modernized, D08J6).**
On a ladder, pole, chain or climbing wall, hold **left click**: Duke stops
climbing, draws his sidearm (the Desert Eagle slot) and fires where the
crosshair points, so you can turn the camera and shoot behind or below him.
A short click only draws. Like Uncharted and Tomb Raider, only the one-handed
sidearm comes out on a climb: if another weapon is selected, the sidearm
takes its place and your weapon comes back when Duke holsters. If he
reaches the ground with the sidearm still out (after letting go armed, or an
armed pull-up from a ledge), he keeps it until you choose a weapon (number
keys or the wheel). **SIDEARM RETURN: AUTO** instead brings your weapon back
by itself once you have been off the trigger for about 0.75 seconds (see
Sidearm return below). Press **W/S** (or **A/D**) to
climb on: Duke holsters by himself and keeps climbing. **Space** lets go with
the weapon out. With no sidearm ammo, left click on a climb fires nothing
and shows DESERT EAGLE: EMPTY (or DESERT EAGLE: NOT FOUND if you have not
picked it up) in the middle of the screen, in the same style as the cheat
messages. Save, load and other notices appear there too.
Number keys do not change weapons on a climb. In third person Duke keeps one
hand on the rung, chain or wall hold while the sidearm is out: his chest and
head turn toward where you aim (up to about 50 degrees for the chest), and
while firing the gun arm points at the crosshair. On a ladder or climbing
wall (and in a ledge hang), aim far round to his right or behind him and he
swings out on the hand that holds on, opening his body like a door so the
pistol reaches round (D08J6F); aim to his left and he fires across his body.
He can shoot in every direction. On a pole or chain, with the
sidearm out, Duke also goes round it as you turn the camera (D08J6E), keeping
the chain a little to his left so it never blocks the shot; a wall or ledge
beside the chain stops him. In first person the pistol always points at the
crosshair. Vanilla is unchanged.

**Shooting from a ledge hang (Modernized, D08J7).**
Hanging from a ledge, hold **left click**: Duke keeps one hand on the lip,
draws his sidearm and fires where the crosshair points, so you can shoot
enemies along the wall beside you. A short click only draws, and the same
sidearm swap as on climbs applies. In third person, while the sidearm is out
in the hang, his chest and head turn toward where you aim and the firing arm
points at the crosshair; his other hand stays on the lip. As on a ladder he
swings out on that hand for aims behind him, so he can shoot in every
direction. **W** pulls Duke up one-handed with the
sidearm still out, firing or not: no holstering, and the same speed as an
unarmed pull-up. He hauls himself up on his left hand, leaning onto it, with
the pistol held up beside his head until he is over the lip. In first person you
see it too: his left hand grips the lip and pushes him up, and the pistol
rises beside the view. Keep left
click held and he shoots the whole way up: the pistol comes down from beside
his head and fires at the crosshair, then goes back up when you let go. A
shot aimed into the ledge in front of him hits the ledge; aim over the lip
or along the wall. He lands ready to shoot. **A/D** (shimmy) holster by
themselves and then move. **S** or **Space** lets go with the pistol still
out, so Duke lands ready to shoot. After either he keeps the sidearm until
you choose a weapon (**SIDEARM RETURN: AUTO** brings yours back once you have
been off the trigger for about 0.75 seconds; see above).
The pull-up itself is quicker than the original (about 1 second instead of
1.7). Vanilla is unchanged.

**Shooting while climbing over (Modernized, D08J8).**
Whenever Duke climbs over something, hold **left click** and he draws his
sidearm at once and shoots the whole way, one hand on the climb: mantling
onto a ledge or a crate (with a running jump too), pulling himself up,
climbing out of the water, and stepping off the top of a ladder, chain or
climbing wall. The climb never stops for it and he lands ready to shoot. In third person his chest and
pistol turn toward where you aim, within the same limits as on climbs. The
same sidearm swap and **SIDEARM RETURN** rule as on climbs apply. If an armed
climb up a wall ends in a ledge hang, keep **W** or **E** held and he pulls
himself up one-handed, still shooting. With no sidearm ammo, left click
during the climb brings your own weapon up the moment he lands instead.
You can also start the climb while shooting (D08Z8). With the Desert Eagle
out, walk or run into the ledge and press **E**, or run-jump at it with
**E**, or jump at a ledge to grab it: Duke climbs with the pistol in his
hand and, with left click held, keeps shooting, up the face or from the hang,
through the pull-up and onto the top. With another weapon out, walking into
a ledge with **E**, Duke stops firing just long enough to put it away and
climb, then the sidearm shoots on through the climb; jumping at a ledge he
grabs it with the sidearm drawn in place of your weapon, as on every climb
(**SIDEARM RETURN** decides when your weapon comes back). A left click pressed after **E** still cancels the E, as
before, and **E** standing still or at a ladder puts the weapon away as usual. Held fire on ladders, chains, climbing walls, monkey bars and from a ledge
hang now repeats as fast as on the ground. Vanilla is unchanged.

**Doors open with E, and never stop the shooting (Modernized, D08J8, D08J9).**
Press **E** at a door with a weapon out: Duke kicks it open as usual, with
the gun still up (no holstering), and keeps shooting the whole time, kick
included. Every weapon fires exactly as it does on open ground: same rate,
the shotgun pumps between shots. E works whether or not
you are already holding left click, and holding the mouse down through the
whole kick keeps the weapon firing. Left click never opens doors: at a door
it just shoots. Holstered, E opens doors as before. Vanilla is unchanged.
Point-blank rockets at a closed door still hurt Duke, as in the original, and
Freezer shots can bounce back at him (see Freezethrower).

**Free camera while climbing (Modernized, D08J3).**
On ladders, poles, chains and climbing walls the mouse camera stays yours: turn
it all the way round Duke, look up the ladder or down to the floor, zoom with
Alt+wheel, and press **V** to swing it back behind him. Climbing works as before
(W/S up and down). On poles and chains **A** and **D** always take Duke left and
right as seen on screen, whichever side you view him from. While he climbs the
view is centered behind him even if you play over the shoulder (H); your
shoulder side comes back when he gets off. Turned toward the wall, ledge or
bars he is holding, the camera stops in front of them and comes in close (Duke
fades out) rather than passing into the wall (D08J3A). With global First Person selected,
**LADDER VIEW** in OPTIONS > ADVANCED > ACTION PERSPECTIVE chooses FIRST PERSON
(default) or THIRD PERSON for plain ladders. CONFIRM applies and saves it.
First Person keeps a steady body-height eye through mounting, climbing, hanging
at the bottom and exiting. Mouse look does not turn Duke on the ladder; his
hands keep their native climbing poses. Global Third Person always wins.
`--ladder-view first` or `--ladder-view legacy-third` also saves this choice.
**CHAIN/POLE VIEW** in the same menu offers FIRST PERSON (default) / THIRD
PERSON for chains and pole-class climbable objects. The eye stays steady above
Duke as he climbs or circles the column; his hands keep their climbing poses.
Mouse look stays independent, including the top mount's half-turn. Held A/D
keeps its direction when you look across to the other side; release and press
again to choose the direction relative to the new view. CONFIRM applies and
saves the choice; `--pole-view first` or `--pole-view legacy-third` also saves it.
**MANTLE VIEW** offers FIRST PERSON (default) / THIRD PERSON for ledge hangs,
shimmying, pull-ups and water climb-outs. The eye follows Duke over the lip and
his hands keep their native poses. In first person a hang holds the eye steady
just behind the lip (both hands in view looking ahead); his legs hang below,
only a sliver of them at the bottom of the view when you look straight down.
E catches/climbs, W pulls up, A/D shimmy and
Space or S drops from a settled ledge hang as before. CONFIRM applies and saves
it; `--mantle-view first` or `--mantle-view legacy-third` also saves the choice.
In first person the eye stays out of ceilings and walls (Modernized): climbing a
crate under a doorway or jumping under a low ceiling lowers the view a little
instead of showing the room through the ceiling.
**WALL CLIMB VIEW** offers FIRST PERSON (default) / THIRD PERSON for climbing
walls, including catches, mounts and exits. CONFIRM applies and saves it;
`--wall-view first` or `--wall-view legacy-third` also saves the choice.
With Modern controls, **W/S** climb up/down and **A/D** move left/right along
the wall. Hold two directions to climb diagonally, at the same overall speed.
Releasing stops promptly; changing direction does not wait for a full stroke.
Duke climbs walls up and down as fast as he climbs ladders, hand over hand
in a wide X with his hands holding the frame (D35I2), and a catch at a wall's
corner settles straight into the climb (D36S). Sideways he swings along the
frame at the same pace, long reaches with his hips swaying and his legs
following.
Mouse look is independent of the climbing direction. **Space** lets go.
The wall's edges, ceiling limits, panel transfers and exits still constrain
travel. At slot 10's upper limit, move left along the wall to reach its exit.
The movement works with either view choice. Vanilla keeps its original
climbing movement and camera.

**Climbable ceilings / monkey bars (Modernized, D08J4).**
A jump with **E** held under a climbable ceiling (a grate or bars) makes Duke
grab it and hang by his hands. Then **WASD** move him relative to the camera,
like walking: W goes where the camera looks, A and D go left and right on
screen, S comes back toward the camera, and the mouse camera stays free. Duke
turns to face the way you steer and goes hand over hand. At the end of the
ceiling he stops and keeps hanging. Press **Ctrl** or **Space** to let go.
Hold **left click** while hanging there (Modernized, D08J6D): Duke stops, keeps
one hand on the bars, draws his sidearm and fires where the crosshair points.
If he is moving hand over hand, he stops first. The
sidearm swap, the short click (draw only) and SIDEARM RETURN work as on
climbs. **WASD** holster by themselves and then move on; **Ctrl** or
**Space** let go with the pistol still out, so Duke lands ready to shoot. In
third person his chest, head and firing arm turn toward the aim as on climbs,
and with the sidearm out Duke turns on the bars to face wherever the camera
looks (Modernized, D08J6E), so you can shoot all the way round. The
first-person view shows the normal sidearm for now. Vanilla is unchanged.
With global First Person selected, **OVERHEAD VIEW** in OPTIONS > ADVANCED >
ACTION PERSPECTIVE chooses FIRST PERSON (default) or THIRD PERSON. CONFIRM
applies and saves it. This is separate from MANTLE VIEW and changes only the
view; the existing eye and native hands are retained. The launcher also accepts
`--overhead-view first` or `--overhead-view legacy-third` (saved preferences).
The original game steers like a tank here (Up/Down along Duke's facing,
Left/Right only turn him), and Vanilla keeps that.

**Use interactions and idle gestures (Modernized).** With global VIEW set to
FIRST PERSON, idle gestures and holding the holster button for the original
inventory keep the eye view. Inventory still suspends movement until release.

**Idle behavior (Modernized, D53B).** Leave Duke alone for about 10 seconds,
in walk or run mode, and he does what he did on the PlayStation. Any key,
button, movement or mouse look counts as playing and resets that wait (a tiny
bump of the mouse does not). **IDLE ANIMATIONS** in OPTIONS > GAMEPLAY sets
what he does:

- **ON** (default): in third person he puts his weapon away, a second later
  fidgets (cracks his knuckles, stretches, looks around) and sometimes talks,
  then draws his weapon again by himself. In first person, where you cannot
  see a fidget, he keeps his weapon and plays with it instead (D53G): he
  turns it over to look it over, hefts it in his hand, or tips it up and
  rests it, then brings it back to ready; he still says his lines. Any input
  eases the weapon straight back (about a tenth of a second), and a shot
  leaves the aimed gun at once.
- **VOICE ONLY**: he keeps his weapon up and only says his lines, in either
  view (about every 30 seconds of standing still).
- **OFF**: no idle at all.

The moment you do something during a fidget, Duke snaps straight out of it and
your input acts at once; a line he has started finishes. If the idle put his
weapon away, your next input brings it straight back out, quicker than a
normal draw. Holstering it yourself stays holstered. While you watch a camera
or have the console open, he does not idle. With **DUKE TALK** off (SOUND),
VOICE ONLY is shown gray and does nothing. Launcher: `--idle-animations
on|voice|off` (saved). Vanilla keeps the original, where a fidget plays to its
end first.

Supported door/key actions (including the hinged-door right-leg kick), crystal
pickup/return, toilet, statue, wheel, lever, NPC and mirror interactions follow
the global VIEW selection. Duke keeps the action's normal timing and alignment,
uses the item, and redraws his weapon when it finishes. In first person, look
down toward the interaction to see his animated hands.

In Modernized, Duke's reflection stays opaque when close to a mirror.
In Modernized, E also works at a mirror behind a counter, dresser or other
furniture: face it from up to about twice the usual reach and Duke admires
himself and says his mirror line, as at any other mirror.
First-person grooming hands and forearms clip continuously at the camera while
keeping the original animation. Intentional power-up effects still apply.

Number keys now select familiar weapon groups when owned and usable:

| Key | Weapon group (press again to cycle alternatives) |
| --- | --- |
| 1 | Mighty Boot / Throwing Knife / Throwing Axe |
| 2 | Desert Eagle |
| 3 | Combat Shotgun |
| 4 | Gatling Gun |
| 5 | RPG |
| 6 | Pipe Bomb / Holy Hand Grenade / Dynamite |
| 7 | Energy Weapon |
| 8 | Flamethrower |
| 9 | Buffalo Rifle / Crossbow |
| 0 | Freezer |

Quick taps go straight to the last weapon chosen: tapping `6 6` while the
current weapon is still being put away draws the Holy Hand Grenade once, with
no Pipe Bomb raised and lowered on the way (D08A52). A tap after the next
weapon has started coming up changes weapons normally once it is ready.

**Throwing (Modernized, D08A58).** Pipe bombs, the Holy Hand Grenade and
Dynamite leave Duke's hand about a third of a second after a tap, as quickly
as a Duke 3D pipe bomb, instead of after a long wind-up; a tap lobs it about
three Duke heights ahead, and holding fire still throws farther (the longest
throw comes by itself after about half a second). After a Pipe Bomb throw
Duke holds the detonator: fire sets off every pipe bomb you have out, and `6`
draws another pipe bomb to throw (while you have any). `6` from a pipe bomb in
hand goes on to the Holy Hand Grenade and Dynamite as before. Thrown objects
fly smoothly at high frame rates. Thrown pipe bombs and Dynamite tumble end
over end through the air and come to rest lying at their own angle; the Holy
Hand Grenade tumbles too, then rights itself and rocks to rest upright
(D08A59). Vanilla
keeps the original throws.

**Holy Hand Grenade look (Modernized).** The grenade in Duke's hand and in
flight is the same gold grenade you pick up (D08A47); Vanilla keeps the
original darker held model. **OPTIONS > ADVANCED > ITEMS > HOLY HAND GRENADE**
chooses it (D08A51): ACCURATE (the default) is the gold pickup model, ORIGINAL
the game's own dark cross-topped model, held and thrown, in every level (levels
whose own art or model lacks the gold grenade, such as PIG FACTORY and TIME TO
KILL, get it from the disc). It changes at once in play and is saved with your settings, or:

```
python3 recomp/tools/local/run.py --hhg-look original --show-settings
python3 recomp/tools/local/run.py --hhg-look accurate --show-settings
```

Upgrades stay on the base weapon's key. **Wheel up** selects the next usable
weapon; **wheel down** selects the previous one. **Semicolon/apostrophe** still
selects previous/next. These work while running with a two-handed
weapon, and in Modernized also in mid air (jumps and falls), where the change plays
twice as fast so the new weapon can fire before you land. **X** restores the last successfully equipped weapon.
In Modernized a weapon key, the wheel or **X** also works while you hold fire,
in a draw, a reload or a landing: the choice waits (up to about 1.5 s) instead of
being lost. With fire held, the shot already on its way finishes, the old weapon
is put away (the Gatling's spin stops as when you let go) and the new one is
drawn; if fire is still held when it is ready, it starts firing (as in Duke 3D).
Pressing the key of the weapon already out does nothing and the burst goes on.
E or a holster key cancels a waiting choice. Vanilla is unchanged. In Modernized a drawn dynamite stays unlit until you fire, so you can
switch away from it (see Dynamite below); once lit, or with `--dynamite original`,
it must finish its original throw/fuse before a requested weapon switch completes. A usable pipe-bomb remote remains accessible without spare ammo.
**M** uses an owned portable medkit (in Modernized also while swimming, flying the jetpack or firing), **J** toggles the jetpack, **N** night vision,
and **B** the Bio Mask (TTK's gas mask). Modern night vision and enabled Auto Bio
Mask toggle instantly while firing; original gadget modes retain their equip
and weapon-redraw animations. **J** also switches the jetpack
off in mid-flight (a controlled fall follows). Underwater air still equips automatically.
**[ / ]** cycle eligible gadgets; **Enter** uses the selected gadget. In Modernized, with **EQUIP PICKUPS** on **IF NEW** (the default, see below), a gadget you pick up (jetpack, Bio Mask, goggles, medkit, steroids), or top up when it was not full, becomes the selected one at once, as in Duke 3D, so its HUD box shows and **Enter** use it; keys and mission items leave the selection alone. **, / .** browse the level's mission items (see Mission items below). **R takes steroids** (see Portable steroids below). In third person, **Q** is the quick kick with any weapon, standing, walking or
running or jumping (see Third-person quick kick below; **KICK: ORIGINAL** restores the
original kick, only while standing still with Mighty Boot already selected on 1).
Q never selects another weapon or presses fire. In first person Q is a quick
kick with any weapon (see below).

**Alt + wheel up** brings the camera closer; **Alt + wheel down** moves it farther.
Distance is clamped and smoothed, retains wall collision, and remembers your
preference despite wall compression. It is now **saved in the Modernized profile**
and restored on the next launch. It does not change FOV or switch weapons.
You can also use **Options > Display > Camera Distance** (after Field of View). This third-person
slider offers **Original** (the native follow distance) or 768-6144 game units,
with 128-unit adjustments. Existing custom distances are retained. Left/right
adjusts the selected slider (or drag it with the mouse); Confirm applies and saves it,
and Cancel discards edits. Display Defaults restores Original.

**V** recenters the camera: it swings smoothly back to the original follow angle
behind Duke. Moving the mouse cancels the swing. On foot Duke already turns with
the view, so V mostly levels the camera's up/down angle.
**H** cycles the third-person view: **above** (the default: centered, with the
crosshair over Duke's head), **classic** (centered at the original height, with the
crosshair on Duke), **left shoulder**, **right shoulder**, then above again. Shots
still go to the crosshair; walls still pull the camera in. The view you choose is
saved too, and is also in OPTIONS > GAMEPLAY > CAMERA. Both keys are rebindable (`camera_recenter`, `camera_shoulder`).

Third-person view uses the game's native obstruction handling, including
translucent foreground objects that keep Duke visible during combat and his
native close-camera fade. D10B's additional camera compression, automatic
shoulder centering and patterned body fade are disabled by default.

**Look keys (Duke 3D style).** Hold **Page Up** / **Page Down** to look up or
down; let go and the view eases back to the normal angle. Hold **Home** /
**End** to look up or down and keep the view there (it stays while you walk,
and the mouse still adjusts it); tap Page Up or Page Down to bring it back.
They work in first and third person and are rebindable in KEY BINDINGS
(CAMERA: LOOK UP, LOOK DOWN, LOCK LOOK UP, LOCK LOOK DOWN) or with `--bind`
(`look_up`, `look_down`, `lock_look_up`, `lock_look_down`). Vanilla has none of them.

**Keyboard turning (Duke 3D style).** Hold the **Left** / **Right** arrow to
turn the view left or right, and Duke with it, as the mouse does. The turn
starts slowly for an eighth of a second, then turns at Duke 3D's speed (about
80 degrees a second walking, twice that running). W/A/S/D and the mouse work
as before and add to it. It works everywhere in Modernized play: on foot, in
first and third person, swimming and flying the jetpack. When the original
camera takes over (turrets, scripted views) the arrows turn Duke the original
way. In gameplay the arrows no longer reach the original D-pad, so the jetpack
no longer strafes on Left / Right (A / D still do); menus use the arrows as
before. Rebind them in KEY BINDINGS (CAMERA: TURN LEFT, TURN RIGHT) or with
`--bind` (`turn_left`, `turn_right`). Vanilla is unchanged.
Save a distance or side without launching:

```sh
python3 recomp/tools/local/run.py --camera-distance original --shoulder center --show-settings
python3 recomp/tools/local/run.py --camera-distance 3000 --shoulder right --show-settings
```

`--camera-distance` takes `original` or 768-6144 game units; `--shoulder` takes
`center` (above), `classic`, `left` or `right`. Both update your saved Modernized preferences.

**P** toggles **first person** (prototype, Modernized with the independent
camera). The view moves to Duke's eyes with a wider field of view; the mouse
looks, WASD moves relative to the view, and shots go to the crosshair (in the
air too, when jumping or falling). Crouch
lowers the view, and jumps keep it. Duke's head is hidden; his legs can be seen
when looking down during ordinary movement, with polygon clipping at the eye. With a weapon
drawn you see Duke's own gloved hand and connected arm holding it at the lower
right, always in front of walls, with the original muzzle flash and a small kick
when firing. Two-handed weapons also show a connected support hand and arm;
held mission items and the remote use a connected right arm. The Gatling support
hand rests against its underside at idle, including the Laser Gatling. The Buffalo Rifle
lifts with its hands for the cocking stroke, then returns to its ready grip.
Its left support hand keeps a stable contact while turning, and its right
wrist retains the ready alignment while running.
In first person Duke holds the Combat Shotgun by its fore-end, his left fist
under the front of the wooden pump with the knuckles wrapped round its left
side. After each shot he racks it: the hand pulls back along the pump and
drives it home while the gun turns in so you see the stroke. The hand stays
on the gun throughout, at every WEAPON MOTION setting.
The shotgun, Gatling, Energy Weapon, Flamethrower and Freezethrower use restrained
first-person arm motion while running, including their upgrades. The Gatling and
Freezethrower retain their walking support grip while running; the Flamethrower
and Energy Weapon keep their firing support grips at rest and in motion.
With empty hands (Boot), visible hands stay connected to their native swinging
arms while walking and running, including when looking down. The unarmed
swing sits low in the view. Empty-handed jetpack flight also keeps visible hands
connected to their native arms, including when flying backwards.
Each weapon is framed to point at the crosshair; the HUD stays on top.
Upgraded weapons use the same first-person framing as their base versions,
including the Incendiary RPG in Challenge Stage 4. Holstering or drawing makes it disappear or
appear at once. **Q** in first person is a quick kick, like Duke Nukem 3D's:
Duke's leg snaps out from the lower left and kicks whatever the crosshair is
on within leg reach (look down at a low prop such as a garbage bag to kick
it), with any weapon still in hand, while standing, moving or jumping. The
leg passes behind the weapon and Duke's hands, never over them. With
the Mighty Boot selected (key 1), holding the left mouse button kicks too,
also while running. E never kicks in first person. Tap Q repeatedly or hold
it to chain kicks while running with any weapon. Kicks do not knock enemies
back the way the original full kick sometimes does. In Modernized, a kick that
connects (first or third person) lands with a solid thud (Duke's wall-bump
thud, pitched up so it carries): once per kick, on an enemy, a breakable object or
a wall. A kick that hits nothing stays silent. Q displays Duke's plain left leg,
without a holster. Its entry and recovery ease below the screen edge. Like the
weapon view, Q keeps the same screen size and framing at every world FOV. The
separate hinged-door kick uses his right leg with the same fixed display FOV,
including its thigh attachment. Kick reach, damage and timing
are unchanged.

When Duke is frozen in first person, the view stays at his eyes with a blue
tint until he thaws. Movement, aiming and attacks remain locked while frozen.
Switching explicitly to third person still works.

First-person view stays active while swimming at the surface, diving and
swimming underwater. The swimming eye stays steady through the stroke, with
no walking bob; mouse look, movement and firing use the existing swim controls.
Space ascends, Ctrl dives, and E remains the way to climb out. MANTLE VIEW chooses first or third person for the climb-out.
First person also stays active during jetpack takeoff, flight and landing
with Modern, Classic and EDuke32 flight controls. The eye stays centered above
Duke through flight lean; aiming and the crosshair work as on the ground.
With empty hands his arms keep the same screen size and framing at every
world FOV, like the weapon view and his legs.
In Modernized first person Duke's whole body turns with the mouse at the
display rate, so his arms and legs stay with the view on fast turns.
Plain ladders retain first person by default, with LADDER VIEW offering the
existing third-person camera. Chains and poles also retain first person by
default, with CHAIN/POLE VIEW offering third person. Ledges retain first person
by default, with MANTLE VIEW offering third person. Climbing walls still show
the free third-person camera; scripted and
turret cameras use the original camera. A death in first person keeps first
person with the view on the floor; a death in third person uses the original
death camera. Dodge rolls
and slides down steep slopes stay in first person, and so do falls (off an edge, a
car roof or after bumping a wall). Pressing P
again returns to third person. Console, pause, menus and focus loss retain the
selected perspective and stop gameplay input. Returning to play captures input
automatically without resetting the camera direction. Loading a save keeps your
current view and control choices; the loaded world supplies the viewing direction.
In Modernized, gameplay saves resume immediately after loading, including saves
made while paused and loads through F7. No extra Escape press is needed.
Loading restores inventory silently and waits for fresh gameplay instead of
briefly showing menu text stored in the save.

Explicit LEGACY controls or ORIGINAL camera use the original camera; your
first/third-person choice remains saved for when you return to MODERN with the
INDEPENDENT camera. Unsupported traversal temporarily uses third person without
changing that choice. The choice is saved; to set it without launching:

```sh
python3 recomp/tools/local/run.py --view first --show-settings
python3 recomp/tools/local/run.py --view third --show-settings
```

Walls, floors and props right next to you are now drawn correctly in first
person (no more black or broken wall pieces when you press against a wall and
look along it). This is new and still being playtested; if a wall still breaks
up somewhere, note where you were. To compare with the unclipped view, launch
once with the clipping off (this does not change your saved settings):

```sh
DNTTK_NEAR_CLIP=0 python3 recomp/tools/local/run.py
```

In first person, props you walk right up to (doors, sign poles) now stay
solid. The original game fades them to see-through so Duke stays visible in
third person; third person keeps that only for things really between the
camera and Duke (D10J). To see the original fade in first person
for one launch:

```sh
DNTTK_FP_OCCLUDER_FADE=1 python3 recomp/tools/local/run.py
```

Both switches are planned options for the future settings menu.
The key is rebindable (`camera_view`). Ctrl crouch uses a quicker original transition, not toggle or
Z fallback. Controls are currently bounded to supported first-map states and
still need gameplay acceptance. Existing customized bindings are retained; use
`--show-bindings` to see migrated keys. These actions assume the game's default
Controller layout.

**W/S move forward/back relative to the camera; A/D strafe relative to it.**
Duke runs; hold **Left Shift** to walk (silently: no click on press or release). **OPTIONS > GAMEPLAY > ALWAYS RUN** (ON by default, saved) turns this around: with OFF he walks and Shift runs.
**Caps Lock** switches between the two (centered `RUN MODE ON` / `RUN MODE OFF`) until you quit, through saves, levels and pauses; it never changes the saved option, so the next launch starts from
ALWAYS RUN again. Changing the option in the menu counts at once. It does not follow the keyboard's Caps Lock light. The gamepad has STICK RUN instead, and Legacy keeps the original's keys. A Shift (or any bound gameplay key) that is already
held when the mouse is recaptured - after Escape/resume, F7 load or inventory - is read from the keyboard state, so the pace stays as held without re-pressing. Your existing speed-modifier binding is preserved
(the binding editor calls it `walk` for compatibility). These speed controls apply
to supported Modernized locomotion, including wading and swimming (D08AA: the same walk and
run speeds as on land); Legacy is available only through the explicit control scheme setting. Diagonals are
normalized. Walk/run changes restart the corresponding gait promptly (soft-keeping walk
phase inside a run anim caused a stiff frozen pose and was reverted); speed and deceleration come from its original animation, and the
original collision routines remain active. Normal stride speed pulses are smoothed
and released-input braking is shorter. Jump gravity and climbing motion remain
original. Duke’s facing remains independent of
movement. In supported normal first-level states, the new crosshair marks the
view target and supported shots aim toward it from the muzzle. Existing aiming animations now point the arms/gun along the view, including
pitch, while Duke stays upright. Recoil, draw/holster and poses without an aiming
branch retain their original animation; close-range muzzle parallax can differ.
Sideways/backward movement still uses the original footwork. This D07A change
requires playtesting; see [behavior and limits](documentation/22-view-facing.md).

Mouse pitch is limited to 60° up/down. Walls still constrain camera position,
but no longer redirect the supported mouse-look orientation toward Duke. There is no automatic recenter while the independent
camera owns control. Releasing capture returns camera ownership to the game;
recapturing seeds from its current view and discards old mouse motion. Supported
running jumps keep takeoff movement direction and the normal mouse camera. Keep
the movement direction held to continue running after a clear landing; releasing
it allows the original stop. There is no air steering. Obstacle impacts retain
the original recovery. Both alternating running-jump animations are supported.
Standing directional jumps also retain their takeoff direction and mouse camera;
they use TTK’s original standing-directional arc. **Modernized swimming** (D08M foundation and D08O polish both Done): shallow-water
**Space** uses ordinary land jumps with SWIMMING MODERN (D08AC), including
normal running jumps onto platforms. SWIMMING ORIGINAL retains the older
wade jump and special ledge assistance.
**Deep-water entry (D08AE, accepted):** jumping or running into deep
water now hands control to the original water-entry response near the surface,
while shallow-water jumps retain their land behavior. Swimming controls and
speeds are unchanged.
On the surface of deep water, face the camera: **W/S** swim forward/back,
**A/D** strafe (camera-relative), **Ctrl** dives for as long as you hold it
(let go and Duke stops, unless W/A/S/D is held - D08O4). Underwater, **W/A/S/D**
swim where the camera looks, **Space** swims up, **Ctrl** swims down, and
Duke surfaces automatically when he reaches the top.
**Walk and run in water (D08AA):** Duke runs, or walks with
**Shift** held, by the same rule as on land (ALWAYS RUN and Caps Lock) everywhere: in shallow and waist-deep water,
on the surface and underwater, at the same two speeds as on dry ground and in
every direction (sideways and backward strokes included). Underwater, Space
and Ctrl keep their own up/down speed. Like on land, walking stops at the edge
of a drop such as a pool rim; run or jump to go over it. **SWIMMING ORIGINAL**
(D08AB, below) brings back the original water speeds and wade jumps. Leave deep water with
**E** / mantle — Space never hops you out at a ledge. E puts the weapon away
to climb; if there is no ledge to climb, Duke draws it again by himself
(D08O3). Water/oxygen stay with the original game.
Details: [documentation/55-swim-controls-research.md](documentation/55-swim-controls-research.md).
Underwater air remains automatic; there is no scuba item and none will be added.
**Shooting while swimming (D08O1, Modernized):** hold **left mouse** while
you swim. On the surface and underwater Duke keeps swimming (W/A/S/D, Space,
Ctrl) while he fires, and shots go to the crosshair like on land. The original
game stopped Duke underwater whenever fire was held; Vanilla still does.
Underwater Duke keeps facing the crosshair, with a small lean toward the side
he swims to, whether he fires or not (D09E3).
While he swims and fires underwater, Duke raises his arms and weapon toward
the crosshair (D08O2A) while his body, head and legs keep the swim stroke.
Number keys, **'** / **;** and the mouse wheel switch weapons in the water too,
but only between the weapons the original allows there (Desert Eagle,
Combat Shotgun, Gatling Gun / Laser Gatling, Buffalo Rifle, Crossbow and Pipe
Bomb); the others (Boot, knife, axe, RPG, Energy Weapon, Flamethrower,
Freezer, Dynamite, Holy Hand Grenade) are skipped. With the weapon holstered,
**left-click draws it on the surface and underwater, as on land; keep holding
to fire** (D08O5). A quick click only draws. If the holstered weapon is one
the water does not allow, the game's own water substitute is drawn (for
example the Crossbow); with none available, fire does nothing. Swimming
strokes keep going while the weapon comes out. Vanilla keeps the original
(holstered fire does nothing in water). First person stays active in the water (D11E).

**Modernized jetpack**: **J** immediately starts flight. From the ground it
gives a short automatic lift, then hovers. Crouching (**C** or a held
**Ctrl**), Duke stands up into the same lift and hover: the **C** crouch ends,
and a **Ctrl** still held from the crouch does not descend until you release it
and press it again. Where there is no room to stand, **J** does nothing and Duke
stays crouched. During a jump or fall it arrests
vertical movement and holds the activation height, without the ground boost.
**Space** climbs further. A quick J-off/J-on can restart flight while the pack is still
closing. In the air the **mouse** turns Duke and the
camera together (so do **Left** / **Right**), **W/A/S/D** (or **Up** / **Down**) fly relative to the camera at the
walking or running pace with a short start and stop. **Shift** reverses the
current walk/run choice, as on land (ALWAYS RUN and **Caps Lock** included). Active
steroids boost horizontal flight by the same proportion as land movement.
Releasing every key **hovers** perfectly still, **Ctrl** descends as fast as
**Space** climbs, to a low hover at ground level. The sound and flames stay on;
**Space** climbs again without restarting the pack, and
**J** switches the pack off for a controlled fall with the camera still live.
Duke's height stays where **Space** or **Ctrl** left it: flying, turning,
looking up or down and hovering do not change it (D08Q6; there is no hover
bob). Descent checks the surface
beneath Duke: leaving a platform lets **Ctrl** continue down to lower ground,
and releasing it holds the new height. Flight adjusts vertically along rising
floors, descending ceilings and small steps where Duke fits. EDuke32
follows a contacted slope during ordinary WASD flight; holding **Space** or
**Ctrl** is not required. Following ends when the surface ends. Holding **Space**
at a ceiling or the outdoor height limit settles against the boundary instead
of repeatedly bumping it. Walls and gaps with insufficient clearance still
block travel. Classic shares the clearance handling while retaining its
original thrust and landing behavior.
**Water** (EDUKE32 style, D08Q10): **J** also starts the jetpack while
swimming on the surface or underwater. On the surface he lifts off exactly
like a ground start, to the same height above the water. Underwater, as in
EDuke32, he stays exactly where he is and then flies freely: **Space** up (and
out), **Ctrl** down, **W/A/S/D** around; he breathes bubbles as when swimming,
and the pack trails more as it thrusts. He is still holding his breath: the
air meter keeps running down (and drowning hurts) until his head is out of the
water. Breaking the surface plays the same splash and gasp as surfacing while
swimming. While the pack is on, the water surface is a floor from above, so he
cannot fly back in: **Ctrl** stops just above it and Duke hovers there, and
flying over the water never sinks him back in. **J** off over water drops him
in to swim as before; **J** off or running out of fuel under water goes
straight back to swimming where he is, without a splash. Classic keeps the
original rule: no jetpack in water.
Fuel drains while flying and while hovering; when it runs
out Duke falls the same way. The ground controls return the moment he lands.
With view aiming enabled, aim with the mouse and fire the equipped weapon with
**LMB** during flight in either scheme. The enabled crosshair stays visible;
**I** still toggles it. Switch weapons in flight as on the ground: **1-0**,
the **wheel**, **semicolon/apostrophe** and **X** (D08Q5), with the normal
draw while Duke keeps flying; wait for an attack or draw to finish before the
next switch. Gadget keys other than **J** and the quick kick still wait for
the ground. Dynamite thrown close below Duke knocks him out of flight with its
blast (the original reaction). Flight retains your selected first- or third-person
view, including takeoff, switching the pack off and landing.
Switches, levers and locks are used on foot: **E** in flight does nothing, as
in the original (a use in flight is held for after the first release).
Details: [documentation/57-jetpack-controls.md](documentation/57-jetpack-controls.md).
In Modernized, a jetpack left unavailable by interrupted deployment and Continue
now recovers when normal captured ground play resumes, including affected saves.
This restores selection/J without refilling fuel or granting a missing pack.


**Two jetpack styles** (Modernized, D08Q16): **OPTIONS > GAMEPLAY > CUSTOMIZE STYLE > JETPACK**,
applied as soon as you confirm, in flight too:

- **EDUKE32** (the default) is the flight described above: **J** flies at once,
  letting go hovers, and a full pack lasts 61 seconds, hover included. Pausing
  uses no fuel, the HUD percentage shows the share left, and god mode keeps it
  full. Running out switches the pack off. The challenge stages have unlimited
  ammo, but the jetpack uses fuel there too.
- **CLASSIC** is Time to Kill's original flight with the modern camera, mouse
  and **W/A/S/D**: **J** only gets the pack ready, **Space** boosts, and gravity
  pulls Duke down whenever he is not thrusting. **Shift** toggles the original
  hover; **Ctrl** does not descend. Fuel, lift and cut-out are the original's,
  and there is no flight in water.

**JETPACK FALL** (D08AH2) sets what happens when an EDUKE32 pack goes off in the
air, by **J** or an empty tank. **STEER** (the default) keeps your speed and
**W/A/S/D** steer the fall, as in EDuke32; with no key held Duke slows down.
**J** again picks the flight up at that speed. **DROP** falls straight down.
CLASSIC always falls the original way.

Changing to CLASSIC in the air lets Duke fall until you boost; under water he
swims. Changing to EDUKE32 in the air holds his height. The former MODERN style
is now EDUKE32. From the launcher (saved):

```
python3 recomp/tools/local/run.py --jetpack classic
python3 recomp/tools/local/run.py --jetpack eduke32
```

Vanilla is unaffected by this choice.
For a fully original camera in Modernized, select **7 Camera** in settings and
choose `original`. That menu also edits sensitivity (degrees per mouse count,
0.01–2; default 0.12) and vertical inversion. Vanilla always uses its original camera.

For example, save preferences without launching:

```sh
python3 recomp/tools/local/run.py --camera independent --mouse-sensitivity 0.12 --invert-y off --show-settings
```

The wall-facing clearance check now follows your requested WASD direction, and
mouse orbit remains active during the two verified wall-bump animations. The
final view update also retains mouse yaw/pitch when a wall pushes the camera
to one side. Original close-camera body fading remains.
Walls, slopes, steps, tight camera spaces and progression still need playtesting
with these controls. Release capture and use arrows when a state falls back to
the original game.

**Weapon aiming preview (D07):** select **8 Weapon aiming** in settings.
The original red dot indicates autoaim targeting; it is not a laser sight.
`view` aims supported shots from the physical muzzle toward the view target;
it defaults to unassisted aiming. At close contact the shot origin retracts
when needed to avoid aiming backwards from an overlapping muzzle; original cover
and damage rules still apply. `original` restores the original
weapon path, including the in-game auto-aim setting, and hides the modern
crosshair; Duke still turns to face where the camera looks, so the original
shot and auto-aim go that way. Selecting original camera also retains original body/gun presentation.
With `view` aiming, right mouse is **Grab** (see pushing objects below), not
aim: view aiming already aims where you look. Select `original` weapon aiming or
original camera to get the original right-mouse precision aim back; then **Alt**
grabs. The precision-aim action (`original_aim`) is unbound by default and can be
bound to another input. Vanilla retains right-mouse precision aim.
**9 Aiming display / assistance** configures three independent settings:
`eduke32`, `hitscan` (the default), `off` or `original-lock` assistance,
crosshair on/off, and red dot on/off. `eduke32` and `hitscan` are EDuke32's auto aim described under
[Auto aim](#auto-aim-d10h3). `original-lock` uses an existing game target
within six degrees of view center, with separate camera and muzzle visibility
checks, and turns the original game's auto aim on for its target acquisition.
Unsupported weapons retain original aiming. The crosshair marks view center;
assistance can correct within its cone. The red dot remains the original
game's marker. Hiding either marker does not change assistance, autoaim target
acquisition or damage.

**Red dot off by default in Modernized (D07D):** Modernized shows only the
modern crosshair; the original red autoaim dot is hidden in third and first
person, while holding precision aim, and on every map and state where the game
draws it. Profiles saved before this change are switched to red dot off once
(with a backup and a notice); after that, your own choice is kept. Turn the dot
back on with `--red-dot on` or settings item 9. `original` weapon aiming hides
the modern crosshair, so with `original` aiming turn the red dot on if you want
a marker. Vanilla always shows the original red dot.

Vanilla always retains original aiming. Save without launching with:

```sh
python3 recomp/tools/local/run.py --weapon-aim original --show-settings
```

For assisted view aiming with the crosshair (the red dot is already off by default):

```sh
python3 recomp/tools/local/run.py --weapon-aim view --aim-assist original-lock --crosshair on --show-settings
```

For original weapon aiming with the original red dot as the marker:

```sh
python3 recomp/tools/local/run.py --weapon-aim original --red-dot on --show-settings
```

`--aim-assist original-lock` is **AUTO AIM ORIGINAL** in OPTIONS > ADVANCED >
COMBAT; it also turns the original game's auto aim on. The red dot can also
show the native aim point without a target lock. Modernized plays with **AUTO
AIM HITSCAN** by default (`--aim-assist hitscan`), so add
`--aim-assist original-lock` to the last command for the original auto aim.

These commands save preferences without launching. Old profiles are backed up
and migrated automatically, preserving custom bindings; use `--show-bindings`
to inspect them. See [the follow-up controls and aiming notes](documentation/24-d07-controls-and-aim-options.md).


The crosshair describes the intended view target, not a confirmed hit. Shots
start at the muzzle, so nearby cover can intercept them even when the camera
sees the target. The adapter checks for a muzzle protruding through cover.
Original pellet spread, projectile travel, gravity, bounce and damage rules
remain. No target leading or gravity compensation is added.

**Point-blank shots (Modernized, third person, D10G1).** The gun is lower
than the camera, so when Duke stands close to a wall the crosshair point is
well above the muzzle. Instead of climbing steeply toward that point, a round
fired at a wall or prop within about 500 units leaves close to your view
direction and strikes a little below the crosshair, blending in smoothly with
distance, and never more than 35 degrees off the view. To tune the height for
the session, open the backtick console and type `pointblank <lift> [max]`:
lift 0 strikes at gun height, 1 aims at the crosshair (default 0.35); max is
the largest angle off the view, 5 to 45 degrees (default 35).
`pointblank default` restores both. Shots at an enemy under the crosshair, assisted shots, throws,
first person, `original` aiming and Vanilla are unchanged.

**Shots follow the view on screen (Modernized, D10G3).** At FRAME RATE 60 or
higher (the extra pictures; before D23AG, 120 or higher) the picture you see is newer than the game's own camera, so a shot now
leaves from the view you are looking at, turning or strafing, instead of the
camera one game update older. At ORIGINAL 30 nothing changes. To compare, open the
backtick console and type `shotview off` (session only); `shotview on` or
`shotview default` turns it back on.

**Shoot what you see (Modernized, D10G4).** At FRAME RATE 120 or higher the
picture shows enemies a moment (about 0.09 s) behind where they really are.
A shot now tests the crosshair against each enemy where the picture drew it,
and the round then flies at that same spot on the enemy where it stands now,
so a running enemy under the crosshair is hit instead of the wall behind it.
Walls and cover still stop rounds as before, and the weapon's own firing
delay is unchanged. At ORIGINAL 30 nothing changes. To compare, open the backtick
console and type `shootseen off` (session only); `shootseen on` or
`shootseen default` turns it back on.

**The energy beam leaves the gun (Modernized, D49).** At FRAME RATE 60 or
higher (the extra pictures; before D23AG, 120 or higher), in first person, the energy weapon's beam is drawn from the gun toward
the crosshair while you turn or move, instead of trailing where you pointed a
moment earlier. Only the picture changes: what the beam hits is the same.
The glow and sparks where it strikes a wall appear at the end of the beam
you see (D49A), and the puffs where your bullets hit a wall appear under the
crosshair, then settle where the rounds really struck. At ORIGINAL 30, in third
person and in Vanilla nothing changes. To compare, open the backtick console
and type `beamfollow off` (session only); `beamfollow on` or `beamfollow
default` turns it back on.

**The energy beam ripples smoothly (Modernized, D49C).** At FRAME RATE 60 or
higher (the extra pictures; before D23AG, 120 or higher) the beam's ripple moves on every frame shown, not only about 30 times
a second, in first and third person. Its green and white stripes still flicker
at the original rate. To compare, type `beamanim off` in the backtick console
(session only); `beamanim on` or `beamanim default` turns it back on.

**Laser Gatling bolts fly straight from the barrel (Modernized, D49F).** In
first person the Laser Gatling's bolts now start at the tip of the barrel you
see and fly one straight line to the crosshair, and the gun is turned in a
little so its barrel points where the bolts go. The regular Gatling Gun is
held in the same turned-in position. Before, a bolt left the barrel
along one line and then bent onto the line to the crosshair. Bolts still land
on the crosshair. When the barrel would be in a wall, below a floor you are
looking down at, or far off to the side of a very close target, the bolt
starts a little nearer your eye instead, so it still lands where you aim. The
regular Gatling Gun's rounds, third person and Vanilla are unchanged. To
compare, open the backtick console and type `boltlaunch off` (session only,
also restores the old pose of both Gatlings); `boltlaunch on` or `boltlaunch
default` turns it back on.

**Rounds that leave on an enemy land (Modernized, D10H2).** The crosshair now
asks the same question as the round itself: it is "on" an enemy only where
the enemy's body is, not the slightly wider outline the game uses for other
checks. A round aimed at an enemy also follows it through the enemy's own
step in the same game update, so it goes through the spot the crosshair met.
Speed, spread, damage and cover are the weapon's own. To compare, open the
backtick console and type `roundfollow off` (session only); `roundfollow on`
or `roundfollow default` turns it back on.

First-map checks now cover the pistol, shotgun, rifle, Gatling, RPG, freezer,
crossbow, knife/axe, pipe bomb, grenade, dynamite, flamethrower and energy weapon.
RPG flight and explosions follow pitched view aim. Throws keep their original
charge, speed, gravity and fuse. The **energy weapon** (key 7) locks onto the
enemy under the crosshair and damages it, within its original reach (about
6000 units); a beam that misses does no damage, as in the original without a
lock. The upgraded Energy Weapon also zaps up to two more enemies within 45
degrees of your view, as the original upgrade does (D22D). Optional
assistance still requires visibility. Upgraded
variants have private dispatch-fixture coverage. Natural campaign acquisition,
other eras and your aiming feel still need playtesting. The crosshair disappears
when holstered, released or outside supported states/maps.
See [weapon coverage and remaining checks](documentation/21-modern-weapon-aiming.md).

In Modernized, **arrows**, **X** (confirm/fire), **Z** (menu back/quick-turn),
**Scroll Lock** (draw/holster; shows centered `WEAPON LOWERED` / `WEAPON RAISED`),
**Enter** (use selected inventory gadget) and **Right Shift** (inventory) always
remain available. Menu Circle still accepts **C** when uncaptured. Use Right Shift to close inventory. These fixed keys keep menus
operable after rebinding. Vanilla keeps the different original keys below. Escape pauses.

#### Menu keys (Modernized)

In Modernized the menu prompts show the keys that do each action (D19F):
Up / Down for SELECT, Left / Right for CHANGE, Enter for CONFIRM, Escape
for CANCEL, RETURN and RESUME, V for DEFAULT and C where a screen shows
Circle. **OPTIONS > CONTROLS > PROMPT ICONS** is **AUTOMATIC** by default:
the prompts follow the device you used last and switch at once, the PC keys
after a key, click or mouse move, the PlayStation buttons after a PlayStation
pad press and A / B / X / Y with the D-pad after an Xbox (or other) pad
press. The title reads PRESS ENTER while you are on the keyboard. KEYBOARD,
PLAYSTATION and XBOX fix one set; `run.py --prompt-icons
automatic|keyboard|playstation|xbox` saves the same choice. Vanilla keeps
the PS1 buttons. The keyboard works the same way on every menu screen:

| Key | In the menus |
| --- | --- |
| **Arrow keys** | Move the highlight (the mouse wheel scrolls the pages that have a scroll bar) |
| **Enter** | Confirm (Cross). On PRESS START it opens the menu |
| **Escape** or **Backspace** | Back one level / cancel (Triangle) |
| **X** / **C** / **Z** / **V** | Cross / Circle / Triangle / Square, for the buttons the screen shows |

Arrow navigation feels like EDuke32's menus (D19AJ). Every tap moves the
highlight at once, however fast you tap. Holding an arrow key repeats the
move at your system's key repeat rate, as EDuke32 does: on a stock desktop
one step, a pause of half a second, then about 33 steps a second. Holding a
controller's D-pad repeats the way EDuke32 repeats a pad: half a second, then
a step every 60 ms. Each step plays its own move sound the moment it happens,
so fast moves stack into a rattle instead of waiting on the last thud. Every
tap counts once, also when the title menu is being redrawn as an attract demo
scene changes behind it.

**The mouse in the menus (Modernized, D19Z).** Every Modernized menu also
works with the mouse alone, from the intro to play:

- **Point** at a row to highlight it, as the arrow keys would. Resting the
  hand on the mouse does nothing: the highlight follows only a real move, and
  a key or controller press takes the highlight back. Pointing is silent,
  as in EDuke32's menus: only arrow keys and controller moves play the move
  sound; clicks, slider changes and back keep their sounds (D19Z10).
- **Left click** a row to choose it. On a settings page a click changes that
  row's value (the next choice), as Right does; click **CONFIRM** to apply
  and save the page, or **CANCEL** to leave it unchanged, as Enter and Escape
  do. On TWO PLAYER OPTIONS a click changes the row's value; on character
  select it changes player 1's character.
- **Drag** a slider's bar or knob (sound volumes, mouse sensitivity, field of
  view, camera distance), or click a point on it. **Drag** a scroll bar's
  thumb, click its groove, or click or hold its arrows.
- **The wheel** does one thing at a time. On a page with a scroll bar it
  scrolls the list a row a notch. The highlight stays on its row while that is
  in view, and moves to the row under the pointer once the wheel rests; also
  over a slider: the wheel never changes a value. On short pages
  with no scroll bar it does nothing.
- **Click a prompt** at the bottom of the screen to do what its key does:
  CONFIRM, CANCEL / RETURN / RESUME, CHANGE and DEFAULT. A prompt lights up
  under the pointer.
- **Right click** is Back, as Escape.
- **LOAD GAME and SAVE GAME** show **DELETE** under a used slot's details while
  you use the mouse; it asks DELETE SAVED GAME: with NO first, as the Delete key.
- **KEY BINDINGS:** click an action, then press the new key, or click
  anywhere except CANCEL to bind that mouse button. Clicking **CANCEL** leaves
  the old key.
- A click on the intro or PRESS START is Enter. No cursor shows over the
  intro movies and the loading screen before PRESS ENTER (D19Z5). The game
  over screen that MAIN MENU and QUIT TO MENU pass through (the artwork with
  CONTINUE) shows the cursor; CONTINUE lights blue under it, and Enter or a
  click on it continues (D19Z12).
- **The menu cursor (D19Z3)** is the game's own red dart, drawn in the
  menu's pixels instead of the system arrow; its point is where a click
  lands. It brightens over anything you can point at or click and darkens
  while the left button is held. It appears when you move the mouse and hides
  after a key or controller press (move the mouse again to bring it back),
  while KEY BINDINGS waits for a key, and in play. The backtick console
  shows it too (drag to select, right click to paste), and so does play
  waiting for a click after you switch back to the window. Level loading
  screens, the F7 savestate menu and other keyboard-only screens show no
  cursor (D19Z6). The system arrow shows only over an unfocused window, and
  in Vanilla as before.

- **The menus at the display rate (D19Z8).** With the OpenGL renderer and a
  FRAME RATE above 60, the menu pages are drawn on every screen refresh, so
  the highlight follows the cursor and the arrow keys on the next refresh
  (180 times a second on a 180 Hz display) while the game behind keeps its
  own pace. The software renderer and FRAME RATE 60 show them as before.

A click acts when you let go over the same row or prompt it was pressed on,
so it never acts on the page it opens, and nothing of it reaches play after
RESUME. Vanilla keeps the original menus and ignores the mouse there.

- **Title main menu:** NEW GAME, MULTIPLAYER, LOAD GAME, OPTIONS, CREDITS and QUIT
  GAME, in the original's look over the title's vistas (the attract demo in
  Vanilla). Arrows (or the
  pointer) choose (hold to repeat), Enter confirms. The version you are playing
  is in the lower right corner. NEW GAME opens SELECT AN
  EPISODE: THE OLD WEST, MEDIEVAL or ANCIENT ROME, all open from the start.
  Each begins at its present-day level (TIME TO KILL, OBEY OR DIE, PIG
  FACTORY) and the campaign carries on from there. Then CHOOSE DIFFICULTY
  LEVEL: Enter starts the game, Escape returns to the episode list.
  MULTIPLAYER opens a page with one mode today, TWO PLAYER, which opens TWO
  PLAYER OPTIONS (Left/Right change level, time, kills and split), then CHOOSE
  CHARACTER: each controller chooses and confirms its own character. Once
  both are confirmed, either controller confirms START. Triangle cancels that
  controller's choice or goes back a page. Keyboard menu input belongs to
  player 1. LOAD GAME lists your
  savestates (below). QUIT GAME asks QUIT GAME? (NO highlighted) and
  closes the program. Left alone on the main menu, the game goes back to
  PRESS START after about five minutes, as the original does.
- **Pause menu (Escape or the gamepad's Start in game):** a list under the level name: RESUME,
  MISSION BRIEFING (the original story and goals), OPTIONS, SAVE GAME,
  LOAD GAME, RESTART LEVEL, MAIN MENU and QUIT GAME. Arrows (or the pointer) choose, Enter
  confirms, Escape resumes. On a gamepad, Start resumes from any row of
  this list (on its other pages Start still confirms, and Triangle / Y goes back). RESTART LEVEL, MAIN MENU and QUIT GAME ask
  YES / NO first (NO is highlighted). QUIT GAME closes the program, keeping
  your confirmed settings, the same as closing the window. Challenge stages
  have no RESTART LEVEL; SAVE GAME and LOAD GAME are there in one-player
  games, as LOAD is in the original.
- **SAVE GAME** (pause menu) is LOAD GAME's page with every slot open: an
  empty slot (NEW SAVE beside the list) saves at once; a used one asks
  OVERWRITE THIS SAVE? with NO highlighted. The page then says SAVED TO SLOT
  NN, or THE GAME COULD NOT BE SAVED (the slot keeps what it had). The
  picture is the game as it was when you paused, not the menu. Loading such
  a save puts you straight back into play through LOAD GAME, quickload or F7,
  including older saves without resume metadata.
- **Death:** when Duke dies the game stays on the death scene, as in Duke 3D:
  no menu opens. The line at the top reads PRESS E TO OPEN MENU (it names
  whatever key USE / MANTLE is bound to); after a gamepad press it reads
  PRESS START TO OPEN MENU, on any pad, and switches back when you use the
  keyboard or mouse. In first person the view is Duke
  3D's: it drops with Duke to near the floor, levels out, tilts to a random
  angle and turns toward whoever killed him; none of Duke is shown. In third
  person the original death animation and camera play. Mouse look is off
  while dead. The music keeps playing. On the death scene:
  - **E (USE)**, or **Start** or the pad's USE button on a gamepad, opens the death menu: CONTINUE, LOAD GAME, RESTART LEVEL,
    QUIT TO MENU and QUIT GAME (challenge stages: REPLAY LEVEL, GIVE UP and
    QUIT GAME). **Escape** on that menu closes it and returns to the death
    scene; Duke stays dead. On a challenge stage the menu opens over the
    running level (the view keeps following the killer) and the stage's
    clock stops while Duke is dead, so it never runs out under the death
    scene (D20L4); a stage whose time runs out still stops on its last frame.
  - **Escape** opens the normal pause menu (RESUME returns to the death scene;
    SAVE GAME is not offered while Duke is dead).
  - The console (`` ` ``) opens and closes without changing anything.
  - Typing `dnkroz` (or `dncornholio`) brings Duke back up where he fell,
    with full health and GOD MODE: ON, as in Duke 3D. Other cheats say
    Cheat unavailable - Duke is dead.
  Continues are unlimited: there is no continues count and no game over for
  running out. CONTINUE (and REPLAY LEVEL) act at once, with no CONFIRM
  CONTINUE, and bring Duke back at the last checkpoint, as before. QUIT TO MENU asks QUIT TO MENU?
  and gives up through the game over screen to the title menu; QUIT GAME
  closes the program. The others ask YES / NO with NO highlighted, and
  Escape cancels a prompt. Vanilla (`run.py --vanilla`) keeps the original
  death screen and continues.
- **Level title:** when a level starts (a new level, the next level after the
  statistics screen, RESTART LEVEL or loading a save, but not CONTINUE after
  a death), its name shows in red just under the crosshair, as in Duke 3D, for about three seconds, fading out by itself. Play is never
  interrupted; pausing hides it and holds its time.
- **Level stats** (OPTIONS > DISPLAY > LEVEL STATS, on by default): three
  small lines in the bottom-left corner during play, as EDuke32 shows them:
  `T:` the level time (minutes:seconds.hundredths), `K:` enemies killed out
  of the level's total, `S:` secrets found out of the level's secrets. The
  letters are red and the numbers a light gold; a count you have completed
  (all enemies, all secrets, or a level with none) turns red. They sit just
  above the health box, follow 4:3 and widescreen and the HUD size, and drop
  to the bottom edge when STATUS BARS is HIDDEN. They match the statistics
  screen: the time is the level's own timer (it stops while Duke is dead,
  and loading a savestate rewinds it), and the kill total grows when the game
  sends reinforcements (killing a dancer or other innocent calls four, and
  some levels send them by script), as EDuke32's does. Pausing, menus and the
  statistics screen hide them. In Modernized the air box (under water or
  while Duke gets his breath back) is drawn on the right, at the top of the
  stack of countdowns above the ammo box, so it never sits under the level
  stats. It appears in place, like the other boxes. In Modernized the ammo
  box shows a picture of the current weapon's own ammunition instead of the
  same cartridge belt for every weapon (the Gatling gun keeps its belt, which
  steps one round per shot; once upgraded to the Laser Gatling it shows a
  red laser energy cell instead). With the Boot selected (key 1, no gun in
  hand) the box shows a boot print. Some of them move: the crossbow's bolts leave the
  stack one by one (fewer than three left shows what is left, then an empty
  box), the Desert Eagle's magazine follows its 22-round clip and is swapped
  for a full one when Duke reloads, the energy weapon's atom tumbles and
  flares on each shot, a surge runs along the Laser Gatling's cell on each shot and the freezer charge flashes icy bright. Vanilla
  keeps the original belt. **PERFORMANCE STATS** on the same page shows or hides the
  frame rate statistics block at the top left: it is the same block as the
  console's `fps` command, and the two stay in step (typing `fps` changes the
  setting, which is saved). Both apply as soon as you confirm. The launcher
  accepts `--level-stats on|off` and `--fps on|off` (saved); terminal
  `--settings` uses **V Level stats** and **Y FPS display**. Vanilla shows
  neither by default (the console `fps` command still works there for the
  session).
- **LEVEL SELECT** is in the title, pause and death menus only after the
  `dnlevels` cheat (see Typed debugging cheats), and never saved.
- **LOAD GAME** (title, pause and death menus) lists the 12 savestate slots
  (the same slots as F7) with the level name, opening on slot 01.
  The chosen slot's picture, era and save time (in the console's steel
  lettering) are shown beside the list.
  Enter asks LOAD THIS GAME?; Enter again loads it, Escape goes back.
  Empty slots and saves from another build are grayed and cannot be chosen.
  Slots saved before level names were recorded read SAVED GAME. Memory card
  saves are no longer offered here in Modernized; Vanilla
  (`run.py --vanilla`) keeps the original memory card LOAD GAME.
- **Statistics screen** (after each level, one player): over the finished
  level (D20L, see the time slip above), with the level name in title red,
  the same lettering as the name shown when a level starts (the pause and
  briefing pages, the main menu and PRESS START use it for their titles too),
  then DIFFICULTY, then ENEMIES KILLED,
  TIME TAKEN, BEST TIME, SECRETS FOUND, MISSION ITEMS
  (found or used, on levels that have them), CHALLENGE FOUND and HEALTH /
  ARMOR (COMPLETED or FAILED after a challenge stage). BEST TIME is your
  fastest finish of that level on that difficulty; a faster one reads NEW
  BEST! and is kept in `ttk-best-times.txt` beside your savestates (never on
  the memory card). Loading a savestate onto this screen shows the stored
  best without recording again. After a short wait (2 s over the level;
  about a second on the black screen) a list appears under the lines: CONTINUE goes on to the next level,
  SAVE GAME opens SAVE GAME (a savestate slot, not the memory card). Up /
  Down (or the pointer) choose, Enter (X) confirms; V is a shortcut for
  SAVE GAME. A save there returns to
  the statistics screen, which says SAVED TO SLOT NN for three seconds; Escape on SAVE GAME also returns.
  Such a save shows the level's last picture and LEVEL COMPLETE on LOAD GAME,
  and loading it opens the statistics screen again, ready to continue. SAVE
  is not offered before the final ending (CONTINUE only). Modernized never
  writes a game save to the memory card; Vanilla keeps the original card SAVE.
- **Deleting a save:** on LOAD GAME or SAVE GAME, press Delete on a used slot.
  DELETE SAVED GAME: asks with the slot's name in steel lettering (NO highlighted); YES removes
  that save (and its picture) and the slot reads EMPTY, with DELETED SLOT NN
  below the list. If the files cannot be removed the slot is kept and the page
  says SLOT NN COULD NOT BE DELETED. Saves from another build (grayed on LOAD
  GAME) can be deleted this way. Delete does nothing on an empty slot, and
  never touches memory cards.
- **Startup:** the memory card check runs at full speed, so the title follows
  the intro movies after a short black moment.
  Modernized no longer shows the PlayStation memory card checks
  (CHECKING MEMORY CARD, CHECKING SAVE GAME FILE, or the no card / not
  formatted message). The card is still read in the background, so the game
  settings kept on it (gore, status bars, game speed) still load. Vanilla
  shows the original checks.
- **Escape never quits.** Inside sub-screens and prompts Escape goes back one
  level. Escape on the main menu does nothing (QUIT GAME is on the main menu
  list). On PRESS START, Escape opens the main menu as Enter does, so pressing
  Escape repeatedly from launch skips the movies and the copyright screen and
  stops on the main menu (D18F).
- These lists free the mouse and work the same with modern controls captured,
  released for a menu or set to the original camera. Gameplay recaptures the
  mouse after RESUME or CONTINUE.
- **CONFIGURE CONTROLLER** assigns whichever pad button you press to the
  highlighted action. There, Escape and Enter both mean Start ("PRESS START TO
  CONTINUE"), which opens its CONFIRM / CANCEL prompt; then Enter confirms and
  Escape cancels. Z, X, C and V still assign Triangle, Cross, Circle and Square.
- **V** is Square, for example SAVE on the statistics screen (a shortcut for
  SAVE GAME in Modernized, the memory card in Vanilla).
- During gameplay Escape still pauses, Enter still uses the selected gadget
  and Backspace does nothing. Escape and Enter still skip the intro movies.
  The F7 savestate menu and the console keep their own keys.
- Vanilla keeps the original keyboard layout.

**KEY BINDINGS > CROUCH TOGGLE** (C by default) toggles the crouch stance:
press once to stay crouched after releasing the key, then press again to stand
when there is room. **CROUCH** (Left Ctrl) remains momentary: hold to crouch,
release to stand. Pressing Ctrl while C has crouch toggled on takes over the
stance: the toggle clears, Duke stays crouched while Ctrl is held, and releasing
Ctrl stands him up when there is room. **Space** cancels
C's crouch toggle and stands Duke up without jumping. Release Space and press
again to jump; this follows the configured JUMP binding.

CROUCH TOGGLE remains set across pause/focus changes. Loading, death, rebinding,
switching away from Modern controls or entering swimming, jetpack or unsupported
traversal clears it. C does not toggle underwater/jetpack descent; Ctrl retains
its existing dive/descent action. A custom C mapping is preserved during profile
migration; CROUCH TOGGLE then starts unbound.

#### In-game OPTIONS (Modernized)

OPTIONS, on the title menu and in the pause menu, lists five screens, all in
the original's style:

- **SOUND**: MASTER VOLUME, SOUND EFFECTS, MUSIC and SPEECH volume sliders, plus
  stereo / mono SOUND MODE and **DUKE TALK** (Modernized, D53B, like EDuke32's):
  OFF and Duke says nothing (his lines play silently, so nothing else in the
  game changes); SPEECH then shows MUTED in gray and keeps its value for
  when you turn him back on. Launcher:
  `--duke-talk on|off` (saved).
  **STREAMER MODE** (Modernized, D76, off by default) is for recording and
  streaming: the INTRO has a licensed song, and with this on a song that
  may be shared plays in its place, "F Standard Stoner Metal Track" by
  soundfinder7. The INTRO then goes black before the song's card and ends with
  the new song. The first INTRO plays before the menu is reached: skip it with Enter, then turn this on. Launcher:
  `--streamer-mode on|off` (saved).
  Left/Right changes the highlighted value; CONFIRM
  applies and saves the page, CANCEL discards edits, and DEFAULTS resets the
  draft to full volume and stereo. Confirmed settings survive game loads.
  MASTER VOLUME uses the existing host volume, including its numpad shortcuts.
  Modernized keeps level music playing under speech, with independent MUSIC
  and SPEECH levels. Vanilla retains the original alternating playback.
  The challenge stages play their era's music from the start (Modernized):
  E1C1 and E3C1 Los Angeles, E1C2 the Old West, E2C1 and E2C2 the medieval
  track and E3C2 Rome. In the original they stay silent until Duke first
  speaks; Vanilla keeps that. E1C1, E1C2 and E3C2 also show the Los Angeles
  night sky above their walls, as the boss arenas do: E1C1 with the Los
  Angeles city skyline on the horizon (see LA HORIZON), E1C2 and E3C2 with
  a night mountain range. E2C1's hall and
  E2C2's two towers close with the stages' own wooden ceiling, and Duke
  wears the era's costume: the cowboy on E1C2, the knight on E2C1 and E2C2,
  the Roman on E3C2, in first person too (Modernized, Polymorph renderer;
  Classic and Vanilla keep the modern Duke).
  The last row, **SOUND TEST** (the speaker icon; D19AI), opens a list of every
  sound the current level (or the title) has loaded: ID, a NAME where one is
  known, length in SECS, VOL and FLAGS (L loops, 3 positional, X switched off
  in this level, listed dimmed). Up/Down select (the wheel scrolls), Left/Right
  jump a group, **Space** or Enter (or a click on a row) plays the sound at
  your SOUND EFFECTS and MASTER VOLUME levels, **V** stops it (a looping sound
  plays until stopped), **S** or a click on a column heading sorts by ID, NAME
  or SECS, Page Up/Page Down/Home/End move a page or to the ends, and Escape
  returns to SOUND. On a gamepad: Cross / A plays, Square / X stops, Circle / B
  sorts, Triangle / Y returns. Leaving the page stops its sound.
  The page has six sections, named in a row under the title (D19AI1):
  **LEVEL** (the list above), **MUSIC** (the game's five music tracks; they
  loop until stopped), **MOVIES** (the sound of the eight movies), **VOICE**
  (all 396 of Duke's lines, grouped by their disc file; NAME gives the one
  level that plays a line, or NO CALLER FOUND for lines no code plays),
  **RECOMP** (the recomp's own cues: night vision, the bio mask, the saloon
  piano, the belfry bell and the streamer mode song) and **OTHERS** (the sounds of every other level's bank, under each
  level's name). **Tab** (Shift+Tab back), the pad's R1 / L1 (RB / LB, R / L)
  or a click on a name changes the section. Music plays at your MUSIC level,
  Duke's lines at SPEECH, the movies at the movie player's own level, the
  rest at SOUND EFFECTS. Opened from the main menu, the page fades out the
  sounds of the level behind the title, and fades them back in when you
  leave it.
  Every sound plays at the pitch the game plays it at (D19AI2), including
  the ones the game always plays higher or lower than their bank's note
  (the hint names that pitch). OTHERS lists every sound on the disc that
  the current level does not play, even a shared sample that another level
  plays at another pitch. The hint says where a sound plays: ONLY HERE,
  ONLY THERE, IN n LEVELS or IN EVERY LEVEL. Holding Page Up or Page Down
  keeps paging.
- **CONTROLS**: **KEY BINDINGS** (below), mouse sensitivity
  (slider), invert mouse and **PROMPT ICONS** (AUTOMATIC, KEYBOARD,
  PLAYSTATION or XBOX buttons in the menu prompts, see Menu keys).
- **DISPLAY**: window (windowed / borderless / exclusive), resolution,
  widescreen, frame rate, renderer (Polymorph / Classic), draw distance, field of view,
  camera distance, **LEVEL STATS** and **PERFORMANCE STATS** (see Level stats below).
- **GAMEPLAY**: **play style** and **customize style** (see Play style), view, camera, camera distance, crosshair, gore, status bars,
  view bob and **weapon motion** (see Weapon motion above).
- **ADVANCED**: one list under headings. CAMERA AND AIM: camera, weapon aim, first-person legs.
  COMBAT: kick (third person: quick / original), weapon feel, **auto aim**.
  ITEMS: dynamite, steroids. GRAPHICS: backend (OpenGL / software), filter,
  geometry, textures, **LA horizon**.
  PERFORMANCE: CPU speed, CPU timing, power saver. ORIGINAL GAME: red dot.

**LA horizon** (**SKYLINE** by default) ends the Los Angeles night sky in a
city skyline: dark towers lit by scattered windows, red lights on roofs and
masts, and the HOLLYWOOD sign on its hill, once round the horizon. It shows
on TIME TO KILL, OBEY OR DIE, PIG FACTORY, MOLOCH THE GATEKEEPER and the
first challenge stage (E1C1). **ORIGINAL** shows the sky as the game draws
it. The change is immediate. The night mountains on E1C2, E3C2 and THE
REAPER's arena are not affected. Launcher: `run.py --la-horizon
skyline` or `original`; Vanilla always original.

**Auto aim** (**HITSCAN** by default, see [Auto aim](#auto-aim-d10h3)) gives
the Desert Eagle, Combat Shotgun, Buffalo Rifle and Gatling EDuke32's auto aim
(**EDUKE32**: every gun).
**ORIGINAL** lets the original game's target lock help your aim instead: with
view aiming it nudges a shot onto the enemy the game has locked when that
enemy is near the crosshair, and with original weapon aiming it is the
original auto aim. The red dot shows the native aim
point during supported aiming/firing poses. It works with auto aim off too;
it is not a permanently visible crosshair. **RED DOT ON hides the modern
crosshair**, including its hotkey, to avoid two markers. Turning RED DOT OFF
restores the previous crosshair preference. Auto aim remains independent.
In Legacy, draw the weapon with
Circle/B, then fire with Cross/A. **Gore** remains the original GAME SETTINGS option,
kept on the memory card as before. **Game speed** is not in the Modernized menus (D19AD):
it only changes how fast Duke's and the enemies' animations play (about 15% either way).
In the original that also moves Duke: at 100 he covers about a third more ground, below
50 barely less. Modernized movement has its own pace, so there it changed only the
animations; Modernized always plays at the original's default, 50. Vanilla keeps the original GAME SETTINGS slider, and the value saved on your
memory card is kept for it. **Status bars** offers **Full**, **Borderless** (the default) and **Hidden** in
Options > Gameplay. During Modernized gameplay, **-** steps Full -> Borderless
-> Hidden, and **= / +** steps back. Each press moves one level and stops at
an endpoint. Borderless retains the icons and numbers, removing their frames
and the black squares behind the icons;
Hidden retains the previous Off behavior. Crosshair and inventory browsing are
independent. The choice applies immediately and persists across saves, levels
and restarts. Menu changes still require Confirm; Cancel and Defaults work as
usual. These shortcuts do not act in menus, binding capture or the console.
On the challenge stages the countdown sits top left in the same style: the
challenge icon, then the time, lined up with the health box (Full: in their
boxes; Borderless: icon and digits; Hidden: no timer).

**LESS HUD** and **MORE HUD** can be rebound in Key Bindings, including to
keypad minus/plus or mouse buttons. The defaults use the number-row keys;
Shift is optional for plus. Vanilla keeps its original status-bar behavior.

The original CONTROLLER screen (PlayStation button layout) is not offered in
Modernized, and Modernized always plays on the default layout, because the
keyboard controls are built on it. A layout or auto aim setting you saved in
Vanilla stays on the memory card: Modernized saves keep it for Vanilla.

A dimmed row has no effect with the current settings; its description says
what it needs (for example shoulder and camera distance need camera
INDEPENDENT, resolution needs the OpenGL backend).

Up/Down choose (hold to repeat; the list scrolls), Left/Right change the value
(hold a slider to speed up), **Enter** confirms and keeps the changes,
**Escape** cancels them, **V** (Square, DEFAULT) restores the screen's
defaults. The line above the buttons describes the highlighted option.
These apply as soon as you confirm: mouse sensitivity, invert mouse, window,
widescreen, camera, view, shoulder, camera distance, weapon aim, crosshair,
auto aim, gore, status bars, red dot, jump, jump walls, landing,
swimming, jetpack, dynamite, view bob, renderer and draw distance. Frame rate applies at once too, from any launch rate (choosing ORIGINAL 30
returns to the original presentation); with the software renderer it says
**NEXT LAUNCH**, like backend, resolution, filter,
geometry, textures, CPU speed, CPU timing and steroids, which apply
the next time you start the game. A new widescreen shape also reshapes a plain
window (fullscreen and maximized windows show bars instead). Confirmed
settings are saved to your profile when the game closes, the same settings
`run.py` and `--settings` change. There is no profile choice here: Vanilla,
with the original menus, is `run.py --vanilla`.

**KEY BINDINGS** (CONTROLS) shows two icons: the keyboard and a gamepad,
drawn as the pad you have connected (the original PlayStation pad for a
PlayStation pad, a Switch Pro pad for a Switch Pro pad or Joy-Cons, an Xbox pad
for any other). The device you used last is picked when CONTROLS opens;
Left / Right picks the other, and Enter (or a click on an icon) opens its list.
The keyboard's list holds every
Modernized action in groups: MOVEMENT, WEAPONS, ITEMS, CAMERA and ORIGINAL
CONTROLS (the weapon keys are named after the first weapon of their group;
CROSSHAIR is the I key's action; USE ITEM shows ENTER, which always uses the
item; you can add a second key there, none by default). Highlight an action, press **Enter**, then press the new
key or mouse button:

- If another action had that key, the two swap; the line above the buttons
  says which action moved and to what.
- **Escape** cancels the change; **Backspace** leaves the action with no key.
- Keys outside the bindable set (Escape, Enter, Tab, the Up / Down arrows, F, the
  function keys and the other keys `run.py --bind` refuses) are refused;
  C can only be the holster's key.
- A change works straight away and is saved to your profile.
- **V** (DEFAULT) asks RESTORE DEFAULT KEYS? and puts every key back on YES.
- **Escape** returns to CONTROLS.

The **gamepad's list** has the same actions and groups, each showing the
connected pad's own button (the disc's Cross, Circle, Square and Triangle on a
PlayStation pad; A, B, X, Y on an Xbox pad; B, A, Y, X as printed on a Switch
Pro pad). One map serves every pad: buttons are kept by position, so the bottom
face button is the same binding on any pad. Movement stays on the left stick and
looking and turning on the right stick (shown, not changeable); a dash is an
action with no button. Highlight an action, press **Enter** (or Cross / A), then
press the new button: a button another action had swaps, as keys do; **Start**
or **Escape** cancels; **Backspace** leaves the action with no button (the
line under the list names Backspace only after a key press, since a pad has no
button for it). **V**
(DEFAULT) asks RESTORE DEFAULT BUTTONS? and puts back the map in the table
under *Modern single-player controller controls*. Start always pauses and is
never bound. Classic split-screen keeps the original controller controls.

`run.py --bind` and `--settings` (6 PC bindings) still set the same bindings
outside the game.

**Backtick (`)** opens a Quake-style drop-down developer console (TTK Medium
Italic font in both profiles, `>` prompt). Typed commands and their replies stay in the console scrollback (`help`, `help all`,
`fps`, `clear`, `quit` (or `exit`: ends the game at once, nothing is saved on the way out), `palfrom` (see Screen flashes), `earthquake` (see Earthquakes), `renderer` (see Renderer), `light` (see Dynamic lights), unknown-command errors). `fps` also toggles a compact
persistent statistics block in the top-left of the game view after you close the
console (F remains unbound for gameplay); in Modernized it is the same setting as
OPTIONS > DISPLAY > PERFORMANCE STATS and is saved. Escape or backtick closes the console.
The console keeps 512 lines: **PgUp / PgDn** or the **mouse wheel** scroll back
through them, **Ctrl+Home** jumps to the oldest and **End** to the newest. New
output scrolls back to the bottom. **Up / Down** recall the commands you typed
(newest first; Down past the newest clears the line), and `history` lists them. Holding Backspace or a character key repeats it, like a desktop text field. The numpad types too: with Num Lock on its digits and `.`, and `- + * /` always; with Num Lock off its 8 / 2 recall commands, 9 / 3 scroll, 7 / 1 are Home / End, 4 / 6 move the caret, 0 is Insert and `.` is Delete. Keypad Enter runs the line. Enter on an empty line (or one of only spaces) prints
the bare `>` prompt again, as in a Linux shell, so a few presses open space
between commands; blank lines run nothing and stay out of `history`. While scrolled up, `-- MORE BELOW: PGDN / END --`
shows above the prompt.

**Editing, copy and paste in the console.** The command line has a blinking
caret, and you type and delete where it is:

- **Left / Right** move the caret, **Ctrl+Left / Ctrl+Right** a word at a time;
  **Home / End** go to the start / end of the line (End also scrolls to the
  newest output). **Backspace** and **Delete** remove the character before /
  after the caret; **Ctrl+W** (or Ctrl+Backspace) the word before it, and
  **Ctrl+U** everything before it.
- **Select with the mouse** anywhere in the console, the scrollback or the
  command line: drag, **double-click** a word, **triple-click** a whole line,
  **Shift+click** to extend. Selecting copies at once: the text is on the
  clipboard as soon as you let go (`COPIED 34 CHARACTERS` shows briefly at the
  right). A click in the command line places the caret there.
- **Shift+Left / Shift+Right** (with Ctrl for words) and **Shift+Home / End**
  select in the command line; **Ctrl+A** selects the whole line. Typing,
  Backspace or Delete replace or remove a selection in the line.
- **Clear:** **Ctrl+C** clears the command line, as in a terminal (D68).
- **Copy:** **Ctrl+Shift+C** or **Ctrl+Insert** copy the
  selection, or the whole command line when nothing is selected.
- **Paste** at the caret: **Shift+Insert**, **Ctrl+V**, **Ctrl+Shift+V** or a
  **right-click**. Middle-click does nothing. The text comes from the desktop
  clipboard, so a command copied from a report, the manual or a terminal pastes
  straight in. Each complete line of a multi-line paste runs in turn, as if you
  had typed it and pressed Enter; text after the last line break stays on the
  command line for you to edit or run. The later lines run as a chain (below,
  D26N): each waits until the game is ready, so a paste that starts with
  `goto 7` runs the rest once level 7 has loaded, and `chain stop` cancels
  the lines still waiting.
- **Chains (D26M):** separate commands with `;` to run them in turn, and end
  one with `x5` (up to `x64`) to repeat it. For example
  `goto 9 room 25; spawn enemy 57 x6; spawn enemy 95 x6`.
  - Each command waits until the game is ready for it: in play, after a
    level change has loaded and Duke has been placed, not paused. It also
    waits at least a third of a second after the last one.
  - Commands that close the console do not cut the rest off.
  - `chain stop` cancels a chain that is still running.
- **Cheat codes (D26N, Modernized):** the typed cheat codes (`dnkroz`,
  `dnitems` and the rest, see Typed debugging cheats) also work as console
  commands, typed, pasted or in a chain: the console closes and the cheat
  runs with its usual confirmation and refusals. `help all` lists them. In
  Vanilla the console answers that cheat codes are Modernized only.
- A paste is tidied the way the console types: letters become lowercase, tabs
  and no-break spaces become spaces, a copied `> ` prompt is dropped (so an
  echoed command from the scrollback runs again), and characters the console
  does not take (non-ASCII and control characters) are left out, with a note.
  Every printable ASCII character is kept, the pipe `|` and the backtick
  included. A line keeps the 95-character limit; a paste cut short says so.

**Tab completion in the console.** **Tab** completes the word at the caret, as
in a Linux shell:

- One match completes the word and adds a space: `got` Tab gives `goto `,
  `option cross` Tab gives `option crosshair `.
- Several matches complete as far as they agree (`goto ro` gives `goto room`,
  which starts both `room` and `rooms`). A Tab that cannot go further lists
  the matches in columns under the line you typed; type a letter or two more
  and press Tab again.
- What it completes: the command for the first word (Tab on an empty line
  lists every command), then the words that command knows (`goto room 12 fa`
  gives `face`, `level f` gives `force`, `help a` gives `all`), `goto`'s
  landmarks, `option`'s settings keys and then that key's values, and `spawn`'s
  item names, which may have spaces: `spawn desert eagle a` gives
  `spawn desert eagle ammo `. In play `spawn` offers what `items` lists for
  this level.
- Numbers and free text (`lamp note ...`) are not completed; Tab there does
  nothing.
- Spaces before or after a command do not count, so a completed line runs
  as it is (` fps ` runs `fps`).

**Colors in the console.** The command line is colored as you type, so a
typo shows before you press Enter:

- **gold** a command (`goto`, `spawn`, `level`), **cyan** a word that command
  knows (`room`, `face`, `quiet`, `on`, `off`), **green** a number (`12`,
  `-300`, `+45`, `0x100f`), **violet** a name from the game (a `spawn` item, a
  `goto` landmark, an `option` key or value), and **red** a word nothing knows.
- The word you are still typing (where the caret is) stays plain until it
  can no longer become a known word, so `goto ro` does not flash red on the
  way to `goto room`.
- Replies use the same colors: your echoed command (a typo stays red there),
  the examples in `help`, `goto help` and `Try:` suggestions, with errors in
  soft red and usage hints and warnings in amber. Help's placeholders (`N`,
  `KEY`, `[radius]`) are a dim blue.
- `help` lists the everyday commands; `help all` adds the developer ones.
  Both come from the same list the colors use.
- Vanilla's console looks the same (it is a developer tool in both); its
  commands still refuse what Modernized alone does.

**Lists in the console.** Replies that list things are laid out as aligned
columns with white labels, green numbers and violet names:

- `levels` lists the campaign as three episodes in Duke 3D style, each under
  its own header (`EPISODE 1` in white, its era in orange), with `*` on
  the level you are in: EPISODE 1 (OLD WEST) is E1L1 TIME TO KILL to E1L5 THE
  REAPER, and so on, with each episode's challenge stages (E1C1, E1C2) at the
  end of its block. Below them are the hidden levels the campaign never
  visits: CUT LEVELS (#4 True Grit, #13 Modern 4, #30 Boss 4), TEST MAPS (#14,
  #31) and the 2-PLAYER ARENAS (#15-#20). Those open only with
  `level force #N`, so nobody lands in one by accident. They are unfinished
  developer content.
- `help` is in sections (TRAVEL, SPAWN, GAME, CONSOLE; `help all` adds the
  developer labs), `items` groups ITEMS, CRYSTALS, WEAPONS and AMMO three to a
  row with their type numbers, and `goto landmarks` groups the landmarks by
  level. A long row wraps under its own column.
- A command typed without what it needs (`warp`, `option`, `sfx`) shows its
  usage, and a misspelt one suggests the nearest command
  (`Unknown command: gotoo. Try: goto help`).
- Copying a list keeps its tabs, so it pastes into a document as columns.

The keyboard types every printable character your keyboard layout gives,
with Shift too (`_ : | { } ! @ # $ & * ( ) " < > ? ~` and the rest); letters
are always lowercase. The backtick key itself opens and closes the console,
so a backtick comes in by pasting. The console's font draws all of them in
the TTK style, as do the messages, headings and title cards.
In Modernized play the console does not pause the game and does not change
Duke's state: a C crouch stays crouched and a hovering jetpack holds its
altitude while you type. Nothing you type reaches Duke. Keys held when it opens
are let go; one still held when you close the console acts again at once.
The mouse is free while the console is open (moving it does not turn the view)
and captured again when it closes. Switching to another window while the
console is open does not change Duke's state either.
Time in the console does not count as standing idle: Duke does not put his
weapon away or start an idle fidget while it is open, and the idle countdown
continues where it was when you close it.

**First-person FOV.** In Modernized, **Options > Display > Field of View**
is directly after Frame Rate, followed by Camera Distance (as in EDuke32's display menu). The slider ranges from **60 to 120**, in one-degree
steps, measured horizontally at 4:3; widescreen
shows more horizontally at the same setting. Select the row with Up/Down,
then adjust with Left/Right, the controller D-pad, or by dragging it with the mouse.
Confirm applies the change for resumed gameplay and saves it across restarts;
Cancel discards edits. Fresh or unset configurations and Display Defaults use **90**. Explicitly saved
preferences are preserved, including the previous default of 64. View changes
and save loads retain the preference.
The backtick console's `fov 75` remains a session-only diagnostic override;
`fov` reports the effective, integer-projection-quantized angle, and
`fov default` selects 90 for that session; `fov 64` selects the previous default.
Weapon/held-item display, their connected arms, Q and the door-kick leg retain
their original size and framing as world FOV changes. Contact arms follow the
world view, with environment lighting preserved.
Modernized first person shows ordinary legs by default while keeping the torso
hidden. OPTIONS > ADVANCED > CAMERA AND AIM > FIRST-PERSON LEGS switches
them On or Off. Confirm applies and saves the choice; Defaults restores On.
Arms, weapons/items, Q and native door kicks remain available with either choice.
Third person and reflections retain the complete Duke. The displaced-eye safety
guard still protects native empty-handed arms when an obstruction moves the eye
outside Duke. The same guard protects locomotion legs; climbing, swimming and
interaction legs use their existing action-camera ownership. Legs keep native
animation and world clipping, with the fixed display FOV used by weapons/kicks.
The sky backdrop adapts to world FOV and aspect ratio to maintain side coverage.
Third person keeps its own projection.
For a single launch, `DNTTK_FP_FOV=75 python3 recomp/tools/local/run.py`
sets the same developer control; an invalid launch value falls back to default.

**Debug level select (testing).** In a one-player game, open the console and
type `levels` to list the levels the original level-select cheat offers, with
the game's own names, in Duke 3D style episodes in the order the campaign
plays them (the game's own next-level table; the classic strategy guides
number the same levels 1-15). Each episode opens in the present day, travels
to its era and ends with its boss:

| Code | Name | Code | Name | Code | Name |
| --- | --- | --- | --- | --- | --- |
| E1L1 | TIME TO KILL | E2L1 | OBEY OR DIE | E3L1 | PIG FACTORY |
| E1L2 | DUKE HILL | E2L2 | FAMILY JEWELS | E3L2 | HOG HEAVEN |
| E1L3 | MINER 69ER | E2L3 | RESISTANCE IS FEUDAL | E3L3 | LET THE GAMES BEGIN |
| E1L4 | GOLD AND GUNS | E2L4 | HOLY TERROR | E3L4 | BLOOD BATHS |
| E1L5 | THE REAPER (boss) | E2L5 | WING'ED DEATH (boss) | E3L5 | MOLOCH THE GATEKEEPER (boss) |

Each episode has two challenge stages, found in its levels 1 and 3:
E1C1, E1C2, E2C1, E2C2, E3C1, E3C2. The current level is marked `*`.
Type `level e1l4`, or `level e2c1` for a challenge stage: `level` takes
these codes only. (`goto` takes the game's internal index instead, below.)
The console closes and the
game ends the current level the same way as its pause-menu restart, then loads
the level from its normal start, with no statistics screen. Duke starts with what
the game's restart gives him (full health); use the debugging cheats (`dnstuff`)
if a level needs more. Play and savestates then work normally. It works in
Vanilla and Modernized.
`levels` also lists the hidden levels (#4, #13-#20, #30, #31). They open only
with the developer `level force #N` (any internal index 0-31); `goto N` on
one says so.
The savestate panel shows the same codes (LEVEL E1L4).
The level select is refused on the title screen, in the pause menu, while a
level is already ending and in two-player games. It does not write memory cards
or saves. Modernized controls and the selected view work in every listed
level.

**Go anywhere (testing, Modernized).** In a one-player game, open the console
and type `goto` followed by a place. `goto` names levels by the game's
internal index (the numbers older notes use); `goto list` shows them in their
era rows (PRESENT DAY, OLD WEST, MEDIEVAL, ANCIENT ROME, BOSSES, CHALLENGE
STAGES, then the hidden levels). Duke is put there standing on the floor,
facing into the room, ready to play. `goto help` (or `goto` on its own) shows
these examples:

- `goto room 12` - a standing spot in room 12 of this level (`goto rooms` gives
  how many rooms there are and the one Duke is in).
- `goto 3 room 12` - the same in level 3 (GOLD AND GUNS). Another level is
  entered first, as `level e1l4` does, so Duke arrives with a normal pistol start;
  within the current level he keeps everything he has.
- `goto 11` - the start of level 11 (LET THE GAMES BEGIN). The hidden levels the level select leaves out open only
  with `level force #N`: #4 True Grit, #13 Modern 4, #14 the animation test,
  #15-#20 the two-player arenas, #30 Boss 4 (an empty room), #31 the sound test (`goto list`
  and `levels` list them under "Hidden"); once in one, `goto room R` works there. Modernized controls and the first-person view
  work in 4, 13, 14, 30 and 31; the arenas keep the original controls in one
  player. In Modernized these hidden levels are patched where they were
  plainly broken: the jetpack, gadget and menu sounds play, True Grit and
  Modern 4 have a sky, untextured props (True Grit's totem wings, Modern 4's
  bar fronts and crates) are textured and the water no longer flashes. Their
  unfinished rooms, test grids and prototype sounds are kept. Their title
  cards and pause screens read TRUE GRIT, MODERN 4 and BOSS 4 instead of XXX.
  Vanilla shows them as the disc has them.
- `goto gag-lava-south` - a saved spot (a landmark); `goto landmarks` lists them.
- `goto end` - just outside this level's exit, facing it. The level does not
  end until Duke walks in (and uses the switch where the exit is one). A
  portal or challenge exit still needs the level's own conditions first;
  `goto end open` also clears a challenge stage's enemies so its pad works.
  Levels with no checked point yet (DUKE HILL, FAMILY JEWELS) and the boss
  levels, which end when the boss dies, say so.
- `goto object 17` - beside level object 17, facing it.
- `goto 45000 -300 -20600` - the floor nearest that map point (x y z);
  `goto 3 at 45000 -300 -20600` in level 3.

Add any of these anywhere in the line:

- `face 90` - face that compass direction (0 is +Z, 90 is +X).
- `quiet` - Duke is invisible for 8 seconds, as the game's own invisibility:
  enemies far away ignore him. One already at him can still attack.
- `safe` - Duke is invincible for 20 seconds, as the game's own invincibility
  pickup: lava, a fall or an enemy does no harm, and you have time to walk out
  (lava kills in about a second without it). For example
  `goto 3 room 53 safe` stands Duke in the GOLD AND GUNS lava.
- `air` - with a map point: exactly that point, not the floor below it (for
  jetpack tests; press **Space** to fly on). For example
  `goto 809 7350 26150 face 180 air` in RESISTANCE IS FEUDAL.

Also:

- `goto here` prints where Duke stands, as a ready landmark line.
- `goto face 90` turns Duke now; `goto face +45` turns him by 45.
- `goto fix` repairs a save where Duke's body vanishes when he turns, or his
  gun sounds faint (made with an older `warp` or `goto`): load it, type
  `goto fix`, then save again. Every `goto` and `warp` now does this itself.

`goto` never puts Duke inside a block or a platform: it uses the game's own
collision to find the floors in that spot, and stands him on the lowest one with
room for him above. A room with nowhere to stand (a vent, an alcove) is refused.
Vanilla refuses it. It does not write memory cards or saves.

**End the level (testing).** In a one-player game, open the console and type
`endlevel`: the level ends as if you reached its exit, so the statistics screen
follows, then the next level. Refused in the same cases as the level select. In
Modernized it takes the level's own exit, so the level-end screen opens over
the level's vista, and a challenge stage reads COMPLETED; Vanilla goes straight
to the statistics screen.

**Debug spawn (testing, Modernized).** Like EDuke32's `spawn`: in captured
Modernized gameplay, open the console and type `spawn <item>` (for example
`spawn steroids`, `spawn skeleton key`, `spawn torn paper`) or `spawn <number>`.
The console closes and the item drops a few steps ahead, in the direction the
camera looks, using the game's own item-drop code, so walking over it picks it up
normally. An item big enough to reach Duke from there (the flamethrower, RPG and buffalo rifle
always; most weapons when the camera looks diagonally) lands farther out, up to
40 degrees to one side if that way is clearer, so Duke does not pick it up where
he stands. If a wall, ledge or solid object (such as a
dumpster) blocks every such spot, the item drops at the usual distance and the
message adds "(close: way ahead blocked)"; step back and spawn again. It bounces and settles exactly as an enemy's dropped item does, so it can
look partly sunk into the ground, as the game's own drops do. `items` (or `spawn` on its own) lists what this level can spawn: items by name,
then **weapons** and their **ammo** by name and number (D08A33, for example
`gatling gun (41)`, `freezer (641)`, `gatling ammo (562)`), then every other
pickup by number. The weapon numbers are: throwing knife 45, throwing axe 1,
crossbow 21, desert eagle 59, combat shotgun 66, buffalo rifle 10, gatling gun
41, rpg 47, flamethrower 37, energy weapon 34, freezer 641, pipe bomb 58, holy
hand grenade 608, dynamite 126; ammo: crossbow 609, desert eagle 33, shotgun
65, buffalo rifle 124, gatling 562, rpg 106, flamethrower 38, energy weapon
125, freezer 642. Only those this level has loaded are listed and spawnable. Each level loads only its own item models, so an item
from another level (crystals in Duke Hill, for example) is refused rather than
spawned invisible. Mission keys take this level's name (`key 1` is the Subway
Security Key in level 0 and the Warehouse Key in level 5). Vanilla refuses it.

*Energy crystals.* In the levels with crystals (0 Time to Kill, 5 Obey or Die,
9 Pig Factory), `spawn 1761`, `spawn 2761` and `spawn 3761` (or
`spawn red energy crystal`, `blue energy crystal`, `green energy crystal`) drop
the level's own red, blue or green crystal. Walk over it to collect it: the
original pickup message and sound play, and it counts as found everywhere (the
Select inventory, the `,` / `.` mission inventory and the crystal receptacles).
In Modernized, a crystal you put into a level's own crystal device (OBEY OR
DIE's conveyor power slot) stays visible in it until you take it back, as
the crystal holders already show theirs (D08A43).
With more than one crystal (for example after `dnstuff`) the device takes
red first when you press **E**; to choose, browse to the crystal with **, / .**
and press **Enter** at the device: it takes that one (Modernized).
In the normal game you take crystals from their holders with the action button;
these numbers exist only in the console. If you already have that crystal, the
console says "(already found)". Other levels refuse them. `spawn 761` is a
different, generic crystal from the game data: it sets a hidden inventory slot,
not the level's crystals, and the console says so.

`spawn enemy` on its own (or `enemies`) lists the enemies you can spawn in
this level: type number, name where known (50 Necro), how many the level
places, and "(non-hostile)" for characters that do not fight. `spawn enemy <type>` brings one of them to life about 1500 units in front of
the view (for example `spawn enemy 50`, a Necro, in level 6). It uses the
level's own spawner: an enemy of that type not yet in play is brought there,
or a new one is added when all are in play. If the level's limit of live
enemies is reached, the farthest one that is only standing goes first.
Only types the level places can be spawned; for any other the console says so
and shows the list.

Flyers (44, the bat 847, 848) appear in the air in front of you and stay around you, in
the level's own flight area or in the open air of the place you stand in.
Turrets (204, 540, 605) stand on the floor on the level's own mount, facing you.

**Hordes (Modernized, D17BF8D1).** `spawn enemy TYPE COUNT` brings up to 256
of that enemy at once, for example `spawn enemy 57 100`.
- Developer **horde mode** (console `horde on`, or `DNTTK_HORDE=1`) is needed
  for crowds beyond the level's own enemy limit. Its growth to 1,024 enemies
  applies from the next level load. It is still in development (the far
  stand-ins, the fighting cost).
- They stand on open floor around Duke, the nearest in front of the view.
- Once the level's own enemies of that type are all in play, new ones are
  added: nobody is taken from elsewhere in the level.
- A level holds up to 1,024 live enemies.
- `fighters N` sets how many of them fight at once for this session
  (`fighters default`: the level's own number). The others stand until a place
  frees, or until you hurt them.
- Enemies that are only standing away from Duke are kept as lightweight
  stand-ins, which costs far less. Walking near one, a free fighting place or
  a shot brings it back as the real enemy.
- The enemies fighting you cost the most: with 60 spawned on the desktop
  about 8.5 updates a second with the level's own 12 fighting, 20-30 with
  `fighters 4`.

**Debug warp (testing, Modernized).** `warp x y z [degrees]` moves Duke to that point
(the room is found from the level's room boxes; with degrees he and the view
face that compass angle, 0 = +Z, 90 = +X), and `warp object N [distance]
[degrees]` puts him `distance` units (default 600) from level object N, at
that compass angle (0 = +Z, 90 = +X), facing it, with the view turned to it.
For setting up tests only; it is not a cheat for play and can leave Duke
inside a wall or in mid-air.

**Collision view (developer, Modernized, D17BT1).** `collision` draws the
level's collision over the picture, which the game uses instead of the faces
you see: a red fence on every cell edge that stops a walking Duke (orange
where only a low ceiling does), each floor's outline shaded by its height
(green at Duke's level, paler above, bluer below), floor flags as crosses
(magenta trigger floors, cyan conveyor belts, orange and white the belts'
direction bits) and a yellow cross where Duke's movement probe last hit a
wall. `collision on`, `collision walls`, `collision floors`, `collision off`;
`collision` alone toggles it. It needs the Polymorph renderer, has no key
and is not saved: every launch starts with it off. It only draws; nothing in
play changes.

**Debug option (testing).** `option KEY VALUE` changes one OPTIONS choice
that applies at once, as confirming it in the menu does, for this session
only (nothing is saved). KEY and VALUE are the settings file's names, for
example `option security_monitors ttk` or `option glows off`.

**Debug sound audition (Modernized).** `sfx <id>` in the console plays a game
sound at Duke, `id` = bank * 0x1000 + index (for example `sfx 0x1012`, a low
thump; `sfx 0x100f`, the pickup sound). Bank 1 (`0x1000` to
`0x101d`) is Duke's own and is loaded in every level tried.
`sfx list` lists the sounds playing now with their ids; `sfx fade all [MS]`
or `sfx fade <id> [MS]` fades them out gracefully (D73, default 2000 ms),
`sfx fade off` ends the fades.

**Vista mode.** `vista here` turns Duke's view into a free camera you can
place anywhere (`vista up 300`, `vista forward 500`, `vista turn 30`,
`vista pitch 15`, or `vista at X Y Z YAW PITCH`; `vista help` lists them),
for watching a scene or recording it as a backdrop. While it is on, nothing
is drawn over the picture: no HUD, level stats, crosshair, weapon, messages
(a challenge stage's timer and messages too) or FPS block. The game's sounds fade out and stay out (a jetpack's hum too,
whatever Duke does meanwhile) while the music plays on, and no enemy sees Duke. `vista off` gives everything back;
a bare `vista` prints the pose as a `vista at` line to keep. Fly the
jetpack to a spot, open the console and type `vista here` to frame it from
there.

**goto end (developer).** `goto end` stands Duke beside the level's exit,
facing it: a curated spot where one exists, otherwise the exit found in the
level's own code (outside an exit room, beside an exit pad, or at an exit
switch: walk to it and press E). On a level that ends when every enemy is
down (the bosses) it ends the level at once.

Ending a level by hand, where `goto end` alone is not enough:

- **DUKE HILL:** `goto end`, step forward and pull the lever closest to you.
- **PIG FACTORY:** `dnunlock`, wait a few seconds for the water to drain, then
  `goto room 61` and step into the portal.

**I** toggles the Modernized crosshair on/off (EDuke-style). The original TTK
weapons/inventory screen stays on **Right Shift** (Select); press it again to close.

Choose **6 PC bindings** in `--settings` to edit Modernized actions. The editor
lists accepted keys and reports conflicting assignments without changing them.
You can also save a binding and return without launching:

```sh
python3 recomp/tools/local/run.py --bind jump=J
python3 recomp/tools/local/run.py --show-bindings
```

The labels use US physical key positions. Mouse1/2/3 mean left/right/middle;
Mouse4/5 are side buttons. To swap occupied inputs, enter both assignments at
once. Restoring the Modernized profile restores its bindings, camera preferences and renderer.
Keep custom runtime host shortcuts separate from these action bindings.

## Modern single-player controller controls

The first assigned SDL controller drives Modernized campaign
movement and the independent camera. Keyboard and mouse remain usable alongside
it. Gameplay capture happens automatically; Start opens pause.

| Control (PlayStation / Xbox) | Action |
| --- | --- |
| Left stick | Move relative to the camera: a gentle push walks, a push past about half way runs |
| Right stick | Look and aim |
| L3 / left-stick click | Switch walking on or off (WALK ON / WALK OFF), for ledges and tight spots; see STICK RUN |
| R2 / RT | Fire; draw a holstered weapon |
| L2 / LT, held | Grab and manipulate; precision aim with Original aiming |
| Cross / A | Jump; ascend in water or flight |
| Circle / B, held | Crouch; descend in water or flight |
| Square / X | Interact, mantle or climb |
| Triangle / Y | Draw or holster |
| L1 / LB and R1 / RB | Previous and next weapon |
| R3 / right-stick click | Quick kick |
| D-pad left / right | Previous / next gadget |
| D-pad up | Use selected gadget |
| D-pad down | Toggle jetpack |
| Select / Back | First-/third-person view |
| Start / Menu | Pause; resume from the pause list; on the death scene, open the death menu |

**OPTIONS > CONTROLS** has the gamepad's settings. Confirm changes to save.

- **STICK RUN**: ALWAYS (default) runs when you push the left stick further and
  walks on a gentle push; L3 keeps Duke walking until you click it again.
  TOGGLE: click L3 to run, again (or let the stick rest) to stop running.
  HOLD: run only while L3 is held, as in older versions; the keyboard's Caps
  Lock turns it around. ALWAYS RUN is the keyboard's and does not change the
  stick. The rule also covers jumps, water, the jetpack and crouch walking.
- **TURN FEEL**: how the right stick turns. BALANCED (default) is gentle near
  the center and faster at the edge; STEADY has no extra speed at the edge;
  QUICK turns fastest; LINEAR has no curve, as in older versions.
- **STICK LOOK**: the overall turn speed, 30-360 degrees per second (200).
- **STICK DEADZONE**: how far the sticks move before they count, 5-50 percent (15).
  When you let go of the left stick quickly it springs past its center for a moment;
  that does not move Duke, whatever this is set to.
- **INVERT CONTROLLER**: off by default.
- **VIBRATION**: how strongly the gamepad rumbles: OFF, or 10 to 100 (100).
  Each step plays a sample on the pad. Each weapon has its own feel, hits grow
  with the damage, blasts fade with distance, and kicks rumble only when they
  touch something. Low health brings a soft heartbeat. Nothing rumbles while
  you play with the keyboard and mouse. Vanilla has the original's own
  vibration instead, set in the original options.

In the menus the left stick moves one step for one push, in one direction at a
time, and repeats while held, like the d-pad. Light touches, a lean to the side
and a worn stick do nothing there. STICK DEADZONE does not change this.

The table is the default map; **OPTIONS > CONTROLS > KEY BINDINGS**, gamepad
icon, rebinds every button action (see KEY BINDINGS above), including WALK / RUN on L3. Walking and running keep the
accepted game speeds. Buttons/triggers held through a menu or focus transition
must be released before they can act again.

Vanilla and classic split-screen retain their original controller controls.
Controller behavior was user-accepted on 2026-10-27. The separate physical
two-pad selection report remains undiagnosed; keyboard/gamepad as separate
local player seats is queued as D09A.

## Classic two-player split screen

For **keyboard P1 and gamepad P2**, first open **OPTIONS > CONTROLS**, set
**TWO PLAYER INPUT** to **KEYS AND PAD**, and confirm. This saves the preference.
Choose MULTIPLAYER, then TWO PLAYER (Vanilla: TWO PLAYER). Keyboard arrows and Enter select/confirm P1; the first
assigned gamepad selects/confirms P2. Confirm again when both are ready.

P1 uses W/S to move, A/D to turn, Space to jump, Ctrl to crouch, Shift to walk,
X or left mouse to fire/action, C or Scroll Lock to draw/holster, E to act,
and Alt or right mouse for original precision aim. Hold C with left/right to
cycle weapons. Escape pauses and Enter resumes. Bound actions follow your
keyboard preferences; arrow keys and the fixed X/C controls also work.
P2 retains the original pad controls. Split screen has original turning and
camera rules, without mouse look. Unplugging the pad leaves P2 neutral until
reconnected. **TWO PADS** restores the existing two-controller setup below.


Connect two SDL-recognized controllers, launch normally, and choose **TWO
PLAYER**. The first available controller drives player 1 and the next drives
player 2. In menus, use D-pad/left stick to choose, Cross/A to confirm and
Triangle/Y to go back. Each controller chooses its own character; confirm again
once both choices are locked to start. The screen now states whether two
controllers are connected and reminds each player to confirm.

Matches use the original turning, weapon and movement controls shown in the
controller columns below. Circle/B draws or holsters the weapon; Cross/A fires
when drawn. Start/Menu on either controller pauses. Both vertical and horizontal
split use the original 4:3 picture and native viewport update cadence. Your
single-player Modernized camera, widescreen and frame-rate preferences remain
saved and resume in single-player play.

The results screen offers Cross/A to replay and Triangle/Y to quit. Choosing
MAIN MENU from pause shows the results, then Quit returns directly to the main
menu. Existing one-player savestates remain loadable; no save conversion is
required.

Accepted foundation (2026-10-27): the user confirms keyboard/gamepad routing
and local two-player work. This mode retains the original movement, camera and
viewport cadence. D34C is the queued modernization follow-up for independent
per-player controls, cameras, aiming and smoother viewport presentation; those
features are not implemented yet. The earlier character-selection report's
cause remains undiagnosed; acceptance does not imply exhaustive two-pad or
all-arena testing.

## Vanilla default controls

These are the original game's default actions. Changing its Controller options changes those actions. PC keyboard bindings translate keys into PlayStation buttons.

| Action | PC key | PlayStation button | Xbox-style controller |
|---|---|---|---|
| Move forward/back; turn left/right | Arrow keys | D-pad | D-pad / left stick |
| Fire; action with weapon holstered | X | Cross | A |
| Jump; swim/thrust | Z | Square | X |
| Draw/holster weapon | S | Circle | B |
| Cycle weapons | Hold S + Left/Right | Hold Circle + Left/Right | Hold B + Left/Right |
| Quick turn; hold to crouch/stand | A | Triangle | Y |
| Walk | Hold Q | L1 | Left bumper |
| Precision look/aim | Hold W + arrows | R1 + D-pad | Right bumper + direction |
| Strafe left | E | L2 | Left trigger |
| Strafe right | R | R2 | Right trigger |
| Weapons/inventory | Right Shift | Select | Back / View |
| Pause/options | Escape | Start | Start / Menu |

Use **Up + X** to grab/climb where the game allows. Movement follows the original turning controls; mouse aiming is not implemented.

For keyboard remapping, edit the runtime's `keybinds.ini` after closing the game. Its startup log prints the loaded file path. Keep the in-game Controller layout at its default when using this table. Controller support depends on SDL recognizing your device.

## Saving and loading

Save when offered after completing a level. Load from the game's menus. Re-entry points and continues are not permanent saves.

### Quick save and quick load (Modernized, D20)

These work the way they do in Duke Nukem 3D / EDuke32, in one-player games:

- **F6 quick save** saves over the last slot you used this session (saved to
  or loaded from, by any route: SAVE GAME, LOAD GAME, F7 or the quick keys)
  and says SAVING..., then GAME SAVED - SLOT NN once the file is complete on
  disk, or THE GAME COULD NOT BE SAVED TO SLOT NN (the slot keeps what it
  had). Play does not stop. If you have not used a slot yet
  since starting the program, F6 opens SAVE GAME instead. Dead, it says
  CAN'T SAVE WHILE DEAD.
- **F9 quick load** loads that slot at once, with no question, and play goes
  on from it, with GAME LOADED - SLOT NN. A damaged save says SLOT NN COULD
  NOT BE LOADED and the game you are in goes on untouched. With no slot used yet (or if that save is gone or from another
  build) it opens LOAD GAME. F9 also works on the death screen.
- **F2** opens SAVE GAME and **F3** opens LOAD GAME straight from play.
  Escape there goes back to play, and a save made there returns to play with
  GAME SAVED - SLOT NN. (F3 on the death screen opens LOAD GAME, and Escape returns to
  the death screen.)
- The quick keys do nothing in the title menus, the pause menu and two-player
  games. QUICK SAVE and QUICK LOAD can be rebound in KEY BINDINGS (section
  SAVES; F4, F5, F6, F9 and F12 can be used there). F2 / F3 are fixed.
- The console has the same commands: `quicksave` and `quickload` ("Can't
  quicksave while not in a game." outside one).
- The last slot used is not remembered when you close the program, as in
  EDuke32.
- In Modernized, F6 no longer swaps controller ports; that stays in the F1
  runtime menu. Vanilla (`run.py --vanilla`) keeps F6 as the port swap and has
  no quick keys.
- Fixed (D20C, which also covers D20A): loading a save could sometimes show
  scrambled textures or wrong colors (mostly in first person), and a save
  made just after a load could crash when loaded after a restart. Saves now
  carry the enhancement memory the picture depends on. Saves made by earlier
  builds also load cleanly, though the first frame after loading may be
  partly drawn.

The normal launcher stores memory-card data under `recomp/saves/local-play/`. Keep that folder between builds, and back it up while the game is closed. Development playback tests use separate save folders.

## Playback and troubleshooting

**No GPU driver.** If OpenGL runs in software (Mesa llvmpipe and similar), the launch log says `software OpenGL detected` and Modernized
shows NO GRAPHICS DRIVER WAS FOUND from the first picture until you press a key or button, once per launch. The game is then very slow,
the title can take minutes on some systems, and some surfaces may draw wrongly (a ceiling face can flicker to black). Install the driver of your graphics card. Vanilla has the log line only.

Earlier FMV checks reached normal intro speed without audio underruns. **Stuttering audio with slowed play in Modernized mode** (Vanilla unaffected) had a measured cause — the control layer's original-code check was re-reading 81 KB of guest memory about 46 times every frame, costing 5 ms of each 16.7 ms frame and starving the audio output — and is fixed (confirmed in play; see [58-modernized-frame-budget.md](documentation/58-modernized-frame-budget.md)). If it returns, note the scene and send the session log from `recomp/build-local/logs/`. **Intro-movie stutter** had a separate cause: the compiled movie code was left behind when the control hooks changed. The build and the launcher now refresh it automatically (about a fifth of a second), and the session log says `ttk-fmv: native movie decoder active` or prints a warning with the fix ([59-fmv-shard-namespace.md](documentation/59-fmv-shard-namespace.md)). Earlier crackle notes: [46](documentation/46-turning-audio-inventory-progress.md). Keep `recomp/build-local/cache/` with the executable: it contains the compiled movie code. If it is missing, rebuild it with `python3 recomp/tools/local/build_movie_overlay.py`. Close other game instances before testing. Press Enter to skip the intro if needed. Full-campaign accuracy is still being verified.

**Hitches after switching back to the game (D24W4).** The Modernized session log has a line `[TTK window]` each time the game's window
goes behind another one or comes back, and one for each of the next 30 seconds of play: game updates and pictures a second, gaps between
pictures, how long the display driver held them, how late the system's timer woke the game, and the sound buffer. Send that log with the
report, and say how long the hitches lasted ([note 711](documentation/711-d24w4-switching-back.md)).

**A very fast mouse (D24W8).** With 8000 reports a second the view used to stand still for moments and then jump; it now follows every
report. If turning still stutters, set the mouse to 1000 to 4000 reports a second (its polling rate) and send the session log: when the
game is closed from its menu or its window, the log ends with a line `fastest mouse movement: about N reports a second`
([note 717](documentation/717-d24w8-fast-mice.md)).

**Short slowdowns on a laptop with a small power supply (D23AQ, D24W6).** Some laptops brake the whole processor for a moment when
their supply is smaller than the original one (USB-C, for example): the game drops to about half speed and the sound cuts out for a
second. When that happens three times in a session, the game says so once; the session log says `the computer braked its processor`.
What helps is a processor held back a little all the time:

- **Linux:** OPTIONS > ADVANCED > **POWER SAVER** ON. The game holds the desktop's power-saver profile while it runs, and the desktop gets
  its own profile back when the game ends, also after a crash. It needs a desktop with power profiles (Performance, Balanced, Power
  Saver); the Modernized log says `power saver held`.
- **Windows 11:** the same row asks Windows to run the game efficiently (EcoQoS). If that is not enough, or too slow, leave it OFF and set
  Settings > System > Power & battery > Power mode to Best power efficiency while you play. Windows 10 does it only on battery. Not
  tried on a real laptop yet.
- **The Windows version under Steam with Proton:** the row cannot reach the desktop. Put this into the game's launch options in Steam
  (Properties > General): `powerprofilesctl launch -p power-saver %command%`. Or switch the desktop to Power Saver by hand.

The row is OFF by default and belongs to this computer, not to the settings profile. On a computer that does not brake, leave it OFF: it only
makes everything slower. `python3 recomp/tools/local/run.py --power-saver on` or `off` sets it too, also for Vanilla
([note 708](documentation/708-d24w6-small-power-supply.md)).

To try the software renderer:

```sh
python3 recomp/tools/local/run.py --renderer software
```

Close the game window to exit. When reporting a problem, include the level or movie, what happened, and whether it also happens after restarting. Technical progress and evidence live in [the project documentation](documentation/README.md).

Original action descriptions were checked against the [USA instruction manual](https://dlf.emu-land.net/manuals/psx/Duke%20Nukem%20-%20Time%20to%20Kill%20%28U%29.pdf), printed pages 4–9. Keyboard and controller mappings were checked against this checkout's runtime defaults.

### Furniture movement

Contact furniture jumps wait for the original foot position to clear the obstacle
before adding forward travel. Running off any ledge keeps Duke's running speed
into the fall, like Duke 3D, and the mouse camera stays live until he lands
(never faster than a running jump). Walking off small furniture drops keeps
walking speed; walking still stops at large ledges. The apartment's concealed pipe bombs wait for
the bed secret to open. Nearby switch targeting is more forgiving; the original
interaction and lights-before-dialogue secret remain. Vanilla retains its original
rules. Bed/couch contact, walk/run departures and release checks passed privately;
your movement feel and broader terrain still need playtesting.

**Mantles and ledge hangs (Modernized, D08V):** climbing onto ledges, hanging
and pulling up, and falls that did not start as your own jump keep the mouse
camera and modern controls instead of switching to the original camera for a
moment. Duke's climb itself is the original animation. In first person the view
steps out behind Duke during the climb and returns afterwards. Ladders, poles
and chains keep the mouse camera too (D08J3).

### Pushing and climbing objects (Modernized)

Some objects can be pushed, such as the green dumpster in the first map's alley
and the blocks and walls marked with the Duke symbol in later eras.
Being pushable never changes how you climb: **E** works on it exactly as on any
other object you can climb.
Only **E** climbs: walking into an object while attacking (kicking with the
Boot or shooting) never starts a mantle (D08Z13).
Every weapon fires while you stand against a pushable object (D08AK7).

| Input | Result |
| --- | --- |
| **E** (with **W** into it) | Climb it, like any climbable object. E alone while standing does nothing |
| **Hold right mouse** (or **Alt**) while touching it | Grab it (your weapon is stowed first if needed). Hold it before or after you touch the object, from any side you can push (D08T14) |
| **W / S** while holding the button | Push / pull. Relative to the camera: W pushes when you look at the object |
| **Release** the button | Let go. Your weapon comes back |
| **E** while holding it | Let go, then E works as usual (W + E climbs) |

Grab is a held action: Duke holds the object only while you hold the button.
After Duke lets go by himself (for example, he is hit or you pause),
release and press again to grab once more. Space, fire and weapon changes wait
until you let go. W/S move the object continuously: release movement to stop
while keeping your grip, or reverse without regrabbing. Release Grab to stop
and let go. Touching a pushable object shows which button
grabs, and each grab shows the push/pull keys (at most once every few seconds). With `original` weapon aiming or camera, only **Alt** grabs (right mouse
is precision aim there); both are rebindable (`grab`, `grab_alt`).

An object you have pushed can always be grabbed again along the line it
moved on, wherever it ended up, so pushing one into a recess or a corner no
longer leaves it stuck (D08T11, awaiting playtest). Objects the level placed
as fixed scenery, such as the street dumpster in level 5, still cannot be moved. A pushed object stops
against bars, gates and frames like any wall, and so does Duke while pushing (D08T13).
A block the level placed taller than the room's ceiling over it (the filing
cabinet wall in PIG FACTORY, level 9 room 21) moves under that same ceiling;
only a ceiling lower than where it was placed, or lower than where it stands,
stops it (D66D).

Mouse look keeps working while you hold an object. With global VIEW set to
FIRST PERSON, **PUSH/PULL VIEW** in OPTIONS > ADVANCED > ACTION PERSPECTIVE
selects FIRST PERSON (default) or the existing THIRD PERSON interaction view.
CONFIRM applies and saves it. The eye stays over Duke's body, and in first
person both hands hold the object's near face at chest height while you grab,
push, pull and let go, instead of the third-person turn-and-shove arms (D35D1). Push/pull and use-interaction arms
now clip at the visible geometry instead of disappearing as whole segments
when their joint origins approach the eye. Global THIRD PERSON always wins,
and releasing the object follows the current global VIEW. E-to-mantle still
uses the existing third-person mantle camera. The launcher accepts
`--push-view first` or `--push-view legacy-third`; these save the preference.
Face the object roughly square, as in the original. Objects stop moving when something blocks
them or their footprint reaches unsupported ground. Duke keeps holding the
object, so you can reverse away from the obstruction. Existing floating objects
in older saves are not repositioned.

The first-level alley dumpster stops short of the ladder platform, at the
position recorded in the reference slot 7, leaving room for the ladder approach.
You can reverse while keeping your grip, or let go, walk back into contact and
hold Grab again to pull it back. This also works after loading it at the limit.
The alley dumpster, the movable level-5 dumpster, the verified level-1 box
(reported in slot 5), and the three verified medieval symbol-block lanes retain
this grab permission along their travel lane; face an
end squarely. The separate fixed level-5 dumpster stays fixed. Collision,
floor support and standing room still decide whether movement is safe.
Older saves with the dumpster closer to the ladder keep their position and can
retreat when a safe grip and supported path are available. Modern standing and crouched walks can leave the
dumpster's edge (D08L1).

Some pushable objects are fixed in place where the level puts them, as in the
original, for example a street dumpster in level 5 (debug console numbering),
which is a step you climb. Those show no grab prompt and the grab button does
nothing at them; **E** (with **W**) still climbs them.

In **Vanilla** the original rules apply: stand still facing the object with no
weapon drawn, hold **X**, then press **Up** to push or **Down** to pull. Holding a
direction together with X climbs instead.

### Level map (Modernized, D70)

A Duke Nukem 3D style map of the level, as in EDuke32:

- **Tab** once: the map's lines over the game, turned so the way you face is
  up, with Duke's own sprite in the middle where the crosshair was. Duke
  always faces up; when you turn, only the map turns. As in Duke Nukem 3D he
  looks smaller crouched and bigger in a jump or on the jetpack, and darker
  where the game's light on him is dim. You keep playing.
- **Tab** again: the full map. The floors are drawn from above in their own
  textures (like GTA 1 and 2), the game goes on and you can move and fight;
  your health and ammo stay on screen, and the level's era and name show at
  the bottom left. The 3D view and the weapon are not drawn.
- **Tab** a third time: off.
- **Escape** with a map up closes it without pausing; the next **Tab** brings
  back the same map. Escape with no map up pauses as before.
- **-** zooms out and **=** zooms in, smoothly while held (the LESS HUD and
  MORE HUD keys: while a map is up they zoom instead of changing the HUD).
- **F** with a map up is follow mode, as in Duke Nukem 3D. The first press
  shows FOLLOW MODE ON at the top of the screen and lets the map loose where
  Duke stands: your movement keys (and the left stick) now scroll the map
  forward, back and sideways, the turn keys, mouse and right stick turn it,
  and Duke stands still and is not drawn on the map. Fire, jump, use and the
  other buttons still work. Running (the keyboard's default; Shift walks) scrolls
  twice as fast as walking. F again shows FOLLOW MODE OFF and the map follows
  Duke again. Escape ends it; Tab keeps it (closing the map with Tab gives
  Duke his keys back, and the next map opens where you left it). A new level
  starts the free map on Duke.
- The map shows the rooms you have explored: the room you are in and the
  rooms its open doorways lead to. Saves and quick saves keep them (older saves
  start from the room you are in). The `dnshowmap` cheat shows the rest.
- Upstairs and downstairs: the map shows the floor you are on. Floors above
  your head are left out until you go up; floors below, seen through openings
  or pits, are drawn darker the deeper they are. In the air (a jetpack flight,
  a long fall) the map shows the floor you are over: a raised floor or tunnel
  you fly into appears at once, before you land.
- Lines: light gray walls, red ledges, darker red stairs and curbs, and a gray
  edge where an explored room meets one you have not seen yet.
- Any level gets its map from its own rooms, so new or custom levels have one
  too. Developer console: `automap` (state, `lines`, `full`, `off`, `follow`,
  `zoom N`, `reveal`, `clear`).
- No gamepad button yet. The map needs the OpenGL renderer and hides while
  paused. Vanilla has no map.

### Typed debugging cheats (Modernized)

With mouse capture active, type a code directly - no console or Enter (the
backtick console takes the same codes as commands, D26N). Codes work
anywhere Duke is alive: on the ground, jumping, swimming, under water, flying the
jetpack, on ladders and climbing. They are refused while Duke is dead (except
`dnkroz` and `dnscotty`, as in Duke Nukem 3D) or during a
scene. A message confirms the result. The first D can move Duke slightly, so
start away from ledges. Escape or focus loss cancels typing; F10 has no action.
The mouse keeps turning the camera while you type. Any key that is not the next
letter of a code (W, Space and so on) or a mouse click cancels the code and does
its normal job straight away.

| Code | Effect |
| --- | --- |
| `dnmonsters` | Toggle enemies hidden/shown (turrets, flyers and bosses too); NPCs, pickups and switches remain |
| `dnkroz` / `dncornholio` | Toggle god mode: health to at least 100, and Duke has the jetpack at full fuel the whole time it is on (Atomic Health can still take Duke to 200). It is a toggle: if god mode is already on, typing it turns it off. The confirmation reads GOD MODE: ON or GOD MODE: OFF; switching off flashes the screen red, as a hit does in Duke Nukem 3D (Polymorph renderer; Classic shows no flash), and Duke sometimes grunts (no damage) |
| `dnstuff` | Grant all weapons/ammo, inventory and keys, and full (100) armor |
| `dnkeys` | Grant keys |
| `dnweapons` | Grant weapons and ammo |
| `dninventory` | Grant inventory and full (100) armor. With portable steroids this includes one held steroids; if steroids are running they stop and a full dose is held instead, ready for R |
| `dnitems` | Grant inventory and keys, and full (100) armor |
| `dnhyper` | Activate/refill steroids (starts the effect directly, as in EDuke32; with portable steroids it counts down in the steroids box and is never kept as a held dose) |
| `dnammo` | Refill ammo for owned weapons |
| `dnhealth` | Restore 100 health |
| `dnunlimited` | Toggle unlimited ammo/charges |
| `dnupgrade` | Upgrade every weapon (Laser Gatling, Incendiary RPG, HiTemp Flamethrower, plus Desert Eagle, Shotgun and Energy Weapon); weapons picked up later arrive upgraded, and the upgrade stays through saves |
| `dnunlock` | Toggle all locks, as in Duke Nukem 3D: ALL LOCKS TOGGLED. Every lock, switch and puzzle in the level is solved (the energy crystals, the FAMILY JEWELS wheel and the GOLD AND GUNS guns too) and every door they open opens. Type it again to shut those doors, and again to open them; the locks stay solved. Crystals and jewels go into their machines and show USED; keys you hold stay yours. On PIG FACTORY it also drains the end section and lights the portal. Lifts, secrets and level exits are left alone |
| `dnbighead` / `dntinyhead` | Big or tiny head for Duke; type it again for his normal head. Lasts until you turn it off or close the game |
| `dnbigenemy` / `dntinyenemy` | The same for every enemy |
| `dninvisible` | Invisibility for 20 seconds, as the pickup gives |
| `dndouble` | Double Duke (double damage) for 20 seconds |
| `dninvincible` | Invulnerability for 20 seconds |
| `dnlevels` | Add LEVEL SELECT to the title, pause and death menus, or take it away again (see below) |
| `dntlod` | Just for fun: shows "Play Zaxtor's Oblivion!" |
| `dnshowmap` | Toggle the whole level on the level map (Tab): rooms you have not explored yet are shown dimmed and gray. SHOW MAP: ON / SHOW MAP: OFF; turning it off keeps what you explored |
| `dnscotty###` | Warp to a level, as in Duke Nukem 3D: the episode, then the level in two digits (`dnscotty103` is E1L3, `dnscotty205` E2L5 WING'ED DEATH). 06 and 07 are the episode's two challenge stages (`dnscotty106` is E1C1). Type the digits on the top row; the code ends on the third digit. The level starts fresh, as `level e1l3` does. It works on the death scene too, and a number that names no level does nothing, both as in Duke Nukem 3D. The hidden levels are not reachable |

**Pad codes.** The original's cheat codes work on our pause menu: pause, then
enter the ten presses on the gamepad. Each does what its word does, and the
confirmation shows at the top of the menu. The highlight moves while you enter
the D-pad's part; that is harmless. A slip needs no fresh start: just enter the
code again.

| Cheat | Pad code (on the pause menu) |
| --- | --- |
| God mode (`dnkroz`) | L2 R1 L1 R2 Up Down Up Down Select Select |
| All weapons (`dnweapons`) | L1 L2 Up L1 L2 Down R1 Right R2 Left |
| All inventory (`dninventory`) | R1 x5, L2 x5 |
| All keys (`dnkeys`) | Up Right Up Left Down Up Right Left Right Down |
| Unlimited ammo (`dnunlimited`) | Left Right Left Right Select Left Right Left Right Select |
| Super weapons (`dnupgrade`) | R1 R2 L2 L1 R1 R2 L2 L1 Select Select |
| Level select (`dnlevels`) | Down x9, Up |
| Big head Duke (`dnbighead`) | R1 x9, Up |
| Tiny head Duke (`dntinyhead`) | R1 x9, Down |
| Big head enemies (`dnbigenemy`) | R1 x9, Left |
| Tiny head enemies (`dntinyenemy`) | R1 x3, L1 x3, R2 x3, Right (or R1 x9, Right) |
| Invisibility (`dninvisible`) | L1 R1, five times |
| Double Duke (`dndouble`) | L2 R2, five times |
| Invulnerability, 20 seconds (`dninvincible`) | R1 L2 L1 L2 R1 L1 R1 L2 L1 L2 |

The original's infinite continues code is not needed (continues are unlimited)
and its movie codes are replaced by the console's `movies`. Vanilla keeps the
original pause screen and all of its codes.

**LEVEL SELECT.** With `dnlevels` (or its pad code) the title, pause and death
menus have a LEVEL SELECT row: every level by episode with a picture of the one
chosen. From the title it asks the difficulty and starts a new game there. In
play it opens on the level you are in, asks GO TO (level)? and starts that level
fresh, as `level e1l3` does; unsaved progress is lost. It is never saved: close
the game and it is gone. In a two-player game it is not in the pause menu.

The console command `cheats` lists every cheat with its word and pad code.

The three inventory cheats (`dnstuff`, `dninventory`, `dnitems`) treat steroids the same way: a running dose stops and comes back as a full held dose (Modernized portable steroids). Armor and steroids are separate, so the armor grant never changes the steroids.

The key-granting cheats (`dnstuff`, `dnkeys`, `dnitems`) never give back a mission item you have already used at its lock (D60): a key used at its door, or a jewel already set into the FAMILY JEWELS wheel, stays marked USED in the mission inventory, and only the items you have not found yet are given. They also give only the mission items the level can actually give (D08A49): GOLD AND GUNS, which has none, stays at MISSION / NONE instead of showing a phantom Skeleton Key, and every other level gets exactly its own items. An item you already hold is never taken away. Vanilla keeps the original cheat.

These use Time to Kill's inventory equivalents. Use a test save and show enemies
again before saving or loading: hidden-enemy state is session/scene-local, and its
save/load round trip is not supported. Codes are unavailable in Vanilla, menus,
multiplayer, while dead (except `dnkroz` and `dnscotty`), or during attached
traversal. No clipping cheat is included. See [implementation and testing notes](documentation/38-debug-cheats.md).

### Savestate menu (development only)

**F7** does nothing in play. Saving and loading are SAVE GAME and LOAD GAME in
the pause menu, and F6 / F9 for quick save and quick load; they use the same 12
slots. For development, `run.py --state-menu` brings the old slot browser back
on F7 for one launch: arrows pick a slot, **Enter** or **L** loads,
**Shift+Enter** or **S** saves, **Escape** goes back.

### Setting the game up again (releases)

`duke-ttk --setup-again` makes everything again from the disc, as at the first
start. Saves and logs are kept; the settings go back to the defaults, and the
old ones are put aside in the folder `config-before`. The page that comes when
the game stopped by itself has the same choice. A memory card file that is there
but cannot be read is never replaced: the game says so and leaves it as it is.

### Message and console fonts

Modernized messages and the developer console use Time to Kill's own fonts,
taken from your disc when the game is built (no Duke Nukem 3D art):

- **Messages** (cheats, notices, `MEDKIT 75%` and similar): TTK Big Italic in
  the blue-silver "Console steel" colors with a dark navy shadow.
- **Console** (backtick): TTK Medium Italic, Console steel, with the same shadow.

All text is shown in capitals, as in the original game. Both are drawn at half the overlay scale (1x at 1080p; the console canvas is 1280 wide), so they stay compact on large screens. A few symbols the TTK
fonts lack (`! % ( ) & + "` and similar) use the game's own small 8x8 font. The
original game text and Vanilla are unchanged. If the font pack is missing (no
prepared disc), messages use the generic host font.

### Instant night vision (D08A23)

With Modern controls, **N** toggles night vision immediately, including while
firing, moving or changing weapons. There is no goggles equip/removal animation,
holster or added shot delay. **Enter** on the selected goggles does the same;
holding either key toggles once. The original battery capacity and drain remain
(the picture is chosen separately, see Duke 3D night vision look below).
Switching off preserves the remaining charge; depletion turns
the goggles off automatically. Goggles replace the Bio Mask, as the original
face-equipment system allows one of those items at a time.

Modern night vision plays the same short electronic cue when the goggles turn
on or are manually switched off. It follows the SOUND effects volume and host
volume. Empty activation, battery depletion and restoring active goggles from
a save do not play the cue. Original night vision and Vanilla retain their original audio.

**OPTIONS > ADVANCED > ITEMS > NIGHT VISION** offers **MODERN** (default) and
**ORIGINAL** (the original equip animation). Confirm applies it immediately and
saves the choice. Vanilla retains original behavior. The launcher also accepts
`--night-vision modern|original`; this saves the preference. In `--settings`,
choose **N Night vision**.

### Duke 3D night vision look (D08A44)

In Modernized with the Polymorph renderer, the goggles show the world the way
Duke Nukem 3D's night vision does: rooms keep their own light and shadow and
take Duke 3D's green tint (browns and grays turn olive green, reds turn
yellow-orange, including the status bar), and every enemy glows a pale
fluorescent green, unshaded, with its darkest parts brightest, so enemies stand
out even in the dark. Your weapon and Duke himself keep their normal shading.
Toggling, charge, sounds and saves behave as before.

**OPTIONS > ADVANCED > ITEMS > NIGHT VISION LOOK** offers **DUKE 3D** (default)
and **ORIGINAL** (TTK's flat green over everything, which also lifts the
darkness). Confirm applies it immediately and saves the choice. The Classic
renderer and Vanilla always show the original look. The launcher also accepts
`--night-vision-look duke3d|original` (saved); in `--settings`, **N Night
vision** asks for the look after the controls choice.

### Cowboy hat under the Bio Mask (D08A35)

In the Old West levels, Duke keeps his cowboy hat in third person while the Bio
Mask or the night-vision goggles are on (Modernized; Vanilla shows the original
bare head).

### First-person Bio Mask mesh (D08A26 / D08A28)

While the Bio Mask is active in Modernized first person, a low-poly respirator
and angular five-sided hoses appear along the bottom of the view. The dark grip
textures and graded steel match the original weapons' visual style. Their brightness and tint
follow the drawn weapon's native lighting; with the weapon holstered, they use
Duke's current brightness. They follow View Bob
(off/subtle/on/strong), stay beneath the HUD, and disappear when the mask is
removed or the view changes to third person. This adds no protection or charge
changes. Use **B** to toggle an owned, charged mask, or let automatic gas
protection equip it. Vanilla keeps its original presentation.

Modernized toxic gas fills the active widescreen viewport, including 21:9 and
auto resizing. Its native appearance and gas/Bio Mask behavior are preserved.

### Automatic and instant Bio Mask (D08A24)

**OPTIONS > ADVANCED > ITEMS > AUTO BIO MASK** defaults to **ON**. An owned,
charged mask activates instantly when native toxic gas reaches Duke's head,
before gas damage. **B**, or **Enter** with the mask selected, also toggles it
instantly. Movement, camera view and firing continue without an equip animation.
Holding the key toggles once. The mask and goggles remain mutually exclusive.
Your edited gas-decompression cue plays on activation and manual or automatic
removal, following effects volume. Empty attempts and depletion are silent.

The mask removes automatically after three consecutive native game updates
outside gas exposure, stopping charge drain. This short exit grace prevents
flicker at the boundary; entry protection is immediate. B can still switch it on
manually in clean air. Removing it in gas, or replacing it with Modern goggles,
suppresses automatic activation until Duke leaves and re-enters. Loading a save
starts a fresh exposure check: an active mask in gas stays on silently; an active
mask in clean air removes with the usual cue after the exit grace. No mask or no charge means no protection. The mask does
not protect against bullets, falls, water or other non-gas hazards.

**OFF** restores original manual Bio Mask behavior. Confirm applies and saves the
choice immediately. Vanilla stays original. The launcher accepts
`--auto-bio-mask on|off` (saves the preference); terminal `--settings` uses
**M Auto Bio Mask**.

### Equip pickups (D08A33)

**OPTIONS > ADVANCED > ITEMS > EQUIP PICKUPS** works like EDuke32's option of
the same name. **IF NEW** (the default): picking up a weapon Duke does not have
yet (for example the Gatling gun) draws it at once, with its normal draw
animation, ammo and HUD; picking up a gadget makes it the selected item. A
gadget is only selected, never used: **Enter** uses it. A weapon Duke already
has, and ammo, never switch. If Duke is firing, climbing, pushing or in the
middle of a throw or another weapon animation, the new weapon is drawn once he
is ready and fire is let go, within about two seconds; pressing a weapon key
yourself first keeps your choice. Weapons from cheats (`dnstuff`) never switch.

**NEVER** equips and selects nothing, as in the original game. A gadget is
still selected when it is the only one you carry. Confirm applies and saves the
choice immediately. Vanilla always uses NEVER. The launcher accepts
`--equip-pickups if-new|never` (saves the preference); terminal `--settings`
uses **E Equip pickups**.

### Third-person quick kick (D12E1, D12E3, D12G)

In third person, **Q** is a fast front kick with the left boot, the
third-person partner of the first-person quick kick: the same cadence (the shin
is out about 0.15 s after the press, about 0.45 s a kick), reach and damage.
Most kicks land angled, with Duke's hips turned; about one in ten is a square big
boot. His arms, chest and weapon stay near
your aim, so you can keep firing while he kicks, with any weapon or holstered,
standing, walking, running or in a jump. Tap Q repeatedly or hold it to chain
kicks. With the Mighty Boot selected (key 1), holding the
left mouse button kicks too. Kicking never slows Duke: run and hold the
kick to charge at full speed, as in first person. His other boot plants under
each strike and springs him on to the next one; running sideways or backward it
keeps its normal run. A kick never moves him by itself. Changing views while
you hold the kick carries it on as the new view's kick. A kick that
connects lands with the impact thud (its pitch varies a little from kick to
kick), a burst of sparks at the contact, a brief hold of the strike pose and a
small camera punch; a kick into empty air only whooshes. Kicks do not knock
enemies back. In a jump the other leg keeps the jump's pose. Crouched (**CROUCH: MODERN**), he kicks straight out at hip height: kneeling,
his right knee stays on the floor; crouch walking or running low, in any
direction, he keeps his full crouch pace and stays under low ceilings. Not with
**CROUCH: ORIGINAL**, swimming, climbing or on the jetpack (Q does nothing there,
as before). E never kicks.

**OPTIONS > ADVANCED > COMBAT > KICK** chooses **QUICK** (the default) or
**ORIGINAL** (the original full-body kicks, only standing still with the Boot
selected and holstered). First person always uses its own quick kick. Vanilla
always uses the original. The launcher accepts
`--third-person-kick quick|original` (saves the preference); terminal
`--settings` uses **Q Third-person kick**.

### Weapon feel (D10H4, D10H6, D10H9, D10H10)

**OPTIONS > ADVANCED > COMBAT > WEAPON FEEL** chooses how the guns with a Duke
Nukem 3D counterpart answer the fire button: the Desert Eagle (key 2), Combat
Shotgun (3), Gatling Gun (4), RPG (5) and Freezer (0), and with them the Buffalo
Rifle and the Crossbow (9).

- **RETRO** (the default) is a close simulation of Duke Nukem 3D (EDuke32):
  - Every click fires, even a very quick tap, and the round leaves on the
    game's next update after the click: about 50-70 ms for the Desert Eagle,
    Gatling, RPG and Freezer and about 85-100 ms for the Combat Shotgun,
    instead of about 200-350 ms from a lowered gun.
  - Holding the button fires at a steady rate, standing, walking, running,
    crouching, jumping or swimming: the Desert Eagle 6 shots a second, the
    Gatling 10 and the Freezer 7.5. The Combat Shotgun and RPG keep their
    original rate. While you hold fire on one of these guns the game runs at
    CPU SPEED 200 (or your own setting if it is higher), so busy moments do not
    make the rate uneven; your CPU SPEED returns once you let go. To try
    without it, launch with `--fire-cpu off` (this launch only).
  - **Buffalo Rifle and Crossbow (key 9):** they fire as soon as you press,
    about 35-70 ms after it instead of about 350 ms, and a quick click while
    Duke lowers the gun counts. Their rate of fire is the original's: clicking
    is never faster than holding.
  - With one of these guns up, running into a wall just stops Duke: he no
    longer stumbles and lowers the gun, so you keep firing.
  - In water the game itself slows down while you fire, so held shots there
    can come a little early or late (the average rate holds).
  - **Energy Weapon (key 7) and Flamethrower (key 8):** every click fires too.
    The gun comes up at once and the beam starts on the game's next update
    (about 50-100 ms instead of about 300). The Flamethrower ignites in one
    update instead of three, so its first fireball comes after about
    80-140 ms instead of about 450. After you let go, the gun stays up for a
    second, so a click in that time fires within about 50 ms (Energy Weapon)
    or 50-85 ms (Flamethrower); before, the gun lowered at once and a click
    waited for it to lower and come back up (about 450-600 ms). Their held
    stream is unchanged.
- **MODERN** keeps the original timing: the original raise speed and fire
  rates (with their uneven spacing), and a tap shorter than one game update
  may not fire. On the Energy Weapon and Flamethrower a click shorter than
  their raise (about 300 / 450 ms) fires nothing.

Ammo, damage and spread are unchanged, and so are the Energy Weapon's lock and
reach and the Flamethrower's fireballs. The throwables keep their original
timing. Vanilla always uses the original
timing. The launcher accepts `--weapon-feel retro|modern` (saves the
preference); terminal `--settings` uses **H Weapon feel**. A profile saved by
the first build (which called RETRO "EDUKE32") keeps the choice under the new
name.

### Freezethrower (D77)

**OPTIONS > ADVANCED > COMBAT > FREEZETHROWER** chooses the rules of the Freezer
(key 0):

- **DUKE 3D** (the default) works as in Duke Nukem 3D:
  - Ice hurts first. A pig cop takes four or five shots, and the last one
    freezes it. A shot that bounced off a wall or the floor does half as much
    after each bounce.
  - A frozen enemy stands still for 4.6 seconds, then thaws with almost no
    health left. More ice does nothing to it, and touching it does not break it.
  - Walk up to it facing it and Duke kicks it to pieces by himself, with any
    weapon in hand. With your back turned he does not. Bullets, blasts and your
    own kick (Q) shatter it too.
  - Flying enemies freeze in the air. Bosses, turrets and driving robots are
    hurt by ice but never freeze.
  - Your own ice can bounce back and hurt you. If it takes your last health you
    freeze for 4.6 seconds and thaw with 1 health; any other hit in that time
    kills you.
- **ORIGINAL** keeps this game's own rules: the first shot freezes for 8 seconds
  without hurting, and touching a frozen enemy shatters it.

The change acts at once. Vanilla always uses the original rules. The launcher
accepts `--freezethrower duke3d|original` (saves the preference); terminal
`--settings` has it under **H Weapon feel**.

### Auto aim (D10H3)

**OPTIONS > ADVANCED > COMBAT > AUTO AIM** chooses how much the game helps your
aim in Modernized view aiming:

- **HITSCAN** (the default) is EDuke32's auto aim on its "hitscan" setting:
  when you fire the Desert Eagle (key 2), Combat Shotgun (3), Gatling Gun (4)
  or Buffalo Rifle (9), the round goes exactly at the nearest enemy
  within about 8.4 degrees either side of the crosshair (about 17 degrees
  across) that you can see and that the gun can reach, and that is roughly on
  screen vertically. It only ever picks enemies: dancers, civilians and other
  NPCs, and props, are never targeted (you can still shoot them by aiming at
  them yourself). An enemy already under the crosshair is never moved: the
  round goes exactly where the crosshair is, so you can pick the farther of
  two and aim for the head (a head hit does about four times the damage).
  Auto aim only helps a crosshair that misses. The shotgun's pellets still spread around
  that line. Walls, doors and other cover still stop the round. The RPG,
  Freezer, Crossbow, Flamethrower, Energy Weapon and throwables are not
  assisted.
- **EDUKE32** is EDuke32's auto aim on its "all" setting: the same aim for
  every gun, the RPG, Freezer, Crossbow, Flamethrower and Energy Weapon too
  (its beam locks onto the auto aimed enemy). Throwables (pipe bombs,
  grenades, dynamite, knife, axe) keep their own throw, as in EDuke32.
- **OFF**: every round goes where the crosshair points.
- **ORIGINAL**: the original game's target lock helps your aim within six
  degrees, and the original's own auto aim is on (as before this option).

Profiles saved before this option that had auto aim off (the old default)
switch to **HITSCAN** once, and so do the test builds' DUKE 3D and EDUKE32
choices (both were the hitscan behavior); afterwards your choice is kept. Vanilla always uses
the original game's aiming. The launcher accepts
`--aim-assist eduke32|hitscan|off|original-lock` (saves the preference). The backtick
console's `autoaim` shows the cone, and `autoaim 64` (in 2048ths of a turn
either side; `autoaim default` is EDuke32's 48) changes it for the session.

### Sidearm return (D08J7C)

On a ladder, chain, pole, climbing wall or ledge hang, left click swaps your
selected weapon for the one-handed sidearm. **OPTIONS > ADVANCED > ITEMS >
SIDEARM RETURN** decides what happens once Duke is back on the ground with the
sidearm still out (after letting go armed, an armed pull-up or a mantle you
shot through). **AUTO** (the default since D66E): he keeps the sidearm while
you keep shooting, and your weapon comes back the moment you let go of fire
once he is up, standing still or moving; choosing a
weapon yourself first keeps your choice. **NEVER**: he keeps the sidearm until
you choose a weapon. Settings saved before keep their choice. Holstering while still on a climb gives your selection back
either way. Confirm applies and saves the choice immediately. Vanilla has no
sidearm swap. The launcher accepts `--sidearm-return auto|never` (saves the
preference); terminal `--settings` uses **A Sidearm return**.

### Screen flashes (D39C)

Modernized can flash the whole screen with a color, the way Duke Nukem 3D
does for hits and pickups: the picture jumps toward the color, then fades
back smoothly over a moment. Turning off the god-mode cheat flashes, and so
does any hit that actually hurts Duke (D39E):

- **Shots, blows and most hits**: red, as in Duke 3D (`palfrom 32 32`). A
  light hit, under 3% of health and armor together, is a softer red
  (`palfrom 16 32`, Duke 3D's kick).
- **Blasts**: red; a heavy one (15% or more, or a killing blast) is Duke 3D's
  strong RPG red (`palfrom 48 52`).
- **Necro bolts**: Duke 3D's purple Octabrain flash (`palfrom 48 48 0 48`).
- **Frozen** (Freezer): Duke Nukem 3D's frozen blue (`palfrom 16 0 0 24`)
  for as long as Duke is frozen, gone the moment he thaws. It now shows in third person too;
  SCREEN FLASHES REDUCED makes it a quarter, OFF turns it off. The Classic
  renderer keeps the older tint.
- **Falls**: soft red; a heavy fall (25% or more) the full red.
- **Toxic gas**: a sickly yellow-green while it hurts Duke.

A hit that does not hurt Duke never flashes: god mode, invincibility, a worn
Bio Mask in gas. A light hit does not cut short a stronger flash that is
still fading.

Running power-ups hold a light tint of their own (D36M; see the power-up
countdowns above).

Pickups flash too, as in Duke 3D (D39F): a light green for items, ammo,
keys and inventory (`palfrom 16 0 32`), a stronger green for a weapon
(`palfrom 32 0 32`). Only a pickup Duke actually takes flashes; walking over
a full item does nothing, and nothing flashes while a power-up tint runs.
When Duke dies, the killing hit's flash fades out as usual instead of
staying on the death screen. Explosions flash only when they hurt Duke (the
strong red above).

**OPTIONS > GAMEPLAY > SCREEN FLASHES** (accessibility):

- **ON** (the default): flashes at their full Duke 3D strength.
- **REDUCED**: half as strong, and never more than a quarter of the way to
  the color. Durations are unchanged.
- **OFF**: no flashes are drawn.

Confirm applies and saves the choice immediately. Vanilla never flashes. The
launcher accepts `--screen-flashes on|reduced|off` (saves the preference);
terminal `--settings` uses **X Screen flashes**. Console flashes need the
Polymorph renderer (Classic answers that it cannot show them). The Classic
renderer shows no god-mode, hit or pickup flashes; only the frozen tint
remains there.

The backtick console's `palfrom I [R G B]` (or `flash`) starts a flash with
Duke 3D's own numbers: intensity `I` from 0 to 255 (63 is the strongest; above
63 stays at full strength for longer; 0 clears a flash) and red, green and
blue from 0 to 63 (missing ones are 0). Each 1 of intensity lasts one 30 Hz
tic. A new flash always replaces the current one. The console closes so you
can see it. Examples: `palfrom 32 32` (the god-mode off red), `palfrom 48 52`
(an RPG hit), `flash 16 0 32` (an item pickup), `palfrom 32 63 63 63`
(white). It only works in play, in Modernized.

### Earthquakes (D44A, D44B, D44C, D44D)

Modernized shakes the whole level the way Duke Nukem 3D does when a big
charge goes off (Duke 3D's earthquake, as EDuke32 plays it):

- **What starts one**: a TNT barrel going off, and an explosive-vest pig
  cop's bomb. Each one shakes for about half a second (16 of Duke 3D's
  30 Hz tics); a chain of barrels keeps it going, each blast starting it
  again, so a room of TNT gives one long earthquake. Rockets, grenades, pipe
  bombs, the Holy Hand Grenade and dynamite never cause one (as in Duke 3D);
  they keep the game's own short camera jolt.
- **Level events** (D44B): the subway train crashing at the end of the
  tunnel in TIME TO KILL (started from the ticket booth) shakes for about
  1.6 seconds from the moment of impact.
- **The game's own big shakes** (D44C): the robot turrets that drive around
  OBEY OR DIE and PIG FACTORY blowing up, and WING'ED DEATH and MOLOCH THE GATEKEEPER landing or stomping,
  give one blast's earthquake each. In MINER 69ER the rooms that rumble
  (the game's own tremor) shake as an earthquake for as long as Duke stays in
  them, ending about half a second after he leaves. The tunnel below the
  drill's drop shakes only for its first stretch, and the drop shaft and the
  secret room under the drill shake too (D44D).
- **What it looks like**: the view jumps up and down every tic and twitches a
  little to the right every other pair of tics, at full strength until it
  stops dead. It is the same everywhere in the level, however far away the
  blast was. Only the world moves: the status bars, the crosshair and, in
  first person, Duke's hands and weapon stay still. In third person Duke
  shakes with the ground he stands on.
- **Everywhere Duke is**: it keeps shaking while he jumps, falls, swims, flies
  the jetpack or climbs (Duke 3D stops it in the air; here it does not).
- **Controller**: the pad rumbles in heavy surges while it lasts, at the
  strength of **OPTIONS > CONTROLS > VIBRATION**.

Aiming, movement and the camera's own motion are never moved by it: shots go
where the steady crosshair points. **OPTIONS > GAMEPLAY > EARTHQUAKES** turns
it **ON** (the default) or **OFF** (barrels, vests, the bosses and the mine
then give the game's own jolt or tremor). Confirm applies and saves the choice immediately. Vanilla never
has earthquakes. The launcher accepts `--earthquakes on|off` (saves the
preference); terminal `--settings` uses **Z Earthquakes**.

The backtick console's `earthquake <seconds>` starts one by hand (decimals
work: `earthquake 1` is one second, `earthquake 2.5`); `earthquake` on its own
is one blast's worth, and `earthquake 0` stops one. Like a blast, it replaces
an earthquake already running rather than adding to it, and the console closes
so you can see it. It only works in play, in Modernized.

### Inventory feedback and crouch scope (2026-09-28)

In Modernized gameplay, **[ / ]** open the temporary gadget **switcher** (centered
strip with Time to Kill's own HUD item icons (D08A3: jetpack,
Bio Mask and goggles; the medkit and held steroids are the project's own sprites) and green 3x5 Microfont charge); **Enter**
activates the currently selected gadget (whether or not the strip is showing).
Holding Enter activates at most once. Empty inventory stays silent. Direct keys
**M / J / B / N** select and use medkit / jetpack / Bio Mask / night vision **without**
opening the switcher (**M** shows centered `MEDKIT N%` when owned; **J** / **B** / **N**
show `JETPACK ON/OFF`, `BIO MASK ON/OFF`, `NIGHT VISION ON/OFF`). Bio Mask is TTK’s
own gadget — not scuba or boots. Underwater air still works automatically (no
`SCUBA GEAR ON` toast and no scuba item). Gold corner marks an active toggle.
Depletion falls back to the first usable gadget. Menus and released capture hide
the strip. Selector frame is locked at 50×60 with a −6px frame-only vertical
nudge. Existing custom bindings still apply. The Modernized view crosshair is
the project's own lime-green 9x9 crosshair (it replaced EDuke's CROSSHAIR tile
2523). It stays at least 18 pixels wide in small windows and scales with the
fitted game picture at larger sizes, with crisp edges. **I** still toggles it.
The selector frame is the project's own metal frame. See
[session findings](documentation/51-session-inventory-crosshair.md).

**Mission items (D08A5).** **, / .** (comma and period, the < and > keys) open
the mission inventory in levels with mission items. It shows in place of the
gadget switcher: one framed slot per key, crystal, paper or jewel the level asks
for (the same list as the original Select inventory, without names the level
never uses: GOLD AND GUNS's skeleton key, a second skeleton key in MINER 69ER
and in FAMILY JEWELS, D08A48), with items you have not
found yet as dim gray silhouettes, and "MISSION" and found/total at the bottom
(green when everything is found). The selected slot's frame is blue, and a card
at the top of the screen shows its name, type and FOUND or NOT FOUND YET. The
first press opens on the item you last looked at; then **.** moves to the next
item and **,** to the previous one (wrapping). It closes about 2.5 seconds after
your last press. **Enter** while it is open closes it and makes Duke try
to use the item shown (D08A18); no gadget is toggled. Standing at the lock that
takes it (a card reader, a key door, a crystal holder or receptacle), it does
exactly what **E** there does: Duke puts his weapon away, takes the item out and
uses it, and the original uses it up. Anywhere else, "CAN'T USE THIS HERE"
appears (in the cheat-message style) and nothing changes; an item you have not
found yet says "NOT FOUND YET". Once an item has been used at its lock
(D08A19), it keeps its full-color icon with a green tick in the strip and on
the card, the card says USED (in gold), it still counts toward found/total, and
Enter on it says "ALREADY USED". A reader or lock that has already taken its
item stays done: **E** there does nothing, as at every reader in the original
(D08A56; RESISTANCE IS FEUDAL's reader by the wheel used to take the used card
again and close what it had opened). This covers locks that take several items at
once too: DUKE HILL's bank vault takes all three papers and ticks each one
(D22H1). Saves and savestates keep this; a new level
starts clean.
Energy crystals tell where they are (D22H3). Crystals seated in the time
machine show NOT FOUND YET until you first come near the machine; then they
read IN THE MACHINE, with the green tick, and count toward found/total and
the level's MISSION ITEMS statistic. A crystal you put in a socket it must
come back out of (PIG FACTORY's wall socket) shows a steel up arrow and reads
IN A SOCKET. Enter on a crystal you are not holding says IN THE MACHINE, IN
THE WALL SOCKET or IN A SOCKET. **E** at an empty holder of the time machine
with no crystal in hand says "THE MACHINE NEEDS A CRYSTAL".
When you pick up a key card, crystal or other mission item, the mission
inventory opens on it for a moment with its card, in place of the original
text message (D22H3A, D22H3B). Items from a cheat (`dnstuff`) do not open it. OPTIONS > GAMEPLAY > MISSION PICKUPS OFF brings
the original message back instead (Comma/Period still open the list).
A key card an enemy carried can always be reached (D24W2, Modernized): if the
card was lost as its carrier died, it is dropped again there within a few
seconds, also in a save made before; if it fell far down a shaft and you do not
go and get it, it comes to where you stand after about 20 seconds; if it lies
where you cannot get at it, such as behind a closed door, it does so after you
have been close to it for about 12 seconds. An item you
have or have already used is never given again. **[ / ]** switch to the gadgets. The
gadget switcher itself shows gadgets only; its selected frame is now orange.
In a level without mission items (HOLY TERROR, GOLD AND GUNS and others),
**, / .** show an empty slot with "MISSION NONE" and the card "NO MISSION ITEMS"
(D08A48), and close the same way. Keyboard only for now. Vanilla is
unchanged; the original L1/R1 sidesteps that comma/period used to send are
unbound in Modernized (A/D strafe everywhere) and can be rebound.

**Colored key cards (D08A46).** In Modernized with the Polymorph world
renderer, key cards use Duke 3D's colors so the two cards of a level never
look alike: the first card of a level (Subway Security Key, Warehouse Key,
Gantry Key, Lab Key) stays blue, the second (Transport Room ID, Valve Key,
Valve Room Key) is red, on the floor, in Duke's hand and in the mission
inventory. A third card slot, used by no level of the campaign, would be
yellow. Doors and readers work exactly as before. The Classic renderer and
Vanilla keep every card blue.

**Colored Family Jewels (D08A45).** In Modernized with the Polymorph world
renderer, the three jewels of FAMILY JEWELS take the energy crystals'
colors instead of all being pink: the first is blue, the second green and
the third red, on the ground, in the mission inventory, in Duke's hand as
he sets them into the nuke-symbol wheel and in the wheel itself. Picking them up
works exactly as before. The Classic renderer and Vanilla keep them pink.

**Family Jewels in any order (D60).** In Modernized the nuke-symbol wheel in
FAMILY JEWELS takes the jewels in whatever order you find them: stand in front
of it and press **E** with any jewel, and Duke sets it in. Each jewel fills the
next socket, and the third one opens the way exactly as before. With more than
one jewel in hand, **E** picks one for you; to choose which, browse to it in
the mission inventory (**,** / **.**) and press **Enter**. The sockets and Duke's hand show the jewel that actually went in, and
savestates keep the order. You still need all three to open it. Vanilla keeps
the original rule: the wheel takes only the blue jewel, then the green one,
then the red one.

**Energy crystals in any order (D22H7).** In Modernized the crystal puzzles
of TIME TO KILL, OBEY OR DIE and PIG FACTORY take any crystal in any
receptacle or holder: stand in front of an empty one and press **E** with any
crystal, and Duke sets it in. The portal opens once every receptacle holds a
crystal, whatever the arrangement (in PIG FACTORY, once the valve has been
turned and all three crystals are back in the holders), and closes again if
you take one out. With more than one crystal, **E** puts in the crystal that
holder was made for if you have it, otherwise red, then green, then blue; to
choose, browse to a crystal in the mission inventory (**,** / **.**) and press
**Enter** in front of the holder. A crystal can also go back into any empty
start holder. Each holder shows the crystal that actually went in, the mission
inventory marks it USED, and savestates keep the arrangement. Duke's
lines in TIME TO KILL come at the first crystal and the last one, as before.
Vanilla keeps the original rule: each receptacle takes only its own color.

**Selected gadget on the HUD (D08A6).** In Modernized the gadget that **Enter**
will use always has its own box in the bottom right corner, just above
the ammo box, in the status bar's own style: the gadget's icon (a medkit case
for the medkit; the health box keeps its red cross) and its charge in the red HUD digits. Bright digits mean
the gadget is on; dim digits mean it is selected but off. The medkit is always
bright. The box changes as soon as you move to another gadget with **[ / ]**, even in flight or while firing; only **Enter** use it. If the jetpack is
on while another gadget is selected, its box moves one row higher; the Bio Mask
and goggles boxes show in their usual place left of the ammo box. With no
gadget, there is no box. Vanilla is unchanged.

Typed cheats stay silent until a completed result appears, horizontally centered
at the top of the screen. Partial, invalid and canceled entries display nothing.

### Crouch walking and running (Modernized)

With **CROUCH: MODERN** (the default; OPTIONS > GAMEPLAY > CUSTOMIZE STYLE, or
`run.py --crouch modern|original`), **hold Left Ctrl** or **tap C** to crouch,
then use **W/A/S/D** to move low in any direction. He moves at the running
pace while staying crouched; **hold Left Shift** for the slower crouch walk.
These follow your configured crouch and speed bindings. ALWAYS RUN and Caps Lock
work as they do while standing.
Walking and running use separate low animations. Running uses longer strides,
a stronger arm swing and brief airborne recovery; pressing or releasing the
speed modifier blends between the gaits. Both follow actual movement distance.
Sustained backwards movement stays in Modern crouch while the stance is active.
Duke keeps facing where you look, so you can strafe and back up while aiming
and firing as usual;
held still he holds the original one-knee kneel, blending into the crouch walk
when you move and back to the kneel when you stop. He stops at walls and blocking
objects, and stands up when you release Ctrl where there is room. Standing walks and Modern crouch walks can leave ledges without jumping:
Duke falls when support ends, using the original gravity and landing. This includes
walking off dumpsters and crates; it does not let pushed objects cross their safe
edges. Released where there is no room to stand, he stays low and W/A/S/D keep
crouch walking (never the roll) until there is room, then he stands. **CROUCH:
ORIGINAL** keeps the original roll on crouch plus a direction. Vanilla always rolls.
With **CROUCH: MODERN**, holding Ctrl in the air starts crouch on a
soft touchdown: keep a direction held to crouch walk, or release the direction
to kneel. The flight pose blends into crouch without a recovery wait. Hard
landings still finish their recovery; pressing Ctrl only after landing keeps
the existing ground transition.
In first person, Modern crouching keeps the knife, axe, crossbow, pipe bomb,
Holy Hand Grenade and dynamite in their standing view positions while kneeling
and crouch walking; their throw and reload motions still play.
Modern crouching also works in shallow and mid-depth water while Duke is
walking on the bottom, with either SWIMMING setting. Hold Ctrl to kneel or
crouch walk; release to stand when there is room. Surface swimming and
underwater swimming keep their usual controls, including Ctrl to dive.
The gait is built from your disc when the game is built (no extra files to fetch).
Known limits: no footstep sounds while crouch walking, and diagonals use
the nearest of the four directions' animations. The accepted walk/run poses
were authored on Duke's skeleton after study of the supplied MGS references.
Duke's retail fingers remain closed.
See [the accepted movement record](documentation/286-d08k13-d08k14-crouch-movement.md)
for the local animation preview and verification limits.

## First-person body presentation (D36J5)

Modernized first person shows legs during movement, jumps, climbing, swimming,
jetpack flight and interactions such as toilet use, without the torso. FIRST-PERSON LEGS in OPTIONS > ADVANCED defaults On. Off
restores the no-body view while keeping arms, weapons, held items and Q/door
kicks. Third person, reflected Duke and Vanilla retain their existing presentation.

D36H5 gives climbing, mantling and interaction gestures a dedicated first-person
arm pose. Hands stay at their original contact points while shoulders and
elbows are posed for the eye view, so shoulder ends continue out of frame.
D36H7 lets the hidden shoulder move modestly toward distant
contacts to reduce arm stretching. Hands stay on their targets; very distant
contacts can still require some extension.
The accepted traversal rig now also covers push/pull, use gestures and mirror
grooming, including toilets, vending machines, wheels, levers, cards, crystals
and statues. Weapon grips and controls stay the same. This presentation is
user-accepted; see [coverage, limits and the future-report guide](documentation/306-d36h5-interaction-arm-coverage.md).
If an arm looks wrong elsewhere, report the activity or current save slot.
The guide records how to reproduce, diagnose and extend the accepted solution.

For a one-launch developer comparison with the earlier visible-body policy:

```sh
DNTTK_FP_BODY=visible python3 recomp/tools/local/run.py
```

Only the exact value `visible` selects this full-body diagnostic comparison.
Omitted or empty uses the saved legs preference; `hidden` or unrecognized
nonempty values hide ordinary body parts. The comparison retains the
displaced-eye safety guard and does not save a setting. Normal launch:

```sh
python3 recomp/tools/local/run.py
```
