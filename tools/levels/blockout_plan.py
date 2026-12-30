"""Turn one scene of act1_layout.json into boxes and gameplay actors. No Unreal here, so tests run anywhere."""
import math

DEPTH = 400          # Y size of walkable blocks, cm
FLOOR = 300          # solid ground reaches this far below the lowest surface
SLOPE_THICKNESS = 100
CAPSULE_HALF = 90    # Ashin is 176 cm tall; spawn points sit at capsule centre height
SPAWN_LIFT = 5       # keeps the capsule off the floor so that a teleport is never blocked
BARRIER_HEIGHT = 250  # above the 180 cm jump: only the staff opens the way
ARENA_HEIGHT = 400   # above the shelf, higher than a jump, so the hero cannot leap out of the fight
BACKDROP = 50000     # plain behind the level, so the view below the horizon is not black
WOLF_LEAD_IN = 200   # the route starts this far before the first stop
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


def main_path(scene, first, last):
    """Platform ids from first to last along the main links, or None when they do not connect."""
    paths = [[first]]
    seen = {first}
    while paths:
        path = paths.pop(0)
        if path[-1] == last:
            return path
        for link in scene["links"]:
            if link["a"] == path[-1] and link["role"] == "main" and link["b"] not in seen:
                seen.add(link["b"])
                paths.append(path + [link["b"]])
    return None


def wolf_route(scene, platforms):
    """Ground line and stops of the wolf. None when the scene has no signals or the stops are not connected."""
    marks = [p for p in scene["points"] if p["kind"] == "wolf" and "signal" in p]
    if not marks:
        return None
    path = main_path(scene, marks[0]["on"], marks[-1]["on"])
    if not path:
        return None

    first = platforms[path[0]]
    start = max(first["x0"], marks[0]["x"] - WOLF_LEAD_IN)
    end = marks[-1]["x"]
    line = []
    for name in path:
        platform = platforms[name]
        for x in (max(start, platform["x0"]), min(end, platform["x1"])):
            line.append((x, 0, surface(platform, x)))
    stops = []
    for mark in marks:
        z = surface(platforms[mark["on"]], mark["x"])
        stops.append({"at": (mark["x"], 0, z), "look": (mark["look_x"], 0, z + CAPSULE_HALF), "signal": mark["signal"]})
    return {"type": "wolf", "label": "BozGurd", "at": line[0], "line": line, "stops": stops}


def arena(fight, platforms):
    """Fight zone over its shelf only: the bypass underneath must not start the fight."""
    floor, safe = platforms[fight["on"]], platforms[fight["safe_on"]]
    safe_x = (safe["x0"] + safe["x1"]) / 2
    return {
        "type": "arena", "label": "Arena_" + fight["fact"].rsplit(".", 1)[1], "tag": fight["fact"], "enemy": fight["enemy"],
        "at": ((fight["x0"] + fight["x1"]) / 2, 0, floor["z"] + ARENA_HEIGHT / 2),
        "extent": ((fight["x1"] - fight["x0"]) / 2, DEPTH / 2, ARENA_HEIGHT / 2),
        "enemy_at": (fight["enemy_x"], 0, floor["z"] + CAPSULE_HALF),
        "safe_at": (safe_x, 0, surface(safe, safe_x) + CAPSULE_HALF + SPAWN_LIFT),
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
    boxes.append({"label": "Backdrop", "center": (scene["length"] / 2, -(DEPTH + BACKDROP) / 2, bottom - 50),
                  "size": (scene["length"] + BACKDROP, BACKDROP, 100), "pitch": 0.0})

    actors, skipped = [], []
    if not any(p["kind"] == "start" for p in scene["points"]):
        entry = min((p for p in scene["platforms"] if p["kind"] == "ground"), key=lambda p: p["x0"])
        x = entry["x0"] + 200
        actors.append({"type": "start", "label": "Start", "at": (x, 0, surface(entry, x) + CAPSULE_HALF + SPAWN_LIFT)})
    for fight in scene["combat"]:
        if "enemy" in fight:
            actors.append(arena(fight, platforms))
        else:
            skipped.append(f"fight at x={fight['x0']}")
    wolf = wolf_route(scene, platforms)
    if wolf:
        actors.append(wolf)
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
        elif not (point["kind"] == "enemy" or (point["kind"] == "wolf" and wolf)):
            skipped.append(f"{point['kind']} at x={x}")

    # Safety net below the whole scene, wider than the ground so that nobody falls past it.
    actors.append({"type": "fall_zone", "label": "FallZone", "at": (scene["length"] / 2, 0, bottom - 400),
                   "extent": (scene["length"] / 2 + 2000, 1000, 100)})
    return {"boxes": boxes, "actors": actors, "skipped": skipped}
