"""One walk from the garden to the loft and barn, then matched aperture trials."""
from math import cos, sin

from homestead_walks import BOTTOM, LANDED, OPEN, SHUT, REACH, approach_hatch, approach_window, climb_to_window
from interaction_ids import Aim
from probe import check

CLOSE = 'E / Click   Close shutters'
OPEN_AGAIN = 'E / Click   Open shutters'
LOFT_SHUT = dict(loft_left=0., loft_right=0., shutters_open=5, shutters_shut=1,
                 shutters_closed=1, bedroom_shut=False, linen_left=0., linen_right=0.)
LOFT_OPEN = dict(loft_left=90., loft_right=90., **OPEN)
MOVING = dict(shutter_hint='', shutters_open=5, shutters_shut=0, loft_left=(15, 75),
              loft_right=(15, 75), home_sound=4, **REACH)
PAIRS = dict(open=0, closed=1, reopened=2, reclosed=3, repeat=1)


def _same(states, a, b, keys):
    for key in keys:
        check(abs(states[a][key] - states[b][key]) < .0001, f'{a} and {b} differ at {key}')


def _motion(name, state, loft, rose):
    """Cross-check component transforms against the outing, independent of the HUD."""
    t = state['clock_seconds']
    gust = .5 + .34 * sin(.19*t - .8) + .16 * sin(.83*t + .4)
    width = .32 + .68*gust
    bend = 3.8*gust + 7.6*width*(.66*sin(t*2.24) + .34*sin(t*3.04 + .3))
    cross = width*(.72*cos(t*1.71) + .28*sin(t*3.72))
    x, y = bend - 1.2*cross, .32*bend + 3.75*cross

    def near(key, want):
        check(abs(state[key] - want) < .003, f'{name}.{key} expected {want}, got {state[key]}')

    near('gust', gust)
    for n in range(2):
        prefix = f'ripple_{n}_'
        check(state[prefix + 'attached'], f'{name} detached trough {n}')
        for axis, expected in zip(('x', 'y', 'z', 'width'), (.65*x, .4*y, 1.22, width)):
            near(prefix + axis, expected)
    if rose:
        bob = 1.34*sin(t*1.87) + .52*sin(t*3.8)
        near('rose_pitch', -.32*x + (.45 + .55*gust)*bob)
        near('rose_roll', .32*y + .76*sin(t*2.3))
    outside = .52 + .48*gust
    gain = (.19 if state['inside'] else outside) / 2.75
    birds = .19 if state['inside'] else 1.
    if loft:
        near('loft_right', state['loft_left'])
        travel = state['loft_left']/90
        gain += travel*(outside - .19/2.75)
        birds += .81*travel
        lift = travel**2 * (3 - 2*travel) * (.12 + .88*gust)
        near('linen_rod', 0.)
        near('linen_left', lift * (12 - .15*y + .05*x))
        near('linen_right', lift * (12 - .15*y - .05*x))
    near('wind_gain', gain * state['volume'])
    near('day_birds_gain', birds * state['volume'])


def _validate(states):
    # Fixed-tick shutter trials start from the same restart. The unaltered
    # route, reopened route and three closed poses must agree in pairs.
    environment = ('clock_seconds', 'gust', 'rose_pitch', 'rose_roll', 'ripple_0_x', 'ripple_0_y',
                   'ripple_1_width', 'volume', 'eye_x', 'eye_y', 'eye_z')
    local = ('wind_gain', 'day_birds_gain', 'linen_left', 'linen_right', 'loft_left', 'loft_right')
    for label in PAIRS:
        ref = 'closed' if PAIRS[label] % 2 else 'open'
        _same(states, 'open', label, environment)
        _same(states, ref, label, local)
    check(states['open']['wind_gain'] > 7*states['closed']['wind_gain'] > 0, 'no aperture contrast')
    _same(states, 'paused', 'held', environment + local + ('home_sound_left', 'shutter_starts'))
    # The walk to the opening emits footfalls. Operating the shutters neither
    # replays those samples nor increments the pail and blanket landing count.
    for label in ('latch', 'reach', 'paused', 'held', 'settled', 'again'):
        _same(states, 'ready', label, ('foot_sounds', 'weight_contacts'))
    for label, starts in (('latch', 1), ('held', 1), ('again', 2)):
        check(states[label]['home_starts'] == states['ready']['home_starts'] + starts,
              label + ' unexpected contact count')
    for name in ('garden', 'garden_later', 'water', 'water_later', 'latch', 'reach', 'paused', 'held',
                 'settled', 'again', 'muted', 'recovered', 'neighbor', 'other_closed', *PAIRS):
        loft = name not in ('garden', 'garden_later', 'water', 'water_later', 'neighbor', 'other_closed')
        _motion(name, states[name], loft, not name.startswith('water'))


def _pair(w, name, count):
    climb_to_window(w.reset().at(-338, -2765))
    for n in range(3):
        if n < count:
            w.key()
        else:
            w.wait(.055).wait(.055)  # Same frame count as Walk.key.
        w.wait(1.06)
    closed = count % 2
    w.shot(name, shutter_starts=count, home_sound=0, audio_sources=10, wind_paused=False,
           hud=False, inside=True, shutter_hint=OPEN_AGAIN if closed else CLOSE,
           **(LOFT_SHUT if closed else LOFT_OPEN))


