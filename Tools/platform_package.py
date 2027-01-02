"""Plan, package and validate a local Yonderwood Development archive."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import stat
import struct
import subprocess
import sys
import tempfile

import build
from install import fingerprint, Releases
from release_summary import installed_summary

ROOT = build.ROOT
ARCHIVES = {"Mac": "Mac", "Win64": "Windows"}
LOCAL = "Builds/Win64-local"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def checked_id(value):
    require(isinstance(value, str) and re.fullmatch(r"[a-z0-9][a-z0-9-]{0,63}", value)
            and not re.fullmatch(r"win64-local|con|prn|aux|nul|(?:com|lpt)[0-9]", value),
            "Expected a safe, unique build ID in farm.json")
    return value


def checked_node(path):
    """Reject links (including Windows junctions), devices and sockets."""
    info = path.lstat()
    require((stat.S_ISREG(info.st_mode) or stat.S_ISDIR(info.st_mode))
            and not getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT,
            f"Unsupported link or file type at {path}")


def managed(path):
    current = ROOT
    for part in path.relative_to(ROOT).parts:
        require(part != "..", "Output escapes checkout")
        current /= part
        if os.path.lexists(current):
            checked_node(current)
    return path


def record(path):
    data = json.loads(path.read_text(encoding="utf-8"))
    require(isinstance(data, dict), f"Expected a JSON object at {path}")
    return data


def write_record(path, data):
    managed(path)
    with tempfile.TemporaryDirectory(dir=path.parent) as temp:
        pending = Path(temp) / "new.json"
        pending.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
        pending.replace(path)


def nonempty(path):
    require(path.is_file() and path.stat().st_size, f"Missing or empty file {path}")


def engine_root(target):
    default = "/Users/Shared/Epic Games/UE_5.9" if target == "Mac" else "C:/Program Files/Epic Games/UE_5.9"
    return Path(os.environ.get("UE_ROOT", default)) / "Engine"


def native_host(target, *, engine=True):
    system, arch = platform.system(), platform.machine().lower()
    expected = ("Darwin", ("arm64",)) if target == "Mac" else ("Windows", ("amd64", "x86_64"))
    require(system == expected[0] and arch in expected[1],
            f"{target} requires {expected[0]} on {expected[1][0]}, got {system} on {arch}")
    if not engine:
        return
    root = engine_root(target)
    require(root.is_absolute(), "Set UE_ROOT to the absolute folder containing Engine")
    version = record(root / "Build/Build.version")
    require((version["MajorVersion"], version["MinorVersion"]) == (5, 9), "Expected Unreal Engine 5.9")
    if target == "Mac":
        scripts = ("Mac/Build.sh", "RunUAT.sh")
        editor = "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
        require(Path(build.ENV["DEVELOPER_DIR"]).is_dir(), "Missing Xcode developer directory")
    else:
        scripts = ("Build.bat", "RunUAT.bat")
        editor = "Win64/UnrealEditor.exe"
    files = [root / "Build/BatchFiles" / script for script in scripts]
    for file in files + [root / "Binaries" / editor]:
        nonempty(file)
        require(os.access(file, os.X_OK), f"Cannot execute {file}")
    return dict(system=system, architecture=arch, engine=str(root), version=version)


def commands(target, build_id):
    if target == "Mac":
        # The existing builder owns the editor, cook, arm64 flags and evidence.
        return [[sys.executable, "-B", str(ROOT / "Tools/build.py")]]
    batch = engine_root(target) / "Build/BatchFiles"
    archive = ROOT / "Builds" / build_id
    return [
        [str(batch / "Build.bat"), "YonderwoodEditor", "Win64", "Development",
         f"-Project={build.UPROJECT}", "-NoHotReloadFromIDE", "-NoHotReload"],
        [str(batch / "RunUAT.bat"), "BuildCookRun", f"-project={build.UPROJECT}",
         "-target=Yonderwood", "-platform=Win64", "-clientarchitecture=x64",
         "-clientconfig=Development", "-skipbuildeditor", "-build", "-cook", "-stage",
         "-pak", "-iostore", "-package", "-archive", "-map=/Game/Farm/Evening",
         f"-archivedirectory={archive}", "-unattended", "-nop4", "-utf8output"]
    ]


def run_command(argv, log):
    command = argv
    if argv[0].lower().endswith(".bat"):
        # cmd /s strips the outer quotes. Preserve the inner argv quotes for spaces.
        require(not any(re.search(r'[%!^&|<>()"\r\n]', arg) for arg in argv),
                "Use Windows paths without batch metacharacters")
        cmd = Path(os.environ["SystemRoot"]) / "System32/cmd.exe"
        command = f'"{cmd}" /d /v:off /s /c "{subprocess.list2cmdline(argv)}"'
    with log.open("xb") as out:
        subprocess.run(command, cwd=ROOT, check=True, stdout=out, stderr=subprocess.STDOUT)


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def plan(target, *, clean=False):
    require(not git("rev-parse", "--show-prefix"), "Expected a Git checkout at the project root")
    if clean:
        require(not git("status", "--porcelain", "--untracked-files=all", "--", "Game", "Tools"),
                "Commit Game and Tools inputs before packaging or validating")
    require(record(build.UPROJECT).get("EngineAssociation") == "5.9", "Expected a UE 5.9 project")
    for file in ("Source/Yonderwood.Target.cs", "Source/YonderwoodEditor.Target.cs", "Content/Farm/Evening.umap"):
        nonempty(build.PROJECT / file)
    build_id = checked_id(build.version())
    return dict(schema=1, status="planned", build_id=build_id, platform=target,
                editor="YonderwoodEditor", game="Yonderwood", configuration="Development",
                architecture="arm64" if target == "Mac" else "x64", map="/Game/Farm/Evening",
                archive=str(ROOT / "Builds" / build_id / ARCHIVES[target]),
                revision=git("rev-parse", "HEAD"), inputs=build.inputs(),
                commands=commands(target, build_id))


def fields(src, offset, layout):
    src.seek(offset)
    size = struct.calcsize(layout)
    data = src.read(size)
    require(len(data) == size, f"Truncated header in {src.name}")
    return struct.unpack(layout, data)


def windows_binary(path):
    """Check PE32+ image and section bounds, including the native entry point."""
    nonempty(path)
    size = path.stat().st_size
    with path.open("rb") as src:
        dos, pe = fields(src, 0, "<2s58xI")
        require(dos == b"MZ" and pe >= 64, f"Missing Windows header at {path}")
        magic, cpu, count, optional, flags = fields(src, pe, "<4sHH12xHH")
        require(magic == b"PE\0\0" and cpu == 0x8664 and flags & 2 and not flags & 0x2000
                and 0 < count <= 96 and optional >= 112, f"Expected an x64 Windows EXE at {path}")
        start = pe + 24
        magic, entry, headers, directories = fields(src, start, "<H14xI40xI44xI")
        table = start + optional
        require(magic == 0x20B and 112 + 8 * directories <= optional
                and table + count * 40 <= headers <= size, f"Invalid PE headers at {path}")
        has_entry = False
        for index in range(count):
            address, length, offset, flags = fields(src, table + index * 40, "<12xIII12xI")
            require(not length or (offset >= headers and offset + length <= size),
                    f"Invalid PE section at {path}")
            if flags & 0x20000000 and address <= entry < address + length:
                has_entry = True
        require(has_entry and entry, f"Missing executable entry point at {path}")


def mac_binary(path):
    """Check a thin arm64 Mach-O executable, its load commands and file-backed segments."""
    nonempty(path)
    size = path.stat().st_size
    with path.open("rb") as src:
        magic, cpu, kind, count, length = fields(src, 0, "<II4xIII8x")
        require(os.access(path, os.X_OK) and (magic, cpu, kind) == (0xFEEDFACF, 0x100000C, 2),
                f"Expected the arm64 Mac executable at {path}")
        pos, end = 32, 32 + length
        require(count * 8 <= length and end <= size, f"Truncated load commands at {path}")
        entry = text_end = 0
        for _ in range(count):
            command, n = fields(src, pos, "<II")
            require(n >= 8 and n % 8 == 0 and pos + n <= end, f"Invalid load command at {path}")
            if command == 0x19:  # LC_SEGMENT_64
                name, offset, span, protection, sections = fields(src, pos, "<8x16s16xQQ4xII4x")
                require(n == 72 + 80 * sections and offset + span <= size,
                        f"Invalid Mach-O segment at {path}")
                if name.rstrip(b"\0") == b"__TEXT" and protection & 4 and offset == 0:
                    text_end = span
            elif command == 0x80000028:  # LC_MAIN
                require(n == 24, f"Invalid entry command at {path}")
                entry, = fields(src, pos + 8, "<Q")
            pos += n
        require(pos == end and end <= entry < text_end, f"Invalid Mach-O entry point at {path}")


def check_tree(folder):
    checked_node(folder)
    for entry in folder.iterdir():
        checked_node(entry)
        if entry.is_dir():
            check_tree(entry)


def check_layout(folder, target):
    check_tree(folder)
    if target == "Mac":
        contents = folder / "Yonderwood.app/Contents"
        mac_binary(contents / "MacOS/Yonderwood")
        root = contents / "UE"
    else:
        windows_binary(folder / "Yonderwood.exe")
        windows_binary(folder / "Yonderwood/Binaries/Win64/Yonderwood.exe")
        root = folder
    paks = root / "Yonderwood/Content/Paks"
    for suffix in ("pak", "utoc", "ucas"):
        nonempty(paks / f"Yonderwood-{ARCHIVES[target]}.{suffix}")
    for suffix in ("utoc", "ucas"):
        nonempty(paks / f"global.{suffix}")


def artifact(folder, target):
    check_layout(folder, target)
    return fingerprint(folder)


def receipt_path(build_id):
    return managed(ROOT / "Evidence" / checked_id(build_id) / "platform-package.json")


def archive_path(candidate):
    return managed(ROOT / "Builds" / candidate["build_id"] / ARCHIVES[candidate["platform"]])


def check_mac_records(receipt, candidate, installed):
    info = record(managed(receipt.with_name("build.json")))
    require(all(info.get(k) == candidate[k] for k in ("build_id", "inputs", "revision")),
            "Mac build record differs from candidate")
    stamp = managed(receipt.with_name("package.json"))
    expected = {k: candidate[k] for k in ("inputs", "sha256")}
    if installed or stamp.exists():
        require(record(stamp) == expected, "Mac verification stamp differs from candidate")
    if installed:
        report = record(managed(receipt.with_name("report.json")))
        artifact = report.get("artifact")
        require(isinstance(artifact, dict), "Mac report artifact must be a JSON object")
        require(report.get("build_id") == candidate["build_id"]
                and report.get("revision") == candidate["revision"]
                and all(artifact.get(k) == v for k, v in expected.items()),
                "Mac report differs from candidate")
        recovery = report.get("recovery_run")
        require(report.get("rollback_checked") is True and isinstance(recovery, dict)
                and recovery.get("result") == "pass", "Mac recovery did not pass")
        summary = installed_summary(Releases(), ROOT / "Evidence")
        require(summary["build"] == candidate["build_id"], "Another release is installed")
        return summary


def run_package(source, folder, evidence):
    require(not folder.parent.exists(), f"Archive already exists at {folder.parent}")
    order_logs = []
    if source["platform"] == "Win64":
        stage_path = managed(ROOT / LOCAL / source["build_id"])
        require(not stage_path.exists(), f"Stage already exists at {stage_path}")
        # UE writes these generated files under Build, outside Saved and Intermediate.
        # Keep only freshly generated logs in evidence, without excluding any source.
        order = build.PROJECT / "Build/Windows/FileOpenOrder"
        for name in ("CookerOpenOrder.log", "EditorOpenOrder.log"):
            path = managed(order / name)
            require(not path.exists(), f"Existing cook log at {path}. Use a clean checkout.")
            order_logs.append(path)
    # Reserve the ID before invoking any native tool. Failure consumes it too.
    evidence.mkdir(parents=True)
    for index, argv in enumerate(source["commands"]):
        run_command(argv, evidence / f"native-{index}.log")
    for path in order_logs:
        if managed(path).is_file():
            dest = managed(evidence / path.name)
            require(not dest.exists(), f"Duplicate log at {dest}")
            path.rename(dest)


def package_or_validate(action, target):
    host = native_host(target)
    source = plan(target, clean=True)
    receipt = receipt_path(source["build_id"])
    if action == "package":
        run_package(source, archive_path(source), receipt.parent)
    else:
        require(receipt.is_file(), "No completed package for this build ID")
    digest = artifact(archive_path(source), target)
    candidate = dict(source, status="packaged", host=host, sha256=digest)
    if action != "package":
        require(record(receipt) == candidate, "Package or inputs differ from recorded build")
    summary = None
    if target == "Mac":
        summary = check_mac_records(receipt, candidate, action == "installed")
    require(plan(target, clean=True) == source and native_host(target) == host,
            "Project or host changed during packaging or validation")
    if action == "package":
        require(not receipt.exists(), "Unexpected existing package receipt")
        write_record(receipt, candidate)
    if summary is not None:
        return dict(candidate, status="installed", installation=summary)
    if action == "validate":
        return dict(candidate, status="validated")
    return candidate


def stage(candidate):
    local = managed(ROOT / LOCAL)
    local.mkdir(parents=True, exist_ok=True)
    dest = managed(local / candidate["build_id"])
    require(not dest.exists(), f"Already staged at {dest}")
    with tempfile.TemporaryDirectory(dir=local) as temp:
        copy = Path(temp) / "copy"
        shutil.copytree(archive_path(candidate), copy, symlinks=True)
        require(artifact(copy, "Win64") == candidate["sha256"], "Stage differs from archive")
        copy.rename(dest)
    return dict(candidate, status="staged", path=str(dest))


def receipt_hash(receipt):
    # Bind every field validated at promotion without needing the old checkout for recovery.
    return hashlib.sha256(json.dumps(receipt, sort_keys=True).encode()).hexdigest()


def check_staged(build_id, digest, expected_receipt):
    # A rollback must still work after source inputs and the engine have moved on.
    receipt = record(receipt_path(build_id))
    require(receipt_hash(receipt) == expected_receipt
            and receipt.get("schema") == 1 and receipt.get("status") == "packaged"
            and receipt.get("platform") == "Win64" and receipt.get("build_id") == build_id
            and receipt.get("sha256") == digest, "Staged receipt mismatch")
    require(artifact(managed(ROOT / LOCAL / build_id), "Win64") == digest, "Staged copy changed")


def switch(candidate=None, tested=None):
    pointer = managed(ROOT / LOCAL / "current.json")
    current = current_hash = current_receipt = None
    state = {}
    if pointer.exists():
        state = record(pointer)
        require(state.get("schema") == 1, "Unknown pointer schema")
        current = checked_id(state["current"])
        current_hash = state["sha256"]
        current_receipt = state["receipt_sha256"]
        require(isinstance(current_hash, str) and re.fullmatch("[a-f0-9]{64}", current_hash),
                "Invalid current digest")
    if candidate is None:
        require(current and state.get("previous"), "No previous stage")
        next_id, digest = checked_id(state["previous"]), state["previous_sha256"]
        next_receipt = state["previous_receipt_sha256"]
    else:
        next_id, digest = candidate["build_id"], candidate["sha256"]
        next_receipt = receipt_hash(candidate)
        require(tested == digest, "Supply the SHA-256 of the exact staged copy tested")
        if current:
            check_staged(current, current_hash, current_receipt)
    require(next_id != current, "Stage already selected")
    check_staged(next_id, digest, next_receipt)
    new = dict(schema=1, current=next_id, sha256=digest, receipt_sha256=next_receipt,
               previous=current, previous_sha256=current_hash, previous_receipt_sha256=current_receipt)
    write_record(pointer, new)
    return dict(new, status="rolled_back" if candidate is None else "promoted")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("plan", "package", "validate", "installed",
                                           "stage", "promote", "rollback"))
    parser.add_argument("platform", choices=ARCHIVES)
    parser.add_argument("--tested-sha256", help="Manually tested Win64 directory digest for promote")
    args = parser.parse_args(argv)
    action, target = args.action, args.platform
    require((action == "promote") == (args.tested_sha256 is not None),
            "--tested-sha256 is required only for promote")
    if action in ("stage", "promote", "rollback"):
        require(target == "Win64", "Use Tools/game for Mac promotion and rollback")
    if action == "installed":
        require(target == "Mac", "Only Tools/game verifies an installed release")
    if action == "plan":
        result = plan(target)
    elif action == "rollback":
        native_host(target, engine=False)
        result = switch()
    else:
        result = package_or_validate(action, target)
        if action == "stage":
            result = stage(result)
        elif action == "promote":
            result = switch(result, args.tested_sha256)
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError) as exc:
        sys.exit(f"Packaging stopped: {exc}")
