"""Native Shipping ZIPs, manual playtest evidence and a separate draft publication gate."""
import argparse
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys

import build
import platform_package as native
from platform_package import require

REPO = "chrisrogers37/yonderwood"
TARGETS = {"Mac": "Mac-arm64", "Win64": "Windows-x64"}
TERMS = "PLAYTEST-TERMS.txt"
NOTICES = "THIRD-PARTY-NOTICES.txt"
CHECKS = "privacy prerequisites launch outside cottage bowls supper pause resume quit relaunch"
SANDBOX = {"com.apple.security.app-sandbox": True}
SHIPPING = "Yonderwood-Mac-Shipping"
REDIST = "Engine/Extras/Redist/en-us"
TEXT_FIELDS = ("system", "prerequisites", "signing", "limitations")


def digest(path):
    sha = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            sha.update(block)
    return sha.hexdigest()


def filename(target, build_id):
    return f"Yonderwood-{native.checked_id(build_id)}-{TARGETS[target]}.zip"


def plan(target, clean=False):
    source = native.plan(target, clean=clean)
    batch = native.engine_root(target) / "Build/BatchFiles"
    mac = target == "Mac"
    editor = [str(batch / ("Mac/Build.sh" if mac else "Build.bat")), "YonderwoodEditor",
              target, "Development", f"-Project={build.UPROJECT}", "-NoHotReloadFromIDE"]
    uat = [str(batch / ("RunUAT.sh" if mac else "RunUAT.bat")), "BuildCookRun",
           f"-project={build.UPROJECT}", "-target=Yonderwood", f"-platform={target}",
           "-specifiedarchitecture=" + source["architecture"], "-clientconfig=Shipping",
           "-skipbuildeditor", "-build", "-cook", "-map=/Game/Farm/Evening", "-stage", "-pak",
           "-iostore", "-package", "-archive", f"-archivedirectory={Path(source['archive']).parent}",
           "-nodebuginfo", "-unattended", "-nop4", "-utf8output"]
    if mac:
        editor.append("-architecture=arm64")
        uat.append("-nocompileuat")
    else:
        uat.append("-prereqs")
    return dict(source, configuration="Shipping", commands=[editor, uat],
                archive=str(Path(source["archive"]).parent),
                zip=filename(target, source["build_id"]))


def entitlements(app):
    raw = subprocess.check_output(["/usr/bin/codesign", "-d", "--entitlements", "-", "--xml", app])
    return plistlib.loads(raw)


def sign_copy(app, output):
    rights = entitlements(app)
    rights.pop("com.apple.security.get-task-allow", None)
    require(rights == SANDBOX, "Review unexpected Mac entitlements")
    plist = output / "sandbox.plist"
    plist.write_bytes(plistlib.dumps(rights))
    subprocess.run(["/usr/bin/codesign", "--force", "--sign", "-", "--entitlements", plist,
                    "--timestamp=none", app], check=True)


def check_files(folder, target):
    for path in folder.rglob("*"):
        name = path.name.lower()
        require(name not in {".git", ".ds_store", "saved", "logs", "source", "intermediate",
                             "deriveddatacache", ".env"} and
                not name.endswith((".dsym", ".pdb", ".debug", ".sym", ".map", ".log", ".dmp",
                                   ".key", ".pem", ".pfx", ".p12", ".uproject", ".mobileprovision")),
                f"Unexpected player file {path}")
        if target == "Mac" and path.is_symlink():
            require(not os.path.isabs(os.readlink(path))
                    and path.resolve(strict=True).is_relative_to(folder.resolve()),
                    f"External link {path}")
        else:
            native.checked_node(path)


def check_layout(folder, target):
    check_files(folder, target)
    if target == "Mac":
        app = folder / "Yonderwood.app"
        contents = app / "Contents"
        metadata = plistlib.loads((contents / "Info.plist").read_bytes())
        require(metadata.get("CFBundleExecutable") == SHIPPING, "Expected Mac Shipping launcher")
        native.mac_binary(contents / "MacOS" / SHIPPING)
        subprocess.run(["/usr/bin/codesign", "--verify", "--deep", "--strict", app], check=True)
        require(entitlements(app) == SANDBOX, "Expected only the sandbox entitlement")
        root = contents / "UE"
    else:
        native.windows_binary(folder / "Yonderwood.exe")
        native.windows_binary(folder / "Yonderwood/Binaries/Win64/Yonderwood-Win64-Shipping.exe")
        for arch in ("x64", "arm64"):
            native.nonempty(folder / REDIST / f"vc_redist.{arch}.exe")
        root = folder
    for file in ("global.utoc", "global.ucas",
                 *(f"Yonderwood-{native.ARCHIVES[target]}.{ext}" for ext in ("pak", "utoc", "ucas"))):
        native.nonempty(root / "Yonderwood/Content/Paks" / file)
    native.nonempty(root / "NOTICES.txt")
    require((folder / NOTICES).read_bytes() == (root / "NOTICES.txt").read_bytes(),
            "Missing or changed third-party notices")
    require((folder / TERMS).read_bytes() == (native.ROOT / "docs" / TERMS).read_bytes(),
            "Wrong playtest terms")
    return native.fingerprint(folder)


