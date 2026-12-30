import math
import re
import copy
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[2] / 'tools/local'
sys.path.insert(0, str(TOOLS))
import player_profiles as profiles
import pc_input
import pad_input
import run
import gpu_auto

# D23W: launches in these tests never run the real GPU probe or touch the
# player's probe cache (read or written); AUTO resolves to a fixed fake measurement.
_probe_dir = tempfile.TemporaryDirectory()
_probe_cache = Path(_probe_dir.name) / 'gpu-probe.json'
_probe_patches = [patch.object(gpu_auto, 'DEFAULT_CACHE', _probe_cache),
                  patch.object(run.Place, 'gpu_cache', _probe_cache),   # its own copy of the path, taken at import
                  patch.object(gpu_auto, 'run_probe', return_value={'ms': 6.5, 'renderer': 'test', 'version': 'test'})]


def setUpModule():
    for p in _probe_patches:
        p.start()


def tearDownModule():
    for p in _probe_patches:
        p.stop()
    _probe_dir.cleanup()


class ProfilesTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / 'profiles.json'

    def cli(self, *args):
        return subprocess.run([sys.executable, str(TOOLS / 'run.py'), '--settings-file', str(self.path),
                               '--show-settings', *args], capture_output=True, text=True, check=True).stdout

    def test_pending_pre_hud_menu_bindings_keep_camera_confirmation(self):
        settings = profiles.defaults()
        bindings = {k: v for k, v in pc_input.DEFAULTS.items() if k not in ('hud_less', 'hud_more')}
        bindings['camera_recenter'] = 'Minus'
        profiles.menu_settings_path(self.path).write_text(json.dumps(dict(version=1, active='modernized',
            controls=dict(first_person_fov=81, camera_distance=2473), presentation={}, bindings=bindings)))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        pr = settings['profiles']['modernized']
        self.assertEqual((pr['controls']['first_person_fov'], pr['controls']['camera_distance']), (81, 2473))
        self.assertEqual(pr['bindings']['camera_recenter'], 'Minus')
        self.assertEqual(pr['bindings']['hud_less'], 'Unbound')
        self.assertEqual(pr['bindings']['hud_more'], 'Equals')

    def test_hud_migration_and_sidecar(self):
        old = profiles.defaults()
        old['version'] = 59
        for pr in old['profiles'].values():
            pr['controls'].pop('status_bars')
            pr['bindings'].pop('hud_less')
            pr['bindings'].pop('hud_more')
            pr['bindings']['camera_recenter'] = 'Minus'
        self.path.write_text(json.dumps(old))
        settings, _ = profiles.load(self.path)
        self.assertEqual(settings['version'],101)
        pr = settings['profiles']['modernized']
        self.assertEqual(pr['controls']['status_bars'], 'borderless')
        self.assertEqual(pr['bindings']['camera_recenter'], 'Minus')
        self.assertEqual(pr['bindings']['hud_less'], 'Unbound')
        self.assertEqual(pr['bindings']['hud_more'], 'Equals')
        for value in ('full', 'hidden', 'borderless'):
            profiles.menu_settings_path(self.path).write_text(json.dumps(dict(version=1, active='modernized',
                controls=dict(status_bars=value), presentation={})))
            self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
            profiles.save(self.path, settings)
            self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['status_bars'], value)

    def test_fov_migration_invalid_recovery_and_distance_preservation(self):
        for raw in (None, True, 'wide', float('nan'), float('inf'), 59, 121, 60, 64, 75, 90, 91, 120):
            settings = profiles.defaults()
            settings['version'] = 57
            controls = settings['profiles']['modernized']['controls']
            controls.update(camera_distance=2345, shoulder='left')
            if raw is None:
                controls.pop('first_person_fov')
            else:
                controls['first_person_fov'] = raw
            self.path.write_text(json.dumps(settings))
            loaded, _ = profiles.load(self.path)
            controls = loaded['profiles']['modernized']['controls']
            self.assertEqual(controls['first_person_fov'], raw if type(raw) in (int, float) and math.isfinite(raw) and 60 <= raw <= 120 else 90)
            self.assertEqual((controls['camera_distance'], controls['shoulder']), (0, 'center'))   # D10I: once, schema 93
            controls.update(camera_distance=2345, shoulder='left')
            profiles.save(self.path, loaded)
            self.assertEqual(profiles.load(self.path)[0], loaded)

    def test_legs_migration_and_sidecar(self):
        old = profiles.defaults()
        old['version'] = 58
        for pr in old['profiles'].values():
            pr['controls'].pop('first_person_legs')
            pr['controls']['mouse_sensitivity'] = 0.25
        self.path.write_text(json.dumps(old))
        settings, _ = profiles.load(self.path)
        self.assertEqual(settings['profiles']['modernized']['controls']['first_person_legs'], 'on')
        for value in ('off', 'on'):
            profiles.menu_settings_path(self.path).write_text(json.dumps(dict(version=1, active='modernized',
                controls=dict(first_person_legs=value), presentation={})))
            self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
            profiles.save(self.path, settings)
            controls = profiles.load(self.path)[0]['profiles']['modernized']['controls']
            self.assertEqual((controls['first_person_legs'], controls['mouse_sensitivity']), (value, 0.25))
        controls['first_person_legs'] = 'invalid'
        self.assertEqual(profiles.validate_controls(controls)['first_person_legs'], 'on')

    def test_saved_fov_launch_and_vanilla_exclusion(self):
        settings = profiles.defaults()
        settings['profiles']['modernized']['controls']['first_person_fov'] = 81
        settings['profiles']['modernized']['controls']['first_person_legs'] = 'off'
        settings['profiles']['modernized']['controls']['status_bars'] = 'borderless'
        profiles.save(self.path, settings)
        with patch.dict(os.environ, {}, clear=True), patch.object(Path, 'is_file', return_value=True), \
                patch.object(run.subprocess, 'call', return_value=0) as launch, \
                patch.object(run, 'ensure_movie_shard'):
            args = ['--settings-file', str(self.path), '--no-session-log']
            run.main(args)
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_FP_FOV'], '81')
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_FP_LEGS'], 'off')
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_STATUS_BARS'], 'borderless')
            run.main(args + ['--vanilla'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_FP_FOV'], '64')
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_STATUS_BARS'], 'native')
            with patch.dict(os.environ, {'DNTTK_FP_FOV': '75'}):
                run.main(args)
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_FP_FOV'], '75')
            self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['first_person_fov'], 81)

    def test_camera_slider_sidecar_roundtrip(self):
        settings = profiles.defaults()
        side = profiles.menu_settings_path(self.path)
        for fov, distance in ((60, 768), (90, 6144), (120, 2473), (68, 2473), (64, 0)):
            side.write_text(json.dumps({'version': 1, 'active': 'modernized',
                'controls': {'first_person_fov': fov, 'camera_distance': distance},
                'presentation': {}}))
            self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
            profiles.save(self.path, settings)
            controls = profiles.load(self.path)[0]['profiles']['modernized']['controls']
            self.assertEqual((controls['first_person_fov'], controls['camera_distance']), (fov, distance))

    def test_split_seat_migration_and_persistence(self):
        old=profiles.defaults();old['version']=55
        for profile in old['profiles'].values():profile['controls'].pop('split_devices')
        old['profiles']['modernized']['controls']['controller_speed']=225
        self.path.write_text(json.dumps(old))
        settings,_=profiles.load(self.path)
        controls=settings['profiles']['modernized']['controls']
        self.assertEqual((settings['version'],controls['split_devices'],controls['controller_speed']),
                         (101,'two-pads',225))
        profiles.menu_settings_path(self.path).write_text(json.dumps(dict(version=1,active='modernized',
            controls=dict(split_devices='keyboard-pad'),presentation={})))
        self.assertTrue(profiles.absorb_menu_settings(self.path,settings))
        profiles.save(self.path,settings)
        controls=profiles.load(self.path)[0]['profiles']['modernized']['controls']
        self.assertEqual(controls['split_devices'],'keyboard-pad')
        for value in ('auto',1,None):
            with self.assertRaises(ValueError):profiles.validate_controls({**controls,'split_devices':value})

    def test_controller_migration_and_menu_persistence(self):
        old=profiles.defaults();old['version']=54
        for profile in old['profiles'].values():
            for key in profiles.CONTROLLER_DEFAULTS:profile['controls'].pop(key)
        old['profiles']['modernized']['controls']['mouse_sensitivity']=0.37
        self.path.write_text(json.dumps(old))
        settings,notes=profiles.load(self.path)
        controls=settings['profiles']['modernized']['controls']
        self.assertEqual(controls['mouse_sensitivity'],0.37)
        self.assertEqual({k:controls[k] for k in profiles.CONTROLLER_DEFAULTS},profiles.CONTROLLER_DEFAULTS)
        profiles.menu_settings_path(self.path).write_text(json.dumps(dict(version=1,active='modernized',
            controls=dict(controller_speed=225,controller_deadzone=25,controller_invert_y=True),presentation={})))
        self.assertTrue(profiles.absorb_menu_settings(self.path,settings))
        profiles.save(self.path,settings)
        controls=profiles.load(self.path)[0]['profiles']['modernized']['controls']
        self.assertEqual((controls['controller_speed'],controls['controller_deadzone'],controls['controller_invert_y']),(225,25,True))
        for key,value in [('controller_speed',float('nan')),('controller_speed',400),('controller_deadzone',0),('controller_invert_y',1)]:
            with self.assertRaises(ValueError):profiles.validate_controls({**controls,key:value})

    def test_controller_feel_migration(self):
        # D09D, schema 97: the old default speed and dead zone move to the new ones, changed values stay.
        for old_speed,old_zone,speed,zone in ((180,20,200,15),(225,20,225,15),(180,10,200,10)):
            old=profiles.defaults();old['version']=96
            for profile in old['profiles'].values():
                for key in ('controller_run','controller_feel'):profile['controls'].pop(key)
                profile['controls'].update(controller_speed=old_speed,controller_deadzone=old_zone,controller_invert_y=True)
            self.path.write_text(json.dumps(old))
            settings,_=profiles.load(self.path)
            controls=settings['profiles']['modernized']['controls']
            self.assertEqual((settings['version'],controls['controller_run'],controls['controller_feel'],controls['controller_speed'],
                              controls['controller_deadzone'],controls['controller_invert_y']),(101,'always','balanced',speed,zone,True))
        controls.update(controller_run='toggle',controller_feel='quick',controller_speed=180,controller_deadzone=20)
        profiles.save(self.path,settings)   # from 97 on, 180 and 20 are the player's own choice
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls'],controls)
        for key,value in (('controller_run','auto'),('controller_run',None),('controller_feel','push')):
            with self.assertRaises(ValueError):profiles.validate_controls({**controls,key:value})

    def test_vibration_migration(self):
        # D09C, schema 98: VIBRATION starts at full strength; 0 is off and stays.
        old=profiles.defaults();old['version']=97
        for profile in old['profiles'].values():profile['controls'].pop('vibration')
        self.path.write_text(json.dumps(old))
        settings,_=profiles.load(self.path)
        controls=settings['profiles']['modernized']['controls']
        self.assertEqual((settings['version'],controls['vibration']),(101,100))
        controls['vibration']=0
        profiles.save(self.path,settings)
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['vibration'],0)
        for value in (-1,101,True,50.0,None,'on'):
            with self.assertRaises(ValueError):profiles.validate_controls({**controls,'vibration':value})

    def test_action_view_contract_and_current_settings(self):
        for value in ('first', 'legacy-third'):
            self.assertEqual(profiles.validate_action_view(value), value)
        for value in ('third', 'FIRST', '', None, False, 0, [], {}):
            with self.assertRaises(ValueError):
                profiles.validate_action_view(value)
        self.assertEqual(profiles.DEFAULT_CONTROLS['swim_view'], 'first')
        output = self.cli('--view', 'first')
        self.assertIn('first-person supports swimming and jetpack flight', output)
        self.assertNotIn('swimming and jetpack flight use third person', output)

    def test_swim_view_migration_persistence_and_launch(self):
        old = profiles.defaults()
        old['version'] = 40
        for profile in old['profiles'].values():
            profile['controls'].pop('swim_view')
            profile['controls']['view'] = 'first'
            profile['controls']['swimming'] = 'original'
        raw = json.dumps(old)
        self.path.write_text(raw)
        settings, notes = profiles.load(self.path)
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual((settings['version'], controls['swim_view'], controls['view'], controls['swimming']),
                         (101,'first', 'first', 'original'))
        self.assertEqual(next(self.path.parent.glob('*.recovered-*')).read_text(), raw)
        side = profiles.menu_settings_path(self.path)
        side.write_text(json.dumps({'version': 1, 'active': 'modernized',
                                    'controls': {'swim_view': 'legacy-third'}, 'presentation': {}}))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        camera = profiles.camera_state_path(self.path)
        camera.write_text(json.dumps({'view': 'third', 'shoulder': 'left', 'camera_distance': 2048}))
        self.assertTrue(profiles.absorb_camera_state(self.path, settings))
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual(controls['swim_view'], 'legacy-third')
        profiles.save(self.path, settings)
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['swim_view'], 'legacy-third')
        for invalid in ('third', None, [], False):
            bad = dict(controls, swim_view=invalid)
            with self.assertRaises(ValueError): profiles.validate_controls(bad)
        with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'):
            base = ['--settings-file', str(self.path), '--no-session-log']
            run.main(base)
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SWIM_VIEW'], 'legacy-third')
            run.main(base + ['--swim-view', 'first'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SWIM_VIEW'], 'first')
            run.main(base + ['--vanilla'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SWIM_VIEW'], 'legacy-third')
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['swim_view'], 'first')

    def test_jetpack_view_migration_persistence_and_launch(self):
        old = profiles.defaults()
        old['version'] = 41
        for profile in old['profiles'].values():
            profile['controls'].pop('jetpack_view')
            profile['controls']['view'] = 'first'
            profile['controls']['jetpack'] = 'classic'
        raw = json.dumps(old)
        self.path.write_text(raw)
        settings, notes = profiles.load(self.path)
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual((settings['version'], controls['jetpack_view'], controls['view'], controls['jetpack']),
                         (101,'first', 'first', 'classic'))
        self.assertEqual(next(self.path.parent.glob('*.recovered-*')).read_text(), raw)
        side = profiles.menu_settings_path(self.path)
        side.write_text(json.dumps({'version': 1, 'active': 'modernized',
                                    'controls': {'jetpack_view': 'legacy-third'}, 'presentation': {}}))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        camera = profiles.camera_state_path(self.path)
        camera.write_text(json.dumps({'view': 'third', 'shoulder': 'left', 'camera_distance': 2048}))
        self.assertTrue(profiles.absorb_camera_state(self.path, settings))
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual(controls['jetpack_view'], 'legacy-third')
        profiles.save(self.path, settings)
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['jetpack_view'], 'legacy-third')
        for invalid in ('third', None, [], False):
            bad = dict(controls, jetpack_view=invalid)
            with self.assertRaises(ValueError): profiles.validate_controls(bad)
        with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'):
            base = ['--settings-file', str(self.path), '--no-session-log']
            run.main(base)
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JETPACK_VIEW'], 'legacy-third')
            run.main(base + ['--jetpack-view', 'first'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JETPACK_VIEW'], 'first')
            run.main(base + ['--vanilla'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JETPACK_VIEW'], 'legacy-third')
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['jetpack_view'], 'first')

    def test_push_view_migration_persistence_and_launch(self):
        old = profiles.defaults()
        old['version'] = 42
        for profile in old['profiles'].values():
            profile['controls'].pop('push_view')
            profile['controls']['view'] = 'first'
            profile['controls']['jetpack'] = 'classic'
        raw = json.dumps(old)
        self.path.write_text(raw)
        settings, notes = profiles.load(self.path)
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual((settings['version'], controls['push_view'], controls['view'], controls['jetpack']),
                         (101,'first', 'first', 'classic'))
        self.assertEqual(next(self.path.parent.glob('*.recovered-*')).read_text(), raw)
        side = profiles.menu_settings_path(self.path)
        side.write_text(json.dumps({'version': 1, 'active': 'modernized',
                                    'controls': {'push_view': 'legacy-third'}, 'presentation': {}}))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        camera = profiles.camera_state_path(self.path)
        camera.write_text(json.dumps({'view': 'third', 'shoulder': 'left', 'camera_distance': 2048}))
        self.assertTrue(profiles.absorb_camera_state(self.path, settings))
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual(controls['push_view'], 'legacy-third')
        profiles.save(self.path, settings)
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['push_view'], 'legacy-third')
        for invalid in ('third', None, [], False):
            bad = dict(controls, push_view=invalid)
            with self.assertRaises(ValueError): profiles.validate_controls(bad)
        with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'):
            base = ['--settings-file', str(self.path), '--no-session-log']
            run.main(base)
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_PUSH_VIEW'], 'legacy-third')
            run.main(base + ['--push-view', 'first'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_PUSH_VIEW'], 'first')
            run.main(base + ['--vanilla'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_PUSH_VIEW'], 'legacy-third')
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['push_view'], 'first')

    def test_ladder_view_migration_persistence_and_launch(self):
        old = profiles.defaults()
        old['version'] = 43
        for profile in old['profiles'].values():
            profile['controls'].pop('ladder_view')
            profile['controls']['view'] = 'first'
            profile['controls']['jetpack'] = 'classic'
        raw = json.dumps(old)
        self.path.write_text(raw)
        settings, notes = profiles.load(self.path)
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual((settings['version'], controls['ladder_view'], controls['view'], controls['jetpack']),
                         (101,'first', 'first', 'classic'))
        self.assertEqual(next(self.path.parent.glob('*.recovered-*')).read_text(), raw)
        side = profiles.menu_settings_path(self.path)
        side.write_text(json.dumps({'version': 1, 'active': 'modernized',
                                    'controls': {'ladder_view': 'legacy-third'}, 'presentation': {}}))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        camera = profiles.camera_state_path(self.path)
        camera.write_text(json.dumps({'view': 'third', 'shoulder': 'left', 'camera_distance': 2048}))
        self.assertTrue(profiles.absorb_camera_state(self.path, settings))
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual(controls['ladder_view'], 'legacy-third')
        profiles.save(self.path, settings)
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['ladder_view'], 'legacy-third')
        for invalid in ('third', None, [], False):
            bad = dict(controls, ladder_view=invalid)
            with self.assertRaises(ValueError): profiles.validate_controls(bad)
        with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'):
            base = ['--settings-file', str(self.path), '--no-session-log']
            run.main(base)
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LADDER_VIEW'], 'legacy-third')
            run.main(base + ['--ladder-view', 'first'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LADDER_VIEW'], 'first')
            run.main(base + ['--vanilla'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LADDER_VIEW'], 'legacy-third')
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['ladder_view'], 'first')

    def test_pole_view_migration_persistence_and_launch(self):
        old = profiles.defaults()
        old['version'] = 44
        for profile in old['profiles'].values():
            profile['controls'].pop('pole_view')
            profile['controls']['view'] = 'first'
            profile['controls']['jetpack'] = 'classic'
        raw = json.dumps(old)
        self.path.write_text(raw)
        settings, notes = profiles.load(self.path)
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual((settings['version'], controls['pole_view'], controls['view'], controls['jetpack']),
                         (101,'first', 'first', 'classic'))
        self.assertEqual(next(self.path.parent.glob('*.recovered-*')).read_text(), raw)
        side = profiles.menu_settings_path(self.path)
        side.write_text(json.dumps({'version': 1, 'active': 'modernized',
                                    'controls': {'pole_view': 'legacy-third'}, 'presentation': {}}))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        camera = profiles.camera_state_path(self.path)
        camera.write_text(json.dumps({'view': 'third', 'shoulder': 'left', 'camera_distance': 2048}))
        self.assertTrue(profiles.absorb_camera_state(self.path, settings))
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual(controls['pole_view'], 'legacy-third')
        profiles.save(self.path, settings)
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['pole_view'], 'legacy-third')
        for invalid in ('third', None, [], False):
            bad = dict(controls, pole_view=invalid)
            with self.assertRaises(ValueError): profiles.validate_controls(bad)
        with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'):
            base = ['--settings-file', str(self.path), '--no-session-log']
            run.main(base)
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_POLE_VIEW'], 'legacy-third')
            run.main(base + ['--pole-view', 'first'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_POLE_VIEW'], 'first')
            run.main(base + ['--vanilla'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_POLE_VIEW'], 'legacy-third')
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['pole_view'], 'first')

    def test_mantle_view_migration_persistence_and_launch(self):
        old = profiles.defaults()
        old['version'] = 45
        for profile in old['profiles'].values():
            profile['controls'].pop('mantle_view')
            profile['controls']['view'] = 'first'
            profile['controls']['jetpack'] = 'classic'
        raw = json.dumps(old)
        self.path.write_text(raw)
        settings, notes = profiles.load(self.path)
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual((settings['version'], controls['mantle_view'], controls['view'], controls['jetpack']),
                         (101,'first', 'first', 'classic'))
        self.assertEqual(next(self.path.parent.glob('*.recovered-*')).read_text(), raw)
        side = profiles.menu_settings_path(self.path)
        side.write_text(json.dumps({'version': 1, 'active': 'modernized',
                                    'controls': {'mantle_view': 'legacy-third'}, 'presentation': {}}))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        camera = profiles.camera_state_path(self.path)
        camera.write_text(json.dumps({'view': 'third', 'shoulder': 'left', 'camera_distance': 2048}))
        self.assertTrue(profiles.absorb_camera_state(self.path, settings))
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual(controls['mantle_view'], 'legacy-third')
        profiles.save(self.path, settings)
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['mantle_view'], 'legacy-third')
        for invalid in ('third', None, [], False):
            bad = dict(controls, mantle_view=invalid)
            with self.assertRaises(ValueError): profiles.validate_controls(bad)
        with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'):
            base = ['--settings-file', str(self.path), '--no-session-log']
            run.main(base)
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_MANTLE_VIEW'], 'legacy-third')
            run.main(base + ['--mantle-view', 'first'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_MANTLE_VIEW'], 'first')
            run.main(base + ['--vanilla'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_MANTLE_VIEW'], 'legacy-third')
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['mantle_view'], 'first')

    def test_overhead_view_migration_persistence_and_launch(self):
        old = profiles.defaults()
        old['version'] = 46
        for profile in old['profiles'].values():
            profile['controls'].pop('overhead_view')
            profile['controls']['view'] = 'first'
            profile['controls']['jetpack'] = 'classic'
        raw = json.dumps(old)
        self.path.write_text(raw)
        settings, notes = profiles.load(self.path)
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual((settings['version'], controls['overhead_view'], controls['view'], controls['jetpack']),
                         (101,'first', 'first', 'classic'))
        self.assertEqual(next(self.path.parent.glob('*.recovered-*')).read_text(), raw)
        side = profiles.menu_settings_path(self.path)
        side.write_text(json.dumps({'version': 1, 'active': 'modernized',
                                    'controls': {'overhead_view': 'legacy-third'}, 'presentation': {}}))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        camera = profiles.camera_state_path(self.path)
        camera.write_text(json.dumps({'view': 'third', 'shoulder': 'left', 'camera_distance': 2048}))
        self.assertTrue(profiles.absorb_camera_state(self.path, settings))
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual(controls['overhead_view'], 'legacy-third')
        profiles.save(self.path, settings)
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['overhead_view'], 'legacy-third')
        for invalid in ('third', None, [], False):
            bad = dict(controls, overhead_view=invalid)
            with self.assertRaises(ValueError): profiles.validate_controls(bad)
        with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'):
            base = ['--settings-file', str(self.path), '--no-session-log']
            run.main(base)
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_OVERHEAD_VIEW'], 'legacy-third')
            run.main(base + ['--overhead-view', 'first'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_OVERHEAD_VIEW'], 'first')
            run.main(base + ['--vanilla'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_OVERHEAD_VIEW'], 'legacy-third')
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['overhead_view'], 'first')

    def test_wall_view_migration_persistence_and_launch(self):
        old = profiles.defaults()
        old['version'] = 47
        for profile in old['profiles'].values():
            profile['controls'].pop('wall_view')
            profile['controls']['view'] = 'first'
            profile['controls']['jetpack'] = 'classic'
        raw = json.dumps(old)
        self.path.write_text(raw)
        settings, notes = profiles.load(self.path)
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual((settings['version'], controls['wall_view'], controls['view'], controls['jetpack']),
                         (101,'first', 'first', 'classic'))
        self.assertEqual(next(self.path.parent.glob('*.recovered-*')).read_text(), raw)
        side = profiles.menu_settings_path(self.path)
        side.write_text(json.dumps({'version': 1, 'active': 'modernized',
                                    'controls': {'wall_view': 'legacy-third'}, 'presentation': {}}))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        camera = profiles.camera_state_path(self.path)
        camera.write_text(json.dumps({'view': 'third', 'shoulder': 'left', 'camera_distance': 2048}))
        self.assertTrue(profiles.absorb_camera_state(self.path, settings))
        controls = settings['profiles']['modernized']['controls']
        self.assertEqual(controls['wall_view'], 'legacy-third')
        profiles.save(self.path, settings)
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['wall_view'], 'legacy-third')
        for invalid in ('third', None, [], False):
            bad = dict(controls, wall_view=invalid)
            with self.assertRaises(ValueError): profiles.validate_controls(bad)
        with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'):
            base = ['--settings-file', str(self.path), '--no-session-log']
            run.main(base)
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WALL_VIEW'], 'legacy-third')
            run.main(base + ['--wall-view', 'first'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WALL_VIEW'], 'first')
            run.main(base + ['--vanilla'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WALL_VIEW'], 'legacy-third')
        self.assertEqual(profiles.load(self.path)[0]['profiles']['modernized']['controls']['wall_view'], 'first')

    def test_retired_action_views_migrate_without_resetting_preferences(self):
        for version in (48, 49, 50, 56, 59):
            for value in ('first', 'legacy-third', None, []):
                with self.subTest(version=version, value=value):
                    old = profiles.defaults()
                    old['version'] = version
                    for profile in old['profiles'].values():
                        profile['controls'].update(use_view=value, mirror_view=value,
                                                   view='first', jetpack='classic')
                    self.path.write_text(json.dumps(old))
                    settings, _ = profiles.load(self.path)
                    self.assertEqual(settings['version'],101)
                    for profile in settings['profiles'].values():
                        controls = profile['controls']
                        self.assertNotIn('use_view', controls)
                        self.assertNotIn('mirror_view', controls)
                        self.assertEqual((controls['view'], controls['jetpack']), ('first', 'classic'))
                    self.assertEqual(profiles.load(self.path), (settings, []))
        side = profiles.menu_settings_path(self.path)
        side.write_text(json.dumps(dict(version=1, active='modernized', presentation={},
            controls=dict(use_view='legacy-third', mirror_view=None, mouse_sensitivity=0.27))))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        self.assertEqual(settings['profiles']['modernized']['controls']['mouse_sensitivity'], 0.27)
        self.assertNotIn('use_view', settings['profiles']['modernized']['controls'])
        profiles.save(self.path, settings)
        with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'), patch.dict(os.environ, DNTTK_USE_VIEW='legacy-third', DNTTK_MIRROR_VIEW='legacy-third'):
            base = ['--settings-file', str(self.path), '--no-session-log']
            for flags in ([], ['--use-view', 'legacy-third', '--mirror-view', 'legacy-third'], ['--vanilla']):
                run.main(base + flags)
                self.assertNotIn('DNTTK_USE_VIEW', launch.call_args.kwargs['env'])
                self.assertNotIn('DNTTK_MIRROR_VIEW', launch.call_args.kwargs['env'])
        help_text = subprocess.check_output([sys.executable, str(TOOLS / 'run.py'), '--help'], text=True)
        self.assertNotIn('--use-view', help_text)
        self.assertNotIn('--mirror-view', help_text)

    def test_control_scheme_migration_and_menu_persistence(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'profiles.json'
            original = profiles.defaults()
            original['version'] = 39
            for profile in original['profiles'].values():
                profile['controls'].pop('scheme')
            path.write_text(json.dumps(original))
            migrated, _ = profiles.load(path)
            self.assertEqual(migrated['profiles']['modernized']['controls']['scheme'], 'modern')
            migrated['profiles']['modernized']['controls']['scheme'] = 'legacy'
            profiles.save(path, migrated)
            loaded, _ = profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['scheme'], 'legacy')

    def test_precision_migration_and_independent_choices(self):
        old = profiles.defaults()
        old['version'] = 22
        for mode in profiles.MODES:
            old['profiles'][mode]['controls'].pop('geometry_precision')
            old['profiles'][mode]['controls'].pop('texture_precision')
        old['profiles']['modernized']['controls']['mouse_sensitivity'] = 0.23
        self.path.write_text(json.dumps(old))
        loaded, notices = profiles.load(self.path)
        self.assertEqual(loaded['profiles']['modernized']['controls']['mouse_sensitivity'],0.23)
        self.assertEqual(loaded['profiles']['modernized']['controls']['geometry_precision'],'original')
        self.cli('--geometry-precision','corrected','--texture-precision','original')
        loaded, _ = profiles.load(self.path)
        self.assertEqual(loaded['profiles']['modernized']['controls']['geometry_precision'],'corrected')
        self.assertEqual(loaded['profiles']['modernized']['controls']['texture_precision'],'original')
        self.cli('--vanilla')
        self.assertIn('Mesh geometry: corrected; textures: original',self.cli())
        self.cli('--reset-profile','modernized')
        self.assertIn('Mesh geometry: corrected; textures: corrected',self.cli())

    def test_precision_launch_gates_and_menu(self):
        with patch.object(Path,'is_file',return_value=True), patch.object(run.subprocess,'call',return_value=0) as launch, patch.object(run,'ensure_movie_shard'):
            base=['--settings-file',str(self.path),'--no-session-log']
            run.main(base+['--geometry-precision','corrected','--texture-precision','corrected'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_GEOMETRY_PRECISION'],'corrected')
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_TEXTURE_PRECISION'],'corrected')
            run.main(base+['--renderer','software'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_GEOMETRY_PRECISION'],'original')
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_TEXTURE_PRECISION'],'original')
            run.main(base+['--renderer','opengl','--vanilla'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_GEOMETRY_PRECISION'],'original')
            run.main(base+['--renderer','opengl'])
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_GEOMETRY_PRECISION'],'corrected')
        answers=iter(['g','corrected','original','5'])
        settings=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(settings['profiles']['modernized']['controls']['geometry_precision'],'corrected')
        self.assertEqual(settings['profiles']['modernized']['controls']['texture_precision'],'original')

    def test_defaults_and_independence(self):
        settings, notices = profiles.load(self.path)
        self.assertEqual(settings['active'], 'modernized')
        self.assertFalse(self.path.exists())
        self.assertEqual(notices, [])
        settings['profiles']['modernized']['presentation']['renderer'] = 'software'
        self.assertEqual(settings['profiles']['vanilla']['presentation']['renderer'], 'opengl')

    def test_cli_restart_switch_and_reset(self):
        self.cli('--renderer', 'software')
        self.assertIn('Renderer: software', self.cli())
        self.assertIn('View aiming', self.cli())
        self.assertIn('Renderer: opengl', self.cli('--vanilla'))
        self.assertIn('Renderer: software', self.cli())
        self.cli('--reset-profile', 'vanilla')
        self.assertIn('Renderer: software', self.cli())
        self.cli('--reset-profile', 'modernized')
        self.assertIn('Renderer: opengl', self.cli())
        self.assertIn('Profile: Modernized', self.cli())

    def test_malformed_preserved_and_recovers(self):
        for raw in (b'{bad', b'\xff', b'[]'):
            self.path.write_bytes(raw)
            settings, notices = profiles.load(self.path)
            self.assertEqual(settings, profiles.defaults())
            self.assertTrue(notices)
            self.assertIn(raw, [p.read_bytes() for p in self.path.parent.glob('*.recovered-*')])
            self.assertEqual(json.loads(self.path.read_text()), settings)

    def test_invalid_fields_preserve_valid_other_profile(self):
        settings = profiles.defaults()
        settings['profiles']['vanilla']['presentation']['renderer'] = 'software'
        settings['profiles']['modernized'] = ['invalid']
        settings['active'] = {'invalid': 1}
        self.path.write_text(json.dumps(settings))
        loaded, notices = profiles.load(self.path)
        self.assertEqual(loaded['active'], 'modernized')
        self.assertEqual(loaded['profiles']['vanilla']['presentation']['renderer'], 'software')
        self.assertEqual(loaded['profiles']['modernized'], profiles.default_profile('modernized'))
        self.assertTrue(notices)

    def test_legacy_migration(self):
        raw = b'{"version":0,"mode":"modernized","renderer":"software"}'
        self.path.write_bytes(raw)
        loaded, notices = profiles.load(self.path)
        self.assertEqual(loaded['version'],101)
        self.assertEqual(loaded['active'], 'modernized')
        self.assertEqual(loaded['profiles']['modernized']['presentation']['renderer'], 'software')
        self.assertEqual(profiles.load(self.path), (loaded, []))
        self.assertEqual(next(self.path.parent.glob('*.recovered-*')).read_bytes(), raw)

    def test_vanilla_is_one_launch_only(self):
        # D33: Modernized by default; --vanilla is not remembered.
        self.assertIn('Profile: Vanilla (this launch only)', self.cli('--vanilla', '--renderer', 'software'))
        self.assertEqual(json.loads(self.path.read_text())['active'], 'modernized')
        out = self.cli()
        self.assertIn('Profile: Modernized', out)
        self.assertIn('Renderer: opengl', out)
        self.assertIn('Renderer: software', self.cli('--vanilla'))

    def test_saved_vanilla_moves_to_modernized_once(self):
        settings = profiles.defaults()
        settings['active'] = 'vanilla'
        settings['profiles']['vanilla']['presentation']['renderer'] = 'software'
        self.path.write_text(json.dumps(settings))
        loaded, notices = profiles.load(self.path)
        self.assertEqual(loaded['active'], 'modernized')
        self.assertEqual(loaded['profiles']['vanilla']['presentation']['renderer'], 'software')
        self.assertEqual(notices[0], profiles.VANILLA_NOTICE)
        self.assertNotIn('Invalid', ' '.join(notices))
        self.assertEqual(profiles.load(self.path), (loaded, []))

    def test_legacy_migration_without_mode_is_modernized(self):
        self.path.write_bytes(b'{"version":0,"renderer":"software"}')
        loaded, _ = profiles.load(self.path)
        self.assertEqual(loaded['active'], 'modernized')
        self.assertEqual(loaded['profiles']['modernized']['presentation']['renderer'], 'software')

    def test_future_version_not_overwritten(self):
        raw = b'{"version":102,"new_settings":[1,2]}'
        self.path.write_bytes(raw)
        with self.assertRaisesRegex(ValueError, 'newer'):
            profiles.load(self.path)
        self.assertEqual(self.path.read_bytes(), raw)
        self.assertEqual(len(list(self.path.parent.iterdir())), 1)

    def test_atomic_replace_failure_preserves_original(self):
        original = b'original'
        self.path.write_bytes(original)
        with patch.object(profiles.os, 'replace', side_effect=OSError('simulated disk error')):
            with self.assertRaises(OSError):
                profiles.save(self.path, profiles.defaults())
        self.assertEqual(self.path.read_bytes(), original)
        self.assertEqual(list(self.path.parent.iterdir()), [self.path])

    def test_menu_save_reset_and_cancel(self):
        settings = profiles.defaults()
        answers = iter(['3', '2', '5'])
        edited = profiles.menu(settings, lambda _: next(answers), lambda _: None)
        self.assertEqual(edited['active'], 'modernized')
        self.assertEqual(edited['profiles']['modernized']['presentation']['renderer'], 'software')
        self.assertEqual(settings, profiles.defaults())
        answers = iter(['4', '5'])
        reset = profiles.menu(edited, lambda _: next(answers), lambda _: None)
        self.assertEqual(reset['profiles']['modernized'], profiles.default_profile('modernized'))
        before = copy.deepcopy(edited)
        answers = iter(['4', '0'])
        self.assertIsNone(profiles.menu(edited, lambda _: next(answers), lambda _: None))
        self.assertEqual(edited, before)

    def test_launch_uses_profile_and_explicit_cards(self):
        cards = self.path.parent / 'test cards'
        with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'):
            self.assertEqual(run.main(['--settings-file', str(self.path), '--no-session-log', '--renderer', 'software', '--memcard-dir', str(cards), '--headless']), 0)
        argv = launch.call_args.args[0]
        self.assertEqual(argv[argv.index('--renderer') + 1], 'software')
        self.assertEqual(argv[argv.index('--memcard-dir') + 1], str(cards.resolve()))
        self.assertIn('--headless', argv)
        self.assertEqual(launch.call_args.kwargs['env']['DNTTK_INPUT_MODE'], 'modernized')
        self.assertTrue(launch.call_args.kwargs['env']['DNTTK_INPUT_BINDINGS'].startswith('1:'))


class UseItemEnterOnlyTest(unittest.TestCase):
    # D19N: schema 36 makes USE ITEM Enter only. The old default U is cleared;
    # a key the player chose for it stays, and U bound elsewhere is untouched.
    def test_schema_35_drops_default_u(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=35
            old['profiles']['modernized']['bindings']['item_use']='U'
            old['profiles']['vanilla']['bindings']['item_use']='O'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertEqual(migrated['profiles']['modernized']['bindings']['item_use'],'Unbound')
            self.assertEqual(migrated['profiles']['vanilla']['bindings']['item_use'],'O')
            self.assertTrue(any('version 101' in n for n in notes))

    def test_default_is_unbound(self):
        self.assertEqual(pc_input.DEFAULTS['item_use'],'Unbound')


class QuickKeysTest(unittest.TestCase):
    # D20: schema 38 adds EDuke32's QUICK SAVE / QUICK LOAD on F6 / F9; the
    # function keys the game leaves free are bindable, F2 / F3 are not.
    def test_schema_37_gains_quick_keys(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=37
            for p in old['profiles'].values():
                for action in ('quick_save','quick_load'): p['bindings'].pop(action)
            old['profiles']['modernized']['bindings']['quick_kick']='Z'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            binds=migrated['profiles']['modernized']['bindings']
            self.assertEqual(migrated['version'],101)
            self.assertEqual((binds['quick_save'],binds['quick_load'],binds['quick_kick']),('F6','F9','Z'))
            self.assertTrue(pc_input.wire(binds).endswith(',63,66,6,-2,45,46'))
            self.assertIn('Saves: F6 quick save, F9 quick load',profiles.describe(migrated))

    def test_bind_cli(self):
        bindings=pc_input.rebind(pc_input.DEFAULTS,['quick_save=F5','quick_load=F12'])
        self.assertEqual((bindings['quick_save'],bindings['quick_load']),('F5','F12'))
        for reserved in ('F2','F3','F7','F10'):
            with self.assertRaises(ValueError):
                pc_input.rebind(pc_input.DEFAULTS,[f'quick_save={reserved}'])


class TurnKeysTest(unittest.TestCase):
    # D10D: schema 35 adds keyboard turning on Left / Right. A schema 34
    # profile gains the arrows where free; a taken arrow stays the player's.
    def test_schema_34_gains_turn_keys(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=34
            for p in old['profiles'].values():
                for action in ('turn_left','turn_right'): p['bindings'].pop(action)
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            binds=migrated['profiles']['modernized']['bindings']
            self.assertEqual(migrated['version'],101)
            self.assertEqual((binds['turn_left'],binds['turn_right']),('Left','Right'))
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertIn('Left/Right turn left/right',profiles.describe(migrated))
            self.assertTrue(pc_input.wire(binds).endswith(',80,79,63,66,6,-2,45,46'))

    def test_bind_cli(self):
        bindings=pc_input.rebind(pc_input.DEFAULTS,['turn_left=Q','quick_kick=Left'])
        self.assertEqual((bindings['turn_left'],bindings['quick_kick']),('Q','Left'))
        with self.assertRaises(ValueError):
            pc_input.rebind(pc_input.DEFAULTS,['turn_left=Right'])



class NightVisionOptionTest(unittest.TestCase):
    def test_terminal_and_invalid_value(self):
        answers=iter(['n','original','n','bad','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['night_vision'],'original')
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'night_vision':'bad'})

    def test_migration_cli_persistence_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=50
            for profile in old['profiles'].values():profile['controls'].pop('night_vision')
            old['profiles']['modernized']['controls']['dynamite']='original'
            path.write_text(json.dumps(old))
            migrated,_=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertEqual(migrated['profiles']['modernized']['controls']['night_vision'],'modern')
            self.assertEqual(migrated['profiles']['modernized']['controls']['dynamite'],'original')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--night-vision','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_NIGHT_VISION'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['night_vision'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--night-vision','modern','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_NIGHT_VISION'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['night_vision'],'modern')

class AutoBioMaskOptionTest(unittest.TestCase):
    def test_terminal_and_invalid_value(self):
        answers=iter(['m','off','m','bad','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['auto_bio_mask'],'off')
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'auto_bio_mask':'bad'})

    def test_migration_cli_persistence_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=51
            for profile in old['profiles'].values():profile['controls'].pop('auto_bio_mask')
            old['profiles']['modernized']['controls']['dynamite']='original'
            path.write_text(json.dumps(old))
            migrated,_=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertEqual(migrated['profiles']['modernized']['controls']['auto_bio_mask'],'on')
            self.assertEqual(migrated['profiles']['modernized']['controls']['dynamite'],'original')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--auto-bio-mask','off'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_AUTO_BIO_MASK'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['auto_bio_mask'],'off')
                run.main(['--settings-file',str(path),'--no-session-log','--auto-bio-mask','on','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_AUTO_BIO_MASK'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['auto_bio_mask'],'on')

# D08A33: schema 61 adds EQUIP PICKUPS, if-new by default; Vanilla always never.
class EquipPickupsOptionTest(unittest.TestCase):
    def test_terminal_and_invalid_value(self):
        answers=iter(['e','never','e','bad','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['equip_pickups'],'never')
        answers=iter(['e','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['equip_pickups'],'if-new')
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'equip_pickups':'always'})

    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=60
            for profile in old['profiles'].values():profile['controls'].pop('equip_pickups')
            old['profiles']['modernized']['controls']['dynamite']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(migrated['profiles']['modernized']['controls']['equip_pickups'],'if-new')
            self.assertEqual(migrated['profiles']['modernized']['controls']['dynamite'],'original')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_EQUIP_PICKUPS'],'if-new')
                run.main(['--settings-file',str(path),'--no-session-log','--equip-pickups','never'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_EQUIP_PICKUPS'],'never')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['equip_pickups'],'never')
                run.main(['--settings-file',str(path),'--no-session-log','--equip-pickups','if-new','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_EQUIP_PICKUPS'],'never')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['equip_pickups'],'if-new')
            # OPTIONS > EQUIP PICKUPS confirmed in game reaches the profile.
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'equip_pickups':'never'},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['equip_pickups'],'never')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--equip-pickups','always'])

# D08J7C: schema 64 adds SIDEARM RETURN; schema 65 makes never the default
# (a schema 64 auto, the old default, becomes never); Vanilla never swaps.
class SidearmReturnOptionTest(unittest.TestCase):
    def test_terminal_and_invalid_value(self):
        answers=iter(['a','never','a','sometimes','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['sidearm_return'],'never')
        answers=iter(['a','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['sidearm_return'],'auto')   # D66E: the default
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'sidearm_return':'always'})

    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=63
            for profile in old['profiles'].values():profile['controls'].pop('sidearm_return')
            old['profiles']['modernized']['controls']['equip_pickups']='never'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(migrated['profiles']['modernized']['controls']['sidearm_return'],'never')
            self.assertEqual(migrated['profiles']['modernized']['controls']['equip_pickups'],'never')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SIDEARM_RETURN'],'never')
                run.main(['--settings-file',str(path),'--no-session-log','--sidearm-return','auto'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SIDEARM_RETURN'],'auto')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['sidearm_return'],'auto')
                run.main(['--settings-file',str(path),'--no-session-log','--sidearm-return','never'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SIDEARM_RETURN'],'never')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['sidearm_return'],'never')
                run.main(['--settings-file',str(path),'--no-session-log','--sidearm-return','auto','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SIDEARM_RETURN'],'never')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['sidearm_return'],'auto')
            # OPTIONS > SIDEARM RETURN confirmed in game reaches the profile.
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'sidearm_return':'never'},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['sidearm_return'],'never')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--sidearm-return','always'])

    def test_schema_64_auto_becomes_never_once(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=64
            old['profiles']['modernized']['controls']['sidearm_return']='auto'
            old['profiles']['modernized']['controls']['equip_pickups']='never'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(migrated['profiles']['modernized']['controls']['sidearm_return'],'never')
            self.assertEqual(migrated['profiles']['modernized']['controls']['equip_pickups'],'never')
            # A schema 65 auto is the player's own choice and stays.
            migrated['profiles']['modernized']['controls']['sidearm_return']='auto'
            profiles.save(path,migrated)
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['sidearm_return'],'auto')

# D12E1: schema 66 adds the third-person KICK, quick by default; Vanilla
# always gets the original kicks.
class ThirdPersonKickOptionTest(unittest.TestCase):
    def test_terminal_and_invalid_value(self):
        answers=iter(['q','original','q','slow','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['third_person_kick'],'original')
        answers=iter(['q','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['third_person_kick'],'quick')
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'third_person_kick':'spin'})

    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=65
            for profile in old['profiles'].values():profile['controls'].pop('third_person_kick')
            old['profiles']['modernized']['controls']['sidearm_return']='auto'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(migrated['profiles']['modernized']['controls']['third_person_kick'],'quick')
            self.assertEqual(migrated['profiles']['modernized']['controls']['sidearm_return'],'auto')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_TP_KICK'],'quick')
                run.main(['--settings-file',str(path),'--no-session-log','--third-person-kick','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_TP_KICK'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['third_person_kick'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--third-person-kick','quick','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_TP_KICK'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['third_person_kick'],'quick')
            # OPTIONS > ADVANCED > COMBAT > KICK confirmed in game reaches the profile.
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'third_person_kick':'original'},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['third_person_kick'],'original')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--third-person-kick','spin'])

# D10H4: schema 67 adds WEAPON FEEL, retro by default; Vanilla always
# keeps the original weapon timing.
class WeaponFeelOptionTest(unittest.TestCase):
    def test_terminal_and_invalid_value(self):
        answers=iter(['h','modern','original','h','fast','ice','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['weapon_feel'],'modern')
        self.assertEqual(edited['profiles']['modernized']['controls']['freezethrower'],'original')   # D77, the same page
        answers=iter(['h','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['weapon_feel'],'retro')
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'weapon_feel':'fast'})
        # The first build's eduke32 is read as retro.
        self.assertEqual(profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'weapon_feel':'eduke32'})['weapon_feel'],'retro')

    def test_fire_cpu_is_one_launch_only(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            path.write_text(json.dumps(profiles.defaults()))
            before=path.read_text()
            with patch.dict(run.os.environ,{'DNTTK_WEAPON_FEEL_CPU':'300'}),patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--fire-cpu','off'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_FEEL_CPU'],'100')
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertNotIn('DNTTK_WEAPON_FEEL_CPU',launch.call_args.kwargs['env'])
                run.main(['--settings-file',str(path),'--no-session-log','--fire-cpu','on'])
                self.assertNotIn('DNTTK_WEAPON_FEEL_CPU',launch.call_args.kwargs['env'])
            self.assertEqual(path.read_text(),before)

    def test_first_build_eduke32_is_renamed_quietly(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['profiles']['modernized']['controls']['weapon_feel']='eduke32'
            old['profiles']['modernized']['controls']['third_person_kick']='original'
            path.write_text(json.dumps(old))
            settings,notes=profiles.load(path)
            self.assertEqual(settings['profiles']['modernized']['controls']['weapon_feel'],'retro')
            self.assertEqual(settings['profiles']['modernized']['controls']['third_person_kick'],'original')
            self.assertEqual(notes,['WEAPON FEEL EDUKE32 is now called RETRO; your choice is kept.'])
            self.assertEqual([p.name for p in Path(d).iterdir()],['profiles.json'])
            self.assertEqual(profiles.load(path)[1],[])

    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=66
            for profile in old['profiles'].values():profile['controls'].pop('weapon_feel')
            old['profiles']['modernized']['controls']['third_person_kick']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(migrated['profiles']['modernized']['controls']['weapon_feel'],'retro')
            self.assertEqual(migrated['profiles']['modernized']['controls']['third_person_kick'],'original')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_FEEL'],'retro')
                run.main(['--settings-file',str(path),'--no-session-log','--weapon-feel','modern'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_FEEL'],'modern')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['weapon_feel'],'modern')
                run.main(['--settings-file',str(path),'--no-session-log','--weapon-feel','retro','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_FEEL'],'modern')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['weapon_feel'],'retro')
            # OPTIONS > ADVANCED > COMBAT > WEAPON FEEL confirmed in game reaches the profile.
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'weapon_feel':'modern'},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['weapon_feel'],'modern')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--weapon-feel','fast'])

# D39C: schema 62 adds SCREEN FLASHES, on by default; Vanilla never flashes.
class ScreenFlashesOptionTest(unittest.TestCase):
    def test_terminal_and_invalid_value(self):
        answers=iter(['x','reduced','x','bright','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['screen_flashes'],'reduced')
        answers=iter(['x','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['screen_flashes'],'on')
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'screen_flashes':'dim'})

    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=61
            for profile in old['profiles'].values():profile['controls'].pop('screen_flashes')
            old['profiles']['modernized']['controls']['equip_pickups']='never'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(migrated['profiles']['modernized']['controls']['screen_flashes'],'on')
            self.assertEqual(migrated['profiles']['modernized']['controls']['equip_pickups'],'never')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SCREEN_FLASHES'],'on')
                run.main(['--settings-file',str(path),'--no-session-log','--screen-flashes','off'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SCREEN_FLASHES'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['screen_flashes'],'off')
                run.main(['--settings-file',str(path),'--no-session-log','--screen-flashes','reduced','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SCREEN_FLASHES'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['screen_flashes'],'reduced')
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SCREEN_FLASHES'],'reduced')
            # OPTIONS > GAMEPLAY > SCREEN FLASHES confirmed in game reaches the profile.
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'screen_flashes':'off'},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['screen_flashes'],'off')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--screen-flashes','dim'])

# D10H3: AUTO AIM eduke32 (every weapon but throws) / hitscan (the default,
# the bullet guns) / off / original-lock. Schema 69 turned the old default off
# into hitscan once; schema 70 split eduke32 from hitscan, so a schema 69
# eduke32 and the first build's duke3d both become hitscan. Vanilla gets off.
class AutoAimEduke32Test(unittest.TestCase):
    def test_terminal_and_invalid_value(self):
        self.assertEqual(profiles.defaults()['profiles']['modernized']['controls']['aim_assist'],'hitscan')
        for value in ('eduke32','off'):
            answers=iter(['9',f'{value} on off','5'])
            edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
            self.assertEqual(edited['profiles']['modernized']['controls']['aim_assist'],value)
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'aim_assist':'all'})
        self.assertEqual(profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'aim_assist':'duke3d'})['aim_assist'],'hitscan')

    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            for version,before,after in ((68,'off','hitscan'),(68,'original-lock','original-lock'),(69,'eduke32','hitscan'),
                                         (69,'duke3d','hitscan'),(69,'off','off'),(70,'eduke32','eduke32'),(70,'off','off')):
                path=Path(d)/f'{version}-{before}.json'
                old=profiles.defaults();old['version']=version
                for profile in old['profiles'].values():profile['controls']['aim_assist']=before
                path.write_text(json.dumps(old))
                migrated,notes=profiles.load(path)
                self.assertEqual(migrated['version'],101)
                self.assertEqual(migrated['profiles']['modernized']['controls']['aim_assist'],after,(version,before))
                again,_=profiles.load(path)
                self.assertEqual(again['profiles']['modernized']['controls']['aim_assist'],after)
            path=Path(d)/'68-off.json'
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_AIM_ASSIST'],'hitscan')
                run.main(['--settings-file',str(path),'--no-session-log','--aim-assist','eduke32'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_AIM_ASSIST'],'eduke32')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['aim_assist'],'eduke32')
                run.main(['--settings-file',str(path),'--no-session-log','--aim-assist','hitscan','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_AIM_ASSIST'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['aim_assist'],'hitscan')
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'aim_assist':'off'},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['aim_assist'],'off')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--aim-assist','all'])

# D44A: schema 68 adds EARTHQUAKES, on by default; Vanilla never has them.
class DynamicLightsOptionTest(unittest.TestCase):
    """D41A: OPTIONS > DISPLAY > DYNAMIC LIGHTS (schema 71)."""
    def test_terminal_and_invalid_value(self):
        answers=iter(['i','off','i','bright','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['dynamic_lights'],'off')
        answers=iter(['i','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['dynamic_lights'],'on')
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'dynamic_lights':'bright'})

    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=70
            for profile in old['profiles'].values():profile['controls'].pop('dynamic_lights')
            old['profiles']['modernized']['controls']['earthquakes']='off'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(migrated['profiles']['modernized']['controls']['dynamic_lights'],'on')
            self.assertEqual(migrated['profiles']['modernized']['controls']['earthquakes'],'off')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LIGHTS'],'on')
                run.main(['--settings-file',str(path),'--no-session-log','--dynamic-lights','off'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LIGHTS'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['dynamic_lights'],'off')
                run.main(['--settings-file',str(path),'--no-session-log','--dynamic-lights','on','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LIGHTS'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['dynamic_lights'],'on')
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'dynamic_lights':'off'},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['dynamic_lights'],'off')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--dynamic-lights','bright'])


class LightingOptionTest(unittest.TestCase):
    """D41E: LIGHTING Original / Enhanced / Relit (dynamic_lights off / on / relit)."""
    def test_relit_value_terminal_and_cli(self):
        profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'dynamic_lights':'relit'})
        self.assertEqual(profiles.DEFAULT_CONTROLS['dynamic_lights'],'on')
        answers=iter(['i','relit','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['dynamic_lights'],'relit')
        answers=iter(['i','original','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['dynamic_lights'],'off')
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            path.write_text(json.dumps(profiles.defaults()))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--lighting','relit'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LIGHTS'],'relit')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['dynamic_lights'],'relit')
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LIGHTS'],'off')
                run.main(['--settings-file',str(path),'--no-session-log','--lighting','enhanced'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LIGHTS'],'on')
                run.main(['--settings-file',str(path),'--no-session-log','--dynamic-lights','relit'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LIGHTS'],'relit')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--lighting','bright'])


class EarthquakesOptionTest(unittest.TestCase):
    def test_terminal_and_invalid_value(self):
        answers=iter(['z','off','z','strong','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['earthquakes'],'off')
        answers=iter(['z','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['earthquakes'],'on')
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'earthquakes':'strong'})

    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=67
            for profile in old['profiles'].values():profile['controls'].pop('earthquakes')
            old['profiles']['modernized']['controls']['weapon_feel']='modern'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(migrated['profiles']['modernized']['controls']['earthquakes'],'on')
            self.assertEqual(migrated['profiles']['modernized']['controls']['weapon_feel'],'modern')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_EARTHQUAKES'],'on')
                run.main(['--settings-file',str(path),'--no-session-log','--earthquakes','off'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_EARTHQUAKES'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['earthquakes'],'off')
                run.main(['--settings-file',str(path),'--no-session-log','--earthquakes','on','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_EARTHQUAKES'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['earthquakes'],'on')
            # OPTIONS > GAMEPLAY > EARTHQUAKES confirmed in game reaches the profile.
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'earthquakes':'off'},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['earthquakes'],'off')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--earthquakes','strong'])

# D20I: schema 63 adds LEVEL STATS (on) and the FPS display (off) to OPTIONS > DISPLAY.
class LevelStatsOptionTest(unittest.TestCase):
    def test_terminal_and_invalid_value(self):
        answers=iter(['v','off','y','on','v','dim','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _:next(answers),write=lambda *_:None)
        controls=edited['profiles']['modernized']['controls']
        self.assertEqual((controls['level_stats'],controls['fps']),(False,True))
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'level_stats':'on'})
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'fps':1})

    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=62
            for profile in old['profiles'].values():
                profile['controls'].pop('level_stats');profile['controls'].pop('fps')
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            controls=migrated['profiles']['modernized']['controls']
            self.assertEqual((controls['level_stats'],controls['fps']),(True,False))
            with patch.dict(os.environ,{},clear=False),patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                os.environ.pop('PSX_FPS_TELEMETRY',None)
                run.main(['--settings-file',str(path),'--no-session-log'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_LEVEL_STATS'],'PSX_FPS_TELEMETRY' in env),('1',False))
                run.main(['--settings-file',str(path),'--no-session-log','--level-stats','off','--fps','on'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_LEVEL_STATS'],env['PSX_FPS_TELEMETRY']),('0','1'))
                run.main(['--settings-file',str(path),'--no-session-log','--level-stats','on','--vanilla'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_LEVEL_STATS'],'PSX_FPS_TELEMETRY' in env),('0',False))
                saved=profiles.load(path)[0]['profiles']['modernized']['controls']
                self.assertEqual((saved['level_stats'],saved['fps']),(True,True))
            # OPTIONS > DISPLAY confirmed in game (or the console fps command) reaches the profile.
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'level_stats':False,'fps':False},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            controls=settings['profiles']['modernized']['controls']
            self.assertEqual((controls['level_stats'],controls['fps']),(False,False))
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--fps','maybe'])

if __name__ == '__main__':
    unittest.main()


class CameraPreferencesTest(unittest.TestCase):
    def test_v2_migration_preserves_bindings_and_renderer(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            data=profiles.defaults();data['version']=2;data['active']='modernized'
            for p in data['profiles'].values(): del p['controls']
            data['profiles']['modernized']['bindings']['jump']='J';data['profiles']['modernized']['bindings'].pop('jetpack')
            data['profiles']['modernized']['presentation']['renderer']='software'
            raw=json.dumps(data);path.write_text(raw)
            result,notes=profiles.load(path)
            self.assertEqual(result['version'],101)
            self.assertEqual(result['profiles']['modernized']['bindings']['jump'],'J')
            self.assertEqual(result['profiles']['modernized']['presentation']['renderer'],'software')
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_text(),raw)
            self.assertEqual(profiles.load(path),(result,[]))

    def test_camera_cli_persists_and_rejects_nan_atomically(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            cmd=[sys.executable,str(TOOLS/'run.py'),'--settings-file',str(path),'--show-settings']
            subprocess.run(cmd+['--camera','original','--mouse-sensitivity','0.25','--invert-y','on'],check=True,capture_output=True)
            raw=path.read_bytes()
            result,_=profiles.load(path)
            self.assertEqual(result['profiles']['modernized']['controls'],{**profiles.CONTROLLER_DEFAULTS, **profiles.SOUND_DEFAULTS,'status_bars':'borderless','freezethrower':'duke3d','first_person_legs':'on','first_person_fov':90,'scheme':'modern','camera':'original','mouse_sensitivity':0.25,'invert_y':True,'weapon_aim':'view','crosshair':True,'red_dot':False,'aim_assist':'hitscan','jetpack':'eduke32','camera_distance':0,'shoulder':'center','view':'third','widescreen':'16:9','cpu_overclock':150,'cpu_timing':'fast','jump':'manual','frame_rate':'auto','view_bob':'on','geometry_precision':'corrected','texture_precision':'corrected','draw_distance':'extended','world_renderer':'polymorph','steroids':'portable','jump_walls':'slide','landing':'modern','dynamite':'modern','auto_bio_mask':'on','equip_pickups':'if-new','screen_flashes':'on','level_stats':True,'fps':False,'sidearm_return':'auto','third_person_kick':'quick','weapon_feel':'retro','earthquakes':'on','dynamic_lights':'on','security_monitors':'duke3d','shadow_edges':'smooth','model_shadows':'on','glows':'on','night_vision':'modern','swimming':'modern','swim_view':'first','jetpack_view':'first','push_view':'first','ladder_view':'first','pole_view':'first','mantle_view':'first','overhead_view':'first','wall_view':'first','wall_backflip':'modern','crouch':'modern','vsync':'on','graphics':'auto','night_vision_look':'duke3d','breath_restore':'instant','idle_animations':'on','duke_talk':'on','streamer_mode':'off','ladder_climbing':'modern','hhg_look':'accurate','weapon_motion':'on','weapon_switch':'modern','prompt_icons':'automatic','la_horizon':'skyline','mission_pickups':'on','always_run':'on','play_style':'modern','play_style_custom':{},'scheme_aim':{},'jetpack_fall':'steer','air_push':'strong','standing_jump':'original','high_ledges':'auto','grab':'hold','grab_reach':'long','mantle':'calm','shimmy':'fluid','ground':'original','walk':'brisk','jump_look':'original','jump_weight':'original','jump_momentum':'original'})
            invalid=subprocess.run(cmd+['--mouse-sensitivity','nan'],capture_output=True)
            self.assertNotEqual(invalid.returncode,0);self.assertEqual(path.read_bytes(),raw)
            subprocess.run(cmd+['--vanilla'],check=True,capture_output=True)
            result,_=profiles.load(path)
            self.assertEqual(result['profiles']['modernized']['controls']['camera'],'original')

    def test_terminal_camera_edit(self):
        replies=iter(['7','independent 0.2 on','5'])
        edited=profiles.menu(profiles.defaults(),lambda _:next(replies),lambda _:None)
        self.assertEqual(edited['profiles']['modernized']['controls'],{**profiles.CONTROLLER_DEFAULTS, **profiles.SOUND_DEFAULTS,'status_bars':'borderless','freezethrower':'duke3d','first_person_legs':'on','first_person_fov':90,'scheme':'modern','camera':'independent','mouse_sensitivity':0.2,'invert_y':True,'weapon_aim':'view','crosshair':True,'red_dot':False,'aim_assist':'hitscan','jetpack':'eduke32','camera_distance':0,'shoulder':'center','view':'third','widescreen':'16:9','cpu_overclock':150,'cpu_timing':'fast','jump':'manual','frame_rate':'auto','view_bob':'on','geometry_precision':'corrected','texture_precision':'corrected','draw_distance':'extended','world_renderer':'polymorph','steroids':'portable','jump_walls':'slide','landing':'modern','dynamite':'modern','auto_bio_mask':'on','equip_pickups':'if-new','screen_flashes':'on','level_stats':True,'fps':False,'sidearm_return':'auto','third_person_kick':'quick','weapon_feel':'retro','earthquakes':'on','dynamic_lights':'on','security_monitors':'duke3d','shadow_edges':'smooth','model_shadows':'on','glows':'on','night_vision':'modern','swimming':'modern','swim_view':'first','jetpack_view':'first','push_view':'first','ladder_view':'first','pole_view':'first','mantle_view':'first','overhead_view':'first','wall_view':'first','wall_backflip':'modern','crouch':'modern','vsync':'on','graphics':'auto','night_vision_look':'duke3d','breath_restore':'instant','idle_animations':'on','duke_talk':'on','streamer_mode':'off','ladder_climbing':'modern','hhg_look':'accurate','weapon_motion':'on','weapon_switch':'modern','prompt_icons':'automatic','la_horizon':'skyline','mission_pickups':'on','always_run':'on','play_style':'modern','play_style_custom':{},'scheme_aim':{},'jetpack_fall':'steer','air_push':'strong','standing_jump':'original','high_ledges':'auto','grab':'hold','grab_reach':'long','mantle':'calm','shimmy':'fluid','ground':'original','walk':'brisk','jump_look':'original','jump_weight':'original','jump_momentum':'original'})

    def test_view_bob_menu_and_migration(self):
        replies=iter(['b','subtle','b','wobbly','5'])
        edited=profiles.menu(profiles.defaults(),lambda _:next(replies),lambda _:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['view_bob'],'subtle')
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults(); old['version']=21
            del old['profiles']['modernized']['controls']['view_bob']
            path.write_text(json.dumps(old))
            loaded,notices=profiles.load(path)
            self.assertEqual(loaded['version'],101)
            self.assertTrue(any('version 101' in n for n in notices))
            self.assertEqual(loaded['profiles']['modernized']['controls']['view_bob'],'on')

class WeaponPreferencesTest(unittest.TestCase):
    def test_v3_migration_preserves_all_existing_preferences(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=3;old['active']='modernized'
            for p in old['profiles'].values(): del p['controls']['weapon_aim']
            old['profiles']['modernized']['controls'].update(camera='original',mouse_sensitivity=0.37,invert_y=True)
            old['profiles']['modernized']['bindings']['jump']='J';old['profiles']['modernized']['bindings'].pop('jetpack')
            for mode in profiles.MODES:
                for action in ('camera_recenter','camera_shoulder'): old['profiles'][mode]['bindings'].pop(action)  # added in v12
            raw=json.dumps(old).encode();path.write_bytes(raw)
            result,_=profiles.load(path)
            for mode in profiles.MODES:
                migrated=result['profiles'][mode].copy();migrated['controls']=migrated['controls'].copy()
                self.assertEqual(migrated['controls'].pop('weapon_aim'),'view')
                expected=copy.deepcopy(old['profiles'][mode]);expected['bindings']=pc_input.migrate_bindings(expected['bindings'])
                expected['controls']['graphics']='custom'   # D23P2: an old profile keeps its own rows
                self.assertEqual(migrated,expected)
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)
            self.assertEqual(profiles.load(path),(result,[]))

    def test_aim_menu_and_vanilla_launcher_contract(self):
        replies=iter(['8','original','7','independent 0.2 off','5'])
        edited=profiles.menu(profiles.defaults(),lambda _:next(replies),lambda _:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['weapon_aim'],'original')
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';profiles.save(path,edited)
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla','--weapon-aim','view'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_AIM'],'original')
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['weapon_aim'],'view')

class AimingDisplayPreferencesTest(unittest.TestCase):
    def test_v4_migration_retains_preferences_and_backs_up(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=4
            for p in old['profiles'].values():
                for key in ('crosshair','red_dot','aim_assist'): p['controls'].pop(key)
                p['bindings']={k:v for k,v in p['bindings'].items() if k in list(pc_input.DEFAULTS)[:13]}
                p['bindings'].update(original_strafe_left='Q',original_strafe_right='E',walk='R')
                p['controls'].update(camera='original',weapon_aim='original',mouse_sensitivity=.33)
            raw=json.dumps(old).encode();path.write_bytes(raw)
            migrated,notes=profiles.load(path)
            for p in migrated['profiles'].values():
                self.assertEqual(p['controls']['camera'],'original')
                self.assertEqual(p['controls']['weapon_aim'],'original')
                self.assertEqual(p['controls']['mouse_sensitivity'],.33)
                self.assertEqual(p['bindings']['walk'],'R')
                self.assertEqual(p['bindings']['interact'],'E')
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)
            self.assertEqual(profiles.load(path),(migrated,[]))

    def test_independent_cli_and_vanilla_override(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--aim-assist','original-lock','--crosshair','off','--red-dot','off'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_AIM_ASSIST'],env['DNTTK_CROSSHAIR'],env['DNTTK_RED_DOT']),('original-lock','0','0'))
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_AIM_ASSIST'],env['DNTTK_RED_DOT']),('off','1'))
                p=profiles.load(path)[0]['profiles']['modernized']['controls']
                self.assertEqual((p['aim_assist'],p['crosshair'],p['red_dot']),('original-lock',False,False))

class GrabBindingTest(unittest.TestCase):
    # D08T1: schema 17 moves Mouse2 from precision aim to Grab (plus Alt).
    def test_v16_migration_moves_mouse2_to_grab(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=16
            for p in old['profiles'].values():
                p['bindings']={k:v for k,v in p['bindings'].items() if k not in ('grab','grab_alt')}
                p['bindings']['original_aim']='Mouse2'
            old['profiles']['modernized']['bindings']['jump']='J'
            old['profiles']['modernized']['bindings']['jetpack']='Space'
            raw=json.dumps(old).encode();path.write_bytes(raw)
            migrated,notes=profiles.load(path)
            b=migrated['profiles']['modernized']['bindings']
            self.assertEqual((b['grab'],b['grab_alt'],b['original_aim'],b['jump'],b['jetpack']),('Mouse2','Alt','Unbound','J','Space'))
            self.assertEqual(migrated['version'],101)
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)
            self.assertEqual(profiles.load(path),(migrated,[]))

class RedDotDefaultTest(unittest.TestCase):
    # D07D: the original red autoaim dot is off by default in Modernized (schema 16).
    def test_v15_migration_turns_old_default_off_once_and_keeps_later_choice(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=15
            for p in old['profiles'].values(): p['controls']['red_dot']=True
            old['profiles']['modernized']['controls'].update(crosshair=False,aim_assist='original-lock')
            raw=json.dumps(old).encode();path.write_bytes(raw)
            migrated,notes=profiles.load(path)
            controls=migrated['profiles']['modernized']['controls']
            self.assertEqual((controls['red_dot'],controls['crosshair'],controls['aim_assist']),(False,False,'original-lock'))
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('red autoaim dot' in n for n in notes))
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)
            # An explicit v16 choice survives later loads.
            migrated['profiles']['modernized']['controls']['red_dot']=True
            profiles.save(path,migrated)
            self.assertEqual(profiles.load(path),(migrated,[]))

    def test_v15_file_already_off_has_no_red_dot_notice(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=15
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertFalse(migrated['profiles']['modernized']['controls']['red_dot'])
            self.assertFalse(any('red autoaim dot' in n for n in notes))

    def test_defaults_launch_hides_dot_in_modernized_only(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_RED_DOT'],'0')
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_RED_DOT'],'1')
                run.main(['--settings-file',str(path),'--no-session-log','--red-dot','on'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_RED_DOT'],'1')

class JetpackSchemeTest(unittest.TestCase):
    # D08R: Modernized jetpack scheme, CLI-selected and persisted (schema 11).
    def test_v10_migration_adds_modern_and_retains_preferences(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';old=profiles.defaults();old['version']=10;old['active']='vanilla'
            for p in old['profiles'].values():
                p['controls'].pop('jetpack')
                p['controls'].update(camera='original',mouse_sensitivity=.4,aim_assist='original-lock')
                p['bindings']['jetpack']='K'
            raw=json.dumps(old).encode();path.write_bytes(raw)
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertEqual(migrated['active'],'modernized')
            for p in migrated['profiles'].values():
                self.assertEqual(p['controls']['jetpack'],'eduke32')
                self.assertEqual((p['controls']['camera'],p['controls']['mouse_sensitivity'],p['controls']['aim_assist']),('original',.4,'original-lock'))
                self.assertEqual(p['bindings']['jetpack'],'K')
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)
            self.assertEqual(profiles.load(path),(migrated,[]))

    def test_invalid_scheme_restores_control_defaults(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';bad=profiles.defaults()
            bad['profiles']['modernized']['controls']['jetpack']='duke3d'
            path.write_text(json.dumps(bad))
            loaded,notes=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['jetpack'],'eduke32')
            self.assertTrue(any('jetpack eduke32/classic' in n for n in notes))

    def test_cli_switch_persists_and_reaches_runtime_env(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--jetpack','classic'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JETPACK'],'classic')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['jetpack'],'classic')
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JETPACK'],'classic')
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JETPACK'],'eduke32')
                run.main(['--settings-file',str(path),'--no-session-log','--jetpack','eduke32'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JETPACK'],'eduke32')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['jetpack'],'eduke32')
                run.main(['--settings-file',str(path),'--no-session-log','--jetpack','modern'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JETPACK'],'eduke32')
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['jetpack'],'eduke32')

    def test_show_settings_saves_without_launch(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            out=subprocess.run([sys.executable,str(TOOLS/'run.py'),'--settings-file',str(path),'--jetpack','classic','--show-settings'],
                               capture_output=True,text=True,check=True).stdout
            self.assertIn('Jetpack: classic',out)
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['jetpack'],'classic')

class WidescreenTest(unittest.TestCase):
    # D14: Modernized widescreen, saved per profile (schema 18); Vanilla stays 4:3.
    def test_v17_migration_adds_16_9_and_retains_preferences(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';old=profiles.defaults();old['version']=17
            for p in old['profiles'].values():
                p['controls'].pop('widescreen')
                p['controls'].update(jetpack='classic',view='first')
            raw=json.dumps(old).encode();path.write_bytes(raw)
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            for p in migrated['profiles'].values():
                self.assertEqual(p['controls']['widescreen'],'16:9')
                self.assertEqual((p['controls']['jetpack'],p['controls']['view']),('classic','first'))
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)
            self.assertEqual(profiles.load(path),(migrated,[]))

    def test_invalid_value_restores_control_defaults(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';bad=profiles.defaults()
            bad['profiles']['modernized']['controls']['widescreen']='32:9'
            path.write_text(json.dumps(bad))
            loaded,notes=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['widescreen'],'16:9')
            self.assertTrue(any('widescreen off/16:9/16:10/21:9/auto' in n for n in notes))

    def test_cli_persists_and_vanilla_never_widens(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WIDESCREEN'],'16:9')
                for value in ('21:9','auto','16:10','off'):
                    run.main(['--settings-file',str(path),'--no-session-log','--widescreen',value])
                    self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WIDESCREEN'],value)
                    self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['widescreen'],value)
                run.main(['--settings-file',str(path),'--no-session-log','--widescreen','21:9','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WIDESCREEN'],'off')
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['widescreen'],'21:9')

    def test_show_settings_and_terminal_menu(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            out=subprocess.run([sys.executable,str(TOOLS/'run.py'),'--settings-file',str(path),'--widescreen','off','--show-settings'],
                               capture_output=True,text=True,check=True).stdout
            self.assertIn('Widescreen: off (original 4:3 picture)',out)
        settings=profiles.defaults()
        answers=iter(['w','21:9','5'])
        edited=profiles.menu(settings,read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['widescreen'],'21:9')
        settings['active']='vanilla'
        answers=iter(['w','5'])
        edited=profiles.menu(settings,read=lambda _:next(answers),write=lambda *_:None)
        self.assertEqual(edited['profiles']['modernized']['controls']['widescreen'],'16:9')

class CameraPolishTest(unittest.TestCase):
    # D10: saved third-person distance, shoulder side and camera keys (schema 12).
    def test_v11_migration_adds_camera_keys_without_stealing_custom_bindings(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';old=profiles.defaults();old['version']=11
            for p in old['profiles'].values():
                for key in ('camera_distance','shoulder'): p['controls'].pop(key)
                for action in ('camera_recenter','camera_shoulder'): p['bindings'].pop(action)
            old['profiles']['modernized']['bindings']['holster']='H'
            old['profiles']['modernized']['controls']['jetpack']='classic'
            raw=json.dumps(old).encode();path.write_bytes(raw)
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            modern=migrated['profiles']['modernized']
            self.assertEqual((modern['controls']['camera_distance'],modern['controls']['shoulder'],modern['controls']['jetpack']),(0,'center','classic'))
            self.assertEqual((modern['bindings']['holster'],modern['bindings']['camera_recenter']),('H','V'))
            self.assertNotIn(modern['bindings']['camera_shoulder'],('H','C','Unbound'))
            self.assertEqual(migrated['profiles']['vanilla']['bindings']['camera_shoulder'],'H')
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)

    def test_runtime_side_file_is_absorbed_once_and_validated(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';state=profiles.camera_state_path(path)
            settings=profiles.defaults()
            self.assertFalse(profiles.absorb_camera_state(path,settings))
            state.write_text('{"camera_distance": 2304, "shoulder": "left"}')
            self.assertTrue(profiles.absorb_camera_state(path,settings))
            self.assertEqual((settings['profiles']['modernized']['controls']['camera_distance'],settings['profiles']['modernized']['controls']['shoulder']),(2304,'left'))
            self.assertFalse(state.exists())
            for bad in ['{"camera_distance": 99999, "shoulder": "left"}','{"camera_distance": 2304, "shoulder": "up"}','not json','{"shoulder":"right"}']:
                state.write_text(bad)
                self.assertFalse(profiles.absorb_camera_state(path,settings))
                self.assertFalse(state.exists())
            self.assertEqual(settings['profiles']['modernized']['controls']['camera_distance'],2304)
            state.write_text('{"camera_distance": 0, "shoulder": "classic"}')
            self.assertTrue(profiles.absorb_camera_state(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['shoulder'],'classic')
            state.write_text('{"camera_distance": 0, "shoulder": "center"}')
            self.assertTrue(profiles.absorb_camera_state(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['camera_distance'],0)

    def test_cli_and_launch_carry_camera_preferences(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';state=profiles.camera_state_path(path)
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--camera-distance','3000','--shoulder','right'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_CAMERA_DISTANCE'],env['DNTTK_CAMERA_SHOULDER']),('3000.0','right'))
                self.assertEqual(env['DNTTK_CAMERA_STATE_FILE'],str(profiles.camera_state_path(path.resolve())))
                # A session that changed the camera leaves a side file; the launcher folds it in after exit.
                launch.side_effect=lambda *a,**k: (state.write_text('{"camera_distance": 1536, "shoulder": "center"}'),0)[1]
                run.main(['--settings-file',str(path),'--no-session-log'])
                launch.side_effect=None
                controls=profiles.load(path)[0]['profiles']['modernized']['controls']
                self.assertEqual((controls['camera_distance'],controls['shoulder']),(1536,'center'))
                self.assertFalse(state.exists())
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_CAMERA_DISTANCE'],'1536')
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_CAMERA_DISTANCE'],env['DNTTK_CAMERA_SHOULDER'],env['DNTTK_CAMERA_STATE_FILE']),('0','center',''))
                run.main(['--settings-file',str(path),'--no-session-log','--camera-distance','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_CAMERA_DISTANCE'],'0')
            for bad in ['100','nan','far']:
                with self.assertRaises(SystemExit):
                    run.main(['--settings-file',str(path),'--camera-distance',bad,'--show-settings'])
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['camera_distance'],0)


class FirstPersonViewTest(unittest.TestCase):
    # D11: saved first/third-person view and the camera_view key (schema 13).
    def v12(self,path,modern_bindings=None):
        old=profiles.defaults();old['version']=12
        for p in old['profiles'].values():
            p['controls'].pop('view');p['bindings'].pop('camera_view')
        old['profiles']['modernized']['bindings'].update(modern_bindings or {})
        raw=json.dumps(old).encode();path.write_bytes(raw)
        return raw

    def test_v12_migration_adds_view_and_key_without_stealing(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            raw=self.v12(path,{'medkit':'P'})
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            modern=migrated['profiles']['modernized']
            self.assertEqual(modern['controls']['view'],'third')
            self.assertEqual(modern['bindings']['medkit'],'P')
            self.assertNotIn(modern['bindings']['camera_view'],('P','C','Unbound'))
            self.assertEqual(migrated['profiles']['vanilla']['bindings']['camera_view'],'P')
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)
            pc_input.wire(modern['bindings'])

    def test_side_file_view_is_optional_and_validated(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';state=profiles.camera_state_path(path)
            settings=profiles.defaults()
            state.write_text('{"camera_distance": 0, "shoulder": "center", "view": "first"}')
            self.assertTrue(profiles.absorb_camera_state(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['view'],'first')
            # A side file from the v12 runtime has no view; the saved view stays.
            state.write_text('{"camera_distance": 2304, "shoulder": "left"}')
            self.assertTrue(profiles.absorb_camera_state(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['view'],'first')
            state.write_text('{"camera_distance": 0, "shoulder": "center", "view": "fourth"}')
            self.assertFalse(profiles.absorb_camera_state(path,settings))
            self.assertFalse(state.exists())
            self.assertEqual(settings['profiles']['modernized']['controls']['view'],'first')

    def test_menu_settings_side_file(self):
        # D19: the in-game OPTIONS screens leave their confirmed settings beside the profile.
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';state=profiles.menu_settings_path(path)
            settings=profiles.defaults()
            self.assertFalse(profiles.absorb_menu_settings(path,settings))
            state.write_text(json.dumps({'version':1,'active':'modernized',
                'controls':{'scheme':'legacy','crosshair':False,'landing':'original','mouse_sensitivity':0.25,'cpu_overclock':175,'camera_distance':2048},
                'presentation':{'renderer':'software','internal_scale':2,'display':'borderless','output_filter':'nearest'}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertFalse(state.exists())
            self.assertEqual(settings['profiles']['modernized']['controls']['scheme'],'legacy')
            controls=settings['profiles']['modernized']['controls'];presentation=settings['profiles']['modernized']['presentation']
            self.assertEqual((controls['crosshair'],controls['landing'],controls['mouse_sensitivity'],controls['cpu_overclock'],controls['camera_distance']),(False,'original',0.25,175,2048))
            self.assertEqual((presentation['renderer'],presentation['internal_scale'],presentation['display'],presentation['output_filter']),('software',2,'borderless','nearest'))
            self.assertEqual(settings['profiles']['vanilla'],profiles.defaults()['profiles']['vanilla'])
            before=copy.deepcopy(settings)
            for bad in ['not json','{"version":2,"active":"modernized","controls":{},"presentation":{}}',
                        '{"version":1,"active":"classic","controls":{},"presentation":{}}',
                        '{"version":1,"active":"modernized","controls":{"landing":"floaty"},"presentation":{}}',
                        '{"version":1,"active":"modernized","controls":{"warp":1},"presentation":{}}',
                        '{"version":1,"active":"modernized","controls":{},"presentation":{"internal_scale":9}}']:
                state.write_text(bad)
                self.assertFalse(profiles.absorb_menu_settings(path,settings))
                self.assertFalse(state.exists())
            self.assertEqual(settings,before)
            # D33: an older build's PROFILE VANILLA no longer switches the next launch.
            state.write_text('{"version":1,"active":"vanilla","controls":{},"presentation":{}}')
            self.assertFalse(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['active'],'modernized')
            # D19G: KEY BINDINGS writes the whole binding set; a valid one replaces
            # the Modernized bindings, an invalid one discards the file.
            bindings=dict(pc_input.DEFAULTS);bindings['jump'],bindings['interact']='E','Space'
            state.write_text(json.dumps({'version':1,'active':'modernized','controls':{},'presentation':{},'bindings':bindings}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['bindings'],bindings)
            self.assertEqual(settings['profiles']['vanilla']['bindings'],pc_input.DEFAULTS)
            before=copy.deepcopy(settings)
            for broken in [{**bindings,'fire':'E'},{**bindings,'jump':'F'},{k:v for k,v in bindings.items() if k!='jump'},{**bindings,'jump':'C'}]:
                state.write_text(json.dumps({'version':1,'active':'modernized','controls':{'landing':'modern'},'presentation':{},'bindings':broken}))
                self.assertFalse(profiles.absorb_menu_settings(path,settings))
                self.assertFalse(state.exists())
            self.assertEqual(settings,before)
            state.write_text(json.dumps({'version':1,'active':'modernized','controls':{},'presentation':{},'bindings':bindings}))
            self.assertFalse(profiles.absorb_menu_settings(path,settings))

    def test_launch_carries_menu_settings(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';state=profiles.menu_settings_path(path)
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                env=launch.call_args.kwargs['env']
                self.assertEqual(env['DNTTK_MENU_SETTINGS_FILE'],str(profiles.menu_settings_path(path.resolve())))
                # D23P2: a fresh profile's GRAPHICS AUTO is BALANCED on the fake 6.5 ms probe (2x).
                self.assertEqual(env['DNTTK_MENU_PRESENTATION'],'renderer=opengl,internal_scale=2,display=windowed,output_filter=linear')
                launch.side_effect=lambda *a,**k: (state.write_text('{"version":1,"active":"modernized","controls":{"jump":"manual"},"presentation":{}}'),0)[1]
                run.main(['--settings-file',str(path),'--no-session-log'])
                launch.side_effect=None
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['jump'],'manual')
                self.assertFalse(state.exists())
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_MENU_SETTINGS_FILE'],'')

    def test_cli_launch_and_vanilla_view(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--view','first'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_CAMERA_VIEW'],'first')
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_CAMERA_VIEW'],'third')
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['view'],'first')
            out=subprocess.run([sys.executable,str(TOOLS/'run.py'),'--settings-file',str(path),'--show-settings'],
                               capture_output=True,text=True,check=True).stdout
            self.assertIn('View: first person (P toggles',out)
            with self.assertRaises(SystemExit):
                run.main(['--settings-file',str(path),'--view','second','--show-settings'])


class PolishMigrationTest(unittest.TestCase):
    def test_v5_changes_default_h_only_and_preserves_vanilla_choice(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';old=profiles.defaults();old['version']=5;old['active']='vanilla'
            old['profiles']['modernized']['bindings']['holster']='H'
            old['profiles']['vanilla']['bindings']['holster']='G'
            old['profiles']['modernized']['bindings']['jump']='J';old['profiles']['modernized']['bindings'].pop('jetpack')
            for mode in profiles.MODES:
                for action in ('camera_recenter','camera_shoulder'): old['profiles'][mode]['bindings'].pop(action)  # added in v12
            profiles.save(path,old);raw=path.read_bytes();new,_=profiles.load(path)
            self.assertEqual(new['active'],'modernized')
            self.assertEqual(new['profiles']['modernized']['bindings']['holster'],'ScrollLock')
            self.assertEqual(new['profiles']['vanilla']['bindings']['holster'],'G')
            self.assertEqual(new['profiles']['modernized']['bindings']['jump'],'J')
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)


class PresentationTest(unittest.TestCase):
    # D13: internal resolution, display mode, window width and output filter (schema 14).
    def test_v13_migration_keeps_renderer_and_adds_mode_defaults(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';old=profiles.defaults();old['version']=13;old['active']='vanilla'
            for p in old['profiles'].values(): p['presentation']={'renderer':'software'}
            old['profiles']['modernized']['controls']['view']='first'
            raw=json.dumps(old).encode();path.write_bytes(raw)
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertEqual(migrated['active'],'modernized')
            self.assertEqual(migrated['profiles']['vanilla']['presentation'],{**profiles.DEFAULT_PRESENTATION,'renderer':'software'})
            self.assertEqual(migrated['profiles']['modernized']['presentation'],{**profiles.DEFAULT_PRESENTATION,'renderer':'software','internal_scale':0})
            self.assertEqual(migrated['profiles']['modernized']['controls']['view'],'first')
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)
            self.assertEqual(profiles.load(path),(migrated,[]))

    def test_invalid_presentation_restores_only_presentation(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            for bad in ({'internal_scale':8},{'internal_scale':2.0},{'display':'kiosk'},{'window_width':320},{'window_width':True},{'output_filter':'bicubic'}):
                data=profiles.defaults();data['profiles']['modernized']['controls']['jetpack']='classic'
                data['profiles']['modernized']['presentation'].update(bad)
                path.write_text(json.dumps(data))
                loaded,notes=profiles.load(path)
                self.assertEqual(loaded['profiles']['modernized']['presentation'],profiles.default_profile('modernized')['presentation'])
                self.assertEqual(loaded['profiles']['modernized']['controls']['jetpack'],'classic')
                self.assertTrue(any('Restored presentation defaults' in n for n in notes))

    def test_cli_saves_per_profile_and_reaches_runtime_argv(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            def flags(argv):
                return {k:argv[argv.index(k)+1] for k in ('--renderer','--internal-scale','--display','--window-width','--output-filter')}
            # D23P2: a fresh Modernized profile is GRAPHICS AUTO: the fake 6.5 ms probe
            # is BALANCED (2x). RESOLUTION AUTO alone (D23W) is the scale probe (3 here).
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'),patch.object(run.gpu_auto,'resolve',return_value=3) as probe:
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(flags(launch.call_args.args[0]),{'--renderer':'opengl','--internal-scale':'2','--display':'windowed','--window-width':'0','--output-filter':'linear'})
                self.assertEqual(probe.call_count,1)
                run.main(['--settings-file',str(path),'--no-session-log','--internal-scale','4','--display','borderless','--window-width','1920','--output-filter','nearest'])
                self.assertEqual(flags(launch.call_args.args[0]),{'--renderer':'opengl','--internal-scale':'4','--display':'borderless','--window-width':'1920','--output-filter':'nearest'})
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(flags(launch.call_args.args[0])['--internal-scale'],'1')
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(flags(launch.call_args.args[0])['--internal-scale'],'4')
                self.assertEqual(probe.call_count,1)   # a fixed scale never probes
                run.main(['--settings-file',str(path),'--no-session-log','--internal-scale','auto'])
                self.assertEqual(flags(launch.call_args.args[0])['--internal-scale'],'3')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['presentation']['internal_scale'],0)
            raw=path.read_bytes()
            for bad in (['--internal-scale','5'],['--window-width','100'],['--display','kiosk']):
                with self.assertRaises(SystemExit):
                    run.main(['--settings-file',str(path),*bad,'--show-settings'])
            self.assertEqual(path.read_bytes(),raw)

    def test_menu_resolution_edit_and_rejection(self):
        replies=iter(['r','3 exclusive 1600 nearest','5'])
        edited=profiles.menu({**profiles.defaults(),'active':'vanilla'},lambda _:next(replies),lambda _:None)
        self.assertEqual(edited['profiles']['vanilla']['presentation'],{'renderer':'opengl','internal_scale':3,'display':'exclusive','fullscreen_mode':'exclusive','window_width':1600,'output_filter':'nearest'})
        self.assertEqual(edited['profiles']['modernized']['presentation']['internal_scale'],0)
        replies=iter(['R','9 windowed 0 linear','R','two windowed 0 linear','5'])
        edited=profiles.menu(profiles.defaults(),lambda _:next(replies),lambda _:None)
        self.assertEqual(edited['profiles']['modernized']['presentation'],profiles.default_profile('modernized')['presentation'])

    def test_software_renderer_runs_at_original_scale_and_keeps_choice(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--internal-scale','3','--renderer','software'])
                argv=launch.call_args.args[0]
                self.assertEqual(argv[argv.index('--internal-scale')+1],'1')
                run.main(['--settings-file',str(path),'--no-session-log','--renderer','opengl'])
                argv=launch.call_args.args[0]
                self.assertEqual(argv[argv.index('--internal-scale')+1],'3')
            self.assertIn('saved 3x applies with OpenGL',profiles.describe_presentation({**profiles.DEFAULT_PRESENTATION,'renderer':'software','internal_scale':3}))


class DisplayStateTest(unittest.TestCase):
    # D13 follow-up: windowed by default, last display state remembered (schema 15).
    def test_v14_migration_derives_alt_enter_target(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';old=profiles.defaults();old['version']=14
            for p in old['profiles'].values(): p['presentation'].pop('fullscreen_mode')
            old['profiles']['modernized']['presentation'].update(display='exclusive',internal_scale=4)
            raw=json.dumps(old).encode();path.write_bytes(raw)
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertEqual(migrated['profiles']['modernized']['presentation'],{**profiles.DEFAULT_PRESENTATION,'display':'exclusive','fullscreen_mode':'exclusive','internal_scale':4})
            self.assertEqual(migrated['profiles']['vanilla']['presentation'],profiles.DEFAULT_PRESENTATION)
            self.assertEqual(profiles.DEFAULT_PRESENTATION['display'],'windowed')
            self.assertEqual(next(Path(d).glob('*.recovered-*')).read_bytes(),raw)
            self.assertEqual(profiles.load(path),(migrated,[]))

    def test_exit_state_is_absorbed_into_launched_profile_once(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';state=profiles.presentation_state_path(path)
            settings=profiles.defaults()
            self.assertFalse(profiles.absorb_presentation_state(path,settings,'modernized'))
            state.write_text('{"display": "windowed", "fullscreen_mode": "exclusive", "window_width": 1600}')
            self.assertTrue(profiles.absorb_presentation_state(path,settings,'modernized'))
            p=settings['profiles']['modernized']['presentation']
            self.assertEqual((p['display'],p['fullscreen_mode'],p['window_width'],p['internal_scale']),('windowed','exclusive',1600,0))
            self.assertEqual(settings['profiles']['vanilla']['presentation'],profiles.DEFAULT_PRESENTATION)
            self.assertFalse(state.exists())
            for bad in ['{"display": "kiosk", "fullscreen_mode": "exclusive", "window_width": 0}','{"display": "windowed", "fullscreen_mode": "exclusive", "window_width": 100}','nope','{}']:
                state.write_text(bad)
                self.assertFalse(profiles.absorb_presentation_state(path,settings,'modernized'))
                self.assertFalse(state.exists())
            self.assertEqual(settings['profiles']['modernized']['presentation']['window_width'],1600)

    def test_launch_passes_state_file_and_saves_what_the_session_left(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json';state=profiles.presentation_state_path(path.resolve())
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--display','exclusive'])
                argv=launch.call_args.args[0]
                self.assertEqual(argv[argv.index('--presentation-state')+1],str(state))
                self.assertEqual((argv[argv.index('--display')+1],argv[argv.index('--fullscreen-mode')+1]),('exclusive','exclusive'))
                # The player pressed F11 and quit windowed.
                launch.side_effect=lambda *a,**k:(state.write_text('{"display": "windowed", "fullscreen_mode": "exclusive", "window_width": 0}'),0)[1]
                run.main(['--settings-file',str(path),'--no-session-log'])
                launch.side_effect=None
                run.main(['--settings-file',str(path),'--no-session-log'])
                argv=launch.call_args.args[0]
                self.assertEqual((argv[argv.index('--display')+1],argv[argv.index('--fullscreen-mode')+1]),('windowed','exclusive'))
                run.main(['--settings-file',str(path),'--no-session-log','--display','windowed'])
                argv=launch.call_args.args[0]
                self.assertEqual(argv[argv.index('--fullscreen-mode')+1],'exclusive')
            self.assertEqual(profiles.load(path)[0]['profiles']['vanilla']['presentation']['display'],'windowed')


class CpuOverclockTest(unittest.TestCase):
    # D08Y: Modernized emulated CPU speed (schema 19); Vanilla always stock.
    def test_migration_cli_env_and_validation(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            data=profiles.defaults()
            data['version']=18
            for p in data['profiles'].values():
                p['controls'].pop('cpu_overclock')
            path.write_text(json.dumps(data))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            for p in migrated['profiles'].values():
                self.assertEqual(p['controls']['cpu_overclock'],150)
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['PSX_CPU_OVERCLOCK'],'150')
                for value in (100,125,175,200):
                    run.main(['--settings-file',str(path),'--no-session-log','--cpu-overclock',str(value)])
                    self.assertEqual(launch.call_args.kwargs['env']['PSX_CPU_OVERCLOCK'],str(value))
                    self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['cpu_overclock'],value)
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['PSX_CPU_OVERCLOCK'],'100')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--cpu-overclock','300'])
            bad=profiles.load(path)[0]
            bad['profiles']['modernized']['controls']['cpu_overclock']=130
            path.write_text(json.dumps(bad))
            loaded,notes=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['cpu_overclock'],150)


class CpuTimingTest(unittest.TestCase):
    # D23F: Modernized CPU timing model (schema 25, fast default from 26);
    # Vanilla always accurate.
    def test_migration_cli_env_and_validation(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            data=profiles.defaults()
            data['version']=24
            for p in data['profiles'].values():
                p['controls'].pop('cpu_timing')
            path.write_text(json.dumps(data))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertEqual(migrated['profiles']['modernized']['controls']['cpu_timing'],'fast')
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_CPU_TIMING'],'fast')
                run.main(['--settings-file',str(path),'--no-session-log','--cpu-timing','accurate'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_CPU_TIMING'],'accurate')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['cpu_timing'],'accurate')
                run.main(['--settings-file',str(path),'--no-session-log','--cpu-timing','fast','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_CPU_TIMING'],'accurate')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--cpu-timing','turbo'])
            bad=profiles.load(path)[0]
            bad['profiles']['modernized']['controls']['cpu_timing']='turbo'
            path.write_text(json.dumps(bad))
            loaded,notes=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['cpu_timing'],'fast')

    def test_schema_25_accurate_default_switches_once(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            data=profiles.defaults()
            data['version']=25
            for p in data['profiles'].values():
                p['controls']['cpu_timing']='accurate'
            path.write_text(json.dumps(data))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['profiles']['modernized']['controls']['cpu_timing'],'fast')
            self.assertTrue(any('fast CPU timing' in n for n in notes))
            migrated['profiles']['modernized']['controls']['cpu_timing']='accurate'
            path.write_text(json.dumps(migrated))
            kept,_=profiles.load(path)
            self.assertEqual(kept['profiles']['modernized']['controls']['cpu_timing'],'accurate')


class JumpStyleTest(unittest.TestCase):
    # D08Z: Modernized jump style (schema 20); Vanilla always the original jump.
    def test_migration_cli_env_and_validation(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            data=profiles.defaults()
            data['version']=19
            for p in data['profiles'].values():
                p['controls'].pop('jump')
            path.write_text(json.dumps(data))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            for p in migrated['profiles'].values():
                self.assertEqual(p['controls']['jump'],'assisted')
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JUMP'],'assisted')
                run.main(['--settings-file',str(path),'--no-session-log','--jump','manual'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JUMP'],'manual')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['jump'],'manual')
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JUMP'],'assisted')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--jump','floaty'])
            bad=profiles.load(path)[0]
            bad['profiles']['modernized']['controls']['jump']='floaty'
            path.write_text(json.dumps(bad))
            loaded,notes=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['jump'],'manual')

    def test_menu_edits_jump_style(self):
        settings=profiles.defaults()
        answers=iter(['j','assisted','5'])
        edited=profiles.menu(settings,read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(edited['profiles']['modernized']['controls']['jump'],'assisted')
        self.assertIn('Jump: assisted',profiles.describe(edited))

    def test_modernized_defaults_to_manual_vanilla_stays_assisted(self):
        # D08Z10 (user, 2026-11-13): modern controls use manual jumping.
        self.assertEqual(profiles.defaults()['profiles']['modernized']['controls']['jump'],'manual')
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JUMP'],'manual')
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JUMP'],'assisted')
            # A saved ASSISTED choice is kept.
            data=profiles.defaults(); data['profiles']['modernized']['controls']['jump']='assisted'
            path.write_text(json.dumps(data))
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['jump'],'assisted')

    def test_menu_jump_default_and_scheme_preset(self):
        # game_menu.cpp: the JUMP row's default (RESET) is MANUAL, and confirming
        # CONTROL SCHEME MODERN / LEGACY sets JUMP MANUAL / ASSISTED.
        src=(Path(__file__).resolve().parents[2]/'src/ttk/game_menu.cpp').read_text()
        m=re.search(r'\{"JUMP",Section::Controls,"jump","DNTTK_JUMP",true,"[^"]*",\s*\{(.*?)\},(\d+)\}',src,re.S)
        self.assertIsNotNone(m)
        envs=re.findall(r'\{"[A-Z]+","([a-z]+)"',m.group(1))
        self.assertEqual(envs[int(m.group(2))],profiles.DEFAULT_CONTROLS['jump'])
        self.assertIn('key=="jump" ? (legacy?"assisted":"manual")',src)


class FrameRateTest(unittest.TestCase):
    # D17: Modernized frame rate (schema 21); Vanilla always presents at 60.
    def test_migration_cli_env_and_validation(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            data=profiles.defaults()
            data['version']=20
            for p in data['profiles'].values():
                p['controls'].pop('frame_rate')
            path.write_text(json.dumps(data))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            for p in migrated['profiles'].values():
                self.assertEqual(p['controls']['frame_rate'],'original')
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                env=launch.call_args.kwargs['env']
                self.assertEqual(env['DNTTK_FRAME_RATE'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--frame-rate','display'])
                env=launch.call_args.kwargs['env']
                self.assertEqual(env['DNTTK_FRAME_RATE'],'display')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['frame_rate'],'display')
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_FRAME_RATE'],'original')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--frame-rate','75'])
            bad=profiles.load(path)[0]
            bad['profiles']['modernized']['controls']['frame_rate']='75'
            path.write_text(json.dumps(bad))
            loaded,notes=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['frame_rate'],'auto')

    def test_auto_default_saved_choice_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / 'profiles.json'
            data = profiles.defaults()
            self.assertEqual(data['profiles']['modernized']['controls']['frame_rate'], 'auto')
            self.assertEqual(data['profiles']['vanilla']['controls']['frame_rate'], 'original')
            for choice in profiles.FRAME_RATES:
                data['profiles']['modernized']['controls']['frame_rate'] = choice
                profiles.save(path, data)
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['frame_rate'], choice)
            with patch.object(Path, 'is_file', return_value=True), patch.object(run.subprocess, 'call', return_value=0) as launch, patch.object(run, 'ensure_movie_shard'):
                run.main(['--settings-file', str(path), '--no-session-log', '--frame-rate', 'auto'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_FRAME_RATE'], 'auto')
                run.main(['--settings-file', str(path), '--no-session-log', '--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_FRAME_RATE'], 'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['frame_rate'], 'auto')

    def test_menu_edits_frame_rate(self):
        settings=profiles.defaults()
        answers=iter(['f','180','5'])
        edited=profiles.menu(settings,read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(edited['profiles']['modernized']['controls']['frame_rate'],'180')
        self.assertIn('Frame rate: 180',profiles.describe(edited))


class DrawDistanceTest(unittest.TestCase):
    # D17P: Modernized draw distance (schema 24); Vanilla keeps the original limits.
    def test_migration_cli_env_vanilla_and_validation(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            data=profiles.defaults()
            data['version']=23
            for p in data['profiles'].values():
                p['controls'].pop('draw_distance')
            path.write_text(json.dumps(data))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            for p in migrated['profiles'].values():
                self.assertEqual(p['controls']['draw_distance'],'extended')
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_DRAW_DISTANCE'],'extended')
                run.main(['--settings-file',str(path),'--no-session-log','--draw-distance','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_DRAW_DISTANCE'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['draw_distance'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--draw-distance','extended','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_DRAW_DISTANCE'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['draw_distance'],'extended')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--draw-distance','far'])
            bad=profiles.load(path)[0]
            bad['profiles']['modernized']['controls']['draw_distance']='far'
            path.write_text(json.dumps(bad))
            loaded,_=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['draw_distance'],'extended')

    def test_menu_edits_draw_distance(self):
        answers=iter(['d','original','d','far','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(edited['profiles']['modernized']['controls']['draw_distance'],'original')
        self.assertIn('Draw distance: original',profiles.describe(edited))
        answers=iter(['d','original','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['draw_distance'],'extended')


class WorldRendererTest(unittest.TestCase):
    # D17AR6: Polymorph or Classic (an additive field); Vanilla is always Classic.
    # D40: the game derives the switches from the live renderer; run.py sets none.
    SWITCHES=('DNTTK_UNIFIED_GEOMETRY','DNTTK_HOST_VISIBILITY','DNTTK_REDRAW_ONLY')
    def test_recovery_cli_env_vanilla_and_sidecar(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            data=profiles.defaults()
            for p in data['profiles'].values():
                p['controls'].pop('world_renderer')
            path.write_text(json.dumps(data))
            loaded,_=profiles.load(path)
            for p in loaded['profiles'].values():
                self.assertEqual(p['controls']['world_renderer'],'polymorph')
            with patch.dict(os.environ,{},clear=True),patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                env=launch.call_args.kwargs['env']
                self.assertEqual(env['DNTTK_WORLD_RENDERER'],'polymorph')
                self.assertFalse(any(k in env for k in self.SWITCHES+('DNTTK_NEAR_CLIP',)))
                run.main(['--settings-file',str(path),'--no-session-log','--world-renderer','classic'])
                env=launch.call_args.kwargs['env']
                self.assertEqual(env['DNTTK_WORLD_RENDERER'],'classic')
                self.assertFalse(any(k in env for k in self.SWITCHES+('DNTTK_NEAR_CLIP',)))
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['world_renderer'],'classic')
                # Developer values still win over the profile.
                with patch.dict(os.environ,{'DNTTK_HOST_VISIBILITY':'1'}):
                    run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_HOST_VISIBILITY'],'1')
                run.main(['--settings-file',str(path),'--no-session-log','--world-renderer','polymorph','--vanilla'])
                env=launch.call_args.kwargs['env']
                self.assertEqual(env['DNTTK_WORLD_RENDERER'],'classic')
                self.assertFalse(any(k in env for k in self.SWITCHES))
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['world_renderer'],'polymorph')
            settings,_=profiles.load(path)
            profiles.menu_settings_path(path).write_text(json.dumps(dict(version=1,active='modernized',
                controls=dict(world_renderer='classic'),presentation={})))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['world_renderer'],'classic')
            self.assertIn('World renderer: Classic',profiles.describe(settings))
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--world-renderer','fast'])
            controls=dict(settings['profiles']['modernized']['controls'],world_renderer='fast')
            self.assertEqual(profiles.validate_controls(controls)['world_renderer'],'polymorph')


class SteroidsOptionTest(unittest.TestCase):
    # D08A4: schema 29 adds the Modernized steroids choice, portable by default.
    def test_schema_28_gains_portable_steroids(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=28
            for p in old['profiles'].values():p['controls'].pop('steroids')
            old['profiles']['modernized']['controls']['jump']='manual'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            controls=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],controls['steroids'],controls['jump']),(101,'portable','manual'))
            self.assertTrue(any('version 101' in n for n in notes))

    def test_invalid_steroids_value_resets_controls(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            bad=profiles.defaults();bad['profiles']['modernized']['controls']['steroids']='stacked'
            path.write_text(json.dumps(bad))
            loaded,_=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['steroids'],'portable')

    def test_menu_edits_steroids(self):
        answers=iter(['s','original','s','stacked','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(edited['profiles']['modernized']['controls']['steroids'],'original')
        self.assertIn('Steroids: original',profiles.describe(edited))
        self.assertIn('Steroids: portable',profiles.describe(profiles.defaults()))
        answers=iter(['s','original','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['steroids'],'portable')


class JumpWallsOptionTest(unittest.TestCase):
    # D08Z1: schema 30 adds Modernized jump wall contact, slide by default;
    # Vanilla always keeps the original bounce.
    def test_schema_29_gains_slide_cli_and_env(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=29
            for p in old['profiles'].values():p['controls'].pop('jump_walls')
            old['profiles']['modernized']['controls']['steroids']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            controls=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],controls['jump_walls'],controls['steroids']),(101,'slide','original'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JUMP_WALLS'],'slide')
                run.main(['--settings-file',str(path),'--no-session-log','--jump-walls','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JUMP_WALLS'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['jump_walls'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--jump-walls','slide','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_JUMP_WALLS'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['jump_walls'],'slide')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--jump-walls','sticky'])

    def test_invalid_jump_walls_value_resets_controls(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            bad=profiles.defaults();bad['profiles']['modernized']['controls']['jump_walls']='sticky'
            path.write_text(json.dumps(bad))
            loaded,_=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['jump_walls'],'slide')

    def test_menu_edits_jump_walls(self):
        answers=iter(['k','original','k','sticky','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(edited['profiles']['modernized']['controls']['jump_walls'],'original')
        self.assertIn('Jump wall contact: original',profiles.describe(edited))
        self.assertIn('Jump wall contact: slide',profiles.describe(profiles.defaults()))
        answers=iter(['k','original','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['jump_walls'],'slide')

class PlayStyleTest(unittest.TestCase):
    """D19Z14, D08AH7: PLAY STYLE and the rows it sets (schema 96)."""
    SOURCE = TOOLS.parents[1] / 'src/ttk/game_menu.cpp'

    def controls(self, path):
        return profiles.load(path)[0]['profiles']['modernized']['controls']

    def old(self, path, **changed):
        """A schema 93 profile (before the motion rows) with some rows changed."""
        data = profiles.defaults(); data['version'] = 93
        for profile in data['profiles'].values():
            for key in ('play_style', 'play_style_custom', *profiles.MOTION_MODES): profile['controls'].pop(key)
        data['profiles']['modernized']['controls'].update(changed)
        path.write_text(json.dumps(data))

    def test_play_style_table_is_the_menus(self):
        text = self.SOURCE.read_text()
        table = text[text.index('const StyleRow style_rows[]={'):]
        rows = re.findall(r'\{"(\w+)",\{"([\w-]+)","([\w-]+)","([\w-]+)"\}\}', table[:table.index('};')])
        self.assertEqual({r[0]: r[1] for r in rows}, profiles.PLAY_STYLES['modern'])
        self.assertEqual({r[0]: r[2] for r in rows}, profiles.PLAY_STYLES['source'])
        self.assertEqual({r[0]: r[3] for r in rows}, profiles.PLAY_STYLES['classic'])
        self.assertIn('style_names[style_count]={"modern","source","classic"}', text)

    def test_customize_style_offers_every_row_once(self):
        text = self.SOURCE.read_text()
        page = text[text.index('s[style_screen]={"CUSTOMIZE STYLE"'):]
        page = page[:page.index('return s;')]
        for key in profiles.STYLE_KEYS:
            self.assertEqual(len(re.findall(rf'Section::Controls,"{key}"', text)), 1, key)
            row = page[page.index(f'Section::Controls,"{key}"'):]
            row = row[:re.search(r'\}\},\d+\}', row).end()]
            self.assertIn('"DNTTK_' + ('CONTROL_SCHEME' if key == 'scheme' else key.upper()) + '"', row)
            offered = re.findall(r'\{"[^"]+","([\w-]+)","\\"', row)
            self.assertEqual(set(offered), set(profiles.STYLE_CHOICES[key]), key)
            self.assertEqual((offered[0], row[-2]), (profiles.PLAY_STYLES['modern'][key], '0'), key)   # DEFAULT is MODERN
        self.assertEqual(len(re.findall(r'heading\(', page)), 5)
        self.assertNotIn('DUKE 3D', page)

    def test_new_profile_is_modern(self):
        controls = profiles.defaults()['profiles']['modernized']['controls']
        self.assertEqual((controls['play_style'], controls['play_style_custom']), ('modern', {}))
        self.assertEqual(profiles.style_rows(controls), profiles.PLAY_STYLES['modern'])

    def test_schema_93_default_rows_become_modern(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'profiles.json'
            self.old(path, view='first', breath_restore='instant')
            c = self.controls(path)
            self.assertEqual((c['play_style'], c['play_style_custom'], c['view']), ('modern', {}, 'first'))
            self.assertEqual(profiles.style_rows(c), profiles.PLAY_STYLES['modern'])
            self.assertEqual(json.loads(path.read_text())['version'], 101)

    def test_schema_94_95_modern_takes_the_new_values_and_a_mix_stays(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'profiles.json'
            was = {**profiles.PLAY_STYLES['modern'], 'standing_jump': 'quick', 'mantle': 'flow', 'grab': 'auto'}
            for style, mix, want in (('modern', {}, profiles.PLAY_STYLES['modern']), ('custom', {**was, 'mantle': 'nopause'}, {**was, 'mantle': 'nopause'}),
                                     ('classic', {}, profiles.PLAY_STYLES['classic'])):
                data = profiles.defaults(); data['version'] = 95 if style == 'modern' else 94
                data['profiles']['modernized']['controls'].update({**(mix or (was if style == 'modern' else want)), 'play_style': style, 'play_style_custom': mix})
                path.write_text(json.dumps(data))
                c = self.controls(path)
                self.assertEqual((c['play_style'], c['play_style_custom'], profiles.style_rows(c)), (style, mix, want))

    def test_schema_98_gets_the_new_shimmy_and_classic_does_not(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'profiles.json'
            old = {k: v for k, v in {**profiles.PLAY_STYLES['modern'], 'mantle': 'flow'}.items() if k != 'shimmy'}
            for style, rows, mix, want in (('modern', profiles.PLAY_STYLES['modern'], old, 'fluid'), ('custom', old, old, 'fluid'),
                                           ('classic', profiles.PLAY_STYLES['classic'], old, 'original')):
                data = profiles.defaults(); data['version'] = 98
                c = data['profiles']['modernized']['controls']; c.update({**rows, 'play_style': style, 'play_style_custom': mix}); c.pop('shimmy', None)
                path.write_text(json.dumps(data))
                c = self.controls(path)
                self.assertEqual((c['play_style'], c['shimmy'], c['play_style_custom']), (style, want, {**old, 'shimmy': 'fluid'}))

    def test_schema_100_keeps_every_grab_and_adds_climb(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'profiles.json'
            for style in ('modern', 'classic'):
                self.assertEqual(profiles.PLAY_STYLES[style]['grab'], 'hold')
            for version, grab, style in ((99, 'hold', 'modern'), (99, 'auto', 'custom'), (100, 'climb', 'custom')):
                mix = {**profiles.PLAY_STYLES['modern'], 'grab': grab}
                data = profiles.defaults(); data['version'] = version
                data['profiles']['modernized']['controls'].update({**mix, 'play_style': style, 'play_style_custom': mix if style == 'custom' else {}})
                path.write_text(json.dumps(data))
                c = self.controls(path)
                self.assertEqual((c['play_style'], c['grab'], c['play_style_custom'].get('grab', 'hold')), (style, grab, grab))
                self.assertEqual(json.loads(path.read_text())['version'], 101)

    def test_new_ground_and_weight_start_as_they_were(self):
        new = ('ground', 'jump_weight')
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'profiles.json'
            old = {k: v for k, v in {**profiles.PLAY_STYLES['modern'], 'mantle': 'flow'}.items() if k not in new}
            for version in (94, 99, 100):   # 100: a build with the third GRAB alone
                for style, rows in (('modern', profiles.PLAY_STYLES['modern']), ('classic', profiles.PLAY_STYLES['classic']), ('custom', old)):
                    data = profiles.defaults(); data['version'] = version
                    c = data['profiles']['modernized']['controls']
                    for key in new: c.pop(key)
                    c.update({k: v for k, v in rows.items() if k not in new}, play_style=style, play_style_custom=old)
                    path.write_text(json.dumps(data))
                    c = self.controls(path)
                    self.assertEqual((c['play_style'], c['ground'], c['jump_weight']), (style, 'original', 'original'), (version, style))
                    self.assertEqual(c['play_style_custom'], {**old, 'ground': 'original', 'jump_weight': 'original'})

    def test_new_walk_and_jump_look_follow_the_style(self):
        new = ('walk', 'jump_look', 'jump_momentum')
        rows = {k: v for k, v in profiles.PLAY_STYLES['modern'].items() if k not in new}
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'profiles.json'
            for version in (94, 100, 101):          # 101 without the keys: the version of alpha.3
                for style, want in (('modern', ('brisk', 'original', 'original')), ('source', ('source', 'source', 'keep')),
                                    ('classic', ('original',)*3), ('custom', ('original',)*3)):
                    mix = {**rows, 'mantle': 'flow'}
                    data = profiles.defaults(); data['version'] = version
                    c = data['profiles']['modernized']['controls']
                    c.update({**(mix if style == 'custom' else profiles.PLAY_STYLES[style]), 'play_style': style, 'play_style_custom': mix})
                    for key in new: c.pop(key)
                    path.write_text(json.dumps(data))
                    c = self.controls(path)
                    self.assertEqual((c['play_style'], *(c[key] for key in new)), (style, *want), (version, style))
                    self.assertEqual(c['play_style_custom'], {**mix, **dict.fromkeys(new, 'original')})
                    self.assertEqual(self.controls(path), c)

    def test_source_style_takes_the_new_jump_weight_once(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'profiles.json'
            for version in (100, 101):
                for style, want in (('source', 'source'), ('custom', 'heavy')):
                    mix = {**profiles.PLAY_STYLES['source'], 'jump_weight': 'heavy', 'mantle': 'flow'}
                    for key in ('walk', 'jump_look', 'jump_momentum'): mix.pop(key)
                    data = profiles.defaults(); data['version'] = version
                    c = data['profiles']['modernized']['controls']
                    for key in ('walk', 'jump_look', 'jump_momentum'): c.pop(key)
                    c.update({**mix, **({} if style == 'custom' else {'mantle': 'calm'}), 'play_style': style, 'play_style_custom': mix})
                    path.write_text(json.dumps(data))
                    c = self.controls(path)
                    self.assertEqual((c['play_style'], c['jump_weight'], c['play_style_custom']['jump_weight']), (style, want, 'heavy'), (version, style))

    def test_schema_93_changed_row_stays_and_is_custom(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'profiles.json'
            self.old(path, swimming='original', jump='assisted')
            c = self.controls(path)
            want = {**profiles.PLAY_STYLES['modern'], 'swimming': 'original', 'jump': 'assisted'}
            self.assertEqual((c['play_style'], profiles.style_rows(c), c['play_style_custom']), ('custom', want, want))

    def test_schema_93_all_original_rows_are_classic(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'profiles.json'
            self.old(path, **{k: v for k, v in profiles.PLAY_STYLES['classic'].items() if k not in profiles.MOTION_MODES})
            c = self.controls(path)
            self.assertEqual((c['play_style'], profiles.style_rows(c)), ('classic', profiles.PLAY_STYLES['classic']))

    def test_flags_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d, patch.object(Path,'is_file',return_value=True), \
                patch.object(run.subprocess,'call',return_value=0) as launch, patch.object(run,'ensure_movie_shard'):
            path = Path(d)/'profiles.json'
            def go(*flags):
                run.main(['--settings-file', str(path), '--no-session-log', *flags])
                return launch.call_args.kwargs['env']
            def values(env): return {k: env['DNTTK_' + k.upper()] for k in profiles.MOTION_MODES}
            env = go()
            self.assertEqual((env['DNTTK_PLAY_STYLE'], env['DNTTK_PLAY_STYLE_CUSTOM']), ('modern', ''))
            self.assertEqual(values(env), {k: v[0] for k, v in profiles.MOTION_MODES.items()})
            original = {'ground': 'original', 'walk': 'original', 'jump_look': 'original', 'jump_weight': 'original', 'jump_momentum': 'original', 'jetpack_fall': 'drop', 'air_push': 'original', 'standing_jump': 'original', 'high_ledges': 'original',
                        'grab': 'hold', 'grab_reach': 'original', 'mantle': 'original', 'shimmy': 'original'}
            env = go('--vanilla')
            self.assertEqual((values(env), env['DNTTK_PLAY_STYLE']), (original, 'classic'))
            # Each row's own flag: CUSTOM, saved, and kept through another style.
            for key, modes in profiles.MOTION_MODES.items():
                for value in modes[1:]:
                    env = go('--play-style', 'modern', '--' + key.replace('_', '-'), value)
                    self.assertEqual((env['DNTTK_' + key.upper()], env['DNTTK_PLAY_STYLE']), (value, 'custom'))
                    self.assertIn(f'{key}={value}', env['DNTTK_PLAY_STYLE_CUSTOM'])
            mix = self.controls(path)['play_style_custom']
            env = go('--play-style', 'classic')
            self.assertEqual((values(env), env['DNTTK_CONTROL_SCHEME'], env['DNTTK_JUMP']), (original, 'legacy', 'assisted'))
            c = self.controls(path)
            self.assertEqual((c['aim_assist'], c['red_dot'], c['crosshair'], c['play_style_custom']), ('original-lock', True, False, mix))
            go('--play-style', 'custom')
            c = self.controls(path)
            self.assertEqual((c['play_style'], profiles.style_rows(c), c['aim_assist'], c['crosshair']), ('custom', mix, 'hitscan', True))
            # Back to MODERN's rows by hand: MODERN again.
            go('--shimmy', 'fluid')
            self.assertEqual(self.controls(path)['play_style'], 'modern')
            # D08AK3: SOURCE by name, and by its rows.
            env = go('--play-style', 'source')
            self.assertEqual([env['DNTTK_' + k] for k in ('PLAY_STYLE', 'WALK', 'JUMP_LOOK', 'GROUND', 'JUMP_WEIGHT', 'JUMP_MOMENTUM', 'GRAB', 'JUMP', 'CONTROL_SCHEME')],
                             ['source', 'source', 'source', 'source', 'source', 'keep', 'climb', 'manual', 'modern'])
            go('--grab', 'hold')
            self.assertEqual(self.controls(path)['play_style'], 'custom')
            go('--grab', 'climb')
            self.assertEqual(self.controls(path)['play_style'], 'source')
            go('--play-style', 'modern')
            # An older row counts too.
            go('--jump-walls', 'original')
            self.assertEqual(self.controls(path)['play_style'], 'custom')
            with self.assertRaises(SystemExit), patch('sys.stderr'):
                go('--play-style', 'duke3d')

    def test_menu_file_and_mixed_up_profile(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'profiles.json'
            settings = profiles.defaults(); profiles.save(path, settings)
            mix = {**profiles.PLAY_STYLES['modern'], 'mantle': 'nopause'}
            profiles.menu_settings_path(path).write_text(json.dumps({'version': 1, 'active': 'modernized', 'presentation': {},
                'controls': {'play_style': 'classic', **profiles.PLAY_STYLES['classic'], 'play_style_custom': mix}}))
            self.assertTrue(profiles.absorb_menu_settings(path, settings))
            c = settings['profiles']['modernized']['controls']
            self.assertEqual((c['play_style'], c['play_style_custom'], c['mantle']), ('classic', mix, 'original'))
            # A broken mix is forgotten and nothing else; rows that are not the style's are the player's.
            self.assertEqual(profiles.validate_controls({**c, 'play_style_custom': {**mix, 'mantle': 'fast'}})['play_style_custom'], {})
            fixed = profiles.validate_controls({**c, 'grab': 'auto'})
            self.assertEqual((fixed['play_style'], fixed['play_style_custom']['grab']), ('custom', 'auto'))
            with self.assertRaises(ValueError): profiles.validate_controls({**c, 'mantle': 'fast'})
            with self.assertRaises(ValueError): profiles.validate_controls({**c, 'play_style': 'duke3d'})

    def test_each_scheme_keeps_its_aim_rows(self):
        text = self.SOURCE.read_text()
        for key, legacy, modern in (('aim_assist', 'original-lock', 'hitscan'), ('red_dot', '1', '0'), ('crosshair', '0', '1')):
            self.assertIn(f'key=="{key}" ? (legacy?"{legacy}":"{modern}")', text)
            shown = {s: str(int(v[key])) if key != 'aim_assist' else v[key] for s, v in profiles.SCHEME_AIM_DEFAULTS.items()}
            self.assertEqual(shown, {'legacy': legacy, 'modern': modern})
        with tempfile.TemporaryDirectory() as d, patch.object(Path,'is_file',return_value=True), \
                patch.object(run.subprocess,'call',return_value=0) as launch, patch.object(run,'ensure_movie_shard'):
            path = Path(d)/'profiles.json'
            def go(*flags):
                run.main(['--settings-file', str(path), '--no-session-log', *flags])
                c = self.controls(path)
                return c['aim_assist'], c['red_dot'], c['crosshair']
            own = ('eduke32', True, False)
            self.assertEqual(go('--aim-assist', 'eduke32', '--red-dot', 'on', '--crosshair', 'off'), own)
            self.assertEqual(go('--play-style', 'classic'), ('original-lock', True, False))   # the first visit
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SCHEME_AIM'], 'modern.aim_assist=eduke32,modern.red_dot=1,modern.crosshair=0')
            go('--aim-assist', 'off', '--red-dot', 'off')
            self.assertEqual(go('--play-style', 'modern'), own)
            self.assertEqual(go('--play-style', 'classic'), ('off', False, False))
            self.assertEqual(go('--play-style', 'custom'), ('off', False, False))   # no mix yet: the rows stay
            self.assertEqual(go('--vanilla'), ('off', False, False))
            self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SCHEME_AIM'], '')
            c = self.controls(path)
        for bad in ({'modern': {'aim_assist': 'off'}}, {'other': {}}, [], {'legacy': {**c['scheme_aim']['legacy'], 'red_dot': 1}}):
            self.assertEqual(profiles.validate_controls({**c, 'scheme_aim': bad}), {**c, 'scheme_aim': {}})
        c.pop('scheme_aim')   # a profile or menu file from before the key
        self.assertEqual(profiles.validate_controls(c)['scheme_aim'], {})

    def test_terminal_editor(self):
        def edit(*answers, active='modernized'):
            replies = iter([*answers, '5'])
            return profiles.menu({**profiles.defaults(), 'active': active}, read=lambda _: next(replies), write=lambda *_: None)['profiles']['modernized']['controls']
        self.assertEqual(profiles.style_rows(edit('o', 'classic')), profiles.PLAY_STYLES['classic'])
        c = edit('o', 'mantle nopause')
        self.assertEqual((c['play_style'], c['mantle'], c['play_style_custom']['mantle']), ('custom', 'nopause', 'nopause'))
        c = edit('o', 'mantle nopause', 'o', 'classic', 'o', 'custom')
        self.assertEqual((c['play_style'], c['mantle'], c['scheme'], c['aim_assist']), ('custom', 'nopause', 'modern', 'hitscan'))
        c = edit('9', 'off off on', 'o', 'scheme legacy', 'o', 'scheme modern')
        self.assertEqual((c['play_style'], c['aim_assist'], c['crosshair'], c['red_dot'], c['jump']), ('modern', 'off', False, True, 'manual'))
        self.assertEqual(edit('u', 'original')['play_style'], 'custom')
        self.assertEqual(edit('u', 'original', 'u', 'modern')['play_style'], 'modern')
        self.assertEqual(edit('o', 'duke3d', 'o', 'mantle fast')['play_style'], 'modern')
        self.assertEqual(edit('o', active='vanilla')['play_style'], 'modern')


class MissionBrowseBindingTest(unittest.TestCase):
    # D08A5: schema 28 moves Comma/Period from original strafe to the mission
    # inventory and drops schema 27's Backslash action.
    def test_schema_27_moves_comma_period_and_keeps_custom_bindings(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            data=profiles.defaults()
            data['version']=27
            for p in data['profiles'].values():
                p['bindings'].pop('mission_previous');p['bindings'].pop('mission_next')
                p['bindings'].update(mission_browse='Backslash',original_strafe_left='Comma',original_strafe_right='Period',jump='Mouse4')
            path.write_text(json.dumps(data))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            for p in migrated['profiles'].values():
                b=p['bindings']
                self.assertEqual((b['mission_previous'],b['mission_next'],b['original_strafe_left'],b['original_strafe_right'],b['jump']),
                                 ('Comma','Period','Unbound','Unbound','Mouse4'))
                self.assertNotIn('mission_browse',b)
            self.assertTrue(any('version 101' in n for n in notes))


class LandingOptionTest(unittest.TestCase):
    # D08Z3: schema 31 adds the Modernized landing, modern by default;
    # Vanilla always keeps the original recovery.
    def test_schema_30_gains_modern_cli_and_env(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=30
            for p in old['profiles'].values():p['controls'].pop('landing')
            old['profiles']['modernized']['controls']['jump_walls']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            controls=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],controls['landing'],controls['jump_walls']),(101,'modern','original'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LANDING'],'modern')
                run.main(['--settings-file',str(path),'--no-session-log','--landing','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LANDING'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['landing'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--landing','modern','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LANDING'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['landing'],'modern')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--landing','soft'])

    def test_invalid_landing_value_resets_controls(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            bad=profiles.defaults();bad['profiles']['modernized']['controls']['landing']='soft'
            path.write_text(json.dumps(bad))
            loaded,_=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['landing'],'modern')

    def test_menu_edits_landing(self):
        answers=iter(['l','original','l','soft','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(edited['profiles']['modernized']['controls']['landing'],'original')
        self.assertIn('Landing: original',profiles.describe(edited))
        self.assertIn('Landing: modern',profiles.describe(profiles.defaults()))
        answers=iter(['l','original','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['landing'],'modern')


class DynamiteOptionTest(unittest.TestCase):
    # D08A12: schema 32 adds the Modernized dynamite behavior, modern by
    # default; Vanilla always lights the fuse on drawing.
    def test_schema_31_gains_modern_cli_and_env(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=31
            for p in old['profiles'].values():p['controls'].pop('dynamite')
            old['profiles']['modernized']['controls']['landing']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            controls=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],controls['dynamite'],controls['landing']),(101,'modern','original'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_DYNAMITE'],'modern')
                run.main(['--settings-file',str(path),'--no-session-log','--dynamite','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_DYNAMITE'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['dynamite'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--dynamite','modern','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_DYNAMITE'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['dynamite'],'modern')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--dynamite','safe'])

    def test_invalid_dynamite_value_resets_controls(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            bad=profiles.defaults();bad['profiles']['modernized']['controls']['dynamite']='safe'
            path.write_text(json.dumps(bad))
            loaded,_=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['dynamite'],'modern')

    def test_menu_edits_dynamite(self):
        answers=iter(['t','original','t','safe','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(edited['profiles']['modernized']['controls']['dynamite'],'original')
        self.assertIn('Dynamite: original',profiles.describe(edited))
        self.assertIn('Dynamite: modern',profiles.describe(profiles.defaults()))
        answers=iter(['t','original','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['dynamite'],'modern')


class SwimmingOptionTest(unittest.TestCase):
    # D08AB: schema 33 adds the Modernized swimming pace, modern (D08AA) by
    # default; Vanilla always keeps the original water speeds.
    def test_schema_32_gains_modern_cli_and_env(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=32
            for p in old['profiles'].values():p['controls'].pop('swimming')
            old['profiles']['modernized']['controls']['dynamite']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            controls=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],controls['swimming'],controls['dynamite']),(101,'modern','original'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SWIMMING'],'modern')
                run.main(['--settings-file',str(path),'--no-session-log','--swimming','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SWIMMING'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['swimming'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--swimming','modern','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SWIMMING'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['swimming'],'modern')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--swimming','fast'])

    def test_invalid_swimming_value_resets_controls(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            bad=profiles.defaults();bad['profiles']['modernized']['controls']['swimming']='fast'
            path.write_text(json.dumps(bad))
            loaded,_=profiles.load(path)
            self.assertEqual(loaded['profiles']['modernized']['controls']['swimming'],'modern')

    def test_menu_edits_swimming(self):
        answers=iter(['u','original','u','fast','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(edited['profiles']['modernized']['controls']['swimming'],'original')
        self.assertIn('Swimming: original',profiles.describe(edited))
        self.assertIn('Swimming: modern',profiles.describe(profiles.defaults()))
        answers=iter(['u','original','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['swimming'],'modern')


class LookKeysTest(unittest.TestCase):
    # D10C: schema 34 adds the Duke 3D look keys. A schema 33 profile gains
    # PageUp/PageDown/Home/End where free; a key the player already uses stays
    # theirs and the new action takes a free input instead.
    def test_schema_33_gains_look_keys(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=33
            for p in old['profiles'].values():
                for action in ('look_up','look_down','lock_look_up','lock_look_down'): p['bindings'].pop(action)
            old['profiles']['modernized']['bindings']['medkit']='Home'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            binds=migrated['profiles']['modernized']['bindings']
            self.assertEqual(migrated['version'],101)
            self.assertEqual((binds['look_up'],binds['look_down'],binds['lock_look_down'],binds['medkit']),('PageUp','PageDown','End','Home'))
            self.assertNotIn(binds['lock_look_up'],('Home','Unbound'))
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertIn('PageUp/PageDown look up/down while held',profiles.describe(migrated))
            self.assertIn(f",75,78,{pc_input.TOKENS[binds['lock_look_up']]},77,",pc_input.wire(binds))

    def test_bind_cli(self):
        bindings=pc_input.rebind(pc_input.DEFAULTS,['lock_look_up=Unbound','look_up=Home'])
        self.assertEqual((bindings['look_up'],bindings['lock_look_up']),('Home','Unbound'))


class WallBackflipOptionTest(unittest.TestCase):
    # D08K4: schema 39 adds the Modernized crouch, modern by default; --crouch
    # saves it; Vanilla launches always get original.
    def test_schema_38_gains_modern_crouch(self):
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/'profiles.json'
            old=profiles.defaults();old['version']=38
            for p in old['profiles'].values():p['controls'].pop('crouch')
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual((migrated['version'],migrated['profiles']['modernized']['controls']['crouch']),(101,'modern'))
            self.assertTrue(any('version 101' in n for n in notes))
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'crouch':'roll'})
        self.assertIn('C Crouch (Modernized)',''.join(self._menu_text()))

    def _menu_text(self):
        out=[]
        profiles.menu(profiles.defaults(),read=lambda _:'0',write=out.append)
        return out

    # D08Z5: schema 37 adds the Modernized wall backflip, modern by default;
    # Vanilla always keeps the original launch off steep slopes.
    def test_schema_36_gains_modern_cli_and_env(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=36
            for p in old['profiles'].values():p['controls'].pop('wall_backflip')
            old['profiles']['modernized']['controls']['swimming']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            controls=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],controls['wall_backflip'],controls['swimming']),(101,'modern','original'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WALL_BACKFLIP'],'modern')
                run.main(['--settings-file',str(path),'--no-session-log','--wall-backflip','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WALL_BACKFLIP'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['wall_backflip'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--wall-backflip','modern','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WALL_BACKFLIP'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['wall_backflip'],'modern')
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--wall-backflip','flip'])

    def test_menu_choice_and_vanilla(self):
        answers=iter(['p','original','5'])
        edited=profiles.menu(profiles.defaults(),read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(edited['profiles']['modernized']['controls']['wall_backflip'],'original')
        answers=iter(['p','original','5'])
        vanilla=profiles.menu({**profiles.defaults(),'active':'vanilla'},read=lambda _: next(answers),write=lambda *_: None)
        self.assertEqual(vanilla['profiles']['modernized']['controls']['wall_backflip'],'modern')
        with self.assertRaises(ValueError):
            controls={**profiles.DEFAULT_CONTROLS,'wall_backflip':'legacy'}
            profiles.validate_controls(controls)


class SecurityMonitorsOptionTest(unittest.TestCase):
    """D53: OPTIONS > GAMEPLAY > SECURITY MONITORS (schema 72)."""
    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=71
            for profile in old['profiles'].values():profile['controls'].pop('security_monitors')
            old['profiles']['modernized']['controls']['dynamic_lights']='off'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(migrated['profiles']['modernized']['controls']['security_monitors'],'duke3d')
            self.assertEqual(migrated['profiles']['modernized']['controls']['dynamic_lights'],'off')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SECURITY_MONITORS'],'duke3d')
                run.main(['--settings-file',str(path),'--no-session-log','--security-monitors','ttk'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SECURITY_MONITORS'],'ttk')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['security_monitors'],'ttk')
                run.main(['--settings-file',str(path),'--no-session-log','--security-monitors','duke3d','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SECURITY_MONITORS'],'ttk')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['security_monitors'],'duke3d')
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'security_monitors':'ttk'},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['security_monitors'],'ttk')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'security_monitors':'tv'})
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--security-monitors','tv'])

class ShadowEdgesOptionTest(unittest.TestCase):
    """D41F1: OPTIONS > DISPLAY > SHADOW EDGES (schema 73)."""
    def test_migration_cli_menu_file_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=72
            for profile in old['profiles'].values():profile['controls'].pop('shadow_edges')
            old['profiles']['modernized']['controls']['security_monitors']='ttk'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            self.assertEqual(migrated['version'],101)
            self.assertTrue(any('version 101' in n for n in notes))
            self.assertEqual(migrated['profiles']['modernized']['controls']['shadow_edges'],'smooth')
            self.assertEqual(migrated['profiles']['modernized']['controls']['security_monitors'],'ttk')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SHADOW_EDGES'],'smooth')
                run.main(['--settings-file',str(path),'--no-session-log','--shadow-edges','simple'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SHADOW_EDGES'],'simple')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['shadow_edges'],'simple')
                # D41R: LIVE SHADOWS OFF
                run.main(['--settings-file',str(path),'--no-session-log','--shadow-edges','off'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SHADOW_EDGES'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['shadow_edges'],'off')
                run.main(['--settings-file',str(path),'--no-session-log','--shadow-edges','off','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SHADOW_EDGES'],'simple')
                run.main(['--settings-file',str(path),'--no-session-log','--shadow-edges','smooth','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_SHADOW_EDGES'],'simple')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['shadow_edges'],'smooth')
            settings,_=profiles.load(path)
            side=profiles.menu_settings_path(path)
            side.write_text(json.dumps({'version':1,'active':'modernized','controls':{'shadow_edges':'simple'},'presentation':{}}))
            self.assertTrue(profiles.absorb_menu_settings(path,settings))
            self.assertEqual(settings['profiles']['modernized']['controls']['shadow_edges'],'simple')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'shadow_edges':'soft'})
            with self.assertRaises(SystemExit),patch('sys.stderr'):
                run.main(['--settings-file',str(path),'--no-session-log','--shadow-edges','soft'])


class ModelShadowsAndGlowsTest(unittest.TestCase):
    """D41S: OPTIONS > DISPLAY > MODEL SHADOWS and GLOWS (schema 75)."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=74
            for profile in old['profiles'].values():profile['controls'].pop('model_shadows');profile['controls'].pop('glows')
            old['profiles']['modernized']['controls']['shadow_edges']='off'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['model_shadows'],c['glows'],c['shadow_edges']),(101,'on','on','off'))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_MODEL_SHADOWS'],env['DNTTK_GLOWS']),('on','on'))
                run.main(['--settings-file',str(path),'--no-session-log','--model-shadows','off','--glows','off'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_MODEL_SHADOWS'],env['DNTTK_GLOWS']),('off','off'))
                c=profiles.load(path)[0]['profiles']['modernized']['controls']
                self.assertEqual((c['model_shadows'],c['glows'],c['graphics']),('off','off',migrated['profiles']['modernized']['controls']['graphics']))
                run.main(['--settings-file',str(path),'--no-session-log','--model-shadows','on','--vanilla'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_MODEL_SHADOWS'],env['DNTTK_GLOWS']),('off','off'))
                # D41S2: ROUND, the soft disc under each enemy.
                run.main(['--settings-file',str(path),'--no-session-log','--model-shadows','round'])
                env=launch.call_args.kwargs['env']
                self.assertEqual(env['DNTTK_MODEL_SHADOWS'],'round')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['model_shadows'],'round')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'glows':'bright'})
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'model_shadows':'square'})


class NightVisionLookTest(unittest.TestCase):
    """D08A44: OPTIONS > ADVANCED > ITEMS > NIGHT VISION LOOK (schema 77)."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=76
            for profile in old['profiles'].values():profile['controls'].pop('night_vision_look')
            old['profiles']['modernized']['controls']['night_vision']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['night_vision_look'],c['night_vision']),(101,'duke3d','original'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_NIGHT_VISION_LOOK'],'duke3d')
                run.main(['--settings-file',str(path),'--no-session-log','--night-vision-look','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_NIGHT_VISION_LOOK'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['night_vision_look'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--night-vision-look','duke3d','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_NIGHT_VISION_LOOK'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['night_vision_look'],'duke3d')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'night_vision_look':'green'})


class BreathRestoreTest(unittest.TestCase):
    """D08O6: OPTIONS > ADVANCED > BREATH RESTORE (schema 80)."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=79
            for profile in old['profiles'].values():profile['controls'].pop('breath_restore')
            old['profiles']['modernized']['controls']['swimming']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['breath_restore'],c['swimming']),(101,'instant','original'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_BREATH_RESTORE'],'instant')
                run.main(['--settings-file',str(path),'--no-session-log','--breath-restore','classic'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_BREATH_RESTORE'],'classic')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['breath_restore'],'classic')
                run.main(['--settings-file',str(path),'--no-session-log','--breath-restore','instant','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_BREATH_RESTORE'],'classic')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['breath_restore'],'instant')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'breath_restore':'gills'})

    def test_first_build_name_renamed_quietly(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults()
            c=old['profiles']['modernized']['controls'];c['underwater_breathing']=c.pop('breath_restore');c['underwater_breathing']='classic'
            path.write_text(json.dumps(old))
            loaded,notes=profiles.load(path)
            c=loaded['profiles']['modernized']['controls']
            self.assertEqual((loaded['version'],c['breath_restore'],'underwater_breathing' in c),(101,'classic',False))
            self.assertEqual(json.loads(path.read_text())['profiles']['modernized']['controls']['breath_restore'],'classic')



class IdleAndDukeTalkTest(unittest.TestCase):
    """D53B: OPTIONS > GAMEPLAY > IDLE ANIMATIONS and SOUND > DUKE TALK (schema 81)."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=80
            for profile in old['profiles'].values():
                profile['controls'].pop('idle_animations');profile['controls'].pop('duke_talk')
            old['profiles']['modernized']['controls']['breath_restore']='classic'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['idle_animations'],c['duke_talk'],c['breath_restore']),(101,'on','on','classic'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_IDLE_ANIMATIONS'],env['DNTTK_DUKE_TALK']),('on','on'))
                run.main(['--settings-file',str(path),'--no-session-log','--idle-animations','voice','--duke-talk','off'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_IDLE_ANIMATIONS'],env['DNTTK_DUKE_TALK']),('voice','off'))
                c=profiles.load(path)[0]['profiles']['modernized']['controls']
                self.assertEqual((c['idle_animations'],c['duke_talk']),('voice','off'))
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_IDLE_ANIMATIONS'],env['DNTTK_DUKE_TALK']),('on','on'))
            for bad in ({'idle_animations':'sometimes'},{'duke_talk':'loud'}):
                with self.assertRaises(ValueError):
                    profiles.validate_controls({**profiles.DEFAULT_CONTROLS,**bad})


class StreamerModeTest(unittest.TestCase):
    """D76: OPTIONS > SOUND > STREAMER MODE. A new key without a new schema."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            for version in (101,80):
                old=profiles.defaults();old['version']=version
                for profile in old['profiles'].values():profile['controls'].pop('streamer_mode')
                old['profiles']['modernized']['controls']['duke_talk']='off'
                path.write_text(json.dumps(old))
                c=profiles.load(path)[0]['profiles']['modernized']['controls']
                self.assertEqual((c['streamer_mode'],c['duke_talk']),('off','off'),version)
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_STREAMER_MODE'],'off')
                run.main(['--settings-file',str(path),'--no-session-log','--streamer-mode','on'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_STREAMER_MODE'],'on')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['streamer_mode'],'on')
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_STREAMER_MODE'],'off')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'streamer_mode':'loud'})


class FreezethrowerOptionTest(unittest.TestCase):
    """D77: OPTIONS > ADVANCED > COMBAT > FREEZETHROWER. A new key without a new schema."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            for version in (101,80):
                old=profiles.defaults();old['version']=version
                for profile in old['profiles'].values():profile['controls'].pop('freezethrower')
                old['profiles']['modernized']['controls']['weapon_feel']='modern'
                path.write_text(json.dumps(old))
                c=profiles.load(path)[0]['profiles']['modernized']['controls']
                self.assertEqual((c['freezethrower'],c['weapon_feel']),('duke3d','modern'),version)
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                env=lambda:launch.call_args.kwargs['env']['DNTTK_FREEZETHROWER']
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(env(),'duke3d')
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(env(),'original')
                run.main(['--settings-file',str(path),'--no-session-log','--freezethrower','original'])
                self.assertEqual(env(),'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['freezethrower'],'original')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'freezethrower':'warm'})


class LadderClimbingTest(unittest.TestCase):
    """D08J10: OPTIONS > ADVANCED > LADDER CLIMBING (schema 82)."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=81
            for profile in old['profiles'].values():profile['controls'].pop('ladder_climbing')
            old['profiles']['modernized']['controls']['duke_talk']='off'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['ladder_climbing'],c['duke_talk']),(101,'modern','off'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LADDER_CLIMBING'],'modern')
                run.main(['--settings-file',str(path),'--no-session-log','--ladder-climbing','classic'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LADDER_CLIMBING'],'classic')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['ladder_climbing'],'classic')
                run.main(['--settings-file',str(path),'--no-session-log','--ladder-climbing','modern','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LADDER_CLIMBING'],'classic')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['ladder_climbing'],'modern')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'ladder_climbing':'fast'})


class WeaponMotionTest(unittest.TestCase):
    """D36N: OPTIONS > CONTROLS > WEAPON MOTION (schema 84)."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=83
            for profile in old['profiles'].values():profile['controls'].pop('weapon_motion')
            old['profiles']['modernized']['controls']['hhg_look']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['weapon_motion'],c['hhg_look']),(101,'on','original'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_MOTION'],'on')
                run.main(['--settings-file',str(path),'--no-session-log','--weapon-motion','subtle'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_MOTION'],'subtle')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['weapon_motion'],'subtle')
                run.main(['--settings-file',str(path),'--no-session-log','--weapon-motion','on','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_MOTION'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['weapon_motion'],'on')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'weapon_motion':'strong'})


class WeaponSwitchTest(unittest.TestCase):
    """D63: OPTIONS > CONTROLS > WEAPON SWITCH (schema 85)."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=84
            for profile in old['profiles'].values():profile['controls'].pop('weapon_switch')
            old['profiles']['modernized']['controls']['weapon_motion']='subtle'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['weapon_switch'],c['weapon_motion']),(101,'modern','subtle'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_SWITCH'],'modern')
                run.main(['--settings-file',str(path),'--no-session-log','--weapon-switch','classic'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_SWITCH'],'classic')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['weapon_switch'],'classic')
                run.main(['--settings-file',str(path),'--no-session-log','--weapon-switch','modern','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_WEAPON_SWITCH'],'classic')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['weapon_switch'],'modern')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'weapon_switch':'instant'})


class PromptIconsTest(unittest.TestCase):
    """D19F / D19F1: OPTIONS > CONTROLS > PROMPT ICONS (schemas 86, 87)."""
    def test_schema_86_keyboard_becomes_automatic(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=86
            for profile in old['profiles'].values():profile['controls']['prompt_icons']='keyboard'
            path.write_text(json.dumps(old))
            migrated,_=profiles.load(path)
            self.assertEqual(migrated['profiles']['modernized']['controls']['prompt_icons'],'automatic')

    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=85
            for profile in old['profiles'].values():profile['controls'].pop('prompt_icons')
            old['profiles']['modernized']['controls']['weapon_switch']='classic'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['prompt_icons'],c['weapon_switch']),(101,'automatic','classic'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_PROMPT_ICONS'],'automatic')
                run.main(['--settings-file',str(path),'--no-session-log','--prompt-icons','xbox'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_PROMPT_ICONS'],'xbox')
                run.main(['--settings-file',str(path),'--no-session-log','--prompt-icons','playstation'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_PROMPT_ICONS'],'playstation')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['prompt_icons'],'playstation')
                run.main(['--settings-file',str(path),'--no-session-log','--prompt-icons','keyboard','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_PROMPT_ICONS'],'playstation')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['prompt_icons'],'keyboard')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'prompt_icons':'switch'})


class HolyHandGrenadeLookTest(unittest.TestCase):
    """D08A51: OPTIONS > ADVANCED > HOLY HAND GRENADE (schema 83)."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=82
            for profile in old['profiles'].values():profile['controls'].pop('hhg_look')
            old['profiles']['modernized']['controls']['ladder_climbing']='classic'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['hhg_look'],c['ladder_climbing']),(101,'accurate','classic'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_HHG_LOOK'],'accurate')
                run.main(['--settings-file',str(path),'--no-session-log','--hhg-look','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_HHG_LOOK'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['hhg_look'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--hhg-look','accurate','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_HHG_LOOK'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['hhg_look'],'accurate')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'hhg_look':'gold'})


class LaHorizonTest(unittest.TestCase):
    """D17CE2: OPTIONS > ADVANCED > GRAPHICS > LA HORIZON (schema 89)."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=88
            for profile in old['profiles'].values():profile['controls'].pop('la_horizon')
            old['profiles']['modernized']['controls']['hhg_look']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['la_horizon'],c['hhg_look']),(101,'skyline','original'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LA_HORIZON'],'skyline')
                run.main(['--settings-file',str(path),'--no-session-log','--la-horizon','original'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LA_HORIZON'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['la_horizon'],'original')
                run.main(['--settings-file',str(path),'--no-session-log','--la-horizon','skyline','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_LA_HORIZON'],'original')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['la_horizon'],'skyline')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'la_horizon':'mountains'})


class JetpackTwoSchemesTest(unittest.TestCase):
    """D08Q16: OPTIONS > GAMEPLAY > JETPACK is eduke32 or classic (schema 91)."""
    def test_v90_modern_becomes_eduke32_and_classic_is_kept(self):
        for saved,want in (('modern','eduke32'),('eduke32','eduke32'),('classic','classic')):
            with self.subTest(saved=saved),tempfile.TemporaryDirectory() as d:
                path=Path(d)/'profiles.json'
                old=profiles.defaults();old['version']=90
                for profile in old['profiles'].values():
                    profile['controls'].update(jetpack=saved,la_horizon='original')
                path.write_text(json.dumps(old))
                migrated,_=profiles.load(path)
                c=migrated['profiles']['modernized']['controls']
                self.assertEqual((migrated['version'],c['jetpack'],c['la_horizon']),(101,want,'original'))
                self.assertEqual(profiles.load(path),(migrated,[]))
        self.assertEqual(profiles.DEFAULT_CONTROLS['jetpack'],'eduke32')
        with self.assertRaises(ValueError):
            profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'jetpack':'modern'})


class MissionPickupsTest(unittest.TestCase):
    """D22H3A: OPTIONS > GAMEPLAY > MISSION PICKUPS (schema 90)."""
    def test_migration_cli_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=89
            for profile in old['profiles'].values():profile['controls'].pop('mission_pickups')
            old['profiles']['modernized']['controls']['la_horizon']='original'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            c=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],c['mission_pickups'],c['la_horizon']),(101,'on','original'))
            self.assertTrue(any('version 101' in n for n in notes))
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_MISSION_PICKUPS'],'on')
                run.main(['--settings-file',str(path),'--no-session-log','--mission-pickups','off'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_MISSION_PICKUPS'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['mission_pickups'],'off')
                run.main(['--settings-file',str(path),'--no-session-log','--mission-pickups','on','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_MISSION_PICKUPS'],'off')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['mission_pickups'],'on')
            # Schema 93 turns it on once; a later choice stays.
            old=profiles.defaults();old['version']=92;old['profiles']['modernized']['controls']['mission_pickups']='off'
            path.write_text(json.dumps(old))
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['mission_pickups'],'on')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'mission_pickups':'always'})


class AlwaysRunTest(unittest.TestCase):
    """D09G: OPTIONS > GAMEPLAY > ALWAYS RUN (schema 101)."""
    def test_migration_menu_env_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['always_run'],'on')   # a new player
            for version in (1,60,97,100):   # existing players, whatever their STICK RUN
                old=profiles.defaults();old['version']=version
                for profile in old['profiles'].values():
                    profile['controls'].pop('always_run')
                    if version==100:profile['controls'].update(controller_run='hold',mouse_sensitivity=0.31)
                path.write_text(json.dumps(old))
                migrated,notes=profiles.load(path)
                c=migrated['profiles']['modernized']['controls']
                self.assertEqual((migrated['version'],c['always_run']),(101,'on'),version)
                self.assertTrue(any('version 101' in n for n in notes))
                self.assertEqual(profiles.load(path),(migrated,[]))
            self.assertEqual((c['controller_run'],c['mouse_sensitivity']),('hold',0.31))
            # The menu's choice is kept, and no play style touches it.
            profiles.menu_settings_path(path).write_text(json.dumps(dict(version=1,active='modernized',controls=dict(always_run='off'),presentation={})))
            self.assertTrue(profiles.absorb_menu_settings(path,migrated))
            profiles.save(path,migrated)
            kept,notes=profiles.load(path)
            self.assertEqual((kept['profiles']['modernized']['controls']['always_run'],notes),('off',[]))
            self.assertNotIn('always_run',profiles.STYLE_KEYS)
            for style in profiles.PLAY_STYLE_MODES:
                self.assertEqual(profiles.apply_play_style(kept['profiles']['modernized']['controls'],style)['always_run'],'off')
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                for value,sent in (('off','0'),('on','1')):
                    kept['profiles']['modernized']['controls']['always_run']=value
                    profiles.save(path,kept)
                    run.main(['--settings-file',str(path),'--no-session-log'])
                    self.assertEqual(launch.call_args.kwargs['env']['DNTTK_ALWAYS_RUN'],sent)
            for bad in (True,None,'always'):
                with self.assertRaises(ValueError):
                    profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'always_run':bad})


class VsyncAndGraphicsTest(unittest.TestCase):
    """D23X VSYNC and D23P2 GRAPHICS (schema 74)."""
    def test_migration_keeps_old_choices_as_custom(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            old=profiles.defaults();old['version']=73
            for profile in old['profiles'].values():
                profile['controls'].pop('vsync');profile['controls'].pop('graphics')
            old['profiles']['modernized']['controls']['dynamic_lights']='off'
            path.write_text(json.dumps(old))
            migrated,notes=profiles.load(path)
            controls=migrated['profiles']['modernized']['controls']
            self.assertEqual((migrated['version'],controls['vsync'],controls['graphics'],controls['dynamic_lights']),(101,'on','custom','off'))
            self.assertEqual(profiles.defaults()['profiles']['modernized']['controls']['graphics'],'auto')

    def test_vsync_env_cli_and_vanilla(self):
        with tempfile.TemporaryDirectory() as d,patch.dict(os.environ,{},clear=False):
            os.environ.pop('PSX_VSYNC',None)
            path=Path(d)/'profiles.json'
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_VSYNC'],env['PSX_VSYNC']),('on','1'))
                for mode,swap in (('off','0'),('adaptive','-1'),('on','1')):
                    run.main(['--settings-file',str(path),'--no-session-log','--vsync',mode])
                    env=launch.call_args.kwargs['env']
                    self.assertEqual((env['DNTTK_VSYNC'],env['PSX_VSYNC']),(mode,swap))
                    self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['vsync'],mode)
                run.main(['--settings-file',str(path),'--no-session-log','--vsync','off'])
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                env=launch.call_args.kwargs['env']
                self.assertNotIn('PSX_VSYNC',env)
                self.assertEqual(env['DNTTK_VSYNC'],'on')
            with self.assertRaises(ValueError):
                profiles.validate_controls({**profiles.DEFAULT_CONTROLS,'vsync':'fast'})

    def test_grades_set_their_rows_at_launch(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            def flags(argv):return {argv[i]:argv[i+1] for i in range(len(argv)-1) if argv[i].startswith('--')}
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                for grade in profiles.GRAPHICS_GRADES:
                    run.main(['--settings-file',str(path),'--no-session-log','--graphics',grade])
                    env=launch.call_args.kwargs['env'];pres,ctrl=profiles.GRAPHICS_PRESETS[grade]
                    self.assertEqual(flags(launch.call_args.args[0])['--internal-scale'],str(pres['internal_scale']))
                    self.assertEqual((env['DNTTK_LIGHTS'],env['DNTTK_SHADOW_EDGES'],env['DNTTK_DRAW_DISTANCE'],env['DNTTK_GRAPHICS']),
                                     (ctrl['dynamic_lights'],ctrl['shadow_edges'],ctrl['draw_distance'],grade))
                    # D23AF8: no grade sets FRAME RATE; the default AUTO stays.
                    self.assertNotIn('frame_rate',ctrl)
                    self.assertEqual(env['DNTTK_FRAME_RATE'],'auto')
                # AUTO: the fake 6.5 ms probe is BALANCED; the setting itself stays auto.
                run.main(['--settings-file',str(path),'--no-session-log','--graphics','auto'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_GRAPHICS'],env['DNTTK_GRAPHICS_AUTO'],env['DNTTK_LIGHTS']),('auto','balanced','on'))
                self.assertEqual(flags(launch.call_args.args[0])['--internal-scale'],'2')
                # A row a grade sets, chosen by flag: CUSTOM, and it is used as given.
                run.main(['--settings-file',str(path),'--no-session-log','--lighting','original'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_GRAPHICS'],env['DNTTK_LIGHTS']),('custom','off'))
                run.main(['--settings-file',str(path),'--no-session-log','--graphics','simple'])
                run.main(['--settings-file',str(path),'--no-session-log','--internal-scale','4'])
                self.assertEqual(flags(launch.call_args.args[0])['--internal-scale'],'4')
                self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['graphics'],'custom')
                # Vanilla is never graded.
                run.main(['--settings-file',str(path),'--no-session-log','--graphics','ultra'])
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                env=launch.call_args.kwargs['env']
                self.assertEqual((env['DNTTK_LIGHTS'],env['DNTTK_GRAPHICS']),('off','custom'))
                self.assertEqual(flags(launch.call_args.args[0])['--internal-scale'],'1')

    def test_frame_rate_survives_grades(self):
        # D23AF8: FRAME RATE is the player's own row; a grade never changes it
        # and choosing it does not make GRAPHICS CUSTOM.
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                run.main(['--settings-file',str(path),'--no-session-log','--graphics','balanced','--frame-rate','144'])
                for grade in ('simple','ultra','auto','pretty'):
                    run.main(['--settings-file',str(path),'--no-session-log','--graphics',grade])
                    env=launch.call_args.kwargs['env']
                    self.assertEqual((env['DNTTK_FRAME_RATE'],env['DNTTK_GRAPHICS']),('144',grade))
                run.main(['--settings-file',str(path),'--no-session-log','--frame-rate','60'])
                controls=profiles.load(path)[0]['profiles']['modernized']['controls']
                self.assertEqual((controls['graphics'],controls['frame_rate']),('pretty','60'))
                run.main(['--settings-file',str(path),'--no-session-log','--vanilla'])
                self.assertEqual(launch.call_args.kwargs['env']['DNTTK_FRAME_RATE'],'original')

    def test_frame_rate_migration_78(self):
        # D23AF8: before schema 78 a non-CUSTOM profile's FRAME RATE was the
        # grade's (SIMPLE 60); it becomes AUTO. CUSTOM keeps the player's rate.
        # D23AG (schema 79): CUSTOM's 60 (the original look) is then ORIGINAL.
        for graphics,rate,expected in (('simple','60','auto'),('auto','60','auto'),('ultra','auto','auto'),
                                       ('custom','60','original'),('custom','144','144'),('balanced','auto','auto')):
            with tempfile.TemporaryDirectory() as d:
                path=Path(d)/'profiles.json'
                old=profiles.defaults();old['version']=77
                old['profiles']['modernized']['controls'].update(graphics=graphics,frame_rate=rate)
                old['profiles']['vanilla']['controls']['frame_rate']='60'
                path.write_text(json.dumps(old))
                migrated,notes=profiles.load(path)
                self.assertEqual(migrated['version'],101)
                self.assertEqual(migrated['profiles']['modernized']['controls']['frame_rate'],expected,(graphics,rate))
                self.assertEqual(migrated['profiles']['modernized']['controls']['graphics'],graphics)
                self.assertEqual(migrated['profiles']['vanilla']['controls']['frame_rate'],'original')
                self.assertEqual(any('no longer set FRAME RATE' in n for n in notes),rate!=expected and expected=='auto')

    def test_frame_rate_migration_79(self):
        # D23AG: a saved 60 was the original presentation (about 30 new
        # pictures a second); it is now ORIGINAL in both profiles, and 60
        # counts new pictures. Other rates are unchanged; a schema-79 60 stays.
        for rate,expected in (('60','original'),('120','120'),('auto','auto'),('30','30'),('display','display'),('unlimited','unlimited')):
            with tempfile.TemporaryDirectory() as d:
                path=Path(d)/'profiles.json'
                old=profiles.defaults();old['version']=78
                old['profiles']['modernized']['controls'].update(graphics='custom',frame_rate=rate)
                old['profiles']['vanilla']['controls']['frame_rate']='60'
                path.write_text(json.dumps(old))
                migrated,notes=profiles.load(path)
                self.assertEqual(migrated['version'],101)
                self.assertEqual(migrated['profiles']['modernized']['controls']['frame_rate'],expected,rate)
                self.assertEqual(migrated['profiles']['vanilla']['controls']['frame_rate'],'original')
                self.assertEqual(any('ORIGINAL 30' in n for n in notes),rate=='60')
                with patch.object(Path,'is_file',return_value=True),patch.object(run.subprocess,'call',return_value=0) as launch,patch.object(run,'ensure_movie_shard'):
                    run.main(['--settings-file',str(path),'--no-session-log'])
                    self.assertEqual(launch.call_args.kwargs['env']['DNTTK_FRAME_RATE'],expected)
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'profiles.json'
            new=profiles.defaults();new['profiles']['modernized']['controls'].update(graphics='custom',frame_rate='60')
            path.write_text(json.dumps(new))
            self.assertEqual(profiles.load(path)[0]['profiles']['modernized']['controls']['frame_rate'],'60')

    def test_menu_frame_rate_choices_match_the_launcher(self):
        # D23AG: the OPTIONS row offers exactly the launcher's values, the
        # original presentation named ORIGINAL 30.
        src=(Path(__file__).resolve().parents[2]/'src/ttk/game_menu.cpp').read_text()
        row=re.search(r'\{"FRAME RATE",Section::Controls,"frame_rate".*?\}\},0\}',src,re.S).group(0)
        choices=re.findall(r'\{"([^"]+)","([a-z0-9]+)","',row)
        self.assertEqual([v for _,v in choices],list(profiles.FRAME_RATES))
        self.assertIn(('ORIGINAL 30','original'),choices)

    def test_grade_rule(self):
        self.assertEqual([gpu_auto.grade_for(ms) for ms in (1.0,2.5,3.0,5.0,6.4,14.0,20.0)],
                         ['ultra','ultra','pretty','pretty','balanced','balanced','simple'])

    def test_menu_table_matches_the_presets(self):
        # game_menu.cpp's grade_rows must set what GRAPHICS_PRESETS launches.
        src=(Path(__file__).resolve().parents[2]/'src/ttk/game_menu.cpp').read_text()
        names=re.search(r'grade_names\[4\]=\{([^}]*)\}',src).group(1)
        self.assertEqual([n.strip().strip('"') for n in names.split(',')],list(profiles.GRAPHICS_GRADES))
        rows=dict((k,[v.strip().strip('"') for v in vals.split(',')]) for k,vals in
                  re.findall(r'\{"([a-z_]+)",\{([^}]*)\}\}',src[src.index('grade_rows[]'):src.index('bool grade_key')]))
        for i,grade in enumerate(profiles.GRAPHICS_GRADES):
            pres,ctrl=profiles.GRAPHICS_PRESETS[grade]
            for key,value in {**pres,**ctrl}.items():
                self.assertEqual(rows[key][i],str(value),(grade,key))
        # D23Y6: SIMPLE renders at 2x (1x looked very poor); the lightest other rows.
        self.assertEqual(profiles.GRAPHICS_PRESETS['simple'][0]['internal_scale'],2)
        self.assertEqual(rows['internal_scale'][0],'2')


class PadBindingsTest(unittest.TestCase):
    """D19AG: the gamepad's own bindings (schema 88, pad_input.py)."""
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / 'profiles.json'

    def test_defaults_are_the_d09_map(self):
        d = pad_input.DEFAULTS
        self.assertEqual((d['jump'], d['crouch'], d['interact'], d['holster'], d['fire'], d['grab']),
                         ('South', 'East', 'West', 'North', 'RTrigger', 'LTrigger'))
        self.assertEqual((d['weapon_previous'], d['weapon_next'], d['walk'], d['quick_kick'], d['camera_view']),
                         ('LShoulder', 'RShoulder', 'LStick', 'RStick', 'Back'))
        self.assertTrue(all(d[a] == 'Unbound' for a in pad_input.FIXED))
        self.assertEqual(len(pad_input.wire(d).split(',')), len(pc_input.DEFAULTS))

    def test_validation(self):
        bad = dict(pad_input.DEFAULTS, move_forward='South', jump='Unbound')
        with self.assertRaisesRegex(ValueError, 'stick'):
            pad_input.validate(bad)
        with self.assertRaisesRegex(ValueError, 'conflicts'):
            pad_input.validate(dict(pad_input.DEFAULTS, medkit='South'))
        with self.assertRaisesRegex(ValueError, 'unsupported'):
            pad_input.validate(dict(pad_input.DEFAULTS, medkit='Start'))

    def test_schema_87_gets_the_default_pad_map_and_88_keeps_a_custom_one(self):
        old = profiles.defaults()
        old['version'] = 87
        for p in old['profiles'].values():
            del p['pad_bindings']
        self.path.write_text(json.dumps(old))
        loaded, notes = profiles.load(self.path)
        self.assertEqual(loaded['version'], 101)
        self.assertEqual(loaded['profiles']['modernized']['pad_bindings'], pad_input.DEFAULTS)
        custom = dict(pad_input.DEFAULTS, jump='East', crouch='South', medkit='DUp', item_use='Unbound')
        loaded['profiles']['modernized']['pad_bindings'] = custom
        self.path.write_text(json.dumps(loaded))
        again, _ = profiles.load(self.path)
        self.assertEqual(again['profiles']['modernized']['pad_bindings'], custom)

    def test_menu_side_file_carries_pad_bindings(self):
        settings = profiles.defaults()
        pads = dict(pad_input.DEFAULTS, medkit='DUp', item_use='Unbound')
        profiles.menu_settings_path(self.path).write_text(json.dumps(dict(version=1, active='modernized',
            controls={}, presentation={}, bindings=pc_input.DEFAULTS, pad_bindings=pads)))
        self.assertTrue(profiles.absorb_menu_settings(self.path, settings))
        self.assertEqual(settings['profiles']['modernized']['pad_bindings']['medkit'], 'DUp')
