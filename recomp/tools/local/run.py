#!/usr/bin/env python3
"""Launch Time to Kill with persistent profiles and explicit memory-card paths."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

import player_profiles as profiles
import game_code
import gpu_auto
import host_power
import pc_input
import pad_input

ROOT = Path(__file__).resolve().parents[2]


class Place:
    """Where a launch finds its files and keeps what it writes: here the source
    tree. The release's launcher has its own (player.py, D24K)."""
    settings_file = ROOT / 'config/player-profiles.json'
    memcards = ROOT / 'saves/local-play'
    gpu_cache = gpu_auto.DEFAULT_CACHE
    logs = ROOT / 'build-local' / 'logs'
    cwd = ROOT
    missing = 'native candidate missing; run tools/local/build.py first'

    def begin(self):
        import disc_lab
        disc_lab.ensure_game_dir()

    def exe(self):
        # Developer only (D23AH): DNTTK_EXE runs another build's executable (build-lto,
        # build-pgo) with the same disc, config and settings; normal launches never set it.
        if os.environ.get('DNTTK_EXE'):
            return Path(os.environ['DNTTK_EXE']).resolve()
        return ROOT / 'build-local' / ('Duke_Nukem__Time_to_Kill_Recompiled' + ('.exe' if os.name == 'nt' else ''))

    def about(self):
        """First lines of the session log: what ran, and where."""
        return []

    def describe(self, exe):
        import optimized_build
        return optimized_build.describe_build(exe)   # D62

    def disc(self):
        return ROOT / 'disc/time-to-kill.cue'

    def game_config(self):
        # Developer only: DNTTK_GAME_CONFIG points at a private config copy; normal
        # launches always use game.local.toml.
        return Path(os.environ.get('DNTTK_GAME_CONFIG') or ROOT / 'game.local.toml')

    def inherited(self):
        """Extra Popen options for the game."""
        return {}

    def started(self, game):
        """The game's process runs (with a session log)."""

    def call(self, command, env):
        """The game, without a session log."""
        return game_code.start_patiently(lambda: subprocess.call(command, cwd=self.cwd, env=env, **self.inherited()), 'the game', game_code.Children.log)

    def prepare(self, p):
        """The prepared disc and the native shards. A failure returns the exit code."""
        import disc_lab
        if not self.disc().is_file():
            validator = ROOT / 'build-tools' / ('sector_check.exe' if os.name == 'nt' else 'sector_check')
            if not validator.is_file():
                p.error('prepared disc missing; run tools/local/build.py first')
            try:
                dump = disc_lab.find_valid_dump()
                disc_lab.import_disc(dump, ROOT / 'disc', validator)
            except ValueError as exc:
                print(str(exc), file=sys.stderr)
                return 1
        ensure_movie_shard()
        result = subprocess.run([sys.executable, str(ROOT / 'tools/local/build_math_overlay.py'),
                                 '--if-ready', '--quiet'], cwd=ROOT)
        if result.returncode:
            print('Geometry math shard unavailable; using the guarded interpreter fallback.', file=sys.stderr)
        return 0

    def environment(self, env):
        """What only this place's launches need."""



