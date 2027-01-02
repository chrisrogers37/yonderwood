# Working on Yonderwood

Read this before editing. Keep the game playable between batches. Start with the
current request, [project and controls](README.md), and the latest playtest notes
in [CHANGELOG.md](CHANGELOG.md). Preserve unrelated work, including local edits.
State the role, intended outcome, branch and file list before making changes.

## During a playtest

When a player asks to dictate or log Yonderwood feedback, use
[`$yonderwood-feedback`](.agents/skills/yonderwood-feedback/SKILL.md).
Capture one observation at a time in the authorized workspace. If access
fails, identify unsaved notes in the conversation. Never copy player remarks
into this repository, public issues or pull requests. A playtest session
grants no permission to change the game or advance a spec.

## Choose a role for this task

Roles belong to assignments. A contributor can take a different role on the next
branch. Split simultaneous tasks by file, even when they concern the same person.

| Role | Owns | Branch example |
| --- | --- | --- |
| Creative | Character intent, dialogue text, approved references | `creative/supper-lines` |
| Visual | Models, clothes, materials, visual pose and animation | `visual/baker-apron` |
| Gameplay | Triggers, state transitions, interactions and rule tests | `gameplay/baker-visit` |
| Integration | Shared interfaces, cross-system wiring, verification, merges and releases | `integration/resident-cues` |
| Verification | Independent review, isolated tests and reproducible playthroughs | `verification/market-return` |

A session coordinating workers gives each a goal, exclusive paths, dependencies
and a check. Only the lead edits shared files. Keep dependent work in sequence.

## Before editing

1. Check `git status -sb`, the current branch, remotes and open pull requests.
   Fetch the upstream branches. Start a short-lived branch from current upstream
   `main` in a clean checkout. If another task is open, use a separate worktree.
   Never reset a teammate's checkout, save over their edits or force push.
2. Start at the current **Yonderwood** home using the creator’s private link
   or verified private guidance. Without a link, confirm a single home in the
   authorized Notion connection by matching **Current Build** to a known
   release and checking for **Human feedback**. If access fails or the home
   is uncertain, hold writes and follow step 4. From the verified home open
   **Sandbox → Collaboration → Active work**.
   Read the original design and its sandbox scope. For a new experience, work
   only on a specifically requested, creator-Ready step. Keep a direct fix or
   refactor within the request. Creative WIP, inclusion in the sandbox and a
   reservation are independent of approval. Leave existing sprint claims intact.
3. Use one row per branch in **Work & reservations**. Record role, contributor
   when known, branch, base commit, exact repo-relative paths (one per line),
   shared agreement and linked characters, places or specs. Set **Active**,
   refresh and compare paths with **Active**, **Review** and **Blocked** rows.
   Recheck when expanding scope. Resolve overlaps with Integration before touching
   those paths. Reservations coordinate work. Git still permits concurrent edits.
4. Without workspace access, use a draft PR or existing issue to declare the same
   public-safe paths and checks. Ask Integration to compare those paths against
   private reservations and confirm the available files before editing. Never copy private pages, links, personal
   details, local settings or unreleased story into GitHub.

## Keep parallel changes independent

- Agree on the observable behavior and cue first. For example, Gameplay decides
  when the baker notices a visitor. Visual determines how her head turns.
  Creative can change a spoken line while Gameplay owns its trigger.
- Work under `Game/Yonderwood/Source/Yonderwood/`. Where the resident split is
  present, use `*Behavior.*` and rule headers for Gameplay, `*Lines.h` for
  Creative, and the model and pose files for Visual. Pass read-only `*Frame.h`
  cues into the pose. Keep game state and collisions out of visual edits.
- Integration owns changes to cue fields or units, shared part names, shared
  timing and attachment points, `Evening.h`, `Life.h`, `FirstWalk.cpp`,
  `Poses.cpp`, `Rehearsal.cpp`, shared test registration and release IDs.
  Request a small interface PR first when either side needs a new signal.
  If logic and art still share a file, reserve it for one writer until split.
- Give every `.uasset`, `.umap`, generator and generated output one writer.
  Reserve related paths together. Prefer a new asset and let Integration wire
  it into a shared map. Preserve the agreed pivot, size and collision bounds.
  Never resolve competing binary edits by picking a side automatically.

## Review and land one batch

Use the [release train guide](docs/release-trains.md) to check compatible changes together. Keep one approved scope and separate evidence for each member.

1. Fetch again. From a topic branch, run
   `python3 -B Tools/check_overlap.py origin/main` and include other fetched
   topic refs when relevant. Use the upstream remote name for a fork.
   Exit 0 means clear, 1 means shared paths, and 2 means the check failed. Inspect
   reported paths together before merging. The script checks Git paths, so
   still review cue meaning and reservations for unpublished work.
2. On Windows use `py -3 -B Tools/test_overlap.py` and run the relevant editor
   playtest. Use `py -3` in place of `python3` for the overlap command above.
   Mac Integration runs `python3 -B -m unittest discover -s Tools -p "test_*.py"`
   and relevant rule tests or playthroughs. For visual work compare the
   same camera, time and action. For behavior test triggers, repeat
   visits, cancellation and reset. State anything untested. Coordinate one
   Unreal package and a fresh build ID per changed set of game inputs.
3. Review the diff, stage only owned paths and push the topic branch. Open a
   small PR targeting `main` with the role, paths, shared agreement, checks and
   any remaining limits. Update the row to **Review** with the PR and evidence.
   Use **Blocked** to hold a reservation and describe the dependency.
4. Integration checks current upstream and the proposed merge together, including
   contributions from other machines. Reconcile upstream changes into any separate
   build checkout before exporting a reviewed delta. Never overwrite the public
   tree from a stale copy. Recheck changed inputs, resolve conflicts with their
   owners and merge the verified PR. Confirm the remote commit from a fresh
   checkout, record it, then mark the row **Merged**. Use **Closed** for withdrawn
   work. Keep the history.
5. Source and installation are tracked separately. Only the release lead updates
   Current Build after the installed walk and recovery checks pass. Retain the
   previous working build. Keep packages, screenshots, logs and private planning
   out of the repo. Distribution needs its own authorization.
