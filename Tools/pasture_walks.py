"""Stroke, stay, roam and rejoin through player input from the doorstep."""
from math import dist

from interaction_ids import Aim


# First grazing patch, 115 cm east of the original stop.
PATCH = (-3164, -4388, -255)
CONTACT = dict(right_grip='stroke', right_curl=(.15, .85), stroke_gap=(0, .3),
               wool_pressed=True, stroke_nail_gap=(.1, 10.),
               stroke_wool_gap=(-2.2, 2.2), wrist_bend=(0, 36.1),
               stroke_u=(.05, .95), stroke_v=(.05, .95), sheep_hold=0)


def _position(state):
    return state['stray_x'], state['stray_y']


def _meet(w):
    from scenarios import TO_STRAY, path

    return path(w.key('R'), TO_STRAY).wait(.8).look(-64, -39)


def pasture_stay():
    from probe import check
    from scenarios import (EWE, NEW_PEN, RACK, TO_GATE, TO_STRAY, Walk,
                           back_to_ewe, blanket_shelf, morning, path)

    class PastureWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            check('barn' in states['fl_contact']['hint'] and 'pen' in states['fl_follow']['hint'],
                  'Missing route to the barn pen')
            pitch = [states[k]['muzzle_pitch'] for k in ('fl_grass', 'fl_browse', 'fl_quiet')]
            check(max(pitch) - min(pitch) > 2,
                  'No change in grazing pose')
            start, end, back = (states[k] for k in ('fl_stroke', 'fl_long', 'fl_return_pass'))
            check(start['stroke_travel'] - end['stroke_travel'] >= 15 and
                  end['stroke_travel'] + 3 < back['stroke_travel'] < start['stroke_travel'],
                  'Palm did not sweep the wool and return partway')
            check(dist((start['stroke_u'], start['stroke_v']), (end['stroke_u'], end['stroke_v'])) > .025,
                  'No visible sweep across the fleece')
            check(states['fl_morning']['elapsed'] - states['fl_held']['elapsed'] < 44,
                  'Morning must arrive before the stay timer expires')
            check(95 < dist(_position(states['fl_morning']), _position(states['fl_return'])) <= 420,
                  'Sheep did not move to nearby grazing after dawn')
            for name, expected in self.expected.items():
                if expected.get('sheep') == 'staying':
                    for axis in ('stray_x', 'stray_y'):
                        check(abs(states[name][axis] - states['fl_contact'][axis]) < 1,
                              f'{name}: sheep moved during stay on {axis}')

    w = _meet(PastureWalk().wait(.6))
    w.shot('fl_contact', sheep='following', target=Aim.Pat, pats=0, hud=True)
    # Shots each advance a frame at 30 Hz. Keep one continuous, unobstructed take.
    pet = dict(sheep='following', pats=1, hud=False)
    w.key('H').key().wait(.18).shot('fl_reach', stroke_age=(.14, .33), right_grip='stroke', **pet)
    for name, delay, age in (
            ('fl_stroke', .23, .50), ('fl_sweep', .23, .77), ('fl_wool', .16, .97),
            ('fl_long', .13, 1.13), ('fl_soft', .23, 1.40), ('fl_return_pass', .19, 1.63)):
        w.wait(delay).shot(name, stroke_age=(age-.08, age+.08), **CONTACT, **pet)
    w.wait(.16).shot('fl_lift', stroke_age=(1.75, 1.94), right_grip='stroke', **pet)
    w.wait(.36).mark('fl_empty', right_grip='empty', wool_pressed=False, sheep_hold=0, **pet)
    w.key('H').wait(.8).down('E').wait(.25)
    w.shot('fl_holding', sheep='following', pats=1, sheep_hold=(.2, .8))
    # Hold across two thresholds, then release without a second toggle or stroke.
    stay = dict(sheep='staying', pats=1)
    w.wait(1).mark('fl_held', **stay).up('E').wait(.4)
    w.shot('fl_stay', target=Aim.Pat, sheep_hold=0, **stay)
    w.go(-3490, -4140).down('C').wait(.5).aim((-3279, -4388, -268)).key('H')
    w.wait(1.2).shot('fl_grass', hud=False, gait=(0, .01), **stay)
    w.wait(2.4).shot('fl_browse', hud=False, gait=(0, .01), **stay)
    w.wait(2.4).shot('fl_quiet', hud=False, gait=(0, .01), **stay)
    w.up('C').key('H').go(-3458, -5010).look(74, -10).wait(1).shot('fl_alone', **stay)
    path(w, TO_STRAY[::-1]).mark('fl_past', inside=False, **stay)
    w.enter().look(-115, -14).shot('fl_cottage', inside=True, crossings=1, **stay)
    morning(w).mark('fl_morning', inside=True, clock=(31, 31.1), sheep='roaming', pats=1)
    path(w.leave(), TO_STRAY[:-1]).wait(.8).aim(PATCH)
    w.shot('fl_return', target=Aim.Pat, crossings=2, sheep='roaming', pats=1)
    w.key().wait(.74).shot('fl_roam_pet', sheep='roaming', pats=2, hud=True, **CONTACT)
    w.wait(1.6).mark('fl_still_free', sheep='roaming', pats=2, right_grip='empty', target=Aim.Pat)
    w.key('E', .8).wait(.35).shot('fl_follow', sheep='following', pats=2, sheep_hold=0)
    path(w, TO_STRAY[::-1]).wait(1).mark('fl_together', sheep='following')
    path(w, TO_GATE).wait(3).aim(EWE).shot('fl_gate', sheep='settled', target=Aim.Pat, **NEW_PEN)
    w.go(-345, -320).aim(RACK).key().wait(1).aim(EWE).key().wait(1.2)
    w.mark('fl_hay', fed=True, warm=False, supply='none', pats=2)
    blanket_shelf(w).mark('fl_shelf', target=Aim.Blanket, folded=True).key().wait(1)
    back_to_ewe(w).mark('fl_blanket', target=Aim.Pat, supply='blanket', carry_wool=True).key().wait(3)
    w.shot('fl_care', sheep='settled', warm=True, fed=True, covered=True, pats=2)
    morning(w.go(-780, -215)).go(-435, -215).aim(EWE).wait(.24)
    return w.shot('fl_visit', sheep='settled', familiar=True, welcomed=True, target=Aim.Pat)


