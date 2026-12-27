"""Native Mac packaging, with a fresh archive for each version."""
import json
import hashlib
import os
from pathlib import Path
import subprocess as sp
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "Game/Yonderwood"
UPROJECT = PROJECT / "Yonderwood.uproject"
ENGINE = Path(os.environ.get("UE_ROOT", "/Users/Shared/Epic Games/UE_5.9")) / "Engine"
BATCH = ENGINE / "Build/BatchFiles"
ENV = {**os.environ, "DEVELOPER_DIR": "/Applications/Xcode.app/Contents/Developer",
       "DOTNET_CLI_TELEMETRY_OPTOUT": "1"}
TUNING = PROJECT / "Content/Tuning/farm.json"

def version():
    return json.loads(TUNING.read_text())["build"]

def inputs():
    """Fingerprint tracked and new project sources, ignoring derived output."""
    files=sp.check_output(['git','ls-files','-co','--exclude-standard','-z','--',
                           'Game','Tools/create_assets.py'],cwd=ROOT)
    digest=hashlib.sha256()
    for name in sorted(set(files.split(b'\0'))-{b''}):
        source=ROOT/os.fsdecode(name)
        if source.is_file():
            digest.update(name+b'\0'+hashlib.sha256(source.read_bytes()).digest())
    return digest.hexdigest()

def build():
    start = time.monotonic()
    archive = ROOT / "Builds" / version()
    evidence = ROOT / "Evidence" / version()
    if archive.exists() or (evidence/'build.json').exists():
        raise FileExistsError(f'Use a new build ID before rebuilding {version()}')
    evidence.mkdir(parents=True, exist_ok=True)
    def run(command, name):
        with (evidence / (name + ".log")).open("w") as out:
            print("Running", name, flush=True)
            sp.run(command, check=True, env=ENV, cwd=ROOT, stdout=out, stderr=sp.STDOUT, timeout=3600)
    run([BATCH / "Mac/Build.sh", "YonderwoodEditor","Mac","Development",f"-Project={UPROJECT}",
         "-architecture=arm64","-MaxParallelActions=8","-NoHotReloadFromIDE","-NoHotReload"],"editor")
    if not all((PROJECT/'Content/Farm'/asset).exists() for asset in ('Evening.umap','M_Earth.uasset','M_Worn.uasset','M_Craft.uasset','M_Lake.uasset','M_Detail.uasset','M_Leaves.uasset','M_Light.uasset')):
        run([ENGINE / "Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor",
             UPROJECT, "-run=pythonscript", f"-script={ROOT/'Tools/create_assets.py'}",
             "-nullrhi", "-unattended", "-nop4", "-nosound", "-stdout"], "assets")
    run([BATCH / "RunUAT.sh", "BuildCookRun", f"-project={UPROJECT}", "-platform=Mac",
         "-clientconfig=Development", "-specifiedarchitecture=arm64", "-skipbuildeditor",
         "-build", "-cook", "-stage", "-pak", "-package", "-archive", "-map=/Game/Farm/Evening",
         f"-archivedirectory={archive}", "-unattended", "-nop4","-nocompileuat","-utf8output",
         "-NoHotReloadFromIDE"], "uat")
    info = dict(build_id=version(),inputs=inputs(),seconds=round(time.monotonic()-start,2),
                revision=sp.check_output(["git","rev-parse","HEAD"],cwd=ROOT,text=True).strip())
    (evidence / 'build.json').write_text(json.dumps(info,indent=2))
    print(info,flush=True)
    return archive

if __name__ == "__main__":
    build()
