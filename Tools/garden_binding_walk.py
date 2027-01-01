"""Exercise garden component lifetimes through the normal controls at fixed tick."""


def garden_binding_walk():
    from probe import check
    from scenarios import Walk, GARDEN_START, morning

    class GardenWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for label in self.expected:
                s = states[label]
                if s['pull_row'] >= 0:
                    section = s['pull_section']
                    check(section in range(14), f'{label} invalid pull section')
                    if not s['contact']:
                        check(s['hidden_section'] == section, f'{label} hid the wrong plant')
            for field in ('pull_section', 'hand_age'):
                check(states['gb_pause'][field] == states['gb_paused'][field],
                      f'{field} changed while paused')

    w = GardenWalk().wait(.65)

    def lake():
        w.at(2125, 5734).look(65, -22).key('E', 2).wait(.5)

    def row(n):
        return w.at(-837, -2769 + 118*n).aim((-873, -2605 + 118*n, 19))

    def sample(name, *, pulling=-1, airborne=False, basket=-1, shot=False, **values):
        active = pulling >= 0
        hidden = active and not airborne
        age = (.01, .43) if active else 0
        # Near .60 s, all nine crumbs have left the bed and none has landed.
        if airborne:
            age = (.57, .65)
        return w.mark('gb_' + name, snap=shot, garden_meshes=43, correct_beds=True,
                      correct_soil=True, stem_matches=True, pull_row=pulling,
                      pull_section=(0, 13) if active else -1, hidden_roots=int(hidden),
                      hidden_row=pulling if hidden else -1, hidden_section=(0, 13) if hidden else -1,
                      contact=airborne, hand_age=age,
                      held_bulb=pulling % 3 if active else -1, held_stem=pulling % 3 if active else -1,
                      visible_crumbs=9 if airborne else 0, trug_visible=airborne or basket >= 0,
                      held_crop=basket, visible_crops=int(basket >= 0), **values)

    lake()
    # As in living_garden, interrupt between drops three and four.
    row(0).down('E').wait(.055).up('E').wait(.455).key('S', .16)
    row(0)
    sample('partial', shot=True, wet_0=3, water_left=11, pour_row=-1, bed_0='dry').key().wait(1.4)
    row(1).key().wait(1.4)
    lake()
    for n in (2, 3):
        row(n).key().wait(1.4)
    morning(w)
    row(0)
    sample('ripe', shot=True, watered=4, **{f'bed_{i}': 'ripe' for i in range(4)}).key()
    paused = dict(pulling=0, bed_0='ripe', menu=0, picked=0)
    w.key('Escape')
    sample('pause', **paused).wait(.45)
    sample('paused', **paused).key('Escape').key('S', .16)
    sample('cancel', picked=0, bed_0='ripe', wet_0=7)

    # Record without a screenshot delay so movement interrupts the flying soil.
    row(0).key().wait(.49)
    sample('lift', pulling=0, airborne=True, bed_0='bare', picked=1,
           right_grip='stalk', stem_error=(0, .08)).key('S', .16)
    sample('interrupted', basket=0, bed_0='bare', wet_0=0, picked=1, produce_0=1)
    for n in (1, 2):
        row(n).key()
        sample(f'reach_{n}', pulling=n, picked=n, **{f'bed_{n}': 'ripe'}).wait(1.2)
        sample(f'picked_{n}', basket=n, picked=n+1, last_row=n, **{f'bed_{n}': 'bare'})

    mixed = dict(produce_0=1, produce_1=1, produce_2=1, bunches=3)
    w.key('Q').key('Up').key('Right')
    sample('card', satchel=True, selected=9, **mixed).key('Enter').wait(.7)
    sample('turnips', shot=True, basket=1, satchel=False, pocket_preview=9, **mixed)
    row(3).key()
    sample('before_reset', pulling=3, bed_3='ripe', **mixed).reset()
    sample('reset', bed_2='dry', bed_3='dry', wet_3=0, water_left=0,
           produce_0=0, produce_1=0, produce_2=0, **GARDEN_START)

    # Reuse the same row after reset and again after sowing in the same outing.
    lake()
    for count in (1, 2):
        row(3).key().wait(1.4)
        sample(f'watered_{count}', bed_3='wet', wet_3=7, watered=count, sown=count-1)
        morning(w)
        row(3).key()
        sample(f'regrown_{count}', pulling=3, bed_3='ripe', picked=count-1).wait(1.2)
        sample(f'basket_{count}', shot=True, basket=0, bed_3='bare', wet_3=0,
               picked=count, produce_0=count, last_row=3)
        if count == 1:
            w.key().wait(1.)
            sample('sown', bed_3='dry', sown=1)
    return w
