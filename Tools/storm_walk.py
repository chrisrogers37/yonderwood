"""Rehearsal-only fixtures for the valley-1 sampler. No weather overrides.

Use probe.run(app, directory, walk.text(), walk.validate) with storm_walk(),
storm_mix(True) and storm_mix(False). Run storm_sync(hz) in separate fixed
30/60 Hz packages of the same build, then compare_rates. Use fixed=False
for storm_cost in an idle timing slot. Keep raw evidence in separate folders.
"""
import hashlib
import json
import math
from pathlib import Path

from homestead_walks import approach_hatch, climb_to_window
from probe import check
from world_reacts_walk import LOFT_OPEN, LOFT_SHUT, MOVING

WET, DRY = 320400, 234000
BRIDGE = (-5344, -1016)
MILL = (-3970, 900)
YARD = (152, -1210)
# The input driver releases W within 10 cm. Standing eyes are 171 cm above the loft.
LOFT_VIEW = dict(inside=True, climbing=False, eye_x=(-92, -72), eye_y=(-2660, -2640),
                 eye_z=(514, 516), bearing=90., pitch=-16.)
SYNC = ('onset', 'middle', 'rain', 'late')
OFF = dict(place_voices=0, place_queued_bytes=0, wheel_gain=0, bend_gain=0)
LIVE = dict(storm_voices=1, storm_playing=1, storm_rain=.85)
DRY_AIR = dict(storm_voices=0, storm_playing=0, storm_rain=0., storm_impacts=0)


def _bounds(name, s):
    for owner, maximum, capacity in (('storm', 1, 7680), ('place', 2, 23040)):
        voices, starts, stops, queued = (s[owner + '_' + field] for field in
                                         ('voices', 'starts', 'stops', 'queued_bytes'))
        check(all(type(n) in (int, float) and math.isfinite(n) and n >= 0 and int(n) == n
                  for n in (voices, starts, stops, queued))
              and starts - stops == voices <= maximum and queued <= capacity*voices//maximum,
              f'{name} unbalanced or unbounded {owner} audio')
    check(s['storm_playing'] in (0, 1) and s['storm_playing'] <= s['storm_voices']
          and (s['storm_gain'] > 0) == bool(s['storm_playing']), name + ' invalid playback')
    check(s['storm_impacts'] in range(129), name + ' impact count')
    check(s['storm_sections'] in (0, 1) and s['storm_visible'] == (s['storm_impacts'] > 0)
          and (not s['storm_visible'] or s['storm_sections'] == 1), name + ' ripple lifetime')
    check(abs(s['storm_wind'] - s['forecast']['wind']) < .0001, name + ' inconsistent wind')
    check(abs(s['storm_rain'] - s['forecast']['precipitation']) < .0001, name + ' inconsistent rain')


def verify_storm_audio(samples, local_rain=None):
    """A trial can commit dawn or restore and record before the next tick."""
    for name, state in samples.items():
        rain = state['forecast']['precipitation'] if local_rain is None else local_rain[name]
        check(abs(state['storm_rain'] - rain) < .0001, name + ' stale rain')
        if not rain or not state['volume']:
            check(state['storm_voices'] == state['storm_playing'] == state['storm_queued_bytes'] == 0,
                  name + ' stale rain voice')
            if not rain:
                check(state['storm_outside'] == state['storm_roof'] == 0, name + ' stale rain mix')
        elif state['menu'] < 0:
            check(state['storm_voices'] == state['storm_playing'] == 1, name + ' missing rain voice')


def _captures(report, names):
    shots = {f['file']: f for f in report['frames']}
    digests = set()
    for name in names:
        frame = shots[name + '.png']
        check(min(frame['size']) >= 720 and len(frame['digest']) == 64, name + ' bad image')
        digests.add(frame['digest'])
    check(len(digests) == len(names), 'Repeated storm frame')


def _walk(extra=None):
    from scenarios import Walk

    class StormWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for label in self.expected:
                _bounds(label, states[label])
            _captures(report, [line.split()[1] for line in self.steps if line.startswith('shot ')])
            if extra:
                extra(states, report)

    return StormWalk()


def _freeze(w, wet=True):
    # Wait until 16:00 twice (overcast) or three times (clear into rain).
    # world_second accepts only forward moves of at most one game hour.
    w.option(2, 'Left', 4).option(4, 'Left', 2).option(4, 'Enter', 3 if wet else 2)
    return w.option(3, 'Left', 12).close()


