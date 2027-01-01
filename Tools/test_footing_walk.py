"""Independent fixed-rate samples and fault injection for the packaged walk."""
import math
import unittest

from footing_walk import footing_jump, footing_walk, installed_footing, _trace
from scenarios import Walk
from test_homestead import samples


def crossing(speed, pail, bridge=True, offset_x=0):
    start = -4810 if bridge else -500 + offset_x
    count = math.ceil((1105 if bridge else 150)*30/speed)
    rows = []
    for i in range(count + 1):
        t = i/30
        x = start - speed*t
        if bridge:
            offset = abs(x+5344)
            material = int(offset <= 497)
            z = -518 + 36*math.cos(.00315*offset) if material else -525
            region = material
        else:
            # Porch.cpp places the worn edges at these two world positions.
            region = int(x >= -581) + int(x >= -546.5)
            z = 11*region
            material = 2 if region else 0
        # Independent smooth synthetic view. The actual camera runs in the package.
        eye = 171 + (min(22, max(0, (x+620)*.2)) if not bridge else
                     -525 + 43*math.sin(math.pi*i/count))
        phase = 2.6 + t*(114 + .23*speed)*.065/(2*math.pi)
        steps = math.floor(phase - .75) + 1
        rows.append(dict(x=x, y=-1016 if bridge else -2984, z=z, footing_z=z, eye_z=eye,
                         grounded=True, foot_material=material, foot_region=region,
                         clock_seconds=t, foot_phase=phase, strides=steps, foot_sounds=1+steps,
                         takeoffs=1, landings=1, pail=pail))
    return rows


