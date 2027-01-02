# Run a release train

One lead assembles compatible work into one reviewed revision. A playable train needs an explicit sprint request for **one bounded, creator-Ready outcome**, one normal checkout and one verified installation. A lone feature can follow the usual process or use this tool with one member and its existing outcome. Leave unrelated Ready pages alone.

The CLI checks local records on macOS or Linux with Python 3.9+ and Git. Run it from the root of a trusted checkout. It verifies hashes and reported results. It cannot authenticate an approval, prove that a live export is current or judge a test log. The lead verifies live authorization, ownership and evidence, runs checks, handles the checkout and installer separately, and updates the board. No action grants permission to publish, share files or spend money.

## Prepare private inputs

From the repository root, copy [the synthetic example](../Tools/train_example.json) to `train.json` in a fresh private directory outside the checkout or under `Evidence/build-plans/`. Set `directory` to that directory. Replace all example data, including the lead name in commands. Use a new train ID, unused build ID, clean base commit and exact, disjoint file reservations. Use the [packaging rules](platform-packaging.md) for build IDs. Other IDs and check names can use lowercase letters, digits, hyphens, dots and underscores, starting with a letter or digit. Give shared files one owner. Keep all real records private.

- List members in assembly order. `after` names earlier members. `needs_first` lists external page UUIDs that must already be Done with verified releases. Split trains if a member requires another to ship first.
- Creators approve a readable list of packages, owners, permitted paths, dependencies and checks. At approval the lead derives one line in the **private export** of the outcome content, beginning `Packages ` followed by the complete ordered `members` JSON array, including every separately approved member with its page and pin. Keep JSON out of creator pages. Freeze that export once. Derive the line again from the fresh source for every comparison. Never append it to an existing snapshot or copy stale approvals into a live export. A lone feature using its own Ready step needs no package line or extra page. Keep a previously frozen group without this roster on its original process.
- Preserve each separately approved member's own `page` and `pin`. Include its page in the outcome root's `contains`. For each approval use the canonical dashed page UUID and the SHA-256 recorded at approval. Keep the frozen snapshot and refresh its v1 export as `outcome.snapshot.json` and `outcome.live.json`, or substitute the member ID for `outcome`. Freeze a new agreed scope once with `python3 -B Tools/build_scope.py freeze "$directory/outcome.live.json" "$directory/outcome.snapshot.json"`.

Refresh every live export and `live.json` before each forward action. Set `at` to that action. Recheck each approval and add every separately pinned member ID to `approved`. Map each external prerequisite UUID to `{"stage":"Done","release":"verified-release-id","verified":true}` in `prerequisites`. Stop on ambiguity or drift.

```json
{"at":"plan","lead":"sam","authorized":true,"approved":{"outcome":true},"prerequisites":{},"stage":"Ready","run_id":null}
```

## Advance one action at a time

```sh
python3 -B Tools/release_train.py plan "$directory" --lead sam
```

Substitute each action below for `plan`. Check the returned phase and stop on a nonzero exit.

| Action | What the lead must do first |
| --- | --- |
| `plan` | Verify Ready, idle checkout, reservations, clean base and previous verified installation. Preserve the fallback. |
| `start` | Claim only the outcome once through the normal story queue. Recheck eligibility, record and read back ownership and sprint, then use `In progress` and the returned `run_id`. Keep this claim through closure. |
| `integrate` | Recheck before assembly. Apply one final commit per member linearly above base in order, changing exactly its paths. Stop on conflicts. Set `In review` and keep that stage and run ID through `close`. Include the new tuning build ID in one member’s paths. Run focused and combined checks and independent technical review on clean combined HEAD. Supply proof below. |
| `before-install` | Verify the complete build with the normal game procedure and independent playtest review. Add `playtest` to the proof. Keep the previous installation active until this check passes. |
| `close` | Install once, verify installed launch, coverage and recovery, and link every member and its evidence to one verified release. Supply `release.json` with a new `id` distinct from any prior release or prerequisite, `revision`, `build` and ordered `members` IDs. Recheck before marking Done. |

After success, reconcile the release, current build, sprint and handoff. Once workers stop and records agree, release the exact matching checkout separately. Follow the normal review and publication procedure for one batch.

### Proof for the exact revision

In `proof.json`, set `revision` to full HEAD, `build` to the build ID and `commits` to a map from member IDs to full assembly commit hashes. Original branches can have multiple commits. Assembly commits serve as sources by default. For separate reviewed heads include a `sources` map keyed the same way. Each source must be the assembly commit or independently reproduce exactly its member’s changes from base.

Map each unique member check, combined check and reserved `technical` review name in `checks` to a distinct nonempty evidence file inside the private directory. Use the same format for `playtest`. Replace the placeholder with the file's SHA-256. Preserve earlier proof and files through closure.

```json
{"result":"pass","file":"pond-test.log","sha256":"<64 lowercase hex digits>"}
```

## Tools only

Use `kind` = `tools` and run `plan`, `start`, `integrate`, `close`. Omit outcome, build, page pins and snapshots. Supply `authorization` with `file` and `sha256` for the original written request. Give each member a real `branch` and distinct `reservation` reference. Limit paths to `Tools/` (except `Tools/create_assets.py`), `docs/`, `.github/workflows/`, `README.md` and `CHANGELOG.md`. Keep game inputs untouched. Use stage `Tools`, null run ID and approvals keyed only by member IDs. Require the same focused, combined and technical proof with null build and `sources` matching the reviewed branch heads. Skip story checkout, playtest, installation and game release updates.

## Interruptions and failure

Use `status` after a restart. The private ledger persists across worktrees sharing the Git common directory. Match the last phase to the actual checkout, board, revision and installation before proceeding. Never take over a claim based on status.

Stop on application or test failure. To retire an attempt, run `hold` with `--member pond --reason "pond check failed"`. The example excludes pond and reeds, including any further dependents. Reconcile blocked work and release any owned checkout separately. A smaller train needs fresh authorization, IDs, assembly, checks and review.

For a partial or withdrawn install, first restore and verify the previous installation externally. Use `rollback` after `before-install` or `close` to confirm recovery. Record the actual installed build and affected members, preserve history and reassess dependents. Never treat a failed switch as a release.
