# Source checks

Run the same check as the [GitHub Actions job](../.github/workflows/source-checks.yml) from the repository root on Linux or macOS.

```sh
python3 -B Tools/ci_checks.py
```

Use Python 3.11 or newer, Git with `git init -b`, and `clang++` with C++20 support. Set `CXX` to one executable name or absolute path to select another compiler for the standalone suites. Keep `clang++` on `PATH` for the Python climate fixture. The tests use POSIX file locks, symlinks and an executable temporary directory. They need no Python packages, Unreal installation, private files or prior builds.

## Read the log

- **NOT RUN** lists the work left for native hosts. The command reads the scenario names from [Tools/game](../Tools/game) without starting its CLI.
- **Python** checks the syntax of the tools, then runs each discovered `unittest` suite. Look for a test name and traceback on failure. The probe, installation and Git tests use disposable fixtures.
- **C++** builds and runs every discovered rule suite in temporary storage with assertions enabled and warnings treated as errors. This includes the crossing import suite outside the native runner's rule list. Climate checks use the tracked catalog and disposable variants. Each passing executable gets a `PASS` line. On failure, look for the last `Checking` line and the compiler or process diagnostic.
- **PASS  Portable source checks** gives the totals. Only exit code zero means the portable suite passed. A failure can stop later checks from running.

Add portable tests directly under `Tools/` as `test_NAME.py` or `test_NAME.cpp`. Use a Python identifier for the stem and a standalone `main` for C++. New files run automatically. Nested or unclassified test files, missing dependencies, empty modules, skipped tests and expected failures fail the job. Update [ProjectInventory](../Tools/test_ci_checks.py) when adding, renaming or retiring suites so accidental deletions fail too. Keep native checks in the release runner.

## What still needs a host

| Host | Outstanding work |
| --- | --- |
| Mac with Unreal and Xcode | Editor asset generation when needed, native build, cooking and packaging. Run the full packaged suite in `Tools/game verify`, including the real-time market route, performance and window checks. Inspect rendered frames, audio and measurements. |
| Mac release host | The `ditto` recovery fixture, bad-update recovery through `first`, package fingerprints, promotion, the `installed` shortcut walk and rollback checks. Launcher changes also need the Swift build, signature and target checks. |
| Windows with Unreal | Editor and game builds, native packaging, staged launch, playtest and local recovery checks. |
| Players on target hardware | Physical controls, focus changes, readability, sound and feel. |

A portable pass gives no packaged or installed build result. The release lead still verifies the exact candidate and handles installation separately.

## GitHub Actions

[Ordinary pull requests](https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows#pull_request) check the proposed merge when opened, reopened or updated. Pushes run only on `main`, avoiding a second run for a topic branch push. When recording a PR result, match its head and base to the tested merge. Check the resulting `main` commit separately.

The single job uses the [Ubuntu 24.04 hosted image](https://github.com/actions/runner-images/blob/main/images/ubuntu/Ubuntu2404-Readme.md) and its installed tools. The workflow grants [read access to repository contents](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax#permissions), pins [checkout](https://github.com/actions/checkout) to a full commit with credential persistence disabled and sets a ten-minute job limit. It has no secrets, caches, uploads, deployment or merge steps. Review the release and verify its full commit before updating the pin.
