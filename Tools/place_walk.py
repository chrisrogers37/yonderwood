"""Explicit rehearsal only. Replay the host route, then inspect the two cord sockets."""
from probe import check

MODES = ('host', 'home', 'neighbor', 'both', 'reverse')
A = 'fixture.home.yard.bell'
B = 'fixture.neighbor.yard.bell'
SEAM = (-14900, -650)
METRICS = ('original_walls', 'wall_crc', 'trail_crc', 'access_samples', 'access_crc')


def place_walk():
    from scenarios import Walk, BERRY, GATE, TO_GATE, TRAILS, path, FRESH

    class Trip(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            host = states['host_gate']
            check(host['original_walls'] > 0 and host['access_samples'] > 100, 'No host measurements')
            for label, state in states.items():
                if not state.get('place_trial'):
                    check(A not in state and B not in state, label + ' retained fixture state')
                    continue
                for field in METRICS:
                    check(state[field] == host[field], label + ' changed ' + field)
            for mode in MODES:
                for view in ('gate', 'span'):
                    key = mode + '_' + view
                    state = states[key]
                    check((A in state) == (mode not in ('host', 'neighbor')), key + ' home key')
                    check((B in state) == (mode not in ('host', 'home')), key + ' neighbor key')
                    for field in ('x', 'y', 'z', 'heading', 'distance'):
                        check(abs(state[field] - states['host_' + view][field]) < .1, key + ' changed ' + field)
            for mode in ('both', 'reverse'):
                check(states[mode + '_moved'][B] > states[mode + '_second'][B], 'Moved bell lost time')
            report['place_walk'] = {field: host[field] for field in METRICS}

    w = Trip().wait(.6).mark('normal', place_trial=False, **FRESH)
    for i, mode in enumerate(MODES):
        home = mode not in ('host', 'neighbor')
        neighbor = mode not in ('host', 'home')
        base = dict(place_trial=True, places=int(home)+int(neighbor), linked=home and neighbor,
                    last_bell='', rings=0, invites=0)
        if home:
            base[A] = 10.
        if neighbor:
            base[B] = 10.
        if i:
            w.reset().mark(mode + '_restart', place_trial=False, **FRESH)
        w.do('places', mode, *SEAM).key('R')
        # Every gate and bridge view comes from a walk, including both orders.
        path(w, TO_GATE[:-1]).go(*GATE).look(180, -8).shot(mode + '_gate', **base)
        path(w, TO_GATE[-2:7:-1])
        path(w, TRAILS['home'][5::-1]).go(-4250, -937).go(-4810, -1016)
        w.look(-180, -9).shot(mode + '_span', **base)
        if not (home and neighbor):
            continue

        # Keep fixture probes separate from the walk. Look and use go through the controller.
        w.do('survey', *SEAM, 720).wait(.35).shot(mode + '_crossing', survey_z=720, **base)
        w.do('survey', 0, 0, 0)
        for label, x in (('home', -14580), ('neighbor', -15220)):
            w.at(x, -830).look(90, -23).key().mark(mode + '_behind_' + label, **base)
        w.at(BERRY[0]-106, BERRY[1]).look(0, -30).key().wait(.85)
        w.at(-14580, -650).look(-90, -23).key().mark(mode + '_inspecting', trial_inspecting=True, **base)
        w.wait(3.35)
        w.at(-14580, -650).look(0, -22).key().mark(mode + '_miss', **base)
        w.look(-90, -23).key().wait(.24)
        w.shot(mode + '_first', trial_inspecting=False, rings=1, last_bell=A, **{A:(.25,.55), B:10., A+'.roll':(5,31)})
        w.at(-15220, -650).look(-90, -23).key().mark(mode + '_busy', rings=1, last_bell=A, **{B:10.})
        w.wait(.33).key().wait(.24)
        w.shot(mode + '_second', rings=2, last_bell=B, **{A:(.95,2.), B:(.25,.55),
                                                         B+'.x':-15220., B+'.roll':(5,31)})
        w.do('places', 'move', *SEAM, B).wait(.12).at(-15268, -650).look(-90, -23).key()
        w.shot(mode + '_moved', rings=2, last_bell=B, **{B:(.51,1.5), B+'.x':-15268.})
        w.at(-14580, -650).look(-90, -23).key().mark(mode + '_cooldown', rings=2, last_bell=B,
                                                     **{A:(1.77,2.79), B:(.91,2.)})
        w.wait(1.1).key().wait(.24).shot(mode + '_again', rings=3, last_bell=A, **{A:(.25,.55)})
    return w.reset().mark('fresh_again', place_trial=False, **FRESH)
