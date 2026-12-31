import json
import os
import unittest

from sound_pack import plan_import

HERE = os.path.dirname(os.path.abspath(__file__))


def read(*parts):
    with open(os.path.join(HERE, *parts), encoding="utf-8") as handle:
        return handle.read()


class PlanImportTest(unittest.TestCase):
    def test_names_and_loops(self):
        plan = plan_import(
            ["SFX_Jump_02.wav", "AMB_Wind_01.wav"], {"SFX_Jump": "audio.jump", "AMB_Wind": "audio.wind"}
        )
        self.assertEqual(
            plan,
            [
                ("AMB_Wind_01.wav", "SW_AMB_Wind_01", "audio.wind", True),
                ("SFX_Jump_02.wav", "SW_Jump_02", "audio.jump", False),
            ],
        )

    def test_unusable_takes_are_left_out(self):
        plan = plan_import(["SFX_Staff_Swing_03.wav", "SFX_Staff_Swing_04.wav"], {"SFX_Staff_Swing": "audio.staff.swing"})
        self.assertEqual([item[0] for item in plan], ["SFX_Staff_Swing_04.wav"])

    def test_unknown_file_is_an_error(self):
        with self.assertRaises(ValueError):
            plan_import(["SFX_Other_01.wav"], {"SFX_Jump": "audio.jump"})

    def test_event_without_files_is_an_error(self):
        with self.assertRaises(ValueError):
            plan_import([], {"SFX_Jump": "audio.jump"})

    def test_audio_tags_are_declared(self):
        events = json.loads(read("act1_sound_events.json"))
        declared = read("..", "..", "Config", "Tags", "Act1Audio.ini")
        self.assertEqual(len(set(events.values())), len(events))
        for tag in events.values():
            if tag.startswith("audio."):
                self.assertIn(f'Tag="{tag}"', declared)


if __name__ == "__main__":
    unittest.main()