def _return(w):
    approach_hatch(w).key().wait(2.85)
    return w.go(-316, -2984).go(-530, -2984).go(-650, -2984).look(179, -4)


def _loft_response(name, s):
    # At W0 (yaw 180), local across and inward oppose world X and Y.
    # Check both rendered hems and direct rain against the measured hinge.
    travel = s['loft_left']/90
    opening = travel**2 * (3 - 2*travel)
    lift = opening * (.12 + .88*s['gust'])
    mean = 12 - .15*s['storm_bend_y']
    offset = .05*s['storm_bend_x']
    expected = dict(loft_right=s['loft_left'], linen_rod=0.,
                    linen_left=lift*(mean + offset), linen_right=lift*(mean - offset),
                    storm_roof=s['storm_rain'], storm_outside=.68*s['storm_rain']*opening)
    for key, value in expected.items():
        check(abs(s[key] - value) < .003, f'{name}.{key} expected {value}, got {s[key]}')


def _motion(states, labels):
    for a, b in zip(labels, labels[1:]):
        for key in ('storm_travel', 'storm_trail'):
            check(states[b][key] >= states[a][key], b + ' reversed ' + key)
        for key in ('depth', 'fill_level', 'water', 'storm_water_z'):
            check(states[a][key] == states[b][key], b + ' changed ' + key)


def _route(states, report):
    _motion(states, ('before', 'middle', 'trees'))
    for name in ('open', 'half', 'closed'):
        _loft_response(name, states[name])
    for key in ('clock_seconds', 'loft_left', 'loft_right', 'linen_left', 'linen_right',
                'storm_outside', 'storm_roof', 'storm_travel', 'storm_trail',
                'storm_bend_x', 'storm_bend_y', 'storm_starts', 'storm_impacts', 'storm_writes'):
        check(states['paused'][key] == states['held'][key], key + ' moved in pause')
    check(states['paused']['storm_playing'] == states['held']['storm_playing'] == 0,
          'Rain playing in pause')
    check(states['open']['storm_outside'] > states['half']['storm_outside'] >
          states['closed']['storm_outside'] == 0, 'Missing opening contrast')
    check(states['open']['linen_left'] != 0 and states['closed']['linen_left'] == 0,
          'Loft linen ignored shutter')
    check(states['middle']['storm_starts'] == states['outside']['storm_starts'],
          'Weather bed restarted at a boundary')
    for label in ('barn', 'paddock'):
        check(states[label]['ripple_0_attached'] and states[label]['ripple_1_attached'],
              label + ' detached water surface')
        for key in ('x', 'y'):
            check(abs(states[label]['ripple_0_'+key] -
                      (1.-.55*states[label]['storm_rain'])*states[label]['ripple_1_'+key]) < .003,
                  label + ' wrong shelter response')
        for index in (0, 1):
            check(abs(states[label][f'ripple_{index}_z']-1.22) < .003, label + ' moved water')
    check(states['retired']['storm_writes'] == states['held_away']['storm_writes'],
          'Culled surface still updated')
    for i in range(3):
        check(states[f'away_{i}']['place_voices'] == states[f'away_{i}']['storm_impacts'] == 0,
              'Retired detail still active')
        check(states[f'back_{i}']['place_starts'] == states['outside']['place_starts'] + i + 1,
              'Missing or repeated wheel start')