def archive_folder(source):
    # UE skips the platform subdirectory if any archive path component
    # starts with the platform name. Only inspect these two exact layouts.
    base = Path(source["archive"])
    target = source["platform"]
    launcher = SHIPPING + ".app" if target == "Mac" else "Yonderwood.exe"
    candidates = []
    for folder in (base, base / native.ARCHIVES[target]):
        if os.path.lexists(folder):
            native.checked_node(folder)
        if os.path.lexists(folder / launcher):
            native.checked_node(folder / launcher)
            candidates.append(folder)
    require(len(candidates) == 1, f"Expected exactly one {launcher} archive under {base}")
    return candidates[0]


def stage(source, output):
    target = source["platform"]
    archive = archive_folder(source)
    stage_dir = output / "stage"
    if target == "Mac":
        check_files(archive / (SHIPPING + ".app"), target)
        stage_dir.mkdir()
        app = stage_dir / "Yonderwood.app"
        subprocess.run(["/usr/bin/ditto", archive / (SHIPPING + ".app"), app], check=True)
        sign_copy(app, output)
        notices = app / "Contents/UE/NOTICES.txt"
    else:
        native.check_tree(archive)
        shutil.copytree(archive, stage_dir)
        notices = stage_dir / "NOTICES.txt"
    shutil.copyfile(notices, stage_dir / NOTICES)
    shutil.copyfile(native.ROOT / "docs" / TERMS, stage_dir / TERMS)
    tree = check_layout(stage_dir, target)
    path = output / source["zip"]
    if target == "Mac":
        subprocess.run(["/usr/bin/zip", "-qry", path, "."], cwd=stage_dir, check=True)
    else:
        shutil.make_archive(str(path.with_suffix("")), "zip", stage_dir)
    return dict(configuration="Shipping", revision=source["revision"], build=source["build_id"],
                platform=target, zip=path.name, sha256=digest(path), bytes=path.stat().st_size,
                tree=tree, terms=digest(stage_dir / TERMS))


@contextmanager
def native_environment(target):
    """Keep the Mac host check and native child processes on the same Xcode."""
    if target != "Mac":
        yield
        return
    require(os.environ.get("DEVELOPER_DIR") != "", "Unset DEVELOPER_DIR or set it to Xcode's developer directory")
    default = build.ENV["DEVELOPER_DIR"]
    use_default = "DEVELOPER_DIR" not in os.environ and Path(default).is_dir()
    if use_default:
        os.environ["DEVELOPER_DIR"] = default
    build.ENV["DEVELOPER_DIR"] = os.environ.get("DEVELOPER_DIR", default)
    try:
        yield
    finally:
        build.ENV["DEVELOPER_DIR"] = default
        if use_default:
            os.environ.pop("DEVELOPER_DIR", None)


def package(target, revision, build_id, output):
    source = plan(target, clean=True)
    require((source["revision"], source["build_id"]) == (revision, build_id),
            "Expected the reviewed revision and build")
    require(not native.git("status", "--porcelain", "--ignored"), "Use a fresh dedicated checkout")
    require(not output.is_relative_to(native.ROOT), "Keep output outside the checkout")
    with native_environment(target):
        native.native_host(target)
        output.mkdir()
        native.run_package(source, native.archive_path(source), native.receipt_path(build_id).parent)
    require(source == plan(target, clean=True), "Source changed while packaging")
    receipt = stage(source, output)
    write_new(output / "receipt.json", receipt)
    return receipt


def write_new(path, data):
    with path.open("x", encoding="utf-8") as out:
        json.dump(data, out, indent=2)


def verify_extraction(output, extracted):
    receipt = native.record(output / "receipt.json")
    target = receipt["platform"]
    native.native_host(target, engine=False)
    require(receipt["revision"] == native.git("rev-parse", "HEAD") and receipt["build"] == build.version()
            and receipt["configuration"] == "Shipping"
            and receipt["terms"] == digest(native.ROOT / "docs" / TERMS), "Wrong source or terms")
    name = filename(target, receipt["build"])
    require(receipt["zip"] == name and digest(output / name) == receipt["sha256"]
            and (output / name).stat().st_size == receipt["bytes"], "ZIP changed")
    require(not extracted.is_relative_to(output), "Use a fresh extraction outside the staging folder")
    require(check_layout(extracted, target) == receipt["tree"], "Extracted files changed")
    return receipt


