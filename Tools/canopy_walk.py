"""Opt-in matched canopy views. Run once per build from its matching checkout.

python3 -B Tools/canopy_walk.py /absolute/Yonderwood.app /absolute/new-output

Pass --baseline only for the predecessor without component telemetry.
One fixture start per grove and screening viewpoint. All other travel uses
the normal controller. Fixed steps and stopped shots support visual comparison,
not frame timing. Review the two screening directions and fade pairs by eye.
"""

from math import atan2, degrees, dist, isfinite, remainder

from probe import check
from scenarios import RIVER_LANE, TO_STRAY, TRAILS, Walk


def circle(x, y, radius, *, south=False):
    if south:
        radius = -radius
    diagonal = round(radius * .7071)
    return [(x + dx, y + dy) for dx, dy in (
        (0, radius), (-diagonal, diagonal), (-radius, 0), (-diagonal, -diagonal),
        (0, -radius), (diagonal, -diagonal), (radius, 0), (diagonal, diagonal),
        (0, radius))]


# Each retreat starts just outside the orbit. Use the same waypoints both ways.
# Sample inside, through and beyond the 650–1450 cm transition.
OAK = (-3460, -5380)
PINE = (-2270, -4765)
WILLOW = (-14545, 3385)  # round(Glenoran::Bank(-14545) - 257)
OAK_ROAD = (
    ('path', (-3458, -5010)), ('near', (-3420, -4790)), ('edge', (-3410, -4670)),
    ('lane', TO_STRAY[-1]), ('fade', TO_STRAY[-2]), ('far', TO_STRAY[-3]),
    (None, TO_STRAY[-4]), ('distant', TO_STRAY[-5]))
# Step between the -4765 and -5410 pines, then turn onto the cut trail.
PINE_ROAD = (
    (None, (-2430, -5000)), ('gap', (-2285, -5087)),
    ('path', (-1920, -5087)), ('near', (-1710, -4930)),
    ('lane', TRAILS['cut'][7]), ('edge', TRAILS['cut'][8]), ('fade', (-1896, -3900)),
    (None, TRAILS['cut'][9]), ('far', TRAILS['cut'][10]), ('distant', TRAILS['cut'][11]))
# The trunk itself lies beyond the walkable bank. Trace the accessible arc
# around its low branches in both directions without walking through the slabs.
BANK_ARC = [(-14380, 3385), (-14340, 3240), (-14260, 3170), (-14340, 3240),
            (-14380, 3385), (-14390, 3510), (-14350, 3575), (-14390, 3510),
            (-14380, 3385)]
WILLOW_ROAD = (
    ('path', (-14210, 3290)), ('near', (-13990, 3250)), ('lane', RIVER_LANE[7]),
    ('edge', (-13935, 2630)), ('fade', RIVER_LANE[6]), ('far', (-14060, 1920)),
    (None, RIVER_LANE[5]), (None, RIVER_LANE[4]), ('distant', RIVER_LANE[3]))


