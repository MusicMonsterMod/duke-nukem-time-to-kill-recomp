# 727 - D75: RetroAchievements, what is possible and the plan

Date: 2026-12-30. Investigation and design only: no code, no account, no contact with the site. Built after the first release.
Design final and accepted by the user 2026-12-30 ([mock-up](https://claude.ai/artifact/C8U7o4GeYZV439FmehmD8r), private to the user). Its art and scripts: `research/d75-design/`, local.
Labels: D documented by RetroAchievements, C read from our code, I inferred.

**Answer: yes, with conditions.** Casual mode only, the original game's existing set, and one real unlock proven before anything else is built.

## What the site allows (D)

- Since 2026-12-06 recompilations may use the existing sets in casual mode without approval
  ([rules](https://docs.retroachievements.org/general/recomps-and-decomps.html)). No hardcore unlocks, no leaderboards, no set of our own. Hardcore may never come.
- `rc_client` (rcheevos, MIT) is the recommended library. It starts in hardcore: call `rc_client_set_hardcore_enabled(client, 0)` right after creating it.
- Identify the game by the hash of the player's disc, never by a fixed game number. Never copy the unlock rules into the game.
- Store the login token only, never the password.
- One User-Agent on every request, `Name/1.2.3 (OS)`, no `/` in the name. Until the site has registered it, players see an "Unknown Emulator" warning.
- Players report problems with the port to this project, not to the site.

The set is [game 11400](https://retroachievements.org/game/11400): 51 achievements, 360 points on 2026-12-30. Their names and descriptions have been read, their rules (what they
watch in memory) have not; the site blocks automated reading. By kind, with what each may touch of ours (I):

| Kind | Count | Check in step 2 |
| --- | --- | --- |
| A kill with one weapon | 15 | Mighty Boot against our quick kick; every weapon against our hit and aim code |
| A level completed on GET SOME or higher | 12 | Our level ends, statistics page and difficulty page |
| A boss defeated on GET SOME or higher, and on DEATH WISH | 6 | Boss fights loaded from a savestate |
| A challenge stage completed | 6 | How our menus start them |
| Every secret of a level | 12 | The secret count after our level repairs; two levels ask for 4 of 5 |

## What is there and what is missing (C)

| Piece | Today | Work |
| --- | --- | --- |
| Guest memory | One 2 MB block | None: hand it to the library's read callback |
| Check once a frame | `psx_mod_register_vblank_plugin` | Small |
| Disc hash | MD5 of the boot file name and the executable, by the library's own rule | Small; compare with the site's list first |
| Going online | No HTTP code in the game | Medium: one small platform layer with an equivalent on every system |
| Sign-in page | No password field, no on-screen keyboard | Medium |
| List, settings, pop-ups, badges, sound | Own menu system and fonts; no downloaded pictures | Medium |
| Counts in savestates | No field for them | Small: `rc_client_serialize_progress_sized`; an old state without them must still load |

## Risks

1. **Unlocks may not fire.** The framework's own draft
   ([psxrecomp 1092](https://github.com/RetroPortingToolKit/psxrecomp/pull/1092), Tomba) signs in and finds the set, but no achievement triggers. The cause is not
   published. Hence step 1 below.
2. Our own title, death and statistics pages replace original screens a rule may watch (I). Test a completed level first.
3. A new unsigned program that goes online may look worse to antivirus programs (I). Test on the Windows machine.

## Design (decided 2026-12-30)

- **Look:** the plain menu style. The achievements pages (list and settings) carry the RetroAchievements logo with its even parallel stripes kept exactly
  (gaps slightly widened to survive at menu size), painted as the menu font (TTK Big Italic): slant, its texel grid (99x39 texels, each as large as the title's), color ramp, light from the top left, grit at the lower right,
  same-color dark edge, drop shadow. Solid font letters with one cut line were tried and rejected: the stripes got lost. Ask the site before release whether that is fine.
- **Pictures:** every achievement shows its own badge from the site. The library gives the address of the normal and the locked picture (D). Downloaded
  after sign-in, kept on disk, framed in our style. The game's radiation disc stands in until a picture has arrived or when it cannot be loaded.
  The badges belong to the site and its artists: never tracked in the repository, never in the downloads.
- **Places:** ACHIEVEMENTS in the pause menu after MISSION BRIEFING opens the list; OPTIONS > ACHIEVEMENTS has the account, pop-ups, sound, progress and sign-in.
  Both are pages of ours in `game_menu.cpp`. Vanilla keeps its menus.
- **Page title (decided):** the logo with RETRO (blue) over ACHIEVEMENTS (gold) beside it, the two lines together exactly as tall as the logo. On the list, the settings and the sign-in page.
- **Sign-in page (design accepted 2026-12-30, with the logo):** the pause menu's look: the darkened game behind, no status bars, the same lettering and prompts. NAME, PASSWORD (each typed character
  shows as the sliders' own pixel radiation disc, `recomp/assets/ui/menu/knob.png`, its grays swapped for the menu font's gold ramp), SIGN IN in the large letters, two short notes. A full-picture Duke page was tried and rejected.
- **Casual mode wording (decided):** under the list page's title, `3 OF 51 - CASUAL MODE. SAVING AND LOADING IS ALLOWED`. The settings page's SIGN IN line says
  `CONNECT YOUR RETROACHIEVEMENTS ACCOUNT`, SIGN OUT says `DISCONNECT YOUR RETROACHIEVEMENTS ACCOUNT`.
- **Unlock pop-up (decided):** no card. Top right, one texel a line of the 240-line picture, the frame painted by `recomp/src/ttk/hud_frame.h` (`open_box`, menu orange). Seven styles
  with a card, a strip or centered were tried and rejected. The framed picture and three lines straight on the game, in this order: name (gold), what for (steel), ACHIEVEMENT UNLOCKED (sand).
  As wide as its text, against the right edge, plain drop shadow (a dark edge round the letters was tried and rejected). A 36-texel picture in a 42-texel frame (five lines fit beside it at full spacing), the text centered beside it.
  Long text: letters are never squeezed. Name and description each wrap to a second line, before an opening bracket when there is one, else split evenly; only what still does not fit ends at a whole word with three dots.
  At most 169 texels for the name, 157 for the description. The list wraps the same way. Checked against the real set (51, 360 points, 2026-12-30): nothing is cut, six names take
  two lines in the pop-up; one name and one description do in the list. One line for the name would have cut 18.
  The level-start message (ACHIEVEMENTS ON) and the cheat message (ACHIEVEMENTS PAUSED: gray frame, red name) have the same layout, with the radiation disc as their picture.
- **Achievements list:** five rows of the item card's height (28 texels), 296 texels wide. Selected: only the picture frame turns steel and the name blue, no card behind the row (decided). The text must not change width: the gray
  description uses the steel set's letters (TTK font set 2) recolored, not the gold set's (4), whose letters are spaced wider. Done: menu-orange frame, gold name.
  Locked: gray frame, gray and darkened picture. The menu's own scroll bar. It scrolls as every list of ours (`list_set_top`, `wheel_input`): a notch is a row,
  the selection is the row under the pointer, the bar drags.
- **Nothing about the set is built in (decided):** names, descriptions, points, counts, order, unlock state and pictures all come from the site through the library at each start
  (`rc_client` achievement list and game summary). The set may be reworked after release, so no code, layout or test may assume 51, 360 or any name:
  the counts and the scroll bar follow the list's length, any text length wraps then ends in dots, accented letters fall back to plain ones, a character the font lacks is left out,
  a picture that is new or changed is downloaded again. Test with made-up sets: empty, one, several hundred, very long names.
- **Smaller lettering in the pause list, no scrolling.** It has at most 8 lines today, 9 with LEVEL SELECT, which `draw_list` sets 17 apart in place of 19 (C).
  ACHIEVEMENTS makes 9 and 10, and ten lines of today's size end on the prompts. At about three quarters of the size (11 to 12 lines of the 240 high,
  TTK Medium Italic's own height) ten lines 16 apart fit between the level's name and the prompts, all in view. The mock-up, placed from a
  capture at 1024x576 (2.4 px a line): letters about 12 lines high, rows 15.7 apart, the first row's center at line 49, the last at 190, the prompts at 211. The title and death lists take the same
  lettering (proposed). It does not depend on achievements and can be built on its own, earlier.
- **Cheats pause achievements.** Any helping cheat word or pad code, a console command that changes play (spawn, give, warp, goto, level) and a LEVEL SELECT trip. One message says so; the
  list page shows PAUSED. Cosmetic cheats (head sizes, `dntlod`) do not count.
  - The mark belongs to the game state, not to the level: cheated weapons carry over, so finishing a level keeps it.
  - It is stored in savestates and in the level-start state. A state made after a cheat loads paused, an earlier one does not.
  - Lifted by RESTART LEVEL when the level was reached without cheating, by a clean save, or by a new game.
  - While paused the library gets `rc_client_idle` in place of `rc_client_do_frame`; `rc_client_reset` when it goes on, so no half-counted rule survives.

### Guardrails for the cheat pause

One gate decides whether the library sees a frame. Everything below goes through it; no second path to an unlock.

- **Closed by default.** A cheat or console command pauses unless it is on a short list of harmless ones. A new command added later pauses until someone lists it.
- **No undo.** Turning god mode off again, closing the console or leaving the menu does not lift the pause.
- **Vanilla too.** The original's own pad codes on its pause screen set the same mark.
- **Developer tools.** The debug port, test input and any `DNTTK_` test switch that changes play turn unlocks off for that whole run.
- **Saves.** The mark is in every savestate. A state with a missing or damaged mark, made by a version that has the feature, loads paused. States from before the feature
  load as clean: what was done in them cannot be known.
- **Memory cards** have no room for the mark, so the game keeps a list beside its settings of the card saves made while paused, by their content (I: to be proven).
- **Loading is not playing.** No rule may fire from the jump a load, a warp or a level start makes in memory: `rc_client_reset` or the state's own counts first.
- **The message is honest.** Pop-up at once, PAUSED on the list page with the way out.
- **Tests:** every cheat word, pad code and console command is run once and must pause or be on the harmless list; then save, load, next level, restart and new game,
  each with the mark on and off. A build with an untested command fails the test.

Limit: the source is open, so someone who builds their own version can remove all this. The site's answer to that is casual mode. The guardrails keep honest players'
unlocks honest and stop accidents; they are not protection against a changed program.

## Steps

1. Prove one unlock: library in, test sign-in, no menus. A shotgun kill, then a completed level. **Stop here if they do not arrive.**
2. Go through the set's rules against our pages, play styles and savestates, in Vanilla and Modernized.
3. Menus, pop-ups and the smaller pause list, with mouse, keyboard and controller.
4. The guardrails with their tests, lost connection, savestates, signing out.
5. Release: register the User-Agent, ask about the logo, Windows antivirus test, credits (rcheevos, MIT), a line on privacy.

## Ready to build?

The design is complete. The build is ready to start with step 1 after the first release, and only step 1: everything else waits for one real unlock. Needed from the user before it:
a RetroAchievements account to test with, and a word to sign in.

**Done when:** a player signs in once, plays with any play style, sees the right pop-up for each unlock and finds it on the profile page; the list matches the site without a new
version of the game; every cheat pauses; a player who never signs in sees no change and the game never goes online; Windows and Linux both.

## Open

- The test account: unlocks in tests are real. Whether the site allows a second account has not been checked.
- Off until the player signs in (proposed), so the game never goes online unasked.
- Vanilla: unlocks and pop-ups for a signed-in player, menus unchanged (proposed).