def main(argv=None, place=None):
    place = place or Place()
    # D24N: a console or log file may lack the letters of a folder name (Windows
    # code pages); print them escaped instead of stopping.
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, 'reconfigure'):
            stream.reconfigure(errors='backslashreplace')
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--headless', action='store_true')
    p.add_argument('--diagnostics', action='store_true', help='retain dispatch and stopped guest diagnostics, and the SIO/audio history rings')
    p.add_argument('--debug-port', type=int, default=9123)
    p.add_argument('--renderer', choices=profiles.RENDERERS, help='save renderer for the selected profile')
    p.add_argument('--internal-scale', type=lambda v: 0 if v == 'auto' else int(v), choices=profiles.INTERNAL_SCALES, metavar='{auto,1,2,3,4}', help='save internal 3D resolution for the selected profile: auto (measured from the GPU, Modernized default), 1 original, 2..4 times')
    p.add_argument('--display', choices=profiles.DISPLAYS, help='save how the selected profile opens; a fullscreen choice is also the F11 target')
    p.add_argument('--window-width', type=int, metavar='0|640..7680', help='save window width for the selected profile; 0 fits the display')
    p.add_argument('--output-filter', choices=profiles.OUTPUT_FILTERS, help='save how the finished image is scaled to the window')
    p.add_argument('--vanilla', action='store_true', help='play the original game (Vanilla profile) for this launch only; plain launches are Modernized')
    p.add_argument('--settings', action='store_true', help='open terminal settings, save and return without launching')
    p.add_argument('--show-settings', action='store_true', help='print active preferences without launching')
    p.add_argument('--reset-profile', choices=profiles.MODES, help='restore only the named profile defaults')
    p.add_argument('--settings-file', type=Path, default=place.settings_file)
    p.add_argument('--memcard-dir', type=Path, default=place.memcards)
    p.add_argument('--bind', action='append', default=[], metavar='ACTION=INPUT', help='rebind Modernized action; repeat to swap bindings atomically, then return')
    p.add_argument('--show-bindings', action='store_true', help='list selected profile PC bindings and return')
    p.add_argument('--camera', choices=profiles.CAMERAS, help='save Modernized camera selection')
    p.add_argument('--mouse-sensitivity', type=float, help='save Modernized degrees per mouse count, 0.01..2')
    p.add_argument('--invert-y', choices=('on', 'off'), help='save Modernized mouse Y inversion')
    p.add_argument('--weapon-aim', choices=profiles.AIM_MODES, help='save Modernized view aiming (auto-aim off) or original aiming')
    p.add_argument('--crosshair', choices=('on','off'), help='save Modernized crosshair visibility without changing aim behavior')
    p.add_argument('--aim-assist', choices=('eduke32','hitscan','off','original-lock'), help='save Modernized AUTO AIM (EDuke32 autoaim, never NPCs): eduke32 every weapon but throws, hitscan the bullet guns, off, or original-lock')
    p.add_argument('--red-dot', choices=('on','off'), help='save original target marker visibility independently of assistance')
    p.add_argument('--jetpack', type=lambda v: 'eduke32' if v == 'modern' else v, choices=profiles.JETPACK_SCHEMES, help='save Modernized jetpack scheme: eduke32 (default; J flies at once, 61 seconds of fuel) or classic (the original burst flight); the former modern means eduke32')
    p.add_argument('--camera-distance', metavar='original|768..6144', help='save Modernized third-person distance (Alt+wheel also saves it)')
    p.add_argument('--view', choices=profiles.VIEWS, help='save Modernized camera view, third or first person (the camera_view key also toggles it)')
    p.add_argument('--shoulder', choices=profiles.SHOULDERS, help='save the Modernized third-person view: center (default; crosshair above Duke), classic (original height), left or right shoulder (the camera_shoulder key also cycles it)')
    p.add_argument('--widescreen', choices=profiles.WIDESCREEN_MODES, help='save Modernized widescreen: off (4:3), 16:9, 16:10, 21:9 or auto (follows the window)')
    p.add_argument('--cpu-timing', choices=profiles.CPU_TIMINGS, help='save Modernized CPU timing model: fast (default; gameplay uses far less host CPU at the same emulated speed) or accurate (full cycle model); Vanilla always uses accurate')
    p.add_argument('--cpu-overclock', type=int, choices=profiles.CPU_OVERCLOCKS, help='save Modernized emulated CPU speed in percent (default 150 keeps busy views at 30 fps; 100 = original; Vanilla always uses 100)')
    p.add_argument('--play-style', choices=profiles.PLAY_STYLE_MODES, help='save Modernized PLAY STYLE: modern (default; built for mouse and keyboard, fluid motion), source (modern with the quick starts, stops and strafes of a Source engine game, heavier jumps and automatic climbing), classic (the original motion and controls) or custom (your own last mix); a flag for one of its rows makes the mix your own')
    p.add_argument('--jetpack-fall', choices=profiles.JETPACK_FALLS, help='save Modernized fall after switching the jetpack off: steer (default; keep your speed and steer) or drop (the original); Vanilla always uses drop')
    p.add_argument('--ground', choices=profiles.GROUNDS, help='save Modernized running: original (default) or source (even acceleration, a short braked stop, the opposite key brakes)')
    p.add_argument('--walk', choices=profiles.WALKS, help='save Modernized walking: brisk (default; twice the original pace, with its own animation), source (three times, the walk of Half-Life 2) or original')
    p.add_argument('--jump-look', choices=profiles.JUMP_LOOKS, help='save Modernized jump animation: original (default) or source (legs tucked and level instead of the long leap; the jump itself is the same)')
    p.add_argument('--jump-weight', choices=profiles.JUMP_WEIGHTS, help='save Modernized jump weight: original (default), heavy (the same height and reach, up and down sooner) or source (the same again with the gravity of Half-Life 2)')
    p.add_argument('--jump-momentum', choices=profiles.JUMP_MOMENTA, help='save Modernized jump momentum: original (default) or keep (let go of forward in a jump and steer with left and right alone)')
    p.add_argument('--air-push', choices=profiles.AIR_PUSHES, help='save Modernized push in a standing jump: strong (default; move where you push for the whole jump) or original')
    p.add_argument('--standing-jump', choices=profiles.STANDING_JUMPS, help='save Modernized standing jump: original (default) or quick (the same height, up and down in half the time)')
    p.add_argument('--high-ledges', choices=profiles.HIGH_LEDGES_MODES, help='save Modernized high ledges: auto (default; the high jump when a ledge ahead needs it) or original')
    p.add_argument('--grab', choices=profiles.GRABS, help='save Modernized grab: hold (default; hold the interact key), auto (push toward a ladder or ledge in the air to grab it) or climb (auto, and keep walking into a crate or ledge to climb it)')
    p.add_argument('--grab-reach', choices=profiles.GRAB_REACHES, help='save Modernized grab reach: long (default; catches from a little further back) or original')
    p.add_argument('--shimmy', choices=profiles.SHIMMIES, help='save Modernized shimmy: fluid (default; hand over hand along ledges, round corners and under climbable ceilings) or original; Vanilla always uses original')
    p.add_argument('--mantle', choices=profiles.MANTLES, help='save Modernized mantle: calm (default; one smooth pull up and over), quick (twice as fast), flow (takes off before the wall and never stops), nopause (up, then run at once) or original')
    p.add_argument('--jump-walls', choices=profiles.JUMP_WALLS, help='save Modernized jump wall contact: slide (EDuke32 style, keep the arc and slide along) or original (bounce off)')
    p.add_argument('--crouch', choices=profiles.CROUCH_MODES, help='save Modernized crouch: modern (default; hold crouch and move to walk low, Duke facing the view) or original (crouch and a direction roll); Vanilla always uses original')
    p.add_argument('--wall-backflip', choices=profiles.WALL_BACKFLIPS, help='save Modernized wall backflip: modern (default; sliding off a steep car body or slope, Duke drops where it ends) or original (the backflip-like slip and backwards launch); Vanilla always uses original')
    p.add_argument('--landing', choices=profiles.LANDINGS, help='save Modernized landing: modern (a direction or jump pressed on landing moves Duke at once) or original (stands still about 0.6 s after some landings)')
    p.add_argument('--swim-view', choices=profiles.ACTION_VIEWS, help='save swimming perspective under global first person: first (default) or legacy-third; does not change swimming pace')
    p.add_argument('--push-view', choices=profiles.ACTION_VIEWS, help='save push perspective under global first person: first (default) or legacy-third; does not change push/pull movement')
    p.add_argument('--pole-view', choices=profiles.ACTION_VIEWS, help='save chain/pole perspective under global first person: first (default) or legacy-third; does not change climbing movement')
    p.add_argument('--mantle-view', choices=profiles.ACTION_VIEWS, help='save mantle/ledge perspective under global first person: first (default) or legacy-third; does not change traversal movement')
    # D19V: accept old scripts without exposing or persisting retired overrides.
    p.add_argument('--mirror-view', choices=profiles.ACTION_VIEWS, help=argparse.SUPPRESS)
    p.add_argument('--use-view', choices=profiles.ACTION_VIEWS, help=argparse.SUPPRESS)
    p.add_argument('--wall-view', choices=profiles.ACTION_VIEWS, help='save wall-climbing perspective: first (default) or legacy-third')
    p.add_argument('--overhead-view', choices=profiles.ACTION_VIEWS, help='save overhead/monkey-bar perspective under global first person: first (default) or legacy-third; does not change traversal movement')
    p.add_argument('--ladder-view', choices=profiles.ACTION_VIEWS, help='save ladder perspective under global first person: first (default) or legacy-third; does not change climbing movement')
    p.add_argument('--jetpack-view', choices=profiles.ACTION_VIEWS, help='save jetpack perspective under global first person: first (default) or legacy-third; does not change flight scheme')
    p.add_argument('--swimming', choices=profiles.SWIMMING_MODES, help='save Modernized swimming: modern (default; Shift walks or runs in water at the land speeds) or original (the original water speeds, shallow water always runs); Vanilla always uses original')
    p.add_argument('--auto-bio-mask', choices=profiles.AUTO_BIO_MASK_MODES, help='save automatic gas protection and instant Bio Mask use: on (default) or off (original manual use)')
    p.add_argument('--equip-pickups', choices=profiles.EQUIP_PICKUPS_MODES, help='save Modernized equip pickups: if-new (default; a new weapon is drawn and a new item selected) or never (the original); Vanilla always uses never')
    p.add_argument('--screen-flashes', choices=profiles.SCREEN_FLASHES_MODES, help='save Modernized screen flashes: on (default; Duke3D-style colored flashes), reduced (half strength, at most a quarter) or off; Vanilla never flashes')
    p.add_argument('--third-person-kick', choices=profiles.THIRD_PERSON_KICKS, help='save the Modernized third-person KICK: quick (default; a fast legs-only kick with any weapon, on the move) or original (the holstered Boot kicks 112-115); Vanilla always uses original')
    p.add_argument('--fire-cpu', choices=('on', 'off'), help='this launch only: off keeps CPU SPEED unchanged while you hold fire on a WEAPON FEEL RETRO gun (on, the default, runs CPU SPEED 200 for a steady fire rate)')
    p.add_argument('--earthquakes', choices=profiles.EARTHQUAKE_MODES, help='save Modernized EARTHQUAKES: on (default; TNT barrels and explosive vests shake the whole level like Duke Nukem 3D) or off (the original short camera jitter); Vanilla never has earthquakes')
    p.add_argument('--security-monitors', choices=profiles.SECURITY_MONITORS_MODES, help='save Modernized SECURITY MONITORS: duke3d (default; larger lit TV screens and a Duke 3D camera frame, Polymorph renderer) or ttk (the original monitors); Vanilla always keeps the original')
    p.add_argument('--model-shadows', choices=profiles.MODEL_SHADOWS_MODES, help='save Modernized MODEL SHADOWS: with LIVE SHADOWS OFF, a dark flattened shape of each enemy on the floor under it, Quake style (on, default; SHAPE in the menu), a soft round shadow under each enemy like the one under Duke (round) or none (off); Lighting Enhanced or Relit, Polymorph renderer')
    p.add_argument('--glows', choices=profiles.GLOWS_MODES, help='save Modernized GLOWS: with LIVE SHADOWS OFF, a soft halo at flames and at rounds and bolts in flight, Hexen II style (on, default) or none (off); Lighting Enhanced or Relit, Polymorph renderer')
    p.add_argument('--vsync', choices=profiles.VSYNC_MODES, help='save Modernized VSYNC (every frame rate up to the display refresh): on (default, tear-free), off (about 10 ms less input lag; a desktop compositor keeps a window tear-free, fullscreen can tear) or adaptive (tears only when a frame is late, where the driver has it)')
    p.add_argument('--graphics', choices=profiles.GRAPHICS_MODES, help='save Modernized GRAPHICS: auto (one of the four grades from the measured GPU, the default), simple, balanced, pretty, ultra (each sets resolution, lighting, live shadows and draw distance; FRAME RATE stays your own), or custom (your own rows)')
    p.add_argument('--shadow-edges', choices=profiles.SHADOW_EDGES_MODES, help='save Modernized LIVE SHADOWS (flickering or breakable lamps; steady lamps are baked): smooth (menu SHARP, default; the exact shape of the geometry, anti-aliased), simple (faster, stepped edges) or off (no live shadows, fastest; baked lamp shadows on walls stay); Lighting Enhanced or Relit, Polymorph renderer')
    p.add_argument('--dynamic-lights', choices=profiles.DYNAMIC_LIGHTS_MODES, help='save Modernized LIGHTING by its stored value: on (Enhanced, the default), relit or off (Original); Vanilla never has dynamic lights')
    p.add_argument('--lighting', choices=tuple(profiles.LIGHTING_NAMES), help='save Modernized LIGHTING: enhanced (default; blasts, guns, lamps and signs light the world on top of the original light), relit (the original light dimmed so those lights carry the scene) or original (only the original light); Polymorph renderer; Vanilla never has them')
    p.add_argument('--weapon-feel', choices=profiles.WEAPON_FEELS, help='save Modernized WEAPON FEEL: retro (default; every click fires, the first shot comes sooner and held fire keeps a steady rate, close to EDuke32) or modern (the original weapon timing); Vanilla always uses the original')
    p.add_argument('--sidearm-return', choices=profiles.SIDEARM_RETURN_MODES, help='save Modernized SIDEARM RETURN: never (default; keep a climb or hang sidearm until you choose) or auto (your weapon comes back 0.75 s after the last shot)')
    p.add_argument('--level-stats', choices=('on', 'off'), help='save Modernized LEVEL STATS: on (default; time, kills and secrets in the bottom-left corner) or off; Vanilla never shows them')
    p.add_argument('--fps', choices=('on', 'off'), help='save the Modernized FPS display (the console fps statistics block): on or off (default)')
    p.add_argument('--night-vision', choices=profiles.NIGHT_VISION_MODES, help='save night vision: modern (instant toggle, uninterrupted fire) or original (equip animation)')
    p.add_argument('--idle-animations', choices=profiles.IDLE_ANIMATIONS_MODES, help='save Modernized IDLE ANIMATIONS: on (default; the original idle: holster, fidgets and lines, then the weapon comes back; first person: weapon gestures and his lines), voice (Duke keeps his weapon and only says his idle lines) or off; Vanilla always uses the original')
    p.add_argument('--duke-talk', choices=profiles.DUKE_TALK_MODES, help="save Modernized DUKE TALK: on (default) or off (Duke's lines play silently, as EDuke32's Duke talk); Vanilla always talks")
    p.add_argument('--freezethrower', choices=profiles.FREEZETHROWERS, help='save Modernized FREEZETHROWER: duke3d takes health and freezes at 0, and Duke kicks the frozen (default); original freezes with one hit and shatters on touch; Vanilla always original')
    p.add_argument('--streamer-mode', choices=profiles.STREAMER_MODES, help='save Modernized STREAMER MODE: on plays a free song in the INTRO in place of the licensed one, for recording and streaming; off (default); Vanilla always plays the original')
    p.add_argument('--prompt-icons', choices=profiles.PROMPT_ICONS, help='save Modernized PROMPT ICONS: automatic (default; the keys or pad used last), keyboard (the PC keys: Enter, Escape, the arrows, V), playstation (the original PS1 buttons) or xbox (A, B, X, Y); Vanilla keeps the PS1 buttons')
    p.add_argument('--weapon-switch', choices=profiles.WEAPON_SWITCHES, help='save Modernized WEAPON SWITCH: modern (default; in first person the old weapon drops out of view and the new one rises in from low right, about twice as quick, always full size) or classic (the original swell and speed); third person and Vanilla keep the original')
    p.add_argument('--weapon-motion', choices=profiles.WEAPON_MOTIONS, help='save Modernized WEAPON MOTION: on (default; in first person the weapon and arms sway behind turns, bob with your steps, lift and dip on jumps and landings, settle lower running), subtle (half) or off (held still); Vanilla has no first-person weapon')
    p.add_argument('--mission-pickups', choices=profiles.MISSION_PICKUPS_MODES, help='save Modernized MISSION PICKUPS: on (default; picking up a key, crystal or other mission item opens the mission inventory on it, in place of the original message) or off (the message; only Comma/Period open it); Vanilla never shows it')
    p.add_argument('--la-horizon', choices=profiles.LA_HORIZONS, help='save Modernized LA HORIZON: skyline (default; the Los Angeles levels end their night sky in a city skyline) or original (the sky as the game draws it); Vanilla always uses original')
    p.add_argument('--hhg-look', choices=profiles.HHG_LOOKS, help='save Modernized HOLY HAND GRENADE look: accurate (default; held and thrown it is the gold pickup model) or original (the game\'s own dark held and thrown model); Vanilla always uses original')
    p.add_argument('--ladder-climbing', choices=profiles.LADDER_CLIMBING_MODES, help='save Modernized LADDER CLIMBING: modern (default; Duke gets onto the ladder with his hand-over-hand climb, from the floor at once and from a jump catch out of the hang) or classic (the original slow start until his feet reach the rungs); Vanilla always classic')
    p.add_argument('--breath-restore', choices=profiles.BREATH_RESTORES, help='save Modernized air on surfacing: instant (default; full air the moment Duke surfaces, Duke 3D) or classic (the original gradual refill); Vanilla always uses classic')
    p.add_argument('--night-vision-look', choices=profiles.NIGHT_VISION_LOOKS, help='save the Modernized night-vision picture: duke3d (default; Duke 3D\'s green world with enemies glowing, Polymorph) or original (TTK\'s flat green); Vanilla always original')
    p.add_argument('--dynamite', choices=profiles.DYNAMITE_MODES, help='save Modernized dynamite: modern (default; a drawn stick stays unlit until fire, so you can switch away) or original (drawing it lights the fuse); Vanilla always uses original')
    p.add_argument('--jump', choices=profiles.JUMP_STYLES, help='save Modernized jump style: assisted (original lip launch, fixed arc) or manual (leaves on the press, edge grace, air steering)')
    p.add_argument('--steroids', choices=profiles.STEROIDS_MODES, help='save Modernized steroids: portable (default; a pickup is stored as one dose that R takes, EDuke32 style) or original (the effect starts on pickup); Vanilla always uses original')
    p.add_argument('--view-bob', choices=profiles.VIEW_BOBS, help='save Modernized first-person view bob while walking: off, subtle, on (default) or strong; standing still is steady at every setting')
    p.add_argument('--geometry-precision', choices=profiles.PRECISION_MODES, help='save Modernized mesh geometry: original (default) or corrected subpixel positions; OpenGL, next launch')
    p.add_argument('--texture-precision', choices=profiles.PRECISION_MODES, help='save Modernized mesh textures: original (default) or corrected perspective; OpenGL, next launch')
    p.add_argument('--world-renderer', choices=profiles.WORLD_RENDERERS, help='save Modernized renderer: polymorph (default; one geometry path, host world visibility, redraw-only frames at high refresh) or classic (the game\'s own drawing order and visibility); Vanilla always uses classic')
    p.add_argument('--draw-distance', choices=profiles.DRAW_DISTANCES, help='save Modernized draw distance: extended (default; maximum view limit, open sky over outdoor walls, distant enemies dormant until near or hurt, no distant black seams) or original; Vanilla always uses original')
    p.add_argument('--frame-rate', choices=profiles.FRAME_RATES, help="save Modernized frame rate, in new pictures a second: auto (your display's refresh, up to 240), display (the monitor's refresh), original (the original look, about 30), 30, 60, 120, 144, 165, 180, 240 (at most your display's refresh) or unlimited; game speed is unchanged, Vanilla always uses original")
    p.add_argument('--state-menu', action='store_true', help='developer: F7 opens the savestate slot browser (this launch only; players use SAVE GAME and LOAD GAME)')
    p.add_argument('--trace-allocations', action='store_true', help='developer (Linux): log every large allocation with its call stack to build-local/logs/alloc-*.log (D23BD; summarize with alloc_trace_report.py)')
    p.add_argument('--no-session-log', action='store_true', help='do not mirror runtime stderr into build-local/logs/session-*.log')
    p.add_argument('--power-saver', choices=('on', 'off'), help="remember POWER SAVER for this computer (default off): the game asks the system to hold the processor back while it runs (Linux power profiles, Windows 11 EcoQoS). For a laptop whose processor brakes on a small power supply (session log: the computer braked its processor)")
    a = p.parse_args(argv)
    place.begin()
    if not 1024 <= a.debug_port <= 65535:
        p.error('debug port must be in 1024..65535')
    if a.power_saver:
        host_power.save(a.settings_file, a.power_saver == 'on')
    if a.settings and not sys.stdin.isatty():
        p.error('--settings requires a terminal; use --vanilla, --renderer and --show-settings in scripts')
    try:
        settings, notices = profiles.load(a.settings_file)
        for notice in notices:
            print(notice, file=sys.stderr)
        changed = profiles.absorb_menu_settings(a.settings_file, settings)
        changed = profiles.absorb_camera_state(a.settings_file, settings) or changed
        changed = profiles.absorb_presentation_state(a.settings_file, settings, settings['active']) or changed
        if a.vanilla:
            settings['active'] = 'vanilla'
        if a.reset_profile:
            profiles.reset(settings, a.reset_profile)
            changed = True
        if a.renderer or a.internal_scale is not None or a.display or a.window_width is not None or a.output_filter:
            presentation = dict(settings['profiles'][settings['active']]['presentation'])
            if a.renderer: presentation['renderer'] = a.renderer
            if a.internal_scale is not None:
                presentation['internal_scale'] = a.internal_scale
                # D23P2: choosing the resolution yourself makes GRAPHICS CUSTOM.
                if settings['active'] == 'modernized' and a.graphics is None:
                    settings['profiles']['modernized']['controls']['graphics'] = 'custom'
            if a.display:
                presentation['display'] = a.display
                if a.display in profiles.FULLSCREEN_MODES: presentation['fullscreen_mode'] = a.display
            if a.window_width is not None: presentation['window_width'] = a.window_width
            if a.output_filter: presentation['output_filter'] = a.output_filter
            settings['profiles'][settings['active']]['presentation'] = profiles.validate_presentation(presentation)
            changed = True
        if a.bind:
            if settings['active'] != 'modernized':
                raise ValueError('--bind edits Modernized; drop --vanilla (Vanilla retains keybinds.ini).')
            profile = settings['profiles']['modernized']
            profile['bindings'] = pc_input.rebind(profile['bindings'], a.bind)
            changed = True
        if a.play_style is not None or any(getattr(a, key) is not None for key in profiles.MOTION_MODES) or a.idle_animations is not None or a.duke_talk is not None or a.streamer_mode is not None or a.freezethrower is not None or a.breath_restore is not None or a.ladder_climbing is not None or a.hhg_look is not None or a.la_horizon is not None or a.mission_pickups is not None or a.weapon_motion is not None or a.weapon_switch is not None or a.prompt_icons is not None or a.vsync is not None or a.graphics is not None or a.auto_bio_mask is not None or a.equip_pickups is not None or a.screen_flashes is not None or a.sidearm_return is not None or a.third_person_kick is not None or a.weapon_feel is not None or a.earthquakes is not None or a.dynamic_lights is not None or a.lighting is not None or a.security_monitors is not None or a.shadow_edges is not None or a.model_shadows is not None or a.glows is not None or a.level_stats is not None or a.fps is not None or a.night_vision is not None or a.night_vision_look is not None or a.wall_view is not None or a.overhead_view is not None or a.mantle_view is not None or a.pole_view is not None or a.ladder_view is not None or a.push_view is not None or a.jetpack_view is not None or a.swim_view is not None or a.steroids is not None or a.draw_distance is not None or a.world_renderer is not None or a.geometry_precision is not None or a.texture_precision is not None or a.view_bob is not None or a.frame_rate is not None or a.jump is not None or a.jump_walls is not None or a.landing is not None or a.wall_backflip is not None or a.crouch is not None or a.dynamite is not None or a.swimming is not None or a.cpu_overclock is not None or a.cpu_timing is not None or a.widescreen is not None or a.camera_distance is not None or a.shoulder is not None or a.view is not None or a.jetpack is not None or a.aim_assist is not None or a.red_dot is not None or a.crosshair is not None or a.weapon_aim is not None or a.camera is not None or a.mouse_sensitivity is not None or a.invert_y is not None:
            controls = dict(settings['profiles']['modernized']['controls'])
            # D19Z14: the style first, so a row's own flag wins over it.
            if a.play_style is not None: controls = profiles.apply_play_style(controls, a.play_style)
            for key in profiles.MOTION_MODES:
                if getattr(a, key) is not None: controls[key] = getattr(a, key)
            if a.aim_assist is not None: controls['aim_assist'] = a.aim_assist
            if a.jetpack is not None: controls['jetpack'] = a.jetpack
            if a.widescreen is not None: controls['widescreen'] = a.widescreen
            if a.cpu_overclock is not None: controls['cpu_overclock'] = a.cpu_overclock
            if a.cpu_timing is not None: controls['cpu_timing'] = a.cpu_timing
            if a.jump is not None: controls['jump'] = a.jump
            if a.jump_walls is not None: controls['jump_walls'] = a.jump_walls
            if a.landing is not None: controls['landing'] = a.landing
            if a.wall_backflip is not None: controls['wall_backflip'] = a.wall_backflip
            if a.crouch is not None: controls['crouch'] = a.crouch
            if a.auto_bio_mask is not None: controls['auto_bio_mask'] = a.auto_bio_mask
            if a.equip_pickups is not None: controls['equip_pickups'] = a.equip_pickups
            if a.screen_flashes is not None: controls['screen_flashes'] = a.screen_flashes
            if a.sidearm_return is not None: controls['sidearm_return'] = a.sidearm_return
            if a.third_person_kick is not None: controls['third_person_kick'] = a.third_person_kick
            if a.weapon_feel is not None: controls['weapon_feel'] = a.weapon_feel
            if a.earthquakes is not None: controls['earthquakes'] = a.earthquakes
            if a.dynamic_lights is not None: controls['dynamic_lights'] = a.dynamic_lights
            if a.lighting is not None: controls['dynamic_lights'] = profiles.LIGHTING_NAMES[a.lighting]
            if a.security_monitors is not None: controls['security_monitors'] = a.security_monitors
            if a.shadow_edges is not None: controls['shadow_edges'] = a.shadow_edges
            if a.model_shadows is not None: controls['model_shadows'] = a.model_shadows
            if a.glows is not None: controls['glows'] = a.glows
            if a.vsync is not None: controls['vsync'] = a.vsync
            if a.level_stats is not None: controls['level_stats'] = a.level_stats == 'on'
            if a.fps is not None: controls['fps'] = a.fps == 'on'
            if a.night_vision is not None: controls['night_vision'] = a.night_vision
            if a.night_vision_look is not None: controls['night_vision_look'] = a.night_vision_look
            if a.breath_restore is not None: controls['breath_restore'] = a.breath_restore
            if a.ladder_climbing is not None: controls['ladder_climbing'] = a.ladder_climbing
            if a.hhg_look is not None: controls['hhg_look'] = a.hhg_look
            if a.la_horizon is not None: controls['la_horizon'] = a.la_horizon
            if a.mission_pickups is not None: controls['mission_pickups'] = a.mission_pickups
            if a.weapon_motion is not None: controls['weapon_motion'] = a.weapon_motion
            if a.weapon_switch is not None: controls['weapon_switch'] = a.weapon_switch
            if a.prompt_icons is not None: controls['prompt_icons'] = a.prompt_icons
            if a.idle_animations is not None: controls['idle_animations'] = a.idle_animations
            if a.duke_talk is not None: controls['duke_talk'] = a.duke_talk
            if a.freezethrower is not None: controls['freezethrower'] = a.freezethrower
            if a.streamer_mode is not None: controls['streamer_mode'] = a.streamer_mode
            if a.dynamite is not None: controls['dynamite'] = a.dynamite
            if a.swim_view is not None: controls['swim_view'] = a.swim_view
            if a.ladder_view is not None: controls['ladder_view'] = a.ladder_view
            if a.mantle_view is not None: controls['mantle_view'] = a.mantle_view
            if a.wall_view is not None: controls['wall_view'] = a.wall_view
            if a.overhead_view is not None: controls['overhead_view'] = a.overhead_view
            if a.pole_view is not None: controls['pole_view'] = a.pole_view
            if a.push_view is not None: controls['push_view'] = a.push_view
            if a.jetpack_view is not None: controls['jetpack_view'] = a.jetpack_view
            if a.swimming is not None: controls['swimming'] = a.swimming
            if a.steroids is not None: controls['steroids'] = a.steroids
            if a.frame_rate is not None: controls['frame_rate'] = a.frame_rate
            if a.geometry_precision is not None: controls['geometry_precision'] = a.geometry_precision
            if a.draw_distance is not None: controls['draw_distance'] = a.draw_distance
            if a.world_renderer is not None: controls['world_renderer'] = a.world_renderer
            if a.texture_precision is not None: controls['texture_precision'] = a.texture_precision
            if a.view_bob is not None: controls['view_bob'] = a.view_bob
            if a.shoulder is not None: controls['shoulder'] = a.shoulder
            if a.view is not None: controls['view'] = a.view
            if a.camera_distance is not None:
                try:
                    controls['camera_distance'] = 0 if a.camera_distance == 'original' else float(a.camera_distance)
                except ValueError:
                    raise ValueError('--camera-distance takes original or a number 768..6144.')
            if a.red_dot is not None: controls['red_dot'] = a.red_dot == 'on'
            if a.crosshair is not None: controls['crosshair'] = a.crosshair == 'on'
            if a.weapon_aim is not None: controls['weapon_aim'] = a.weapon_aim
            if a.camera is not None: controls['camera'] = a.camera
            if a.mouse_sensitivity is not None: controls['mouse_sensitivity'] = a.mouse_sensitivity
            if a.invert_y is not None: controls['invert_y'] = a.invert_y == 'on'
            # D23P2: a flag for a row a grade sets makes the profile CUSTOM
            # (D23AF8: FRAME RATE is not one of them).
            if (a.dynamic_lights is not None or a.lighting is not None or a.shadow_edges is not None or
                    a.draw_distance is not None):
                controls['graphics'] = 'custom'
            if a.graphics is not None: controls['graphics'] = a.graphics
            settings['profiles']['modernized']['controls'] = profiles.validate_controls(profiles.settle_play_style(controls))
            changed = True
        if a.settings:
            edited = profiles.menu(settings)
            if edited is None:
                return 0
            settings = edited
            changed = True
        if changed:
            profiles.save(a.settings_file, settings)
    except (OSError, ValueError) as exc:
        p.error(str(exc))
    except (EOFError, KeyboardInterrupt):
        print('\nSettings canceled; no selection saved.')
        return 0
    print(profiles.describe(settings), flush=True)
    if a.show_bindings:
        if settings['active'] == 'vanilla':
            print('PC action bindings are inactive in Vanilla; it uses runtime keybinds.ini.')
        print(pc_input.describe(settings['profiles'][settings['active']]['bindings']))
    if a.settings or a.show_settings or a.reset_profile or a.bind or a.show_bindings:
        return 0
    exe = place.exe()
    if not exe.is_file():
        p.error(place.missing)
    print(place.describe(exe), flush=True)
    failed = place.prepare(p)
    if failed:
        return failed
    game_config = place.game_config()
    # D23P2: GRAPHICS. A grade (AUTO: picked from the measured GPU probe) sets
    # its rows for this launch; the menu shows them and saves them back.
    graphics_auto = None
    if settings['active'] == 'modernized':
        mod = settings['profiles']['modernized']
        grade = mod['controls']['graphics']
        # Only AUTO measures; otherwise the menu's AUTO uses the last measurement.
        if mod['presentation']['renderer'] == 'opengl':
            graphics_auto = (gpu_auto.resolve_grade(exe, place.gpu_cache, log=lambda line: print(line, flush=True))
                             if grade == 'auto' else gpu_auto.cached_grade(exe, place.gpu_cache))
        grade = (graphics_auto or 'balanced') if grade == 'auto' else grade
        if grade in profiles.GRAPHICS_GRADES:
            settings = json.loads(json.dumps(settings))
            mod = settings['profiles']['modernized']
            mod['presentation'], mod['controls'] = profiles.apply_graphics(mod['presentation'], mod['controls'], grade)
            print(f"Graphics: {grade}" + (' (AUTO)' if settings['profiles']['modernized']['controls']['graphics'] == 'auto' else ''), flush=True)
    # D23W: AUTO internal resolution, measured once per GPU and driver.
    presentation = settings['profiles'][settings['active']]['presentation']
    auto_scale = (gpu_auto.resolve(exe, place.gpu_cache, log=lambda line: print(line, flush=True))
                  if presentation['internal_scale'] == 0 and presentation['renderer'] == 'opengl' else None)
    command = [str(exe), '--game', str(game_config),
               '--disc', str(place.disc()),
               '--memcard-dir', str(a.memcard_dir.resolve()), '--debug-port', str(a.debug_port),
               *profiles.presentation_args(presentation, auto_scale),
               '--presentation-state', str(profiles.presentation_state_path(a.settings_file.resolve())),
               '--headless' if a.headless else '--no-launcher']
    env = os.environ.copy()
    # Retired action overrides must not leak from an older launch environment.
    env.pop('DNTTK_USE_VIEW', None)
    env.pop('DNTTK_MIRROR_VIEW', None)
    # Per-batch GL timer queries are diagnostics, not normal presentation work.
    # Preserve an explicit override; profiling sessions can opt back in.
    env.setdefault('PSX_GL_PERF', '1' if env.get('PSX_REPLAY_PROFILE') == '1' else '0')
    env['DNTTK_INPUT_MODE'] = settings['active']
    env['DNTTK_INPUT_BINDINGS'] = pc_input.wire(settings['profiles'][settings['active']]['bindings'])
    env['DNTTK_PAD_BINDINGS'] = pad_input.wire(settings['profiles'][settings['active']]['pad_bindings'])  # D19AG
    controls = settings['profiles'][settings['active']]['controls']
    env['DNTTK_CONTROL_SCHEME'] = controls['scheme'] if settings['active'] == 'modernized' else 'legacy'
    env['DNTTK_AIM_ASSIST'] = controls['aim_assist'] if settings['active'] == 'modernized' else 'off'
    env['DNTTK_RED_DOT'] = '0' if settings['active'] == 'modernized' and not controls['red_dot'] else '1'
    env['DNTTK_CROSSHAIR'] = '1' if controls['crosshair'] else '0'
    env['DNTTK_WEAPON_AIM'] = controls['weapon_aim'] if settings['active'] == 'modernized' else 'original'
    env['DNTTK_CAMERA_MODE'] = controls['camera'] if settings['active'] == 'modernized' else 'original'
    env['DNTTK_ALWAYS_RUN'] = '1' if controls['always_run'] == 'on' else '0'  # D09G
    env['DNTTK_CONTROLLER_RUN'] = controls['controller_run']  # D09D
    env['DNTTK_CONTROLLER_FEEL'] = controls['controller_feel']
    env['DNTTK_VIBRATION'] = str(controls['vibration'])  # D09C
    env['DNTTK_CONTROLLER_SPEED'] = str(controls['controller_speed'])
    env['DNTTK_SPLIT_DEVICES'] = controls['split_devices']
    env['DNTTK_CONTROLLER_DEADZONE'] = str(controls['controller_deadzone'])
    env['DNTTK_CONTROLLER_INVERT_Y'] = '1' if controls['controller_invert_y'] else '0'
    env['DNTTK_MOUSE_SENSITIVITY'] = str(controls['mouse_sensitivity'])
    env['DNTTK_MOUSE_INVERT_Y'] = '1' if controls['invert_y'] else '0'
    env['DNTTK_JETPACK'] = controls['jetpack'] if settings['active'] == 'modernized' else 'eduke32'
    modernized = settings['active'] == 'modernized'
    # D15 owns the player options; legacy screen-position lookup stays off.
    env['PSX_GEOMETRY_CORRECTION'] = '0'
    env['PSX_PERSPECTIVE_TEXTURING'] = '0'
    env['PSX_PGXP_CPU_MODE'] = '0'
    precision_supported = modernized and settings['profiles'][settings['active']]['presentation']['renderer'] == 'opengl'
    env['DNTTK_GEOMETRY_PRECISION'] = controls['geometry_precision'] if precision_supported else 'original'
    env['DNTTK_TEXTURE_PRECISION'] = controls['texture_precision'] if precision_supported else 'original'
    if modernized and not precision_supported and any(controls[k] == 'corrected' for k in ('geometry_precision','texture_precision')):
        print('Mesh precision requires OpenGL; this software-renderer session uses Original.', file=sys.stderr)
    # D17P: render-only view limits; Vanilla keeps the original.
    env['DNTTK_DRAW_DISTANCE'] = controls['draw_distance'] if modernized else 'original'
    # D17AR6: Classic turns Polymorph's switches off. D40: the game derives
    # them from this live choice (OPTIONS switches it in game); explicit
    # developer values still win. Vanilla never reaches them; the near path
    # stays for first person and widescreen.
    env['DNTTK_WORLD_RENDERER'] = controls['world_renderer'] if modernized else 'classic'
    # Explicit developer overrides remain session-only; ordinary launches use the profile.
    if modernized:
        env.setdefault('DNTTK_FP_FOV', str(controls['first_person_fov']))
    else:
        env['DNTTK_FP_FOV'] = '64'
    env['DNTTK_CAMERA_DISTANCE'] = str(controls['camera_distance'] if modernized else 0)
    env['DNTTK_CAMERA_SHOULDER'] = controls['shoulder'] if modernized else 'center'
    env['DNTTK_CAMERA_VIEW'] = controls['view'] if modernized else 'third'
    env['DNTTK_WIDESCREEN'] = controls['widescreen'] if modernized else 'off'
    env['PSX_CPU_OVERCLOCK'] = str(controls['cpu_overclock'] if modernized else 100)
    env['DNTTK_CPU_TIMING'] = controls['cpu_timing'] if modernized else 'accurate'
    env['DNTTK_JUMP'] = controls['jump'] if modernized else 'assisted'
    # D19Z14, D08AH: PLAY STYLE (for the menu) and the motion rows; Vanilla is the original.
    env['DNTTK_PLAY_STYLE'] = controls['play_style'] if modernized else 'classic'
    env['DNTTK_PLAY_STYLE_CUSTOM'] = ','.join(f'{k}={v}' for k, v in controls['play_style_custom'].items()) if modernized else ''
    env['DNTTK_SCHEME_AIM'] = ','.join(f"{scheme}.{k}={int(v) if type(v) is bool else v}"
                                       for scheme, rows in controls['scheme_aim'].items() for k, v in rows.items()) if modernized else ''
    for key in profiles.MOTION_MODES:
        env['DNTTK_' + key.upper()] = controls[key] if modernized else profiles.PLAY_STYLES['classic'][key]
    env['DNTTK_JUMP_WALLS'] = controls['jump_walls'] if modernized else 'original'
    env['DNTTK_LANDING'] = controls['landing'] if modernized else 'original'
    env['DNTTK_WALL_BACKFLIP'] = controls['wall_backflip'] if modernized else 'original'
    env['DNTTK_CROUCH'] = controls['crouch'] if modernized else 'original'
    for key in profiles.SOUND_DEFAULTS:
        env.pop('DNTTK_' + key.upper(), None)
        if modernized and controls[key] >= 0:
            env['DNTTK_' + key.upper()] = str(controls[key])
    env['DNTTK_AUTO_BIO_MASK'] = controls['auto_bio_mask'] if modernized else 'off'
    env['DNTTK_EQUIP_PICKUPS'] = controls['equip_pickups'] if modernized else 'never'
    env['DNTTK_SCREEN_FLASHES'] = controls['screen_flashes'] if modernized else 'off'
    env['DNTTK_SIDEARM_RETURN'] = controls['sidearm_return'] if modernized else 'never'
    env['DNTTK_TP_KICK'] = controls['third_person_kick'] if modernized else 'original'
    env['DNTTK_WEAPON_FEEL'] = controls['weapon_feel'] if modernized else 'modern'
    env['DNTTK_EARTHQUAKES'] = controls['earthquakes'] if modernized else 'off'
    env['DNTTK_LIGHTS'] = controls['dynamic_lights'] if modernized else 'off'
    env['DNTTK_SECURITY_MONITORS'] = controls['security_monitors'] if modernized else 'ttk'
    env['DNTTK_SHADOW_EDGES'] = controls['shadow_edges'] if modernized else 'simple'
    env['DNTTK_MODEL_SHADOWS'] = controls['model_shadows'] if modernized else 'off'   # D41S
    env['DNTTK_GLOWS'] = controls['glows'] if modernized else 'off'
    # D23X: VSYNC (the original presentation's swap interval); Vanilla keeps the runtime's.
    env['DNTTK_VSYNC'] = controls['vsync'] if modernized else 'on'
    if modernized: env.setdefault('PSX_VSYNC', profiles.VSYNC_SWAP_INTERVAL[controls['vsync']])
    # D23P2: the GRAPHICS setting and the grade AUTO stands for here (OPTIONS).
    env['DNTTK_GRAPHICS'] = controls['graphics'] if modernized else 'custom'
    env['DNTTK_GRAPHICS_AUTO'] = graphics_auto or 'balanced'
    env.pop('DNTTK_WEAPON_FEEL_CPU', None)
    if a.fire_cpu == 'off': env['DNTTK_WEAPON_FEEL_CPU'] = '100'
    env['DNTTK_LEVEL_STATS'] = '1' if modernized and controls['level_stats'] else '0'
    if modernized and controls['fps']: env['PSX_FPS_TELEMETRY'] = '1'
    env['DNTTK_NIGHT_VISION'] = controls['night_vision'] if modernized else 'original'
    env['DNTTK_NIGHT_VISION_LOOK'] = controls['night_vision_look'] if modernized else 'original'   # D08A44
    env['DNTTK_BREATH_RESTORE'] = controls['breath_restore'] if modernized else 'classic'   # D08O6
    env['DNTTK_HHG_LOOK'] = controls['hhg_look'] if modernized else 'original'   # D08A51
    env['DNTTK_LA_HORIZON'] = controls['la_horizon'] if modernized else 'original'   # D17CE2
    env['DNTTK_MISSION_PICKUPS'] = controls['mission_pickups'] if modernized else 'off'   # D22H3A
    env['DNTTK_WEAPON_MOTION'] = controls['weapon_motion'] if modernized else 'off'   # D36N
    env['DNTTK_WEAPON_SWITCH'] = controls['weapon_switch'] if modernized else 'classic'   # D63
    env['DNTTK_PROMPT_ICONS'] = controls['prompt_icons'] if modernized else 'playstation'   # D19F
    env['DNTTK_LADDER_CLIMBING'] = controls['ladder_climbing'] if modernized else 'classic'   # D08J10
    env['DNTTK_IDLE_ANIMATIONS'] = controls['idle_animations'] if modernized else 'on'   # D53B
    env['DNTTK_DUKE_TALK'] = controls['duke_talk'] if modernized else 'on'   # D53B
    env['DNTTK_FREEZETHROWER'] = controls['freezethrower'] if modernized else 'original'   # D77
    env['DNTTK_STREAMER_MODE'] = controls['streamer_mode'] if modernized else 'off'   # D76
    env['DNTTK_DYNAMITE'] = controls['dynamite'] if modernized else 'original'
    env['DNTTK_SWIM_VIEW'] = controls['swim_view'] if modernized else 'legacy-third'
    env['DNTTK_LADDER_VIEW'] = controls['ladder_view'] if modernized else 'legacy-third'
    env['DNTTK_MANTLE_VIEW'] = controls['mantle_view'] if modernized else 'legacy-third'
    env['DNTTK_WALL_VIEW'] = controls['wall_view'] if modernized else 'legacy-third'
    env['DNTTK_OVERHEAD_VIEW'] = controls['overhead_view'] if modernized else 'legacy-third'
    env['DNTTK_POLE_VIEW'] = controls['pole_view'] if modernized else 'legacy-third'
    env['DNTTK_PUSH_VIEW'] = controls['push_view'] if modernized else 'legacy-third'
    env['DNTTK_JETPACK_VIEW'] = controls['jetpack_view'] if modernized else 'legacy-third'
    env['DNTTK_SWIMMING'] = controls['swimming'] if modernized else 'original'
    env['DNTTK_STEROIDS'] = controls['steroids'] if modernized else 'original'
    # D17: presentation rate. Above/below 60 the runtime presents on its own
    # display deadlines; the guest keeps its original VBlank timing.
    env['DNTTK_FRAME_RATE'] = controls['frame_rate'] if modernized else 'original'
    # D17B: ordered single-pass transparency batching, validated against the
    # isolated path pixel-for-pixel. D35J5 also needs the mixed path at native
    # rates to preserve HUD icons over the frozen first-person scene.
    env.setdefault('PSX_GL_ORDERED_SEMI_BATCH', '1' if modernized else '0')
    env.setdefault('DNTTK_STATUS_BARS', controls['status_bars'] if modernized else 'native')
    env.setdefault('DNTTK_FP_LEGS', controls['first_person_legs'] if modernized else 'off')
    env.setdefault('DNTTK_VIEW_BOB', controls['view_bob'] if modernized else 'off')
    # D23AK (user-accepted 2026-11-18): the lighter redraw worker and its
    # presentation (note 510 section 6). Modernized only; an explicit value in
    # the environment (developer A/B, e.g. PSX_RW_LEAN=0) wins.
    if modernized:
        for key, value in MODERNIZED_REDRAW_DEFAULTS.items(): env.setdefault(key, value)
    env['DNTTK_CAMERA_STATE_FILE'] = str(profiles.camera_state_path(a.settings_file.resolve())) if modernized else ''
    # D19: the in-game OPTIONS screens (Modernized) save confirmed settings here.
    env['DNTTK_MENU_SETTINGS_FILE'] = str(profiles.menu_settings_path(a.settings_file.resolve())) if modernized else ''
    env['DNTTK_MENU_PRESENTATION'] = profiles.menu_presentation(settings['profiles']['modernized']['presentation'])
    if a.diagnostics:
        env['PSX_FNTRACE_ALL'] = '1'
        env['PSX_EXIT_HALT'] = '1'
        # D23I: also record the SIO/audio history rings (up to about 180 MiB).
        env.setdefault('PSX_TRACE_HISTORY', '1')
    else:
        # Player sessions: keep the runtime's always-on forensic rings (per-store
        # traces, per-frame full-VRAM readback) quiet; they cost emulation time.
        env.setdefault('PSX_FORENSICS', '0')
    if a.state_menu:
        env['PSX_STATE_MENU'] = '1'   # D19AR
    if a.trace_allocations:
        trace_allocations(env)
    place.environment(env)
    env['DNTTK_POWER_SAVER'] = 'on' if host_power.load(a.settings_file) else 'off'   # D23AQ, D24W6: the game asks the system
    if a.no_session_log:
        status = place.call(command, env)
    else:
        about = [*place.about(), f"{settings['active']}: {presentation['renderer']}, scale {presentation['internal_scale'] or f'auto ({auto_scale})'}, "
                 f"{presentation['display']}, frame rate {controls['frame_rate']}, vsync {controls['vsync']}, graphics {controls['graphics']} ({graphics_auto})"]
        status = run_with_session_log(command, env, place, about=about)
    save_menu_settings(a.settings_file)
    save_camera_state(a.settings_file)
    save_presentation_state(a.settings_file, settings['active'])
    return status


