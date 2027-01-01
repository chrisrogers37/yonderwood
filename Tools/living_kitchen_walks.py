"""Carry a radish and a golden beet home, choose supper and come back at dawn."""
from interaction_ids import Aim


def living_kitchen():
    from scenarios import Walk, his_chair
    from living_garden_walks import installed_garden
    w = installed_kitchen(installed_garden(Walk().wait(.65)))
    # A late contribution changes the pot, never a plate already served.
    w.go(-194, -2984).go(-78, -3030).go(-6, -3154).aim((-6, -3272, 124)).key().wait(2.6)
    w.mark('k_later', recipe=5, served_recipe=4, pot_roots=5, seed_type=2, bunches=0)
    his_chair(w.go(-95, -2984).go(-300, -2984)).key().wait(1.55)
    return w.mark('k_again', recipe=5, served_recipe=4, bowl0_roots=4, bowl1_roots=4,
                  at_supper=True, kitchen_reply=False, seed_type=2, supper_seconds=4.4)


def installed_kitchen(w):
    """Continue the garden route on foot. Keep one bunch for the entire visit."""
    from scenarios import (STEP, SEEDS, morning, his_chair, SEATED, VEGETABLES,
                           NO_SEEDS, OVERNIGHT, NEW_LUNCH, ON_BOARD, IN_PACK)

    beet_row = (-873, -2369, 19)
    w.go(-837, -2533).aim(beet_row).key().wait(1.45)
    w.mark('k_water', garden_row=2, water_left=0, bed_2='wet', produce_0=1)
    morning(w).aim(beet_row).key().wait(1.2).key('H')
    basket = dict(produce_0=1, produce_1=0, produce_2=1, bunches=2, shared=0,
                  recipe=0, seed_type=-1, **NO_SEEDS)
    w.shot('k_beets', hud=False, held_crop=2, **basket)
    w.go(-837, -2769).go(*STEP).enter().go(-78, -3030).aim((-6, -3272, 155))
    w.wait(.7).shot('k_hearth', inside=True, hud=False, **basket)
    w.go(-6, -3154).aim((-6, -3272, 124)).wait(.5)
    w.shot('k_kettle', target=Aim.Pot, pot_roots=0, **basket)
    w.key().key('Down').shot('k_choose', kitchen=True, kitchen_pick=2, **basket)
    w.key('Escape').mark('k_cancel', menu=-1, kitchen=False, cook_time=0, **basket)
    w.key().do('pointer', 260/1280, 406/720).key('LeftMouseButton')
    kept = dict(produce_0=1, produce_1=0, produce_2=0, bunches=1, shared=1,
                recipe=4, seed_type=2, kitchen=False)
    w.wait(.4).shot('k_toss', toss=4, left_grip='basket', visible_arms=1, hud=False,
                     cook_voice=True, **kept, **OVERNIGHT)
    w.wait(.88).shot('k_stir', spoon=True, right_grip='stir', spoon_error=(0, .02),
                      pot_roots=4, toss=0, cook_voice=True, hud=False, **kept)
    w.key().wait(1.5).shot('k_simmer', spoon=False, pot_roots=4, cook_time=0,
                            cook_voice=False, hud=False, **kept)
    w.go(-95, -2984).go(-304, -2984).take().set(1).take().set(0).go(-300, -2984)
    w.look(28, -14).wait(12).shot('k_table', hud=False, **kept, **SEATED)
    w.option(4, 'Right', 3).option(4, 'Enter').close().wait(.65)
    w.shot('k_candles', hud=False, **kept, **SEATED)
    meal = dict(at_supper=True, served_recipe=4, bowl0_roots=4, bowl1_roots=4,
                **kept, **SEATED, **VEGETABLES)
    his_chair(w).key().wait(1.56).shot('k_bowls', hud=False, **meal)
    w.wait(.62).shot('k_glance', hud=False, **meal)
    w.wait(.6).shot('k_dip', crust=True, hud=False, **meal)
    w.key('H').wait(.32).shot('k_reply', kitchen_reply=True, hud=True,
                              kitchen_line='Etta: Look at the gold in those beets!', **meal)
    w.key('H').wait(.6).shot('k_nod', hud=False, kitchen_reply=False, right_height=(-20, -8), **meal)
    w.wait(2).look(0, -20).shot('k_supper', hud=False, supper_seconds=4.4, **meal, **OVERNIGHT)
    w.key().wait(1.5).go(-300, -2890).go(-300, -2984).go(-194, -2984).go(-260, -3152)
    morning(w).aim(SEEDS).wait(.5)
    w.shot('k_morning', target=Aim.Seeds, hud=False, window_mark=4, **kept, **NEW_LUNCH, **ON_BOARD)
    w.go(-295, -3160).aim(SEEDS).shot('k_mark', hud=False, window_mark=4, **kept, **ON_BOARD)
    w.key().wait(1.1).key('H').key('Q').do('pointer', 348/1280, 214/720).key('LeftMouseButton')
    w.shot('k_packet', satchel=True, selected=6, pockets=2, window_mark=0, **kept, **IN_PACK)
    w.key('Enter').wait(.7).key('H').look(34, -13).wait(.3)
    w.shot('k_hand', satchel=False, hud=False, held_mark=4, seed_preview=True, **kept, **IN_PACK)
    return w.key('H').mark('k_finish', hud=True, **kept, **IN_PACK, **NEW_LUNCH)
