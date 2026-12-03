# 606 - D41AE the software renderer no longer crashes as play begins

Status: Done, user-accepted 2026-12-03.
Job: [D41AE](../jobs/lighting.md#d41ae---software-renderer-crashes-as-play-begins-gl_set_lights).
Found during D19Z6 ([note 605](605-d19z6-cursor-everywhere.md)).

## The crash

With `presentation.renderer` = software, the game died with SIGSEGV as level 0
play began after a new game (Modernized). The core's main thread called a null
function pointer from `bk_take` (`gpu_gl_renderer.c`), reached from
`gl_set_lights(NULL, 0, 1)`, from `ttk::lights_upload` in the host visibility
walk. Reproduced on the unchanged build: exit code 245 (signal 11) right after
the level 0 lamp bake was published.

## Cause

The host light state (dynamic lights, the bake's lamp levels and the shadow
maps) belongs to the OpenGL renderer only. `gpu.c` passed every live upload
(`psx_mod_gpu_set_lights`, `psx_mod_gpu_set_lamp_levels`,
`psx_mod_gpu_set_shadows`) straight to the `gl_set_*` functions, whatever the
backend. Two of them start with `bk_take`, the D41M lightmap upload, which
calls GL (`glDeleteTextures`, `glGenTextures`, `p_glActiveTexture` and so on).
With the software backend there is no GL context and none of those functions
are loaded. `gl_set_shadows` already returned early without a context
(`s_raster_ok`); `bk_take` was the one GL path in the renderer without that
guard.

Inferred from the code, not bisected: the unguarded upload came with D41M
(baked lamps, 2026-11-11). From then on, the software renderer crashed as soon
as a level's bake was published, which is any level with lamps. Whether
Vanilla crashed before the fix was not checked.

## The fix (framework patch)

- `gpu.c`: `host_light_backend()` (OpenGL is the effective backend,
  `gr_backend()`). The three live light entry points return before their
  `gl_set_*` call with any other backend. Recording for a redraw worker is
  unchanged (it comes first and never draws). The render thread's copy of
  `gpu.c` gets the same check through its own `rc_gr_backend` (OpenGL).
- `gpu_gl_renderer.c`: both `bk_take` definitions (the main instance's upload
  and the render thread copy's adoption) return while `s_raster_ok` is 0, as
  every other GL path in the renderer does. The lightmap store keeps its
  generation until a context takes it.

The other `gl_*` calls from `gpu.c` and from TTK code (`gl_set_host_*`,
`gl_renderer_live_*`, `gl_shadow_counters`, `gl_renderer_*_diag`,
`gl_renderer_is_software`) only read or write renderer variables and make no
GL calls. The replay feed's light reset (`render_replay.c`) runs only inside a
GL replay session (`gl_replay_begin`), and the `bk_take` guard also covers it.

OpenGL is unchanged: with the OpenGL backend the facade check passes, and
`s_raster_ok` is set once the context exists. Before a context exists, GL
functions are not loaded, so that path could only have crashed before.

## Evidence (desktop, offscreen, private profile and cards)

Lab check `recomp/analysis/d41ae/boot.py` (local; it uses the D19Z harness):
new game from the title, 8 s of play, `endlevel`, CONTINUE, 8 s of play on the
next level. "In play" means mode 1, play phase 2 and end code 1 (D22F's
`gameplay()`), and the level word `0x800be570` is read each time. Modernized
uses pointer clicks. Vanilla uses debug-port pad presses (Start, Cross; the
test input words work only in Modernized).

| Renderer | Profile | Before | After |
| --- | --- | --- | --- |
| software | Modernized | SIGSEGV as level 0 began (exit 245) | level 0, level 1 (50 lamps, bake published), alive |
| software | Vanilla | not run | level 0, level 1, alive |
| OpenGL | Modernized | - | level 0, level 1, alive |
| OpenGL | Vanilla | - | level 0, level 1, alive |

Executable `3f5884f6c1785a08b5d04cd759b776073426629add31bf1d70d70ab50eb2247c`
(build-local).

Regression test `recomp/tests/local/test_host_light_backend.py` (CI): it
compiles the real three entry points from `gpu.c` against GL setters that
abort unless the backend is OpenGL, and runs them as software, Vulkan, OpenGL
and a redraw worker. It also checks that both `bk_take` definitions start
with the `s_raster_ok` guard. With the guards removed, both tests fail (abort
in the software pass; the guard check fails).

## Playtest and decision

The user played the fix on the real display: level 0 on Polymorph (OpenGL),
a switch to the software renderer mid-level, a minute of play and a switch
back to Polymorph, with no issue. User accepted.

The lamp bake stays loaded with the software renderer (user decision,
2026-12-03). It costs about 60 MB per level (59 MB atlas on level 0), and in
return a switch between software and Polymorph keeps the baked lighting ready
with no reload or hitch. This is intended and not a follow-up.

## Remaining

- Only levels 0 and 1 were played in the offscreen checks.
