"""Isolated kitchen edge cases using real interaction inputs at fixture starts."""
from interaction_ids import Aim


def kitchen_choices():
    from probe import check
    from scenarios import (Walk, morning, CHAIR, SHELF, PLACE, SEEDS, SEATED,
                           VEGETABLES, EMPTY_TABLE, NEW_LUNCH, NO_SEEDS,
                           OVERNIGHT, ON_BOARD, IN_PACK)

    class KitchenWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            check(states['mix_pause']['cook_time'] == states['mix_frozen']['cook_time'],
                  'Stirring advanced while paused')
            check(states['mix_pause']['object_audio'] == states['mix_frozen']['object_audio'] > 0,
                  'Cooking audio changed while paused')
            for name, state in states.items():
                count = sum(state[f'produce_{i}'] for i in range(3))
                check(count == state['bunches'], f'{name} satchel count differs from crops')

    w = KitchenWalk().wait(.25)

    def row(n):
        return w.at(-837, -2769 + 118*n).aim((-873, -2605 + 118*n, 19))

    def harvest(rows):
        for index, n in enumerate(rows):
            if index % 2 == 0:
                w.at(2125, 5734).look(65, -22).key('E', 2).wait(.5)
            row(n).key().wait(1.45)
        morning(w)
        for n in rows:
            row(n).key().wait(1.25)

    def pot():
        return w.at(-6, -3154).aim((-6, -3272, 124))

    def click(y):
        return w.do('pointer', 260/1280, y/720).key('LeftMouseButton')

    harvest(range(4))
    full = dict(produce_0=2, produce_1=1, produce_2=1, shared=0, bunches=4,
                recipe=0, seed_type=-1, **NO_SEEDS)
    pot().key().key('Down').shot('mix_choose', kitchen=True, kitchen_pick=1, **full)
    w.do('pointer', 260/1280, 478/720).down('LeftMouseButton').wait(.1)
    w.do('pointer', 384/1280, 140/720).up('LeftMouseButton').wait(.1)
    w.mark('mix_drag_off', kitchen=True, kitchen_pick=1, **full)
    w.key('Escape').mark('mix_cancel', kitchen=False, cook_time=0, **full)
    w.key().key('Down').key('Enter').wait(.29)
    turnip = dict(produce_0=2, produce_1=0, produce_2=1, shared=1, bunches=3,
                  recipe=2, seed_type=1, **OVERNIGHT)
    w.shot('mix_toss', kitchen=False, toss=2, pot_roots=0, **turnip)
    w.wait(.58).key().shot('mix_stir', spoon=True, toss=0, pot_roots=2, kitchen=False, **turnip)
    w.key('Escape').mark('mix_pause', menu=0, spoon=True).wait(.75)
    w.mark('mix_frozen', menu=0, spoon=True, **turnip).key('Escape').key('S', .22)
    w.mark('mix_walk_away', cook_time=0, spoon=False, object_audio=0, cook_voice=False, pot_roots=2, **turnip)

    pot().key()
    click(326).shot('mix_disabled', kitchen=True, kitchen_pick=0, **turnip)
    w.key('Enter').wait(2.6).mark('mix_pair', pot_roots=3, recipe=3, seed_type=1,
                                 produce_0=1, produce_1=0, produce_2=1, shared=2, bunches=2)
    w.key()
    mixed = dict(recipe=7, seed_type=1, shared=4, bunches=0,
                 produce_0=0, produce_1=0, produce_2=0)
    click(478).wait(.29).shot('mix_last', toss=5, pot_roots=3, kitchen=False, **mixed)
    w.wait(2.6).key().shot('mix_pot', pot_roots=7, cook_time=0, **mixed, **OVERNIGHT)

    for slot in range(2):
        w.at(-300, -2648).aim(SHELF).key().wait(.87)
        w.at(PLACE[slot][0], -2850).aim(PLACE[slot]).key().wait(.8)
    w.at(-280, -2750).aim(CHAIR).wait(11).mark('mix_waiting', **SEATED, **EMPTY_TABLE)
    served = dict(served_recipe=7, bowl0_roots=7, bowl1_roots=7, at_supper=True,
                  **mixed, **SEATED, **VEGETABLES)
    w.key().wait(1.45).shot('mix_bowls', kitchen_reply=False, **served)
    w.wait(2).shot('mix_reply', kitchen_reply=True, hud=True, **served)
    w.wait(2).key().wait(.6).aim(CHAIR).key().wait(1.2)
    w.mark('mix_return', kitchen_reply=False, supper_seconds=4.4, **served)
    w.key().wait(.6)
    morning(w).mark('mix_first_dawn', window_mark=2, **mixed, **ON_BOARD)
    morning(w).at(-295, -3160).aim(SEEDS)
    w.shot('mix_missed', window_mark=2, target=Aim.Seeds, **mixed, **ON_BOARD, **NEW_LUNCH)
    w.key().wait(1.15).key().key('Q').key('Enter').wait(.6)
    w.shot('mix_kept', held_mark=2, seed_preview=True, **mixed, **IN_PACK)
    morning(w).mark('mix_once', window_mark=0, **mixed, **IN_PACK)

    # A different first crop earns its packet even if both places stay empty.
    w.reset().mark('mix_reset', recipe=0, seed_type=-1, **NO_SEEDS)
    harvest([2])
    w.option(18, 'Left', 8).option(3, 'Left', 4).close().key('H')
    w.at(-78, -3030).aim((-6, -3272, 155)).wait(.7).shot('mix_hearth', hud=False, preview=20)
    pot().key().wait(1.3).mark('mix_muted', volume=0, spoon=True, cook_voice=False, object_audio=0)
    w.wait(1.3).mark('mix_skip', recipe=4, shared=1, invites=0, **OVERNIGHT)
    morning(w).at(-295, -3160).aim(SEEDS)
    return w.shot('mix_no_supper', window_mark=4, seed_type=2, invites=0,
                  **EMPTY_TABLE, **ON_BOARD, **NEW_LUNCH)
