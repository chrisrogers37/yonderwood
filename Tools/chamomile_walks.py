"""A continuous herb outing and isolated checks of the satchel and visits."""
from interaction_ids import Aim

PATCH = (-1480, -5520)
BENCH = (900, -2010)
# Pass the cottage on the garden side and turn before the fence into the yard.
YARD = [(-550, -2984), (-555, -1950), (145, -1880)]
GROWING = dict(chamomile_growing=True, chamomile_packed=False, chamomile_placed=False,
               herb_heads=True, herb_drying=False, herb_held=False, etta_noticed=False)
PACKED = dict(chamomile_growing=False, chamomile_packed=True, chamomile_placed=False,
              herb_heads=False, herb_drying=False, etta_noticed=False)
DRYING = dict(chamomile_growing=False, chamomile_packed=False, chamomile_placed=True,
              herb_heads=False, herb_drying=True, herb_held=False)
THANKS = "I saw you lay the chamomile out on my bench. Thank you, love."
REQUEST = "Take this over the bridge? Right at the jug in the village."


def chamomile():
    from scenarios import Walk
    return installed_chamomile(Walk().wait(.65))


def installed_chamomile(w):
    """Begin on the step with the HUD visible. Keep the entire walk on foot."""
    from scenarios import TRAILS, path

    cut = TRAILS['cut'][::-1]
    w.mark('herb_start', pockets=0, satchel=False, **GROWING)
    path(w.key('R').key('H'), cut[:7]).look(-8, -6)
    w.shot('herb_branch', hud=False, **GROWING)
    w.go(*cut[7]).go(-1570, -5220).look(-54, -18)
    w.shot('herb_clearing', hud=False, **GROWING)
    w.go(*PATCH).look(5, -47).shot('herb_heads', hud=False, target=Aim.Chamomile, **GROWING)
    w.key('H').key().mark('herb_picked', pockets=1, **PACKED)
    w.key('Q').shot('herb_satchel', satchel=True, selected=0, pockets=1, **PACKED)
    w.wait(1).key().wait(1.35).key('H').look(-35, -12)
    w.shot('herb_hand', hud=False, satchel=False, pocket_preview=0, herb_held=True,
           visible_arms=1, left_grip='hay', right_grip='empty', **PACKED)

    path(w.go(*cut[7]), cut[6::-1])
    path(w, YARD).look(0, -5).wait(.35)
    w.shot('herb_shed', hud=False, **PACKED)
    w.go(720, -1880).look(0, -6).wait(.3).shot('shed_inside', hud=False, **PACKED)
    w.go(*BENCH).look(0, -35).shot('herb_board', hud=False, target=Aim.HerbBench, **PACKED)
    w.key().wait(1.1).shot('herb_bunch', hud=False, pockets=0, etta_noticed=False, **DRYING)
    w.go(725, -1880).look(-78, -14).shot('shed_rack', hud=False, **DRYING)
    path(w, YARD[::-1])
    w.key('H').key('R').enter().go(-194, -2984).go(-156, -3122)
    w.aim((-178, -3260, 134)).mark('herb_home', target=Aim.Greet, inside=True, greetings=0,
                                   woman='mending', invites=0, etta_noticed=False, **DRYING)
    w.key().wait(.7).shot('herb_thanks', speaker='Etta', words=THANKS, greetings=1,
                          etta_noticed=True, **DRYING)
    w.key('H').wait(.35).shot('herb_portrait', hud=False, woman='mending', invites=0)
    return w.key('H').key().wait(.5).mark('herb_once', speaker='Etta', words=REQUEST,
                                          greetings=2, invites=0, etta_noticed=True, **DRYING)


