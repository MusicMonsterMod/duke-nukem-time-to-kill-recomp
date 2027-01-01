<p align="center">
  <img src=".github/readme/banner-poster.jpg" alt="Duke Nukem: Time to Kill - Recompiled. Duke fires in a Los Angeles street as an explosion goes off behind a burnt-out car, with a giant red-eyed pig cop up front." width="100%">
</p>

<p align="center">
  <a href="https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp/actions/workflows/ci.yml"><img src="https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <img src="https://img.shields.io/badge/platform-Linux-2b7bb9" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/platform-Windows-0078d4" alt="Platform: Windows">
  <img src="https://img.shields.io/badge/disc-SLUS--00583%20(USA)-555" alt="Disc: SLUS-00583 (USA)">
  <a href="https://recomp.fyi/game/duke-nukem-time-to-kill-ps1"><img src="https://img.shields.io/badge/recomp.board-listed-c8102e?labelColor=1a1a1a" alt="Listed on recomp.board"></a>
  <a href="https://playported.com/ports/961-duke-nukem-time-to-kill/"><img src="https://playported.com/badge.svg" alt="Listed on PlayPorted"></a>
</p>

# <img src=".github/readme/icon.png" alt="Game icon: Duke in his red tank top and sunglasses" width="64" align="center">&nbsp; Duke Nukem: Time to Kill - Recompiled

**Duke's 1998 PlayStation adventure is a PC game now.** First or third person,
mouse aim or gamepad, widescreen, up to 240 frames a second, with dynamic
lighting, a jetpack and a level map.

It is not an emulator. The game is rebuilt from your own disc into a native
program, with a renderer, controls, cameras and menus of its own on top.

**No game data is included.** You need your own USA disc, SLUS-00583. The
European disc (SLES-01515) is a different release and will not work.

<p align="center"><a href="https://youtu.be/Mg3keRWQptM"><img src="https://i.ytimg.com/vi/Mg3keRWQptM/maxresdefault.jpg" alt="Out now on PC. Watch the launch video on YouTube: Duke Nukem: Time to Kill in first person" width="100%"></a></p>
<p align="center"><strong>Out now!</strong> Real gameplay, a whole level in one go. <a href="https://youtu.be/Mg3keRWQptM">&#9654; Watch it on YouTube</a></p>

<p align="center">
  <a href="https://youtu.be/CgNDSR__zJg"><img src="https://i.ytimg.com/vi/CgNDSR__zJg/maxresdefault.jpg" alt="Watch the first look on YouTube" width="49%"></a>
  <a href="https://youtu.be/R6r6AKJ87KI"><img src="https://i.ytimg.com/vi/R6r6AKJ87KI/maxresdefault.jpg" alt="Watch THE OLD WEST in first person on YouTube" width="49%"></a>
