# Two climates on one road

The farm and Glenoran share `weather.valley`. The optional road uses two existing
places. In `crossing-1`, `fixture.home` uses `weather.home` with the valley profile
and `fixture.neighbor` uses `weather.neighbor` with a rain-only profile. The two
yards still occupy one geographical region. Their object IDs stay fixed.

A single weather region gives every place bound to it the same history. Separate
regions with the same profile have the same odds but can draw different events.
At the seam, blend the two sampled environments over 520 cm centered on the
boundary. Use the accepted position, including reversals. Apply shelter after
blending and keep one rain voice. Motion advances on active play time. A wait
or test restore recomputes the forecast at the committed world second. Keep the
seed and catalog revision with test snapshots.

## Add a third profile

Start with the validated [catalog](../Game/Yonderwood/Content/Tuning/climates.json).
Copy the valley profile as `climate.heath`, change the four percentages below,
point only `weather.neighbor` at it and set the revision to `crossing-heath-1`.
That costs one new profile, one binding edit and one revision in the catalog,
plus a new package ID in `farm.json`. No new place, C++ branch or asset is needed.

| Event | Valley chance | Valley bins | Heath chance | Heath bins |
| --- | ---: | --- | ---: | --- |
| Clear | 45% | 0–4499 | 12.5% | 0–1249 |
| Overcast | 30% | 4500–7499 | 22.5% | 1250–3499 |
| Rain | 15% | 7500–8999 | 25% | 3500–5999 |
| Mist | 10% | 9000–9999 | 40% | 6000–9999 |

One draw per region covers each 14,400-second period from midnight. The first
1,200 seconds ease into a changed event. Successive periods may match. A day
has six chances and no quota. The import test checks every bin and separately
prints observed frequencies over 10,000 periods. At seed 61226 the valley sample
was 4,537 clear, 3,017 overcast, 1,468 rain and 978 mist.

From the project root, generate the examples outside the source tree. The shared
control points both places at `weather.home` and uses one sample. The importer
rejects a total of 99.99%, a missing profile, duplicate IDs or a transition as
long as the period. Keep the last valid file and fix the field it reports.

```sh
set -eu
trial=$(mktemp -d)
tuning=Game/Yonderwood/Content/Tuning
src=Game/Yonderwood/Source/Yonderwood
for mode in contrast shared third; do
    python3 -B Tools/climate_crossing_data.py "$tuning/climates.json" "$mode" > "$trial/$mode.json"
done
clang++ -std=c++17 -Wall -Wextra -Werror Tools/test_climate_import.cpp "$src/ClimateImport.cpp" -o "$trial/import"
"$trial/import" "$trial/contrast.json" "$trial/shared.json" "$trial/third.json"
python3 -B Tools/test_climate_crossing_data.py
python3 -B Tools/test_climate_crossing_proof.py
```

## Compare two Mac packages

These are example IDs and commands. Use a disposable complete checkout with
generated game assets already present, an idle build slot and both IDs unused.
Continue in the same shell. The loop changes the two tuning files in this copy.
It records inputs before each package, uses the regular candidate lock and runs
only the packaged climate walk. Keep the original builds, locks and captures.
A changed catalog requires a fresh package because the app reads staged tuning
at startup.

```sh
for mode in contrast third; do
    id="crossing-$mode-example-01"
    test ! -e "Builds/$id"
    test ! -e "Evidence/$id"
    cp "$trial/$mode.json" "$tuning/climates.json"
    python3 -B - "$tuning/farm.json" "$id" <<'PY'
import json, pathlib, sys
path = pathlib.Path(sys.argv[1])
farm = json.loads(path.read_text())
farm["build"] = sys.argv[2]
path.write_text(json.dumps(farm, indent=2) + "\n")
PY
    python3 -B Tools/climate_proof.py record
    PYTHONPATH=Tools python3 -B - <<'PY'
import runpy
game = runpy.run_path("Tools/game")
game["candidate"]()
if game["test"]("climate_walk")["result"] != "pass":
    raise SystemExit("Climate walk failed")
PY
done
python3 -B Tools/climate_crossing_proof.py Evidence/crossing-contrast-example-01/climate_walk-* \
    --compare Evidence/crossing-third-example-01/climate_walk-*
```

The comparison reuses [the climate package checks](Climate.md) to inspect both
paks and replay the observations. It requires identical remaining inputs and
farm settings. Check the neighbor’s profile changed from rain to heath and
the normal valley and both place IDs stayed intact.

## Review a release candidate

For a fresh **crossing-1** candidate, use its own build ID, run
`python3 -B Tools/climate_proof.py record` before packaging, then run the full
`python3 -B Tools/game verify`. From this same checkout run

