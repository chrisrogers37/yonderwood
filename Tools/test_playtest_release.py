"""Portable fixtures only. No native builds, game launches, uploads or GitHub calls."""
import argparse
import json
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch
from zipfile import ZipFile

import build
import platform_package as native
import playtest_release as release
from test_platform_package import mac_image, put, win64_image


class PlaytestTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="playtest fixtures ")
        self.addCleanup(temp.cleanup)
        self.base = Path(temp.name).resolve()
        self.root = self.base / "source"
        self.project = self.root / "Game/Yonderwood"
        env = {key: val for key, val in os.environ.items() if not key.startswith(("GIT_", "GITHUB_", "PLAYTEST_"))}
        self.start(patch.dict(os.environ, dict(env, GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1"),
                              clear=True))
        self.start(patch.object(native, "ROOT", self.root))
        self.start(patch.multiple(build, ROOT=self.root, PROJECT=self.project,
                                  UPROJECT=self.project / "Yonderwood.uproject",
                                  TUNING=self.project / "Content/Tuning/farm.json"))
        self.host = self.start(patch.object(native, "native_host"))
        self.commands = self.start(patch.object(native, "run_command", side_effect=self.simulate))
        self.build = "sample-01"
        self.tag = "playtest-" + self.build
        put(self.root / ".gitignore", "/Builds/\n/Evidence/\n")
        put(build.UPROJECT, '{"EngineAssociation":"5.9"}')
        put(build.TUNING, json.dumps({"build": self.build}))
        put(self.root / "docs" / release.TERMS, "Sample terms")
        for file in ("Source/Yonderwood.Target.cs", "Source/YonderwoodEditor.Target.cs",
                     "Content/Farm/Evening.umap"):
            put(self.project / file)
        native.git("init", "-q")
        native.git("add", ".")
        native.git("-c", "user.name=Fixture", "-c", "user.email=test@example.invalid",
                   "commit", "-qm", "fixture")
        self.revision = native.git("rev-parse", "HEAD")
        self.output = self.base / "bundle"
        self.extracted = self.base / "extracted"
        self.archive = self.root / "Builds" / self.build
        self.description = dict(system="Fixture test OS with dev tools", prerequisites="Fixture runtime",
                                signing="Fixture signature", limitations="Example only")

    def start(self, patcher):
        self.addCleanup(patcher.stop)
        return patcher.start()

    def simulate(self, args, log, *, direct=False):
        if "BuildCookRun" not in args:
            return
        win = "-platform=Win64" in args
        if win:
            root = self.archive if direct else self.archive / "Windows"
            put(root / "Yonderwood.exe", win64_image())
            put(root / "Yonderwood/Binaries/Win64/Yonderwood-Win64-Shipping.exe", win64_image())
            for arch in ("x64", "arm64"):
                put(root / release.REDIST / f"vc_redist.{arch}.exe")
        else:
            archive = self.archive if direct else self.archive / "Mac"
            contents = archive / (release.SHIPPING + ".app") / "Contents"
            put(contents / "Info.plist", plistlib.dumps(dict(CFBundleExecutable=release.SHIPPING)))
            exe = contents / "MacOS" / release.SHIPPING
            put(exe, mac_image())
            exe.chmod(0o755)
            root = contents / "UE"
        put(root / "NOTICES.txt")
        for ext in ("pak", "utoc", "ucas"):
            put(root / "Yonderwood/Content/Paks" / f"Yonderwood-{'Windows' if win else 'Mac'}.{ext}")
            if ext != "pak":
                put(root / "Yonderwood/Content/Paks" / f"global.{ext}")

    def package(self, target="Win64"):
        return release.package(target, self.revision, self.build, self.output)

    def checked(self):
        receipt = self.package()
        with ZipFile(self.output / receipt["zip"]) as archive:
            archive.extractall(self.extracted)
        checked = release.verify_extraction(self.output, self.extracted)
        self.assertEqual(receipt, checked)
        release.write_new(self.output / "checked.json", checked)
        return argparse.Namespace(output=self.output, extracted=self.extracted, passed=release.CHECKS,
                                  tested_sha256=receipt["sha256"], **self.description)

    def test_shipping_plans(self):
        for target, arch in (("Mac", "arm64"), ("Win64", "x64")):
            editor, uat = release.plan(target)["commands"]
            self.assertIn("Development", editor)
            for flag in ("-nodebuginfo", "-clientconfig=Shipping", "-specifiedarchitecture=" + arch,
                         "-map=/Game/Farm/Evening", "-archive"):
                self.assertIn(flag, uat)
            self.assertEqual("-prereqs" in uat, target == "Win64")

    def test_mac_sdk_selection_is_local_and_respects_explicit_paths(self):
        os.environ.pop("DEVELOPER_DIR", None)
        default = self.base / "Xcode.app/Contents/Developer"
        with patch.dict(build.ENV, DEVELOPER_DIR=str(default)):
            with release.native_environment("Mac"):
                self.assertNotIn("DEVELOPER_DIR", os.environ)
            default.mkdir(parents=True)
            with release.native_environment("Win64"):
                self.assertNotIn("DEVELOPER_DIR", os.environ)
            with self.assertRaisesRegex(RuntimeError, "failed"):
                with release.native_environment("Mac"):
                    self.assertEqual(os.environ["DEVELOPER_DIR"], str(default))
                    raise RuntimeError("failed")
            self.assertNotIn("DEVELOPER_DIR", os.environ)
            os.environ["DEVELOPER_DIR"] = str(self.base)
            with release.native_environment("Mac"):
                self.assertEqual(build.ENV["DEVELOPER_DIR"], str(self.base))
            self.assertEqual(os.environ["DEVELOPER_DIR"], str(self.base))
            self.assertEqual(build.ENV["DEVELOPER_DIR"], str(default))

    def test_explicit_empty_mac_sdk_cannot_resolve_to_the_checkout(self):
        with patch.dict(os.environ, DEVELOPER_DIR=""):
            with self.assertRaisesRegex(ValueError, "DEVELOPER_DIR"):
                with release.native_environment("Mac"):
                    self.fail("Empty SDK reached the builder")
            self.assertEqual(os.environ["DEVELOPER_DIR"], "")

    def test_wrong_source_or_dirty_output_blocks_native_tools(self):
        with self.assertRaises(ValueError):
            release.package("Win64", "0" * 40, self.build, self.output)
        put(self.root / "Builds/old")
        with self.assertRaises(ValueError):
            self.package()
        self.commands.assert_not_called()

    def test_shipping_zip_separate_extraction_and_attestation(self):
        args = self.checked()
        self.assertFalse((self.output / "proof.json").exists())
        self.assertEqual((self.extracted / release.TERMS).read_text(), "Sample terms")
        self.assertEqual((self.extracted / release.NOTICES).read_text(), "fixture")
        proof = release.attest(args)
        self.assertNotEqual(proof["tree"], proof["sha256"])
        self.assertEqual(proof["zip"], "Yonderwood-sample-01-Windows-x64.zip")
        self.host.assert_called_with("Win64", engine=False)
        with self.assertRaises(FileExistsError):
            release.attest(args)

    def test_missing_prerequisites_debug_files_and_changed_inputs(self):
        self.checked()
        for name in ("extra.pdb", "output.dSYM/symbol", "Saved/data", ".env"):
            path = self.extracted / name
            put(path)
            with self.assertRaisesRegex(ValueError, "Unexpected player file"):
                release.check_layout(self.extracted, "Win64")
            if path.parent == self.extracted:
                path.unlink()
            else:
                shutil.rmtree(path.parent)
        (self.extracted / release.REDIST / "vc_redist.x64.exe").unlink()
        with self.assertRaisesRegex(ValueError, "vc_redist"):
            release.check_layout(self.extracted, "Win64")

    def test_incomplete_play_or_wrong_hash_cannot_create_proof(self):
        args = self.checked()
        for changes in ({"passed": "launch"}, {"tested_sha256": "0" * 64}, {"system": " "}):
            with self.assertRaises(ValueError):
                release.attest(argparse.Namespace(**{**vars(args), **changes}))
        (self.output / "checked.json").unlink()
        with self.assertRaises(FileNotFoundError):
            release.attest(args)
        self.assertFalse((self.output / "proof.json").exists())

    def test_changed_zip_or_extraction_rejected(self):
        args = self.checked()
        put(self.extracted / "extra")
        with self.assertRaisesRegex(ValueError, "Extracted files changed"):
            release.attest(args)
        put(next(self.output.glob("*.zip")), "changed")
        with self.assertRaisesRegex(ValueError, "ZIP changed"):
            release.attest(args)

    def mac_stage(self, output, *, direct=False):
        stage = output / "stage"
        source = release.plan("Mac")
        self.simulate(source["commands"][1], None, direct=direct)
        output.mkdir()

        def simulate(command, **kwargs):
            if command[0] == "/usr/bin/ditto":
                shutil.copytree(command[1], command[2])
            elif command[0] == "/usr/bin/zip":
                self.assertIn("y", command[1])
                shutil.make_archive(str(command[2].with_suffix("")), "zip", kwargs["cwd"])
            else:
                self.assertIn(command[1], ("--force", "--verify"))
                self.assertEqual(command[-1], stage / "Yonderwood.app")
        rights = dict(release.SANDBOX, **{"com.apple.security.get-task-allow": True})
        with patch.object(release, "entitlements", side_effect=[rights, release.SANDBOX]), \
             patch.object(subprocess, "run", side_effect=simulate):
            return release.stage(source, output)

    def test_archive_directly_under_uat_output(self):
        mac = self.mac_stage(self.output, direct=True)
        self.assertEqual(mac["platform"], "Mac")
        shutil.rmtree(self.archive)
        win = release.plan("Win64")
        self.simulate(win["commands"][1], None, direct=True)
        windows = self.base / "windows"
        windows.mkdir()
        self.assertEqual(release.stage(win, windows)["platform"], "Win64")

    def test_archive_ambiguity_rejected_before_staging(self):
        for platform in ("Mac", "Win64"):
            source = release.plan(platform)
            for direct in (False, True):
                self.simulate(source["commands"][1], None, direct=direct)
            with self.assertRaisesRegex(ValueError, "exactly one"):
                release.stage(source, self.output)
            self.assertFalse(self.output.exists())
            shutil.rmtree(self.archive)

    def test_mac_links_must_stay_inside_the_app(self):
        app = self.base / "app"
        put(app / "framework/version")
        link = app / "current"
        link.symlink_to("framework/version")
        release.check_files(app, "Mac")
        link.unlink()
        link.symlink_to("../source")
        with self.assertRaisesRegex(ValueError, "External link"):
            release.check_files(app, "Mac")

    def test_mac_stage_signs_copy_and_preserves_mode(self):
        receipt = self.mac_stage(self.output)
        stage = self.output / "stage"
        exe = stage / "Yonderwood.app/Contents/MacOS" / release.SHIPPING
        self.assertEqual(plistlib.loads((self.output / "sandbox.plist").read_bytes()), release.SANDBOX)
        with ZipFile(self.output / receipt["zip"]) as archive:
            self.assertTrue(archive.getinfo(exe.relative_to(stage).as_posix()).external_attr >> 16 & 0o100)
        with patch.object(release, "entitlements", return_value={"unknown": True}):
            with self.assertRaises(ValueError):
                release.sign_copy(stage / "Yonderwood.app", self.output)

    def draft(self):
        proof = release.attest(self.checked())
        packet = dict(tag=self.tag, proofs=[proof], draft=22)
        asset = dict(state="uploaded", name=proof["zip"], size=proof["bytes"],
                     digest="sha256:" + proof["sha256"])
        draft = dict(id=22, tag_name=self.tag, target_commitish=self.revision, assets=[asset],
                     draft=True, prerelease=True, html_url="fixture")
        ref = dict(ref="refs/tags/" + self.tag, object=dict(type="commit", sha=self.revision))
        os.environ.update(GITHUB_REPOSITORY=release.REPO, GITHUB_SHA=self.revision,
                          GITHUB_EVENT_NAME="workflow_dispatch", GITHUB_REF="refs/heads/main",
                          PLAYTEST_APPROVED_SHA256=release.review(packet)["approval"])
        return packet, draft, ref

    def test_reject_mixed_or_incomplete_proofs(self):
        packet, _, _ = self.draft()
        windows = packet["proofs"][0]
        mac = dict(self.mac_stage(self.base / "mac"), passed=release.CHECKS, **self.description)
        for proofs in ([], [windows, windows], [windows, dict(mac, revision="0" * 40)],
                       [windows, dict(mac, build="other")], [dict(windows, terms="0" * 64)],
                       [dict(mac, passed="launch")], [dict(mac, configuration="Development")]):
            with self.assertRaises(ValueError):
                release.review(dict(packet, proofs=proofs))

    def test_dual_release_requires_independent_artifacts(self):
        packet, draft, ref = self.draft()
        windows = packet["proofs"][0]
        mac = dict(self.mac_stage(self.base / "mac"), passed=release.CHECKS, **self.description)
        copied = dict(windows, platform="Mac", zip=mac["zip"])
        for candidate in (mac, copied, dict(mac, sha256=windows["sha256"]),
                          dict(mac, tree=windows["tree"]), dict(mac, tree=windows["sha256"])):
            packet["proofs"] = [windows, candidate]
            draft["assets"][1:] = [dict(state="uploaded", name=candidate["zip"],
                                        digest="sha256:" + candidate["sha256"], size=candidate["bytes"])]
            with self.subTest(proof=candidate), patch.object(release, "api", return_value=ref) as api:
                if candidate is mac:
                    self.assertIn(mac["zip"], release.review(packet)["notes"])
                    release.verify_draft(packet, draft, True)
                else:
                    with self.assertRaisesRegex(ValueError, "distinct"):
                        release.review(packet)
                    with self.assertRaisesRegex(ValueError, "distinct"):
                        release.verify_draft(packet, draft, True)
                    api.assert_not_called()

    def test_publication_can_only_patch_the_exact_draft(self):
        packet, draft, ref = self.draft()
        report = release.review(packet)
        after = dict(draft, name=report["title"], body=report["notes"], draft=False)
        with patch.object(release, "api", side_effect=[draft, ref, {}, after, ref]) as api:
            self.assertEqual(release.publish(packet), {"published": "fixture"})
        writes = [call.args for call in api.call_args_list if len(call.args) == 2]
        self.assertEqual(writes, [("releases/22", dict(name=report["title"], body=report["notes"],
                                                      draft=False, prerelease=True, make_latest="false"))])
        self.assertIn(packet["proofs"][0]["sha256"], after["body"])

    def test_later_platform_requires_both_pinned_tags(self):
        packet, draft, ref = self.draft()
        tag = self.tag + "-win64"
        packet["tag"] = draft["tag_name"] = tag
        release.review(packet)
        mac = self.mac_stage(self.base / "mac")
        asset = dict(state="uploaded", name=mac["zip"], digest="sha256:" + mac["sha256"], size=mac["bytes"])
        original = dict(draft, id=21, tag_name=self.tag, draft=False, assets=[asset])
        endpoint = "releases/tags/" + self.tag
        responses = {endpoint: original, "git/ref/tags/" + self.tag: ref,
                     "git/ref/tags/" + tag: dict(ref, ref="refs/tags/" + tag)}
        with patch.object(release, "api", side_effect=responses.__getitem__) as api:
            release.verify_draft(packet, draft, True)
        self.assertEqual({call.args[0] for call in api.call_args_list}, set(responses))
        with self.assertRaises(ValueError):
            release.review(dict(packet, tag=self.tag + "-mac"))

        windows = draft["assets"][0]
        for invalid in (dict(original, draft=True), dict(original, prerelease=False),
                        dict(original, target_commitish="main"), dict(original, tag_name=tag),
                        dict(original, assets=[]), dict(original, assets=[windows, asset]),
                        dict(original, assets=[dict(asset, name=windows["name"])]),
                        dict(original, assets=[dict(asset, state="new")]),
                        dict(original, assets=[dict(asset, digest=None)]),
                        dict(original, assets=[dict(asset, digest=windows["digest"])])):
            responses[endpoint] = invalid
            with self.subTest(invalid=invalid), patch.object(release, "api", side_effect=responses.__getitem__):
                with self.assertRaises(ValueError):
                    release.verify_draft(packet, draft, True)

    def test_unapproved_packet_and_wrong_dispatch_fail_before_api(self):
        packet, _, _ = self.draft()
        with patch.object(release, "api") as api:
            for env in ({"PLAYTEST_APPROVED_SHA256": ""}, {"GITHUB_REF": "refs/heads/other"},
                        {"GITHUB_EVENT_NAME": "push"}, {"GITHUB_SHA": "f" * 40}):
                with patch.dict(os.environ, env), self.assertRaises(ValueError):
                    release.publish(packet)
            with self.assertRaises(ValueError):
                release.publish(dict(packet, draft=23))
            api.assert_not_called()

    def test_refuse_existing_release_extra_asset_wrong_hash_and_wrong_tag(self):
        packet, draft, ref = self.draft()
        asset = draft["assets"][0]
        for invalid in (dict(draft, draft=False), dict(draft, tag_name="other"),
                        dict(draft, target_commitish="main"), dict(draft, assets=[asset, asset]),
                        dict(draft, assets=[dict(asset, digest=None)]), dict(draft, assets=[])):
            with patch.object(release, "api", return_value=invalid) as api, self.assertRaises(ValueError):
                release.publish(packet)
            api.assert_called_once_with("releases/22")
        ref["object"]["sha"] = "0" * 40
        with patch.object(release, "api", side_effect=[draft, ref]), self.assertRaises(ValueError):
            release.publish(packet)


if __name__ == "__main__":
    unittest.main()
