"""Replay the command cadence separately from the synthetic pose fixtures."""
from math import ceil, cos, radians, sin
import unittest

from test_homestead import samples
from weight_walks import verify_rates, weight_walk


def replay(walk):
    # Model the command reader only. Key changes and records can share a tick.
    states = samples(walk)
    fps = walk.fps
    elapsed = distance = yaw = x = y = 0.
    paused = forward = resume = False
    for command in walk.steps:
        op, arg, *args = command.split()
        if op == 'down' and arg == 'Escape':
            resume = paused
            paused = not paused
        if arg == 'W':
            forward = op == 'down'
        if op == 'fixture':
            x, y = float(arg), float(args[0])
        if op == 'look':
            yaw = float(arg)
        if op in ('record', 'shot'):
            states[arg].update(clock_seconds=elapsed, distance=distance, heading=yaw, x=x, y=y,
                               home_sound_left=0., weight_contacts=0)
        if op not in ('fixture', 'look', 'wait', 'shot') or paused:
            continue
        if resume:
            resume = False
            continue
        ticks = ceil(float(arg)*fps) if op == 'wait' else 1
        elapsed += ticks/fps
        if forward:
            length = 328*ticks/fps
            x += cos(radians(yaw))*length
            y += sin(radians(yaw))*length
            distance += length
    return states


def trace(walk):
    states = replay(walk)
    contacts = starts = 0
    shelf_plant = f'shelf_{2*walk.fps//5}'
    for label, row in states.items():
        if label in ('empty_down_0', 'full_down_0', shelf_plant):
            starts += 1
        row['home_starts'] = starts
        if label.startswith('shelf_pause'):
            row.update(wool_elevation=.1, wool_span=.2)
        if label in ('empty_down_' + str(2*walk.fps//5), 'full_down_' + str(2*walk.fps//5), shelf_plant):
            contacts += 1
            row.update(home_contact=(8, 9, 13)[contacts-1], home_contact_at=row['clock_seconds'])
        if label in ('end_on_12', 'rear_12'):
            contacts += 1
        row['weight_contacts'] = contacts
    for load, response in (('empty', .9), ('full', 2.4), ('wool', 1.6)):
        for i in range(55):
            row = states[f'{load}_{i:02}']
            row.update(carry_forward={1:-response, 20:response, 30:-response, 35:response}.get(i, 0.),
                       carry_right={10:response, 32:response, 42:-response}.get(i, 0.), carry_stride=float(0 < i <= 19),
                       wool_drop=1.909, wool_sway=.1, wool_skew=.4 if i == 10 else 0.,
                       wool_across=.6 if i == 10 else 0., wool_along=.6 if i == 20 else 0.,
                       bucket_u=.5, bucket_v=.6)
        for suffix in ('pause', 'pause_held'):
            paused = states[load + '_' + suffix]
            paused.update({k:v for k,v in states[load + '_10'].items()
                           if k.startswith(('carry_', 'wool_', 'bucket_'))})
    return states


class WeightTests(unittest.TestCase):
    def test_matching_inputs(self):
        for fps in (30, 60, 120):
            walk = weight_walk(fps)
            states = trace(walk)
            report = dict(checks=[])
            walk.validate(states, report)
            self.assertEqual(report['weight']['fps'], fps)
            for load in ('control', 'empty', 'full', 'wool'):
                loop = walk.text().split('record ' + load + '_00')[1].split('record ' + load + '_54')[0]
                self.assertNotIn('fixture', loop)
                self.assertNotIn('go ', loop)
                self.assertEqual(loop.count('look '), fps*3//2)
                self.assertAlmostEqual(states[load + '_07']['x'], 790.4)
                self.assertAlmostEqual(states[load + '_12']['heading'], 0.)
                self.assertAlmostEqual(states[load + '_54']['heading'], -90.)
        with self.assertRaises(ValueError):
            weight_walk(50)

    def test_rate_comparison(self):
        results = {}
        for fps in (30, 60, 120):
            walk = weight_walk(fps)
            report = dict(checks=[])
            walk.validate(trace(walk), report)
            results['weight_walk' if fps == 30 else f'weight_walk_{fps}'] = report['weight']
        verify_rates(results)
        for name, result in results.items():
            for load, metrics in result['loads'].items():
                for key, original in metrics.items():
                    metrics[key] = original * 1.5
                    with self.subTest(name=name, load=load, key=key), self.assertRaises(AssertionError):
                        verify_rates(results)
                    metrics[key] = original
        results['weight_walk_60']['loads']['empty']['turn_cm'] += .015
        verify_rates(results)
        results['weight_walk_120']['loads']['empty']['turn_cm'] -= .015
        with self.assertRaises(AssertionError):
            verify_rates(results)

    def test_detect_faults(self):
        walk = weight_walk()
        states = trace(walk)
        errors = [('full_12', 'carry_water', .8), ('full_10', 'water_rise', 5.),
                  ('empty_02', 'bucket_grip_error', .1), ('empty_17', 'x', 0.),
                  ('empty_17', 'heading', 90.), ('full_40', 'distance', 0.),
                  ('wool_pause_held', 'wool_drop', 1.8), ('full_pause', 'carry_right', 0.),
                  ('wool_15', 'wool_left', .03), ('wool_10', 'wool_skew', 0.),
                  ('wool_16', 'wool_right', .02), ('full_20', 'carry_forward', .5),
                  ('empty_54', 'carry_right', .5), ('empty_14', 'carry_forward', float('nan')),
                  ('full_29', 'carry_stride', .2), ('empty_06', 'clock_seconds', 5.),
                  ('draw_28', 'bucket_busy', False), ('full_down_12', 'base_gap', .15),
                  ('empty_down_11', 'weight_contacts', 1), ('empty_down_12', 'home_contact', 9),
                  ('full_down_12', 'home_contact_at', 0.), ('shelf_12', 'shelf_thickness', 1.),
                  ('shelf_0', 'supply', 'blanket'), ('shelf_11', 'wool_right', .05),
                  ('shelf_pause_held', 'wool_span', .8), ('shelf_12', 'wool_left', .05),
                  ('shelf_11', 'home_starts', 3), ('shelf_11', 'weight_contacts', 3),
                  ('shelf_12', 'weight_contacts', 2), ('shelf_12', 'carry_wool', True),
                  ('end_on_11', 'wool_shelf_gap', 52.), ('rear_11', 'wool_axis_dot', -1.),
                  ('retake_12', 'shelf_axis_x', 1.), ('retake_11', 'wool_left_ray', .8),
                  ('end_on_12', 'weight_contacts', 5), ('retake_30', 'weight_contacts', 6),
                  ('end_on_11', 'wool_elevation', .8), ('rear_12', 'wool_right_ray', .5),
                  ('full_32', 'carry_right', -2.), ('wool_42', 'carry_right', 1.),
                  ('empty_30', 'carry_forward', .9), ('wool_35', 'carry_forward', -.9),
                  ('empty_12_rendered', 'clock_seconds', 0.),
                  ('full_down_pause_held', 'home_starts', 7), ('muted_0', 'home_starts', 4),
                  ('shelf_rest', 'weight_contacts', 4), ('muted_rest', 'weight_contacts', 4),
                  ('recover', 'stored_0', False), ('unmuted', 'weight_contacts', 4)]
        for label, key, value in errors:
            changed = {**states, label: {**states[label], key: value}}
            with self.subTest(label=label, field=key), self.assertRaises(AssertionError):
                walk.validate(changed, dict(checks=[]))


if __name__ == '__main__':
    unittest.main()
