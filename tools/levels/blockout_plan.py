"""Turn one scene of act1_layout.json into boxes and gameplay actors. No Unreal here, so tests run anywhere."""
import math

DEPTH = 400          # Y size of walkable blocks, cm
FLOOR = 300          # solid ground reaches this far below the lowest surface
SLOPE_THICKNESS = 100
CAPSULE_HALF = 90    # Ashin is 176 cm tall; spawn points sit at capsule centre height
SPAWN_LIFT = 5       # keeps the capsule off the floor so that a teleport is never blocked
BARRIER_HEIGHT = 250  # above the 180 cm jump: only the staff opens the way
NOT_BUILT = {"plank", "hazard"}  # scene I.03 needs its own actors


def surface(platform, x):
    """Height of the platform top at x."""
    share = (x - platform["x0"]) / (platform["x1"] - platform["x0"])
    return platform["z"] + (platform["z1"] - platform["z"]) * share


def platform_box(platform, bottom):
    """Box whose top face is the walkable surface: centre, size and pitch in degrees."""
    x0, x1, z0, z1 = (platform[key] for key in ("x0", "x1", "z", "z1"))
    if z0 == z1:
        height = platform["thickness"] or z0 - bottom
        return {"center": ((x0 + x1) / 2, 0, z0 - height / 2), "size": (x1 - x0, DEPTH, height), "pitch": 0.0}
    length, angle = math.hypot(x1 - x0, z1 - z0), math.atan2(z1 - z0, x1 - x0)
    height = platform["thickness"] or SLOPE_THICKNESS
    return {
        "center": ((x0 + x1) / 2 + math.sin(angle) * height / 2, 0, (z0 + z1) / 2 - math.cos(angle) * height / 2),
        "size": (length, DEPTH, height),
        "pitch": math.degrees(angle),
    }


def plan_scene(scene):
    """Return {"boxes": [...], "actors": [...], "skipped": [...]} in scene coordinates."""
    unsupported = [p["id"] for p in scene["platforms"] if p["kind"] in NOT_BUILT]
    if unsupported:
        raise ValueError(f"{scene['id']}: no actor yet for {', '.join(unsupported)}")

    platforms = {p["id"]: p for p in scene["platforms"]}
    lowest = min(min(p["z"], p["z1"]) for p in scene["platforms"])
    bottom = lowest - FLOOR
    boxes = [dict(platform_box(p, bottom), label=f"Block_{p['id']}") for p in scene["platforms"]]

    actors, skipped = [], []
    for point in scene["points"]:
        x, z = point["x"], surface(platforms[point["on"]], point["x"])
        standing = z + CAPSULE_HALF + SPAWN_LIFT
        if point["kind"] == "start":
            actors.append({"type": "start", "label": "Start", "at": (x, 0, standing)})
        elif point["kind"] == "cp":
            order = int(point["id"].rsplit("cp", 1)[1])
            actors.append({"type": "checkpoint", "label": f"CP{order}", "at": (x, 0, standing), "tag": point["id"], "order": order})
        elif point.get("fact", "").startswith("act1.item."):
            actors.append({"type": "pickup", "label": "Item_" + point["fact"].rsplit(".", 1)[1], "at": (x, 0, z + 60),
                           "size": (10, 10, 120), "tag": point["fact"]})
        elif point.get("fact") == "act1.task.rubble_barrier":
            actors.append({"type": "barrier", "label": "RubbleBarrier", "at": (x, 0, z + BARRIER_HEIGHT / 2),
                           "size": (100, DEPTH, BARRIER_HEIGHT), "tag": point["fact"]})
        else:
            skipped.append(f"{point['kind']} at x={x}")

    # Safety net below the whole scene, wider than the ground so that nobody falls past it.
    actors.append({"type": "fall_zone", "label": "FallZone", "at": (scene["length"] / 2, 0, bottom - 400),
                   "extent": (scene["length"] / 2 + 2000, 1000, 100)})
    return {"boxes": boxes, "actors": actors, "skipped": skipped}
