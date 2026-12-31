import csv
import io
import unittest

from voice_lines import table_csv

SHEET = 'id,scene,speaker,voice,text,duration_s\na_01,"I.04, I.06",Elder,V,"One, two",1.5\n'


class TableCsvTest(unittest.TestCase):
    def test_row_keeps_text_and_points_to_the_sound(self):
        ids, text = table_csv(SHEET, ["a_01.wav"])
        self.assertEqual(ids, ["a_01"])
        self.assertEqual(
            list(csv.reader(io.StringIO(text))),
            [
                ["---", "Speaker", "Text", "Sound"],
                ["a_01", "Elder", "One, two", "/Game/Ashin/Audio/Voice/SW_Voice_a_01.SW_Voice_a_01"],
            ],
        )

    def test_missing_and_extra_files_are_errors(self):
        for files in ([], ["a_01.wav", "b_01.wav"]):
            with self.assertRaises(ValueError):
                table_csv(SHEET, files)

    def test_repeated_id_is_an_error(self):
        with self.assertRaises(ValueError):
            table_csv(SHEET + "a_01,I.04,Elder,V,Again,1\n", ["a_01.wav"])


if __name__ == "__main__":
    unittest.main()