# D23AK: Modernized defaults for the redraw workers and their presentation.
#   PSX_RW_LEAN: exact per-job cuts in the workers and the fast CPU timing
#     model in worker jobs (identical redraw streams, checked word for word);
#   PSX_RW_RESTORE: a job that redraws the image its worker holds restores only
#     the pages the previous job wrote (D23N5);
#   PSX_PUBLISH_TRACK: a publish copies only the pages written since (D23Y10);
#   PSX_PLACEMENT_RENDER=all: on a 2-core SMT CPU the render thread may run on
#     either core (D23Y4 kept it on the workers' core);
#   DNTTK_REDRAW_ONLY_OBJECTS: a hidden redraw-only live frame emits no world
#     objects (Duke's own layers still draw);
#   DNTTK_REPLAY_FLOOR_WAIT=15: the first wait after the governor's fallback
#     (was 120 s; a retry that falls behind returns at once, repeats double it).
# D23AO (user, 2026-11-19: the frame rate is maintained; the game may struggle
# where it must, and the work optimizes those struggle points): the
# frame rate never changes during play. DNTTK_REPLAY_FLOOR=0: no fallback to
# the original presentation; DNTTK_REPLAY_SHED=0: no 2nd/3rd-refresh steps.
# Where the computer cannot keep up, the game itself runs a little slow there.
MODERNIZED_REDRAW_DEFAULTS = {
    'PSX_RW_LEAN': '1',
    'PSX_RW_RESTORE': '1',
    'PSX_PUBLISH_TRACK': '1',
    'PSX_PLACEMENT_RENDER': 'all',
    'DNTTK_REDRAW_ONLY_OBJECTS': '1',
    'DNTTK_REPLAY_FLOOR_WAIT': '15',
    'DNTTK_REPLAY_FLOOR': '0',
    'DNTTK_REPLAY_SHED': '0',
}


