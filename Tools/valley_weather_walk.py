"""Packaged weather rehearsals. Pin real seed 61226 and valley-1 endpoints.

Only world time and the sun preview are staged. The game samples the forecast.
Review the captures for roof leaks and readability. Mesh counts alone cannot
show whether rain outside a doorway is visible from inside.
"""
from math import isfinite

from probe import check

# Cloud, rain, mist from the valley profile. Test observations, never commands.
CLEAR = (.15, 0., 0.)
OVERCAST = (.8, 0., .08)
MIST = (.55, 0., .8)
RAIN = (1., .85, .16)
YARD = (152, -1210)


def _forecast(hour, channels, preview=12, exposure=1, inside=False):
    cloud, rain, mist = channels
    return dict(clock=(hour-1e-7, hour+1e-7), preview=preview, valley_period=int(hour // 4),
                valley_cloud=cloud, valley_rain=rain, valley_mist=mist,
                valley_exposure=exposure, inside=inside, rain_visible=bool(rain),
                rain_near=(1, 512) if rain else 0, rain_far=(1, 192) if rain else 0,
                rain_meshes=1 if rain else (0, 1))


def _sampled(states):
    """Expose the existing forecast fields to Walk's scalar comparisons."""
    result = {}
    for name, state in states.items():
        sample = state['forecast']
        result[name] = dict(state, valley_period=sample['period'], valley_cloud=sample['cloud'],
                            valley_rain=sample['precipitation'], valley_mist=sample['mist'])
    return result


def _advance(walk, start, end):
    # 22 lets a rehearsal move only within the next hour, at zero rate.
    # Land on whole hours first, preserving the selected sun preview.
    for second in range((start // 3600 + 1) * 3600, end, 3600):
        walk.do('world_second', second)
    return walk.do('world_second', end)


def _current_rain(s, label):
    check(0 <= s['rain_eye_error'] < .01 and abs(s['rain_motion']-s['clock_seconds']) < .0001,
          label+' rain belongs to a different camera or tick')


def check_returns(read, trips):
    """Use 20's real detail retirement, including the restored world endpoint."""
    def endpoint(label):
        s = read(label)
        check(s['sky_period'] == s['forecast']['period'] and
              s['sky_region'] == s['climate']['region'], label+' stale weather binding')
        check(s['rain_meshes'] == 1 and s['valley_exposure'] == 1 and
              s['rain_visible'] == (s['forecast']['precipitation'] > 0), label+' stale rain')
        if s['rain_visible']:
            _current_rain(s, label)
        return s

    # A trial can advance, save and record all in the same tick.
    for label in ('saved', 'changed', 'restored'):
        endpoint(label)
    previous = endpoint('depart')
    count = 0
    for trip in range(1, trips+1):
        for side, other in (('home', 'neighbor'), ('neighbor', 'home')):
            label = f'{side}_{trip:02}'
            s = endpoint(label)
            trial = s['settlement']
            check(trial['bend'][side] > 0 and trial['bend'][other] == 0 and
                  trial['second'] == previous['settlement']['second'], label+' lost the return endpoint')
            check(s['sky_refreshes'] > previous['sky_refreshes'], label+' stale sky after retirement')
            previous = s
            count += 1
    return count


def _evidence(states, report, names):
    captures = {frame['file']: frame for frame in report['frames']}
    images = [captures[name+'.png'] for name in names]
    check(all(tuple(image['size']) == (1920, 1080) for image in images), 'Wrong capture size')
    check(len({image['digest'] for image in images}) == len(names), 'Repeated weather frame')
    metrics = {}
    for name in names:
        s = states[name]
        for field in ('rain_near', 'rain_far', 'rain_meshes', 'rain_clipped', 'frames', 'sky_refreshes'):
            check(type(s[field]) in (int, float) and isfinite(s[field]) and
                  s[field] >= 0 and s[field] == int(s[field]), f'{name}.{field} invalid count')
        check(s['rain_near'] + s['rain_far'] + s['rain_clipped'] <= 704, name+' exceeded rain slots')
        check(s['frames'] > 0 and s['sky_refreshes'] > 0, name+' missing samples')
        for field in ('weather_ms', 'p95_ms', 'fog_density', 'sky_veil', 'sun_power'):
            value = s[field]
            check(type(value) in (int, float) and isfinite(value) and value > 0, f'{name}.{field} invalid')
        # Offscreen fixed-step diagnostics. Never substitute for the solo timing run.
        metrics[name] = {key: s[key] for key in (
            'rain_near', 'rain_far', 'rain_clipped', 'weather_ms', 'frames', 'p95_ms')}
    report['valley'] = metrics


def valley_weather_views():
    from scenarios import SHELF, Walk

    class Views(Walk):
        def validate(self, states, report):
            super().validate(_sampled(states), report)
            _evidence(states, report, ('overcast', 'clear', 'mist', 'rain'))
            check(states['clear']['sun_power'] > states['overcast']['sun_power'] >
                  states['rain']['sun_power'], 'Sun ignores the approaching cloud')
            check(states['mist']['fog_density'] > states['clear']['fog_density'] + .03,
                  'Missing mist depth')
            before, start, middle, end = [states[key]['sky_veil'] for key in
                                          ('before', 'boundary', 'halfway', 'settled')]
            check(states['boundary']['sky_refreshes'] > states['before']['sky_refreshes'],
                  'New period did not refresh the sky')
            check(abs(start-before) < .002 and start < middle < end, 'Abrupt or stale sky')
            check(abs(end-states['overcast']['sky_veil']) < .002, 'Wrong settled sky')

    w = Views().wait(.8).key('H').at(*YARD).look(179, -4)
    w.option(2, 'Left', 4).option(3, 'Left', 12).close()
    camera = dict(x=(151.9, 152.1), y=(-1210.1, -1209.9), heading=(178.95, 179.05), pitch=(-4.05, -3.95),
                  hud=False, resolution='1920x1080', rate=0)
    previous = 60120
    for name, second, channels in (
            ('overcast', 17*3600, OVERCAST), ('clear', 21*3600, CLEAR),
            ('before', 86399, CLEAR), ('boundary', 86400, CLEAR),
            ('halfway', 87000, (.475, 0., .04)), ('settled', 87600, OVERCAST),
            ('mist', 41*3600, MIST), ('rain', 49*3600, RAIN)):
        _advance(w, previous, second)
        previous = second
        if name != 'boundary':
            w.wait(.55)
        w.shot(name, **camera, **_forecast(second / 3600, channels))
    # Dusk with action text enabled. The lake keeps its own local mist.
    _advance(w, previous, 53*3600).option(3, 'Right', 7).close().key('H')
    for name, x, y, heading, pitch in (
            ('lane', -13559.46, 803.48, 112, 1), ('bridge', -5344, -1016, 50, -16),
            ('gate', -9397.27, -3714.23, 266, -2), ('lake', 2131, 5718, 65, -7)):
        w.at(x, y).look(heading, pitch).wait(.5)
        w.shot(name, x=(x-.5, x+.5), y=(y-.5, y+.5), hud=True, **_forecast(53, MIST, 19),
               **({'lake_mist': True} if name == 'lake' else {}))
    w.at(-300, -2648).aim(SHELF).wait(.5)
    return w.shot('bowls', target=1, hud=True, **_forecast(53, MIST, 19, 0, True))


def valley_weather_motion():
    from scenarios import STEP, Walk

    class Motion(Walk):
        def validate(self, states, report):
            super().validate(_sampled(states), report)
            _evidence(states, report, ('open', 'falling', 'barn', 'barn_later', 'returned'))
            today, tomorrow = states['today'], states['tomorrow']
            check(abs(today['clock_seconds'] - tomorrow['clock_seconds']) < 1e-6, 'Wait consumed active time')
            check(tomorrow['sky_refreshes'] > today['sky_refreshes'] and
                  tomorrow['sky_veil'] > today['sky_veil'] and
                  tomorrow['fog_density'] > today['fog_density'] + .03, 'Stale sky after a day')
            for key in ('clock_seconds', 'rain_motion', 'sky_sample', 'sky_refreshes',
                        'sun_power', 'fog_density', 'rain_near', 'rain_far'):
                check(abs(states['paused'][key] - states['held'][key]) < 1e-6, key+' advanced during pause')
            for first, last in (('open', 'falling'), ('paused', 'resumed'), ('barn', 'barn_later')):
                a, b = states[first], states[last]
                interval = b['clock_seconds'] - a['clock_seconds']
                check(interval > .4 and abs(b['rain_motion']-a['rain_motion']-interval) < .08,
                      last+' rain lost active time')
            for name, state in states.items():
                if state['rain_visible']:
                    _current_rain(state, name)
            for name in ('doorway', 'eave', 'barn', 'mill'):
                check(states[name]['rain_clipped'] > 0, name+' missing shelter clipping')
                check(abs(states[name]['sky_veil']-states['open']['sky_veil']) < .002,
                      name+' shelter changed the sky')

    w = Motion().wait(.8).key('H').at(*YARD).look(179, -4)
    # Apply twice without leaving pause. Active time and visible hour stay identical.
    w.option(2, 'Left', 4).option(4, 'Enter').mark('today', rate=0, active_rate=0, **_forecast(18, OVERCAST, -1))
    w.key('Enter').mark('tomorrow', active_rate=0, **_forecast(42, MIST, -1)).close()
    wet = _forecast(49, RAIN)
    dry = _forecast(49, RAIN, exposure=0)
    _advance(w, 42*3600, 49*3600).option(3, 'Left', 12).close().wait(.7).shot('open', rate=0, **wet)
    w.wait(.8).shot('falling', **wet).key('Escape').mark('paused', menu=0, **wet)
    w.wait(.9).mark('held', menu=0, **wet).key('Escape').wait(.6).mark('resumed', menu=-1, **wet)
    # Open the actual leaf before testing the view through the doorway.
    w.at(*STEP).look(0, -22).key().wait(.8).look(179, -4)
    # Read the first tick after fixture placement. The screenshot renders one tick later.
    w.at(-650, -2984).mark('approach', door_angle=1., **wet)
    indoors = dict(_forecast(49, RAIN, exposure=0, inside=True), door_open=True, door_angle=1.)
    w.at(-328, -2984).shot('doorway', **indoors).wait(.9).shot('cottage', **indoors)
    w.at(-578, -2984).shot('eave', **dry).at(-650, -2984).mark('outside', **wet)
    # Walk through the actual barn entrance and back. Gameplay stays outdoors.
    w.at(*YARD).go(740, -1210).look(179, -6).wait(.5).shot('barn', **dry)
    w.wait(.8).shot('barn_later', **dry).go(*YARD).look(179, -4).wait(.6).shot('returned', **wet)
    # MillFrame.World({500, -22, ...}) at the mill door, then clear of the eave.
    w.look(270, -5).at(-4430, 1278).shot('mill', **dry)
    w.at(-4430, 1205).mark('mill_outside', **wet)
    return w.reset().mark('restart', clock_seconds=(0, 1), valley_period=4, rain_near=0,
                          rain_far=0, rain_visible=False, inside=False)
