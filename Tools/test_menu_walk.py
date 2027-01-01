"""Menu script generation only. These tests never launch the game."""
import unittest

from scenarios import Walk


class BudgetWalk(Walk):
    def __init__(self, origin, budget):
        super().__init__()
        self.index = origin
        self.budget = budget
        self.keys = []

    def key(self, k, hold=.055):
        if len(self.keys) >= self.budget:
            raise AssertionError("option exceeded key budget")
        self.keys.append(k)
        return self


class MenuWalkTests(unittest.TestCase):
    def test_shortest_path_from_closed_and_every_open_row(self):
        for origin in range(-1, 25):
            for target in range(25):
                with self.subTest(origin=origin, target=target):
                    delta = target - max(origin, 0)
                    if abs(delta) > 12:
                        delta += -25 if delta > 0 else 25
                    keys = ['Escape'] if origin < 0 else []
                    keys += ['Down' if delta > 0 else 'Up'] * abs(delta)
                    keys.append('Right')
                    walk = BudgetWalk(origin, len(keys))
                    self.assertIs(walk.option(target), walk)
                    self.assertEqual(walk.keys, keys)
                    self.assertEqual(walk.index, target)

    def test_invalid_target_emits_nothing(self):
        for origin in (-1, 0, 12, 24):
            for target in (-1, 25, 10**10, None, '2', False, True, 2.0, 1.5):
                with self.subTest(origin=origin, target=target):
                    walk = BudgetWalk(origin, 0)
                    with self.assertRaises(ValueError):
                        walk.option(target)
                    self.assertEqual(walk.index, origin)
                    self.assertEqual(walk.steps, [])

    def test_repetitions_and_close_state(self):
        walk = BudgetWalk(-1, 30)
        walk.option(2, count=0)
        self.assertEqual(walk.keys, ['Escape', 'Down', 'Down'])
        walk.option(2, 'Left', 27)
        self.assertEqual(walk.keys[3:], ['Left'] * 27)
        for row in (0, 2, 21, 23):
            with self.subTest(row=row):
                walk = BudgetWalk(row, 2)
                walk.option(row, 'Enter')
                closes = row in (0, 23)
                self.assertEqual(walk.index, -1 if closes else row)
                walk.close()
                self.assertEqual(walk.keys, ['Enter'] if closes else ['Enter', 'Escape'])
                self.assertEqual(walk.index, -1)

    def test_rehearsal_inputs(self):
        from menu_walk import menu_walk

        for width, height in ((1280, 720), (1920, 1080), (1280, 960)):
            with self.subTest(width=width, height=height):
                walk = menu_walk(width, height)
                scale = min(width / 1280, height / 720)
                # Both Enter presses must precede the pointer-only confirmations.
                first_click = walk.steps.index('down LeftMouseButton')
                self.assertNotIn('down Enter', walk.steps[first_click:])
                row = 0
                confirmed = []
                for step in walk.steps[:first_click]:
                    if step == 'down Enter':
                        confirmed.append(row)
                    if step in ('down Up', 'down Down'):
                        row = (row + (1 if step == 'down Down' else -1)) % 25
                self.assertEqual(confirmed, [2, 21])
                presses = []
                for step in walk.steps:
                    if step.startswith('pointer '):
                        _, u, v = step.split()
                        x = (float(u) * width - (width - 1280 * scale) / 2) / scale
                        y = (float(v) * height - (height - 720 * scale) / 2) / scale
                        presses.append((round(x), round(y)))
                self.assertIn((704, 242), presses)  # clock body
                self.assertIn((704, 437), presses)  # remap after scrolling
                self.assertEqual(presses[-1], (704, 164))  # resume
