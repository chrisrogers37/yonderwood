"""Walk the existing route first. Use explicit fixtures only for controlled comparisons."""
from pathlib import Path
from probe import check
from place_sound_levels import recording

FAR = (-5270, -60)
DECK_VIEW = (-5480, -1016)
NEAR = (-3970, 900)
OPEN = (-4090, 760)
SCREENED = (-4540, 1210)
TRIPS = 20
OFF = dict(place_voices=0, place_queued_bytes=0, wheel_gain=0, bend_gain=0)
WHEEL = dict(place_voices=1, wheel_gain=(1e-7, 1), bend_gain=0)
RIVER = dict(place_voices=1, wheel_gain=0, bend_gain=(1e-7, 1))


def _validate(states, route):
    for name, s in states.items():
        live = s['place_voices']
        check(0 <= live <= 2 and s['place_starts'] - s['place_stops'] == live,
              f'{name} unbalanced place voices')
        check(0 <= s['place_queued_bytes'] <= 11520 * live,
              f'{name} unbounded place queue')

    def gain(name):
        return states[name]['wheel_gain']

    check(gain('near') > gain('far') > gain('screened') > 0, 'Missing approach')
    check(abs(gain('return') / gain('far') - 1) < .05, 'Changed return level')
    check(abs(states['open']['wheel_distance'] - states['screened']['wheel_distance']) < 1,
          'Compare the same radius')
    check(.27 <= gain('screened') / gain('open') <= .33, 'Stone transmission')
    if not route:
        for name, *_ in _mix_sites():
            end = states[name + '_end']
            check(end['place_starts'] == states[name]['place_starts'],
                  f'{name} restarted while stationary')
            check(abs(gain(name + '_end') - gain(name)) <= .02 * gain(name),
                  f'{name} unstable gain')
        return
    check(abs(gain('idle') / gain('near') - 1) < .02, 'Unstable idle gain')
    check(gain('screened') < gain('mill_fork') < gain('mill_yard'),
          'No early cue at the painted sign')
    check(gain('mill_yard') > gain('approach') > 0 and gain('home_sign') > gain('retreat') > 0,
          'Missing rise or fall on the footpath')
    check(gain('miller') > gain('greeting') > 0, 'Missing greeting duck')
    check(abs(gain('reduced') / gain('near') - .36 / .76) < .03, 'Volume scaling')
    for key in ('idle', 'paused', 'resumed'):
        check(states[key]['place_starts'] == states['near']['place_starts'],
              f'{key} restarted the wheel')
    for i in range(TRIPS):
        for prefix in ('enter', 'leave'):
            name = f'{prefix}_{i}'
            check(states[name]['place_starts'] == states['restart']['place_starts'] + i + 1,
                  f'{name} duplicate or missing start')


def _walk(route):
    from scenarios import MILL_PATH, Walk

    class ListeningWalk(Walk):
        def go(self, x, y, r=10):
            super().go(x, y, r)
            # Record both passes on the real path, before starting any fixtures.
            if route and (x, y) == MILL_PATH[2] and 'mill_home' not in self.expected:
                label = 'retreat' if 'mill_return' in self.expected else 'approach'
                self.shot(label, wheel_screened=True, **WHEEL)
            return self

        def validate(self, states, report):
            super().validate(states, report)
            _validate(states, route)
            if not route and 'script' in report:
                report['place_mix'] = recording(Path(report['script']).parent)

    return ListeningWalk()


def _sites():
    from scenarios import RIVER_LANE, STEP
    # The two stone tests use the same axle radius. Do not walk through the wall.
    pair = dict(WHEEL, wheel_distance=(872, 875))
    return (
        ('far', FAR, 67, WHEEL),
        ('near', NEAR, 71, WHEEL),
        ('open', OPEN, 66, dict(pair, wheel_screened=False)),
        ('screened', SCREENED, 24, dict(pair, wheel_screened=True)),
        ('return', FAR, -145, WHEEL),
        ('river', RIVER_LANE[-1], 75, RIVER),
        ('farm', STEP, 0, OFF),
    )