```sh
id=$(PYTHONPATH=Tools python3 -B -c 'import build; print(build.version())')
python3 -B Tools/climate_crossing_proof.py "Evidence/$id/report.json"
```

Archive the emitted image and state hashes. The runner pins each PNG digest.
State hashes are first recorded here. Review the pairs visually as well.

* At world second 60,120 the home draw 5053 gives overcast and neighbor draw
  8012 gives rain in the contrast example, mist with heath. Compare both views
  and look for an abrupt change when reversing on the road.
* First check that the home save is refused at the neighbor and the player
  can walk back. Compare the return and tomorrow at 146,520. A coincidentally
  matching event tomorrow is valid. From the saved home time, four more hours
  reach 74,520, when the home draw 7693 gives rain. Compare that wet view with
  the first restored frame at 60,120. Check for a lingering rain field, wrong
  sky or duplicated sound. The test reads that frame before the next input.
* Check `valley_weather_motion/barn` for a dry roof interior and outdoor rain,
  `quiet/beacon` for the muted farm and `shared_supper/served` for two bowls
  of onion soup. Check actual audio and motion separately from the stills.

## Measure a round trip

Keep a copy of this revision’s Tools/bend_route.py in a private driver
directory. Use that same file against the verified predecessor checkout
and its matching package. Reserve solo time, close only your own rehearsals,
and record the path printed by the driver. Both sides use the existing 16 cm
endpoint tolerance, so an 80 ms frame cannot step over the entire target.

```sh
PYTHONPATH="$DRIVER:Tools" python3 -B - <<'PYTHON'
from bend_route import record
print(record("home-first", True, matched=True))
PYTHON
```

After verification of the new package, use the same machine and settings,
one process at a time. These are real-time runs with live streaming geometry
and audio at 1280 by 720. Each starts a fresh rehearsal. Keep timing separate
from offscreen screenshots, film recordings and any other work on the Mac.

```sh
# Supply the absolute path printed by the predecessor driver.
: "${BEFORE:?Set BEFORE to the predecessor measurement.json}"
PYTHONPATH=Tools python3 -B - "$BEFORE" <<'PY'
import json
from pathlib import Path
import sys
from bend_route import record
from climate_crossing_profile import CASES, measured

paths = [Path(sys.argv[1])]
for case in CASES:
    paths.append(record("home-first", True, case))
    print(paths[-1], flush=True)
result = measured(paths)
out = paths[1].parent / "comparison.json"
out.write_text(json.dumps(result, indent=2, allow_nan=False) + "\n")
print(out)
PY
```

The six runs add 1, 10 or 100 unused definitions to the real catalog. The
active destination binding, region and profile are first or last. Setup work
is outside the measured legs. Each run makes 20 returns including two early
turnarounds for 44 crossings. Compare the same endpoints in the same order.
Expect two distinct samples, one registered rain field and at most one wet
voice. The shared-region control needs one sample. The trial counts registered
rain and impact meshes, assigned sounds, actual playback and presentation reads. It
checks component counts against the existing detail trace. Inspect cold and
warm p95 and p99, every interval strictly above 50 ms, and the 20 memory
readings per side. Repeat unexplained drift under the same conditions.
A process memory slope alone cannot establish an object leak.

To repeat the analysis, pass the seven measurement.json paths in predecessor,
1/10/100 first, 1/10/100 last order to
`python3 -B Tools/climate_crossing_profile.py`. Keep each origin.json beside
its measurement. The driver checks the package locks, inputs and full report.
The comparison rejects mixed hosts, mixed candidates and reused runs.

### Check Mac frame pacing

On a Mac, a packaged live outing uses a ceiling of 120 frames per second or a
lower limit already in effect. The setting lasts for this process. The editor
and fixed-step walks keep their own cadence. A change in display pacing once
allowed over 250 frames per second on the outward leg. The process footprint
then grew on each trip even with one rain field, one voice and two samples.
A slower return hid the peaks in the round-trip average.

Check the live limit in the game log and the frame count on every leg.
For each stop, the existing `rss_bytes` field comes from Unreal’s
`UsedPhysical`. On this Mac it measures process physical footprint, which
can differ from resident RAM. Keep individual samples alongside component,
voice and effect counts. Compare the same package at normal play size and
with the small timing window before attributing a change to the catalog.

## Extend the weather effects

Choose weather in the committed world clock. Bind the two endpoints once
using the registry's crossing and immutable catalog. A time change or
successful test load updates them together. Position controls the blend.
Use the same blended channels for the sky and storm. Read the listener's
shelter after that blend. Advance the breeze and its history on active time.
Keep random draws out of movement, rendering, shelter and audio callbacks.

The trial lives only in the rehearsal process. A saved trial cannot change
its world seed or tuning revision. Leaving the rehearsal discards it.
Rebinding normal game places, starting another world and saving a permanent
history are separate changes.
