"""Compare the same morning at the first row and at the bread stall."""
from probe import check


def at_bed(w):
    from scenarios import ROW0
    return w.at(-837, -2769).aim(ROW0)


def at_stall(w):
    return w.at(-13286, 275).look(10, -16)


def water(w):
    w.at(-1180, -3030).look(-90, -23).key('E', 2.6).wait(1.4)
    return at_bed(w).key().wait(1.6)


def installed_distant(w):
    from scenarios import morning
    water(w).mark('trip_wet', bed_0='wet', dawn_events=0)
    morning(at_stall(w).wait(.7)).mark('trip_away', dawn_events=1, baker_starts=1)
    return at_bed(w).mark('trip_back', bed_0='ripe', bed_1='dry', picked=0, dawn_events=1)


def distant_walk():
    from scenarios import Walk, GARDEN_START, morning

    class Outing(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for days in (1, 3):
                for site, idle, local in (('garden', 'baker_updates', 'garden_updates'),
                                          ('market', 'garden_updates', 'baker_updates')):
                    prefix = f'{site}_{days}_'
                    start, end = (states[prefix + key] for key in ('settled', 'idle'))
                    check(end[idle] == start[idle], prefix + idle + ' advanced off screen')
                    check(end[local] > start[local], prefix + 'inactive control')
                    for index in range(1, days + 1):
                        morning = states[prefix + f'dawn_{index}']
                        expected = index if site == 'market' else 0
                        check(morning[idle] - end[idle] == expected,
                              f'{prefix}{idle} unexpected work by morning {index}')
                    before, after = (states[prefix + key] for key in ('pause', 'held'))
                    for key in ('clock', 'clock_seconds', 'baker_time', 'baker_look',
                                'loaf_height', 'dawn_events', 'baker_starts', 'baker_returns'):
                        check(before[key] == after[key], prefix + 'pause changed ' + key)
                    for tag in ('counter', 'again'):
                        sample = states[prefix + tag]
                        # The real baker's clock must catch up to this exact endpoint.
                        # The outing uses the normal 12x rate with no dialogue.
                        work = (sample['clock'] - self.start_hour) * 300
                        check(abs(work - sample['baker_time']) < .002, prefix + tag + ' loaf phase')
                for tag, fields in (('counter', ('clock', 'baker_time', 'loaf_height')),
                                    ('crop', ('bed_0', 'bed_1', 'wet_0', 'wet_1', 'water_left',
                                              'bunches', 'picked', 'sown', 'dawn_events', 'next_dawn')),
                                    ('revisit', ('picked', 'produce_0', 'bunches', 'bed_0'))):
                    here, away = (states[f'{site}_{days}_{tag}'] for site in ('garden', 'market'))
                    for field in fields:
                        check(here[field] == away[field], f'{days} mornings changed {tag}.{field}')

    from scenarios import DATA
    w = Outing()
    w.start_hour = DATA['startHour']
    w.wait(.65)
    for days in (1, 3):
        for site in ('garden', 'market'):
            label = f'{site}_{days}_'
            w.mark(label + 'start', rate=12, dawn_events=0, next_dawn=111600,
                   baker_starts=0, baker_returns=0, **GARDEN_START)
            water(w.key('H')).shot(label + 'wet', bed_0='wet', wet_0=7, bed_1='dry', hud=False)
            at_stall(w).wait(.64).shot(label + 'first', baker_starts=1, baker_returns=0)
            w.wait(3.2)
            # Matched fixture starts remove travel time. Use the actual pause
            # menu and controller for every wait, visit and harvest.
            (at_bed if site == 'garden' else at_stall)(w).wait(.3)
            w.mark(label + 'settled', dawn_events=0).wait(2.)
            w.mark(label + 'idle', dawn_events=0, bed_0='wet', baker_starts=1)
            for i in range(1, days + 1):
                morning(w).mark(label + f'dawn_{i}', dawn_events=i, next_dawn=111600+86400*i,
                                clock=(7+24*i, 7.1+24*i), bed_0='ripe', bed_1='dry',
                                picked=0, bunches=0, baker_starts=1, baker_returns=0)
            returned = int(site == 'garden')
            at_stall(w).wait(.64).shot(label + 'counter', hud=False, baker_starts=1+returned,
                                      baker_returns=returned, dawn_events=days)
            w.key('Escape').mark(label + 'pause', menu=0).wait(.72).mark(label + 'held', menu=0)
            w.key('Escape').wait(3.3).mark(label + 'no_repeat', baker_starts=1+returned)
            at_bed(w).shot(label + 'crop', bed_0='ripe', bed_1='dry', wet_0=7, wet_1=0,
                           water_left=7, bunches=0, picked=0, sown=0, dawn_events=days,
                           next_dawn=111600+86400*days, hud=False)
            picked = dict(picked=1, produce_0=1, bunches=1, bed_0='bare', sown=0, dawn_events=days)
            w.key().wait(1.25).shot(label + 'picked', **picked)
            at_stall(w).wait(.64).mark(label + 'again', baker_starts=2+returned,
                                       baker_returns=1+returned, **picked)
            at_bed(w).mark(label + 'revisit', **picked)
            w.key('H').reset()
    return w.mark('fresh_time', rate=12, hud=True, dawn_events=0, baker_starts=0,
                  baker_returns=0, next_dawn=111600, **GARDEN_START)
