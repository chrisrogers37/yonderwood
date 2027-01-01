"""Contact, interruption and release with normal controls and the HUD off."""
from interaction_ids import Aim


def hands_stress():
    from probe import check
    from touch_checks import held
    from scenarios import Walk, morning, ROW0, STEP, PLACE

    class ContactWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for start, end, fields in (
                    ('dip_pause', 'dip_wait', ('can_rim', 'can_dip', 'fill_level', 'can_water_top')),
                    ('pull_pause', 'pull_wait', ('hand_age', 'right_curl', 'picked')),
                    ('stir_pause', 'stir_wait', ('cook_time', 'broth_turn', 'spoon_depth')),
                    ('shelf_pause', 'shelf_wait', ('hand_age', 'blue_a_y', 'blue_a_z'))):
                for key in fields:
                    check(abs(states[start][key]-states[end][key]) < .001, start+' changed '+key)
            check(states['h_curl']['right_curl'] > states['h_reach']['right_curl'], 'stems grasped early')
            release = [states[label]['right_curl'] for label in
                       ('h_latch', 'h_unhook', 'h_relax', 'h_let_go')]
            check(release[0] > .75 and release[-1] < .05 and
                  all(0 < a-b <= .45 for a,b in zip(release, release[1:])),
                  'latch fingers snapped open')
            check(states['h_lift']['blue_a_z'] > states['h_shelf']['blue_a_z'], 'lift must clear shelf')
            check(states['h_stir_b']['broth_turn'] > states['h_stir_a']['broth_turn'], 'broth is still')
            check(abs(states['h_stir_b']['spoon_tilt']-states['h_stir_a']['spoon_tilt']) > .01,
                  'angle of spoon unchanged')
            for name, state in states.items():
                check(state['visible_arms'] <= 2, name+' overlapping arms')
                if state['spoon']:
                    check(state['wrist_bend'] < 25 and abs(state['wrist_drop']) < 4.,
                          name+' wrist folded under spoon')
                    check(state['right_grip']=='stir' and abs(state['spoon_length']-56.)<.01 and
                          state['spoon_error'] < .02 and state['finger_gap'] < .16, name+' lost spoon')

    w=ContactWalk().wait(.65).key('H')
    w.at(2125,5734).look(65,-22).down('E').wait(.26)
    w.shot('h_lower', hud=False, fill_level=0, can_dip=(.35,.65), water=0)
    w.wait(.6).shot('h_dip', can_dip=1, can_rim=(66,69.99), can_shore=(-250,-75), can_water_top=(69,69.64),
                    can_ripple=True, fill_level=(.05,.55), handle_error=(0,.01))
    w.key('Escape').mark('dip_pause',menu=0).wait(.34).mark('dip_wait',menu=0)
    w.up('E').key('Escape').wait(.85).mark('h_spill',water=0,can_dip=0,fill_level=0)
    w.down('E').wait(.82)
    morning(w).up('E').wait(.25).mark('h_next_day',water=0,fill_level=0,can_dip=0)
    w.down('C').look(74,-32).wait(.45).down('E').wait(1.31)
    w.shot('h_fill',water=0,can_rim=(66,69.99),can_water_top=(69,69.64),can_ripple=True,fill_level=(.6,1.))
    w.wait(.53).up('E').shot('h_heavy',water=1,can_dip=(.15,.8),fill_level=1)
    w.up('C').wait(.8).mark('h_lake_done',can_dip=0,can_ripple=False,water_left=14)
    w.at(-837,-2769).aim(ROW0).key().wait(.55)
    w.shot('h_pour',pour_row=0,splash=True,handle_error=(0,.01)).wait(.83)
    for frame in ('h_lower', 'h_dip', 'h_fill', 'h_heavy', 'h_pour'):
        w.expected[frame].update(held('right', 'upright'), right_grip='handle',
                                 right_curl=1., right_bend=(0., 22.), handle_error=(0., .01),
                                 can_axis=(.80 if frame == 'h_pour' else .999, 1.00001))
    morning(w).aim(ROW0).key().down('S').wait(.15).up('S').wait(.6)
    w.mark('h_leave',picked=0,bed_0='ripe',hand_age=0)
    w.at(-837,-2769).aim(ROW0).wait(.32).key()
    w.shot('h_reach',picked=0,bed_0='ripe',contact=False)
    w.key('Escape').mark('pull_pause',menu=0).wait(.4).mark('pull_wait',menu=0)
    w.key('Escape').wait(.12).shot('h_curl',picked=0,contact=False,right_grip='stalk',stem_error=(0,.08))
    w.wait(.18).shot('h_root',picked=1,contact=True,bed_0='bare',stem_error=(0,.08))
    w.key().wait(.13).shot('h_basket',picked=1,sown=0,stem_error=(0,.08),right_curl=(.05,.34))
    w.wait(.16).mark('h_can_low',right_grip='handle',right_height=(-80,-53),handle_error=(0,.01))
    w.wait(.13).shot('h_can_return',right_grip='handle',right_height=(-53,-30),handle_error=(0,.01))
    w.wait(.26).mark('h_gathered',picked=1,bunches=1,held_crop=0,
                     right_grip='handle',right_height=(-25,-15),handle_error=(0,.01))

    w.at(*STEP).aim((-424,-2944,135)).wait(.3).mark('h_latch_aim',target=Aim.Door)
    w.key().shot('h_latch_reach',door_uses=0,door_angle=0)
    w.wait(.1).shot('h_latch',door_uses=1,right_grip='latch',door_angle=(0,.16),
                  latch_error=(0,.05),latch_press=(-30,-22))
    w.shot('h_unhook',door_uses=1,right_grip='latch',latch_error=(0,.05))
    w.shot('h_relax',door_uses=1,right_grip='latch',latch_error=(0,.05))
    w.shot('h_let_go',door_uses=1,right_grip='latch',latch_error=(5,25))
    w.key().wait(.46).mark('h_open',door_angle=1,door_uses=1)
    w.enter().go(-78,-3030).go(-6,-3154).aim((-6,-3272,124)).wait(.32)
    w.key().wait(.4).shot('h_slices',pot_roots=0,toss=1,shared=1,bunches=0)
    mid=dict(spoon=True,spoon_depth=(.5,2.5),spoon_radius=(0,9),pot_roots=1)
    w.wait(.64).shot('h_stir_a',**mid)
    w.key('Escape').mark('stir_pause',menu=0).wait(.4).mark('stir_wait',menu=0)
    w.key('Escape').wait(.35).shot('h_stir_b',**mid)
    w.wait(.86).mark('h_soup',cook_time=0,shared=1,spoon=False)

    w.go(-95,-2984).go(-304,-2984).shelf().wait(.2).key().look(-90)
    w.wait(.45).mark('h_miss',bowl_a=0,carried=False,invites=0)
    w.aim((-215,-2570,154)).do('pointer',.5,.5).key('LeftMouseButton').wait(.19)
    w.shot('h_shelf',bowl_a=0,blue_a_z=154,contact=False,right_grip='rim',left_grip='empty')
    w.key('Escape').mark('shelf_pause',menu=0).wait(.4).mark('shelf_wait',menu=0)
    w.key('Escape').wait(.05).shot('h_tip',contact=True,carried=True,right_grip='rim',
                                      left_grip='empty',bowl_right=(0,.02))
    w.wait(.21).shot('h_lift',contact=True,carried=True,visible_arms=2)
    w.wait(.45).shot('h_carry',left_grip='cradle',right_grip='rim',carried=True,
                         bowl_left=(0,.02),bowl_right=(0,.02))
    w.key().wait(.86).shot('h_return',bowl_a=0,blue_a_z=154,visible_arms=0)
    w.take().table(1).key().wait(.21).shot('h_lower_bowl',carried=True,invites=0)
    w.wait(.29).shot('h_release',carried=False,blue_a_z=104,bowl_a=3,invites=0)
    w.wait(.3).take().table(1).key().mark('h_occupied',bowl_b=1,invites=0)
    w.table(0).aim(PLACE[0]).key().mark('h_almost',invites=0,carried=True)
    w.key().wait(.65).shot('h_two',invites=1,carried=False,bowl_b=2,blue_b_z=104)
    w.reset().enter().shelf().down('C').wait(.58).aim((-215,-2570,154))
    w.key().wait(.36).shot('h_low',carried=True,right_grip='rim',bowl_right=(0,.02))
    w.up('C').look(-95,-15).wait(.6).mark('h_turn',carried=True,hand_age=0,
                                      left_grip='cradle',right_grip='rim',bowl_left=(0,.02))
    return w.reset().mark('h_fresh',invites=0,picked=0,hand_age=0,water=0,door_uses=0)
