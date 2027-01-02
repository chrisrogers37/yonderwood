"""Run portable Yonderwood source checks on Linux or macOS."""
import importlib
import json
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest


TOOLS = Path(__file__).resolve().parent


def inventory():
    """Check Python syntax without importing editor scripts. Account for every test."""
    python, rules = [], []
    for path in sorted(TOOLS.rglob('*')):
        relative = path.relative_to(TOOLS)
        if '__pycache__' in relative.parts or path.is_dir():
            continue
        if path.suffix == '.py':
            compile(path.read_bytes(), str(relative), 'exec')
        if not (path.name.startswith('test') or path.stem.endswith('_test')):
            continue
        if (path.parent != TOOLS or not path.stem.startswith('test_') or path.stem == 'test_'
                or not path.stem.isidentifier() or path.suffix not in ('.py', '.cpp')
                or path.is_symlink()):
            raise ValueError(f'Unclassified test {relative}. Use Tools/test_NAME.py or .cpp')
        (python if path.suffix == '.py' else rules).append(path)
    if TOOLS / 'test_ci_checks.py' not in python or not rules:
        raise ValueError('Missing test_ci_checks.py or no C++ rule suites')
    return python, rules


def report_native():
    # Load the same inventory as the release runner, without invoking its CLI.
    cases = runpy.run_path(str(TOOLS / 'game')).get('CASES')
    if (not isinstance(cases, tuple) or not all(isinstance(n, str) and n.isidentifier() for n in cases)
            or len(set(cases)) != len(cases) or 'installed' in cases
            or not {'first', 'market_time', 'performance', 'window'}.issubset(cases)):
        raise ValueError('Invalid packaged case list in Tools/game')
    print('NOT RUN (Mac with Unreal and Xcode)    build, cook, package and review frames and audio')
    print(f'NOT RUN ({len(cases)} packaged Unreal scenarios)    ' + ', '.join(cases))
    print('NOT RUN (Mac)    ditto recovery fixture, recovery launch through first, promotion, '
          'installed shortcut, fingerprints and rollback')
    print('NOT RUN (Mac launcher)    Swift build, signature and target checks')
    print('NOT RUN (Windows with Unreal)    native build, package, staged launch and playtest')
    print('NOT RUN (human playtest)    controls, focus changes, readability, sound and feel')


def test_ids(suite):
    for test in suite:
        if isinstance(test, unittest.TestSuite):
            yield from test_ids(test)
        else:
            yield test.id()


def python_checks(paths):
    suite = unittest.TestSuite()
    seen = set()
    for path in paths:
        print('Loading', path.name, flush=True)
        module = importlib.import_module(path.stem)
        if Path(module.__file__).resolve() != path:
            raise ValueError(f'Wrong test module loaded for {path.name}')
        tests = unittest.defaultTestLoader.loadTestsFromModule(module)
        if not tests.countTestCases():
            raise ValueError(f'No unittest cases in {path.name}')
        for name in test_ids(tests):
            if name in seen:
                raise ValueError(f'Duplicate test {name} in {path.name}')
            seen.add(name)
        suite.addTests(tests)
    count = len(seen)
    result = unittest.TextTestRunner(stream=sys.stdout, verbosity=2, buffer=True).run(suite)
    if (not result.wasSuccessful() or result.testsRun != count or result.skipped
            or result.expectedFailures):
        raise ValueError(f'Python checks require all {count} tests to run and pass')
    return count


def rule_inputs(name, scratch):
    """Extra compiler arguments and input files for the standalone climate rules."""
    if name not in ('climate_import', 'climate_crossing_continuity', 'climate_crossing_import',
                    'storm_response', 'valley_weather', 'weather_schedule'):
        return [], []
    project = TOOLS.parent / 'Game/Yonderwood'
    source = project / 'Source/Yonderwood'
    extra = [source / 'ClimateImport.cpp']
    catalog = project / 'Content/Tuning/climates.json'
    if not name.startswith('climate_crossing_'):
        return extra, [catalog] if name == 'climate_import' else []

    from climate_crossing_data import row, variant
    extra.extend(['-I', source])
    data = json.loads(catalog.read_bytes())
    inputs = [catalog]

    def add(label, sample):
        path = scratch / (label + '.json')
        path.write_text(json.dumps(sample))
        inputs.append(path)

    add('shared', variant(data, 'shared'))
    if name == 'climate_crossing_import':
        third = variant(data, 'third')
        add('third', third)
        row(third['profiles'], 'climate.heath')['events']['clear']['percent'] = 12.49
        add('bad_weights', third)
        row(data['regions'], 'weather.neighbor')['profile'] = 'climate.absent'
        add('bad_reference', data)
    return extra, inputs


def cpp_checks(compiler, paths):
    with tempfile.TemporaryDirectory(prefix='yw-rules-') as temp:
        for path in paths:
            exe = Path(temp) / path.stem
            print('Checking', path.name, flush=True)
            extra, inputs = rule_inputs(path.stem.removeprefix('test_'), Path(temp))
            subprocess.run([compiler, '-std=c++20', '-Wall', '-Wextra', '-Werror', '-UNDEBUG',
                            path, *extra, '-o', exe], check=True, cwd=temp, timeout=60)
            subprocess.run([exe, *inputs], check=True, cwd=temp, timeout=15)
            print('PASS', path.name, flush=True)


def main():
    if len(sys.argv) != 1:
        raise ValueError('Run python3 -B Tools/ci_checks.py without extra arguments')
    if not __debug__:
        raise ValueError('Run Python with assertions enabled')
    if not shutil.which('git'):
        raise ValueError('Missing dependency git')
    cxx = os.environ.get('CXX', 'clang++')
    compiler = shutil.which(cxx)
    if not compiler:
        raise ValueError(f'Missing C++20 compiler {cxx!r}. Set CXX to a compiler executable')
    modules, rules = inventory()
    report_native()
    count = python_checks(modules)
    cpp_checks(Path(compiler).absolute(), rules)
    print(f'PASS  Portable source checks    {count} Python tests in {len(modules)} modules, '
          f'{len(rules)} C++ rule suites')


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, SyntaxError, ImportError, subprocess.SubprocessError, SystemExit) as error:
        sys.exit(f'FAIL  {error}')
