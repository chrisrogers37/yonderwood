"""Walk the existing test road, turn twice, wait a day and replay a saved return."""
from math import isclose

from bend_route import START, EDGE, SEAM, point
from build import PROJECT
from climate_crossing_proof import SHOTS, check_scene
from probe import check


def climate_crossing():
    from scenarios import Walk, VILLAGE_ROAD, path

    class CrossingWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            source = (PROJECT / 'Content/Tuning/climates.json').read_bytes()
            for label in SHOTS['climate_crossing']:
                check_scene(label, states[label], source)
            validate_crossing(states)
            report['checks'].append('Two forecasts, one reversible boundary, paused rain, day wait and restore')

    w = CrossingWalk().wait(.65).key('H')
    w.route('-home').go(-4250, -937).go(-4810, -1016)
    path(w, VILLAGE_ROAD)
    w.go(*point(START)).do('settlement', 'home-first', 1, 4, 'bend')
    w.look(177, -5).shot('valley', hud=False).do('trial', 'save')
    w.go(*point(-EDGE)).mark('edge').key('Escape').mark('paused', menu=0)
    w.wait(.6).mark('held', menu=0).key('Escape').go(*point(EDGE)).mark('turn')
    w.down('LeftShift').go(*point(-START), 16).up('LeftShift').look(-58, -6)
    # The in-place save belongs to home. Refuse it here, then keep walking.
    w.shot('neighbor').do('trial', 'restore').wait(0).mark('refused')
    w.go(*point(START)).look(177, -5).shot('returned')
    w.go(*point(-START)).do('trial', 'tomorrow').wait(0).mark('away')
    w.go(*point(START)).look(177, -5).shot('tomorrow')
    # A different sky just before loading makes a stale first frame detectable.
    w.do('trial', 'dawn').wait(0).mark('clear')
    w.do('trial', 'restore').wait(0).mark('rewound')
    w.do('trial', 'later').wait(.45).shot('wet')
    w.do('trial', 'restore').shot('restored')
    w.go(*point(-START)).mark('repeat').go(*point(START)).mark('back')
    return w


def validate_crossing(states):
    # These stable expectations are independent of any renderer observation.
    for key, crossings, second, offset in (
        ('valley', 0, 60120, START), ('edge', 1, 60120, -EDGE),
        ('paused', 1, 60120, -EDGE), ('held', 1, 60120, -EDGE),
        ('turn', 2, 60120, EDGE), ('neighbor', 3, 60120, -START),
        ('refused', 3, 60120, -START), ('returned', 4, 60120, START), ('away', 5, 146520, -START),
        ('tomorrow', 6, 146520, START), ('clear', 6, 198000, START),
        ('rewound', 6, 60120, START), ('wet', 6, 74520, START),
        ('restored', 6, 60120, START), ('repeat', 7, 60120, -START), ('back', 8, 60120, START)
    ):
        state = states[key]
        trial, crossing = state['settlement'], state['crossing']
        place = 'fixture.home' if offset > 0 else 'fixture.neighbor'
        check(trial['ok'] is True and trial['place'] == place and trial['crossings'] == crossings
              and trial['second'] == second and state['forecast']['period'] == second // 14400
              and state['climate']['place'] == place and state['seed'] == 61226,
              key + ' wrong committed place or time')
        refused = crossings > 3 or key == 'refused'
        check('restore_refusals' not in trial and state['restore_refusals'] == int(refused)
              and trial['saved'] is (key != 'valley'),
              key + ' lost, wrongly accepted or unexpectedly rejected a checkpoint')
        check(state['sky_region'] == state['climate']['region']
              and state['sky_period'] == state['forecast']['period'], key + ' stale sky cache')
        x = state['x'] - SEAM[0]
        check(abs(x - offset) <= 17 and abs(state['y'] - SEAM[1]) <= 16, key + ' missed the road')
        t = max(0., min(1., (260-x)/520))
        check(isclose(crossing['weight'], t*t*(3-2*t), abs_tol=.0001), key + ' wrong position blend')
        rain = crossing['channels'][1]
        if state['climate']['revision'] == 'crossing-1':
            home = {'wet': 'rain', 'clear': 'clear'}.get(key, 'overcast')
            check((crossing['a'], crossing['b']) == (home, 'rain')
                  and crossing['samples'] == 2, key + ' endpoints changed on the road')
            check(isclose(rain, .85 if key == 'wet' else .85*crossing['weight'], abs_tol=.0001),
                  key + ' rain followed the place switch instead of the blend')
        check(isclose(state['storm_rain'], rain, abs_tol=.0001)
              and state['rain_visible'] is (rain > 0) and state['rain_meshes'] == 1
              and state['valley_exposure'] == 1, key + ' wrong local exposure')
        check(state['storm_starts'] - state['storm_stops'] == state['storm_voices'] == int(rain > 0),
              key + ' missing or duplicated rain voice')
        if key not in ('paused', 'held'):
            check(state['storm_playing'] == int(rain > 0), key + ' playback disagrees with exposure')
        check(set(trial['areas']) == {'fixture.home', 'fixture.neighbor'}, key + ' missing history')
        for area in trial['areas'].values():
            check(area['dawns'] == (0 if second < 111600 else 1 if second < 198000 else 2),
                  key + ' dawn replayed or missed')

    for key in ('x', 'y', 'clock_seconds', 'storm_travel', 'storm_starts', 'crossing', 'forecast'):
        check(states['paused'][key] == states['held'][key], 'Pause changed ' + key)
    check(states['paused']['storm_playing'] == states['held']['storm_playing'] == 0,
          'Rain played while paused')
    check(states['clear']['crossing']['a'] == 'clear', 'Dawn did not change the sky')
    check(states['wet']['storm_voices'] == 1 and states['restored']['storm_voices'] == 0
          and states['restored']['storm_stops'] == states['wet']['storm_stops'] + 1,
          'First restore frame kept the previous rain bed')
    for start, end in (('neighbor', 'refused'), ('valley', 'returned'), ('valley', 'rewound'),
                       ('valley', 'restored'), ('neighbor', 'repeat'), ('valley', 'back')):
        for key in ('crossing', 'climate', 'forecast'):
            check(states[start][key] == states[end][key], end + ' changed ' + key)
        for key in ('areas', 'pail', 'rest', 'full', 'copies'):
            check(states[start]['settlement'][key] == states[end]['settlement'][key],
                  end + ' changed ' + key)
