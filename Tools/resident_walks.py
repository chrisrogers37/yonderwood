"""Silent visits via ordinary walking input, plus isolated sight and dialogue probes."""
from math import dist

from interaction_ids import Aim
from probe import check

# Near camera, view, two sides of the 320 cm edge, departure path and final
# wait to sample the dip at 30 fps and the ordinary walking pace of 328 cm/s.
SITES = {
    'potter': ((-14350, -2180), (-90, -21), (-14350, -2080), (-14350, -2040),
               ((-14350, -1790),), .21),
    'baker': ((-13286, 275), (10, -16), (-13428, 275), (-13468, 275),
              ((-13540, 230), (-13560, 820)), .10),
}
QUIET = dict(speaker='', words='', reply=Aim.NONE, speech_left=0., notice=False,
             potter_familiar=False, invites=0, seatings=0, at_supper=False)
IDLE = dict(look=0., dip=0., age=-1., tracking=False)
GLANCE = dict(clear=True, blocked=False, look=(.96, 1.), tracking=True,
              pitch=(-17, 35), age=(.56, .89))


def cue(who, count, **fields):
    return {who + '_' + key: value for key, value in
            dict(starts=count, returns=max(0, count-1), **fields).items()}


def installed_residents(w):
    """Start after reset. Keep the installed walk independent of the longer validator."""
    from scenarios import JAR_START
    w.key('H')
    for who, (near, view, _, _, path, _) in SITES.items():
        for count, label in ((1, 'first'), (2, 'return')):
            w.at(*near).look(*view).wait(.6)
            w.shot('installed_' + who + '_' + label, hud=False, **QUIET, **JAR_START,
                   **cue(who, count, dip=0. if count == 1 else (.5, 1.), **GLANCE))
            if count == 1:
                w.at(*path[-1]).wait(3.2)
        w.wait(1.7).mark('installed_' + who + '_work', **cue(who, 2, **IDLE))
    return w.key('H')


def _walk_site(w, who, dawn):
    from scenarios import JAR_START, morning
    near, view, inner, outer, path, wait = SITES[who]
    silent = dict(hud=False, hint='', **QUIET, **JAR_START)

    def record(label, count, snap=False, **fields):
        w.mark(who + '_' + label, snap, **silent, **cue(who, count, **fields))

    def approach(count, label):
        for point in reversed(path[:-1]):
            w.go(*point)
        w.go(*near).look(*view)
        if who == 'potter' and count == 2:
            record('raised', count, tracking=True, look=(.95, 1.), age=(.40, .57), pitch=(-17, 35))
        w.wait(wait)
        record(label, count, True, dip=0. if count == 1 else (.4, 1.), **GLANCE)

    w.at(*path[-1]).wait(1.)
    record('outside', 0, distance=(525, 900), **IDLE)
    approach(1, 'first')
    w.key('Escape').mark(who + '_paused', menu=0, active_rate=0)
    w.wait(1.1).mark(who + '_held', menu=0, active_rate=0).key('Escape')
    morning(w).mark(who + '_dawn', clock=(dawn, dawn+.1), menu=-1, **silent,
                    **cue(who, 1, tracking=True, age=(1., 1.65), dip=0.))
    w.wait(3.3)
    record('linger', 1, True, pitch=(-41, -22), **IDLE)
    for index in range(3):
        w.go(*outer).wait(.18)
        record('out_' + str(index), 1, distance=(321, 360), **IDLE)
        w.go(*inner).wait(.18)
        record('in_' + str(index), 1, distance=(282, 319), **IDLE)
    for point in path:
        w.go(*point)
    w.wait(1.)
    record('left', 1, distance=(525, 900), **IDLE)
    approach(2, 'return')
    if who == 'potter':
        w.wait(.13)
        record('turning', 2, tracking=True, look=(.96, 1.), age=(.79, .97), pitch=(-17, 35))
        w.wait(.16)
    else:
        w.wait(.30)
    record('lift', 2, True, pitch=(-17, 35), tracking=True, dip=0., look=(.88, 1.), age=(.98, 1.4))
    w.wait(1.4)
    record('work', 2, True, pitch=(-41, -22), **IDLE)