</p>
<p align="center"><strong>More to watch:</strong> <a href="https://youtu.be/CgNDSR__zJg">the first look</a> (damn, 40,000 views in its first week, lookin' good!) and <a href="https://youtu.be/R6r6AKJ87KI">THE OLD WEST</a>.</p>

[Install and play](#install-and-play) | [Controls](#controls) | [Build it](#build-it-yourself) | [Game manual](MANUAL.md) | [Status](documentation/00-status.md) | [Job board](MODERNIZATION_JOBS.md) | [Documentation](documentation/README.md)

## Install and play

**[Download the newest version](https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp/releases)** for Windows or Linux. There are no tools to
install and no commands to type.

**This is a beta.** It is still in development and there will be bugs. If you find one,
[tell me](https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp/issues).

**You need** your own disc image of the USA game, SLUS-00583 (`.cue` with
`.bin`, `.img` with `.ccd`, `.bin` or `.chd`); 64-bit Windows 10 or 11, or 64-bit
Linux with glibc 2.35 or newer; a graphics card with OpenGL 3.3; and about 500 MB
free.

The first start sets the game up from your disc. It takes a few minutes, once.

### Windows

1. Download the `Windows-x64.zip` and unpack the whole folder.
2. Put your disc image in the folder `game` inside it.
3. Start `duke-ttk`.

<details>
<summary><b>Windows shows a warning, or a file is missing</b></summary>

| What you see | What to do |
| --- | --- |
| **Windows protected your PC** | The program is not signed, and Windows does not know it yet. If it came from this project's page: **More info**, then **Run anyway**. |
| **Smart App Control blocked an app that may be unsafe**, or **Part of this app has been blocked** | Only some Windows 11 PCs. It has no "Run anyway", cannot allow a single program, and "Unblock" does not help. Its answer can change, so try again later. Otherwise the choice is yours: leave it on and do not play on that PC, or turn it off (**Windows Security**, **App & browser control**, **Smart App Control settings**). Off lowers the protection of the whole PC, not only for this game. An up-to-date Windows 11 can turn it on again; an older one may need a reset for that. |
| **Avast: "Hmm... This needs a closer look"** | Avast does not know the program yet and holds it. To play right away: **More options**, **Open anyway**, and **Open anyway** once more. It asks this for more than one file of the game, and it may ask again later, also after an update. The steps are below. |
| **Microsoft Defender: "Threats found"**, or a program of the game is gone | Defender took one of the game's files for harmful. As far as I know this is a wrong guess, but do not run the game if you are unsure. Details below. |
| **Files of this program are missing** | Unpack the download again into a new folder. If they go missing again, look in your antivirus program's history. Never download single `.dll` files from a website. |

<details>
<summary>Avast: what you see and what to click</summary>

![The three Avast windows, with the buttons to click marked](.github/readme/avast-open-anyway.png)

1. Before its message, Avast may try the game out in a window marked
   "Avast CyberCapture". The game can show an error page there. Leave it alone,
   it closes by itself.
2. "Hmm... This needs a closer look": **More options**, then **Open anyway**.
3. "Are you sure?": **Open anyway**.
4. The same question comes for `psxrecomp-game.exe` during the setup, and after an
   update for `Duke_Nukem__Time_to_Kill_Recompiled.exe`. The setup waits for your
   answer and then goes on. A check can take a few minutes.
5. If "Suspicious file detected" lies over the running game, it is only a check.
   In my tests it closed by itself.

Did you click **Move to Quarantine**? In Avast: **Protection**, **Quarantine**, the
three dots beside the file, **Restore**. Or unpack the download again.

Avast says this about programs that few people use. It is not the name of a virus.
If Avast does name one, do not click it away: please report it to me with that name.
An antivirus program may send files it does not know to its maker. Whether it does
is a setting of that program. I tested with Avast Free 26.12, set to ask before it
sends anything; with its original settings the windows may look different.

</details>

<details>
<summary>Microsoft Defender names or removes a file of the game</summary>

Some of the game's programs have been reported as `Trojan:Win32/Wacatac.B!ml`.
As far as I know, this is a guess by a computer model about a program that is new
and not signed, and not a known virus that was found in it. Microsoft does not
say how it comes to this name, so I cannot prove that to you. The source code is
here for anyone to read.

**If you are unsure, do not run the game.** Leave the file where Defender put it and
delete the game's folder. Leave your protection switched on in any case.

To see what happened:

1. Open **Windows Security** from the Start menu.
2. **Virus & threat protection**, then **Protection history**.
3. Click the newest entry and answer **Yes** when Windows asks. Under "Affected
   items" is the file, and **Learn more** opens Microsoft's page with the name.
   Is the file not from the game's folder? Then it is not about this game: leave it
   to Defender.

If you have decided to trust the game:

1. Did you get it from this project's release page? If not, delete it and stop here.
2. The entry says **Threat quarantined**: **Actions**, **Restore**, **Yes**. That puts
   back this one file and nothing else. Defender goes on watching everything else.
3. The entry says something else and has no **Actions**: the file was stopped before it
   was saved, and there is nothing to restore. Please tell me.
4. An update brings new files, so the question can come back.

Is it a different name, or a file that is not in the download? Do not restore it,
and please report it to me with that name.

</details>

</details>

### Linux

Pick one of three. All three are the same game.

| Download | How to start it |
| --- | --- |
| **`.AppImage`**: one file, nothing to install | Put your disc image in a folder named `game` beside it. Allow it to run (right-click, **Properties**, **Permissions**), then double-click it. |
| **`.flatpak`**: installs like an app | Open it with your software center, or use the command below. Start the game from your applications menu and choose your disc image. |
| **`.tar.gz`**: the plain program in a folder | Unpack it, put your disc image in the folder `game` inside it, and start `duke-ttk`. |

<details>
<summary><b>The same with commands</b></summary>

**AppImage**

```bash
chmod +x Duke-Nukem-Time-to-Kill-Recompiled-*-Linux-x64.AppImage
./Duke-Nukem-Time-to-Kill-Recompiled-*-Linux-x64.AppImage
```

**Flatpak** (it gets its runtime from Flathub, so the first time downloads more):

```bash
flatpak install --user ./Duke-Nukem-Time-to-Kill-Recompiled-*-Linux-x64.flatpak
flatpak run io.github.musicmonstermod.DukeTTKRecomp
```

**The plain program**

```bash
tar xzf Duke-Nukem-Time-to-Kill-Recompiled-*-Linux-x64.tar.gz
cd duke-ttk-recomp
# put your disc image in the folder game, then:
./duke-ttk
```

Saves and settings are in `~/.local/share/duke-ttk-recomp`, and in
`~/.var/app/io.github.musicmonstermod.DukeTTKRecomp` for the Flatpak.

</details>

`README.txt` in the download has the whole guide. Updating by hand: replace the
folder; saves and settings are kept outside it. More: [known limits](documentation/706-d24-known-limits.md),
and [what I measured about Smart App Control](documentation/724-d24y-smart-app-control.md).

### Updates

From the beta on, the game tells you when there is a new version. Once a day, on
the title screen, it reads one small text file from this project's page. If there
is something new, it shows what, and you choose: update, later, or skip this version.

<details>
<summary><b>How an update works, and what it sends</b></summary>

Press **UPDATE**, and the game downloads the new version, checks that it really is
mine, and starts again with it. Your old version stays until the new one has worked.
Your saves, memory cards, settings and disc image stay as they are.

- **Windows**: the game updates itself.
- **Linux, AppImage and `.tar.gz`**: the game updates itself.
- **Linux, Flatpak**: the game does not ask. Download the new `.flatpak` and install it
  the same way; your saves stay.

The question sends nothing about you or your computer. As with any website, the
server sees your internet address. The first time you play, a page lets you
keep this on or turn it off. **OPTIONS**, **UPDATES** changes it later.

</details>

## Controls

**W A S D** and the mouse, **E** to climb and use, **P** for first or third person,
**F6** and **F9** to save and load.

<details>
<summary><b>All the main keys</b></summary>

| Key | What it does |
| --- | --- |
| **W A S D** and mouse | Move and look |
| **Left click** | Fire |
| **Space** / **Ctrl** | Jump / crouch |
| **Shift** / **Caps Lock** | Hold to walk / switch between running and walking |
| **E** | Use / mantle |
| **Q** | Kick |
| **1** to **0** | Weapons |
| **[** / **]**, then **Enter** | Pick a gadget, then use it |
| **,** / **.**, then **Enter** | Pick a mission item (keys, crystals, jewels), then use it |
| **P** | First person or third person |
| **H** | Change the third-person camera |
| **J** | Jetpack |
| **Tab** | Map |
| **F6** / **F9** | Quick save / quick load |
| **Esc** | Pause |

</details>

To see or change every key, open **OPTIONS > CONTROLS > KEY BINDINGS** in the
game. Controllers work too, and have their own list there.

## What's new since 1998

The project started on September 27, 2026 with one goal: Time to Kill on a PC,
built from the disc, without emulating it. The first level ran within days.
Then it got out of hand:

- **First or third person**, with Duke's own arms and legs, and a camera that stays out of walls.
- **Modern controls**: WASD and mouse aim, or a gamepad.
- **Up to 240 frames a second**, in widescreen, with live lights and shadows.
- **Climbing, swimming and a jetpack** that flies like Duke 3D's.
- **Repaired levels**, a level map, and new menus.

<details>
<summary><b>The whole list</b></summary>

- **Modern controls.** WASD moves Duke relative to the camera, the mouse turns
  the camera, and aiming is independent of both. Full controller support.
  Duke runs by default (OPTIONS > GAMEPLAY > ALWAYS RUN), with Duke 3D-style
  weapon and item keys, a quick kick and an inventory switcher.
- **Three play styles.** Move like it's 1998, like a modern PC game, or like
  Half-Life 2. See [Pick how Duke moves](#pick-how-duke-moves).
- **Repaired levels.** Tears closed, wrong textures put right and missing
  pieces filled in. See [Fixing what 1998 left broken](#fixing-what-1998-left-broken).
- **First person.** A complete eye view with Duke's own arms and legs, weapons
  framed to the crosshair, hands that reach for switches, ladders and ledges,
  and first-person swimming, climbing and jetpack flight.
- **A new third-person camera.** An orbiting camera that stays out of walls,
  shoulder and distance options, free look on the middle mouse button.
- **High frame rates.** The game still thinks at its own pace, but the picture
  is redrawn for every display refresh, up to 240 a second, with the newest
  mouse look in every frame.
- **Polymorph, a new renderer.** Every wall, prop and character goes through
  one geometry path at every distance, the PC decides what is in view for a
  longer draw distance, and frames nobody sees are never drawn. It switches
  live with the original's renderer, mid-level, from the options.
- **Lighting.** ENHANCED and RELIT lighting: street lamps, fire, lava, muzzle
  flashes and explosions light the level, with live shadows and glows.
- **Traversal.** Mantling, crouching, modern ladders, swimming at your own
  pace, wall backflips, and a jetpack that flies like Duke 3D's.
- **A level map on Tab.** A Duke 3D-style automap, new to Time to Kill: lines
  over the view, or the full textured map. It shows rooms above and below
  story by story, fills in as you explore, and zooms on - and =.
- **New menus.** Title, pause, options, death and statistics pages,
  redrawn by the port and answering at once.
- **Things the disc was hiding.** A level atlas mapped every room of every
  level. It turned up 132 unused audio files and two unfinished levels that
  never made the game. One of them is Commando Duke's own map; until now his
  costume was only known from multiplayer. I may return to both levels after
  release.
- **Extras.** Duke 3D-style security monitors, the classic
  cheats, a console with level select and item spawning, and a playable saloon
  piano.

</details>

### Pick how Duke moves

**OPTIONS > GAMEPLAY > PLAY STYLE**, at any time, also in the middle of a level:

| Style | For | How it feels |
| --- | --- | --- |
| **CLASSIC** | Purists | Third person, tank controls and the original camera: Duke moves, turns and aims as he did in 1998. Best with a controller. |
| **MODERN** (default) | Most people | The same game brought up to date: mouse aiming, jumps you can steer, quicker climbing, a brisk walk. |
| **SOURCE** | Half-Life 2 and Counter-Strike players | He starts and stops at once, walks at Half-Life 2's pace, jumps with its gravity, and climbs what you walk into. |

CUSTOMIZE STYLE, right below it, lets you mix your own.

<details>
<summary><b>Why is there no Duke Nukem 3D style?</b></summary>

I get asked this a lot, and I did
plan one. Then I measured it. At the same scale, Duke 3D runs 2.2 times as fast
as Time to Kill. Even its walk is faster than Duke's full run here. These
levels, their gaps and their enemies were built for the slower pace, and at
Duke 3D speed they no longer fit. Half-Life 2 and Counter-Strike run at close
to Time to Kill's own pace, so SOURCE makes Duke quick to react without
breaking the levels. What did fit from Duke 3D is in the game: the jetpack
mechanics, the weapon and item keys, and the automap. The numbers are in the
[Duke 3D study](documentation/691-d08ai-duke3d-style-scope.md) and the
[Source study](documentation/709-d08ak-source-movement-research.md).

</details>

**Want to feel the difference?** Press **Esc**, open **OPTIONS > GAMEPLAY > PLAY
STYLE**, pick **SOURCE** and choose CONFIRM. It works right where you stand, and
you can go back the same way.

### Fixing what 1998 left broken

The original levels have mistakes that a blurry TV used to hide. In high
resolution, from any angle, you see them all. To learn how the levels were
built, I measured all 790 rooms of the campaign, and I repair them by the
designers' own rules, so a fix looks like it was always there.

<details>
<summary><b>What gets repaired</b></summary>

- **Tears and holes.** Sky no longer shows through solid roofs, vaults and cave
  ceilings, and the open bands where grille floors meet walls are closed.
- **Wrong textures.** 134 wall faces in DUKE HILL and HOG HEAVEN alone line up
  again: broken brick courses, stray pixels on parapets, a gable built from
  the wrong tiles, a tree with its top drawn twice.
- **Missing pieces.** Pools in PIG FACTORY have their whole water surface, and
  the Los Angeles street lamps have tops.
- **Models with holes.** Weapons, cars and other objects no longer lose parts
  when you see them from a new angle.

The repairs are made with the textures on your own disc, while the game sets
itself up or runs. The disc image is never changed, and Vanilla still shows
the levels as they shipped. If you spot one I missed, please
[tell me](https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp/issues).

</details>

More than 700 jobs are finished. The [job board](MODERNIZATION_JOBS.md) has
every one, with what was done and how it was checked.

## See it running

Every picture is from this build, at 1024x576.

<p align="center"><img src=".github/readme/light-lava.jpg" alt="First person in the GOLD AND GUNS mine: the lava pit lights the walls and ceiling"></p>
<p align="center"><em>RELIT lighting in first person: the lava pit lights the mine in GOLD AND GUNS.</em></p>

| First person | Third person |
| --- | --- |
| ![First person: Los Angeles at night, the street lamps lit](.github/readme/fp-1.jpg) | ![Third person: Duke in the Rome arena under fire](.github/readme/tp-1.jpg) |
| ![First person: a temple in Ancient Rome](.github/readme/fp-2.jpg) | ![Third person: an Old West street at sunset](.github/readme/tp-2.jpg) |

### Four eras, four outfits

<table>
  <tr>
    <th align="center" width="25%">Los Angeles</th>
    <th align="center" width="25%">The Old West</th>
    <th align="center" width="25%">Medieval</th>
    <th align="center" width="25%">Ancient Rome</th>
  </tr>
  <tr>
    <td align="center" width="25%"><img src=".github/readme/duke-la.jpg" alt="Duke in Los Angeles" width="180"></td>
    <td align="center" width="25%"><img src=".github/readme/duke-west.jpg" alt="Duke in the Old West" width="180"></td>
    <td align="center" width="25%"><img src=".github/readme/duke-medieval.jpg" alt="Duke in the Middle Ages" width="180"></td>
    <td align="center" width="25%"><img src=".github/readme/duke-rome.jpg" alt="Duke in Ancient Rome" width="180"></td>
  </tr>
</table>

### Original art

Drawn for this project in Time to Kill's style: ammo counters, animated for
the Crossbow, Desert Eagle, Energy Weapon, Laser Gatling and Freezer, and
mission-item and gadget icons.

<p align="center"><img src=".github/readme/original-art.gif" alt="Ammo counters for the Crossbow, Desert Eagle, Shotgun, Energy Weapon, Laser Gatling, Freezer, RPG and Dynamite, above an energy crystal, three Family Jewels, the skeleton key, a keycard, the medkit and the invincibility icon"></p>

## The way you remember it, or the way I play it

**Want it to be 1998 again?** Open **OPTIONS > GAMEPLAY > PLAY STYLE**, pick **CLASSIC**
and choose CONFIRM. Third person with the original camera, tank controls, and the
original aiming, jumps and climbing. You keep the sharp widescreen picture, the lights, the new menus and quick
saves. It is the best way to play the old way, and you can switch back at any time.

<details>
<summary><b>For purists: Vanilla, the untouched original</b></summary>

Vanilla also brings back the original picture, menus and memory card screens, with none
of the extras. It is for one launch: add `--vanilla` when you start the game.

| Download | Command |
| --- | --- |
| Windows | `duke-ttk.exe --vanilla` |
| AppImage | the name of the file, then `--vanilla` |
| Flatpak | `flatpak run io.github.musicmonstermod.DukeTTKRecomp --vanilla` |
| Linux `.tar.gz` | `./duke-ttk --vanilla` |
| Built from source | `python3 recomp/tools/local/run.py --vanilla` |

| | Vanilla | Modernized |
| --- | --- | --- |
| Controls | The original PlayStation layout | WASD, mouse camera and independent aiming; full controller support |
| View | The original third-person camera | Third person, or first person with Duke's own arms and legs |
| Display | 4:3, about 30 pictures a second | Widescreen up to 21:9, up to 4x resolution, a new picture every display refresh up to 240 |
| Graphics | The original look | GRAPHICS picks SIMPLE to ULTRA for your graphics card; ENHANCED or RELIT lighting; longer draw distance |
| Extras | None | Duke 3D-style keys, mantling, quick kick, level map, console |

</details>

## How it was made

I used AI tools all the way through this project, and I would rather just tell you.
They helped me write the code, work out how the 1998 game does things, and test it.

A lot of the art is my own work, made by hand. AI tools helped with some of the rest,
and I directed how it should look.

It was never one prompt and out came a game. It took more than three months. I decided
what to build and how it should feel, played it over and over, and sent things back
until they were right: how Duke grabs a ledge, how fast he walks, how the Freezethrower
fires. Before this release I played the whole game, start to finish.

The direction, the care and the attention to detail are mine. I hope you can feel
that when you play it.

## Build it yourself

Linux is where the game is made and tested most. The Windows version is new.

<details>
<summary><b>Build it on Linux</b></summary>

```bash
git clone --recurse-submodules https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp.git
cd duke-nukem-time-to-kill-recomp
python3 -m venv .venv
.venv/bin/pip install -r recomp/requirements-local.txt
```

Install the compiler, CMake and graphics prerequisites from the
[build instructions](documentation/04-build-and-run.md). Put your USA
SLUS-00583 dump in `game/` (`.cue`/`.bin`, CloneCD `.img`/`.ccd`/`.sub`, or a
raw MODE2/2352 image; everything in `game/` except its README is ignored by
Git). Then:

```bash
.venv/bin/python recomp/tools/local/build.py --jobs 4
python3 recomp/tools/local/run.py
```

The game starts in Modernized; `run.py --vanilla` plays the original for one
launch. The [manual](MANUAL.md) covers controls and options. For an
existing clone, run `git submodule update --init --recursive` first.

#### Optional: the optimized build

`build.py` makes the normal build, which is quick to rebuild. For the fastest
game, build it again with link-time and profile-guided optimization (LTO+PGO)
and install that executable. It is the one to use on older hardware: it is
how the game is played on an older laptop and on a low-power PC with integrated
graphics. It makes no compromise: the same game, features and settings, built
from the same source with the same math; only the speed changes. **The
downloads are this build.**

```bash
.venv/bin/python recomp/tools/local/optimized_build.py pgo
.venv/bin/python recomp/tools/local/optimized_build.py install --from pgo
```

`pgo` builds an instrumented game, plays it through a training route by itself
and rebuilds from what it measured (about 75 minutes the first time; `use`
rebuilds from the last training in about 9). Play it with the same `run.py`,
which prints which build it launches. `optimized_build.py install --restore`
puts the normal build back. Details in the
[build notes](documentation/554-d23ah-lto-pgo-build.md).

</details>

<details>
<summary><b>Build the Windows version</b></summary>

The Windows version is built on Linux, with
[llvm-mingw](https://github.com/mstorsjo/llvm-mingw) as the cross-compiler.
Building on Windows itself has not been tried. Building it needs Podman, CMake,
Wine for the test start, your disc in `game/`, and about 10 GB.

The first time, training builds play the game by themselves, so that the
compilers learn what runs most; allow about 2 hours. The
[release guide](documentation/705-d24-release-guide.md) has the steps. After
that, one command makes all four downloads, Windows and Linux, in about 20
minutes, and starts each one once:

```bash
.venv/bin/python recomp/tools/release/release.py
```

The Windows part alone is `recomp/tools/release/build_windows.py`.

</details>

## What is in here, and what is not

The port's own source is under [recomp/](recomp/): the title code, controls,
renderer work, patches, build tools and tests. The PSXRecomp framework and the
shared UI are pinned submodules; my framework changes live in one tracked
patch that the build applies. The build generates the game code from your disc
on your machine. No disc image, generated game code, save or extracted art is
distributed.

## Credits

- **Made by** Music Monster.
- **[PSXRecomp](https://github.com/RetroPortingToolKit/psxrecomp)**, the
  PlayStation static recompiler this port is built on, by Matthew Stanley (mstan)
  and the RetroPortingToolkit team (PolyForm Noncommercial 1.0.0). My framework
  changes are in `recomp/patches/time-to-kill-accepted-source.patch`. The components it
  credits, including PCSX-Redux's OpenBIOS (MIT) and libchdr (BSD-3-Clause), are
  listed in its
  [THIRD_PARTY_ATTRIBUTION.md](https://github.com/RetroPortingToolKit/psxrecomp/blob/master/THIRD_PARTY_ATTRIBUTION.md).
- **[Alexbeav's PS1 Recomps](https://github.com/alexbeavs-ps1-ports/psxrecomp-ports)**
  by Alexbeav: the PS1 recompilation ports and build kits
  this project follows. The `recomp/psxrecomp` submodule is pinned from Alexbeav's
  PSXRecomp fork ([Alexbeav/psxrecomp](https://github.com/Alexbeav/psxrecomp)).
- **[recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui)**, the shared
  launcher and in-game UI, by RetroPortingToolkit (MIT), pinned as `recomp/recomp-ui`.
- **[SDL3](https://github.com/libsdl-org/SDL)** (zlib): the window, sound and controllers.

<details>
<summary><b>Fonts, art, sounds and music</b></summary>

- **[3x5 Microfont](https://github.com/nimaid/microfont)** by nimaid (CC0 1.0):
  the Modernized inventory switcher digits.
- **[Anton](https://github.com/googlefonts/AntonFont)** by the Anton Project
  Authors and **[Barlow Condensed](https://github.com/jpt/barlow)** by the Barlow
  Project Authors (SIL Open Font License 1.1): the letters of the setup window.
- **Original UI art** by Music Monster, including the inventory frame,
  crosshair, mission-item icons, medkit, steroids, invincibility,
  invisibility, Double Duke, the challenge-item icon and the used-item tick.
  [UI art inventory](recomp/assets/ui/README.md).
- **Custom Bio Mask first-person mesh** by Music Monster.
- **Piano interpolation of "Grabbag" by Lee Jackson**, performed by
  Music Monster by ear, for the playable saloon piano. A
  free, non-commercial fan work; the composer's notices:

  > Grabbag (Duke Nukem Theme) - composed by Lee Jackson
  > Copyright ©1995 Lee Jackson. All rights reserved.
  >
  > Duke Nukem is © 1999-2011 Gearbox Software, LLC. All rights reserved.
  > Duke Nukem, the Duke Nukem nuclear symbol, Duke Nukem Forever, Gearbox
  > Software and the Gearbox logo are registered trademarks of Gearbox
  > Software, LLC in the U.S. and/or other countries and used here under
  > license.
- **Belfry bell audio**: adapted from [Creepy Bell Fx](https://pixabay.com/sound-effects/film-special-effects-creepy-bell-fx-246592/)
  by **IdoBerg**, under the Pixabay Content License.
- **Bio Mask audio**: adapted from [Gas Decompression](https://pixabay.com/sound-effects/film-special-effects-gas-decompression-329819/)
  by **CreatorsHome**, under the Pixabay Content License.
- **Streamer mode song**: "[F Standard Stoner Metal Track](https://freesound.org/people/soundfinder7/sounds/853609/)"
  by **soundfinder7** (Freesound, CC0 1.0). It replaces the licensed song in the intro when
  streamer mode is on. I edited it to fit the movie.
- **Night-vision audio**: adapted from [Old camera flash](https://pixabay.com/sound-effects/technology-old-camera-flash-6800/)
  by **MichelleGrobler** (Freesound), distributed through **freesound_community**
  on Pixabay under the Pixabay Content License.
  [Audio notes](recomp/assets/audio/README.md).
- **README images**: captured from this build. The banner is a poster I put
  together from captures of this build. Its title is set in Time to Kill's
  own Big and Medium Italic fonts, like the main menu.
- **Game icon** (window, taskbar, launcher and executable): my own capture
  from this build, composited by Music Monster with the public-domain
  ["KaBoom"](https://commons.wikimedia.org/wiki/File:KaBoom_(8248032542).jpg)
  photo by the U.S. Marine Corps behind Duke.

</details>

Third-party licenses remain applicable: the title scaffold has its license in
`recomp/LICENSE`; framework and UI dependencies keep their own licenses. The
root MIT notice does not relicense those dependencies.

## Disclaimer

An unofficial fan project, not affiliated with or endorsed by Gearbox, 3D
Realms, n-Space, GT Interactive or Sony. Duke Nukem and Time to Kill are
trademarks of their owners. The screenshots show the game running in this
port; any image will be removed at a rights holder's request.