def save_presentation_state(settings_file, mode):
    """Remember the window as the session left it (windowed/fullscreen, width)."""
    try:
        settings, _ = profiles.load(settings_file)
        if profiles.absorb_presentation_state(settings_file, settings, mode):
            profiles.save(settings_file, settings)
            presentation = settings['profiles'][mode]['presentation']
            print(f"Saved display {presentation['display']} (F11: {presentation['fullscreen_mode']}), "
                  f"window width {presentation['window_width'] or 'fit the display'}.", flush=True)
    except (OSError, ValueError) as exc:
        print(f'Display preferences not saved: {exc}', file=sys.stderr, flush=True)


def save_menu_settings(settings_file):
    """Fold the settings confirmed in the in-game OPTIONS screens into the profile (D19)."""
    try:
        settings, _ = profiles.load(settings_file)
        if profiles.absorb_menu_settings(settings_file, settings):
            profiles.save(settings_file, settings)
            print('Saved the in-game OPTIONS settings.', flush=True)
    except (OSError, ValueError) as exc:
        print(f'In-game OPTIONS settings not saved: {exc}', file=sys.stderr, flush=True)


def save_camera_state(settings_file):
    """Fold the session's Alt-wheel distance, shoulder side and view into the profile."""
    try:
        settings, _ = profiles.load(settings_file)
        if profiles.absorb_camera_state(settings_file, settings):
            profiles.save(settings_file, settings)
            controls = settings['profiles']['modernized']['controls']
            print(f"Saved camera distance {controls['camera_distance'] or 'original'}, shoulder {controls['shoulder']}, view {controls['view']} person.", flush=True)
    except (OSError, ValueError) as exc:
        print(f'Camera preferences not saved: {exc}', file=sys.stderr, flush=True)