def herb_details():
    from scenarios import (Walk, FRESH, JAR_START, ON_LOAN, SEATED, CROCK, YARD,
                           POTTER, STEP, morning, his_chair)
    from probe import check

    class HerbDetails(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for field in ('clock', 'clock_seconds'):
                check(states['pack_open'][field] == states['pack_wait'][field],
                      f'{field} advanced while the satchel was open')

    w = HerbDetails().wait(.65)

    def click(x=640, y=360):
        return w.do('pointer', x / 1280, y / 720).key('LeftMouseButton')

    def patch():
        return w.at(*PATCH).look(5, -47)

    def bench():
        return w.at(*BENCH).look(0, -35)

    def martin():
        return w.at(*YARD).aim(POTTER).key().wait(.6)

    # An empty bag must never dispatch Use or a click to the flowers behind it.
    patch().key('Q').shot('empty_satchel', satchel=True, pockets=0, selected=11, **GROWING)
    w.key().key('Right')
    click(964, 510).mark('empty_inspect', satchel=True, pockets=0, selected=11, **GROWING)
    click(1038, 98).mark('empty_closed', satchel=False, menu=-1, **GROWING)
    w.key('Q').down('W').down('E').wait(.07).up('W').up('E').wait(.2)
    w.mark('leave_empty', satchel=False, pockets=0, **GROWING)
    bench().key().wait(1).mark('empty_bench', target=Aim.HerbBench, pockets=0, **GROWING)
    w.key('H')
    martin().at(*STEP).wait(.3).key('H')
    martin().shot('first_company', speaker='Potter', reply=Aim.NONE, **JAR_START,
                  words="Come closer. See how the clay spins on the wheel?")
    w.go(-14350, -1790).wait(.5)
    morning(w)
    martin().shot('return_company', speaker='Potter', reply=Aim.NONE, **JAR_START,
                  words="Back again, Cade? I'm glad of the company.")
    patch().shot('morning_patch', clock=(31, 31.1), target=Aim.Chamomile, **GROWING)
    click().wait(1.05)
    click().wait(1.05).mark('picked_twice', pockets=1, **PACKED)
    morning(w)
    patch().key().wait(1).mark('still_cut', clock=(55, 55.1), pockets=1, **PACKED)
    martin().shot('potter_herbs', speaker='Potter', reply=Aim.NONE, pockets=1, **PACKED, **JAR_START,
                  words="Is that chamomile, Cade? I can smell it over the wet clay.")

    # Leave a question unanswered, then borrow the jar and inspect both items.
    w.at(*STEP).aim(CROCK).key().wait(.55).mark('jar_offer', reply=Aim.Crock, **PACKED)
    w.look(115, 0).mark('left_offer', reply=Aim.NONE, **PACKED, **JAR_START)
    w.aim(CROCK).key().wait(.5).key().wait(1.1)
    bench().key('Q').mark('pack_open', satchel=True, selected=0, pockets=2, **PACKED, **ON_LOAN)
    w.key('Right').wait(.75).shot('pack_wait', satchel=True, selected=1, pockets=2, **PACKED)
    w.key('Left').mark('back_to_herbs', selected=0).key('Right').key('Enter').wait(.5)
    w.shot('jar_in_hand', satchel=False, pocket_preview=1, herb_held=False, holding_jar=True, **PACKED)
    w.key('Q')
    click(212, 214).shot('mixed_satchel', selected=0, satchel=True, pockets=2, **PACKED)
    click(964, 510).wait(.55).shot('herbs_in_hand', pocket_preview=0, herb_held=True,
                                  holding_jar=False, satchel=False, visible_arms=1, left_grip='hay', **PACKED)
    w.key('Q')
    click(368, 214).mark('clicked_jar', selected=1, satchel=True)
    w.key('Escape').mark('pack_escape', satchel=False, menu=-1, **PACKED)
    w.key('Q').key('Q').mark('pack_toggle', satchel=False, **PACKED)
    w.key('Q').down('W').down('E').wait(.07).up('W').up('E').wait(.2)
    w.mark('leave_full', satchel=False, pockets=2, **PACKED)
    bench()
    click().wait(1.1).shot('placed_click', target=Aim.HerbBench, pockets=1, etta_noticed=False, **DRYING, **ON_LOAN)
    click().wait(1.1).key('Q').shot('only_jar', selected=1, pockets=1, **DRYING, **ON_LOAN)
    w.key('Q').option(3, 'Left', 4).close().key('H')
    w.at(145, -1880).look(0, -5).wait(.7).shot('shed_dusk', hud=False, preview=20, **DRYING)
    bench().shot('bunch_dusk', hud=False, **DRYING)
    w.option(3, 'Right', 4).close().key('H')
    morning(w)
    patch().key().wait(1).mark('no_regrowth', clock=(79, 79.1), pockets=1, **DRYING, **ON_LOAN)
    bench().key().wait(1).shot('bench_morning', etta_noticed=False, pockets=1, **DRYING)
    his_chair(w.at(*STEP).invitation()).wait(11).key().wait(2)
    w.shot('supper_without_notice', at_supper=True, etta_noticed=False, **SEATED, **DRYING, **ON_LOAN)
    w.reset().mark('restart_rack', satchel=False, pockets=0, **GROWING, **FRESH, **JAR_START)
    patch().key().wait(1).key('Q').key('Enter').wait(.55).mark('inspect_again', herb_held=True, **PACKED)
    return w.reset().mark('restart_hand', satchel=False, pocket_preview=11, pockets=0,
                          **GROWING, **FRESH, **JAR_START)
