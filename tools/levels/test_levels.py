"""Run: python -m unittest discover -s tools/levels"""
import copy
import json
import math
import os
import re
import subprocess
import sys
import tempfile
import unittest

from blockout_plan import BARRIER_HEIGHT, plan_scene, platform_box

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
with open(os.path.join(HERE, "act1_layout.json"), encoding="utf-8") as handle:
    LAYOUT = json.load(handle)


def platform(layout, scene, name):
    return next(p for p in layout["scenes"][scene - 1]["platforms"] if p["id"] == name)


def top_corners(box):
    """World positions of the two top edges of a box, seen from the side."""
    (cx, _, cz), (length, _, height), angle = box["center"], box["size"], math.radians(box["pitch"])
    result = []
    for x in (-length / 2, length / 2):
        z = height / 2
        result.append((cx + x * math.cos(angle) - z * math.sin(angle), cz + x * math.sin(angle) + z * math.cos(angle)))
    return result


class CheckLayoutTest(unittest.TestCase):
    def check(self, layout):
        with tempfile.TemporaryDirectory() as folder:
            path = os.path.join(folder, "layout.json")
            with open(path, "w", encoding="utf-8") as handle:
                json.dump(layout, handle)
            env = dict(os.environ, PYTHONIOENCODING="utf-8")
            return subprocess.run([sys.executable, os.path.join(HERE, "check_layout.py"), path],
                                  capture_output=True, encoding="utf-8", env=env)

    def broken(self, change):
        layout = copy.deepcopy(LAYOUT)
        change(layout)
        result = self.check(layout)
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertEqual(result.stderr, "")

    def test_committed_layout_has_no_faults(self):
        result = self.check(LAYOUT)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_river_that_can_be_jumped_without_plank_is_a_fault(self):
        self.broken(lambda d: platform(d, 3, "middle").update(x0=3800))

    def test_pit_without_way_out_is_a_fault(self):
        def change(d):
            d["scenes"][4]["links"] = [link for link in d["scenes"][4]["links"] if link["a"] != "gully"]
        self.broken(change)

    def test_ledge_above_jump_height_is_a_fault(self):
        self.broken(lambda d: platform(d, 2, "boulder").update(z=170, z1=170))


class BlockoutPlanTest(unittest.TestCase):
    def setUp(self):
        self.scene = LAYOUT["scenes"][0]
        self.plan = plan_scene(self.scene)

    def test_every_box_top_matches_the_layout_surface(self):
        for scene in LAYOUT["scenes"]:
            for p in scene["platforms"]:
                left, right = top_corners(platform_box(p, -2000))
                for got, want in zip(left + right, (p["x0"], p["z"], p["x1"], p["z1"])):
                    self.assertAlmostEqual(got, want, places=6, msg=f"{scene['id']} {p['id']}")

    def test_first_scene_has_its_gameplay_actors(self):
        kinds = sorted(a["type"] for a in self.plan["actors"])
        self.assertEqual(kinds, ["barrier", "checkpoint", "fall_zone", "pickup", "start"])

    def test_barrier_cannot_be_jumped_over(self):
        self.assertGreater(BARRIER_HEIGHT, LAYOUT["metrics"]["jump_hold"])

    def test_staff_comes_before_the_barrier_and_the_barrier_before_the_checkpoint(self):
        x = {a["type"]: a["at"][0] for a in self.plan["actors"]}
        self.assertLess(x["start"], x["pickup"])
        self.assertLess(x["pickup"], x["barrier"])
        self.assertLess(x["barrier"], x["checkpoint"])

    def test_scene_with_river_is_refused_until_its_actors_exist(self):
        with self.assertRaises(ValueError):
            plan_scene(LAYOUT["scenes"][2])

    def test_every_tag_used_is_declared(self):
        declared = set()
        folder = os.path.join(ROOT, "Config", "Tags")
        for name in os.listdir(folder):
            with open(os.path.join(folder, name), encoding="utf-8") as handle:
                declared |= set(re.findall(r'Tag="([^"]+)"', handle.read()))
        used = {a["tag"] for a in self.plan["actors"] if "tag" in a}
        self.assertEqual(used - declared, set())


if __name__ == "__main__":
    unittest.main()
