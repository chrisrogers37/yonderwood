# Ground contact and traversal checks

The player's horizontal movement, collisions, pace, stamina and assist settings stay with the existing controller. `Footing.h` resolves the jump and distance travelled on support. `GroundSurface.h` describes the farm's terrain and constructed surfaces. `FootingPath.h` checks swept clearance. `Footfall.h` consumes committed contacts for sound and small vertical cues.

## Add a second location

1. Convert the player's position and candidate endpoint to the same coordinate frame. Use centimetres, Z up and active seconds. A translated or rotated deck can use local XY to evaluate its profile. Return the support height in the same frame as the player's Z.
2. Implement a stable `Support{Z, Region, Material}` sampler. Assign distinct region numbers across each height discontinuity, even when two floors use the same material. Resolve overlaps explicitly. X and Y alone cannot distinguish two stacked floors. Select the active floor before sampling, as with the loft. A support height does not grant admission.
3. Keep local barriers, water, bounds, gate poses and floor selection with the area. Check each straight movement segment against obstacles before committing it. Use sorted box corners. Transform to the obstacle's local frame for a rotated box or gate. Gates retreat along local X. Moveable obstacles use their current pose during a segment. A blocked candidate must leave state and time untouched.
4. At spawn, teleport or an explicit floor transfer, seed both contact and presentation state. Keep the outing clock as the origin for event times. A new press may follow a release within the same input tick. Re-arm once on that explicit edge, then hold the button state constant across substeps. A held button alone cannot restart a jump.
5. Submit at most 7 cm and 80 ms per segment. Split multi-seam paths, narrow ledges and complex crests into simpler patches. The continuous solver handles concave clearance and checks for an interior minimum of a quadratic. It cannot certify arbitrary terrain from sparse samples. The current step limit is strictly below 26 cm, including while airborne. The area still decides whether the ground is reachable.
6. Retry a rejected full move along X or Y. If blocked, spend that time stationary to finish any jump. For each accepted segment forward its events immediately and only once. Use the event position and material for the sound, including when crossing a seam later in the frame. A landing wins a same-frame conflict and suppresses steps for 0.25 s. Muting consumes the cue. Freeze movement and audio clocks on pause.

For example, a ramp 72 cm above the datum and rising along world Y can be tested without any farm coordinates.

```cpp
using namespace Farm::Footing;
const auto floorAt = [](XY p) { return Support{72. + .1 * p.Y, 4, 1}; };
const XY start{315., 700.};
State feet = Spawn(start, floorAt(start));
// After checking admission, with a fresh jump press.
const Result move = TryMove(feet, {315., 705.}, 5./328., 328., true, true, floorAt);
```

`State.Z` is the physical foot height. `ViewZ` is visual only. The smoothing correction is limited to 118 cm/s. On steep grades, the camera also follows the portion of continuous vertical travel beyond that rate. Airborne motion follows the world-space arc. A normalized stride drives up to 0.55 cm of extra eye movement and 0.40 cm of hand movement. There is no added roll or pitch. The original load and fabric responses retain their own settling behavior.

The farm maps earth to 0, timber to 1 and stone to 2. Earth and stone share the existing non-plank samples. Each landing uses the same material family with a slightly stronger attack. Keep material mappings stable if adding sound variants. Count queued samples separately from physical contacts.

## Reproduce

Run from the checkout root with a C++17 compiler and Python 3. The tests use temporary executables.

```sh
(
  set -eu
  out=$(mktemp -d)
  trap 'rm -f "$out/check" && rmdir "$out"' EXIT
  for name in footing footing_bridge footing_slopes footing_path ground_surface footfall
  do
    clang++ -std=c++17 -Wall -Wextra -Werror "Tools/test_$name.cpp" -o "$out/check"
    "$out/check"
  done
  python3 -B Tools/test_footing_walk.py
)
```

Repeat the same bridge test in two coordinate frames. For a new town add a deck with a different origin, elevation and orientation. Include full-rate, low-rate and uneven ticks, both directions, exact seam ties, rejected faces and a corner where endpoints alone pass. Verify one contact with the correct surface at the instant of landing. The short depression fixture compares identical 120 cm spans at 12 cm and 26 cm deep. Only the first is admitted.

On a development package, run `python3 -B Tools/playtest.py footing_walk`, `footing_jump_60` and `footing_jump_120` as separate cases. The first compares unladen and empty-pail trips at 328, 452 and 630 cm/s. It checks both treads, slope reversal and rest, pause midair, the bridge, a pail return and supper. The walking jump lands on earth after about 0.72346 s at X −737.30. Check the same touchdown in both higher-rate cases. At 30 Hz keep changes in absolute eye height within 5 cm per tick on the tested steps and bridge. Verify that the eye still rises over the deck and the feet settle on the measured surface. This limit does not apply to the jump arc or a steep continuous slope.

Inspect `dry_rise.png` with `dry_rise.json` and `dry_rise_rendered.json`. The player looks down the path at the top of a walking jump. The porch trim should leave the path in view. Compare `dry_held.png` after landing. The jump still ends with one sound even when the key stays down. Allow clearance above the highest launch surface when adding an arch or porch in a new area.

Separate probes cover the wading shelf, a deep creek and the Glenoran bank. Wading starts over 3 cm and limits movement to 104 cm/s. The creek rejects samples deeper than 39 cm. The authored river lane can stop movement even at zero depth. The bridge stays open. A blocked jump should finish in place when forward movement stops. Continue to run the standard movement, field, lake, bridge, river, outdoor-only, supper-only and installed checks. Visual comfort, perceived weight and audible quality also need a human pass.
