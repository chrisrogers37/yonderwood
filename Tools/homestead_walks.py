"""One outing on foot, isolated interaction checks and standing views of the farm."""
from interaction_ids import Aim

OPEN = dict(shutters_closed=0, shutters_open=6, shutters_shut=0, bedroom_shut=False,
            bedroom_left=(89.9, 90.1), bedroom_right=(89.9, 90.1))
SHUT = dict(shutters_closed=1, shutters_open=5, shutters_shut=1, bedroom_shut=True,
            bedroom_left=(-.1, .1), bedroom_right=(-.1, .1))
HOME = dict(pail=-1, pail_full=False, bucket_visible=False, bucket_water=False,
            bucket_busy=False, bucket_stream=False, bucket_fill=0, yard_bucket_0=True, yard_bucket_1=True)
GRIP = dict(bucket_visible=True, right_grip='handle', bucket_grip_error=(0, .01), show_can=False)
WATERED = 'Fresh water. I’ll leave the bucket here.'
REACH = dict(shutter_reach=True, visible_arms=2, left_grip='reach', right_grip='reach')
LANDED = dict(climbing=False, ladder_phase=-1, inside=True)
HATCH = (-265, -2650, 395)
TOP = dict(x=-104, y=-2748, z=344, target=Aim.NONE, **LANDED)
BOTTOM = dict(x=-338, y=-2765, z=22, **LANDED)


def approach_window(w):
    return w.go(-82, -2650).look(90, -16)


def climb_to_window(w):
    w.look(95, -3).key().wait(2.85).look(-97, -12)
    return approach_window(w)


def approach_hatch(w):
    return w.go(-126, -2720).aim(HATCH)


def tipping(home):
    # The moving bucket owns its home until it settles. No return cue yet.
    return dict(target=Aim.NONE, bucket_busy=True, hint='', yard_bucket_0=home != 0, yard_bucket_1=home != 1, **GRIP)


def setting_down(home, landed=False, withdrawing=False):
    # A short view arm follows the grip ray beyond its physical reach.
    state = tipping(home)
    del state['bucket_grip_error']
    if not withdrawing:
        state['bucket_ray_error'] = (0., .001)
    if landed:
        state.update(bucket_visible=False, yard_bucket_0=True, yard_bucket_1=True)
    return state


def carrying(home, full):
    return dict(pail=home, pail_full=full, bucket_water=full, bucket_busy=False,
                bucket_stream=False, yard_bucket_0=home != 0, yard_bucket_1=home != 1, **GRIP)


