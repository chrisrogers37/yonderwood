# Yonderwood

A first-person fantasy life sim about the pull of home. My sister and I are building it in the open. **Yonderwood** is our working title.

You start on a cottage step, between a kitchen garden and a road through the woods. There’s a jar you can return to the village potter. You can also leave it where it is, follow the river, or go inside and set two places for supper.

## A walk through Glenoran

**`living-01` · Unreal Engine 5.9 · tested on Apple silicon**

Cross the farm bridge and stay on the road through the trees. Slow down near the fallen trunk. In the village, walk up to the bread stall and give the baker a moment. Look beside the window, then head past the well and down to the water. Stand beside the little boat and watch the low branch.

The prototype includes growing vegetables, caring for a sheep, packing lunch, preserving berries, visiting a mill and sharing supper. Your choices can carry into another morning in the same outing. Quitting or restarting clears the outing. The village, characters and animation are works in progress.

| Action | Control |
| --- | --- |
| Walk | WASD or arrow keys |
| Toggle a run | R |
| Sprint | Hold Shift |
| Look around | Click and drag, then release to free the pointer |
| Use something nearby | Face it and press E, or click it |
| Hide or restore overlays | H |
| Pause and open settings | Esc or Tab |

## Run from source on a Mac

This repository contains the game project and development tools. You’ll need your own copy of Unreal Engine 5.9, full Xcode with the Metal toolchain, Git and Python 3. The Mac build scripts target arm64 and expect Xcode at `/Applications/Xcode.app`. The verified setup used Xcode 26.3. Windows packaging hasn’t been tested.

```sh
git clone https://github.com/chrisrogers37/yonderwood.git
cd yonderwood
python3 -B -m unittest discover -s Tools -p 'test_*.py'
```

The default engine directory is `/Users/Shared/Epic Games/UE_5.9`. If yours is elsewhere, set `UE_ROOT` to the folder containing `Engine`. Open [Yonderwood.uproject](Game/Yonderwood/Yonderwood.uproject) in Unreal to work in the editor. To build and launch a local development package from a fresh clone, run

```sh
python3 -B Tools/build.py
open Builds/living-01/Mac/Yonderwood.app
```

For the full test suite, quit the game and run `Tools/game verify --resume`. The runner packages the game if necessary, plays scripted routes and writes results to `Evidence/living-01/report.json`. It can take a while. Keep the game closed during timing tests. For a new build after changing game files, choose an unused build ID in [farm.json](Game/Yonderwood/Content/Tuning/farm.json). Each ID gets its own build and test folders.

## Where to look in the code

| Start here | What it controls |
| --- | --- |
| [FirstWalk.cpp](Game/Yonderwood/Source/Yonderwood/FirstWalk.cpp) | Movement, interactions and what happens when you approach a place |
| [Baker.cpp](Game/Yonderwood/Source/Yonderwood/Baker.cpp) and [PassingVisit.h](Game/Yonderwood/Source/Yonderwood/PassingVisit.h) | The baker’s hands, glance and response to a return visit |
| [ForestLife.cpp](Game/Yonderwood/Source/Yonderwood/ForestLife.cpp) and [Kingfisher.cpp](Game/Yonderwood/Source/Yonderwood/Kingfisher.cpp) | Birds in the woods and the flight across the river |
| [Garden.h](Game/Yonderwood/Source/Yonderwood/Garden.h) and [Supper.h](Game/Yonderwood/Source/Yonderwood/Supper.h) | Garden cycles and sharing a meal |
| [Scenarios](Tools/scenarios.py) and [game runner](Tools/game) | Repeatable playthroughs, measurements and release checks |

See the [Glenoran release notes](CHANGELOG.md) for what changed and what still needs work.
