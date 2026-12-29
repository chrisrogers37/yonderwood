"""Follow, stay and rejoin through player input from the doorstep."""


def _meet(w):
    from scenarios import TO_STRAY, path

    return path(w.key('R'), TO_STRAY).wait(.8).look(-64, -39)


def pasture_stay():
    from probe import check
    from scenarios import EWE, NEW_PEN, RACK, RAIL, TO_GATE, TO_STRAY, Walk, morning, path

    class PastureWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            check('barn' in states['fl_contact']['hint'] and 'pen' in states['fl_follow']['hint'],
                  'Missing route to the barn pen')
            pitch = [states[k]['muzzle_pitch'] for k in ('fl_grass', 'fl_browse', 'fl_quiet')]
            check(max(pitch) - min(pitch) > 2,
                  'No change in grazing pose')
            for name, expected in self.expected.items():
                if expected.get('sheep') == 'staying':
                    for axis in ('stray_x', 'stray_y'):
                        check(abs(states[name][axis] - states['fl_contact'][axis]) < 1,
                              f'{name}: sheep moved during stay on {axis}')

    w = _meet(PastureWalk().wait(.6))
    w.shot('fl_contact', sheep='following', target=8, pats=0, hud=True)
    w.key().wait(.4).shot('fl_stroke', sheep='following', pats=1, sheep_hold=0)
    w.wait(2.6).down('E').wait(.25)
    w.shot('fl_holding', sheep='following', pats=1, sheep_hold=(.2, .8))
    # Hold across two thresholds, then release without a second toggle or stroke.
    stay = dict(sheep='staying', pats=1)
    w.wait(1).mark('fl_held', **stay).up('E').wait(.4)
    w.shot('fl_stay', target=8, sheep_hold=0, **stay)
    w.go(-3490, -4140).down('C').wait(.5).aim((-3279, -4388, -268)).key('H')
    w.wait(1.2).shot('fl_grass', hud=False, gait=(0, .01), **stay)
    w.wait(2.4).shot('fl_browse', hud=False, gait=(0, .01), **stay)
    w.wait(2.4).shot('fl_quiet', hud=False, gait=(0, .01), **stay)
    w.up('C').key('H').go(-3458, -5010).look(74, -10).wait(1).shot('fl_alone', **stay)
    path(w, TO_STRAY[::-1]).mark('fl_past', inside=False, **stay)
    w.enter().look(-115, -14).shot('fl_cottage', inside=True, crossings=1, **stay)
    morning(w).mark('fl_morning', inside=True, clock=(31, 31.1), **stay)
    path(w.leave(), TO_STRAY).wait(.8).look(-64, -39)
    w.shot('fl_return', target=8, crossings=2, **stay)
    w.key('E', .8).wait(.35).shot('fl_follow', sheep='following', pats=1, sheep_hold=0)
    path(w, TO_STRAY[::-1]).wait(1).mark('fl_together', sheep='following')
    path(w, TO_GATE).wait(3).aim(EWE).shot('fl_gate', sheep='settled', target=8, **NEW_PEN)
    w.go(-345, -320).aim(RACK).key().wait(1).aim(EWE).key().wait(1.2)
    w.mark('fl_hay', fed=True, warm=False, supply='none', pats=1)
    w.aim(RAIL).key().wait(1).go(-408, -258).aim(EWE).key().wait(3)
    w.shot('fl_care', sheep='settled', warm=True, fed=True, covered=True, pats=1)
    morning(w.go(-780, -215)).go(-435, -215).aim(EWE).wait(.24)
    return w.shot('fl_visit', sheep='settled', familiar=True, welcomed=True, target=8)


def pasture_controls():
    from scenarios import Walk

    w = _meet(Walk().wait(.6))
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
    w.mark('fl_released', drag=False, target=8, **unchanged)
    w.do('pointer', .5, .5).key(mouse).wait(3)
    w.mark('fl_click', sheep='following', pats=1, sheep_hold=0)
    w.do('pointer', .5, .5).down(mouse).wait(.25)
    w.shot('fl_mouse_hold', sheep='following', sheep_hold=(.2, .8), pats=1)
    w.wait(.6).up(mouse).wait(.3).mark('fl_mouse_stay', sheep='staying', pats=1, sheep_hold=0)
    w.option(21, 'Enter').key('F').close().key('E', .8)
    w.shot('fl_remap', use_key='F', sheep='staying', pats=1, target=8)
    w.key('H').key('F').wait(3).key('F', .8).wait(.4)
    w.shot('fl_hidden', hud=False, sheep='following', pats=2, sheep_hold=0)
    w.key('H').key('F', .8).mark('fl_before_reset', sheep='staying', pats=2)
    return w.reset().mark('fl_reset', sheep='grazing', pats=0, sheep_hold=0)


def installed_pasture(w):
    """Run a fresh encounter and leave the next outing at the doorstep."""
    _meet(w.reset()).mark('fl_start', sheep='following', target=8, pats=0)
    w.key('E', .8).wait(.35).shot('fl_wait', sheep='staying', pats=0, sheep_hold=0)
    w.key('E', .8).wait(.35).mark('fl_invite', sheep='following', pats=0, sheep_hold=0)
    return w.reset().mark('fl_fresh', sheep='grazing', pats=0, sheep_hold=0)