def attest(args):
    receipt = verify_extraction(args.output, args.extracted)
    require(native.record(args.output / "checked.json") == receipt, "Check the extraction before play")
    require(args.passed == CHECKS and args.tested_sha256 == receipt["sha256"],
            "Confirm each check and the tested ZIP digest")
    proof = dict(receipt, passed=args.passed, **{field: getattr(args, field) for field in TEXT_FIELDS})
    check_proof(proof)
    write_new(args.output / "proof.json", proof)
    return proof


def check_proof(proof):
    expected = {"revision", "build", "configuration", "platform", "zip", "bytes", "sha256",
                "tree", "terms", "passed", *TEXT_FIELDS}
    require(isinstance(proof, dict) and set(proof) == expected, "Unexpected proof fields")
    require(re.fullmatch("[a-f0-9]{40}", proof["revision"]) and proof["configuration"] == "Shipping"
            and proof["passed"] == CHECKS and type(proof["bytes"]) is int
            and 0 < proof["bytes"] < 2**31, "Expected a completed native Shipping playtest")
    require(proof["zip"] == filename(proof["platform"], proof["build"]), "Wrong ZIP name")
    for key in ("sha256", "terms", "tree"):
        require(re.fullmatch("[a-f0-9]{64}", proof[key]), f"Invalid {key}")
    for key in TEXT_FIELDS:
        require(isinstance(proof[key], str) and 3 <= len(proof[key].strip()) <= 240
                and proof[key].isprintable() and not re.search(r"[<>@]", proof[key]),
                f"Supply a short public description of {key}")


def check_proofs(proofs):
    require(isinstance(proofs, list) and 1 <= len(proofs) <= 2, "One proof per platform")
    for proof in proofs:
        check_proof(proof)
    platforms = {proof["platform"] for proof in proofs}
    require(len(platforms) == len(proofs), "Duplicate platform")
    digests = {proof[key] for proof in proofs for key in ("sha256", "tree")}
    require(len(digests) == 2 * len(proofs), "Each ZIP and extracted tree needs a distinct digest")
    require(len({(p["revision"], p["build"], p["terms"]) for p in proofs}) == 1,
            "Mixed source or terms")
    return platforms


def review(packet):
    require(set(packet) == {"draft", "proofs", "tag"} and type(packet["draft"]) is int
            and packet["draft"] > 0, "Expected a draft release ID, tag and proof list")
    proofs = packet["proofs"]
    platforms = check_proofs(proofs)
    first = proofs[0]
    revision, build_id = first["revision"], first["build"]
    canonical = f"playtest-{build_id}"
    extra = {canonical + "-" + target.lower() for target in platforms} if len(proofs) == 1 else set()
    require(packet["tag"] in {canonical, *extra}, "Wrong playtest tag")
    subprocess.run(["git", "merge-base", "--is-ancestor", revision, "HEAD"],
                   cwd=native.ROOT, check=True)
    farm = native.git("show", f"{revision}:Game/Yonderwood/Content/Tuning/farm.json")
    require(json.loads(farm)["build"] == build_id, "Build differs from the reviewed revision")
    terms = subprocess.check_output(["git", "show", f"{revision}:docs/{TERMS}"], cwd=native.ROOT)
    require(first["terms"] == hashlib.sha256(terms).hexdigest(), "Wrong playtest terms")
    notes = [f"Free playtest **{build_id}** at [{revision}](https://github.com/{REPO}/commit/{revision}).",
             "Download your game ZIP under Assets. Extract it completely and read PLAYTEST-TERMS.txt. "
             "Open Yonderwood.app or the top-level Yonderwood.exe. Leave system protections in place.",
             "WASD to walk, drag to look, E to interact, Esc to pause. Quitting resets the outing."]
    for proof in proofs:
        notes.append(f"### {proof['zip']}\n\nSHA-256 `{proof['sha256']}`"
                     + f"\n\nTested on {proof['system']}. Prerequisites and signing · "
                     + f"{proof['prerequisites']}. {proof['signing']}.\n\nLimitations · {proof['limitations']}")
    notes.append(terms.decode("utf-8").strip())
    payload = json.dumps(packet, separators=(",", ":"), sort_keys=True)
    result = dict(packet=payload, title=f"Yonderwood · {build_id}", notes="\n\n".join(notes))
    result["approval"] = hashlib.sha256(json.dumps(result, sort_keys=True).encode()).hexdigest()
    return result


def api(endpoint, data=None):
    command = ["gh", "api", f"repos/{REPO}/{endpoint}"]
    if data is not None:
        command.extend(["--method", "PATCH", "--input", "-"])
    return json.loads(subprocess.check_output(command, input=json.dumps(data).encode() if data else None))