def _sight(w, who, hidden, blocked):
    from scenarios import JAR_START
    near, view, _, _, path, _ = SITES[who]
    silent = dict(**QUIET, **JAR_START)
    w.reset()
    for index, (point, solid) in enumerate(zip(hidden, blocked)):
        w.at(*point).wait(.8).mark(who + '_hidden_' + str(index), **silent,
            **cue(who, 0, clear=False, blocked=solid, distance=(100, 320), **IDLE))
    w.at(*near).look(*view).wait(.6).mark(who + '_visible', **silent,
                                          **cue(who, 1, dip=0., **GLANCE))
    w.at(*hidden[-1]).wait(.08).mark(who + '_lost', **silent,
        **cue(who, 1, clear=False, blocked=True, tracking=False, look=(.01, .95)))
    w.wait(.4).mark(who + '_released', **silent, **cue(who, 1, **IDLE))
    # A real departure, but still inside the three-second cooldown. No delayed replay.
    w.at(*path[-1]).wait(.8).mark(who + '_quick_exit', **cue(who, 1, distance=(525, 900)))
    w.at(*near).wait(3.5).mark(who + '_quick_return', **silent, **cue(who, 1, clear=True, **IDLE))


def _jar(w):
    from scenarios import CROCK, IN_BLOOM, ON_LOAN, POTTER, YARD
    far = SITES['potter'][4][-1]
    w.reset().aim(CROCK).key().wait(.5).key().wait(1.)
    w.at(*YARD).aim(POTTER).wait(.56).mark('jar_first', target=Aim.Potter, **QUIET, **ON_LOAN,
                                          **cue('potter', 1, dip=0., **GLANCE))
    w.at(*far).wait(3.2).at(*YARD).aim(POTTER).wait(.56)
    w.shot('jar_return', target=Aim.Potter, **QUIET, **ON_LOAN, **cue('potter', 2, dip=(.5, 1.), **GLANCE))
    conversation = dict(speaker='Potter', potter_familiar=False,
                        **cue('potter', 2, age=-1., dip=0., look=1., tracking=True))
    choice = dict(words="My jar! I'd know those gold diamonds anywhere.", reply=Aim.Potter, **ON_LOAN)
    w.key().wait(.45).shot('jar_choice', speech_left=(3., 4.6), **choice, **conversation)
    w.wait(4.8).mark('still_reading', speech_left=0., **choice, **conversation)
    w.key('B').wait(.45).mark('decline', reply=Aim.NONE, **ON_LOAN, **conversation,
                             words='Stay and watch if you like. I enjoy the company.')
    w.key().wait(.55).mark('ask_again', **choice, **conversation)
    w.key().wait(1.1).shot('thanks', reply=Aim.NONE, remembered=False, **IN_BLOOM, **conversation,
                           words='Thank you! These flowers are for Etta. Come back for a chat.')
    w.wait(4.3).mark('after_thanks', remembered=False, **IN_BLOOM, **QUIET, **cue('potter', 2, **IDLE))
    w.at(*far).wait(1.).at(*YARD).aim(POTTER).wait(.56)
    w.shot('after_gift', remembered=True, **IN_BLOOM, **QUIET, **cue('potter', 3, dip=(.5, 1.), **GLANCE))
    w.key().wait(.5).mark('old_greeting', remembered=True, reply=Aim.NONE, speaker='Potter', **IN_BLOOM,
                          words='Cade! No jar this time. You came to see me!')


def _validate(states):
    for who, (near, *_) in SITES.items():
        def sample(label):
            return states[who + '_' + label]

        for key in ('clock_seconds', 'wheel_yaw', 'potter_arm_pitch', 'baker_time', 'loaf_height',
                    *(who + '_' + field for field in ('pitch', 'yaw', 'age', 'look', 'dip', 'starts'))):
            check(abs(sample('paused')[key]-sample('held')[key]) < .001, who + ' pause moved ' + key)
        for label in ('first', 'linger', 'return', 'lift', 'work'):
            state = sample(label)
            check(dist((state['x'], state['y']), near) <= 10, who + ' missed camera at ' + label)
        peak, lift = sample('return'), sample('lift')
        check(lift[who + '_pitch'] > peak[who + '_pitch'] + .5, who + ' did not lift out of nod')
        check(sample('quick_exit')['clock_seconds']-sample('visible')['clock_seconds'] < 2.,
              who + ' missed cooldown control')
        if who == 'potter':
            turn = (lift['wheel_yaw']-peak['wheel_yaw']+180) % 360-180
            check(45 < turn < 130, 'Wheel stopped or jumped during return')
            # The arm can reverse at any point. Score the span only while
            # Martin's head is up, so ordinary work cannot mask a freeze.
            arms = [sample(label)['potter_arm_pitch'] for label in ('raised', 'return', 'turning', 'lift')]
            check(max(arms)-min(arms) > .03 and max(arms[1:])-min(arms[1:]) > .008,
                  'Potter arms stopped during recognition')
        else:
            bread = [states['bread_' + name] for name in ('start', 'nod', 'lift')]
            check(all(left['loaf_height'] + .2 < right['loaf_height']
                      for left, right in zip(bread, bread[1:])), 'Loaf stopped during recognition')
            for start, end in [(peak, lift), (peak, sample('work')), *zip(bread, bread[1:])]:
                check(abs((end['baker_time']-start['baker_time']) -
                          (end['clock_seconds']-start['clock_seconds'])) < .002, 'Loaf routine lost time')