def world_reacts_walk():
    from scenarios import Walk

    class BreezeWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            _validate(states)

    w = BreezeWalk().wait(.8).key('H').option(3, 'Left', 12).option(17, 'Left', 6).close().wait(.4)
    w.go(-882, -2895).aim((-1038, -2693, 98)).shot('garden', hud=False, inside=False)
    w.wait(.92).shot('garden_later', hud=False, inside=False)
    w.go(-530, -2984).look(0, -6).go(-332, -2984).look(27, -10).wait(.5)
    # The new window is less than a stride from the ladder. Walk across
    # the rug and back so this trial still checks audible steps before use.
    climb_to_window(w.go(-338, -2765)).go(-82, -3090)
    approach_window(w).mark('ready', hint=CLOSE, shutter_starts=0, foot_sounds=(1, 200),
                            weight_contacts=0, **LOFT_OPEN)
    w.key().mark('latch', shutter_starts=1, shutter_hint='', loft_left=90., loft_right=90., home_sound=4)
    w.wait(.28).shot('reach', hud=False, shutter_starts=1, **MOVING)
    w.key('Escape').mark('paused', menu=0, wind_paused=True, shutter_starts=1, **MOVING)
    w.wait(1.4).mark('held', menu=0, wind_paused=True, shutter_starts=1, **MOVING).key('Escape')
    w.key().mark('too_soon', shutter_hint='', shutter_starts=1, shutters_closed=1)
    w.wait(.8).shot('settled', hint=OPEN_AGAIN, shutter_starts=1, home_sound=0, **LOFT_SHUT)
    w.look(-90).mark('away', shutter_hint='').look(90, -16)
    w.do('pointer', .5, .5).key('LeftMouseButton').wait(.28)
    w.shot('unlatch', home_sound=3, shutter_starts=2, shutter_hint='', **REACH)
    w.wait(.9).shot('again', hint=CLOSE, shutter_starts=2, home_sound=0, **LOFT_OPEN)
    approach_hatch(w).mark('hatch', target=Aim.LeaveLoft)
    w.key().wait(2.85).mark('descended', **BOTTOM).go(-316, -2984).go(-530, -2984)
    w.go(-557, -1920).go(145, -1880).go(152, -1210).go(835, -1210).go(835, -1280).look(-90, -39)
    w.shot('water', hud=False, inside=False).wait(.78).shot('water_later', hud=False, inside=False)
    for name, count in PAIRS.items():
        _pair(w, name, count)
    # A muted opening is consumed, not replayed when volume returns.
    w.option(18, 'Left', 8).close().key().wait(.27)
    w.mark('muted', volume=0., wind_gain=0., home_sound=0, shutter_starts=1, **REACH)
    w.option(18, 'Right', 7).close().wait(1.)
    w.mark('recovered', volume=.7, home_sound=0, shutter_starts=1, **LOFT_OPEN)
    # Review the actual HUD before use, during the lock and once reverse is available.
    visible = dict(hud=True, prompts=True, assistant=1)
    w.key('H').shot('prompt', hint=CLOSE, **visible, **LOFT_OPEN)
    w.do('pointer', -1, -1).key('LeftMouseButton').mark('lost_pointer', shutter_starts=1, **LOFT_OPEN)
    # A simultaneous missed click cannot redirect a valid keyboard press.
    w.do('pointer', .03, .05).down('LeftMouseButton').wait(.055).up('LeftMouseButton').key()
    w.wait(.24).shot('locked', shutter_starts=2, **MOVING, **visible)
    w.wait(.78).shot('reverse', hint=OPEN_AGAIN, shutter_starts=2, **visible, **LOFT_SHUT)
    # The shutter is on the left of the screen. The key still aims ahead.
    w.look(120, -16).do('pointer', .20, .50).down('LeftMouseButton').wait(.15)
    w.shot('side_offer', hint='Click   Open shutters', shutter_starts=2, **visible, **LOFT_SHUT)
    upstairs = dict(z=344, target=Aim.NONE, **LANDED)
    w.key().mark('side_key', shutter_starts=2, **upstairs, **LOFT_SHUT)
    w.up('LeftMouseButton').wait(1.).mark('side_click', shutter_starts=3, **upstairs, **LOFT_OPEN)
    # Pointer over the hatch, view still outside the keyboard cone.
    w.look(135, -33).do('pointer', .88, .50).down('LeftMouseButton').wait(.15)
    w.shot('hatch_pointer', target=Aim.LeaveLoft, z=344, **visible, **LANDED)
    w.key().mark('hatch_key', z=344, **LANDED)
    w.up('LeftMouseButton').wait(2.85).mark('hatch_click', **BOTTOM)
    w.reset().at(83, -4030).look(90, -12).key().mark('outside', inside=False, shutter_hint='',
                                                    shutter_starts=0, **LOFT_OPEN)
    w.at(114, -3744).look(-102, -12).option(21, 'Enter').key('F').close().wait(.3)
    w.shot('neighbor', hint='F / Click   Close shutters', shutter_starts=0, **visible, **LOFT_OPEN)
    w.key().do('pointer', .03, .05).key('LeftMouseButton').mark('miss', shutter_starts=0, **LOFT_OPEN)
    w.key('F').wait(.27).shot('other_reach', shutter_hint='', shutter_starts=1, **REACH)
    w.wait(.8).mark('other_closed', shutter_starts=1, loft_left=90., loft_right=90., **SHUT)
    return w.reset().mark('restart', shutter_hint='', shutter_starts=0, **LOFT_OPEN)


def installed_reacts(w):
    climb_to_window(w.at(-338, -2765)).mark('loft_offer', hint=CLOSE, **LOFT_OPEN)
    w.key().wait(.27).mark('loft_hands', shutter_starts=1, **MOVING)
    w.wait(.9).mark('loft_still', shutter_starts=1, hint=OPEN_AGAIN, **LOFT_SHUT)
    return w.key().wait(1.).mark('loft_breeze', shutter_starts=2, linen_left=(.5, 15.), **LOFT_OPEN)