def verify_original(tag, proof):
    original = api("releases/tags/" + tag)
    require(original["tag_name"] == tag and original["draft"] is False
            and original["prerelease"] is True and original["target_commitish"] == proof["revision"],
            "Expected the original published pre-release at the tested commit")
    assets = original["assets"]
    require(len(assets) == 1, "Expected exactly one original platform")
    asset = assets[0]
    other = "Win64" if proof["platform"] == "Mac" else "Mac"
    require(asset["name"] == filename(other, proof["build"]) and asset["state"] == "uploaded"
            and asset["size"] > 0 and re.fullmatch("sha256:[a-f0-9]{64}", asset["digest"] or "")
            and asset["digest"] != "sha256:" + proof["sha256"],
            "Expected the other platform with a distinct published ZIP")


def verify_draft(packet, release, draft):
    check_proofs(packet["proofs"])
    proof = packet["proofs"][0]
    require(release["id"] == packet["draft"] and release["draft"] is draft
            and release["prerelease"] is True and release["tag_name"] == packet["tag"]
            and release["target_commitish"] == proof["revision"], "Release identity or state changed")
    assets = release["assets"]
    require(len(assets) == len(packet["proofs"]) and all(a["state"] == "uploaded" for a in assets)
            and sorted((a["name"], a["digest"], a["size"]) for a in assets)
            == sorted((p["zip"], "sha256:" + p["sha256"], p["bytes"]) for p in packet["proofs"]),
            "Staged ZIPs differ from approved proofs")
    canonical = "playtest-" + proof["build"]
    if packet["tag"] != canonical:
        verify_original(canonical, proof)
    for tag in {packet["tag"], canonical}:
        ref = api("git/ref/tags/" + tag)
        require(ref["ref"] == "refs/tags/" + tag and ref["object"]["type"] == "commit"
                and ref["object"]["sha"] == proof["revision"], "Wrong lightweight tag")


def publish(packet):
    report = review(packet)
    require(os.environ.get("GITHUB_REPOSITORY") == REPO
            and os.environ.get("GITHUB_EVENT_NAME") == "workflow_dispatch"
            and os.environ.get("GITHUB_REF") == "refs/heads/main"
            and native.git("rev-parse", "HEAD") == os.environ.get("GITHUB_SHA")
            and os.environ.get("PLAYTEST_APPROVED_SHA256") == report["approval"],
            "Expected main dispatch with explicit approval for this exact packet")
    endpoint = f"releases/{packet['draft']}"
    verify_draft(packet, api(endpoint), True)
    api(endpoint, dict(name=report["title"], body=report["notes"], draft=False,
                       prerelease=True, make_latest="false"))
    release = api(endpoint)
    verify_draft(packet, release, False)
    require(release["body"].replace("\r\n", "\n") == report["notes"]
            and release["name"] == report["title"],
            "Check published notes manually")
    return {"published": release["html_url"]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action", required=True)
    commands.add_parser("plan")
    pack = commands.add_parser("package")
    pack.add_argument("target", choices=TARGETS)
    pack.add_argument("revision")
    pack.add_argument("build")
    pack.add_argument("output", type=Path)
    check = commands.add_parser("check")
    confirm = commands.add_parser("attest")
    for evidence in (check, confirm):
        evidence.add_argument("output", type=Path)
        evidence.add_argument("extracted", type=Path)
    for key in (*TEXT_FIELDS, "tested-sha256", "passed"):
        confirm.add_argument("--" + key, required=True)
    prepare = commands.add_parser("review")
    prepare.add_argument("draft", type=int)
    prepare.add_argument("tag")
    prepare.add_argument("proofs", type=Path, nargs="+")
    commands.add_parser("validate")
    commands.add_parser("publish")
    args = parser.parse_args()

    if args.action == "plan":
        return [plan(target) for target in TARGETS]
    if args.action == "package":
        return package(args.target, args.revision, args.build, args.output.resolve())
    if args.action in ("check", "attest"):
        args.output = args.output.resolve(strict=True)
        args.extracted = args.extracted.resolve(strict=True)
        if args.action == "attest":
            return attest(args)
        receipt = verify_extraction(args.output, args.extracted)
        write_new(args.output / "checked.json", receipt)
        return receipt
    if args.action == "review":
        return review(dict(draft=args.draft, tag=args.tag, proofs=[native.record(p) for p in args.proofs]))
    packet = json.loads(os.environ["PLAYTEST_PACKET"])
    return publish(packet) if args.action == "publish" else review(packet)


if __name__ == "__main__":
    try:
        result = main()
        if "packet" in result:
            print(result["notes"], "\n\nApproval SHA-256", result["approval"], "\nPacket\n", result["packet"])
        else:
            print(json.dumps(result, indent=2))
    except (OSError, ValueError, TypeError, KeyError, subprocess.SubprocessError) as error:
        sys.exit(f"Stopped · {error}")
