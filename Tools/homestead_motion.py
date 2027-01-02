"""Frame checks for the homestead at the rehearsal driver's fixed 30 Hz."""
from math import dist

from interaction_ids import Aim
from homestead_walks import BOTTOM, HATCH, HOME, OPEN, REACH, SHUT, TOP, WATERED, carrying, setting_down, tipping
from probe import check
from touch_checks import held

CLIMB_FRAMES = 84  # 2.8 seconds
CONTACTS = {round(phase * CLIMB_FRAMES): hand for phase, hand in
            ((.22, 'left'), (.335, 'right'), (.423, 'left'), (.515, 'right'))}
QUIET = dict(home_sound=0, home_sound_left=0)
SOUND = dict(home_sound=(1, 99), home_sound_left=(.01, 3))
FRESH = dict(inside=False, climbing=False, ladder_phase=-1, shutter_reach=False,
             barn_full=False, pasture_full=False, **HOME, **OPEN, **QUIET)


def _tick(w, name, photo, **props):
    # A shot yields to the renderer for one frame. A record does not.
    w.mark(name, snap=photo, hud=False, **props)
    if not photo:
        w.wait(.01)


def _ladder(w, direction):
    up = direction == 'up'
    w.down('E').wait(.01).up('E')
    for i in range(CLIMB_FRAMES):
        rung = i if up else CLIMB_FRAMES - i
        hand = CONTACTS.get(rung)
        phase = rung / CLIMB_FRAMES
        grip = {**held(hand, 'rung'), hand + '_grip': 'handle', hand + '_curl': (.85, 1),
                hand + '_rung_axis': (.995, 1.00001), hand + '_bend': (0., 22.),
                hand + '_rung_error': (0, .3), **SOUND} if hand else {}
        _tick(w, f'{direction}_{i:02}', hand is not None or rung == 68,
              climbing=True, ladder_phase=(phase - .015, phase + .015), inside=True, **grip)
    w.shot(direction + '_landed', hud=False, **QUIET, **(TOP if up else BOTTOM))


def _check_ladder(states, direction):
    names = [direction + '_start', *(f'{direction}_{i:02}' for i in range(CLIMB_FRAMES)),
             direction + '_landed']
    eye = ('eye_x', 'eye_y', 'eye_z')
    for a, b in zip(names, names[1:]):
        before, after = states[a], states[b]
        step = dist([before[k] for k in eye], [after[k] for k in eye])
        turn = abs((after['heading'] - before['heading'] + 180) % 360 - 180)
        check(step < 16 and turn < 10 and abs(after['pitch'] - before['pitch']) < 4,
              f'{b} camera jumped {step:.1f} cm or turned {turn:.1f} degrees')
        rise = after['eye_z'] - before['eye_z']
        check(rise >= -.01 if direction == 'up' else rise <= .01, f'{b} reversed on ladder')
    height = abs(states[names[-1]]['eye_z'] - states[names[0]]['eye_z'])
    check(abs(height - 322) < 1, f'{direction} camera travelled only {height:.1f} cm vertically')


def _bucket(w):
    w.at(940, -1280).look(-90, -42).key().wait(.8)
    w.at(-1180, -3030).look(-90, -23).key().wait(1.2)
    return w.at(835, -1280).look(-90, -39)


def _pour(w):
    _bucket(w).mark('ready', target=Aim.Trough, **carrying(0, True)).down('E').wait(.01).up('E')
    # Flow ends at .91 s, the foot lands at 1.55 s and the hand clears at 1.90 s.
    for i in range(57):
        hold = tipping(0) if i < 38 else setting_down(0, i >= 47, i >= 53)
        fill = 0 if i <= 13 else 1 if i >= 28 else (.0001, .9999)
        support = dict(visible_arms=2, left_grip='cradle') if 6 <= i <= 31 else {}
        _tick(w, f'pour_{i:02}', i in (7, 12, 20, 30, 36),
              barn_full=False, pasture_full=False, bucket_fill=fill,
              bucket_stream=11 <= i <= 27, **support, **hold, **SOUND)
    w.shot('settled', hud=False, hint=WATERED, barn_full=True, pasture_full=False, **HOME, **QUIET)