def pasture_controls():
    from probe import check
    from scenarios import Walk

    class ControlsWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for key in ('stroke_age', 'stroke_u', 'stroke_v', 'right_curl'):
                check(abs(states['fl_pause_pet'][key] - states['fl_pause_wait'][key]) < .001,
                      'Stroke changed while paused: ' + key)
            stop = _position(states['fl_timer'])
            for name in ('fl_last_second', 'fl_expired'):
                check(dist(stop, _position(states[name])) < 1, name + ' moved before grazing')
            # Catch the walk itself, not just a change of resting spot.
            steps = [dist(stop, _position(states[name])) for name in
                     ('fl_first_step', 'fl_stride', 'fl_next_step')]
            check(any(5 < step < 110 for step in steps) and steps == sorted(steps),
                  f'Expected gradual movement to the first patch, saw {steps}')
            for name in ('fl_roam_out', 'fl_roam_back'):
                check(95 < dist(stop, _position(states[name])) <= 420,
                      name + ' did not stay within the local grazing area')

    w = _meet(ControlsWalk().wait(.6))
    mouse = 'LeftMouseButton'
    unchanged = dict(sheep='following', pats=0, sheep_hold=0)
    w.down('E').wait(.18).look(55).up('E').wait(.7).mark('fl_away', **unchanged)
    w.look(-64, -39).down('E').wait(.2).key('Tab').wait(.7)
    w.mark('fl_paused', menu=0, **unchanged).key('Tab').up('E').wait(.2)
    w.mark('fl_resume', menu=-1, **unchanged)
    w.down('E').wait(.21).do('deactivate', 1).wait(.6)
    w.mark('fl_focus', menu=0, **unchanged).key('Escape').wait(.15)
    w.do('pointer', .5, .5).down(mouse).wait(.16).do('axis', 'MouseX', 100).wait(.7)
    w.mark('fl_drag', drag=True, **unchanged).up(mouse).wait(.2).look(-64, -39)
    w.mark('fl_released', drag=False, target=Aim.Pat, **unchanged)
    w.do('pointer', .5, .5).key(mouse).wait(.68)
    w.shot('fl_click_pet', sheep='following', pats=1, **CONTACT)
    w.look(55).wait(.25).mark('fl_break', right_grip='empty', wool_pressed=False, sheep='following', pats=1, sheep_hold=0)
    w.look(-64, -39).wait(1.8)
    w.mark('fl_click', sheep='following', pats=1, sheep_hold=0, right_grip='empty')
    w.do('pointer', .5, .5).down(mouse).wait(.25)
    w.shot('fl_mouse_hold', sheep='following', sheep_hold=(.2, .8), pats=1)
    w.wait(.6).up(mouse).wait(.3).mark('fl_mouse_stay', sheep='staying', pats=1, sheep_hold=0)
    w.option(21, 'Enter').key('F').close().key('E', .8)
    w.shot('fl_remap', use_key='F', sheep='staying', pats=1, target=Aim.Pat)
    w.key('H').key('F').wait(.72).shot('fl_stay_pet', sheep='staying', pats=2, hud=False, **CONTACT)
    w.key('Tab').mark('fl_pause_pet', menu=0, pats=2, **CONTACT)
    w.wait(.87).mark('fl_pause_wait', menu=0, pats=2, **CONTACT).key('Tab')
    w.wait(1.6).mark('fl_done_pet', menu=-1, sheep='staying', pats=2, right_grip='empty')
    w.key('F', .8).wait(.4)
    w.shot('fl_hidden', hud=False, sheep='following', pats=2, sheep_hold=0)
    w.key('H').key('F', .8).mark('fl_timer', sheep='staying', pats=2)
    # The hold fired ~0.3 s before release. Cross 45 wall seconds in the menu.
    w.wait(43).key('Tab').wait(3).mark('fl_timer_pause', menu=0, sheep='staying')
    w.key('Tab').wait(1.35).mark('fl_last_second', menu=-1, sheep='staying', pats=2)
    w.wait(.4).shot('fl_expired', sheep='roaming', pats=2)
    w.key('H').go(-3490, -4140).down('C').wait(.45).aim((-3221, -4388, -268))
    for name, delay in (('fl_first_step', 1.35), ('fl_stride', .7), ('fl_next_step', .7)):
        w.wait(delay).shot(name, sheep='roaming', pats=2, hud=False)
    w.up('C').key('H').go(-3458, -5010).aim(PATCH).wait(1).shot('fl_roam_out', sheep='roaming', pats=2)
    w.go(-3100, -4290).aim(PATCH).shot('fl_roam_back', sheep='roaming', pats=2, target=Aim.Pat)
    w.key('F', .8).wait(.35).mark('fl_recall', sheep='following', pats=2, sheep_hold=0)
    w.key('F', .8).mark('fl_before_reset', sheep='staying', pats=2)
    # Turn before the palm lands. Her ears and chin should ease back, never snap up.
    w.key('F').do('look',55,0).wait(.06).mark('fl_early_break',pats=3,muzzle_roll=(0,8))
    w.wait(.28).mark('fl_released_early',right_grip='empty',muzzle_roll=(-.1,.1))
    return w.reset().mark('fl_reset', sheep='grazing', pats=0, sheep_hold=0)


def installed_pasture(w):
    """Run a fresh encounter and leave the next outing at the doorstep."""
    _meet(w.reset()).mark('fl_start', sheep='following', target=Aim.Pat, pats=0)
    w.key('E', .8).wait(.35).shot('fl_wait', sheep='staying', pats=0, sheep_hold=0)
    w.key('H').key().wait(.79).shot('fl_installed_pet', sheep='staying', pats=1, hud=False, **CONTACT)
    w.wait(1.5).key('H').mark('fl_finished', sheep='staying', pats=1, right_grip='empty')
    w.key('E', .8).wait(.35).mark('fl_invite', sheep='following', pats=1, sheep_hold=0)
    return w.reset().mark('fl_fresh', sheep='grazing', pats=0, sheep_hold=0)
