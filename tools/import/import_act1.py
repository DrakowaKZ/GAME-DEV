"""Import the 13 Act I rigs as skeletal meshes and check them against the manifest.

Run by the editor's Python, see docs/architecture/project-structure.md:
    UnrealEditor-Cmd.exe <abs>/Ashin.uproject -run=pythonscript
        -script="<abs>/tools/import/import_act1.py --source <folder with skeleton_manifest.json>"

The script path must not contain spaces: Unreal splits the -script value on them.
--source may be replaced by the ASHIN_ART_SOURCE environment variable.

Options: --only 01,02   import some characters
         --reimport     replace meshes that are already in the project
Report: Saved/ImportReports/act1.json. Any problem makes the script fail.
"""
import argparse
import json
import os
import sys

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from rig_expectations import compare_bones, expected_bones  # noqa: E402

CONTENT_ROOT = "/Game/Ashin/Characters"


def parse_args():
    parser = argparse.ArgumentParser()
    source = os.environ.get("ASHIN_ART_SOURCE")
    parser.add_argument("--source", default=source, required=source is None)
    parser.add_argument("--only", default="")
    parser.add_argument("--reimport", action="store_true")
    return parser.parse_args()


def import_options(existing_skeleton):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("automated_import_should_detect_type", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("import_materials", True)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("create_physics_asset", False)
    ui.set_editor_property("skeleton", existing_skeleton)
    data = ui.get_editor_property("skeletal_mesh_import_data")
    data.set_editor_property("convert_scene", True)
    # The files face -X in FBX space; with this flag they face +X in Unreal.
    data.set_editor_property("force_front_x_axis", True)
    data.set_editor_property("convert_scene_unit", True)
    data.set_editor_property("import_uniform_scale", 1.0)
    return ui


def import_mesh(fbx, folder, name, reimport):
    assets = unreal.EditorAssetLibrary
    mesh_path = f"{folder}/SK_{name}"
    skeleton_path = f"{folder}/SKEL_{name}"
    if assets.does_asset_exist(mesh_path) and not reimport:
        return unreal.load_asset(mesh_path), "already imported"

    skeleton = unreal.load_asset(skeleton_path) if assets.does_asset_exist(skeleton_path) else None
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", f"SK_{name}")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    task.set_editor_property("options", import_options(skeleton))
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    mesh = unreal.load_asset(mesh_path)
    if not isinstance(mesh, unreal.SkeletalMesh):
        raise RuntimeError(f"no skeletal mesh at {mesh_path}; see the import messages in the log")
    if skeleton is None:
        created = mesh.get_editor_property("skeleton").get_path_name().split(".")[0]
        if created != skeleton_path and not assets.rename_asset(created, skeleton_path):
            raise RuntimeError(f"could not rename {created} to {skeleton_path}")
    assets.save_directory(folder, only_if_is_dirty=False)
    return mesh, "imported"


def bone_positions(mesh):
    poses = unreal.AnimPoseExtensions
    pose = poses.get_reference_pose(mesh.get_editor_property("skeleton"))
    result = {}
    for bone in poses.get_bone_names(pose):
        location = poses.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD).translation
        result[str(bone)] = (location.x, location.y, location.z)
    return result


def main():
    args = parse_args()
    with open(os.path.join(args.source, "skeleton_manifest.json"), encoding="utf-8") as handle:
        rigs = json.load(handle)["assets"]
    with open(os.path.join(HERE, "act1_asset_names.json"), encoding="utf-8") as handle:
        names = json.load(handle)
    only = {part.strip() for part in args.only.split(",") if part.strip()}
    unknown = only - {rig["id"] for rig in rigs}
    if unknown:
        raise RuntimeError("no such character: " + ", ".join(sorted(unknown)))

    # Since UE 5.5 Interchange handles FBX and is known to ignore some FbxImportUI options.
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX false")

    report = {"engine": unreal.SystemLibrary.get_engine_version(), "characters": []}
    for rig in rigs:
        if only and rig["id"] not in only:
            continue
        name = names[rig["id"]]
        entry = {"id": rig["id"], "name": name, "status": "", "problems": []}
        try:
            mesh, entry["status"] = import_mesh(
                os.path.join(args.source, rig["fbx"]), f"{CONTENT_ROOT}/{name}/Imported", name, args.reimport
            )
            entry["problems"] = compare_bones(expected_bones(rig), bone_positions(mesh))
        except Exception as error:  # keep going: one bad rig must not hide the other results
            entry["status"] = "failed"
            entry["problems"].append(f"{type(error).__name__}: {error}")
        report["characters"].append(entry)
        log = unreal.log_error if entry["problems"] else unreal.log
        log(f"[Act1 import] {rig['id']} {name}: {entry['status']}; {entry['problems'] or 'matches the manifest'}")

    folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "ImportReports")
    os.makedirs(folder, exist_ok=True)
    path = os.path.join(folder, "act1.json")
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(report, handle, ensure_ascii=False, indent=2)
    failed = [c["name"] for c in report["characters"] if c["problems"]]
    if failed:
        raise RuntimeError(f"problems with {', '.join(failed)}; report: {path}")
    unreal.log(f"[Act1 import] {len(report['characters'])} characters match the manifest; report: {path}")


main()