# Seed 61226. Pin X, Y and height in cm from the original stem trace and
# Riverside's offsets from Glenoran::Bank/FarBank. Ground Z may change with
# terrain revisions but must remain fixed throughout the same outing.
EXPECTED_SITES = {
    'farm.woodland.hollow-oak': (-3460, -5380, 1025.880000),
    'farm.threshold.west-1': (-2160, -4230, 903.762859),
    'farm.threshold.west-2': (-2270, -4765, 764.288361),
    'farm.threshold.west-3': (-2300, -5410, 856.226254),
    'farm.threshold.west-4': (-2460, -6000, 760.591766),
    'farm.threshold.east-1': (-1210, -4540, 563.215754),
    'farm.threshold.east-2': (-920, -4790, 615.915728),
    'farm.threshold.east-3': (-580, -4830, 502.422066),
    'farm.threshold.east-4': (-230, -5020, 582.353559),
    'farm.threshold.east-5': (-110, -5450, 486.517090),
    'farm.threshold.gate-1': (65, -5880, 806.272794),
    'farm.threshold.gate-2': (280, -5530, 848.598007),
    'glenoran.oran.bend-1': (-15820, 3813.078573, 730),
    'glenoran.oran.bend-2': (-15960, 4976.657382, 860),
    'glenoran.oran.bend-3': (-15300, 5022.804109, 550),
    'glenoran.oran.shelf-west': (-14545, 3384.957476, 620),
    'glenoran.oran.shelf-2': (-14335, 4679.061379, 690),
    'glenoran.oran.shelf-3': (-14117, 4886.958539, 420),
    'glenoran.oran.pool-1': (-13271, 4979.205333, 535),
    'glenoran.oran.pool-2': (-13041, 5091.974195, 805),
    'glenoran.oran.shelf-east': (-13234, 3618.852859, 566),
    'glenoran.oran.reach-1': (-11975, 3438.717686, 718),
    'glenoran.oran.reach-2': (-11725, 4586.448861, 647),
    'glenoran.oran.reach-3': (-12064, 4655.515074, 490),
}
ANCHORS = {
    'oak': ('farm.woodland.hollow-oak', OAK),
    'pine': ('farm.threshold.west-2', PINE),
    'willow': ('glenoran.oran.shelf-west', (-14545, 3384.9574762801612)),
}
PERMANENT = ('canopy_wood_vertices', 'canopy_wood_triangles',
             'canopy_leaf_vertices', 'canopy_leaf_triangles')


def detail_band(distance):
    # CanopyDistance.h hysteresis. Between shots, the player crosses many
    # unsampled ticks. Either adjacent level within the margin can be valid.
    if distance <= 650:
        return 24, 24
    if distance >= 1450:
        return 0, 0
    t = (1450 - distance) / 800
    target = 24*t*t*(3 - 2*t)
    return int(target + .5 - .15), int(target + .5 + .15)


