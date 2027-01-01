"""Archive and observation checks run without Unreal or a local release."""

import hashlib
import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import climate_proof as proof


def baseline():
    events = {name: dict(percent=p, cloud=1, precipitation=0, mist=0, wind=0.75)
              for name, p in zip(proof.EVENTS, (45, 30, 15, 10))}
    profile = dict(id="climate.valley", period_seconds=14400, transition_seconds=1200, events=events)
    bindings = dict(zip(("valley.farm", "valley.glenoran", "fixture.home", "fixture.neighbor"),
                        ("weather.valley", "weather.valley", "weather.home", "weather.neighbor")))
    return json.dumps(dict(schema=1, revision="valley-1", profiles=[profile],
                           regions=[dict(id=r, profile=profile["id"]) for r in sorted(set(bindings.values()))],
                           places=[dict(id=p, region=r) for p, r in bindings.items()])).encode()


def observation(data):
    rain = data != baseline()
    return dict(place="fixture.neighbor", region="weather.neighbor",
                revision="neighbor-1" if rain else "valley-1",
                file_sha1=hashlib.sha1(data).hexdigest(),
                profile="climate.rain" if rain else "climate.valley",
                period_seconds=14400, transition_seconds=1200,
                conditions=[[1, 0, 0, 0.75]] * 4,
                bins=[0, 0, 10000, 0] if rain else [4500, 3000, 1500, 1000])


def stub_walk(data):
    def validate(states, report):
        proof.check_observation(data, "fixture.neighbor", states["neighbor"]["climate"])
        report["checks"].append("neighbor")
    return SimpleNamespace(expected=["neighbor"], validate=validate, text=lambda: "shot neighbor")


class ClimateProof(unittest.TestCase):
    def test_changed_profile_retains_environment(self):
        source = baseline()
        variant = proof.rain_variant(source)
        proof.check_observation(variant, "fixture.neighbor", observation(variant))
        self.assertEqual(json.loads(source)["profiles"][0], json.loads(variant)["profiles"][0])
        with self.assertRaises(AssertionError):
            proof.check_observation(variant, "fixture.neighbor", observation(source))

    def test_mismatch_is_not_a_default(self):
        source = baseline()
        for change in (dict(fallback=True), dict(bins=[0]*4), dict(profile="climate.rain"),
                       dict(conditions=[[True, 0, 0, 0.75]] * 4), dict(region="weather.home"),
                       dict(file_sha1=""), dict(period_seconds=1), dict(transition_seconds=0)):
            with self.subTest(change=change), self.assertRaises(AssertionError):
                proof.check_observation(source, "fixture.neighbor", {**observation(source), **change})
        with self.assertRaises(AssertionError):
            proof.check_observation(source, "fixture.unknown", observation(source))

    def test_invalid_evidence(self):
        for data in (b'{"profile":1,"profile":2}', b'{"bad":'):
            with self.assertRaises((AssertionError, ValueError)):
                proof.decode(data)
        changed = json.loads(baseline())
        changed["places"][-1]["region"] = "weather.home"
        with self.assertRaises(AssertionError):
            proof.rain_variant(json.dumps(changed).encode())

    def test_pair_requires_the_authored_valley(self):
        for field in ("period_seconds", "percent"):
            catalog = json.loads(baseline())
            profile = catalog["profiles"][0]
            if field == "period_seconds":
                profile[field] = 7200
            else:
                profile["events"]["clear"][field] = 40
                profile["events"]["overcast"][field] = 35
            source = json.dumps(catalog).encode()
            with self.subTest(field=field), self.assertRaisesRegex(AssertionError, "valley defaults"):
                proof.rain_variant(source)

    def test_only_data_may_differ(self):
        base = ({"code": "a"}, {"seed": 1}, baseline())
        rain = proof.rain_variant(base[2])
        for other in (({"code": "b"}, base[1], rain), (base[0], {"seed": 2}, rain), base):
            with patch.object(proof, "verify_walk", side_effect=[base, other]), self.assertRaises(AssertionError):
                proof.verify(Path("a/walk"), Path("b/walk"))


