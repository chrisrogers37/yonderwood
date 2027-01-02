"""Discover this checkout's verification modules and validate their runner inputs."""
from dataclasses import dataclass
from functools import lru_cache
import hashlib
import importlib
import inspect
import json
from pathlib import Path
import re
import runpy
from typing import Callable, Optional
import unittest

TOOLS = Path(__file__).resolve().parent


@dataclass(frozen=True)
class Case:
    factory: Callable
    detail: bool = False
    fixed: bool = True
    native_window: bool = False
    evidence: tuple = ()


@dataclass(frozen=True)
class Feature:
    order: int
    cases: tuple
    rules: tuple = ()
    tests: tuple = ()
    depends: tuple = ()
    installed: Optional[Callable] = None


def unique(kind, values):
    seen = set()
    for name in values:
        if not re.fullmatch(r'[a-z][a-z0-9_]*', name) or name in seen:
            raise ValueError(f'Invalid or duplicate {kind}: {name}')
        seen.add(name)


def source(path):
    if path.is_symlink() or not path.is_file() or not path.stat().st_size:
        raise ValueError(f'Missing, empty or linked harness input: {path}')
    return path


def definitions():
    directory = TOOLS / 'checks'
    if directory.is_symlink() or not (directory / 'legacy.py').is_file():
        raise ValueError('Expected a local checks directory with legacy.py')
    paths = sorted(directory.glob('*.py'))
    unique('module', [p.stem for p in paths])
    return [source(p) for p in paths]


def function_file(function):
    if not inspect.isfunction(function):
        raise ValueError(f'Expected a walk function: {function}')
    path = Path(inspect.getfile(function)).absolute()
    if path.parent != TOOLS:
        raise ValueError(f'Walk must be defined directly in Tools: {path}')
    return path.name


