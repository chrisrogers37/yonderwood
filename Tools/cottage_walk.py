"""One continuous walk through the house, then repeatable daylight and dusk views."""

from homestead_walks import BOTTOM, TOP, approach_hatch, approach_window
from interaction_ids import Aim
from world_reacts_walk import CLOSE, LOFT_OPEN, LOFT_SHUT, OPEN_AGAIN


def comparisons(w):
    """Run the same cameras on either layout. Start with HUD off and no sky preview."""
    for prefix, hours, turns in (('day_', 12, -12), ('dusk_', 19, 7)):
        w.option(3, 'Left' if turns < 0 else 'Right', abs(turns)).close()

        def view(name, yaw, pitch, **pose):
            w.look(yaw, pitch).wait(.55).shot(prefix + name, preview=hours, hud=False,
                                              resolution='1920x1080', **pose)

        for name, x, y, yaw, pitch in (
                ('room', -313, -2984, 22, -9),
                ('rear', 548, -2618, -155, -12),
                ('bedroom', 138, -3510, -101, -14),
                ('gable', -82, -1970, -90, 28),
                ('ridge', -980, -3790, 30, 22),
                ('herbs', 840, -1930, -27, -19)):
            w.at(x, y)
            view(name, yaw, pitch, x=x, y=y)
        w.at(-338, -2765).look(95, -3).key().wait(2.85)
        view('loft', -97, -12, z=344, climbing=False)
        view('desk', -18, -30, z=344)
        view('boots', -143, -42, z=344)
        w.go(-198, -2640)
        view('sword', -113, -25, x=(-208, -188), y=(-2650, -2630), z=344)
        w.go(-88, -2900)
        view('quilt', -130, -24, z=344)
        view('flue', -80, -1, z=344)
        view('ceiling', -125, 22, z=344)
        view('window', 90, -6, z=344)
        approach_hatch(w).key().wait(2.85).mark(prefix + 'down', **BOTTOM)
    return w


def cottage_walk():
    from scenarios import ONION, SEATED, Walk, his_chair

    w = Walk().wait(.8).key('H').look(0).do('pointer', .5, .5).key('LeftMouseButton')
    w.wait(.8).enter().look(12, -8).shot('entry', door_uses=1, inside=True, crossings=1)
    # Between the larder and the supper chair, then straight through the rear opening.
    w.go(85, -2984).go(148, -2850).go(164, -2683).go(440, -2683).look(-156, -17)
    w.shot('patio', inside=False, z=11, crossings=2)
    w.go(164, -2683).go(148, -2850).go(94, -2984).mark('back', inside=True, crossings=3)
    # The last stop is inside the footprint of the removed chest.
    passage = ((98, -3178), (167, -3200), (165, -3500), (120, -3590), (120, -3730))
    for point in passage:
        w.go(*point)
    w.go(119, -3817).look(0, -44).shot('wardrobe', x=(109, 129), y=(-3827, -3807), inside=True)
    for point in reversed(passage):
        w.go(*point)
    w.go(94, -2984).go(-316, -2984).go(-338, -2765).look(95, -3).key().wait(2.85)
    w.mark('above', **TOP)
    approach_window(w).wait(.6)
    w.shot('shutter', z=344, hint=CLOSE, **LOFT_OPEN)
    w.key().wait(1).shot('closed', z=344, hint=OPEN_AGAIN, **LOFT_SHUT)
    approach_hatch(w).mark('hatch', target=Aim.LeaveLoft)
    w.do('pointer', .5, .5).key('LeftMouseButton').wait(2.85).mark('down', **BOTTOM)
    w.go(-316, -2984).go(-557, -2984).go(-557, -1970).go(-82, -1970).look(-90, 28)
    w.shot('outside_closed', inside=False, crossings=4, invites=0, **LOFT_SHUT)
    w.go(-557, -1970).go(-557, -2984).invitation().go(-300, -2900).wait(11)
    his_chair(w).key().wait(1.22).shot('supper', at_supper=True, crossings=5, **ONION, **SEATED)
    return comparisons(w.reset())


def installed_cottage(w):
    """Check the normal front step, window and hatch through the installed shortcut."""
    w.key('H').enter().go(-338, -2765).look(95, -3).key().wait(2.85)
    w.look(-97, -12).wait(.55).shot('cottage_loft', hud=False, **TOP)
    approach_window(w).wait(.6).shot('cottage_open', hud=False, hint=CLOSE, **LOFT_OPEN)
    w.key().wait(1).shot('cottage_shut', hud=False, hint=OPEN_AGAIN, **LOFT_SHUT)
    approach_hatch(w).do('pointer', .5, .5).key('LeftMouseButton')
    return w.wait(2.85).mark('cottage_down', **BOTTOM).key('H')