def storm_walk():
    """Matched views and state captures. Fixtures supplement the ordinary route."""
    w = _freeze(_walk(_route).wait(.8).key('H')).at(-8398, -620).look(-14, 3)
    for name, second, rain in (('before', 316800, 0.), ('middle', 317400, .425),
                               ('trees', WET, .85)):
        w.do('world_second', second).wait(.8).shot(name, storm_rain=rain, seed=61226,
                                                   clock=second/3600, rate=0)
    # Use actual movement on both sides of the bridge, up the ladder
    # and out through the same doorway. Only the later stress tests jump.
    from scenarios import MILL_PATH, STEP, VILLAGE_ROAD, path
    path(w, VILLAGE_ROAD[2::-1]).go(*BRIDGE).look(50, -25).wait(.7)
    w.shot('bridge', storm_sheltered=(1, 361), storm_impacts=(1, 128), **LIVE)
    path(w, MILL_PATH[:-1]).look(67, 5).wait(1).shot('mill', wheel_gain=(1e-7, 1), **LIVE)
    path(w, MILL_PATH[2::-1]).go(-4800, -1016).go(-3594, -766).route('home').go(*STEP)
    w.enter().look(27, -10).wait(.6).shot('cottage', inside=True, storm_roof=.85, **LIVE)
    climb_to_window(w.go(-338, -2765)).wait(.8)
    w.shot('open', shutter_starts=0, storm_roof=.85, **LOFT_VIEW, **LOFT_OPEN, **LIVE)
    w.key().wait(.28).shot('half', shutter_starts=1, **LOFT_VIEW, **MOVING, **LIVE)
    w.key('Escape').mark('paused', menu=0, storm_playing=0, storm_voices=1)
    w.wait(1.4).mark('held', menu=0, storm_playing=0, storm_voices=1)
    w.key('Escape').wait(1).shot('closed', shutter_starts=1, storm_roof=.85, **LOFT_VIEW, **LOFT_SHUT, **LIVE)
    _return(w).wait(1).shot('outside', inside=False, storm_outside=.85, **LIVE, **OFF)
    for i in range(3):
        w.at(*YARD).wait(.1).mark(f'away_{i}', storm_impacts=0, **LIVE, **OFF)
        w.at(*MILL).wait(.1).mark(f'back_{i}', place_voices=1, **LIVE)
    w.look(59, -13).wait(.7).shot('wheel', wheel_gain=(1e-7, 1), **LIVE)
    w.at(2131, 5718).look(99, -26).wait(.8).shot('lake', storm_impacts=(1, 128), **LIVE)
    w.at(-11950, -510).look(160, 14).wait(.8).shot('awning', **LIVE)
    w.at(835, -1280).look(-90, -39).wait(.8)
    w.shot('barn', inside=False, storm_roof=.85, storm_outside=0., **LIVE, **OFF)
    w.at(223, -487).look(-90, -39).wait(.8)
    w.shot('paddock', inside=False, storm_roof=0., storm_outside=.85, **LIVE, **OFF)
    w.at(*YARD).look(179, -4).wait(1).shot('retired', storm_impacts=0, **LIVE, **OFF)
    w.wait(.6).mark('held_away', storm_impacts=0, **LIVE, **OFF)
    w.option(18, 'Left', 8).close().wait(.5).mark('muted', volume=0., storm_voices=0)
    w.option(18, 'Right', 7).close().wait(.6).mark('restored', **LIVE)
    return w.reset().mark('restart', clock_seconds=(0, 1), shutters_open=6, **DRY_AIR, **OFF)


def storm_sync(hz=30):
    """Match active seconds, including a 6.4 second delayed sample.

    fixture, look and world_second each consume one tick. Leave screenshots
    until the final sample because readback can consume extra render frames.
    """
    check(hz in (30, 60), 'Expected 30 or 60 Hz')
    w = _walk(lambda states, report: _motion(states, SYNC))
    # BeginPlay already advances 0.5 seconds before the first command.
    _freeze(w.wait(.3)).at(*BRIDGE).do('look', 50, -25).do('world_second', 316800)
    # Escape close returns from Options on the first tick. The remaining
    # two Walk.key waits run with active play restored.
    ticks = 2 * math.ceil(.055 * hz) - 1 + 3
    w.wait(1.2 - ticks/hz - .001).mark('onset', clock=88., storm_wind=.85, **DRY_AIR)
    w.do('world_second', 317400).wait(1 - 1/hz - .001)
    w.mark('middle', clock=317400/3600, storm_wind=1.1, storm_rain=.425)
    w.do('world_second', WET).wait(1 - 1/hz - .001).mark('rain', clock=89., storm_wind=1.35, **LIVE)
    return w.wait(7.999).shot('late', clock=89., storm_wind=1.35, storm_impacts=(1, 128), **LIVE)


def _read(directory, key):
    return json.loads((Path(directory) / (key + '.json')).read_text())


