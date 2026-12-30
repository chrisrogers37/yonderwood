"""Fixed viewpoints for comparing outdoor art. The continuous walk tests travel separately."""

# Standing positions from the road and river walks, in cm. Preserve pitch and
# heading across builds so an apparent change isn't just different framing.
VIEWS = (
    # name, x, y, ground z, heading, pitch
    ('leaving_home', -500, -2984, 22, 166, -6),
    ('bridge_out', -4801.19, -1014.76, -525, 180, -6),
    ('wooded_road', -8397.66, -619.90, -490.37, 166, -3),
    ('turnoff', -9480.87, -239.69, -308.03, 235, -6),
    ('first_glimpse', -9060.93, -3002.51, -300, 245, -6),
    ('open_gate', -9397.27, -3714.23, -300, 266, -2),
    ('village_well', -13874.18, -436.53, -560, 90, 14),
    ('back_home', -508.73, -2982.66, 22, 0, -8),
    ('green_lane', -13559.46, 803.48, -560, 112, -4),
    ('into_town', -14059.93, 1833.14, -580.14, 286, -4),
)


def landscape_views():
    return matched_views(VIEWS)


def matched_views(views):
    from scenarios import Walk
    walk = Walk().wait(.8).key('H')
    # Sky preview changes the light without skipping time or advancing the outing.
    for light, hour, delta in [('day', 12, -12), ('sunset', 19, 7), ('night', 22, 3)]:
        walk.option(3, 'Right' if delta > 0 else 'Left', abs(delta)).close().wait(.6)
        for name, x, y, z, heading, pitch in views:
            walk.at(x, y).look(heading, pitch).wait(.5)
            walk.shot(f'{name}_{light}', preview=hour, x=(x-.5, x+.5), y=(y-.5, y+.5),
                      z=(z-.5, z+.5), view_height=(z+170.5, z+171.5),
                      pitch=(pitch-.05, pitch+.05), heading=(heading-.05, heading+.05),
                      inside=False, hud=False, resolution='1920x1080')
    return walk
