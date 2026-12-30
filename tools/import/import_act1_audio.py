"""Import the Act I sound pack and fill the sound bank DA_Act1Sounds.

Run by the editor's Python after the project is built, like import_act1.py:
    UnrealEditor-Cmd.exe <abs>/Ashin.uproject -run=pythonscript
        -script="<abs>/tools/import/import_act1_audio.py --source <folder with the wav files>"

--source may be replaced by the ASHIN_AUDIO_SOURCE environment variable. No spaces in the script path.
"""
import argparse
import json
import os
import sys

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from sound_pack import plan_import  # noqa: E402

FOLDER = "/Game/Ashin/Audio"
BANK = "DA_Act1Sounds"


def parse_args():
    parser = argparse.ArgumentParser()
    source = os.environ.get("ASHIN_AUDIO_SOURCE")
    parser.add_argument("--source", default=source, required=source is None)
    return parser.parse_args()


def import_wave(path, asset, looping):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", f"{FOLDER}/SFX")
    task.set_editor_property("destination_name", asset)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave = unreal.load_asset(f"{FOLDER}/SFX/{asset}")
    if not isinstance(wave, unreal.SoundWave):
        raise RuntimeError(f"{path} was not imported; see the import messages in the log")
    wave.set_editor_property("looping", looping)
    return wave


def make_tag(name):
    tag = unreal.GameplayTag()
    tag.import_text(f'(TagName="{name}")')
    if not unreal.GameplayTagLibrary.is_gameplay_tag_valid(tag):
        raise RuntimeError(f"tag {name} is not declared in Config/Tags")
    return tag


def load_or_create_bank():
    path = f"{FOLDER}/{BANK}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.AshinSoundBank)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(BANK, FOLDER, unreal.AshinSoundBank, factory)


def main():
    source = parse_args().source
    with open(os.path.join(HERE, "act1_sound_events.json"), encoding="utf-8") as handle:
        events = json.load(handle)
    plan = plan_import([name for name in os.listdir(source) if name.endswith(".wav")], events)

    takes = {}
    for name, asset, tag, looping in plan:
        takes.setdefault(tag, []).append(import_wave(os.path.join(source, name), asset, looping))

    entries, skipped = [], []
    for tag, waves in takes.items():
        try:
            entry = unreal.AshinSoundEvent()
            entry.set_editor_property("event", make_tag(tag))
            entry.set_editor_property("takes", waves)
            entries.append(entry)
        except RuntimeError:
            # The wolf's tags live in Config/Tags/Companion.ini, which is merged separately.
            if tag.startswith("audio."):
                raise
            skipped.append(tag)
    bank = load_or_create_bank()
    bank.set_editor_property("events", entries)
    unreal.EditorAssetLibrary.save_directory(FOLDER, only_if_is_dirty=False)
    unreal.log(f"[Act1 audio] {len(plan)} files, {len(entries)} events in {BANK}")
    if skipped:
        unreal.log_warning(f"[Act1 audio] no such tags yet, run again after the merge: {', '.join(skipped)}")


main()
