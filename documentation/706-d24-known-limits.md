# D24 - Known limits

Date: 2027-01-01. For version 0.1.0-beta.1, the first public release. Where nothing else is said, the
numbers were measured on candidate 8 (0.3.6), whose Linux program is the first alpha's byte for byte.

## What you need

- Your own disc image of the USA game (SLUS-00583): `.cue` with `.bin`, `.img` with `.ccd`, `.bin` or `.chd`.
- Linux: 64-bit, glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36 or later), OpenGL, about 450 MB free.
- Windows: 64-bit Windows 10 or 11, a graphics card with OpenGL 3.3, about 500 MB free. Both have been played on.

## Good to know

- The first start sets the game up from your disc. It takes some minutes, once: about 3 to 6 in our tests. You can stop
  it; it goes on at the next start. Later starts go straight in.
- Saves and settings are kept outside the download, so you can replace it with a newer version.
- Saves made with an older build of this project open in this version. Saves made in this version may not open in an older
  build. Copy your saves first if you use both.
- Windows may say that it protected your PC, because the program is not signed. Choose "More info", then "Run anyway".
- The Flatpak has no network access and sees only the disc image or folder you choose. A `.cue` alone does not work there:
  choose the `.bin`, `.img` or `.chd`, or the whole folder.

## New in 0.1.0-beta.1

- The game looks for new versions once a day and can install them with one press (not the Flatpak). OPTIONS > UPDATES turns it off.
- The Freezethrower works as in Duke 3D. STREAMER MODE has a free song in the intro.
- Mantling no longer loses its hold, and the camera no longer jumps at the top.
- Gaps, wrong textures and missing water repaired in several levels.

## New in 0.1.0-alpha.4

- Duke runs by default on the keyboard; Shift walks. ALWAYS RUN (OPTIONS > GAMEPLAY) turns it around, Caps Lock switches until you quit. Gamepads are as before.
- The Buffalo Rifle and the Crossbow fire at once with WEAPON FEEL: RETRO, and a quick click while Duke lowers the gun is no longer lost.
- The left stick moves one step for one push in the menus. A lean, a light touch or a worn stick no longer changes options.
- The curb in the first alley (levels TIME TO KILL, OBEY OR DIE and PIG FACTORY) runs through, and so does the rail in TIME TO KILL's secret pipe tunnel.
- When Windows refuses to run a part of the game, the setup says what stopped it and keeps what is finished.

## New in 0.1.0-alpha.3

- The Windows setup waits for an antivirus program that checks its files, and names files that are missing. The game itself is that of alpha 2.

## New in 0.1.0-alpha.2

- PLAY STYLE has SOURCE: precise starts and stops, jumps without a wind-up, and climbing by itself. MODERN stays the default.
- GRAB has AUTO CLIMB, for any style: walking into a ledge or crate climbs it without a key.
- POWER SAVER (OPTIONS > ADVANCED > PERFORMANCE) for a laptop on a small USB-C supply.
- With GRAB: AUTO and AUTO CLIMB, a direction catches chains, poles and climbing walls in the air too, not only ladders and ledges.
- The automatic grab works alike with every gun: the big ones drop out of view while Duke already climbs, and the sidearm comes up. Without sidearm ammo they must be put away first.
- Grab takes hold of pushable objects from any approach.
- FRAME RATE warns when a choice goes over 240 pictures a second.
- Fixed or changed after the first reports: a freeze of some seconds after a start, the view through the ceiling in level 1's crate room, a
  crash while the Windows program ended, and a mission item that a dead enemy did not leave.

## Known limits, all systems

- FRAME RATE: UNLIMITED is only for testing and says so. It and FRAME RATE: DISPLAY on a monitor over 240 Hz (the menu warns) can stutter. Choose 240 or less.
- A mouse that reports more than 4000 times a second: the view no longer stands still and jumps (measured here, not yet confirmed on Windows 11), but
  so many reports take computing time outside the game. If it is not smooth, choose 1000 to 4000 for the mouse.
- Short stalls of up to half a second with a gap in the sound: on a laptop whose power supply is too small the processor brakes hard. The game says
  so when it sees it. Use POWER SAVER, or under Proton the system's own power-saver profile. If it stalls without that notice, send the logs folder.
- SOURCE: Duke runs off edges more easily, and a jump pressed right after starting to run is shorter. Lifts, conveyors, water, ladders and the
  jetpack were not tried with it, and neither was a whole level.
- AUTO CLIMB: running along a ledge straight into another one climbs that one. He walks on after a climb while the key is held.

