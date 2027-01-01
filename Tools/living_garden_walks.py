"""Walk from the doorstep to a first harvest without fixture starts."""
from interaction_ids import Aim


def living_garden():
    from scenarios import Walk
    return installed_garden(Walk().wait(.65))


def installed_garden(w):
    """Begin a fresh outing with the HUD visible and leave reset to the caller."""
    from scenarios import GARDEN_START, STEP, fill_at_lake, morning, near_row

    w.mark('lg_start', hud=True, inside=False, wet_0=0, water_left=0, produce_0=0,
           **GARDEN_START)
    fill_at_lake(w.key('R')).key('R').key('H')
    near_row(w).wait(.45).shot('lg_before', hud=False, target=Aim.Garden, garden_row=0,
                               bed_0='dry', wet_0=0, water_left=14, can_full=True)

    # At 30 fps these waits take 2 + 14 frames. Move between the third and
    # fourth drops, without inserting a screenshot delay before the interruption.
    w.down('E').wait(.055).up('E').wait(.455)
    w.mark('lg_interrupt', pour_row=0, wet_0=3, water_left=11).key('S', .16)
    partial = dict(wet_0=3, water_left=11, pour_row=-1, watered=0, bed_0='dry', bed_1='dry')
    near_row(w).wait(.45).shot('lg_partial', hud=False, **partial)
    w.go(*STEP).enter().look(-30, -8).wait(1).mark('lg_inside', inside=True, **partial)
    near_row(w.go(*STEP)).wait(.45).shot('lg_return', inside=False, crossings=2,
                                         hud=False, target=Aim.Garden, garden_row=0, **partial)

    w.do('pointer', .5, .5).key('LeftMouseButton').wait(.54)
    w.shot('lg_pour', hud=False, pour_row=0, wet_0=(4, 6), bed_0='dry', watered=0,
           below_rose=(3,16), splash=True, handle_error=(0,.01))
    w.wait(1.5).shot('lg_complete', hud=False, pour_row=-1, wet_0=7, water_left=7,
                     watered=1, pours=1, bed_0='wet', bed_1='dry')
    morning(w).wait(.5).shot('lg_ripe', hud=False, bed_0='ripe', bed_1='dry',
                             clock=(31, 31.1), water_left=7, produce_0=0)

    harvest = dict(bed_0='bare', wet_0=0, picked=1, produce_0=1, bunches=1, water_left=7)
    w.key().wait(1.1).mark('lg_picked', **harvest)
    w.key('H').key('Q').shot('lg_pack', satchel=True, selected=3, pockets=2, **harvest)
    w.key('Enter').wait(.8).key('H').look(103, -14).wait(.4)
    w.shot('lg_hand', hud=False, satchel=False, held_crop=0, visible_crops=1, pocket_preview=3, **harvest)
    return w.key('H').mark('lg_end', hud=True, invites=0, **harvest)


def garden_return():
    """Isolated probes for interruptions, mixed harvests, light and controls."""
    from scenarios import Walk, morning, GARDEN_START
    from probe import check

    class ReturnWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for name, s in states.items():
                for row in range(8):
                    check(s[f'wet_{row}'] == s[f'shown_wet_{row}'], f'{name}: stale soil in row {row}')
                check(s['produce_0'] + s['produce_1'] + s['produce_2'] == s['bunches'],
                      f'{name}: crop count differs from the satchel')
            check(abs(states['mallow']['bee_height'] - states['foraging']['bee_height']) > .1,
                  'Bee did not leave its flower')
            for field in ('wet_0', 'water_left', 'pour_animation', 'bee_height'):
                check(states['mid_pause'][field] == states['pause_held'][field], f'{field} changed during pause')

    w = ReturnWalk().wait(.25)
    def row(n):
        return w.at(-837, -2769 + 118*n).aim((-873, -2605 + 118*n, 19))

    def lake():
        return w.at(2125, 5734).look(65, -22).key('E', 2).wait(.5)

    w.key('H').at(-950,-2755).aim((-1038,-2693,98))
    w.shot('mallow', garden_bee=True, hud=False).wait(1.68).shot('foraging', garden_bee=True)
    w.at(-882,-2895).look(126,-17).shot('garden_gate', garden_bee=True)
    w.at(-940,-2695).aim((-725,-2546,71)).shot('fork_detail', garden_bee=True)
    w.option(3,'Left',4).close().wait(.5).shot('garden_night', garden_bee=False, preview=20)
    w.option(3,'Right',4).close().key('H')
    lake().mark('away', water_left=14, garden_bee=False)
    row(0).key().wait(.28).key('Escape').mark('mid_pause', menu=0, wet_0=(1,3), splash=True,
                                             below_rose=(1,16), handle_error=(0,.01))
    w.wait(.7).mark('pause_held', menu=0).key('Escape').key('S',.2).wait(.6)
    w.mark('stopped', wet_0=(2,4), watered=0, can_full=False, splash=False, pour_row=-1)
    w.key('Q').shot('partial_can', satchel=True, selected=8).key('Q')
    # A partly used can must be eligible for a top-up even at > half full.
    lake().mark('top_up', water_left=14, water=2)
    morning(w)
    row(0).shot('next_day_partial', bed_0='dry', wet_0=(2,4), water_left=14, watered=0)
    w.key().wait(1.35).mark('resumed', wet_0=7, water_left=(9,11), watered=1)
    row(1).key().wait(1.35).mark('second_done', wet_1=7, water_left=(2,4), watered=2)
    row(2).key().wait(1.4).mark('empty_midway', wet_2=(2,4), bed_2='dry', water_left=0,
                                 pour_row=-1, watered=2, splash=False)
    lake()
    row(2).key().wait(1.35).mark('third_done', wet_2=7, watered=3)
    row(3).key().wait(1.35).mark('four_done', wet_3=7, watered=4)
    morning(w).at(-810,-2804).look(129,-24).key('H').shot('ripe_plot', hud=False, bed_3='ripe')
    w.key('H')
    for n in range(4):
        row(n).key().wait(1.2).mark(f'root_{n}', picked=n+1, held_crop=n%3, last_row=n)
    mixed = dict(produce_0=2, produce_1=1, produce_2=1, bunches=4, pockets=4)
    w.key('Q').key('Up').shot('radish_card', satchel=True, selected=3, **mixed)
    w.key('Right').shot('turnip_card', satchel=True, selected=9, **mixed)
    w.key('Enter').wait(.7).shot('turnip_hand', held_crop=1, visible_crops=1, pocket_preview=9, **mixed)
    w.key('Q').do('pointer',524/1280,214/720).key('LeftMouseButton')
    w.shot('beet_card', selected=10, **mixed)
    w.do('pointer',964/1280,510/720).key('LeftMouseButton').wait(.68)
    w.shot('beet_hand', held_crop=2, visible_crops=1, pocket_preview=10, **mixed)
    w.key('Q').key('Left').key('Left').key().wait(.65).shot('radish_hand', held_crop=0, visible_crops=1, **mixed)
    w.at(-6,-3154).aim((-6,-3272,124)).key().do('pointer',260/1280,478/720).key('LeftMouseButton').wait(2.6)
    w.mark('in_pot', shared=4, bunches=0, held_crop=-1, visible_crops=0, pockets=1)
    row(0).key().wait(1.2).key().wait(.25)
    return w.reset().mark('reset_mid_pour', wet_0=0, water_left=0, pour_row=-1, splash=False,
                          satchel=False, **GARDEN_START)
