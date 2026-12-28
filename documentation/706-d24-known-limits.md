# D24 - Known limits of the first alpha

Date: 2026-12-28. For version 0.1.0-alpha.1, for players and testers. No download is published yet. The numbers were measured on
candidate 8 (0.3.6), whose Linux program is the same byte for byte.

## What you need

- Your own disc image of the USA game (SLUS-00583): `.cue` with `.bin`, `.img` with `.ccd`, `.bin` or `.chd`.
- Linux: 64-bit, glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36 or later), OpenGL, about 450 MB free.
- Windows: 64-bit Windows 10 or 11, a graphics card with OpenGL 3.3, about 500 MB free. Windows 10 is meant to work but nobody has tried it.

## Good to know

- The first start sets the game up from your disc. It takes some minutes, once: about 3 to 6 in our tests. You can stop
  it; it goes on at the next start. Later starts go straight in.
- Saves and settings are kept outside the download, so you can replace it with a newer version.
- Saves made with an older build of this project open in the alpha. Saves made in the alpha do not open in the older
  build. Copy your saves first if you use both.
- Windows may say that it protected your PC, because the program is not signed. Choose "More info", then "Run anyway".
- The Flatpak has no network access and sees only the disc image or folder you choose. A `.cue` alone does not work there:
  choose the `.bin`, `.img` or `.chd`, or the whole folder.

## Known limits, all systems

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

- A changed setting can be gone at the next start if another program (an antivirus) holds the settings file at that
  moment. The same could happen to a new best time (read in the code, not seen). Changing any setting again writes them all.
- In-between pictures cost more processor time than on Linux.
- A pause of about half a second was seen as level 1 appears, under Proton and Wine on a busy computer. On a quiet computer it did not come back.

## Known limits, Wine and Proton

- Tested: Proton 11.0 and Wine 9.0 with candidate 8, Proton 10.0 with an earlier one; 0.1.0-alpha.1 passed one first start under
  Wine. Other versions: unknown. We recommend Proton.
- Wine 9.0 with an NVIDIA card reports a 240 Hz display as 50 Hz, so AUTO and 240 show 50 pictures a second.
- Wine 9.0: exclusive fullscreen took more than two minutes to appear. Leave WINDOW alone or use F11 (borderless). The game also stands still
  for 5 to 8 seconds once at every start.
- Proton sometimes refuses to start a helper program (about 1 in 500 to 1000 starts). The setup tries again by itself.

## Not tested

| What | State |
|---|---|
| Controllers | Not tested with any download, on any system |
| Windows 10 | Not tested |
| Windows on a real graphics card | Not tested. Windows 11 ran only in a virtual machine with software drawing |
| Speed on Windows itself | Not measured |
| AMD and Intel graphics cards | Not tested. All real-card runs were on one NVIDIA card |
| AMD processors, ARM | Not tested |
| macOS | No download exists and nothing was tried |
| Sleep and wake of a laptop | Only imitated by stopping the game for a time |
| Real antivirus programs other than Windows' own | Only a stand-in that holds files open |
| Double-click, software center, file dialogs, taskbar icon and fullscreen on a normal Linux desktop | Not tried by a person. The Flatpak was tried in a small test desktop only |
| Long play from start to end | Not done with the downloads. All 21 levels were loaded and walked in for ten seconds |

## What testers can help with most

1. Your system: Windows or Linux version, graphics card, controller. Did the setup finish, and how long did it take?
2. Double-click start, the file dialogs, the icon, sound, fullscreen (F11).
3. A controller, wired and wireless, with vibration.
4. Save, quit, start again, load.
5. Put the computer to sleep in play and wake it.
6. A real evening of play. Note the level and the moment when something looks wrong or slow.
