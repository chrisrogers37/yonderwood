# Adding an interaction kind

Use `Farm::Aim` for what a player can do. Two bells can both offer `Aim::Bell` (30) and still have different instance IDs and cooldowns. Use the qualified object ID for a particular bell or bucket. Keep save and placement keys separate.

## Add a name

1. Open [InteractionIds.h](../Game/Yonderwood/Source/Yonderwood/InteractionIds.h). Pick a fresh, permanent nonnegative number. Add one line inside `enum class Aim`, for example `NewKind = 101,` if 101 is unused. Use one decimal assignment per line with a trailing comma. Keep old names and numbers reserved, including retired entries. Reordering is safe.
2. Use `Aim::NewKind` in gameplay code. For a walk, write `from interaction_ids import Aim` and use `w.mark('nearby', target=Aim.NewKind)`. The module reads the C++ header at import. Restart long-running Python processes after editing it. C++ `None` is spelled `Aim.NONE` in Python.
3. Run `python3 -B Tools/test_interaction_ids.py` with a C++17 compiler on the path. Test the real interaction and its failure cases separately. Once a new number has shipped, protect it with an additional independently verified compatibility case. Keep the original [historical fixture](fixtures/interaction_ids.json) intact.

A declaration costs one line, with no generated files or Python table to maintain. It does not add behavior, a prompt, a sound or a saved object. The parser deliberately rejects duplicate, implicit, malformed and out-of-range assignments.

## Compatibility checks

Rehearsals use `InteractionId` for numeric `reply`, `target` and `doing`, from the current choice, focus and action respectively. The random stream in `ObjectSamples` uses `ObjectNoiseSeed`, preserving the original offset of 8947. Only 15 original kinds route to these sound cases. The latch and carried bucket follow their own paths.

The fixture records all 49 historical name, ID and seed pairs plus the original field bindings and cue cases. Tests compile the C++ conversions, compare Python values, inspect the Unreal call sites and exercise a disposable insertion and reorder. A field swap, renumbering or seed change must fail. These checks cover IDs and routing. Verify playback and the complete walks on the packaged build.
