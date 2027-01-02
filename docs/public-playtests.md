# Play Yonderwood

Open [GitHub Releases](https://github.com/chrisrogers37/yonderwood/releases)
and find the most recent **Pre-release** for a playtest. Check its date,
tested systems and known issues. Under **Assets**, look for your download.

| Your computer | Game ZIP |
| --- | --- |
| Apple silicon Mac | `Yonderwood-<build>-Mac-arm64.zip` |
| Windows x64 PC | `Yonderwood-<build>-Windows-x64.zip` |

If your ZIP is missing, that build is unavailable for your computer. The
**Source code** archives contain the project and require Unreal Engine to build.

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
on Mac or the top-level `Yonderwood.exe` on Windows. The Mac app currently
lacks Developer ID signing and notarization. If your system blocks the game,
leave its protections in place and wait for an updated build.

Walk with **WASD** or the arrows. Click and drag to look around. Face the
cottage door and press **E** to open it. **Esc** pauses. Quitting or restarting
clears your outing. The game periodically writes a local diagnostic snapshot
called `LastEvening.json` in its Saved folder. It cannot restore your outing.

## Maintainers

Use fresh, clean checkouts of the **same full public commit** on both hosts.
Match `git rev-parse HEAD` to the release tag and the `build` field in
[`farm.json`](../Game/Yonderwood/Content/Tuning/farm.json) to the ZIP names.
Use short, neutral paths without personal names. Run from the repository
root with `UE_ROOT` set to the Unreal Engine 5.9 folder containing `Engine`.
Start with an unused sibling directory named `out`. Stop on any failed step.
Development helpers produce local builds. The commands below build the
editor for cooking and package the game in **Shipping**.

### Windows x64 · PowerShell

Use the [Windows C++ toolchain](../README.md#windows-editor-setup).
For Unreal 5.9, one option is Visual Studio 2022 17.14 with Game development
with C++, MSVC v143 x64/x86 (14.44.35211 or later in the 14.44 series)
and Windows SDK 10.0.26100.0. Check the installed engine's
`Engine/Config/Windows/Windows_SDK.json` for compiler exclusions.
This recipe still needs a native Windows playtest.

```powershell
$batch = Join-Path $env:UE_ROOT 'Engine\Build\BatchFiles'
$project = Join-Path $PWD 'Game\Yonderwood\Yonderwood.uproject'
$out = Join-Path (Split-Path $PWD -Parent) 'out'
& "$batch\Build.bat" YonderwoodEditor Win64 Development "-Project=$project" -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { throw 'Editor build failed' }
& "$batch\RunUAT.bat" BuildCookRun "-project=$project" -platform=Win64 -specifiedarchitecture=x64 `
  -clientconfig=Shipping -skipbuildeditor -build -cook -map=/Game/Farm/Evening `
  -stage -pak -prereqs -package -archive "-archivedirectory=$out" -nodebuginfo -unattended -nop4
if ($LASTEXITCODE -ne 0) { throw 'Packaging failed' }
```

### Apple silicon · Terminal

Use [Xcode with Metal](../README.md#run-from-source-on-a-mac).

```sh
export DEVELOPER_DIR="/Applications/Xcode.app/Contents/Developer"
batch="${UE_ROOT:?}/Engine/Build/BatchFiles"
project="$PWD/Game/Yonderwood/Yonderwood.uproject"
out="$(dirname "$PWD")/out"
"$batch/Mac/Build.sh" YonderwoodEditor Mac Development "-Project=$project" -architecture=arm64 -NoHotReloadFromIDE &&
"$batch/RunUAT.sh" BuildCookRun "-project=$project" -platform=Mac -specifiedarchitecture=arm64 \
  -clientconfig=Shipping -skipbuildeditor -build -cook -map=/Game/Farm/Evening \
  -stage -pak -package -archive "-archivedirectory=$out" -nodebuginfo -unattended -nop4
```

### Before marking a platform playable

1. Package the contents of `out/Windows` or `out/Mac` with
   `docs/PLAYTEST-TERMS.txt` at the ZIP root beside the launcher. Preserve
   runtime files, third-party notices, permissions and symlinks. Inspect the
   archive, including binaries and metadata, for personal paths, credentials,
   logs, saves, debug symbols and unrelated files. Resolve any leaks first.
   On Mac, stage the generated `Yonderwood-Mac-Shipping.app` as
   `Yonderwood.app` in a separate folder. Preserve its executable name and
   sandbox. Check for debugging entitlements, sign the distribution copy
   without them and verify the extracted app with
   `codesign --verify --deep --strict Yonderwood.app`. State the actual
   signing and notarization status. Record the public ZIP hash separately
   from the [native package receipt](platform-packaging.md).
2. Extract the final ZIP into a fresh folder on the target OS. Verify
   prerequisites, launch normally, walk outside, open the cottage door,
   set out two bowls and sit for supper. Pause, resume, quit and relaunch.
   Record the OS, hardware, result and limitations separately for each ZIP.
   If you tested on a development machine, disclose that and keep testing
   on a computer without Unreal or developer tools as a separate open check.
3. Only list a platform after it passes. For a later Windows addition, verify
   the commit and build ID against the tested Mac package. Keep the Mac ZIP
   unchanged. Include the full commit, prerequisites, signing status, known
   issues and each final ZIP’s SHA-256 in the pre-release notes.