- A disc image that was cut off is refused as "not a raw PlayStation disc image" instead of incomplete. Make the image again.
- LEVEL SELECT (the page the level cheat opens) shows the names of the levels but no pictures.
- Processor cost and smoothness against the build before the release: about level at 60; at 240 about 3 percent more processor
  time and more slightly late pictures (17.7 a minute instead of 9.7). That is over our own limits; lava and the movies cost the most.
- If the game crawls at FRAME RATE 240 (weak or missing graphics card), choose 60. Drawing can take the time the game needs.
- FRAME RATE set to unlimited still picks its pictures the old way: under load it may repeat a picture where the fixed rates no
  longer do.
- After a load at high frame rates the picture can flash black for up to about a quarter of a second. Older than this release.
- In level 1 a hard-edged lighter patch can show on grass and walls near the start, changing between red and yellow. Probably the glow of the traffic lights.
- Without a graphics driver the game is drawn by the processor and nearly stands still at the title on some systems. A notice says so. Install the driver.
- Starting without a graphics driver under Linux: if OpenGL is missing altogether, a window names the packages to install.

## Known limits, Windows

- Smart App Control: tried on one virtual machine only. Its answer for a file can change from one hour to the next.
- A changed setting can be gone at the next start if another program (an antivirus) holds the settings file at that
  moment. The same could happen to a new best time (read in the code, not seen). Changing any setting again writes them all.
- On computers of a company or a school, a rule of Microsoft Defender can stop the
  finished game, because it was made on that computer a moment ago and nobody else
  has it (rule "Block executable files from running unless they meet a prevalence,
  age, or trusted list criterion"). Only the person who looks after the computer
  can change that.
- An antivirus program can hold or remove files of the download while the setup works ([note 719](719-d24w9-antivirus-and-setup.md)). The setup waits up to about three minutes and goes on by itself. If it says
  that files are missing, unpack the .zip again into a new folder; if they go missing again, look in the antivirus program's history. Tried on Windows 11 with Microsoft Defender (normal settings), Avast Free and Malwarebytes. Avast holds the unknown programs until the player allows them; the others said nothing. Some programs on VirusTotal guess that a new, unsigned program is harmful.
- In-between pictures cost more processor time than on Linux.
- POWER SAVER has not been tried on a real Windows computer.
- One Windows 11 player had hitches for about 20 seconds after switching back to the game. Not repeated here; some causes were removed.
- A pause of about half a second was seen as level 1 appears, under Proton and Wine on a busy computer. On a quiet computer it did not come back.

## Known limits, Wine and Proton

- Tested: Proton 11.0 and Wine 9.0 with candidate 8, Proton 10.0 with an earlier one; 0.1.0-alpha.1 passed one first start under
  Wine. Other versions: unknown. We recommend Proton.
- Wine 9.0 with an NVIDIA card reports a 240 Hz display as 50 Hz, so AUTO and 240 show 50 pictures a second.
- Wine 9.0: installing a newer version over an older one does not work, because this Wine lacks a Windows function. The old version should stay (not tried).
  Proton 9 and later have that function. On Linux, the Linux downloads are the simplest choice.
- Wine 9.0: exclusive fullscreen took more than two minutes to appear. Leave WINDOW alone or use F11 (borderless). The game also stands still
  for 5 to 8 seconds once at every start.
- POWER SAVER cannot reach the system under Proton. Use the launch option in the manual.
- Proton sometimes refuses to start a helper program (about 1 in 500 to 1000 starts). The setup tries again by itself.

## Not tested

| What | State |
|---|---|
| Controllers | Two PlayStation controllers worked for Windows testers of the first alpha. Others: not tested |
| Windows 10 | One tester played the first alpha on it. 0.1.0-alpha.2: not yet |
| Windows on a real graphics card | Two testers played the first alpha, both on NVIDIA cards. 0.1.0-alpha.2 ran under Proton only |
| Speed on Windows itself | Not measured |
| AMD and Intel graphics cards | Not tested. All real-card runs were on one NVIDIA card |
| AMD processors, ARM | Not tested |
| macOS | No download exists and nothing was tried |
| Sleep and wake of a laptop | Only imitated by stopping the game for a time |
| Antivirus programs other than Microsoft Defender, Avast Free and Malwarebytes | Not tested |
| Double-click, software center, file dialogs, taskbar icon and fullscreen on a normal Linux desktop | Not tried by a person. The Flatpak was tried in a small test desktop only |
| Long play from start to end | The whole game was played through on Linux while this version was made, not with a download |

## What testers can help with most

1. Your system: Windows or Linux version, graphics card, controller. Did the setup finish, and how long did it take?
2. Double-click start, the file dialogs, the icon, sound, fullscreen (F11).
3. A controller, wired and wireless, with vibration.
4. Save, quit, start again, load.
5. Put the computer to sleep in play and wake it.
6. A real evening of play. Note the level and the moment when something looks wrong or slow.
