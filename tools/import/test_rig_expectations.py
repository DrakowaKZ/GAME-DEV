"""Run: python -m unittest discover -s tools/import"""
import unittest

from rig_expectations import blender_to_unreal, compare_bones, expected_bones


class RigExpectationsTest(unittest.TestCase):
    def setUp(self):
        self.asset = {
            "bones": [
                {"name": "root", "head_blender_cm": [0, 0, 0]},
                {"name": "foot_l", "head_blender_cm": [10, 0, 8]},
                {"name": "ball_l", "head_blender_cm": [10, -12, 2]},
            ]
        }

    def test_character_faces_plus_x_with_left_on_minus_y(self):
        self.assertEqual(blender_to_unreal((0, -1, 0)), (1, 0, 0))
        self.assertEqual(blender_to_unreal((1, 0, 0)), (0, -1, 0))

    def test_matching_rig_has_no_problems(self):
        bones = expected_bones(self.asset)
        self.assertEqual(compare_bones(bones, dict(bones)), [])

    def test_wrong_scale_is_reported(self):
        bones = expected_bones(self.asset)
        scaled = {k: tuple(v * 100 for v in p) for k, p in bones.items()}
        self.assertIn("check scale and axes", compare_bones(bones, scaled)[0])

    def test_rig_facing_sideways_is_reported(self):
        bones = expected_bones(self.asset)
        turned = {k: (-p[1], p[0], p[2]) for k, p in bones.items()}
        self.assertIn("check scale and axes", compare_bones(bones, turned)[0])

    def test_extra_armature_root_is_reported(self):
        bones = expected_bones(self.asset)
        self.assertEqual(compare_bones(bones, {**bones, "Armature": (0, 0, 0)}), ["unexpected bones: Armature"])


if __name__ == "__main__":
    unittest.main()
