"""Check the packaged crossing gallery or compare two staged catalogs."""

import argparse
import hashlib
import json
from math import isclose
from pathlib import Path
import struct

from climate_crossing_data import variant
from climate_proof import check_observation, decode, verify_walk
from probe import check

SHOTS = {
    'climate_crossing': ('valley', 'neighbor', 'returned', 'tomorrow', 'wet', 'restored'),
    'valley_weather_motion': ('barn',),
    'quiet': ('beacon',),
    'shared_supper': ('served',),
}
# Fixed observations for seed 61226. At 60120 the draws are 5053 and 8012.
PRESETS = {
    'crossing-1': ('rain', (1, .85, .16, 1.35), 2),
    'crossing-heath-1': ('mist', (.55, 0, .8, .55), 2),
    'crossing-shared-1': ('overcast', (.8, 0, .08, 1), 1),
}


def compare(before, after):
    files, farm, source = verify_walk(before)
    other_files, other_farm, other = verify_walk(after)
    check(before.resolve().parent != after.resolve().parent, 'Expected distinct builds')
    check(files == other_files and farm == other_farm, 'Unrelated package inputs changed')
    catalog = decode(source)
    expected = variant(catalog, 'third')
    check(catalog['revision'] == 'crossing-1' and
          json.dumps(expected, sort_keys=True) == json.dumps(decode(other), sort_keys=True),
          'Expected only the heath change')


def exact(values, expected, label):
    check(len(values) == len(expected) and all(
        type(x) in (int, float) and isclose(x, y, abs_tol=1e-5)
        for x, y in zip(values, expected)), f'{label} expected {expected}, got {values}')


def check_scene(key, state, source):
    place = 'valley.farm'
    if key in SHOTS['climate_crossing']:
        neighbor = key == 'neighbor'
        place = 'fixture.neighbor' if neighbor else 'fixture.home'
        trial, crossing = state['settlement'], state['crossing']
        second = 74520 if key == 'wet' else 146520 if key == 'tomorrow' else 60120
        check(trial['ok'] is True and trial['place'] == place and trial['second'] == second,
              f'{key} wrong trial endpoint')
        b, remote, count = PRESETS[state['climate']['revision']]
        if key == 'tomorrow' and b == 'mist':
            # Draw 4060, in the heath rain bin (3500..5999).
            b = 'rain'
        a, channels = 'overcast', remote if neighbor else (.8, 0, .08, 1)
        if key == 'wet':
            # 7693 at home. 3369 in a separate region is overcast on heath.
            a, channels = 'rain', (1, .85, .16, 1.35)
            b = 'overcast' if b == 'mist' else 'rain'
        check((crossing['a'], crossing['b']) == (a, b), f'{key} changed forecast')
        exact([crossing['weight'], crossing['samples']], [int(neighbor), count], key)
        exact(crossing['channels'], channels, key)
        exact([state['forecast'][k] for k in ('cloud', 'precipitation', 'mist', 'wind')], channels, key)
        exact([state['storm_wind']], [channels[3]], key)
        rain = channels[1]
        exact([state['valley_exposure'], state['storm_rain'], state['storm_voices']],
              [1, rain, int(rain > 0)], key)
        check(state['rain_visible'] is bool(rain), f'{key} stale precipitation')
    else:
        check('settlement' not in state and 'crossing' not in state, f'{key} trial leaked')
        if key == 'barn':
            exact([state['valley_exposure'], state['forecast']['precipitation'],
                   state['storm_roof'], state['storm_outside'], state['storm_voices']],
                  [0, .85, .85, 0, 1], key)
            check(state['inside'] is False, 'Barn changed gameplay indoors')
        elif key == 'beacon':
            exact([state['volume'], state['storm_voices']], [0, 0], key)
            check(state['hud'] is False and state['inside'] is False, 'Expected quiet farm')
        elif key == 'served':
            check(state['inside'] is True and state['at_supper'] is True and
                  state['two_bowls'] is True and state['soup'] == 'onion', 'Supper changed')
    check_observation(source, place, state['climate'])


def run_path(report, folder, case):
    entry, = (item for item in report['checks'] if item['id'] == case)
    run = Path(entry['script']).parent
    check(entry['result'] == 'pass' and run.parent == folder and run.name.startswith(case+'-')
          and not run.is_symlink() and entry['script'] == str(run/'walk.txt'), f'Wrong {case} run')
    return entry, run


def gallery(path):
    folder = path.resolve().parent
    report = decode(path.read_bytes())
    stamp = decode((folder/'package.json').read_bytes())
    package = folder.parent.parent/'Builds'/folder.name/'Mac'
    check(report['result'] == 'pass' and report['build_id'] == folder.name and
          report['seed'] == 61226 and report['artifact']['package_path'] == str(package) and
          report['artifact']['sha256'] == stamp['sha256'], 'Wrong package or failed report')
    _, walk = run_path(report, folder, 'climate_walk')
    _, farm, source = verify_walk(walk)
    check(decode(farm)['seed'] == report['seed'], 'Wrong staged seed')
    pairs = {}
    for case, labels in SHOTS.items():
        entry, run = run_path(report, folder, case)
        result = decode((run/'result.json').read_bytes())
        check(result['result'] == 'pass' and result['build_id'] == folder.name and
              result['case'] == run.name and result['script'] == entry['script'] and
              result['app'] == str(package/'Yonderwood.app'), f'Wrong {case} result')
        script = (run/'walk.txt').read_text().splitlines()
        shots = [line[5:] for line in script if line.startswith('shot ')]
        check([f['file'] for f in result['frames']] == [key+'.png' for key in shots]
              and [shot for shot in shots if shot in labels] == list(labels),
              f'Wrong {case} capture sequence')
        for key in labels:
            image, state = run/(key+'.png'), run/(key+'.json')
            frame = result['frames'][shots.index(key)]
            check(not image.is_symlink() and not state.is_symlink() and
                  entry['observed'][key] == str(state) and entry['screenshots'].count(str(image)) == 1,
                  f'{key} mismatched pair')
            data = image.read_bytes()
            digest = hashlib.sha256(data).hexdigest()
            check(len(data) > 5000 and data.startswith(b'\x89PNG\r\n\x1a\n') and
                  list(struct.unpack('>II', data[16:24])) == frame['size'] and
                  digest == frame['digest'], f'{key} changed image')
            raw = state.read_bytes()
            observed = decode(raw)
            check(observed['build'] == folder.name and 'Evening' in observed['map'],
                  f'{key} wrong build or map')
            check_scene(key, observed, source)
            pairs[key] = dict(file=str(image), sha256=digest, state_sha256=hashlib.sha256(raw).hexdigest())
    check(pairs['valley']['sha256'] != pairs['neighbor']['sha256'], 'Repeated viewpoint')
    return pairs


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('path', type=Path, help='report.json, or first climate_walk run with --compare')
    parser.add_argument('--compare', type=Path, help='second climate_walk run')
    args = parser.parse_args()
    if args.compare:
        compare(args.path, args.compare)
        print('Verified third profile and unchanged remaining package inputs')
    else:
        print(json.dumps(gallery(args.path), indent=2))
