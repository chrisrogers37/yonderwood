# Registering verification checks

Run `python3 -B Tools/check_catalog.py` from the repository root to validate every declaration and print the ordered candidate walks, C++ rules, feature tests, coverage keys, harness inputs and digest as JSON. Run `python3 -B Tools/test_check_catalog.py` for offline regression tests. Neither command launches Unreal.

## Add a feature

Use [A Free Hand](../Tools/checks/free_hand.py) as a working example. Write one Python declaration in `Tools/checks/`. The catalog executes these trusted local files, so keep module imports free of side effects. Keep the walk implementation, any shared helpers and unit tests directly in `Tools/`. For example, if a pond walk and its tests already exist, add `Tools/checks/pond.py` with the following contents.

```python
from check_catalog import Case, Feature
from pond_walk import pond, installed_pond

FEATURE = Feature(
    order=200,
    cases=(Case(pond, detail=True, evidence=('reed', 'return_home')),),
    tests=('test_pond.py',),
    rules=('pond_level',),
    depends=('water_checks.py',),
    installed=installed_pond,
)
```

- Choose an unused nonnegative order. Lower orders run first within each phase. Each tuple runs in its written order. Give each feature at least one candidate walk and at least one Python test file or C++ rule.
- A walk factory takes no arguments and returns a fresh `scenarios.Walk` or subclass. Its function name is its unique case ID and coverage key. The runner reserves `installed`, `recovery` and `proof` for its own evidence directories. `detail` selects 1920 × 1080. Fixed timing defaults on. Keep the real-time performance and native window checks on their existing settings.
- Every `mark` and `shot` produces a required state. Each `shot` also requires a screenshot. Use `evidence` to name essential checkpoints that must remain in the walk. Use lowercase letters, digits and underscores starting with a letter. Use each label once per walk. The probe owns `result.json`.
- An optional installed step takes the existing walk after a reset. Append actions to that walk. Give new states unique labels across the entire installed walk. The runner retains the final reset and `fresh` check.
- A rule named `pond_level` compiles and runs `Tools/test_pond_level.cpp`. Each Python file must match `test_*.py` and provide discoverable unittest cases. The Mac runner executes these files after the existing verification commands. Files already covered by those commands cannot also be registered.
- Walk and installed-step source files, registered tests, the runner and declarations are fingerprinted automatically. List any other helper filenames in `depends`, including shared test helpers. Use regular, nonempty local files with simple lowercase filenames. Game inputs have a separate fingerprint. The catalog does not infer transitive imports.

The [regional](../Tools/checks/regions.py) and [legacy](../Tools/checks/legacy.py) declarations preserve the original order on either side of A Free Hand, including coverage keys spanning several walks. Leave these declarations alone when adding a feature. The runner reads the candidate inventory from `CASES` and the ordered C++ suite names from `RULES`. Use `catalog().walk(name)` from `check_catalog` for direct factory dispatch.

## Matching evidence

On a Mac verification host, `python3 -B Tools/playtest.py free_hand_walk` runs one packaged walk. `Tools/game verify --resume` reruns the rules and Python checks and revalidates matching walks. Keep performance measurements isolated. Recovery and installed-shortcut testing remain separate native checks.

A successful candidate walk writes `.verified.json` beside its probe result. This receipt binds the walk to the package digest, harness and recorded result and states. Resume checks the newest completed attempt against the current app, build, script, state expectations and frame digests. Missing or stale receipts require a fresh walk. Changing a declaration, a registered input or the set of modules invalidates earlier verification. Start a new process after edits. Never copy a new digest onto old evidence.

Offline tests exercise registration, dispatch and reuse with temporary files and simulated launches. They cannot establish that a packaged game passed, installed or recovered.
