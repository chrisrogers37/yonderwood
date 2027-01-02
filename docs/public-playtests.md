# Play Yonderwood

Open [GitHub Releases](https://github.com/chrisrogers37/yonderwood/releases)
and find the most recent **Pre-release** for a playtest. Check its date,
tested systems and known issues. Under **Assets**, look for your download.

| Your computer | Game ZIP |
| --- | --- |
| Apple silicon Mac | `Yonderwood-<build>-Mac-arm64.zip` |
| Windows x64 PC | `Yonderwood-<build>-Windows-x64.zip` |

If your ZIP is missing, check for a separate pre-release for your platform
with the same build ID. The **Source code** archives contain the project
and require Unreal Engine to build.

### Check the download and play

In the download folder, replace `<build>` with the build ID from the filename.
Run the command for your computer and compare the result with the **SHA-256**
for that exact ZIP in the release notes. Stop if it’s missing or differs.

**Mac Terminal**

```sh
shasum -a 256 "Yonderwood-<build>-Mac-arm64.zip"
```

**Windows PowerShell**

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath "Yonderwood-<build>-Windows-x64.zip"
```

Extract the whole ZIP into a new folder. Read the [playtest terms](PLAYTEST-TERMS.txt)
included with the game. Keep the files together and open the Yonderwood app
on Mac or the top-level `Yonderwood.exe` on Windows. You don’t need
Unreal Engine, a compiler or Codex to play. On Windows follow the release
notes for the included Visual C++ runtime. The Mac app currently
lacks Developer ID signing and notarization. If your system blocks the game,
leave its protections in place and wait for an updated build.

Walk with **WASD** or the arrows. Click and drag to look around. Face the
cottage door and press **E** to open it. **Esc** pauses. Quitting or restarting
clears your outing. The game periodically writes a local diagnostic snapshot
called `LastEvening.json` in its Saved folder. It cannot restore your outing.

## Maintainers

### Build privately

1. For future releases, freeze a reviewed public commit containing this tool
   on `main` and the matching
   [farm.json](../Game/Yonderwood/Content/Tuning/farm.json) build ID. Use
   the same pair on both hosts. Review the exact scripts and game inputs.
   Keep the current downloads available. Use a fresh build ID for changed game inputs.
2. Prepare dedicated, disposable native runners in a **separate private**
   repository with only trusted writers, a protected `main` and no PR
   workflows. Never attach this hardware to the public repository. Keep
   personal data, signing keys and publication credentials off the machines.
   Restrict runner access to that private repository. Use Git, native Python
   3.10+ as `python` and UE 5.9. Set `UE_ROOT` to the folder containing
   `Engine` and `PLAYTEST_OUT` to an existing absolute directory outside
   the checkout. Use short, neutral paths. Avoid Windows batch metacharacters.
3. Label both hosts `ue-5-9` alongside their usual OS and architecture
   labels. Use [Windows x64 with Visual Studio](../README.md#windows-editor-setup)
   or [Apple silicon with Xcode and Metal](../README.md#run-from-source-on-a-mac).
   On Windows one option is Visual Studio 2022 17.14 with Game development
   with C++, MSVC v143 x64/x86 (14.44.35211 or later in the 14.44 series)
   and Windows SDK 10.0.26100.0. Check the installed engine’s
   `Engine/Config/Windows/Windows_SDK.json` for compiler exclusions.
   Copy [the private workflow](playtest-builders.yml) to
   `.github/workflows/playtest-builders.yml` in that private repository.
   Set its repository variables `PLAYTEST_REVISION` and `PLAYTEST_BUILD` to
   the approved pair. Dispatch from private `main` once per available target.
   Collect `PLAYTEST_OUT/<run-id>-<attempt>-<target>` before retiring the runner.
   Only the ZIP and `receipt.json` travel to the tester. Preserve logs separately.

A dedicated local checkout of that commit also works. From the repo root run
`python -B Tools/playtest_release.py plan` to inspect both commands, then
`python -B Tools/playtest_release.py package Win64 <commit> <build> <new-output>`
or substitute `Mac`. Stop on any nonzero exit. Keep the parent directory in place.
The editor uses Development for cooking. The game uses Shipping with
debug files excluded, the playtest terms and third-party notices. UE 5.9
can put the app or launcher directly in the archive directory or inside
`Mac` or `Windows`, depending on the names of parent folders. The packager
requires exactly one matching layout. Start with a fresh checkout if it
finds both.

On Mac, the build uses `DEVELOPER_DIR` if set. Otherwise it selects
`/Applications/Xcode.app/Contents/Developer` when installed, for the build
process only. This leaves the system’s `xcode-select` setting unchanged. Windows
requires both UE 5.9 Visual C++ redistributables under `Engine/Extras/Redist/en-us`.
The Mac copy keeps its executable and sandbox, drops debugging access and
uses an ad hoc signature. These are separate from [Development packages](platform-packaging.md).

### Test each final ZIP

1. Inspect the entire ZIP, including binaries, metadata and cooked content,
   for personal paths, credentials, saves, logs, debug files and unrelated
   material. Resolve issues before any sharing. Compare the ZIP SHA-256 with
   the receipt using the player commands above.
2. Extract with the target OS into a fresh folder outside the bundle.
   From a checkout of the exact commit on that platform, run
   `python -B Tools/playtest_release.py check <bundle> <extracted>`.
   Use the directory holding the ZIP and receipt as `<bundle>` and the one
   holding the launcher as `<extracted>`. This checks the extracted tree
   against staging, including native headers, terms and the Mac signature.
3. Check prerequisites, launch normally, confirm the build, walk outside,
   open the cottage, set out both bowls and sit for supper. Pause, resume,
   quit and relaunch. Record the OS, hardware, installed tools and limitations.
   Test a clean player computer separately if you used a development machine.
4. Only after passing all checks, substitute the actual digest and public-safe
   descriptions in this single command. It rechecks the ZIP and extraction.
   The resulting `proof.json` records a human attestation. The tool cannot
   observe the playtest or verify the tester’s account of it.

```text
python -B Tools/playtest_release.py attest <bundle> <extracted> --tested-sha256 <zip-sha256> --system "<OS, hardware and developer tools>" --prerequisites "<runtime details>" --signing "<actual signature and notarization status>" --limitations "<known issues and pending checks>" --passed "privacy prerequisites launch outside cottage bowls supper pause resume quit relaunch"
```

### Publish an approved pre-release

1. Protect lightweight tags `playtest-*` against movement or deletion.
   Configure the [public-playtest environment](https://docs.github.com/en/actions/how-tos/deploy/configure-and-manage-deployments/manage-environments)
   for the public repository with required review, no self-review and only
   the `main` branch. Allow only the release lead to edit drafts during publication.
2. With distribution approval, create the lightweight tag `playtest-<build>`
   at the tested commit. Stage **only** verified player ZIPs in a new
   unpublished pre-release draft with that tag and explicit full SHA target.
   For a later platform use a separate tag ending in `-win64` or `-mac`
   at the very same commit. The original published pre-release must contain
   only the other platform with a distinct ZIP hash. Keep it unchanged. For example,
   with the actual values substituted, use the GitHub CLI from the public repo.

```text
gh release create <tag> <zip> --verify-tag --target <commit> --draft --prerelease --title "<build>" --notes "Pending review"
gh release view <tag> --json databaseId --jq .databaseId
python -B Tools/playtest_release.py review <databaseId> <tag> <proof.json>
```

3. Supply both ZIP paths to `gh release create` and both proof paths to
   `review` if publishing together. Review the generated notes, tests and
   hashes against the private records. The packet and notes are public.
   Use **Actions → Public playtest → Run workflow** on `main`. Leave
   **Publish** unchecked to validate the packet and command plans without
   writing. An empty packet checks just the plans and fixtures.
4. Once approved, set the **environment** secret `PLAYTEST_APPROVED_SHA256`
   to the approval digest printed by `review`. Dispatch the same packet with
   **Publish** checked and have the reviewer compare the validation log to
   the approved record before allowing the job. It compares the existing
   tags, exact draft, uploaded filenames, byte counts and GitHub SHA-256
   digests, replaces the draft notes, publishes and checks the result again.
   Clear the secret afterward. On any failure inspect the actual release
   state before retrying. Download the public assets and recheck the hashes.
   Never edit an existing download to repair a failed release.
