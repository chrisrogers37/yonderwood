# Garden mesh bindings

The player can leave a half-watered row, come back, finish it and harvest after dawn. During a pull the loose plant in the hand replaces exactly one rooted plant. Before contact, stepping away restores that plant. After contact the entire row is bare and the vegetable already belongs to the player. Both cases must survive the next visit.

## Where to make a change

- Change growth and inventory in the simulation. The walker reads the current plot and gesture after play advances. A camera pose, a missing frame or a test observation must never award a crop.
- Create garden meshes in `AWalker::PlantGarden`. Keep the original order of random draws, mounting and attachment. Fill one `FGardenMeshes` and pass it to `BindGarden` on the game thread. The walker holds a transient reflected property. The nested rows, crops, crumbs and basket use reflected typed references so Unreal can track the whole set.
- Preserve `SelectHarvestStem` as the sole writer of the selected type and the `HarvestStem` observer. The final stem remains available after the gesture loses its index. Cleanup hides it and any falling crumbs. Basket inspection runs first. Active harvest motion then controls the trug and the picked crop through the handoff.
- Update `Farm::GardenSelection` before the wet and crop change check. Its one hidden section belongs to the walker across outing resets. Restoring it on the transition to a bare row also restores the section behind the hidden component. The next ripe crop therefore starts with no hole.

## Replacement and cost

Plant once. A new outing resets the day and reuses the same components. Do not call `PlantGarden` on restart. It also lays out scenery and collision.

For component replacement, prepare the complete next set with every new root section visible, then call `BindGarden` before the next presentation. Keep old components alive until the old selection has been restored. The caller owns hiding or retiring superseded components, excluding any it reuses. Binding refreshes the stem observer and invalidates soil and crop visibility even when the selection and wet counts are unchanged. Never swap individual pointers behind this operation.

| Bound piece | Current count |
| --- | ---: |
| Soil, sprouts and roots for eight rows | 24 |
| Bulb, stem and picked bunch for three crop types | 9 |
| Loose soil | 9 |
| Trug | 1 |
| Total distinct meshes | 43 |

The two scenery meshes are separate. The stem observer aliases an existing stem. Each additional row of an existing type costs three mesh references, two soil sections and two root sections per column, and one sprouts section. At seven columns this adds 29 sections and one row comparison per presentation. A column adds four sections per row without another mesh reference. Geometry and renderer memory depend on the authored mesh. The row loop still checks eight crop and wet states. An unchanged selection takes no section reads or writes. A switch uses at most one restoration and one hide.

## Checks

From the checkout root, run the C++ rule suite and the walk validator.

```sh
out=$(mktemp -d)
xcrun clang++ -std=c++17 -Wall -Wextra -Werror Tools/test_garden_selection.cpp -o "$out/garden-selection"
"$out/garden-selection"
python3 -B Tools/test_garden_binding_walk.py
```

The packaged `garden_binding_walk` uses `gb_` marks to inspect all sections independently of the display cache. At a pre-contact mark compare the single hidden row and section to the pull target. Look for zero hidden sections on cancel, after contact and at restart. Check the observer, the three held varieties, the nine crumbs in flight and the mixed basket. Use `garden_field`, `garden_return`, `living_garden` and `hands_stress` for the whole field, partial watering, ordinary travel and close-up hands.

Record the inline binding size, row allocation and selection fields separately from the parts map allocation at a garden mark. Removing keys need not shrink a map's allocated capacity. Compare matching fixed-step images and states separately from repeated real-time walks without screenshots or garden marks. Frame percentiles measure the whole game. Use a CPU trace for attributing time to individual functions.
