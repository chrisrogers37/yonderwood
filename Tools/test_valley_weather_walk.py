"""Synthetic inputs for the packaged rehearsal validators. No game or captures."""
import hashlib
import json
from pathlib import Path
import runpy
from tempfile import TemporaryDirectory
import unittest

from playtest import receipt
from valley_weather_walk import check_returns, valley_weather_motion, valley_weather_views


def observations(walk):
    frames = [dict(file=step.split()[1]+'.png', size=(1920, 1080), digest=step)
              for step in walk.steps if step.startswith('shot ')]
    states = {}
    for name, props in walk.expected.items():
        s = {key: value[0] if isinstance(value, tuple) else value for key, value in props.items()}
        if name != 'restart':
            s.update(sky_veil=.1 + .3*s['valley_cloud'] + .3*s['valley_mist'],
                     sun_power=5-s['valley_cloud'], fog_density=.03+.07*s['valley_mist'],
                     rain_clipped=12 if s['rain_visible'] else 0)
        s.update(blocked=0, rain_eye_error=0., frames=14, p95_ms=22., weather_ms=.45, sky_sample=3,
                 sky_refreshes=11 if name in ('tomorrow', 'boundary') else 10)
        if name != 'restart':
            s['clock_seconds'] = s['rain_motion'] = {
                'open': 1., 'falling': 1.8, 'resumed': 2.6, 'barn': 5., 'barn_later': 5.8
            }.get(name, 2.)
        s['forecast'] = dict(period=s.pop('valley_period'), cloud=s.pop('valley_cloud', .8),
                             precipitation=s.pop('valley_rain', 0.), mist=s.pop('valley_mist', .08))
        states[name] = s
    return states, {'frames': frames, 'checks': []}


