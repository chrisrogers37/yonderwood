# Give an existing place different weather

For the current two-place test and its third profile, see
[Two climates on one road](climate-crossing.md). The valley-1 and neighbor-1
package comparison below describes the original import baseline.


Edit [climates.json](../Game/Yonderwood/Content/Tuning/climates.json). A place points to a weather region, which points to a profile. Changing a profile affects **every region that uses it**. The farm and Glenoran must share a weather region. The two test settlements start with separate regions using the same valley profile.

To make only the neighboring settlement rainy, copy `climate.valley` to a second profile named `climate.rain`. Keep its timing and environment settings. Set the percentages for clear, overcast, rain and mist to 0, 0, 100 and 0. Update just the neighbor’s row and set the catalog revision to `neighbor-1`.

```json
{"id": "weather.neighbor", "profile": "climate.rain"}
```

That costs one profile, one changed binding and one revision in one file. No place, map or C++ changes are needed. If another place should share the same weather region, point its place row at that region instead.

Use all four event names. Percentages must total 100 exactly, with at most two decimal places each. The valley’s 45/30/15/10 chances apply per 14,400 world seconds. Adjacent periods can match. Keep the period between 2 and 86,400 whole seconds and the transition positive and shorter than the period. Cloud, precipitation and mist range from 0 to 1. Wind is a multiplier from 0 to 2.

## Check the example

From the project root, generate the complete neighbor example from `valley-1` and check both files with the same C++ importer the game uses.

```sh
trial=$(mktemp -d)
python3 -B Tools/climate_proof.py rain > "$trial/neighbor.json"
src=Game/Yonderwood/Source/Yonderwood
clang++ -std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti Tools/test_climate_import.cpp "$src/ClimateImport.cpp" -o "$trial/check"
"$trial/check" Game/Yonderwood/Content/Tuning/climates.json "$trial/neighbor.json"
python3 -B Tools/test_climate_proof.py
```

Repackage after every catalog change. The game reads the staged file once at startup. Editing a loose file beside an existing app will not update its weather.

## Verify two Mac packages

For each package, set a fresh `build` in `farm.json` and run `python3 -B Tools/climate_proof.py record` immediately before the normal build. Use the original catalog for one and the generated file for the other. Keep every other input identical. Run the packaged `climate_walk` for each before switching inputs. Keep both package locks and original evidence folders.

```sh
python3 -B Tools/climate_proof.py verify "$valley_walk_folder" "$rain_walk_folder"
```

Pass the two actual `Evidence/BUILD/climate_walk-TIMESTAMP` paths. The command checks the inputs and package fingerprints, extracts tuning from each Mac pak with UnrealPak and replays the recorded checks against those bytes. The walk calls `check_observation(source, place, state["climate"])` for the doorstep, Glenoran, home, neighbor and return home. Only the neighbor should change profile. This checks what the game loaded. It does not sample the weather.
