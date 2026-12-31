"""Build the grey-box map of one Act I scene from act1_layout.json.

Run by the editor's Python after the C++ module is built:
    UnrealEditor-Cmd.exe <abs>/Ashin.uproject -run=pythonscript
        -script="<abs>/tools/levels/build_blockout.py --scene 1"

Everything it places carries the actor tag AshinBlockout. A second run replaces only those
actors, so anything added to the map by hand stays. Any problem makes the script fail.
"""
import argparse
import json
import os
import sys

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from blockout_plan import plan_scene  # noqa: E402

MAPS = "/Game/Ashin/Maps/Act1"
LAST_SCENE = 4  # built so far; the last one has no exit
PROPS = {"pickup": ("AshinPickup", "Wood"), "barrier": ("AshinRubbleBarrier", "Rubble"),
         "inspect": ("AshinInspectable", "Wood"), "shield": ("AshinPracticeShield", "Rubble")}
OWNED = "AshinBlockout"
WOLF_MESH = "/Game/Ashin/Characters/BozGurd/Imported/SK_BozGurd"
PAINT = "/Engine/BasicShapes/BasicShapeMaterial"
COLORS = {"Plain": (0.30, 0.34, 0.22), "Water": (0.02, 0.18, 0.42), "Wood": (0.10, 0.045, 0.015), "Cloth": (0.09, 0.05, 0.10), "Rubble": (0.12, 0.025, 0.015)}
CUBE = "/Engine/BasicShapes/Cube"  # 100 cm side, pivot in the centre


def find_tag(name):
    """The tag, invalid when no file in Config/Tags declares it."""
    tag = unreal.GameplayTag()
    tag.import_text(f'(TagName="{name}")')
    return tag


def gameplay_tag(name):
    tag = find_tag(name)
    if not unreal.GameplayTagLibrary.is_gameplay_tag_valid(tag):
        raise RuntimeError(f"unknown gameplay tag {name}; see Config/Tags")
    return tag


def paint(name):
    """Plain coloured material next to the maps. An existing one gets the current colour."""
    folder, asset = f"{MAPS}/Blockout", f"MI_Blockout{name}"
    path = f"{folder}/{asset}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.load_asset(path)
    else:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        material = tools.create_asset(asset, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    library = unreal.MaterialEditingLibrary
    library.set_material_instance_parent(material, unreal.load_asset(PAINT))
    library.set_material_instance_vector_parameter_value(material, "Color", unreal.LinearColor(*COLORS[name], 1.0))
    if not unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False):
        raise RuntimeError(f"could not save {path}")
    return material


def missing(item):
    """What this build lacks for the actor, a C++ class or a tag of another branch, or None."""
    needed = {"plank": ["AshinPlank", "AshinPlankSlot"], "trigger": ["AshinFactTrigger"], "exit": ["AshinLevelExit"],
              "inspect": ["AshinInspectable"], "shield": ["AshinPracticeShield"],
              "arena": ["AshinCombatArena", item.get("enemy")], "wolf": ["BozGurd", "BozGurdRoute"]}
    absent = [f"class {name}" for name in needed.get(item["type"], []) if not hasattr(unreal, name)]
    tags = [item["tag"]] if "tag" in item else item.get("needs", [])
    absent += [f"tag {name}" for name in tags if not unreal.GameplayTagLibrary.is_gameplay_tag_valid(find_tag(name))]
    return ", ".join(absent) or None


