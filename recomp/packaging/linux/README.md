# Linux downloads (D24L)

One command makes the three downloads from a finished release folder (`recomp/tools/release/pack_release.py`) and
checks them:

    python3 recomp/packaging/linux/make_downloads.py --release RELEASE_FOLDER --output OUTPUT_FOLDER --disc DISC_FOLDER --date YYYY-MM-DD

It needs only podman and about 5 GB in `--cache` for the Flatpak SDK. DISC_FOLDER has your own `.cue` and `.bin`; it
is only read. The contents check also compares with the generated C of the release and needs the recompiler's source
to know its own text: `--generated` and `--recompiler`, by default `recomp/generated` and
`recomp/psxrecomp/recompiler/src`. Nothing is uploaded. The same release folder, date and cache give the same bytes.
The output is an AppImage, a `.tar.gz`, a `.flatpak`, `SHA256SUMS`, `packages.json` (sizes, checksums, build
identity, tool versions) and `flatpark/`, ready files for a FlatPark entry. It ends with a table of its steps and the
list of what only a person can check. `--steps` repeats some of them:

| Step | What it does |
|---|---|
| `build` | the three downloads, each scanned |
| `again` | builds them once more: they must be the same, byte for byte |
| `trial` | an update with another program and a planted piece of the disc: each download must be refused |
| `appimage` | the whole first start on Ubuntu 22.04 and Fedora, `game` beside the file |
| `tar` | the whole first start on Ubuntu 22.04 |
| `flatpak` | the sandbox, the disc dialogs through the real portal, both starts, an update that only links |

`build_packages.py` alone only builds and scans.

| File | What it is |
|---|---|
| `build_packages.py`, `Containerfile` | the build and the image it runs in |
| `make_downloads.py` | the one command: build and every check |
| `check_flatpak.py`, `test-systems/` | the Flatpak on a small desktop; the plain systems of the checks |
| `scan_package.py` | the contents check of a folder or a finished download; a finding stops the build |
| `components.toml`, `licenses/` | every packed component, its license, texts and source |
| `fetch_sources.py` | downloads and verifies the exact sources of the packed GNU programs |
| `runtime/` | the AppImage runtime with two changes: without FUSE it unpacks itself and starts, and it removes the unpacked copy afterward |
| `AppRun`, `io.github...desktop`, `.metainfo.xml` | start script, menu entry, store description |
| `io.github...yml` | the Flatpak manifest |
| `../flatpark/` | templates for the FlatPark entry |

The programs inside must run on glibc 2.35 (Ubuntu 22.04); `GLIBC_MAX` in `scan_package.py` enforces it.

## What the player sees

- AppImage: allow the file to run (its Properties), put the disc image in `game` beside it, open it. The first
  start sets the game up with a progress bar. Without FUSE every start unpacks 156 MB to `/tmp` first.
- `.tar.gz`: unpack, put the disc image in the `game` folder inside, open `duke-ttk`.
- `.flatpak`: open it in the software center (or `flatpak install --user FILE`); it fetches the Freedesktop
  runtime from Flathub if missing. The first start asks for the disc: CHOOSE FILE and CHOOSE FOLDER open
  the desktop's file dialog, or the image goes into
  `~/.var/app/io.github.musicmonstermod.DukeTTKRecomp/data/duke-ttk-recomp/game`. In the dialog, choose the `.bin`, `.img` or `.chd`, or the whole folder: the sandbox gets only what is chosen, and a `.cue`
  needs a second file.

All three keep saves and settings outside the download: `~/.local/share/duke-ttk-recomp`, or for the Flatpak
`~/.var/app/io.github.musicmonstermod.DukeTTKRecomp/data/duke-ttk-recomp`.

## Credits and age

`CREDITS.txt` in every download is the complete Credits and Disclaimer of the root `README.md`. The contents check
fails when it is missing, differs, or lacks a name of the `credits` list in `components.toml`.

The age rating is 18, as the original. AppStream has no field for an age; it follows from the content answers in the
metainfo. The build asks libappstream for the result and stops if it is not 18.

## The game is linked on the player's computer

The release has our program as one object, `app/program/program.o`. A link needs its names, so its symbol table stays;
the contents check still fails on debug data, source paths, the optimizer's own code and names of game functions in it.

## Permissions of the Flatpak

Window, sound, graphics card and game controllers. No network, home folder or other files. Flatpak before 1.15.6
gives controllers only with all devices; from 1.17 the manifest narrows it to `dri` and `input`.

## Licenses

GPL and LGPL need the complete source of GCC, binutils, glibc, GMP, MPFR, MPC and ISL to be available as long as the
downloads are. `THIRD-PARTY.txt` in each download names the exact source packages on Launchpad (Ubuntu 22.04, and its toolchain team's archive for GCC), which is
enough when the page with the download says so too. `fetch_sources.py` proves they are there; attaching its
folder (146 MB) to the release removes the dependence on Launchpad. Do that: old versions leave the toolchain
team's archive without notice.
