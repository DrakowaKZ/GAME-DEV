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

from blockout_plan import BARRIER_HEIGHT, plan_scene, platform_box, slope_filler, surface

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
        self.assertEqual(kinds, ["barrier", "checkpoint", "fall_zone", "pickup", "start", "wolf"])

    def test_barrier_cannot_be_jumped_over(self):
        self.assertGreater(BARRIER_HEIGHT, LAYOUT["metrics"]["jump_hold"])

    def test_staff_comes_before_the_barrier_and_the_barrier_before_the_checkpoint(self):
        x = {a["type"]: a["at"][0] for a in self.plan["actors"]}
        self.assertLess(x["start"], x["pickup"])
        self.assertLess(x["pickup"], x["barrier"])
        self.assertLess(x["barrier"], x["checkpoint"])

    def test_plank_solves_the_crossing_only_at_the_shoal(self):
        plan = plan_scene(LAYOUT["scenes"][2])
        section = next(a for a in plan["actors"] if a["type"] == "plank")
        self.assertEqual([slot["label"] for slot in section["slots"] if slot["correct"]], ["Slot_plank_shoal"])
        self.assertEqual(len(section["slots"]), 2)
        self.assertFalse([b for b in plan["boxes"] if "plank" in b["label"]], "the plank must not also be a fixed block")

    def test_water_returns_to_the_dry_bank_and_does_not_touch_who_stands_on_a_support(self):
        zone = next(a for a in plan_scene(LAYOUT["scenes"][2])["actors"] if a["label"] == "Water")
        surface_z = zone["at"][2] + zone["extent"][2]
        self.assertLess(surface_z, min(platform(LAYOUT, 3, name)["z"] for name in ("shore", "middle", "far", "plank_shoal")))
        picture = next(b for b in plan_scene(LAYOUT["scenes"][2])["boxes"] if b["label"] == "WaterSurface")
        self.assertFalse(picture["solid"])
        self.assertEqual(picture["center"][2] + picture["size"][2] / 2, surface_z)
        self.assertLess(zone["return_at"][0], platform(LAYOUT, 3, "water")["x0"])

    def test_roll_is_learned_before_the_sentinel(self):
        actors = plan_scene(LAYOUT["scenes"][2])["actors"]
        learn = next(a for a in actors if a["type"] == "trigger")
        arena = next(a for a in actors if a["type"] == "arena")
        self.assertLess(learn["at"][0] + 50, arena["safe_at"][0])
        self.assertLess(arena["safe_at"][0] + 30, arena["at"][0] - arena["extent"][0])

    def test_fight_covers_its_shelf_but_neither_the_bypass_nor_the_safe_point(self):
        scene = LAYOUT["scenes"][1]
        arena = next(a for a in plan_scene(scene)["actors"] if a["type"] == "arena")
        (x, _, z), (half_x, _, half_z) = arena["at"], arena["extent"]
        shelf, low = platform(LAYOUT, 2, "shelf"), platform(LAYOUT, 2, "low")
        self.assertEqual((x - half_x, x + half_x), (shelf["x0"], shelf["x1"]))
        self.assertEqual(z - half_z, shelf["z"])
        self.assertLess(low["z"] + LAYOUT["metrics"]["hero_height"], z - half_z)
        self.assertLess(arena["safe_at"][0] + 30, x - half_x)  # 30 is the hero's capsule radius

    def test_wolf_walks_the_main_path_and_every_stop_lies_on_it(self):
        for scene in LAYOUT["scenes"][:4]:
            wolf = next(a for a in plan_scene(scene)["actors"] if a["type"] == "wolf")
            xs = [point[0] for point in wolf["line"]]
            self.assertEqual(xs, sorted(xs))
            self.assertGreater(xs[-1], xs[0])
            for stop in wolf["stops"]:
                x, _, z = stop["at"]
                self.assertTrue(any(a[0] <= x <= b[0] and a[2] == z == b[2] for a, b in zip(wolf["line"], wolf["line"][1:])), stop)

    def test_scene_without_its_own_start_begins_on_its_first_platform(self):
        start = next(a for a in plan_scene(LAYOUT["scenes"][1])["actors"] if a["type"] == "start")
        self.assertEqual((start["at"], start["tag"]), ((200, 0, 95), "act1.scene02"))

    def test_backdrop_starts_behind_the_walkable_blocks(self):
        box = next(b for b in self.plan["boxes"] if b["label"] == "Backdrop")
        self.assertEqual(box["center"][1] + box["size"][1] / 2, -200)

    def test_end_walls_close_the_map_and_cover_what_the_camera_sees_past_it(self):
        for scene in LAYOUT["scenes"][:4]:
            walls = {b["label"]: b for b in plan_scene(scene)["boxes"] if b["label"].startswith("Edge_")}
            left, right = walls["Edge_left"], walls["Edge_right"]
            self.assertEqual(left["center"][0] + left["size"][0] / 2, 0)
            self.assertEqual(right["center"][0] - right["size"][0] / 2, scene["length"])
            self.assertGreater(left["size"][0], LAYOUT["metrics"]["camera_ahead"])

    def test_exit_stands_after_everything_else_and_before_the_wall(self):
        for scene in LAYOUT["scenes"][:2]:
            exit_x = next(a for a in plan_scene(scene, "/Game/Next")["actors"] if a["type"] == "exit")["at"][0]
            self.assertGreater(exit_x - 50, max(p["x"] for p in scene["points"]) + 100)
            self.assertLess(exit_x + 50, scene["length"])
        self.assertFalse([a for a in self.plan["actors"] if a["type"] == "exit"])

    def test_filler_closes_the_slope_and_never_rises_above_it(self):
        rise = platform(LAYOUT, 2, "rise")
        columns = slope_filler(rise, -460)
        self.assertEqual((columns[0]["center"][0] - columns[0]["size"][0] / 2, columns[-1]["center"][0] + columns[-1]["size"][0] / 2),
                         (rise["x0"], rise["x1"]))
        for column in columns:
            (x, _, z), (width, _, height) = column["center"], column["size"]
            top, low, high = z + height / 2, surface(rise, x - width / 2), surface(rise, x + width / 2)
            self.assertLess(top, low)
            self.assertLess(high - top, 100, "a gap shows between the filler and the slope")

    def test_running_off_the_wolf_stone_does_not_reach_the_shelf(self):
        stone, shelf, metrics = platform(LAYOUT, 2, "wolf_stone"), platform(LAYOUT, 2, "shelf"), LAYOUT["metrics"]
        gravity = 2 * metrics["jump_hold"] / metrics["apex_time"] ** 2 * metrics["fall_factor"]
        fall = gravity / 2 * ((shelf["x0"] - stone["x1"]) / metrics["run"]) ** 2
        self.assertLess(stone["z"] - fall + metrics["step_max"], shelf["z"])

    def test_hearth_leads_on_only_after_both_tales(self):
        actors = plan_scene(LAYOUT["scenes"][3], "/Game/Next")["actors"]
        tales = {a["tag"] for a in actors if a["type"] == "inspect"}
        self.assertEqual(len(tales), 2)
        self.assertEqual(set(next(a for a in actors if a["type"] == "exit")["needs"]), tales)

    def test_shield_stands_in_a_throw_from_the_sling(self):
        x = {a["label"]: a["at"][0] for a in plan_scene(LAYOUT["scenes"][3])["actors"]}
        self.assertEqual(x["PracticeShield"] - x["Item_sling"], 500)

    def test_every_tag_used_is_declared(self):
        declared = set()
        folder = os.path.join(ROOT, "Config", "Tags")
        for name in os.listdir(folder):
            with open(os.path.join(folder, name), encoding="utf-8") as handle:
                declared |= set(re.findall(r'Tag="([^"]+)"', handle.read()))
        plans = [plan_scene(scene) for scene in LAYOUT["scenes"][:4]]
        used = {a["tag"] for plan in plans for a in plan["actors"] if "tag" in a}
        # Journal cards are declared by the interface branch; the builder skips them until it is merged.
        self.assertEqual({tag for tag in used - declared if not tag.startswith("act1.card.")}, set())


if __name__ == "__main__":
    unittest.main()
