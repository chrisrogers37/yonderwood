"""Exercise authored supports with controller input. Keep fixture jumps out of the main trip."""
from interaction_ids import Aim
from homestead_walks import HOME, WATERED, carrying
from probe import check

ONE_EACH = dict(copies_0=1, copies_1=1)
STAND = (-1064, -3005)
BACK = (-1064, -3245)
WELL = (-1180, -3030)
BARN = (940, -1280)
PEN = (328, -487)
MOUSE = 'LeftMouseButton'
TAKE = dict(target=Aim.PailRest, offer_ready=True, offer_verb='Take the bucket')
LEAVE = dict(target=Aim.PailRest, offer_ready=True, offer_verb='Set down the bucket')
BLOCKED = dict(offer_ready=False, offer_verb='')
PARKED = dict(stored_0=True, rest_water_0=True, rest_yard_0=2, rest_error_0=0.,
              stored_1=False, rest_water_1=False, rest_yard_1=1, **HOME)
FRESH_PAILS = dict(stored_0=False, stored_1=False, rest_water_0=False, rest_water_1=False,
                   rest_yard_0=0, rest_yard_1=1, barn_full=False, pasture_full=False, **HOME)


def click(w, x=.5):
    return w.do('pointer', x, .5).key(MOUSE)


def installed_pail(w):
    w.at(*BARN).look(-90, -42).key().wait(.8).at(*WELL).look(-90, -23).key().wait(1.2)
    w.at(*STAND).look(-90, -44).mark('stand_ready', **LEAVE, **carrying(0, True))
    click(w).wait(1.).look(-90, -39).shot('well_pail', hud=True, **TAKE, **ONE_EACH, **PARKED)
    w.at(*BACK).look(90, -39).key().wait(.85)
    return w.mark('same_pail', rest_water_0=False, **ONE_EACH, **carrying(0, True))