def ensure_movie_shard():
    """Rebuild the native intro-FMV shard if game.local.toml moved its cache
    namespace since the last build (~0.2 s when current). A failure only warns:
    the game still runs, with the intro decoded by the interpreter."""
    result = subprocess.run([sys.executable, str(ROOT / 'tools/local/build_movie_overlay.py'),
                             '--if-ready', '--quiet'], cwd=ROOT)
    if result.returncode != 0:
        print('WARNING: native movie shard unavailable; the intro FMV may stutter. '
              'Rebuild with: python3 tools/local/build_movie_overlay.py', file=sys.stderr, flush=True)


def trace_allocations(env, keep=5):
    """D23BD: preload tools/local/alloc_trace.c (built on demand) so every
    large allocation in the game, the GL driver's included, is logged with its
    call stack. The game itself is unchanged."""
    import datetime
    if not sys.platform.startswith('linux'):
        raise SystemExit('--trace-allocations is Linux only')
    src = ROOT / 'tools' / 'local' / 'alloc_trace.c'
    lib = ROOT / 'build-local' / 'alloc_trace.so'
    if not lib.exists() or lib.stat().st_mtime < src.stat().st_mtime:
        subprocess.run(['cc', '-O2', '-fPIC', '-shared', '-o', str(lib), str(src), '-ldl'], check=True)
    log_dir = ROOT / 'build-local' / 'logs'
    log_dir.mkdir(parents=True, exist_ok=True)
    for stale in sorted(log_dir.glob('alloc-*.log'))[:-(keep - 1) or None]:
        for f in (stale, Path(str(stale) + '.maps')):
            try:
                f.unlink()
            except OSError:
                pass
    path = log_dir / datetime.datetime.now().strftime('alloc-%Y%m%d-%H%M%S.log')
    env['LD_PRELOAD'] = ' '.join(x for x in (str(lib), env.get('LD_PRELOAD', '')) if x)
    env['ALLOC_TRACE_LOG'] = str(path)
    print(f'allocation trace: {path}', flush=True)


