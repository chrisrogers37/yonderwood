# Add a test settlement to the west road

The trial is opt-in through the rehearsal driver. A normal outing has no test actors, bell changes, saved trial or new destination. The connection uses the final level stretch of the existing road. It stays inside the world boundary. The fixture marker, cottage and stall are temporary. The trial changes no map policy.

## Author two sides independently

1. Give each author a separate header and focused test. The host example is `SettlementHome.h`. The second author works in `SettlementNeighbor.h` with a different local coordinate frame. Both return a place definition and paint local scenery. Only the registration adapter chooses the world origin.
2. Use the same local ID for the same kind of object, such as `yard.bell`. The registry joins it to each place ID. Do not derive identity from the array index, label, filename, or location. The home well is a garden well. The other well is decorative. The single portable pail remains `fixture.home.pail.0`.
3. Place both road ends at the same world point. The test route has a single 220 cm opening. Its exact edge permits passage. A step beyond that width cannot cross the seam. At yaw 90°, local +Y points along world −X. The bell's local +X faces the player. Set its contact 118 cm above grade and allow a clear standing point 60 cm in front. Give each solid a full-size Block in the same local axes as the geometry. Halve each dimension only at the oriented query index.
4. Assemble the two definitions in `SettlementScene.h`. Add one reciprocal link, with the home road end and the other road start. Register each bell once. Keep one shared player hand and independent cooldowns. Supply the actual map's standing and height checks to `Trial::Start`. In addition to the road, deliberately test a shifted origin, wrong approach, blocked foot and both registration orders.
5. The portable pilot accepts two active areas. Save and restore only at rest after the active bells are ready again (2.8 active seconds). The player can cross after the strike while the hand finishes the gesture. This recipe replaces the second test site. To try another design within this pilot, retain the two approved fixture IDs and reciprocal link, replace the neighbor geometry and adjust its route and assertions together. A third active area requires new save and routing work. A distant synthetic definition alone must never acquire a mesh or an extra save entry.

## Reproduce the checks

Run the following from the source root after integration. Use an empty temporary directory.

```sh
checks=$(mktemp -d)
for suite in home neighbor route scale trial
do
    xcrun clang++ -std=c++17 -O2 -Wall -Wextra -Werror "Tools/test_settlement_$suite.cpp" -o "$checks/$suite" || exit 1
    "$checks/$suite" || exit 1
done
"$checks/scale" --baseline
python3 -B -m unittest discover -s Tools -p 'test_*settlement*.py'
```

The optional CPU baseline times five batches of 1,000 copy, populate and destroy cycles. The element size excludes spare capacity, heap text and allocator overhead. It is separate from resident memory and gameplay timing.

The packaged checks `settlement_walk` and `settlement_reverse` start at the normal doorstep and walk the existing road. Both change the two bells through player input. A red flag records each odd pull. Both turn twice at the seam, return home, advance the test ledger to dawn, take an in-memory snapshot, change the bell and advance again, then restore and cross both ways. Restart checks the fixture and clears the checkpoint. The portable ledger begins at 16.7 hours with no previous events. The scene's lighting clock stays fixed during the trial.

## Measure the packaged route

After the normal `Tools/game verify` passes, run `python3 -B Tools/run_settlement_profile.py` alone on the target Mac. Keep other game processes and builds idle. Each process starts at the same approach point. All later moves use the controller. The matched route contains no captures, fixed timestep or mid-route saves. Press latency runs from simulated W input until the simulation first records movement. It excludes physical keyboard and display latency.

Each of three blocks has eight launches. The host control has no neighbor. Both registration orders use 1, 10 and 100 settlements in addition to the same host. These totals include one rendered neighbor with its own well and bell, and 0, 9 or 99 remote road and bell definitions. The connected cases therefore have 5, 14 and 104 registered objects, with five visible object instances. A separate one-neighbor run increases the active flower components from one to four. The scale test cannot predict a world with 100 rendered towns.

Each raw launch stores its script, end state, phase samples, stop positions and report. `runs.json` retains every wall interval in milliseconds. `summary.json` reports per-phase and whole-route median, minimum and maximum across processes, including nearest-rank p95 and p99, counts above 50 ms, simulation latency, components and process memory after each return. Component and memory sampling are included in the continuous route. The paired comparison flags a median change larger than the greater of the two observed repeat ranges. This is descriptive evidence from one machine. Inspect the raw runs for variation before generalizing.

```sh
python3 -B Tools/settlement_profile.py < "$run_directory/runs.json"
```

Fail a missing stop, unobserved input, incorrect history, changed control, wrong number of fixtures, extra pail, unstable fixture component count or interrupted block. Preserve rejected data and repeat a complete block on the same verified package. Keep timing evidence separate from the image gallery.

The replay cross-checks the interval count against the change in Unreal's game frame counter. The sum must match the measured phase duration within one microsecond. The movement bound is the 328 cm/s walk pace times the 80 ms tick cap times the frame count. At each matching stop, compare the total registered components minus the tagged trial components across fresh, warm and repeat visits. Compare different road points separately.