def compare_rates(first, second):
    """Require two distinct measured tick rates, same pose, sampler and motion."""
    runs = []
    for folder, hz in ((first, 30), (second, 60)):
        report = _read(folder, 'result')
        check(report['result'] == 'pass', 'Failed probe')
        states = {name: _read(folder, name) for name in SYNC}
        storm_sync(hz).validate(states, dict(report, checks=[]))
        digest = hashlib.sha256((Path(folder)/'late.png').read_bytes()).hexdigest()
        check(digest == report['frames'][0]['digest'], 'Frame replaced')
        check(states['late']['storm_trail'] > states['rain']['storm_trail'] and
              states['late']['storm_travel'] > states['rain']['storm_travel'], 'Frozen motion')
        check(abs(states['late']['frames'] - hz*8) <= 1, 'Wrong fixed rate')
        runs.append(states)
    errors = {}
    for name, seconds in zip(SYNC, (2, 3, 4, 12)):
        a, b = [run[name] for run in runs]
        check(a['build'] == b['build'] and a['seed'] == b['seed'] == 61226, 'Different candidates')
        check(abs(a['clock_seconds'] - seconds) < .001, name + ' wrong endpoint')
        for key in ('clock_seconds', 'clock', 'x', 'y', 'z', 'heading', 'pitch', 'depth',
                    'storm_wind', 'storm_rain', 'storm_travel', 'storm_trail', 'storm_bend_x',
                    'storm_bend_y', 'storm_impacts', 'storm_outside', 'storm_roof', 'storm_gain'):
            delta = abs(a[key] - b[key])
            # A staged gain step is integrated over one unequal tick.
            limit = .5 if key in ('storm_travel', 'storm_trail') else .001
            check(delta <= limit, f'{name}.{key} differs by {delta}')
            errors[key] = max(delta, errors.get(key, 0))
    return errors


def storm_cost(wet=True):
    """Unpaced measurements. Record real frame times separately from fixed-step evidence."""
    def metrics(states, report):
        s = states['cost']
        check(s['frames'] > 0 and 0 < s['p50_ms'] <= s['p95_ms'] <= s['worst_ms']
              and math.isfinite(s['worst_ms']), 'Missing timing samples')
        report['storm_cost'] = {key: s[key] for key in
                                ('frames', 'p50_ms', 'p95_ms', 'worst_ms', 'hitches', 'peak_gib')}

    w = _freeze(_walk(metrics).wait(.8), wet).at(*BRIDGE).look(50, -25)
    w.do('world_second', WET if wet else DRY).wait(2).mark('warm')
    return w.wait(10).mark('cost', **(LIVE if wet else DRY_AIR))


def storm_mix(wet=True):
    from storm_recording import bind_recording

    def bind(states, report):
        for name in ('open', 'open_end', 'closed', 'closed_end'):
            _loft_response(name, states[name])
        bind_recording(Path(report['script']).parent, states, report, wet)

    w = _freeze(_walk(bind).wait(.5), wet).option(17, 'Left', 6).close().wait(.5)
    w.do('world_second', WET if wet else DRY).at(*YARD).look(179, -4).wait(1)
    expected = dict(interval=0, song_left=0, volume=.76, clock=89. if wet else 65.,
                    **OFF, **(LIVE if wet else DRY_AIR))
    w.do('mix', 'begin').mark('sync', **expected)
    for name in ('yard', 'open', 'closed', 'return'):
        if name == 'open':
            # Keep the same approach tick as the continuous walk after the fixture.
            climb_to_window(w.at(-338, -2765).go(-338, -2765))
        elif name == 'closed':
            w.key()
        elif name == 'return':
            _return(w).at(*YARD).look(179, -4)
        aperture = {}
        if name in ('open', 'closed'):
            aperture = dict(LOFT_VIEW, **(LOFT_OPEN if name == 'open' else LOFT_SHUT))
        w.wait(1.2).mark(name, **aperture, **expected)
        w.wait(3).mark(name + '_end', **aperture, **expected)
    return w.wait(.35).do('mix', 'end').wait(1)


def storm_quiet():
    from storm_recording import check_quiet

    def verify(states, report):
        report['storm_peaks'] = check_quiet(Path(report['script']).parent, states)

    w = _freeze(_walk(verify).wait(.5)).option(17, 'Left', 6).close()
    w.do('world_second', WET).at(*YARD).look(179, -4).wait(1)
    w.do('mix', 'begin').mark('sync', **LIVE)
    w.wait(1.25).mark('playing', **LIVE)
    w.key('Escape').wait(1.25).mark('paused', menu=0, storm_playing=0, storm_voices=1)
    w.key('Escape').wait(1.25).mark('resumed', **LIVE)
    w.option(18, 'Left', 8).close().wait(1.25).mark('muted', volume=0., storm_voices=0)
    w.option(18, 'Right', 7).close().wait(1.25).mark('back', **LIVE)
    return w.do('mix', 'end').wait(1)