def _interrupt(w, name, **props):
    w.key('Escape').mark(name + '_paused', menu=0, **SOUND, **props)
    w.wait(1.4).mark(name + '_held', menu=0, **SOUND, **props).key('Escape')


def homestead_motion():
    from scenarios import Walk, by_window

    class Motion(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for direction in ('up', 'down'):
                _check_ladder(states, direction)
            for i in range(14, 29):
                check(states[f'pour_{i:02}']['bucket_fill'] > states[f'pour_{i-1:02}']['bucket_fill'],
                      f'pour_{i:02} water stopped rising')
            for action, fields in (
                    ('climb', ('ladder_phase', 'eye_x', 'eye_y', 'eye_z', 'heading', 'pitch')),
                    ('shutter', ('bedroom_left', 'bedroom_right')),
                    ('pour', ('bucket_fill', 'bucket_tilt'))):
                for key in ('clock_seconds', 'home_sound', 'home_sound_left', *fields):
                    check(states[action + '_paused'][key] == states[action + '_held'][key],
                          f'{action} changed {key} while paused')

    w = Motion().wait(.8).key('H').at(-338, -2765).look(95, -3)
    w.shot('up_start', hud=False, timber=True, target=Aim.ClimbLoft, **BOTTOM)
    _ladder(w, 'up')
    w.aim(HATCH).mark('down_start', **dict(TOP, target=Aim.LeaveLoft))
    _ladder(w, 'down')
    _pour(w)

    w.reset().at(-338, -2765).look(95, -3).key().wait(.82)
    _interrupt(w, 'climb', climbing=True, ladder_phase=(.3, .4))
    w.mark('resumed', climbing=True, ladder_phase=(.36, .45))
    w.reset().mark('off_ladder', **FRESH)
    # A click begun on the rungs must not send the player straight down.
    w.at(-338, -2765).look(95, -3).key().wait(.53).down('LeftMouseButton')
    w.wait(2.4).up('LeftMouseButton').wait(.2).mark('released_above', **TOP)
    w.go(-199, -2795).aim(HATCH).mark('hatch_offer', target=Aim.LeaveLoft, climbing=False)
    w.do('pointer', -1, -1).key('LeftMouseButton').mark('hatch_miss', climbing=False, z=344)
    w.do('pointer', .5, .5).key('LeftMouseButton').wait(.24)
    w.mark('under_beam', climbing=True, eye_z=(420, 497))
    w.wait(2.7).mark('clicked_down', **BOTTOM)

    w.at(114, -3744).look(-102, -12).mark('window', hint='E / Click   Close shutters', **OPEN)
    w.key().wait(.28).shot('shutter', hud=False, bedroom_left=(20, 70), bedroom_right=(20, 70), **REACH)
    _interrupt(w, 'shutter', shutter_reach=True, bedroom_left=(20, 70), bedroom_right=(20, 70))
    w.wait(.6).mark('shut', shutter_reach=False, hint='E / Click   Open shutters', **SHUT)
    w.key().wait(.16).mark('opening', **REACH).look(90, -12).mark('turned', shutter_reach=False)
    w.wait(.7).mark('open_again', **OPEN, **QUIET)
    w.look(-102, -12).key().wait(.18).mark('latch', **REACH)
    w.reset().mark('fresh_window', **FRESH)

    by_window(w).key().wait(.95).mark('packed_lunch', lifted=True)
    w.at(114, -3744).look(-102, -12).key().wait(.28)
    w.mark('free_for_shutters', lifted=False, **REACH)
    _bucket(w.reset()).key().wait(.5)
    _interrupt(w, 'pour', bucket_fill=(.15, .8), bucket_busy=True, barn_full=False, hint='')
    w.mark('flowing', bucket_fill=(.48, 1), bucket_busy=True, barn_full=False, hint='')
    w.reset().mark('no_spill', **FRESH)
    return w.wait(1.4).mark('still_empty', **FRESH)
