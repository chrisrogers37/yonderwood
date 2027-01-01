# A World That Remembers

The `portable_walk` rehearsal activates a small test world. The visitor rings the bell twice, lifts the original barn pail and draws water. The rehearsal records a one-place world, registers a neighboring yard and restores it. The crossing leads to a quarter-turned test yard staged at the village well. Leave the full pail on the stone lip and ring the second bell. A second snapshot captures the first shared dawn. Change the yard again and lift the pail. A damaged restore must leave those changes visible. The next successful restore puts the water back on the rim, with the second bell rung just once. Carry the same pail home.

Ordinary outings ignore this fixture. Restart evening clears the trial and returns both buckets empty. Neither the story map nor the village well gains a permanent action. The command requires a test script. There is one in-memory checkpoint and no player save file, account, network request or save menu. The travel step is an explicit transition between two defined arrival points. It does not stream a map.

## Reproduce

Run these checks from the repository root. The fixture uses exact LF bytes. The C++ examples require C++17 and assertions enabled.

```sh
out=$(mktemp -d)
for name in world codec transfer recovery roundtrip fixture
do
    clang++ -std=c++17 -Wall -Wextra -Werror -fno-exceptions \
        "$PWD/Tools/test_portable_$name.cpp" -o "$out/$name" || exit 1
    "$out/$name" || exit 1
done
python3 -B -m unittest discover -s Tools -p 'test_portable*.py'
```

For a matching packaged development build, run `python3 -B Tools/playtest.py portable_walk`. Compare the paired observations and frames for `v1`, `migrated`, `seam`, `parked`, `kept`, `lifted`, `restored` and `home`. The `busy` and `corrupt` observations require a rejection. After migration, crossing, recovery and return the walk idles, moves at least 50 cm and comes back to within 10 cm. At each stop, check the sampled terrain against the foot, player and view base heights within 0.01 cm. The ordinary clock cursor should point to 198000 at the restored 111600 endpoint, with no ordinary household delivery. The controller selects Restart evening for the final control. Keep real-time frame measurements on the separate performance and window routes.

## What crosses the seam

* A versioned text record stores integral world seconds, place IDs, three test berries at the start, one pail identity, its water and sole support, and each bell's ring count, applied dawn count, last event and next event. The visitor carries the pail when its rest ID is empty. The player's position within a yard resets to the registered entrance. No camera, grip, prompt, input, wall time or animation state crosses the seam.
* Both format versions use stable IDs. Renaming a display label, moving the yard or reversing registration order leaves the bytes unchanged. Version 1 holds one place. Only this upgrade may add one registered area. Version 2 requires the exact set. A new area starts with no processed dawn at the restored endpoint. A fresh two-place simulation that existed earlier can have a different count.
* The fixture clock advances only on explicit steps. The pause screen’s morning shortcut and Jump hour cannot advance it. After Restart evening, the normal morning shortcut advances the household again. The underlying dawn schedule handles the open left and closed right boundary. At 111599 seconds the migrated counts are 1 and 0. At 111600 they are 2 and 1. Restoration and another step to 111600 leave them unchanged. At 198000 the counts become 3 and 2. The next event for each bell is at 284400. Animation continues on active seconds. The test steps do not enact ordinary morning resets.
* Checkpoints and travel are stable-boundary operations. A lift, draw, queued return, pour, landing or release in progress prevents acceptance. The current controller must confirm committed support. A pending handoff cannot be inferred from a visible mesh. The fixture reuses the farm pail, bell and interaction rules.
* The decoder accepts only canonical records up to 1,024 bytes with the expected accidental-corruption checksum. It validates quantities, references, event consistency and version before commit. Trial also resolves the real instance IDs, expected kinds and reciprocal road. The reader never overwrites a good copy on failure. The checksum provides no authenticity guarantee.

## Stage a different second yard

1. In test content, supply a second place with its own stable ID and local road, bell and decorative well. Use the home garden well and only one original pail. Bind the crossing to home road end and the second road start. Keep the first place and historical v1 fixture unchanged. For the same logical yard retain its ID through an art or name change.
2. Set the local arrival frame and author the well's resting contact and bell pull in local centimeters, Z up, Unreal yaw degrees. Keep the targets within reach on clear ground. Match the bell bracket and pail support to the local geometry. The fixture's content adapter identifies the two expected roles. If using a new stable ID, update that binding and its expected test keys together. The codec and transfer operations need no town-specific branch.
3. Repeat the same journey in reversed registration order and another orientation. Test the wrong well kind, an absent socket, an extra pail, a missing link and both directions through the real registry. Check that a parked pail stays put while its owner travels. Keep larger dormant populations out of this two-place test.

The pilot accepts one or two places, place IDs up to 64 ASCII bytes, 0–99 berries, 0–1,000,000 rings per place and 0–315,360,000 absolute world seconds. These limits describe the test schema only. A third active place, arbitrary inventory, streaming, full-world progression and durable player saves require separate work.