def validate_canopy(states, names):
    geometry = {}
    layout = None
    for name in names:
        row = states[name]
        sites = row.get('canopy_sites')
        check(isinstance(sites, dict), name + ' missing canopy_sites')
        if sites.keys() != EXPECTED_SITES.keys():
            missing = sorted(EXPECTED_SITES.keys() - sites.keys())
            extra = sorted(sites.keys() - EXPECTED_SITES.keys())
            check(False, f'{name} missing sites {missing}, unexpected sites {extra}')
        permanent = tuple(row[k] for k in PERMANENT)
        check(all(n > 0 for n in permanent), name + ' missing permanent geometry')
        check(row['canopy_owner_bytes'] > 0, name + ' canopy_owner_bytes')
        positions = {}
        components = vertices = 0
        for site, data in sites.items():
            label = name + ' ' + site
            pose = tuple(data[k] for k in ('x', 'y', 'z', 'height'))
            check(all(map(isfinite, pose)) and pose[3] > 0, label + ' invalid pose')
            x, y, height = EXPECTED_SITES[site]
            check(dist(pose[:2], (x, y)) < .01, label + ' moved')
            check(abs(pose[3] - height) < .01, label + ' changed height')
            positions[site] = pose
            lo, hi = detail_band(dist(pose[:2], (row['x'], row['y'])))
            level, count = data['level'], data['vertices']
            check(lo <= level <= hi and level == int(level), label + f' level {level} outside {lo}..{hi}')
            check(count >= 0 and count % 7 == 0 and (count > 0) == (level > 0),
                  label + ' section vertices')
            if count:
                check(geometry.setdefault(site, count) == count, label + ' changed geometry')
                components += 1
                vertices += count
        if layout is None:
            layout = positions, permanent
        check(layout == (positions, permanent), name + ' changed sites or permanent geometry')
        check(row['canopy_tips'] == components, name + ' canopy_tips')
        check(row['canopy_vertices'] == vertices, name + ' canopy_vertices')
        check(row['canopy_triangles'] == vertices // 7 * 6, name + ' canopy_triangles')

    # A neighbouring tree can still be active when this section retires.
    for light in ('noon', 'dusk'):
        for grove_name, (site, _) in ANCHORS.items():
            prefix = f'{light}_{grove_name}_'
            counts = [states[prefix + key]['canopy_sites'][site]['vertices']
                      for key in ('stand', 'far', 'distant', 'return')]
            check(counts[0] > 0 and counts == [counts[0], 0, 0, counts[0]],
                  prefix + ' missing retirement or regrowth')


class CanopyWalk(Walk):
    def __init__(self, *, baseline=False):
        super().__init__()
        self.yaws = {}
        self.baseline = baseline

    def view(self, name, hour, position, target, pitch, low=False):
        x, y = position
        yaw = round(degrees(atan2(target[1] - y, target[0] - x)), 2)
        self.yaws[name] = yaw
        self.look(yaw, pitch).wait(.4)
        self.shot(name, x=(x-11, x+11), y=(y-11, y+11), preview=hour,
                  stance=(105.5, 106.5) if low else (170.5, 171.5),
                  pitch=(pitch-.05, pitch+.05), hud=False, inside=False,
                  resolution='1920x1080')

    def validate(self, states, report):
        super().validate(states, report)
        for name, yaw in self.yaws.items():
            state = states[name]
            # Scripted mouse turns accumulate across multiple circuits.
            check(abs(remainder(state['heading'] - yaw, 360)) < .1, name + ' heading')
            check(abs(state['view_height'] - state['z'] - state['stance']) < .5,
                  name + ' eye height')
        if not self.baseline:
            validate_canopy(states, self.expected)


def grove(w, prefix, hour, trunk, orbit, road, pitch):
    start = orbit[0]
    w.at(*start).wait(.7)
    for low in (False, True):
        if low:
            w.down('C').wait(.6)
        posture = 'crouch' if low else 'stand'
        w.view(prefix + posture, hour, start, trunk, pitch, low)
        for index, point in enumerate(orbit[1:], 1):
            w.go(*point)
            if index == 2:
                w.view(prefix + posture + '_side', hour, point, trunk, pitch, low)
    w.up('C').wait(.6)
    w.view(prefix + 'level', hour, start, trunk, 0)
    for label, point in road:
        w.go(*point)
        if label == 'gap':
            w.view(prefix + label, hour, point, dict(road)['path'], 0)
        elif label:
            w.view(prefix + label, hour, point, trunk, 14 if label != 'distant' else 6)
    for label, point in reversed(road[:-1]):
        w.go(*point)
        if label in ('near', 'fade'):
            w.view(prefix + 'back_' + label, hour, point, trunk, 14)
    w.go(*start)
    w.view(prefix + 'return', hour, start, trunk, pitch)


def canopy_walk(*, baseline=False):
    w = CanopyWalk(baseline=baseline).wait(.8).key('H')
    for light, hour, direction, count in [('noon', 12, 'Left', 12), ('dusk', 19, 'Right', 7)]:
        w.option(3, direction, count).close().wait(.6)
        grove(w, light + '_oak_', hour, OAK, circle(*OAK, 210), OAK_ROAD, 52)
        grove(w, light + '_pine_', hour, PINE, circle(*PINE, 170, south=True), PINE_ROAD, 48)
        grove(w, light + '_willow_', hour, WILLOW, BANK_ARC, WILLOW_ROAD, 42)
        porch, village = TO_STRAY[0], (-11950, -510)
        for label, eye, target in [('porch', porch, village), ('village', village, porch)]:
            w.at(*eye).wait(.6)
            w.view(light + '_screen_' + label, hour, eye, target, 0)
    return w


if __name__ == '__main__':
    import argparse
    from pathlib import Path
    from probe import CODES, run

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline', action='store_true', help='skip candidate canopy telemetry')
    parser.add_argument('app', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    walk = canopy_walk(baseline=args.baseline)
    result = run(args.app.absolute(), args.output.absolute(), walk.text(), walk.validate,
                 seconds=600, fixed=True, detail=True)
    raise SystemExit(CODES[result['result']])