class Catalog:
    def __init__(self):
        import scenarios

        # Neither the shortcut check nor the optional timing probe belongs in the candidate suite.
        self._separate = {'installed': Case(scenarios.installed, detail=True),
                          'village_cost': Case(scenarios.village_cost, fixed=False)}
        self.cases = {}
        self.installed = []
        self._files = {'game', 'build.py', 'probe.py', 'playtest.py', 'scenarios.py',
                       'install.py', 'check_catalog.py'}
        features = {}
        for path in definitions():
            module = runpy.run_path(str(path))
            feature = module.get('FEATURE')
            if not isinstance(feature, Feature) or not feature.cases or not (feature.tests or feature.rules):
                raise ValueError(f'{path.name} needs a feature with walks and tests')
            if type(feature.order) is not int or feature.order < 0 or feature.order in features:
                raise ValueError(f'Invalid or duplicate order in {path.name}: {feature.order}')
            if not all(isinstance(seq, tuple) for seq in
                       (feature.cases, feature.rules, feature.tests, feature.depends)):
                raise ValueError(f'Use ordered tuples in {path.name}')
            aliases = module['COVERAGE'] if path.name in ('legacy.py', 'regions.py') else None
            features[feature.order] = feature, aliases

        rules, tests, coverage = [], [], []
        for order in sorted(features):
            feature, aliases = features[order]
            names = []
            for case in feature.cases:
                if not isinstance(case, Case) or not isinstance(case.evidence, tuple):
                    raise ValueError(f'Invalid case at order {order}')
                self._files.add(function_file(case.factory))
                name = case.factory.__name__
                if name in self.cases or name in self._separate or name in ('recovery', 'proof'):
                    raise ValueError(f'Reserved or duplicate case: {name}')
                if any(type(v) is not bool for v in (case.fixed, case.detail, case.native_window)):
                    raise ValueError(f'Invalid dispatch flags: {name}')
                unique('evidence', case.evidence)
                self.cases[name] = case
                names.append(name)
            coverage.extend(names if aliases is None else aliases)
            if feature.installed is not None:
                self._files.add(function_file(feature.installed))
                self.installed.append(feature.installed)
            rules.extend(feature.rules)
            tests.extend(feature.tests)
            self._files.update(feature.depends)
        unique('case', self.cases)
        unique('rule', rules)
        unique('coverage', coverage)
        unique('installed step', [f.__name__ for f in self.installed])
        self.rules, self.tests, self.coverage = tuple(rules), tuple(tests), tuple(coverage)
        self._files.update(f'test_{rule}.cpp' for rule in rules)
        self._files.update(tests)
        for filename in self._files:
            if filename in ('fixtures/interaction_ids.json', 'fixtures/portable-world-v1.txt'):
                if (TOOLS / 'fixtures').is_symlink():
                    raise ValueError('Linked fixtures directory')
                continue
            if filename != 'game' and not re.fullmatch(r'[a-z][a-z0-9_]*\.(py|cpp|h)', filename):
                raise ValueError(f'Invalid Tools dependency: {filename}')
        legacy_tests = self._legacy_tests()
        if len(set(tests)) != len(tests) or legacy_tests.intersection(tests):
            raise ValueError('Duplicate Python test')
        for filename in tests:
            if not re.fullmatch(r'test_[a-z0-9_]+\.py', filename):
                raise ValueError(f'Invalid Python test: {filename}')
        self.loaded_id = self.harness_id()

    @staticmethod
    def _legacy_tests():
        # Keep module tests disjoint from the existing runner commands.
        patterns = (
            'test_place_sound_walk.py', 'test_interaction_ids.py', 'test_resident_walks.py',
            'test_build_boundaries.py', 'test_character_boundaries.py', 'test_weight_walks.py',
            'test_river_walk.py', 'test_footing_walk.py', 'test_garden_binding_walk.py', 'test_probe.py',
            'test_*settlement*.py', 'test_*touch*.py', 'test_bend*.py', 'test_canopy*.py',
            'test_climate*.py', 'test_distant*.py', 'test_forecast_walk.py', 'test_menu_walk.py',
            'test_nearby*.py', 'test_place_routes.py', 'test_place_walk.py', 'test_portable*.py',
            'test_storm*.py', 'test_valley_weather_walk.py', 'test_village_walk.py',
            'test_weather_observations.py', 'test_window_mix.py', 'test_world_reacts_walk.py',
        )
        return {path.name for pattern in patterns for path in TOOLS.glob(pattern)}

    def inputs(self):
        names = self._files | self._legacy_tests()
        names.update(path.relative_to(TOOLS).as_posix() for path in definitions())
        return sorted(names)

    def harness_id(self):
        digest = hashlib.sha256()
        for name in self.inputs():
            content = source(TOOLS / name).read_bytes()
            digest.update(name.encode() + b'\0' + hashlib.sha256(content).digest())
        return digest.hexdigest()

    def case(self, name):
        return self._separate[name] if name in self._separate else self.cases[name]

    def walk(self, name):
        case = self.case(name)
        walk = case.factory()
        labels = [step.split()[1] for step in walk.steps if step.startswith(('shot ', 'record '))]
        unique('state', labels)
        if not labels or 'result' in labels or labels != list(walk.expected):
            raise ValueError(f'Invalid state or screenshot names: {name}')
        if set(case.evidence).difference(labels):
            raise ValueError(f'Missing required evidence for {name}: {case.evidence}')
        return walk

    def validate(self):
        for name in (*self.cases, *self._separate):
            self.walk(name)
        for filename in self.tests:
            module = importlib.import_module(Path(filename).stem)
            loader = unittest.TestLoader()
            suite = loader.loadTestsFromModule(module)
            if loader.errors or Path(module.__file__).resolve() != TOOLS / filename or not suite.countTestCases():
                raise ValueError(f'No local unit tests in {filename}')


@lru_cache(maxsize=1)
def catalog():
    return Catalog()


if __name__ == '__main__':
    # Use the same module identity as declarations importing Case and Feature.
    from check_catalog import catalog
    checks = catalog()
    checks.validate()
    print(json.dumps(dict(cases=list(checks.cases), rules=checks.rules, tests=checks.tests,
                          coverage=checks.coverage, inputs=checks.inputs(), harness=checks.loaded_id),
                     indent=2))
