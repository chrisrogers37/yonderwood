"""Two bell ropes on a test island. One explicit start, then controller input only."""


def nearby_walk():
    from scenarios import Walk

    home = 'fixture.home.yard.bell'
    away = 'fixture.neighbor.yard.bell'
    level = dict(near_comparisons=4096, near_differences=0, near_active=True, near_gap=(0., .02), near_depth=0.)
    ready = dict(offer_ready=True, offer_verb='Ring the yard bell', **level)
    back = dict(near_focus='', offer_ready=False, **level)
    w = Walk().wait(.4).mark('ordinary', near_active=False)
    w.do('nearby', 'start').wait(.35).key('R')

    def go(x, y):
        return w.go(3020+x, 7690+y)

    # Go around the post and try from the back first. A missed click while
    # facing the rope must not fall back to the center of the view.
    go(190, 0)
    go(190, -206)
    go(320, -206).look(90, -22).key().shot('home_back', near_home_strikes=0, **back)
    go(190, -206)
    go(190, 0)
    go(280, 0).aim((3340, 7600, 234)).shot('home_ready', near_focus=home, **ready)
    w.do('pointer', .96, .5).key('LeftMouseButton').wait(.5)
    w.mark('miss', near_home_age=10., near_home_strikes=0)
    w.key().wait(.32).shot('home_strike', near_home_strikes=1, near_away_strikes=0,
                            near_home_plays=1, near_away_plays=0, near_home_sounding=True,
                            near_home_roll=(-29., -6.), near_away_roll=0., **level)
    go(-280, 0).aim((2700, 7600, 234)).mark('away_ready', near_focus=away,
                                     near_home_age=(.9, 2.79), **ready)
    w.do('pointer', .5, .5).key('LeftMouseButton').wait(.38)
    w.shot('both', near_home_strikes=1, near_away_strikes=1,
           near_home_plays=1, near_away_plays=1, near_away_sounding=True,
           near_home_age=(.9, 2.799), near_home_sounding=True,
           near_away_roll=(-29., -4.), near_away_age=(.39, .63), **level)
    go(-190, 0)
    go(-190, -206)
    go(-320, -206).look(90, -22).key().mark('away_back', near_away_strikes=1, **back)
    go(-190, -206)
    go(-190, 0)
    go(-320, 0)
    go(-320, 328).look(90, -27).shot('slope', near_region=3, **level)
    go(-320, 505).look(135, -19).shot('bank', near_region=3, near_active=True,
                                        near_gap=(0., .02), near_depth=(15., 23.))
    go(-320, 90)
    go(-480, 90)
    go(-480, 210).mark('step', near_region=4, **level)
    go(-480, 558).look(-65, -18).shot('deck', near_region=5, **level)
    go(-480, 0)
    go(320, 0).look(-90, -26).shot('returned', near_focus=home, **ready)
    # Remove the fixture mid-pull. The old rope must not ring or accept input.
    w.key().mark('pending', near_home_age=(.01, .38), near_home_strikes=1)
    w.do('nearby', 'remove').wait(.85).key().wait(.55)
    w.mark('removed', near_home_strikes=1, near_away_strikes=1, near_home_plays=1,
           near_away_plays=1, near_home_sounding=False, **back)
    return w.reset().mark('restart', near_active=False, inside=False, invites=0)
