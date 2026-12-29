# Working on the same resident

Start with the [role and reservation guide](../AGENTS.md). Reserve the exact
files you need, even for a one-line edit. These are starting points under
[Game/Yonderwood/Source/Yonderwood](../Game/Yonderwood/Source/Yonderwood/).
Names such as Baker and Potter are the code names of the residents.

| Resident | Gameplay | Visual | Creative | Shared cues |
| --- | --- | --- | --- | --- |
| Mabel | `BakerBehavior.h` | `Baker.cpp` | Silent in this prototype | `BakerFrame.h` |
| Etta | `EttaBehavior.cpp` | `Granny.cpp`, `Portrait.cpp`, `EttaPose.cpp`, `KitchenResponse.h` | `EttaLines.h` | `EttaFrame.h` |
| Martin | `PotterBehavior.cpp`, `Errand.h`, `JarConversation.cpp` | `Potter.cpp` | `PotterLines.h` | `PotterFrame.h` |
| Fergus | `FergusBehavior.cpp`, `MillVisit.h` | `Fergus.cpp` | `FergusLines.h` | `FergusFrame.h` |

The player uses a different path. The player's hand shape, skin and clothing
live in `HandForm.h`, `HandSurface.h` and `HandSleeve.h`. The action state
machine lives in `HandAction.h`. Coordinate changes to hand targets, tools,
first-person camera, collision and the interaction controller with Integration.

## The agreement between two branches

Gameplay computes a visitor's position or attention once for a pose. Visual
receives a small frame by const reference and moves components. Rendering never
advances a visit. Use seconds for clocks, centimeters for positions and a weight
from zero through one for attention. Check each frame's coordinate origin.

- **Mabel.** Gameplay owns the visit distance, repeat and work clock. Visual
  uses Look to animate the body, eyes and hands and Work to pose the loaf.
  A branch revising the glance can work alongside a change to the repeat rule.
- **Etta.** Her walk can stop and resume around a visitor. The frame contains
  her activity, time in that activity, gift target and supper gesture. Visual
  owns expression parameters per recipe. Creative can edit the corresponding
  line without changing the pose. Keep recipe index order stable.
- **Martin.** The jar and repeat visit choose the conversation. The visual
  file uses the viewer relative to the wheel yard to animate head and hands.
  Coordinate changes to the wheel footprint with the placement owner.
- **Fergus.** The mill visit controls when the knot is tied and a greeting is
  available. The frame carries Tie and Attention. Visual controls the cord and
  sleeves. Changing what counts as a completed knot requires agreement first.

Treat frame types, state enums, part keys, scene anchors, hit regions and shared
test fixtures as interfaces. Integration handles changes to either side's
assumptions in one reviewed batch, including any required wiring in the shared
walker. The current poses are still methods of that walker. The read-only
frames and tests guard common mistakes. They cannot prevent every semantic
conflict or simultaneous edit. Keep one active owner on each shared path.

## Check it together

Run `python3 -B Tools/test_character_boundaries.py` from the repository root
(`py -3 -B Tools/test_character_boundaries.py` on Windows). This lightweight
source check flags direct gameplay reads in poses and component edits in
behavior. Run the [overlap check](../AGENTS.md#review-and-land-one-batch)
against the latest base and the other fetched branch before handing off.

| Change | Scripted routes on Mac | What to check in Play |
| --- | --- | --- |
| Baker | `market_life` | Approach the front, linger, leave and come back. The baker resumes work between greetings. |
| Cottage | `interruptions`, `shared_supper`, `living_kitchen` | Block the walk, move away and join supper. Check the gaze, serving hand and single seating. |
| Wheel | `jar_choices`, `potter_visit`, `chamomile` | Decline the crock, visit empty-handed, return with the jar and come back after leaving. |
| Mill | `mill_visit` | Speak before the knot is tied and again after it is ready. Leave and revisit. |

For a new resident, agree on the smallest visible reaction. Introduce that
resident's frame and shared wiring together first. Follow with separate
behavior, appearance and writing changes using those agreed signals. Keep
a new character's ordinary work out of existing residents' files.