def homestead_walk():
    """Climb to the loft, cross the yard and bring well water back to the barn."""
    from scenarios import Walk

    w = Walk().wait(.8).key('H').option(3, 'Left', 12).close().wait(.4).look(0, -6)
    w.go(-332, -2984).look(27, -10).wait(.5).shot('entry', hud=False, inside=True, timber=True, **OPEN)
    w.go(-338, -2765).look(95, -3).mark('ladder', target=Aim.ClimbLoft).key().wait(2.85)
    w.look(-97, -12).shot('loft', hud=False, **TOP)
    approach_window(w).mark('loft_window', hint='E / Click   Close shutters')
    w.key().wait(.3).shot('loft_reach', hud=False, shutters_open=5, shutters_shut=0, **REACH)
    approach_hatch(w.wait(.6))
    w.shot('loft_closed', hud=False, target=Aim.LeaveLoft, shutters_closed=1, shutters_shut=1, shutters_open=5)
    w.key().wait(2.85).mark('down', **BOTTOM).go(-316, -2984).go(-530, -2984)
    w.go(-557, -1920).go(145, -1880).go(152, -1210).look(0, -2).shot('barn', hud=False, inside=False, timber=False)
    w.go(740, -1210).go(940, -1210).go(940, -1280).look(-90, -42)
    w.shot('pail', hud=False, target=Aim.Pail, **HOME).down('E').wait(.19)
    w.shot('lift', hud=False, right_curl=(.01, .98), bucket_busy=True,
           bucket_u=(.36, .78), bucket_v=(.35, .84), bucket_visible=True,
           right_grip='handle', bucket_ray_error=(0., .001), pail_travel=(0., .01),
           show_can=False).up('E').wait(.8)
    w.shot('carry', hud=False, right_curl=1, **carrying(0, False))

    yard = ((152, -1210), (146, -1880), (-557, -1920), (-547, -3012))
    w.go(904, -1210)
    for step in yard:
        w.go(*step)
    w.go(-1011, -3190).look(180, -25).mark('well', target=Aim.DrawWater, **carrying(0, False))
    w.key().wait(.34).shot('draw', hud=False, bucket_busy=True, bucket_water=True, **GRIP)
    w.wait(.8).shot('filled', hud=False, water_left=0, **carrying(0, True))
    for step in reversed(yard):
        w.go(*step)
    w.go(830, -1210).go(835, -1280).look(-90, -39)
    w.mark('trough', target=Aim.Trough, barn_full=False, **carrying(0, True))
    pour = dict(hud=False, barn_full=False, pasture_full=False, visible_arms=2,
                left_grip='cradle', bucket_stream=True, **tipping(0))
    w.key().wait(.4).shot('pour', bucket_fill=(.001, .2), bucket_tilt=(25, 120), **pour)
    w.wait(.08).shot('tip', bucket_fill=(.2, .8), bucket_tilt=(60, 120), **pour)
    return w.wait(1.55).shot('done', hud=False, barn_full=True, pasture_full=False,
                          hint=WATERED, water_left=0, **HOME)


