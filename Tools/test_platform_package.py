"""Portable packaging tests. Only Git runs in the temporary checkout."""
import io
import json
import os
from contextlib import redirect_stdout
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import build
import platform_package as pkg


def put(path, data="fixture"):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data if isinstance(data, bytes) else data.encode())


def win64_image():
    # Synthetic PE32+ headers, one section and padding. Never executed.
    data = bytearray(1024)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 60, 64)
    struct.pack_into("<4sHH12xHH", data, 64, b"PE\0\0", 0x8664, 1, 240, 0x22)
    struct.pack_into("<H14xI", data, 88, 0x20B, 4096)
    struct.pack_into("<QII", data, 88 + 24, 0x140000000, 4096, 512)
    struct.pack_into("<II", data, 88 + 56, 8192, 512)
    struct.pack_into("<I", data, 88 + 108, 16)
    struct.pack_into("<8s4I12xI", data, 328, b".text", 512, 4096, 512, 512, 0x60000020)
    return bytes(data)


def mac_image():
    # A thin arm64 header and a bounded text segment with LC_MAIN.
    header = struct.pack("<8I", 0xFEEDFACF, 0x100000C, 0, 2, 2, 96, 0, 0)
    text = struct.pack("<II16s4Q4I", 0x19, 72, b"__TEXT", 0x100000000, 4096, 0, 4096, 5, 5, 0, 0)
    return (header + text + struct.pack("<IIQQ", 0x80000028, 24, 128, 0)).ljust(4096, b"\0")


class PlatformPackageTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="package tests ")
        self.addCleanup(temp.cleanup)
        base = Path(temp.name).resolve()
        self.root = base / "game checkout"
        self.engine = base / "Epic Games" / "UE_5.9"
        self.local = self.root / "Builds/Win64-local"
        self.pointer = self.local / "current.json"
        project = self.root / "Game/Yonderwood"
        tuning = project / "Content/Tuning/farm.json"
        uproject = project / "Yonderwood.uproject"
        env = {key: value for key, value in os.environ.items() if not key.startswith("GIT_")}
        env.update(UE_ROOT=str(self.engine), GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1")
        self.start(patch.dict(os.environ, env, clear=True))
        self.start(patch.multiple(build, ROOT=self.root, PROJECT=project, UPROJECT=uproject,
                                  TUNING=tuning, ENGINE=self.engine / "Engine",
                                  BATCH=self.engine / "Engine/Build/BatchFiles"))
        self.start(patch.object(pkg, "ROOT", self.root))
        self.invoke = pkg.run_command
        self.runner = self.start(patch.object(pkg, "run_command", side_effect=self.simulate))
        put(self.root / ".gitignore", "/Builds/\n/Evidence/\n")
        put(self.root / "Tools/build.py")
        put(uproject, json.dumps({"EngineAssociation": "5.9"}))
        put(project / "Source/Yonderwood.Target.cs")
        put(project / "Source/YonderwoodEditor.Target.cs")
        put(project / "Content/Farm/Evening.umap")
        self.git("init", "-q")
        self.version("sample-01")

    def start(self, patcher):
        result = patcher.start()
        self.addCleanup(patcher.stop)
        return result

    def git(self, *args):
        return subprocess.check_output(
            ["git", "-c", "user.name=Fixture", "-c", "user.email=test@example.invalid", *args],
            cwd=self.root, text=True).strip()

    def version(self, name):
        put(build.TUNING, json.dumps({"build": name}))
        self.git("add", ".")
        self.git("commit", "-qm", "fixture version")
        self.archive = self.root / "Builds" / name
        self.receipt = self.root / "Evidence" / name / "platform-package.json"

    def cli(self, *args):
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(pkg.main(list(args)), 0)
        return json.loads(out.getvalue())

    def simulate(self, argv, log):
        argv = list(map(str, argv))
        if Path(argv[0]).name == "Build.bat":
            return
        if Path(argv[0]).name == "RunUAT.bat":
            suffix = "Windows"
            root = self.archive / suffix
            header = win64_image()
            put(root / "Yonderwood.exe", header)
            put(root / "Yonderwood/Binaries/Win64/Yonderwood.exe", header + build.version().encode())
        else:
            self.assertEqual(argv[1:3], ["-B", str(self.root / "Tools/build.py")])
            suffix = "Mac"
            bundle = self.archive / suffix / "Yonderwood.app/Contents"
            binary = bundle / "MacOS/Yonderwood"
            put(binary, mac_image())
            binary.chmod(0o755)
            root = bundle / "UE"
            put(self.receipt.with_name("build.json"), json.dumps(dict(
                build_id=build.version(), revision=self.git("rev-parse", "HEAD"),
                inputs=build.inputs(), seconds=1)))
        paks = root / "Yonderwood/Content/Paks"
        for ext in ("pak", "utoc", "ucas"):
            put(paks / f"Yonderwood-{suffix}.{ext}")
        for ext in ("utoc", "ucas"):
            put(paks / f"global.{ext}")

    def fake_host(self):
        return self.start(patch.object(pkg, "native_host", return_value=None))

    def test_plan_is_read_only(self):
        for target in ("Mac", "Win64"):
            result = self.cli("plan", target)
            self.assertEqual(result["status"], "planned")
            self.assertEqual(result["platform"], target)
            self.assertEqual(result["editor"], "YonderwoodEditor")
            self.assertEqual(result["game"], "Yonderwood")
            self.assertEqual(result["architecture"], "arm64" if target == "Mac" else "x64")
            self.assertNotIn("sha256", result)
        self.runner.assert_not_called()
        self.assertFalse((self.root / "Builds").exists())
        self.assertFalse((self.root / "Evidence").exists())

    def test_non_native_host_refused_before_execution(self):
        target = "Mac" if os.name == "nt" else "Win64"
        with self.assertRaises(ValueError):
            self.cli("package", target)
        self.runner.assert_not_called()
        self.assertFalse(self.archive.exists())
        self.assertFalse(self.receipt.exists())

    def test_win64_commands_and_receipt(self):
        host = self.fake_host()
        self.cli("package", "Win64")
        host.assert_called_with("Win64")
        editor, uat = [list(map(str, call.args[0])) for call in self.runner.call_args_list]
        self.assertEqual(editor[:4], [str(build.BATCH / "Build.bat"), "YonderwoodEditor",
                                      "Win64", "Development"])
        self.assertEqual(uat[:2], [str(build.BATCH / "RunUAT.bat"), "BuildCookRun"])
        for arg in ("-platform=Win64", f"-project={build.UPROJECT}", "-clientconfig=Development",
                    "-build", "-cook", "-stage", "-pak", "-package", "-archive",
                    f"-archivedirectory={self.archive}", "-map=/Game/Farm/Evening"):
            self.assertIn(arg, uat)
        receipt = json.loads(self.receipt.read_text())
        self.assertEqual(receipt["schema"], 1)
        self.assertEqual(receipt["commands"], [editor, uat])
        self.assertEqual(receipt["status"], "packaged")
        self.assertEqual(receipt["inputs"], build.inputs())
        self.assertEqual(receipt["revision"], self.git("rev-parse", "HEAD"))
        self.assertEqual(receipt["platform"], "Win64")
        self.assertEqual(receipt["build_id"], build.version())
        self.assertRegex(receipt["sha256"], r"^[0-9a-f]{64}$")
        self.cli("validate", "Win64")

    def test_mac_delegates_and_checks_build_record(self):
        self.fake_host()
        self.cli("package", "Mac")
        self.runner.assert_called_once()
        self.cli("validate", "Mac")
        record = self.receipt.with_name("build.json")
        put(record, json.dumps({**json.loads(record.read_text()), "revision": "0" * 40}))
        with self.assertRaises(ValueError):
            self.cli("validate", "Mac")

    def test_failed_uat_records_no_package(self):
        self.fake_host()
        self.runner.side_effect = [None, subprocess.CalledProcessError(1, "RunUAT.bat")]
        with self.assertRaises(subprocess.CalledProcessError):
            self.cli("package", "Win64")
        self.assertFalse(self.receipt.exists())
        self.assertFalse(self.local.exists())
        with self.assertRaises(FileExistsError):
            self.cli("package", "Win64")
        self.assertEqual(self.runner.call_count, 2)

    def test_project_changed_during_package(self):
        self.fake_host()

        def edit(argv, log):
            self.simulate(argv, log)
            if self.archive.exists():
                put(build.PROJECT / "Source/new.cpp")

        self.runner.side_effect = edit
        with self.assertRaises(ValueError):
            self.cli("package", "Win64")
        self.assertFalse(self.receipt.exists())

    def test_truncated_executables_never_receive_a_receipt(self):
        self.fake_host()
        for target, path, partial in (
            ("Win64", "Windows/Yonderwood.exe", win64_image()[:70]),
            ("Win64", "Windows/Yonderwood/Binaries/Win64/Yonderwood.exe", win64_image()[:-1]),
            ("Mac", "Mac/Yonderwood.app/Contents/MacOS/Yonderwood", mac_image()[:8]),
            ("Mac", "Mac/Yonderwood.app/Contents/MacOS/Yonderwood", mac_image()[:-1]),
        ):
            with self.subTest(file=path, size=len(partial)):
                self.version(f"broken-{target.lower()}-{len(partial)}")

                def truncate(argv, log):
                    self.simulate(argv, log)
                    if self.archive.exists():
                        put(self.archive / path, partial)

                self.runner.side_effect = truncate
                with self.assertRaises(ValueError):
                    self.cli("package", target)
                self.assertFalse(self.receipt.exists())

    def test_wrong_windows_architecture(self):
        self.fake_host()

        def replace_machine(argv, log):
            self.simulate(argv, log)
            runtime = self.archive / "Windows/Yonderwood/Binaries/Win64/Yonderwood.exe"
            if runtime.exists():
                put(runtime, runtime.read_bytes().replace(b"\x64\x86", b"\x64\xaa"))

        self.runner.side_effect = replace_machine
        with self.assertRaises(ValueError):
            self.cli("package", "Win64")
        self.assertFalse(self.receipt.exists())

    def test_zero_length_container_is_not_a_package(self):
        self.fake_host()

        def truncate(argv, log):
            self.simulate(argv, log)
            for file in self.archive.rglob("Yonderwood-Windows.ucas"):
                put(file, "")

        self.runner.side_effect = truncate
        with self.assertRaises(ValueError):
            self.cli("package", "Win64")
        self.assertFalse(self.receipt.exists())

    def test_unsafe_id_and_existing_output_preserved(self):
        self.fake_host()
        marker = self.archive / "keep"
        put(marker)
        with self.assertRaises((ValueError, FileExistsError)):
            self.cli("package", "Win64")
        self.assertEqual(marker.read_text(), "fixture")
        for name in ("../escape", "bad\\name", "win64-local", "con", "route_01", "route.01"):
            with self.subTest(name=name):
                self.version(name)
                with self.assertRaises(ValueError):
                    self.cli("package", "Win64")
        self.runner.assert_not_called()

    def test_redirected_output_rejected_before_execution(self):
        self.fake_host()
        external = self.root.parent / "unrelated"
        external.mkdir()
        try:
            (self.root / "Builds").symlink_to(external, target_is_directory=True)
        except OSError as exc:
            self.skipTest(f"Directory symlinks unavailable: {exc}")
        with self.assertRaises(ValueError):
            self.cli("package", "Win64")
        self.runner.assert_not_called()
        self.assertEqual(list(external.iterdir()), [])

    def test_revision_change_blocks_staging(self):
        self.fake_host()
        self.cli("package", "Win64")
        self.git("commit", "--allow-empty", "-qm", "new revision")
        with self.assertRaises(ValueError):
            self.cli("stage", "Win64")
        self.assertFalse(self.pointer.exists())

    def test_archive_change_blocks_staging(self):
        self.fake_host()
        self.cli("package", "Win64")
        put(self.archive / "Windows/Yonderwood.exe", "changed")
        with self.assertRaises(ValueError):
            self.cli("stage", "Win64")
        self.assertFalse(self.pointer.exists())

    def staged_digest(self):
        self.cli("package", "Win64")
        self.cli("stage", "Win64")
        return json.loads(self.receipt.read_text())["sha256"]

    def test_dry_run_and_wrong_manifest_never_pass(self):
        self.fake_host()
        planned = self.cli("plan", "Win64")
        valid = self.cli("package", "Win64")
        for change in (dict(status=planned["status"]), dict(schema=2), dict(platform="Mac"),
                       dict(sha256="0" * 64), dict(inputs="0" * 64), dict(commands=[])):
            with self.subTest(change=change):
                put(self.receipt, json.dumps(dict(valid, **change)))
                with self.assertRaises(ValueError):
                    self.cli("stage", "Win64")
                self.assertFalse(self.local.exists())

    def test_promotion_requires_matching_untouched_copy(self):
        self.fake_host()
        digest = self.staged_digest()
        with self.assertRaises((ValueError, FileExistsError)):
            self.cli("stage", "Win64")
        with self.assertRaises(ValueError):
            self.cli("promote", "Win64", "--tested-sha256", "0" * 64)
        put(self.local / build.version() / "Yonderwood.exe", "changed")
        with self.assertRaises(ValueError):
            self.cli("promote", "Win64", "--tested-sha256", digest)
        self.assertFalse(self.pointer.exists())
        self.assertTrue((self.archive / "Windows/Yonderwood.exe").read_bytes().startswith(b"MZ"))

    def test_rollback_rechecks_previous_copy_independent_of_checkout(self):
        self.fake_host()
        first = build.version()
        self.cli("promote", "Win64", "--tested-sha256", self.staged_digest())
        self.version("sample-02")
        self.cli("promote", "Win64", "--tested-sha256", self.staged_digest())
        saved = self.pointer.read_bytes()
        self.assertEqual(json.loads(saved)["current"], "sample-02")
        self.assertEqual(json.loads(saved)["previous"], first)
        self.version("sample-03")
        prior = self.root / "Evidence" / first / "platform-package.json"
        original_receipt = prior.read_bytes()
        incomplete = json.loads(original_receipt)
        del incomplete["revision"]
        put(prior, json.dumps(incomplete))
        with self.assertRaises(ValueError):
            self.cli("rollback", "Win64")
        self.assertEqual(self.pointer.read_bytes(), saved)
        put(prior, original_receipt)
        old = self.local / first / "Yonderwood.exe"
        original = old.read_bytes()
        put(old, "changed")
        with self.assertRaises(ValueError):
            self.cli("rollback", "Win64")
        self.assertEqual(self.pointer.read_bytes(), saved)
        put(old, original)
        self.cli("rollback", "Win64")
        self.assertEqual(json.loads(self.pointer.read_bytes())["current"], first)

    def test_windows_cook_logs_are_preserved_as_evidence(self):
        self.fake_host()
        generated = build.PROJECT / "Build/Windows/FileOpenOrder"
        names = ("CookerOpenOrder.log", "EditorOpenOrder.log")

        def cook(argv, log):
            self.simulate(argv, log)
            if self.archive.exists():
                for name in names:
                    put(generated / name, name)

        self.runner.side_effect = cook
        self.cli("package", "Win64")
        for name in names:
            self.assertEqual(self.receipt.with_name(name).read_text(), name)
        self.cli("validate", "Win64")

    def test_windows_preflight_and_batch_quoting(self):
        self.start(patch.object(pkg.platform, "system", return_value="Windows"))
        self.start(patch.object(pkg.platform, "machine", return_value="AMD64"))
        version = build.ENGINE / "Build/Build.version"
        put(version, '{"MajorVersion":5,"MinorVersion":8}')
        with self.assertRaises(ValueError):
            pkg.native_host("Win64")
        put(version, '{"MajorVersion":5,"MinorVersion":9}')
        with self.assertRaises(ValueError):
            pkg.native_host("Win64")
        for path in (build.BATCH / "Build.bat", build.BATCH / "RunUAT.bat",
                     build.ENGINE / "Binaries/Win64/UnrealEditor.exe"):
            put(path)
            path.chmod(0o755)
        self.assertEqual(pkg.native_host("Win64")["system"], "Windows")
        os.environ["SystemRoot"] = str(self.root / "OS")
        uat = self.cli("plan", "Win64")["commands"][1]
        with patch.object(subprocess, "run") as run:
            self.invoke(uat, self.root / "dry.log")
            command = run.call_args.args[0]
            self.assertIn(f'"{build.BATCH / "RunUAT.bat"}" BuildCookRun', command)
            self.assertIn(f'"-project={build.UPROJECT}"', command)
            self.assertIn(f'"-archivedirectory={self.archive}"', command)
            with self.assertRaises(ValueError):
                self.invoke(uat + ["-dir=path%name"], self.root / "bad.log")
            run.assert_called_once()

    def test_null_mac_artifact_stops_before_install_lookup(self):
        self.fake_host()
        candidate = self.cli("package", "Mac")
        stamp = {k: candidate[k] for k in ("inputs", "sha256")}
        put(self.receipt.with_name("package.json"), json.dumps(stamp))
        report = dict(build_id=build.version(), revision=candidate["revision"], artifact=None)
        put(self.receipt.with_name("report.json"), json.dumps(report))
        with patch.object(pkg, "Releases") as releases:
            with self.assertRaisesRegex(ValueError, "Mac report artifact must be a JSON object"):
                self.cli("installed", "Mac")
            releases.assert_not_called()
        self.runner.assert_called_once()

    def test_installed_mac_needs_matching_stamp_and_recovery(self):
        self.fake_host()
        candidate = self.cli("package", "Mac")
        stamp = {k: candidate[k] for k in ("inputs", "sha256")}
        put(self.receipt.with_name("package.json"), json.dumps(stamp))
        installed = self.root / "local apps" / build.version()
        pkg.shutil.copytree(self.archive / "Mac", installed)
        apps = pkg.Releases(installed.parent, shortcut=installed / "Yonderwood.app")
        self.start(patch.object(pkg, "Releases", return_value=apps))
        put(apps.history, json.dumps(dict(current=build.version(), previous="older")))
        report = dict(build_id=build.version(), revision=candidate["revision"], result="pass",
                      artifact=dict(stamp, installed_build_id=build.version(), installed_path=str(apps.shortcut)),
                      skipped=[], rollback_checked=True, recovery_run={"result": "pass"}, rules={"fixture": "pass"},
                      checks=[dict(id="installed", result="pass", observed={}, screenshots=[])])
        path = self.receipt.with_name("report.json")
        put(path, json.dumps(report))
        self.assertEqual(self.cli("installed", "Mac")["installation"]["previous"], "older")
        for change in (dict(rollback_checked=False), dict(rollback_checked=1), dict(rollback_checked="false"),
                       dict(recovery_run=None), dict(recovery_run={"result": "fail"})):
            with self.subTest(change=change):
                put(path, json.dumps(dict(report, **change)))
                with self.assertRaises(ValueError):
                    self.cli("installed", "Mac")
        put(self.receipt.with_name("package.json"), json.dumps(dict(stamp, sha256="0" * 64)))
        with self.assertRaises(ValueError):
            self.cli("validate", "Mac")

    def test_copy_failure_and_interrupted_switch_preserve_pointer(self):
        self.fake_host()
        self.cli("promote", "Win64", "--tested-sha256", self.staged_digest())
        saved = self.pointer.read_bytes()
        self.version("sample-02")
        digest = self.cli("package", "Win64")["sha256"]
        with patch.object(pkg.shutil, "copytree", side_effect=OSError("disk full")):
            with self.assertRaises(OSError):
                self.cli("stage", "Win64")
        self.assertFalse((self.local / build.version()).exists())
        self.cli("stage", "Win64")
        with patch.object(Path, "replace", side_effect=OSError("interrupted")):
            with self.assertRaises(OSError):
                self.cli("promote", "Win64", "--tested-sha256", digest)
        self.assertEqual(self.pointer.read_bytes(), saved)