def _mix_sites():
    # Keep the seven matched time windows. Then listen at the painted sign
    # before the wheel rim appears between the trees.
    from scenarios import MILL_PATH
    return (*_sites(), ('sign', MILL_PATH[0], 105, WHEEL))


def place_sound_walk():
    from scenarios import MILL_PATH, STEP, mill_round_trip, path

    w = mill_round_trip(_walk(True).wait(.5))
    for key in ('mill_bridge', 'wheel_sign', 'mill_home'):
        w.expected[key].update(OFF)
    w.expected['mill_fork'].update(WHEEL, place_playing=1)
    for name, point, yaw, expected in _sites():
        w.at(*point).look(yaw, -2).wait(1).shot(name, **expected)
        if name == 'near':
            w.wait(5).mark('idle', **WHEEL)
            w.key('Escape').wait(.5).mark('paused', menu=0, wheel_gain=0, place_voices=1)
            w.key('Escape').wait(1).mark('resumed', **WHEEL)
            w.option(18, 'Left', 4).close().wait(1).mark('reduced', volume=.36, **WHEEL)
            w.option(18, 'Left', 4).close().wait(.5).mark('muted', volume=0, **OFF)
            w.at(*DECK_VIEW).look(145, -3).wait(.5).shot('silent_sign', volume=0, **OFF)
            path(w, MILL_PATH[:-1]).look(67, 5).wait(.5).shot('silent_yard', volume=0, **OFF)
            w.option(22, 'Enter').close().wait(1).mark('restored', volume=.76, **WHEEL)
    w.at(*NEAR).wait(1).mark('before_restart', **WHEEL).reset().mark('restart', **OFF)
    for i in range(TRIPS):
        w.at(*NEAR).wait(.05).mark(f'enter_{i}', **WHEEL)
        w.at(*STEP).wait(.05).mark(f'leave_{i}', **OFF)
    return w


def place_sound_mix():
    """Run via probe.run(fixed=True). No menu or reset between the recording marks."""
    w = _walk(False).wait(.5).option(17, 'Left', 6).close().wait(.5)
    w.do('mix', 'begin').mark('sync', interval=0, song_left=0, volume=.76, **OFF)
    for name, point, yaw, expected in _mix_sites():
        early = name == 'sign'
        # Leave the last matched farm samples clear of the next fixture.
        if early:
            w.wait(.4)
        w.at(*point).look(yaw, -6 if early else -2).wait(.8).mark(name, snap=early, **expected)
        w.wait(3).mark(name + '_end', **expected)
    return w.wait(.35).do('mix', 'end').wait(1)


def place_sound_controls():
    from scenarios import Walk
    from place_sound_levels import controls_recording

    class Controls(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            check(states['paused']['clock_seconds'] == states['paused_end']['clock_seconds'],
                  'Wheel clock ran during pause')
            check(states['turning']['place_starts'] == states['resumed_end']['place_starts'],
                  'Menu restarted a voice')
            if 'script' in report:
                report['place_mix'] = controls_recording(Path(report['script']).parent)

    w = Controls().wait(.5).option(17, 'Left', 6).close().at(*OPEN).wait(1)
    w.do('mix', 'begin').mark('sync', **WHEEL).wait(.5)
    for key in ('turning', 'resumed'):
        w.mark(key, place_playing=1, **WHEEL).wait(4.5).mark(key+'_end', place_playing=1, **WHEEL)
        if key == 'turning':
            w.key('Escape').wait(.7)
            held = dict(menu=0, place_voices=1, place_playing=0, wheel_gain=0)
            w.mark('paused', **held).wait(1).mark('paused_end', **held).key('Escape')
            for _ in range(11):
                w.wait(.16).key('Escape').wait(.16).key('Escape')
            w.wait(.75)
    w.option(18, 'Left', 8).close().wait(.75)
    w.mark('muted', volume=0, **OFF).wait(1).mark('muted_end', volume=0, **OFF)
    return w.wait(.35).do('mix', 'end').wait(1)