class Packages(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name).resolve()
        self.staged = {}
        for mock in (patch.object(proof.build, "ROOT", self.root),
                     patch.dict(sys.modules, climate_walk=SimpleNamespace(climate_walk=stub_walk)),
                     patch.object(proof.subprocess, "run", side_effect=self.extract)):
            mock.start()
            self.addCleanup(mock.stop)
        self.first = self.package("one", baseline())
        self.second = self.package("two", proof.rain_variant(baseline()))

    def extract(self, args, **kwargs):
        _, pak, _, destination, *_ = args
        tuning = Path(destination) / "Yonderwood/Content/Tuning"
        tuning.mkdir(parents=True)
        for name, data in self.staged[pak.read_text()].items():
            (tuning / name).write_bytes(data)

    def package(self, name, source):
        folder = self.root / "Builds" / name / "Mac"
        app = folder / "Yonderwood.app"
        pak = app / "Contents/UE/Yonderwood/Content/Paks/Yonderwood-Mac.pak"
        pak.parent.mkdir(parents=True)
        pak.write_text(name)
        evidence = self.root / "Evidence" / name
        run = evidence / "climate_walk-1"
        run.mkdir(parents=True)
        tuning = {"farm.json": json.dumps(dict(build=name, seed=42)).encode(), "climates.json": source}
        self.staged[name] = tuning
        files = {str(proof.TUNING / f): hashlib.sha256(data).hexdigest() for f, data in tuning.items()}
        inputs = proof.digest(files)
        (evidence / "climate-inputs.json").write_text(json.dumps(files))
        (evidence / "build.json").write_text(json.dumps(dict(build_id=name, inputs=inputs)))
        stamp = dict(inputs=inputs, sha256=proof.fingerprint(folder))
        (evidence / "package.json").write_text(json.dumps(stamp))
        state = dict(build=name, map="Evening", climate=observation(source))
        (run / "neighbor.json").write_text(json.dumps(state))
        script = run / "walk.txt"
        script.write_text("shot neighbor\nwait 0.2\nexit\n")
        (run / "neighbor.png").write_bytes(source)
        frame = dict(file="neighbor.png", digest=hashlib.sha256(source).hexdigest())
        report = dict(build_id=name, result="pass", frames=[frame], script=str(script),
                      case=run.name, app=str(app), checks=["neighbor"])
        (run / "result.json").write_text(json.dumps(report))
        return run

    def test_replay_both(self):
        proof.verify(self.first, self.second)

    def test_wrong_staged_bytes(self):
        self.staged["two"]["climates.json"] = baseline()
        with self.assertRaisesRegex(AssertionError, "staged"):
            proof.verify_walk(self.second)

    def test_loose_file_cannot_replace_missing_entry(self):
        folder = self.root / "Builds/one/Mac"
        (folder / "climates.json").write_bytes(self.staged["one"].pop("climates.json"))
        with self.assertRaisesRegex(AssertionError, "Loose"):
            proof.extracted(folder)

    def test_missing_entry(self):
        del self.staged["one"]["climates.json"]
        with self.assertRaisesRegex(AssertionError, "Missing"):
            proof.verify_walk(self.first)

    def test_swapped_result_state_frame_or_manifest(self):
        for name in ("result.json", "neighbor.json", "neighbor.png", "../climate-inputs.json"):
            with self.subTest(name=name):
                path = self.first / name
                original = path.read_bytes()
                path.write_bytes((self.second / name).read_bytes())
                with self.assertRaises(AssertionError):
                    proof.verify_walk(self.first)
                path.write_bytes(original)

    def test_changed_package(self):
        (self.root / "Builds/one/Mac/change").write_bytes(b"changed")
        with self.assertRaisesRegex(AssertionError, "package changed"):
            proof.verify_walk(self.first)

    def test_duplicate_capture(self):
        path = self.first / "result.json"
        report = json.loads(path.read_bytes())
        report["frames"] *= 2
        path.write_text(json.dumps(report))
        with self.assertRaisesRegex(AssertionError, "duplicate"):
            proof.verify_walk(self.first)


if __name__ == "__main__":
    unittest.main()
