# Building scenery without the player

Use [Wayfinding.cpp](../Game/Yonderwood/Source/Yonderwood/Wayfinding.cpp) for scenery that reads terrain, adds blockers and mounts one mesh. The caller owns the valley, scene component and material for the duration of the call. The builder holds no references after it returns.

## Add a second builder

1. Add one header and one source file beside Wayfinding. Give the header its own declarations and include it first in the source. Declare a function in `Farm` with only the inputs it uses. The current example accepts `Valley&`, `USceneComponent*` and `UMaterialInterface*`. Use a const reference when the scenery only reads the valley.
2. In the source include the definitions used to construct the mesh. Keep helpers local. Mount with the supplied component as parent and its owner as the actor. Clay meshes have collision disabled. When a post needs a walking obstacle, call `Map.Block` with the **full** footprint in centimeters. A 44 cm square extends 22 cm on either side of its center.
3. Include the new header and call the function once from `AWalker::SetUp` in FirstWalk.cpp. Use a separate deterministic random stream for new detail. Keep existing passes in order. A restart reuses the mounted scenery. Building again would duplicate walls.

That is two new files and one existing source file to edit. The next similar feature needs its own behavior check and a route through the area. It needs no new walker member, module or build rule if it uses only the existing dependencies. Interactive scenery with ongoing player state needs separate design.

## Check the boundary

From the repository root run

```sh
python3 -B Tools/build_boundaries.py
python3 -B -m unittest discover -s Tools -p 'test_build_boundaries.py'
```

The inventory follows literal includes through project files, counting engine headers as leaves. It counts both sides of conditional compilation. The tests guard the call order, signed positions, width, seed and attachment inputs. To validate placement, compare the same seed on the well and river walks before and after a restart. Include both wayposts, the pail above the well and the return route. State and frame checks complement each other.

Keep complete JSON definitions in source files. A header that only declares a reference can use `class FJsonObject;`. Keep generated includes last. Core types, reflected engine types, input keys and inline mesh construction still need their header dependencies. Implementation dependencies stay private in Yonderwood.Build.cs.

Build both Game and Editor through UnrealBuildTool. To detect hidden includes pass `-DisableUnity -NoPCH -NoSharedPCH` and check the compile actions. Measure a clean project build separately from an incremental edit. Record the target, flags, cache state and changed file. Counts of includes alone cannot establish a speedup.
