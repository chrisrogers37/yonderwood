"""Guard the scenery pilot and module surface independently of unity builds."""
import re
import unittest

from build_boundaries import MODULE, graph, reach


def code(name):
    source = (MODULE / name).read_text(encoding="utf-8")
    return re.sub(r"//[^\n]*|/\*.*?\*/", "", source, flags=re.S)


class BuildBoundaries(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.edges = graph(MODULE)

    def test_pilot_is_independent_of_the_player(self):
        self.assertIn("Wayfinding.h", self.edges["Wayfinding.cpp"])
        for name in ("Wayfinding.cpp", "Wayfinding.h"):
            with self.subTest(name=name):
                self.assertNotIn("Evening.h", reach(self.edges, name))
                self.assertNotRegex(code(name), r"\bAWalker\b")

    def test_reach_follows_indirect_includes_and_stops_at_cycles(self):
        edges = {"sign.cpp": {"wood.h"}, "wood.h": {"clay.h"}, "clay.h": {"wood.h", "Evening.h"}}
        self.assertEqual(reach(edges, "wood.h"), {"clay.h", "Evening.h"})
        self.assertIn("Evening.h", reach(edges, "sign.cpp"))

    def test_json_definitions_stay_out_of_shared_headers(self):
        for name in ("Evening.h", "Valley.h", "Life.h", "Wayfinding.h"):
            with self.subTest(name=name):
                self.assertIn(name, self.edges)
                leaks = {dep for dep in reach(self.edges, name)
                         if dep.startswith(("Dom/Json", "Serialization/Json"))}
                self.assertFalse(leaks, leaks)

    def test_module_visibility(self):
        rules = code("Yonderwood.Build.cs")

        def dependencies(access):
            statements = re.findall(access + r"DependencyModuleNames\s*\.\s*Add(?:Range)?\s*\((.*?)\)\s*;",
                                    rules, flags=re.S)
            return set(re.findall(r'"(\w+)"', " ".join(statements)))

        public, private = dependencies("Public"), dependencies("Private")
        self.assertLessEqual({"Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent"}, public)
        self.assertLessEqual({"ApplicationCore", "Json", "SlateCore", "Slate", "AudioMixer"}, private)
        self.assertFalse(public & private, public & private)

    def test_generation_order(self):
        calls = re.findall(r"\b(MarketBreeze|BuildWayfinding|PreparePotter)\s*\(", code("FirstWalk.cpp"))
        self.assertEqual(calls, ["MarketBreeze", "BuildWayfinding", "PreparePotter"])
        setup = re.sub(r"\s+", "", code("FirstWalk.cpp"))
        self.assertIn("BuildWayfinding(Map,Land,Grain);", setup)

    def test_seeded_posts_and_blockers(self):
        # Check the construction inputs here. The terrain determines the final Z.
        source = re.sub(r"\s+", "", code("Wayfinding.cpp"))
        self.assertEqual(re.findall(r"FRandomStream\w+[({]([^)}]+)[)}]", source), ["Map.Seed+756"])
        self.assertEqual(re.findall(r"PailFinial\(\w+,Valley::At\(\{(-?\d+),(-?\d+)\},(\d+)\)\)", source),
                         [("-13880", "-74", "342")])
        posts = re.findall(r"(\w+)\(\w+,Post\(\{(-?\d+),(-?\d+)\},(\d+)\)\)", source)
        self.assertEqual(posts, [("LandingBoard", "-13312", "772", "139"),
                                 ("MooringLine", "-14304", "2335", "123")])
        self.assertEqual(source.count("Post("), len(posts))
        self.assertEqual(re.findall(r"\.Mount\(([^;]*)\);", source), ["Land->GetOwner(),Grain,Land"])
        self.assertEqual(re.findall(r"\.Block\(([^;]*)\);", source), ["Site,44,44"])


if __name__ == "__main__":
    unittest.main()