class FootingWalk(unittest.TestCase):
    def test_crossings(self):
        for speed in (328, 452, 630):
            for pail in (-1, 0):
                rows = crossing(speed, pail)
                _trace(rows, speed, True, pail)
                mid = len(rows)//2
                for mutation in [dict(y=-1000), dict(x=-5100), dict(pail=-1-pail), dict(landings=2),
                                 dict(foot_material=0), dict(z=-500), dict(footing_z=-500),
                                 dict(foot_region=0), dict(eye_z=100), dict(grounded=False)]:
                    bad = rows.copy()
                    bad[mid] = {**bad[mid], **mutation}
                    with self.subTest(speed=speed, pail=pail, fault=mutation), self.assertRaises(AssertionError):
                        _trace(bad, speed, True, pail)
                for bad in [rows[:mid]+rows[mid+1:], rows[:-4], rows[:-1]+[dict(rows[-1], foot_sounds=0)]]:
                    with self.assertRaises(AssertionError):
                        _trace(bad, speed, True, pail)
                frozen = [dict(row, eye_z=rows[0]['eye_z']) for row in rows]
                doubled = [dict(row, strides=2*row['strides'], foot_sounds=2*row['foot_sounds'])
                           for row in rows]
                for bad in (frozen, doubled):
                    with self.assertRaises(AssertionError):
                        _trace(bad, speed, True, pail)
                steps = crossing(speed, pail, False)
                _trace(steps, speed, False, pail)
                self.assertEqual(list(dict.fromkeys(row['z'] for row in steps)), [22, 11, 0])
                for row in steps:
                    if row['z'] == 11:
                        row['foot_region'] = 2
                with self.assertRaises(AssertionError):
                    _trace(steps, speed, False, pail)

    def test_rendered_tread_edges(self):
        # Shift the starting position within the driver's approach tolerance.
        # The two old cutoffs wrongly selected the lower tread at both -542 and -582.
        for x, tick, support, wrong in [(-542, 2, 22, 11), (-582, 4, 0, 11),
                                        (-546.5, 2, 22, 11), (-581, 4, 11, 0)]:
            with self.subTest(x=x):
                rows = crossing(630, -1, False, offset_x=x + 500 + tick*21)
                self.assertEqual(rows[tick]['x'], x)
                self.assertEqual(rows[tick]['z'], support)
                _trace(rows, 630, False, -1)
                rows[tick].update(z=wrong, footing_z=wrong, foot_region=wrong//11,
                                  foot_material=2 if wrong else 0)
                with self.assertRaises(AssertionError):
                    _trace(rows, 630, False, -1)

    def test_full_route(self):
        w = footing_walk()
        main = w.steps[:w.steps.index('shot tread_supper')]
        self.assertFalse(any(s.startswith(('fixture ', 'survey ')) for s in main))
        self.assertEqual(4, sum(s.startswith('fixture ') for s in w.steps))
        self.assertEqual(3, sum(s.endswith('_lift') for s in w.steps))
        self.assertLess(w.steps.index('record tread_home'), w.steps.index('shot tread_supper'))
        self.assertIn('shot dry_rise\nrecord dry_rise_rendered', w.text())
        self.assertIn('shot dry_held', w.steps)
        self.assertIn('up SpaceBar\ndown SpaceBar\nwait 0.02\nrecord dry_repress', w.text())
        states = samples(w)
        for state in states.values():
            for key, value in dict(x=-500, y=-2984, hit_x=-500, hit_y=-2984).items():
                state.setdefault(key, value)
            state.update(eye_z=193, stance=171, footing_z=22, foot_phase=0,
                         clock_seconds=2, hit_time=2+612/930,
                         strides=0, foot_sounds=1, foot_region=2)
            state.setdefault('z', 22)
        states['dry_hit']['hit_time'] = 2.723461
        states['dry_rise_rendered']['eye_z'] = 243.33
        states['dry_held']['foot_phase'] = .15
        for load, pail in [('free', -1), ('pail', 0)]:
            for mode, speed in [('walk', 328), ('run', 452), ('sprint', 630)]:
                prefix = f'{load}_{mode}_'
                states[prefix+'launch']['foot_sounds'] = 0
                states[prefix+'reverse']['z'] += 20
                states[prefix+'reverse']['footing_z'] += 20
                for section in ('deck', 'step'):
                    for i, row in enumerate(crossing(speed, pail, section == 'deck')):
                        states[prefix+section+str(i)].update(row)
        report = dict(checks=[])
        w.validate(states, report)
        self.assertEqual(6, len(report['peak_eye_cm_per_tick']))
        for label, key, value in [('free_walk_pause', 'clock_seconds', 3),
                                  ('free_walk_pause', 'eye_z', 195),
                                  ('free_run_still', 'foot_phase', .2),
                                  ('pail_sprint_reverse', 'z', 22),
                                  ('free_sprint_hit', 'hit_time', 3),
                                  ('free_run_hit', 'hit_x', -499),
                                  ('pail_walk_hit', 'foot_sounds', 2),
                                  ('pail_run_deck30', 'bucket_visible', False),
                                  ('pail_sprint_bank', 'blocked', 1),
                                  ('tread_supper', 'invites', 2),
                                  ('dry_rise_rendered', 'eye_z', 215),
                                  ('dry_rise_rendered', 'x', -630),
                                  ('dry_held', 'foot_phase', .215),
                                  ('dry_hit', 'hit_x', -740.53),
                                  ('dry_hit', 'hit_material', 2),
                                  ('dry_hit', 'hit_time', 2.73333),
                                  ('dry_held', 'landings', 2),
                                  ('dry_held', 'x', -740),
                                  ('dry_repress', 'takeoffs', 1),
                                  ('dry_rest', 'landings', 1),
                                  ('creek_sprint', 'depth', 40),
                                  ('creek_refused', 'sprinting', False),
                                  ('creek_refused', 'takeoffs', 1),
                                  ('creek_refused', 'river_reject', ''),
                                  ('creek_hold', 'x', -5681),
                                  ('creek_hold', 'z', 39),
                                  ('creek_rest', 'landings', 1),
                                  ('shelf_landed', 'hit_y', -3200),
                                  ('shelf_air', 'sprinting', True),
                                  ('lane_air', 'y', 3751),
                                  ('lane_landed', 'footing_z', 23)]:
            with self.subTest(label=label, key=key), self.assertRaises(AssertionError):
                w.validate({**states, label: {**states[label], key: value}}, dict(checks=[]))

    def test_high_rate_jump(self):
        # Replay the waits at a simulated engine rate independent of the
        # requested one, using analytic ballistic samples and measured XY.
        def replay(w, rate):
            states = samples(w)
            elapsed = 0
            moving = 0
            flight = (306 + math.sqrt(306**2 + 2*930*22))/930
            for command in w.steps[w.steps.index('record dry_start'):]:
                op, arg = command.split()
                if op == 'wait':
                    elapsed += math.ceil(float(arg)*rate)/rate
                elif op == 'up' and arg == 'W':
                    moving = elapsed
                elif op == 'record':
                    x = -500 - 328*(moving or elapsed)
                    step_length = max(0, -500 - x - flight*328)
                    phase = step_length * (.23 + 114/328)*.065/(2*math.pi)
                    row = states[arg]
                    row.update(clock_seconds=1+elapsed, x=x, y=-2984, hit_time=1+flight,
                               foot_phase=phase, z=max(0, 22+elapsed*(306-465*elapsed)),
                               footing_z=0, foot_region=0)
            return states

        for fps in (60, 120):
            w = footing_jump(fps)
            self.assertEqual(w.fps, fps)
            states = replay(w, fps)
            report = dict(checks=[], fixed_fps=fps)
            w.validate(states, report)
            self.assertAlmostEqual(report['footing_jump']['seconds'], .723461, places=6)
            for wrong in (30, 180-fps):
                with self.assertRaises(AssertionError):
                    w.validate(states, dict(checks=[], fixed_fps=wrong))
                with self.assertRaises(AssertionError):
                    w.validate(replay(w, wrong), dict(checks=[], fixed_fps=fps))
            for label, key, value in [('dry_tick', 'clock_seconds', 1+1/30),
                                      ('dry_apex', 'z', 50), ('dry_air', 'foot_phase', .01),
                                      ('dry_hit', 'hit_x', -740), ('dry_hit', 'hit_material', 2),
                                      ('dry_hit', 'hit_time', 1.73), ('dry_hit', 'grounded', False),
                                      ('dry_walk', 'foot_phase', .2), ('dry_walk', 'foot_sounds', 2),
                                      ('dry_held', 'takeoffs', 2), ('dry_held', 'landings', 2)]:
                with self.subTest(fps=fps, label=label, key=key), self.assertRaises(AssertionError):
                    w.validate({**states, label: {**states[label], key: value}}, dict(checks=[]))

    def test_installed(self):
        w = installed_footing(Walk())
        states = samples(w)
        w.validate(states, dict(checks=[]))
        states['tread_rest']['landings'] = 2
        with self.assertRaises(AssertionError):
            w.validate(states, dict(checks=[]))


if __name__ == '__main__':
    unittest.main()
