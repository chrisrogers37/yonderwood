"""Synthetic runner evidence. No game or package required."""

import hashlib
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import climate_crossing_proof as proof


def save(path, value):
    path.write_text(json.dumps(value))


def scene(key):
    state = dict(build='trial', map='Evening', climate=dict(revision='crossing-1'))
    if key == 'barn':
        state.update(valley_exposure=0, forecast=dict(precipitation=.85), storm_roof=.85,
                     storm_outside=0, storm_voices=1, inside=False)
    elif key == 'beacon':
        state.update(volume=0, storm_voices=0, inside=False, hud=False)
    elif key == 'served':
        state.update(two_bowls=True, inside=True, at_supper=True, soup='onion')
    else:
        remote = key == 'neighbor'
        place = 'fixture.neighbor' if remote else 'fixture.home'
        wet = remote or key == 'wet'
        channels = [1, .85, .16, 1.35] if wet else [.8, 0, .08, 1]
        second = 74520 if key == 'wet' else 146520 if key == 'tomorrow' else 60120
        state.update(settlement=dict(ok=True, place=place, second=second),
                     crossing=dict(weight=int(remote), a='rain' if key == 'wet' else 'overcast',
                                   b='rain', channels=channels, samples=2),
                     forecast=dict(zip(('cloud','precipitation','mist','wind'), channels)),
                     valley_exposure=1, storm_rain=channels[1], storm_wind=channels[3],
                     storm_voices=int(wet), rain_visible=wet)
    return state


class Proof(unittest.TestCase):
    def test_each_observation(self):
        with patch.object(proof, 'check_observation') as observe:
            for key, field, bad in (
                ('valley', 'valley_exposure', 0), ('neighbor', 'storm_voices', 2),
                ('returned', 'storm_rain', .85), ('tomorrow', 'settlement', scene('valley')['settlement']),
                ('restored', 'rain_visible', True), ('barn', 'storm_roof', 0),
                ('beacon', 'volume', .76), ('served', 'soup', 'none'),
            ):
                with self.subTest(key=key):
                    good = scene(key)
                    proof.check_scene(key, good, b'catalog')
                    self.assertEqual(observe.call_args.args[0], b'catalog')
                    with self.assertRaises(AssertionError):
                        proof.check_scene(key, {**good, field: bad}, b'catalog')

    def test_shared_and_third(self):
        with patch.object(proof, 'check_observation'):
            shared = scene('valley')
            shared['settlement']['place'] = 'fixture.neighbor'
            shared['climate']['revision'] = 'crossing-shared-1'
            shared['crossing'].update(weight=1, samples=1, b='overcast')
            proof.check_scene('neighbor', shared, b'catalog')
            shared['crossing']['samples'] = 2
            with self.assertRaises(AssertionError):
                proof.check_scene('neighbor', shared, b'catalog')
            third = scene('neighbor')
            third['climate']['revision'] = 'crossing-heath-1'
            third['crossing'].update(b='mist', channels=[.55, 0, .8, .55])
            third.update(forecast=dict(cloud=.55, precipitation=0, mist=.8, wind=.55), storm_wind=.55,
                         storm_rain=0, rain_visible=False, storm_voices=0)
            proof.check_scene('neighbor', third, b'catalog')
            third['crossing']['b'] = 'rain'
            with self.assertRaises(AssertionError):
                proof.check_scene('neighbor', third, b'catalog')

    def test_gallery(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(proof, 'check_observation'), \
                patch.object(proof, 'verify_walk', return_value=({}, b'{"seed":61226}', b'catalog')):
            root = Path(tmp).resolve()
            folder = root/'Evidence/trial'
            folder.mkdir(parents=True)
            package = root/'Builds/trial/Mac'
            save(folder/'package.json', dict(sha256='package'))
            report = folder/'report.json'
            checks = []
            for case, keys in {**proof.SHOTS, 'climate_walk': ()}.items():
                run = folder/(case+'-123')
                run.mkdir()
                (run/'walk.txt').write_text(''.join(f'shot {key}\n' for key in keys))
                frames = []
                for key in keys:
                    data = b'\x89PNG\r\n\x1a\n'+bytes(8)+struct.pack('>II', 1280, 720)+bytes(5000)+key.encode()
                    (run/(key+'.png')).write_bytes(data)
                    frames.append(dict(file=key+'.png', size=[1280, 720], digest=hashlib.sha256(data).hexdigest()))
                    save(run/(key+'.json'), scene(key))
                checks.append(dict(id=case, result='pass', script=str(run/'walk.txt'),
                                   observed={k:str(run/(k+'.json')) for k in keys},
                                   screenshots=[str(run/f['file']) for f in frames]))
                save(run/'result.json', dict(result='pass', case=run.name, script=str(run/'walk.txt'),
                                             frames=frames, app=str(package/'Yonderwood.app'), build_id='trial'))
            save(report, dict(build_id='trial', seed=61226, checks=checks, result='pass',
                              artifact=dict(package_path=str(package), sha256='package')))
            self.assertEqual(len(proof.gallery(report)), 9)
            run = folder/'climate_crossing-123'
            for name, field, value in [('result', 'case', 'quiet-123'), ('neighbor', 'build', 'old'),
                                       ('result', 'build_id', 'other'), ('valley', 'map', 'Other')]:
                path = run/(name+'.json')
                original = path.read_bytes()
                save(path, {**json.loads(original), field:value})
                with self.assertRaises(AssertionError):
                    proof.gallery(report)
                path.write_bytes(original)
            (run/'neighbor.png').write_bytes((run/'valley.png').read_bytes())
            with self.assertRaisesRegex(AssertionError, 'changed image'):
                proof.gallery(report)

    def test_compare(self):
        catalog = dict(revision='crossing-1', profiles=[dict(id='climate.valley',
                       events={k:{} for k in ('clear', 'overcast', 'rain', 'mist')})],
                       regions=[dict(id='weather.neighbor', profile='climate.rain')])
        source = json.dumps(catalog).encode()
        after = json.dumps(proof.variant(catalog, 'third')).encode()
        base = ({'file':'abc'}, b'farm', source)
        for other in [({'file':'abc'}, b'farm', after), ({}, b'farm', after),
                      ({'file':'abc'}, b'edited', after), base]:
            with patch.object(proof, 'verify_walk', side_effect=[base, other]):
                paths = Path('before/walk'), Path('after/walk')
                if other[:2] == base[:2] and other[2] == after:
                    proof.compare(*paths)
                else:
                    with self.assertRaises(AssertionError):
                        proof.compare(*paths)


if __name__ == '__main__':
    unittest.main()
