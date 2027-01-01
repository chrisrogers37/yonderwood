"""Isolated kettle views with one bunch per outing and no recipe menu."""
from interaction_ids import Aim


def spoon_angles():
    from probe import check
    from scenarios import Walk, morning

    class SpoonWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for label in ('spoon', 'spoon_low'):
                for field in ('cook_time', 'broth_turn', 'spoon_depth', 'spoon_radius', 'spoon_tilt',
                              'wrist_bend', 'wrist_drop', 'hand_back', 'eye_z', 'broth_aim', 'stir_grip_eye', 'stir_cap_eye',
                              'spoon_lip_gap', 'broth_lip_gap', 'arm_over_broth'):
                    check(states[label+'_pause'][field] == states[label+'_frozen'][field],
                          f'{label} {field} changed while paused')
            for view in ('close', 'far', 'low'):
                pull = states[f'spoon_{view}']
                sweep = states[f'spoon_{view}_sweep']
                for pose in (pull, sweep):
                    check(0 <= pose['wrist_bend'] < 25 and abs(pose['wrist_drop']) < 4,
                          f'{view} wrist folded away from spoon')
                    check(pose['hand_back'] > 0, f'{view} palm rotated toward player')
                check(pull['spoon_depth'] > sweep['spoon_depth'] + .5 and
                      pull['spoon_tilt'] < sweep['spoon_tilt'],
                      f'{view} spoon failed to change depth and tilt on the return stroke')
            end = states['spoon_withdraw']
            check(abs(end['grip_u'] - end['cup_u']) < .30,
                  'handle stretches across the image during withdrawal')
            low = states['spoon_low']
            for axis in ('x', 'y', 'z', 'stance', 'pitch', 'heading'):
                for view in ('spoon_low', 'spoon_side'):
                    for suffix in ('', '_done'):
                        check(abs(states[view+suffix][axis]-states[view+'_ready'][axis]) < .01,
                              view+suffix+' changed '+axis)
            start = states['spoon_low_ready']['eye_z']
            check(start < states['spoon_rising']['eye_z'] < low['eye_z'] and
                  170 < low['eye_z'] < 180 and abs(states['spoon_low_done']['eye_z']-start) < .01,
                  'crouch did not rise and return')

    w = SpoonWalk().wait(.25)
    shared = dict(produce_0=0, produce_1=0, produce_2=0, bunches=0, shared=1,
                  recipe=1, seed_type=0, pot_roots=1, kitchen=False, hud=False)
    # The submerged stroke runs from age 1.045 to 2.04 on a 2.4 second countdown.
    stroke = dict(spoon=True, right_grip='stir', visible_arms=1, spoon_length=56.,
                  spoon_error=(0, .02), finger_gap=(0, .16), cook_time=(.36, 1.355),
                  spoon_depth=(.5, 2.5), spoon_radius=(0, 8.999), spoon_tilt=(.45, .8),
                  spoon_lip_gap=(1.5, 20), broth_lip_gap=(.5, 16), arm_over_broth=False,
                  broth_aim=(.985, 1.001),
                  **shared)
    finished = dict(cook_time=0, cook_voice=False, spoon=False, right_grip='empty', **shared)

    def row():
        return w.at(-837, -2769).aim((-873, -2605, 19))

    for view, x, y in (('close', -40, -3193), ('far', -6, -3108), ('low', 36, -3168),
                       ('side', 72, -3192), ('tall', -6, -3108), ('dawn', 36, -3168)):
        if view != 'close':
            w.reset()
        w.at(2125, 5734).look(65, -22).key('E', 2).wait(.5)
        row().key().wait(1.45)
        morning(w)
        row().key().wait(1.5).key('H')
        w.at(x, y)
        if view in ('low', 'side', 'dawn'):
            w.down('C').wait(.6)
        stance = (105, 107) if view in ('low', 'side', 'dawn') else (170, 172)
        name = f'spoon_{view}'
        w.aim((-6, -3272, 124)).mark(name+'_ready', target=Aim.Pot, stance=stance, hud=False,
                                      produce_0=1, bunches=1, shared=0, recipe=0, pot_roots=0)
        w.key()
        if view == 'tall':
            # The other far approach tests cancellation. Let this one
            # finish and check the last tick before hiding the mesh.
            offscreen = dict(spoon=True, right_grip='stir', grip_v=(1.,10.),
                             cup_v=(1.,10.), cap_v=(1.,10.))
            w.wait(.62).mark('spoon_enter', cook_time=(1.65,1.68), **offscreen)
            w.wait(1.62).mark('spoon_exit', cook_time=(.02,.05), **offscreen)
            w.wait(.42).mark('spoon_tall_done', **finished).key('H')
            continue
        if view == 'side':
            # The cap used to sweep across the eye as the head dropped.
            w.wait(1.16).shot('spoon_side', stance=stance, **stroke)
            # Sample the original problem frame and both sides of it.
            # A visible spoon component alone cannot tell us the grip
            # has gone off the right side of the image.
            w.wait(.92).shot('spoon_clear', stance=stance, cook_time=(.15,.18),
                             spoon=True, right_grip='stir', stir_cap_eye=(16,65),
                             grip_u=(.05,.95), grip_v=(.06,.94), spoon_error=(0,.02))
            w.shot('spoon_withdraw', stance=stance, cook_time=(.12,.14),
                   spoon=True, right_grip='stir', stir_cap_eye=(16,65),
                   grip_u=(.65,.94), grip_v=(.45,.98), cup_u=(.05,.96), cup_v=(.05,.96),
                   stir_grip_eye=(18,65), spoon_error=(0,.02), finger_gap=(0,.16))
            w.mark('spoon_depart', spoon=True, grip_u=(.05,.97), grip_v=(.35,.99),
                   cup_u=(.05,.97), cup_v=(.35,.99))
            w.wait(.03).mark('spoon_lowered', spoon=True, grip_v=(1.,10.), cup_v=(1.,10.))
            w.wait(.49).mark('spoon_side_done', eye_z=(127,129), **finished).up('C').key('H')
            continue
        if view == 'dawn':
            # Change stance twice without losing the spoon, then skip
            # to morning. The spoon clears before the camera eases down.
            w.wait(1.02).up('C').wait(.23).mark('lean_up', stance=(166,172), **stroke)
            w.down('C').wait(.4).key('Escape').mark('lean_paused', menu=0, eye_z=(175,177), **stroke)
            w.down('N').wait(.02).mark('lean_morning', menu=-1, spoon=False, eye_z=(175,177))
            w.up('N').wait(.20).mark('lean_return', eye_z=(162,171), stance=stance)
            w.wait(.20).mark('lean_easing', eye_z=(141,153), stance=stance)
            w.wait(.4).mark('lean_reset', eye_z=(127,129), stance=stance).up('C')
            continue
        if view == 'low':
            w.wait(.4).mark('spoon_rising', stance=stance, spoon=False)
            w.wait(.35).mark('spoon_approach', stance=stance, spoon=True, right_grip='stir',
                             stir_grip_eye=(25,35), spoon_error=(0,.02), finger_gap=(0,.16)).wait(.4)
        else:
            w.wait(1.17)
        w.shot(name, stance=stance, **stroke)
        if view in ('low', 'far'):
            label = 'spoon' if view == 'far' else name
            w.key('Escape').mark(label+'_pause', menu=0, **stroke).wait(.75)
            w.mark(label+'_frozen', menu=0, **stroke).key('Escape')
        else:
            w.key()
        w.wait(.3).shot(name+'_sweep', menu=-1, stance=stance, **stroke)
        if view == 'close':
            w.look(90)
        elif view == 'far':
            w.key('S', .2)
        else:
            w.wait(1).up('C')
        w.mark(name+'_done', **finished).key('H')
    return w