class Builder:
    def __init__(self):
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.cube = unreal.load_asset(CUBE)
        self.count = 0

    def spawn(self, cls, label, at, pitch=0.0, yaw=0.0):
        actor = self.actors.spawn_actor_from_class(cls, unreal.Vector(*at), unreal.Rotator(roll=0, pitch=pitch, yaw=yaw))
        if not actor:
            raise RuntimeError(f"could not place {label}")
        actor.set_actor_label(label)
        actor.set_editor_property("tags", [OWNED])
        self.count += 1
        return actor

    def set_cube(self, actor, size, color=None):
        mesh = actor.get_component_by_class(unreal.StaticMeshComponent)
        mesh.set_static_mesh(self.cube)
        if color:
            mesh.set_material(0, paint(color))
        actor.set_actor_scale3d(unreal.Vector(*(side / 100 for side in size)))

    def box(self, item):
        actor = self.spawn(unreal.StaticMeshActor, item["label"], item["center"], item["pitch"])
        self.set_cube(actor, item["size"], item.get("color"))
        if not item.get("solid", True):
            actor.get_component_by_class(unreal.StaticMeshComponent).set_collision_profile_name("NoCollision")
        if not item.get("shadow", True):
            actor.get_component_by_class(unreal.StaticMeshComponent).set_editor_property("cast_shadow", False)

    def gameplay(self, item):
        kind, at = item["type"], item["at"]
        if kind == "start":
            self.spawn(unreal.AshinSceneStart, item["label"], at).set_editor_property("scene", gameplay_tag(item["tag"]))
        elif kind == "checkpoint":
            actor = self.spawn(unreal.AshinCheckpoint, item["label"], at)
            actor.set_editor_property("checkpoint_id", gameplay_tag(item["tag"]))
            actor.set_editor_property("order", item["order"])
        elif kind in PROPS:
            cls, color = PROPS[kind]
            actor = self.spawn(getattr(unreal, cls), item["label"], at)
            self.set_cube(actor, item["size"], color)
            actor.set_editor_property("fact", gameplay_tag(item["tag"]))
        elif kind == "fall_zone":
            actor = self.spawn(unreal.AshinFallZone, item["label"], at)
            actor.get_component_by_class(unreal.BoxComponent).set_box_extent(unreal.Vector(*item["extent"]))
            if "return_at" in item:
                actor.set_editor_property("return_point", self.spawn(unreal.TargetPoint, item["label"] + "_Return", item["return_at"]))
        elif kind == "exit":
            actor = self.spawn(unreal.AshinLevelExit, item["label"], at)
            actor.get_component_by_class(unreal.BoxComponent).set_box_extent(unreal.Vector(*item["extent"]))
            actor.set_editor_property("next_map", item["map"])
            if item["needs"]:
                facts = unreal.GameplayTagContainer()
                facts.import_text("(GameplayTags=(" + ",".join(f'(TagName="{name}")' for name in item["needs"]) + "))")
                actor.set_editor_property("required_facts", facts)
        elif kind == "trigger":
            self.spawn(unreal.AshinFactTrigger, item["label"], at).set_editor_property("fact", gameplay_tag(item["tag"]))
        elif kind == "plank":
            plank = self.spawn(unreal.AshinPlank, item["label"], at)
            self.set_cube(plank, item["size"], "Wood")
            plank.set_editor_property("fact", gameplay_tag(item["tag"]))
            for place in item["slots"]:
                slot = self.spawn(unreal.AshinPlankSlot, place["label"], place["at"])
                slot.set_editor_property("plank", plank)
                slot.set_editor_property("plank_offset", unreal.Vector(*(p - s for p, s in zip(place["plank_at"], place["at"]))))
                if place["correct"]:
                    plank.set_editor_property("correct_slot", slot)
        elif kind == "arena":
            enemy = self.spawn(getattr(unreal, item["enemy"]), item["label"] + "_Enemy", item["enemy_at"])
            actor = self.spawn(unreal.AshinCombatArena, item["label"], at)
            actor.get_component_by_class(unreal.BoxComponent).set_box_extent(unreal.Vector(*item["extent"]))
            safe = [s - a for s, a in zip(item["safe_at"], at)]
            actor.get_component_by_class(unreal.ArrowComponent).set_editor_property("relative_location", unreal.Vector(*safe))
            actor.set_editor_property("enemy", enemy)
            actor.set_editor_property("encounter_tag", gameplay_tag(item["tag"]))
        elif kind == "wolf":
            self.wolf(item)
        else:
            raise RuntimeError(f"unknown actor type {kind}")

    def wolf(self, item):
        # The route actor stands at the origin, so its relative positions are scene positions.
        route = self.spawn(unreal.BozGurdRoute, item["label"] + "_Route", (0, 0, 0))
        spline = route.get_component_by_class(unreal.SplineComponent)
        spline.clear_spline_points(False)
        for point in item["line"]:
            spline.add_spline_point(unreal.Vector(*point), unreal.SplineCoordinateSpace.WORLD, False)
        for index in range(len(item["line"])):
            spline.set_spline_point_type(index, unreal.SplinePointType.LINEAR, False)
        spline.update_spline()
        stops = []
        for mark in item["stops"]:
            stop = unreal.BozGurdStop()
            stop.set_editor_property("location", unreal.Vector(*mark["at"]))
            stop.set_editor_property("look_at", unreal.Vector(*mark["look"]))
            stop.set_editor_property("signal", gameplay_tag(mark["signal"]))
            stops.append(stop)
        route.set_editor_property("stops", stops)

        wolf = self.spawn(unreal.BozGurd, item["label"], item["at"])
        wolf.set_editor_property("route", route)
        if unreal.EditorAssetLibrary.does_asset_exist(WOLF_MESH):
            wolf.get_component_by_class(unreal.SkeletalMeshComponent).set_skeletal_mesh_asset(unreal.load_asset(WOLF_MESH))
        else:
            unreal.log_warning(f"{WOLF_MESH} is not imported: the wolf will be invisible")

    def daylight(self):
        # The game camera looks along -Y, so the sun shines the same way and lights the faces it sees.
        sun = self.spawn(unreal.DirectionalLight, "Sun", (0, 0, 2000), pitch=-45, yaw=-60)
        light = sun.get_component_by_class(unreal.DirectionalLightComponent)
        light.set_mobility(unreal.ComponentMobility.MOVABLE)
        light.set_editor_property("atmosphere_sun_light", True)
        self.spawn(unreal.SkyAtmosphere, "Sky", (0, 0, 0))
        sky = self.spawn(unreal.SkyLight, "SkyLight", (0, 0, 2000)).get_component_by_class(unreal.SkyLightComponent)
        sky.set_mobility(unreal.ComponentMobility.MOVABLE)
        sky.set_editor_property("real_time_capture", True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--scene", type=int, default=1, choices=range(1, LAST_SCENE + 1))  # later scenes need actors that do not exist yet
    number = parser.parse_args().scene

    with open(os.path.join(HERE, "act1_layout.json"), encoding="utf-8") as handle:
        scenes = {s["id"]: s for s in json.load(handle)["scenes"]}
    scene = scenes[f"act1.scene{number:02d}"]
    next_map = f"{MAPS}/{scenes[f'act1.scene{number + 1:02d}']['map']}" if number < LAST_SCENE else None
    plan = plan_scene(scene, next_map)  # before touching the map, so that a bad layout does not leave it half built

    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    path = f"{MAPS}/{scene['map']}"
    opened = levels.load_level(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else levels.new_level(path)
    if not opened:
        raise RuntimeError(f"could not open or create {path}")

    builder = Builder()
    for actor in builder.actors.get_all_level_actors():
        if actor.actor_has_tag(OWNED):
            builder.actors.destroy_actor(actor)
    for item in plan["boxes"]:
        builder.box(item)
    for item in plan["actors"]:
        absent = missing(item)
        if absent:
            plan["skipped"].append(f"{item['label']} (no {absent})")
        else:
            builder.gameplay(item)
    builder.daylight()

    if not levels.save_current_level():
        raise RuntimeError(f"could not save {path}")
    unreal.log(f"[Act1 blockout] {path}: {builder.count} actors; not placed: {', '.join(plan['skipped']) or 'nothing'}")


main()
