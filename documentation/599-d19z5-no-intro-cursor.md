# 599 - D19Z5 no cursor over the intro and splash screens

Status: Done, user-accepted 2026-12-02.
Job: [D19Z5](../jobs/menus-ui.md#d19z5---no-cursor-during-the-intro-and-splash-screens).
Builds on [note 598](598-d19z3-menu-cursor.md) (D19Z3, the menu cursor) and
[note 593](593-d19z-menu-pointer.md) (D19Z, the click as Enter).

## What changed

D19Z3 counted the intro (game mode `0x800bcbb0` = 0xffff) and PRESS START's
frontend state (mode 0, `0x800d24e4` = 5) as pointer screens, so the dart
followed the mouse over the opening movies. Now, in Modernized:

- **No cursor of either kind** over the boot screen, the intro movies and the
  title's loading splash. The system cursor stays hidden (D19Z3's
  `cursor_context` is unchanged there) and `input_menu_cursor` draws nothing
  while the new `cursor_intro` flag (`pc_input.cpp`) holds.
- **A left click still skips as Enter**: the click path keeps D19Z's `front`
  test unchanged.
- **The dart on PRESS ENTER and every menu after it**, as in D19Z3.

## The screens, measured offscreen

Timeline from launch, no input but Enter skips (`t14.py`, local):

| Time | Mode, state, `0x800d24e2` | Screen | Cursor now |
| --- | --- | --- | --- |
| 0 - 1.5 s | 0, 0, 0 | boot black (RAM cleared, frontend not yet up) | none |
| 1.5 s - | 0xffff | intro movies and logos | none |
| about 5 s | 0, 5, 1 | the title's loading splash (radiation wheel) | none |
| then | 0, 5, 2 | PRESS ENTER | the dart |

`cursor_intro` = boot or mode 0xffff or (PRESS START's state while
`0x800d24e2` is not 2). Boot is mode 0 before the frontend first reached
PRESS START's state; the latch ignores mode 0xffff because the first pad reads,
before the boot clears RAM, can see 0xffff (that had let the system cursor
show for a moment at boot). Our own pages reset the flag.

## Evidence (offscreen, real GPU, private profile and cards)

- `recomp/analysis/d19z-mouse/t13.py` (local), Modernized OpenGL 16:9: the
  pointer moved and each present screenshot compared with the dart at the
  pointer, every opaque texel by color. 15 shots with no cursor (boot 1,
  intro 3, intro after each of 5 clicks, loading splash 6); six left clicks,
  no keys, reached PRESS ENTER in 20.6 s; there the dart matched exactly
  (score 1.0). With `DNTTK_POINTER_TRACE` the new trace line logs one
  system cursor change for the whole run: hidden at the first pad read.
- D19Z3's `t12.py` still 11/11 exact (title, play, pause, KEY BINDINGS,
  RESUME); Vanilla draws no dart pixels and never changes the system cursor.
- Unit tests 316 (2 skipped), `ttk-input-test`. No framework change.

## Not verified

- The real display and the TV PC (the system cursor's visibility is checked
  from the trace, not seen offscreen).
- The loading splash after quitting a game to the title uses the same state
  and should follow the same rule; not shot.
- When the intro is rebuilt natively, its player owns this rule.
