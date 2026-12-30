"""Matched river, sky and lake viewpoints, plus a separate motion rehearsal."""

from landscape_walk import matched_views

# Standing height, looking along and across the water. Each angle is relative
# to the previous one by less than a half turn, including the new lighting pass.
VIEWS = (
    ('valley', 5072.03, -6833.95, 1452.35, 146, 3),
    ('meadow', 1608.51, 2981.92, 407.63, 29, -10),
    ('lake', 2131.33, 5717.94, 74.58, 65, -7),
    ('lilies', 2131.33, 5717.94, 74.58, 99, -26),
    ('bridge', -5344, -1016, -482, 50, -16),
    ('wheel', -3970, 900, -365, 59, -13),
    ('roofs', -11950, -510, -560, 146, 17),
    ('cloth', -11950, -510, -560, 184, 8),
    ('lane', -13559.46, 803.48, -560, 112, 1),
    ('willows', -13814.53, 2909.21, -612.99, 92, -5),
    ('perch', -13850, 3520, -614, 75, -11),
    ('current', -13849.38, 3749.76, -651.95, 117, -19),
)


def weather_views():
    return matched_views(VIEWS)


def weather_motion():
    from scenarios import Walk
    from probe import check

    class WeatherMotion(Walk):
        def validate(self, states, report):
            super().validate(states, report)

            def delta(first, second, prop):
                return abs(states[first][prop] - states[second][prop])

            for prop in ('clock_seconds', 'lake_ripple', 'stream_foam', 'oran_current',
                         'lake_mist_x', 'sky_sample', 'sun_power'):
                check(delta('paused', 'held', prop) < .001, prop + ' advanced during pause')
            for prop in ('lake_ripple', 'stream_foam', 'oran_current', 'lake_mist_x'):
                check(delta('mist', 'mist_later', prop) > 3, prop + ' stayed still')
            check(delta('paused', 'resumed', 'lake_mist_x') > 2, 'Mist failed to resume')
            check(delta('sun', 'shade', 'sun_power') > .05, 'Fixed noon lost changing light')
            check(delta('sun', 'shade', 'sky_sample') >= 2, 'Cloud cache stayed still')
            check(delta('sun', 'shade', 'lake_pollen_x') > 3, 'Pollen stayed still')
            check(delta('stall', 'hem', 'canvas_roll') > .05, 'Awning stayed still')
            check(delta('flow', 'later', 'oran_current') > 8, 'Oran stopped')

    w = WeatherMotion().wait(.8).key('H')
    w.at(2131, 5718).look(65, -7).option(3, 'Left', 12).close().wait(.5)
    noon = dict(preview=12, lake_mist=False, lake_pollen=True, inside=False)
    w.shot('sun', **noon).wait(3.1).shot('shade', **noon)
    w.option(3, 'Right', 7).close().wait(.5)
    cool = dict(preview=19, lake_mist=True, lake_pollen=False, inside=False)
    w.shot('mist', **cool).wait(.94).shot('mist_later', **cool)
    w.key('Escape').mark('paused', menu=0).wait(1.2).mark('held', menu=0)
    w.key('Escape').wait(.6).mark('resumed', menu=-1, **cool)
    w.at(-11950, -510).look(160, 14).wait(.6).shot('stall').wait(1.4).shot('hem')
    w.at(-13850, 3520).look(75, -11).wait(.6)
    w.shot('flow', preview=19).wait(.85).shot('later', preview=19)
    w.option(3, 'Left', 13).close().wait(.4).shot('first_light', preview=6)
    w.at(-300, -2920).wait(.5).mark('indoors', inside=True, lake_mist=False,
                                   oran_mist=False, lake_pollen=False)
    return w.reset().mark('fresh_air', clock_seconds=(0, 1), sky_sample=0, inside=False)