def run_with_session_log(command, env, place, keep=20, about=()):
    """Mirror the runtime's stderr ([TTK input]/[TTK lease] diagnostics) into
    the logs folder so a playtest report can be checked afterwards. stdout stays
    on the terminal untouched; nothing under saves/ is written."""
    import datetime
    log_dir = place.logs
    log_dir.mkdir(parents=True, exist_ok=True)
    for stale in sorted(log_dir.glob('session-*.log'))[:-(keep - 1) or None]:
        try:
            stale.unlink()
        except OSError:
            pass
    path = log_dir / datetime.datetime.now().strftime('session-%Y%m%d-%H%M%S.log')
    print(f'session log: {path}', flush=True)
    proc = game_code.start_patiently(lambda: subprocess.Popen(command, cwd=place.cwd, env=env, stderr=subprocess.PIPE, **place.inherited()),
                                     'the game', game_code.Children.log)
    place.started(proc)
    terminal = getattr(sys.stderr, 'buffer', None)   # none without a console on Windows
    log = None
    try:
        try:
            log = path.open('wb')
            for line in about:
                log.write(f'[launch] {line}\n'.encode('utf-8', 'replace'))
            log.flush()
        except OSError:
            pass
        # Read to the end whatever happens to the copies: a full pipe stops the game.
        for line in proc.stderr:
            if terminal:
                try:
                    terminal.write(line)
                    terminal.flush()
                except (OSError, ValueError):
                    terminal = None
            if log:
                try:
                    log.write(line)
                    log.flush()
                except OSError:
                    pass     # a full disk may have room again later
    except KeyboardInterrupt as e:
        if getattr(e, 'end_game', False):   # the launcher was ended, not the terminal's Ctrl+C
            proc.terminate()
    finally:
        if log:
            try:
                log.close()
            except OSError:
                pass
    try:
        return proc.wait()
    except KeyboardInterrupt:
        proc.terminate()
        return proc.wait()


if __name__ == '__main__':
    raise SystemExit(main())
