# Changelog notes

For a change to the game, tools or CI, describe what changed and how someone
can see the difference. Keep it short and safe for public readers. Choose
the form that fits the change.

- **New build ID** in `Game/Yonderwood/Content/Tuning/farm.json` — add a new
  `## <build-id> · Title` section near the top of [CHANGELOG.md](../CHANGELOG.md).
  Use the exact ID and fresh playtest notes. A separate note cannot cover a build.
- **Parallel work** — add a new `changelog.d/<slug>.md` with a short sentence.
  Pick a unique name with lowercase letters, digits and single hyphens.
  For example, `changelog.d/latch-sound.md` could say “Listen for a soft click
  when the garden gate closes.”
- **Direct entry** — add a new section with a `##` heading and prose, or add
  an item to `## Unreleased`. A correction to an older release belongs with
  its history and does not cover a new change.

Markdown documentation alone needs no note. During the next release or tools
rollup, Integration folds the included notes into the public changelog, removes
only those files in the same PR and leaves unrelated notes for later.

After committing, run the check from the repository root with both refs
available locally. It compares the topic commit with the common ancestor.

```sh
python3 -B .github/scripts/check_changelog.py --base origin/main --head HEAD
python3 -B .github/scripts/test_check_changelog.py
```

The check looks for new prose. Reviewers still check the wording, accuracy
and any edits to the workflow itself.
