"""Exercise the public command on disposable sources, never a game or install."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


TOOLS = Path(__file__).resolve().parent
GAME = """\
CASES = ('first', 'market_time', 'performance', 'window', 'new_walk')
if __name__ == '__main__':
    raise AssertionError("must not launch")
"""
UNIT = """\
import unittest
class Example(unittest.TestCase):
    def test_one(self):
        self.assertTrue(True)
"""


class SourceChecks(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix='source checks ')
        self.addCleanup(temp.cleanup)
        self.tools = Path(temp.name) / 'Tools'
        self.tools.mkdir()
        shutil.copyfile(TOOLS / 'ci_checks.py', self.tools / 'ci_checks.py')
        (self.tools / 'game').write_text(GAME)
        (self.tools / 'test_ci_checks.py').write_text(UNIT)
        (self.tools / 'test_rule.cpp').write_text('int main() {}\n')

    def check(self, *messages, success=False, **environment):
        result = subprocess.run(
            [sys.executable, '-B', self.tools / 'ci_checks.py'], cwd=self.tools.parent,
            env={**os.environ, **environment}, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            text=True, timeout=30)
        self.assertEqual(result.returncode == 0, success, result.stdout)
        for message in messages:
            self.assertIn(message, result.stdout)
        return result.stdout

    def test_new_suites_run_once_and_native_work_is_separate(self):
        (self.tools / 'test_extra.py').write_text(UNIT)
        (self.tools / 'test_extra.cpp').write_text(
            '#ifdef NDEBUG\n#error assertions disabled\n#endif\n'
            'static_assert(__cplusplus >= 202002L);\nint main() {}\n')
        (self.tools / 'test_01.py').write_text(UNIT)
        before = set(self.tools.rglob('*'))
        log = self.check('test_extra.py', 'test_extra.cpp', '3 Python tests', '2 C++',
                         'NOT RUN', 'Unreal', 'new_walk', 'installed', 'recovery', success=True)
        self.assertEqual(log.count('test_extra.Example.test_one'), 1)
        self.assertEqual(set(self.tools.rglob('*')), before)

    def test_missing_dependencies(self):
        self.check('absent-compiler', CXX='absent-compiler')
        self.check('git', PATH='', CXX=shutil.which('clang++') or '/bin/false')

    def test_compile_and_executable_failures(self):
        for body in ('#error broken rule', 'int main() { int unused; }',
                     'int main() { return 7; }'):
            with self.subTest(body=body):
                (self.tools / 'test_rule.cpp').write_text(body + '\n')
                self.check('test_rule.cpp', 'FAIL')

    def test_omitted_and_broken_python_checks(self):
        failure = UNIT.replace('True)', 'False)')
        for body in ('', 'import missing_test_dependency', failure, 'raise SystemExit(0)',
                     failure.replace('    def', '    @unittest.expectedFailure\n    def'),
                     'from test_ci_checks import Example',
                     UNIT.replace('self.assertTrue(True)', 'self.skipTest("unavailable")'),
                     UNIT.replace('class Example', '@unittest.skip("skip")\nclass Example')):
            with self.subTest(body=body):
                (self.tools / 'test_more.py').write_text(body)
                self.check('test_more', 'FAIL')

    def test_unknown_or_nested_test_is_not_silently_dropped(self):
        for name in ('test_new.cc', 'test-bad.py', 'sub/test_new.py', 'sub/test_new.cpp',
                     'new_test.py'):
            with self.subTest(name=name):
                path = self.tools / name
                path.parent.mkdir(exist_ok=True)
                path.write_text(UNIT)
                self.check(name, 'FAIL')
                path.unlink()

    def test_missing_suites_and_bad_native_inventory(self):
        for name in ('test_ci_checks.py', 'test_rule.cpp'):
            with self.subTest(name=name):
                path = self.tools / name
                original = path.read_bytes()
                path.unlink()
                self.check('FAIL')
                path.write_bytes(original)
        for cases in ("()", "CASES + ('first',)", "CASES[:-2]", "CASES + ('installed',)",
                      "CASES + ('',)"):
            with self.subTest(cases=cases):
                (self.tools / 'game').write_text(GAME + '\nCASES = ' + cases)
                self.check('FAIL')

    def test_syntax_checked_without_importing_engine_scripts(self):
        script = self.tools / 'create_assets.py'
        script.write_text('import unreal\n')
        self.check(success=True)
        script.write_text('import (\n')
        self.check('create_assets.py', 'FAIL')


class RuleInputs(unittest.TestCase):
    def test_climate_rules_use_the_catalog_and_disposable_variants(self):
        from ci_checks import rule_inputs

        catalog = TOOLS.parent / 'Game/Yonderwood/Content/Tuning/climates.json'
        original = catalog.read_bytes()
        with tempfile.TemporaryDirectory() as temp:
            scratch = Path(temp)
            _, plain = rule_inputs('climate_import', scratch)
            _, continuity = rule_inputs('climate_crossing_continuity', scratch)
            _, crossing = rule_inputs('climate_crossing_import', scratch)
            self.assertEqual(plain, [catalog])
            self.assertEqual(continuity, crossing[:2])
            self.assertEqual(len(crossing), 5)
            self.assertEqual(crossing[0], catalog)
            self.assertTrue(all(p.parent == scratch for p in crossing[1:]))
            self.assertEqual([json.loads(p.read_bytes())['revision'] for p in crossing[1:3]],
                             ['crossing-shared-1', 'crossing-heath-1'])
        self.assertEqual(catalog.read_bytes(), original)


class ProjectInventory(unittest.TestCase):
    def test_existing_suites_are_still_present(self):
        # A deleted file disappears from discovery. New suites need no registration.
        python = """bend_report bend_route bend_walk build_boundaries build_scope canopy_integration
                    canopy_walk character_boundaries check_catalog ci_checks climate_crossing_data
                    climate_crossing_profile climate_crossing_proof climate_crossing_walk climate_proof
                    climate_walk contact_film contact_walks cottage_walk distant_time distant_walk footing_walk
                    forecast_walk free_hand_walk garden_binding_walk homestead interaction_ids landscape
                    medieval menu_walk nearby_walk overlap performance_report place_routes
                    place_sound_walk place_walk placement_walks platform_package portable_roundtrip
                    portable_walk probe release_summary release_train resident_walks river_walk
                    run_settlement_profile settlement_history settlement_profile settlement_walk
                    storm_walk storm_wiring story_queue touch_checks valley_weather_walk village
                    village_walk weather weather_observations weight_walks window_mix world_reacts_walk"""
        cpp = """baker_behavior bend_approach bend_detail bend_meshes bend_ownership blanket_fold
                 breeze_response bucket canopy canopy_crown canopy_distance canopy_placement
                 canopy_species care carry_response climate_boundary climate_catalog climate_crossing
                 climate_crossing_continuity climate_crossing_import climate_import cooking_action
                 cottage_objects crank_grip dawn_schedule distant_time errand family_memory farm_objects
                 footfall footing footing_bridge footing_path footing_slopes garden garden_dawn
                 garden_selection ground_surface hand_action handle_fingers handle_grip homestead_sound
                 kitchen_response loft lunch mill_sound_site mill_visit nearby_bells nearby_index
                 nearby_queries nearby_scale nearby_support nearby_target object_offer outing_clock
                 pail_offer pail_placement pail_weight passing_visit pause_menu place_behavior
                 place_definition place_emitters place_examples place_frame place_registry place_voices
                 portable_codec portable_fixture portable_recovery portable_roundtrip portable_transfer
                 portable_world potter_sight preserves rain_shelter resident_routines resident_sight
                 resident_visit resident_work rigid_carry river_banks river_landing river_passage
                 river_routes river_site road_objects satchel settlement_home settlement_neighbor
                 settlement_route settlement_scale settlement_trial sheep_follow sheep_press
                 sheep_stroke shutter_contact shutter_linen soft_carry sound_screen storm_cloth
                 storm_motion storm_response storm_sound storm_water supper support_transfer
                 trough_breeze valley_air valley_mist valley_rain valley_sky_light valley_weather
                 village_contacts village_foundation village_kit village_plans village_sound
                 visit_dialogue weather_clock weather_draw weather_endpoint weather_schedule
                 weather_transition wheel_sound window_wind"""
        for names, suffix in ((python, 'py'), (cpp, 'cpp')):
            required = {f'test_{name}.{suffix}' for name in names.split()}
            self.assertEqual(required - {p.name for p in TOOLS.iterdir() if p.is_file()}, set())


if __name__ == '__main__':
    unittest.main()