def homestead_details():
    from scenarios import Walk, flock, pen
    from chamomile_walks import PATCH, BENCH

    # Settle the ewe first so the shelf is usable after returning the spare water.
    w = pen(flock(Walk().wait(.75).key('R'))).wait(1.5)
    can = dict(water=1, water_left=14, can_full=True)
    well = (-1180, -3030)
    w.at(*well).look(-90, -23).mark('can_well', target=Aim.Lake, **HOME).key('E', 2.6).wait(1.6)
    w.mark('can_filled', right_grip='handle', right_skin=(0., .08), right_bend=(0., 22.),
           barn_full=False, pasture_full=False, show_can=True, **can, **HOME)

    # Both cross-trough trips and a refill with nowhere left to pour.
    barn, pasture = (940, -1280), (328, -487)
    for name, home, spot, trough in (('first', 0, barn, (223, -487)),
                                     ('second', 1, pasture, (835, -1280)),
                                     ('spare', 1, barn, (835, -1280))):
        w.at(*spot).look(-90, -42).mark(name + '_bucket', target=Aim.Pail, **HOME)
        w.key().wait(.8).at(*well).look(-90, -23)
        w.mark(name + '_well', target=Aim.DrawWater, **carrying(home, False))
        w.key().wait(1.2).at(*trough).look(-90, -39)
        w.mark(name + '_trough', target=Aim.Trough, **carrying(home, True), **can)
        if name == 'first':
            w.key().down('LeftShift').down('S').wait(.39)
            w.mark('step_away', pasture_full=False, barn_full=False, bucket_stream=False,
                   bucket_fill=(.001, .2), y=(-320, 0), **tipping(home), **can)
            w.up('S').up('LeftShift').wait(1.6)
        elif name == 'second':
            w.key().wait(.54).mark('second_tip', bucket_fill=(.2, .8), bucket_stream=True,
                                   pasture_full=True, barn_full=False, **tipping(home), **can)
            w.wait(1.45)
        else:
            w.key().wait(1.5)
        after = carrying(home, True) if name == 'spare' else HOME
        hint = 'Enough water for today.' if name == 'spare' else WATERED
        w.mark(name + '_result', pasture_full=True, barn_full=name != 'first', hint=hint, **after, **can)
    w.at(*pasture).look(-90, -42).key().wait(.8).mark('wrong_home', **carrying(1, True))
    w.at(*barn).look(-90, -42).mark('return_here', target=Aim.Pail).down('E').wait(.01).up('E')
    w.mark('lower_start', **tipping(1), **can).wait(.22)
    w.mark('lowering', bucket_stream=False, bucket_fill=0, **setting_down(1), **can).wait(.62)
    w.mark('returned', hint='Bucket returned.', barn_full=True, pasture_full=True, show_can=True, **can, **HOME)
    w.at(1100, -1290).look(-90, -27).mark('shelf', sheep='settled', target=Aim.Blanket)
    w.key('H').key().wait(1.15).shot('blanket', hud=False, supply='blanket', carry_wool=True,
                                     folded=False, show_can=False, visible_arms=2,
                                     left_grip='cloth', right_grip='cloth', **HOME).key('H')

    w.reset().at(*PATCH).look(5, -47).key().wait(1.1)
    w.mark('chamomile', chamomile_packed=True, marigold_visible=True, yarrow_visible=True)
    w.at(-1130, -5910).look(0, -46).shot('marigold', target=Aim.Marigold).key().wait(1.1)
    w.mark('gold', marigold_packed=True, marigold_visible=False, yarrow_visible=True, selected=12)
    w.at(-830, -6340).look(0, -44).shot('yarrow', target=Aim.Yarrow).key().wait(1.1)
    herbs = dict(marigold_packed=True, marigold_visible=False, yarrow_packed=True, yarrow_visible=False)
    w.key('Q').shot('satchel', satchel=True, pockets=3, selected=13, **herbs).key('Q')
    w.at(*BENCH).look(0, -35).key().wait(1.1)
    w.mark('drying', timber=True, chamomile_placed=True, chamomile_packed=False, pockets=2, **herbs)

    w.at(164, -2683).go(440, -2683).look(-65, -24).mark('patio', inside=False, z=11)
    w.go(164, -2683).mark('back', inside=True, z=22)
    w.at(114, -3744).look(-102, -12).mark('open', hint='E / Click   Close shutters', **OPEN)
    w.option(21, 'Enter').key('F').close().wait(.3)
    w.shot('remap', use_key='F', hint='F / Click   Close shutters', **OPEN)
    w.key('F').wait(.3).shot('reach', bedroom_left=(20, 70), bedroom_right=(20, 70), **REACH)
    w.wait(.6).shot('closed', shutter_reach=False, hint='F / Click   Open shutters', **SHUT)
    # Check immediately, before a stale pair of leaves would have time to swing back.
    w.option(23, 'Enter').mark('restart', pockets=0, marigold_visible=True, yarrow_visible=True, **OPEN)
    return w.at(114, -3744).look(-102, -12).shot('reopened', use_key='F',
                                                hint='F / Click   Close shutters', **OPEN)


def homestead_views():
    from scenarios import Walk

    w = Walk().wait(.8).key('H').option(3, 'Left', 12).close().wait(.4)
    for name, x, y, yaw, pitch in (
        ('cottage', -1660, -2560, -18, 2), ('window', -285, -2935, 43, -9),
        ('bedroom', 172, -3494, -115, -10), ('patio', 725, -2520, -148, -12),
        ('barnyard', -883, -1620, 12, -3), ('aisle', 621, -1210, 0, -8),
        ('woods', -1570, -5220, -54, -18), ('flowers', -1160, -5800, -47, -16),
        ('kitchen_herbs', -214, -2710, 90, 10), ('threshold', -729, -2970, -3, -29),
        ('barn_straw', 386, -1210, 0, -29), ('herb_bench', 840, -1930, -27, -19),
    ):
        w.at(x, y).look(yaw, pitch).wait(.6).shot(name, preview=12, hud=False, resolution='1920x1080')
    return w