def free_hand_walk():
    from scenarios import Walk, morning, near_row

    class Trip(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for label in self.expected:
                state = states[label]
                for key in ONE_EACH:
                    check(state[key] == 1, label + ': missing or doubled ' + key)
            for key in ('clock_seconds', 'base_gap', 'home_sound_left', 'right_curl'):
                check(states['pause'][key] == states['held'][key], 'Pause changed ' + key)

    # Walk from the doorstep to the barn and back. Use the can after parking
    # the full bucket. Return around the other end of the stand.
    w = Trip().wait(.75).key('R')
    lane = [(-547, -3012), (-557, -1920), (146, -1880), (152, -1210), (904, -1210)]
    for step in lane:
        w.go(*step)
    w.go(*BARN).look(-90, -42).shot('barn_pail', target=Aim.Pail, **FRESH_PAILS)
    w.key().wait(.8).shot('empty', **carrying(0, False))
    for step in reversed(lane):
        w.go(*step)
    w.go(-1011, -3190).look(180, -25).shot('well', target=Aim.DrawWater, offer_verb='Fill bucket at well')
    w.key().wait(1.2).shot('filled', target=Aim.DrawWater, **BLOCKED, **carrying(0, True))
    w.go(-940, -3180).go(-940, -3005).go(*STAND).look(-90, -44)
    w.shot('ring', hud=True, hint='', **LEAVE, **carrying(0, True))
    w.down('E').wait(.01).up('E').wait(.21)
    w.shot('lower', stored_0=True, bucket_visible=True, bucket_water=True,
           rest_water_0=False, right_curl=1., bucket_ray_error=(0., .001))
    w.wait(.2).shot('contact', right_curl=1., base_gap=0., visible_pails=1,
                     rest_water_0=True, bucket_visible=False, bucket_busy=True)
    w.wait(.5).look(-90, -39).shot('waiting', **PARKED, **TAKE)
    w.go(*WELL).look(-90, -23).mark('can', target=Aim.Lake, **PARKED).key('E', 2.6).wait(1.6)
    w.go(-1064, -2980)
    near_row(w).key().wait(1.6).shot('tended', watered=1, bed_0='wet', **PARKED)
    w.go(-940, -3005).go(-940, -3245).go(*BACK).look(90, -39)
    w.shot('other_side', **PARKED, **TAKE)
    click(w).wait(.84).shot('recovered', stored_0=True, rest_water_0=False, **carrying(0, True))
    w.go(-940, -3245)
    for step in lane[:-1]:
        w.go(*step)
    w.go(830, -1210).go(835, -1280).look(-90, -39)
    w.shot('barn_offer', target=Aim.Trough, offer_verb='Pour water into trough', **carrying(0, True))
    w.key().wait(.4).shot('pour', bucket_stream=True, left_grip='cradle', stored_0=False)
    w.key().wait(1.65).shot('done', barn_full=True, pasture_full=False, hint=WATERED,
                            rest_yard_0=0, rest_yard_1=1, rest_water_0=False, **HOME)

    # Refuse a second pail at the occupied stand. Its manual return must
    # preserve the second load independently of the water already parked.
    installed_pail(w.reset())
    w.key().wait(.95).mark('replaced', **PARKED)
    w.at(*PEN).look(-90, -42).key().wait(.8).at(*WELL).look(-90, -23).key().wait(1.2)
    occupied = dict(target=Aim.PailRest, rest_water_0=True, stored_0=True, stored_1=True,
                    rest_water_1=False, **BLOCKED, **carrying(1, True))
    w.at(*STAND).look(-90, -39).key().mark('occupied', **occupied)
    click(w).mark('still_occupied', **occupied)
    w.at(*PEN).look(-90, -42).key().wait(.95)
    w.shot('both_full', stored_0=True, stored_1=True, rest_water_0=True, rest_water_1=True, **HOME)
    w.key().wait(.8).mark('manual_lift', rest_water_0=True, **carrying(1, True))
    w.at(223, -487).look(-90, -39).key().wait(2.1)
    w.shot('pasture', rest_water_0=True, stored_1=False, pasture_full=True, barn_full=False, **HOME)
    w.at(-1064, -3045).look(-90, -49).mark('before_miss', water=0, **TAKE, **PARKED)
    w.do('pointer', .96, .5).down(MOUSE).wait(2.05)
    w.mark('missed_well', doing=Aim.NONE, water=0, show_can=False, **PARKED).up(MOUSE).wait(.08)
    click(w).wait(.85).mark('after_miss', water=0, **carrying(0, True))
    w.key().wait(.95).mark('before_dawn', **PARKED)
    morning(w).mark('dawn', **FRESH_PAILS)

    # The other ID can use this stand empty, too. Ignore drag and missed
    # clicks, then use the new key with the overlay hidden.
    w.at(*PEN).look(-90, -42).key().wait(.8).at(*STAND).look(-90, -44)
    w.do('pointer', .5, .5).down(MOUSE).wait(.16).do('axis', 'MouseX', 100).wait(.2)
    w.mark('dragging', drag=True, pail=1).up(MOUSE).wait(.2).look(-90, -44)
    click(w, .96).mark('miss', **LEAVE, **carrying(1, False))
    w.option(21, 'Enter').key('F').close().wait(.35).key()
    w.shot('remapped', use_key='F', hud=True, **LEAVE, **carrying(1, False))
    w.key('H').key('F').key('F').key('Escape').mark('pause', menu=0, bucket_busy=True)
    w.wait(.66).mark('held', menu=0, bucket_busy=True).key('Escape').do('look', 90, -15)
    w.wait(.3).mark('turned', rest_yard_1=2, stored_1=False, rest_water_1=False)
    w.wait(.68).look(-90, -39).shot('empty_stand', hud=False, rest_yard_1=2, rest_water_1=False,
                                    **TAKE, **HOME)
    click(w).wait(.85).mark('hidden_lift', hud=False, **carrying(1, False))
    w.key('F').wait(.5).do('look', 120, -5).wait(.55).mark('released', rest_yard_1=2, **HOME)
    return w.key('H').reset().mark('restart', **FRESH_PAILS)
