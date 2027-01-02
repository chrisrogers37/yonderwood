# Local Development packages for Mac and Windows

Use this procedure for a new, approved candidate. `Tools/platform_package.py` never switches a player’s install. A plan, a fixture pass and a validated archive each leave native gameplay **untested**. Keep binaries, paths, logs and evidence local. This procedure covers no distribution or signing changes.

## Prepare one native checkout per platform

Use Git and Python 3.10+ at the repository root. Use a fresh, dedicated checkout of the agreed commit, one writer and ordinary local directories. Keep `Game` and `Tools` clean, including all tracked farm assets. Commit a new `build` value in `Game/Yonderwood/Content/Tuning/farm.json` before packaging. Start with a lowercase letter or digit. Use up to 64 lowercase letters, digits, hyphens or underscores, for example `farm-042`. Avoid Windows device names and the reserved `win64-local`. Keep the same ID and commit across hosts. Never share their output directories.

Set `UE_ROOT` to the local UE 5.9 installation **containing** `Engine`. Check the native architecture, `Engine/Build/Build.version`, batch scripts and editor executable. Only a real build exercises the compiler and SDK.

- On Apple silicon use arm64 Python and compatible Xcode at `/Applications/Xcode.app`. Check [Epic’s macOS requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine).
- On x64 Windows use x64 Python, the C++ game development workload and a compatible Windows SDK. Check [Epic’s Visual Studio setup](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine). Spaces are fine. Avoid batch metacharacters such as `%`, `&`, `(`, `)` and `!` in engine and checkout paths. The test host needs the runtime prerequisites already present. `DefaultGame.ini` excludes the prerequisite installer.

Only `plan` works across hosts. Inspect the JSON commands and `planned` status. Plans show paths on the planning host. Regenerate on the target host before packaging. Use `py -3` in place of `python3` on Windows.

```sh
python3 -B Tools/platform_package.py plan Mac
python3 -B Tools/platform_package.py plan Win64
```

Stop on any nonzero exit. `package` reserves the ID, runs the native tools and checks the archive. The checks cover required cooked files, binary headers, declared sections or segments, entry points and a directory fingerprint. Native loading and gameplay still need separate tests. Keep the schema 1 receipt at `Evidence/<id>/platform-package.json`. It records the host architecture, engine version, `build_id`, Git `revision`, `platform`, `commands`, `inputs`, archive `sha256` and status `packaged`. The input fingerprint covers non-ignored game sources and `Tools/create_assets.py`. Record exact engine, compiler, OS and SDK versions separately. `validate` rechecks the candidate against the checkout and receipt. Preserve failed outputs for diagnosis. On drift or a consumed ID, correct the cause and start a new version. Never edit a receipt to match changed files.

## Mac

```sh
python3 -B Tools/platform_package.py package Mac
python3 -B Tools/platform_package.py validate Mac
```

`Tools/build.py` builds `YonderwoodEditor` and packages the arm64 game under `Builds/<id>/Mac/Yonderwood.app`. Leave the existing shortcut alone during packaging.

At the separate, authorized playtest gate, run `validate Mac` again immediately before `Tools/game verify --resume`. Review the full passing `Evidence/<id>/report.json`, its artifact hash and independent reviews. Only at the approved installation gate, with the player’s session closed and a known working fallback retained, repeat `validate Mac` before `Tools/game install --resume`. **Install changes the live shortcut.** Check the passing recovery rehearsal (`rollback_checked`), previous working build, installed launch check, installed build ID, resolved path and hash. Run the read-only check `python3 -B Tools/platform_package.py installed Mac` to match the installed release against the package records. This summary checks package consistency. A playable train also requires the full [release checks](release-trains.md) for every walk and the recovery launch. On failure, check whether automatic recovery already restored the previous build before considering `Tools/game rollback`. Verify the recovered shortcut and launch separately.

## Windows

```powershell
py -3 -B Tools/platform_package.py package Win64
py -3 -B Tools/platform_package.py validate Win64
py -3 -B Tools/platform_package.py stage Win64
```

Run each line only after the previous one succeeds. Under `Engine/Build/BatchFiles`, `Build.bat YonderwoodEditor Win64 Development` builds the editor target. `RunUAT.bat BuildCookRun` builds the Yonderwood game for `-platform=Win64`, cooks `/Game/Farm/Evening` and archives Development content with Pak and IoStore in `Builds/<id>/Windows`. See [Epic’s BuildCookRun stages](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine). A successful native command moves only the newly generated `CookerOpenOrder.log` and `EditorOpenOrder.log` from `Game/Yonderwood/Build/Windows/FileOpenOrder` into that version’s evidence before comparing source inputs. Existing logs there block packaging. The separate `stage Win64` command makes a local review copy under `Builds/Win64-local/<id>`.

### Native playtest and recovery

1. Keep the archive and staged tree sealed. In an isolated test account, copy the entire staged game to a fresh, empty scratch location outside the checkout. Never merge into an existing game. From the repository root, replace the example path with the copy’s directory containing `Yonderwood.exe` and run this before launch.

   ```powershell
   py -3 -B -c "import sys, pathlib; sys.path.insert(0, 'Tools'); import install; print(install.fingerprint(pathlib.Path(sys.argv[1])))" "C:\Test Runs\farm-042"
   ```

2. Compare the full directory digest to the receipt’s `sha256`. Stop on a mismatch. Record that digest before play. With playtest authorization, launch the copy’s root `Yonderwood.exe` bootstrap and confirm the running game comes from its `Yonderwood/Binaries/Win64/Yonderwood.exe`. Keep runtime logs and Saved data away from the sealed trees.
3. Confirm the build ID and Evening map, a rendered doorstep, movement with WASD, drag to look, click or E to interact, Esc to pause and resume, and focus recovery after Alt+Tab. Walk outside, return to the cottage and share supper in one session. Try skipping supper on another outing. Quit and relaunch. Inspect logs for missing assets, runtime errors or crashes.
4. Record tester, date, host, ID, revision, digest, checks, failures and log locations privately. Re-run `validate Win64`. Only after all checks pass, run `py -3 -B Tools/platform_package.py promote Win64 --tested-sha256 <digest>` with the exact recorded digest substituted. This acknowledges a manual test. It cannot prove one took place.
5. Inspect `Builds/Win64-local/current.json`. Promotion only changes this local review pointer. It pins the directory digest and a hash of the complete validated receipt for each version. Keep the prior staged copy and receipt. For the next version, retain this host’s local directories and start with clean source at its approved commit. With a previous version available, `py -3 -B Tools/platform_package.py rollback Win64` checks that version against its own receipt before switching the pointer back. Confirm the restored ID and digest and repeat the disposable-copy launch check. If recovery cannot be verified, stop and preserve both versions. Neither command updates a launcher.

For portable fixture checks run `python3 -B -m unittest discover -s Tools -p test_platform_package.py`. Track unrun native packaging, launch, playtest and recovery checks separately for each platform.
