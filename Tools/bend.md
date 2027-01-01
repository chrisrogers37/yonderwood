# Beyond the Bend

The west road is an optional rehearsal. Walk from the doorstep to the two stands, ring the home bell, carry the full bucket to the second well and set it down. Keep going past the last stall. Return to the red flag and look back for the fruit, flowers and bucket. On a normal outing the controller never creates these two test places.

## Lifetime

The landscape actor builds procedural sections. [Unreal level streaming](https://dev.epicgames.com/documentation/en-us/unreal-engine/level-streaming-overview-in-unreal-engine) can load map files or level instances. Neither frontage has a separate map. Hiding a complete frontage would leave all of its geometry resident. This trial keeps a stable silhouette and moves only noncolliding decoration into a bounded pool. It makes no map-format or save decision.

* The road and both well stands stay solid. Collision, local query registrations, bell bodies, sources and flags belong to the two-place trial. A resting pail has one qualified support. A carried one follows the visitor. The checkpoint records state independently of the renderer. No activation advances the dawn clock.
* An owner uses its own transformed bell as an anchor. Four batches per side hold a total of 48 flower stems and heads at home or the planter and three fruit trays next door. The two sets may overlap. The four parts on a departing side unregister and clear their sections. Up to eight empty or active components are retained until restart or end of play. Rendering and retirement run on the game thread.
* Approach begins at 425 cm. Retirement begins at 550 cm. Once work reaches 0.65 ms no further unit starts that frame. At most two additions or one retirement run per frame. A single synchronous unit can overrun. The trace reports those events. Every active frame inside 180 cm must find the full local set. Visual inspection still matters outside that radius.
* Each bell has its own bounded voice. Appearance changes never trigger a strike. A checkpoint can rewind the flag and history without playing an old sound. The separate ambient place mixer keeps its own source and queue limits.

## Check the result

Use a verified Mac package. Run the fixed-step walk through the ordinary verification runner. It uses the same west road as the settlement walk, pauses during both directions of work, rings both bells, transports the bucket, reverses at the seam, advances to dawn, restores, sprints, checks twenty returns and restarts. Review the two approach views and the last inspection with the recorded state. Keep this capture pass separate from timing.

For a timing pair, run the first command on the resident package and the second on the streaming package. Use a separate process for each command. Repeat with neighbor-first. Keep resolution, seed, machine and clock fixed. The driver verifies the local archive and its inputs before and after the run. Compare the two printed measurement paths in order.

```sh
python3 -B Tools/bend_route.py home-first
python3 -B Tools/bend_route.py home-first --streaming
python3 -B Tools/bend_report.py "$resident" "$streaming"
```

Each timed process starts once beside the well, leaves both bells idle and walks 40 legs with 44 boundary crossings. The script does no image capture or in-run file writes. Frame intervals and the delay between simulated key press and movement use the settlement timer. The first trip includes the reversals and the first approach to the neighbor. Home has already been visited. Timing a bell pull here would confound the comparison if the earlier build kept playing silence when its procedural queue drained. The separate captured walk checks the two strikes and moved pail through every return. Compare the same endpoints separately on trips 2–20. Process memory includes the engine and the retained timing arrays. Use the live counts to distinguish retained meshes from allocator noise. The registered components at each end can have equal counts but different vertex loads. Inspect every interval over 50 ms and other changes in the normal performance walk separately.

## Add another example

To replace one detail batch, edit its local painter, update the geometry check and compare the same camera and support before and after the change. Test a rotated pose and reverse registration. A decorative batch must not register a second screen, voice, item or callback. Keep the original all-resident control drawing the same recipe. The rule tests use the same two qualified IDs and independent registration order. Adding a third simultaneously visible area would also require new adjacency, ownership capacity, budgets, checkpoints, timing and route evidence. Increasing the synthetic count does none of that.
