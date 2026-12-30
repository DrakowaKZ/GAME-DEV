"""Import the recorded Act I voice lines and fill the voice table DT_Act1Voice.

Run by the editor's Python after the project is built, like import_act1_audio.py:
    UnrealEditor-Cmd.exe <abs>/Ashin.uproject -run=pythonscript
        -script="<abs>/tools/import/import_act1_voice.py --source <folder with lines.csv and the wav files>"

--source may be replaced by the ASHIN_VOICE_SOURCE environment variable. No spaces in the script path.
The texts and recordings are not in the repository, which is public.
"""
import argparse
import os
import sys

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from voice_lines import VOICE_FOLDER, asset_name, table_csv  # noqa: E402

FOLDER = "/Game/Ashin/Audio"
TABLE = "DT_Act1Voice"


def parse_args():
    parser = argparse.ArgumentParser()
    source = os.environ.get("ASHIN_VOICE_SOURCE")
    parser.add_argument("--source", default=source, required=source is None)
    return parser.parse_args()


def import_wave(path, asset):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", VOICE_FOLDER)
    task.set_editor_property("destination_name", asset)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not isinstance(unreal.load_asset(f"{VOICE_FOLDER}/{asset}"), unreal.SoundWave):
        raise RuntimeError(f"{path} was not imported; see the import messages in the log")


def load_or_create_table():
    path = f"{FOLDER}/{TABLE}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    factory = unreal.DataTableFactory()
    factory.set_editor_property("struct", unreal.AshinVoiceLine.static_struct())
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(TABLE, FOLDER, unreal.DataTable, factory)


def main():
    source = parse_args().source
    wav_folder = os.path.join(source, "wav")
    if not os.path.isdir(wav_folder):  # the unpacked act1-voice.zip keeps them beside lines.csv
        wav_folder = source
    with open(os.path.join(source, "lines.csv"), encoding="utf-8-sig") as handle:
        sheet = handle.read()
    ids, rows = table_csv(sheet, [name for name in os.listdir(wav_folder) if name.endswith(".wav")])

    for line_id in ids:
        import_wave(os.path.join(wav_folder, line_id + ".wav"), asset_name(line_id))

    table = load_or_create_table()
    if not unreal.DataTableFunctionLibrary.fill_data_table_from_csv_string(table, rows):
        raise RuntimeError(f"{TABLE} was not filled; see the messages in the log")
    unreal.EditorAssetLibrary.save_directory(FOLDER, only_if_is_dirty=False)
    unreal.log(f"[Act1 voice] {len(ids)} lines in {TABLE}")


main()