class ValleyWeather(unittest.TestCase):
    def test_commands_are_monotone_and_registered(self):
        for walk in (valley_weather_views(), valley_weather_motion()):
            times = [int(line.split()[1]) for line in walk.steps if line.startswith('world_second ')]
            self.assertTrue(times)
            start = 42*3600 if 'today' in walk.expected else 60120
            for a, b in zip([start]+times, times):
                self.assertLessEqual(b-a, 3600)
            self.assertEqual(times, sorted(set(times)))
            self.assertIn('world_second 176400', walk.steps)
            self.assertEqual([line.split()[1] for line in walk.steps
                              if line.startswith(('shot ', 'record '))], list(walk.expected))
            states, report = observations(walk)
            walk.validate(states, report)
            self.assertIn('p95_ms', next(iter(report['valley'].values())))

    def test_first_tick_and_real_wait_inputs(self):
        steps = valley_weather_motion().steps
        self.assertEqual(steps[steps.index('fixture -328 -2984')+1], 'shot doorway')
        self.assertEqual(steps[:steps.index('record tomorrow')].count('down Enter'), 2)
        self.assertNotIn('down Escape', steps[steps.index('record today'):steps.index('record tomorrow')])
        self.assertTrue(any(line.startswith('go 740 -1210 ') for line in steps))

    def reject_changes(self, walk, changes):
        for name, field, wrong in changes:
            with self.subTest(name=name, field=field):
                states, report = observations(walk)
                if field in ('period', 'cloud', 'mist'):
                    states[name]['forecast'][field] = wrong
                else:
                    states[name][field] = wrong
                with self.assertRaises(AssertionError):
                    walk.validate(states, report)

    def test_wrong_weather_or_camera_fails(self):
        self.reject_changes(valley_weather_views(), (
            ('boundary', 'period', 5), ('boundary', 'sky_veil', .38),
            ('halfway', 'cloud', .8), ('settled', 'sky_veil', .285),
            ('mist', 'fog_density', .03), ('rain', 'sun_power', 5.),
            ('rain', 'heading', 172.), ('overcast', 'preview', -1),
            ('boundary', 'sky_refreshes', 10), ('lake', 'lake_mist', False),
            ('gate', 'mist', 0.), ('bowls', 'inside', False)))

    def test_stale_or_missing_effects_fail(self):
        self.reject_changes(valley_weather_motion(), (
            ('tomorrow', 'clock_seconds', 2.1), ('tomorrow', 'sky_refreshes', 10),
            ('tomorrow', 'fog_density', .04), ('held', 'rain_motion', 2.1),
            ('resumed', 'rain_motion', 2.), ('falling', 'rain_motion', 1.),
            ('doorway', 'rain_eye_error', 322.), ('eave', 'rain_motion', 1.98),
            ('approach', 'rain_motion', 1.94), ('mill', 'rain_eye_error', 4.),
            ('doorway', 'valley_exposure', 1), ('eave', 'rain_visible', False),
            ('mill', 'rain_clipped', 0), ('barn', 'inside', True),
            ('barn_later', 'rain_motion', 5.), ('returned', 'rain_far', 0),
            ('restart', 'rain_visible', True)))

    def test_measurements_must_be_usable(self):
        self.reject_changes(valley_weather_motion(), (
            ('barn', 'rain_near', 513), ('barn', 'rain_far', 193),
            ('barn', 'rain_clipped', 703), ('barn', 'rain_meshes', 2),
            ('open', 'frames', 0), ('open', 'p95_ms', float('nan')),
            ('falling', 'weather_ms', -1.), ('returned', 'weather_ms', float('inf'))))

    def test_weather_when_detail_returns(self):
        def endpoint(side, sky, rain):
            return dict(settlement=dict(bend=dict(home=4 if side=='home' else 0,
                                                  neighbor=4 if side=='neighbor' else 0),
                                        second=111600),
                        forecast=dict(period=7, precipitation=rain), climate=dict(region=side),
                        sky_period=7, sky_region=side, sky_refreshes=sky, rain_meshes=1,
                        valley_exposure=1, rain_visible=bool(rain), rain_motion=1.,
                        clock_seconds=1., rain_eye_error=0.)
        visits = dict(saved=endpoint('neighbor', 1, 0.), changed=endpoint('neighbor', 2, .8),
                      restored=endpoint('neighbor', 3, 0.), depart=endpoint('neighbor', 4, .8),
                      home_01=endpoint('home', 8, 0.),
                      neighbor_01=endpoint('neighbor', 12, .8))
        self.assertEqual(check_returns(visits.get, 1), 2)
        for label in ('saved', 'changed', 'restored'):
            stale = {**visits, label: dict(visits[label], sky_period=4)}
            with self.assertRaisesRegex(AssertionError, label+' stale weather binding'):
                check_returns(stale.get, 1)
        for key, value in (('sky_region','home'),('sky_period',6),('rain_visible',False),
                           ('rain_meshes',2),('rain_eye_error',30.),('sky_refreshes',8)):
            wrong = dict(visits, neighbor_01={**visits['neighbor_01'], key:value})
            with self.subTest(field=key), self.assertRaises(AssertionError):
                check_returns(wrong.get, 1)

    def test_resume_rechecks_frames_and_refreshes_metrics(self):
        runner = runpy.run_path(str(Path(__file__).with_name('game')))
        version = runner['version']()
        for factory in (valley_weather_views, valley_weather_motion):
            name = factory.__name__
            walk = factory()
            states, report = observations(walk)
            with TemporaryDirectory() as tmp:
                root = Path(tmp)
                run = root/(name+'-trial')
                app = root/'Yonderwood.app'
                run.mkdir()
                (run/'walk.txt').write_text(walk.text().strip()+'\nwait 0.2\nexit\n')
                (run/'game.log').touch()
                for label, state in states.items():
                    state.update(build=version, map='Evening')
                    (run/(label+'.json')).write_text(json.dumps(state))
                for frame in report['frames']:
                    payload = frame['file'].encode()
                    (run/frame['file']).write_bytes(payload)
                    frame['digest'] = hashlib.sha256(payload).hexdigest()
                report.update(result='pass', app=str(app), build_id=version, valley={},
                              script=str(run/'walk.txt'), case=run.name, checks=list(walk.expected))
                (run/'result.json').write_text(json.dumps(report))
                proof = receipt(run, name, walk, 'package')
                (run/'.verified.json').write_text(json.dumps(proof))
                checked = runner['previous'](root, app, name, 'package')
                self.assertTrue(checked['valley'])
                (run/report['frames'][0]['file']).write_bytes(b'changed')
                self.assertIsNone(runner['previous'](root, app, name, 'package'))

    def test_static_pair_fails(self):
        walk = valley_weather_motion()
        states, report = observations(walk)
        report['frames'][1]['digest'] = report['frames'][0]['digest']
        with self.assertRaisesRegex(AssertionError, 'Repeated weather frame'):
            walk.validate(states, report)


if __name__ == '__main__':
    unittest.main()