def resident_walk():
    from scenarios import JAR_START, POTTER, Walk, YARD

    class Visits(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            _validate(states)

    w = Visits().wait(.65).key('H')
    _walk_site(w, 'potter', 31)
    _walk_site(w, 'baker', 55)
    w.key('H').mark('both', **cue('potter', 2, **IDLE), **cue('baker', 2, **IDLE))
    # Workshop wall behind the wheel also fails facing. The two bakery posts
    # provide independent in-cone obstructions. Fixtures skip collision.
    _sight(w, 'potter', [(-14350, -2540), (-14350, -2696)], [False, True])
    # Speak before the silent cue can start. A live line takes precedence,
    # and only the existing conversation may make the next greeting familiar.
    w.reset().at(*YARD).do('aim', *POTTER).key().wait(.5)
    w.mark('early_line', reply=Aim.NONE, speaker='Potter', potter_familiar=False, **JAR_START,
           words='Come closer. See how the clay spins on the wheel?',
           **cue('potter', 0, look=1., dip=0., age=-1., tracking=True))
    w.wait(4.9).mark('early_end', **QUIET, **JAR_START, **cue('potter', 0, **IDLE))
    w.at(-14350, -1790).wait(1.).at(*YARD).aim(POTTER).key().wait(.45)
    w.mark('company', speaker='Potter', reply=Aim.NONE, potter_familiar=True, **JAR_START,
           words="Back again, Cade? I'm glad of the company.")
    _sight(w, 'baker', [(-13280, 545), (-13280, 55)], [True, True])
    for side, y in (('north', 455), ('south', 145)):
        w.at(-13328, y).wait(.5).mark(side, **cue('baker', 1, clear=True, blocked=False, **IDLE))
    # The first loaf lift peaks 1.26 s after restart. Enter as Mabel lifts it,
    # and check the actual bread component again when she sets it down.
    near, view = SITES['baker'][:2]
    w.reset().at(*near).look(*view).wait(.6)
    w.shot('bread_up', loaf_height=(95.8, 96.5), **cue('baker', 1, dip=0., **GLANCE))
    w.wait(1.9).shot('bread_down', loaf_height=92., **cue('baker', 1, **IDLE))
    # Line up the return with the second lift (5.56–6.18 s). Check both
    # sides of the dip while the head is up, then the return to the board.
    far = SITES['baker'][4][-1]
    raised = dict(look=(.96, 1.), tracking=True, pitch=(-17, 35), clear=True)
    w.at(*far).wait(1.7).at(*near).look(*view).wait(.36)
    w.mark('bread_start', loaf_height=(92., 92.55), **cue('baker', 2, age=(.44, .54), **raised))
    w.wait(.23).shot('bread_nod', loaf_height=(92.55, 93.55), **cue('baker', 2, dip=(.7, 1.), **GLANCE))
    w.wait(.30).shot('bread_lift', loaf_height=(93.7, 93.85),
                     **cue('baker', 2, age=(1., 1.25), dip=0., **raised))
    w.wait(1.25).shot('bread_set', loaf_height=92., **cue('baker', 2, **IDLE))
    w.at(*far).wait(1.2).at(*near).wait(.7)
    w.mark('before_reset', **cue('baker', 3, tracking=True))
    w.reset().mark('baker_reset', **cue('baker', 0, **IDLE))
    _jar(w)
    return w.reset().mark('restart', **QUIET, **JAR_START, **cue('potter', 0, **IDLE),
                          **cue('baker', 0, **IDLE))
