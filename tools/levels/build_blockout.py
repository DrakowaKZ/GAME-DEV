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
OWNED = "AshinBlockout"
CUBE = "/Engine/BasicShapes/Cube"  # 100 cm side, pivot in the centre


def gameplay_tag(name):
    tag = unreal.GameplayTag()
    tag.import_text(f'(TagName="{name}")')
    if not unreal.GameplayTagLibrary.is_gameplay_tag_valid(tag):
        raise RuntimeError(f"unknown gameplay tag {name}; see Config/Tags")
    return tag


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

    def set_cube(self, actor, size):
        actor.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(self.cube)
        actor.set_actor_scale3d(unreal.Vector(*(side / 100 for side in size)))

    def box(self, item):
        actor = self.spawn(unreal.StaticMeshActor, item["label"], item["center"], item["pitch"])
        self.set_cube(actor, item["size"])

    def gameplay(self, item):
        kind, at = item["type"], item["at"]
        if kind == "start":
            self.spawn(unreal.PlayerStart, item["label"], at)
        elif kind == "checkpoint":
            actor = self.spawn(unreal.AshinCheckpoint, item["label"], at)
            actor.set_editor_property("checkpoint_id", gameplay_tag(item["tag"]))
            actor.set_editor_property("order", item["order"])
        elif kind in ("pickup", "barrier"):
            cls = unreal.AshinPickup if kind == "pickup" else unreal.AshinRubbleBarrier
            actor = self.spawn(cls, item["label"], at)
            self.set_cube(actor, item["size"])
            actor.set_editor_property("fact", gameplay_tag(item["tag"]))
        elif kind == "fall_zone":
            actor = self.spawn(unreal.AshinFallZone, item["label"], at)
            actor.get_component_by_class(unreal.BoxComponent).set_box_extent(unreal.Vector(*item["extent"]))
        else:
            raise RuntimeError(f"unknown actor type {kind}")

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
    parser.add_argument("--scene", type=int, default=1, choices=range(1, 9))
    number = parser.parse_args().scene

    with open(os.path.join(HERE, "act1_layout.json"), encoding="utf-8") as handle:
        scene = next(s for s in json.load(handle)["scenes"] if s["id"] == f"act1.scene{number:02d}")
    plan = plan_scene(scene)  # before touching the map: an unsupported scene must not leave it half built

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
        builder.gameplay(item)
    builder.daylight()

    if not levels.save_current_level():
        raise RuntimeError(f"could not save {path}")
    unreal.log(f"[Act1 blockout] {path}: {builder.count} actors; not placed: {', '.join(plan['skipped']) or 'nothing'}")


main()
