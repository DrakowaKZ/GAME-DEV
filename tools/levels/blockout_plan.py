"""Turn one scene of act1_layout.json into boxes and gameplay actors. No Unreal here, so tests run anywhere."""
import math

DEPTH = 400          # Y size of walkable blocks, cm
FLOOR = 300          # solid ground reaches this far below the lowest surface
SLOPE_THICKNESS = 100
CAPSULE_HALF = 90    # Ashin is 176 cm tall; spawn points sit at capsule centre height
SPAWN_LIFT = 5       # keeps the capsule off the floor so that a teleport is never blocked
BARRIER_HEIGHT = 250  # above the 180 cm jump: only the staff opens the way
ARENA_HEIGHT = 400   # above the shelf, higher than a jump, so the hero cannot leap out of the fight
BACKDROP = 500000    # plain behind the level; 5 km, or a dark strip shows between its far edge and the horizon
EXIT_GAP = 150       # the exit stands this far before the end wall
EDGE_WIDTH = 1500    # end walls: wider than the camera sees past the hero, about 890 cm
EDGE_HEIGHT = 600    # above the ground at that end; the impassable height in the jump metrics
WOLF_LEAD_IN = 200   # the route starts this far before the first stop
WATER_DEPTH = 100    # above the river bed; the surface stays below every bank
SLOT_STEP = 80       # Ashin sets the plank from this far before its near end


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


def slope_filler(platform, bottom):
    """Solid columns under a slope, so that no empty wedge shows below it. They stay inside the slope's box."""
    if platform["z"] == platform["z1"] or platform["thickness"]:
        return []
    count = math.ceil(abs(platform["z1"] - platform["z"]) / (SLOPE_THICKNESS * 0.8))
    width = (platform["x1"] - platform["x0"]) / count
    columns = []
    for index in range(count):
        x0 = platform["x0"] + index * width
        top = min(surface(platform, x0), surface(platform, x0 + width)) - 5
        columns.append({"label": f"Fill_{platform['id']}_{index}", "center": (x0 + width / 2, 0, (top + bottom) / 2),
                        "size": (width, DEPTH, top - bottom), "pitch": 0.0})
    return columns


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
    safe_x = fight.get("safe_x", (safe["x0"] + safe["x1"]) / 2)
    return {
        "type": "arena", "label": "Arena_" + fight["fact"].rsplit(".", 1)[1], "tag": fight["fact"], "enemy": fight["enemy"],
        "at": ((fight["x0"] + fight["x1"]) / 2, 0, floor["z"] + ARENA_HEIGHT / 2),
        "extent": ((fight["x1"] - fight["x0"]) / 2, DEPTH / 2, ARENA_HEIGHT / 2),
        "enemy_at": (fight["enemy_x"], 0, floor["z"] + CAPSULE_HALF),
        "safe_at": (safe_x, 0, surface(safe, safe_x) + CAPSULE_HALF + SPAWN_LIFT),
    }


def plank(scene, platforms):
    """The movable bridge section and its slots, or None. The task point stands on the correct place."""
    places = [p for p in scene["platforms"] if p["kind"] == "plank"]
    if not places:
        return None
    home = next(p for p in scene["points"] if p["kind"] == "item" and "fact" not in p)
    task = next(p for p in scene["points"] if p["kind"] == "task" and p["on"] in {place["id"] for place in places})
    size = {(p["x1"] - p["x0"], DEPTH, p["thickness"]) for p in places}
    if len(size) != 1:
        raise ValueError(f"{scene['id']}: the plank must have the same size at every place")
    size = size.pop()
    return {
        "type": "plank", "label": "Plank", "tag": task["fact"], "size": size,
        "at": (home["x"], 0, surface(platforms[home["on"]], home["x"]) + size[2] / 2),
        "slots": [{"label": "Slot_" + p["id"], "at": (p["x0"] - SLOT_STEP, 0, p["z"] + CAPSULE_HALF),
                   "plank_at": platform_box(p, 0)["center"], "correct": p["id"] == task["on"]} for p in places],
    }


def water(scene, platforms, hazard):
    """Fall zone over the river bed that returns Ashin to the dry bank."""
    bank = platforms[next(link["b"] for link in scene["links"] if link["a"] == hazard["id"] and link["how"] == "respawn")]
    x = bank["x1"] - 200
    return {"type": "fall_zone", "label": "Water",
            "at": ((hazard["x0"] + hazard["x1"]) / 2, 0, hazard["z"] + WATER_DEPTH / 2),
            "extent": ((hazard["x1"] - hazard["x0"]) / 2, DEPTH / 2, WATER_DEPTH / 2),
            "return_at": (x, 0, surface(bank, x) + CAPSULE_HALF + SPAWN_LIFT)}


def plan_scene(scene, next_map=None):
    """Return {"boxes": [...], "actors": [...], "skipped": [...]} in scene coordinates."""
    platforms = {p["id"]: p for p in scene["platforms"]}
    lowest = min(min(p["z"], p["z1"]) for p in scene["platforms"])
    bottom = lowest - FLOOR
    boxes = [dict(platform_box(p, bottom), label=f"Block_{p['id']}") for p in scene["platforms"] if p["kind"] != "plank"]
    for p in scene["platforms"]:
        boxes += slope_filler(p, bottom)
    boxes.append({"label": "Backdrop", "center": (scene["length"] / 2, -(DEPTH + BACKDROP) / 2, bottom - 50),
                  "size": (scene["length"] + BACKDROP, BACKDROP, 100), "pitch": 0.0, "color": "Plain", "shadow": False})

    for p in scene["platforms"]:
        if p["kind"] == "hazard":
            # Only a picture: the fall zone of the same size does the work.
            boxes.append({"label": "WaterSurface", "center": ((p["x0"] + p["x1"]) / 2, 0, p["z"] + WATER_DEPTH / 2),
                          "size": (p["x1"] - p["x0"], DEPTH, WATER_DEPTH), "pitch": 0.0, "color": "Water", "solid": False})

    # Walls at both ends hide the void and stop Ashin from walking off the map.
    for label, x, side in (("Edge_left", 0, -1), ("Edge_right", scene["length"], 1)):
        ground = max(surface(p, x) for p in scene["platforms"] if p["kind"] == "ground" and p["x0"] <= x <= p["x1"])
        top = ground + EDGE_HEIGHT
        boxes.append({"label": label, "center": (x + side * EDGE_WIDTH / 2, 0, (top + bottom) / 2),
                      "size": (EDGE_WIDTH, DEPTH, top - bottom), "pitch": 0.0})

    actors, skipped = [], []
    if not any(p["kind"] == "start" for p in scene["points"]):
        entry = min((p for p in scene["platforms"] if p["kind"] == "ground"), key=lambda p: p["x0"])
        x = entry["x0"] + 200
        actors.append({"type": "start", "label": "Start", "at": (x, 0, surface(entry, x) + CAPSULE_HALF + SPAWN_LIFT),
                       "tag": scene["id"]})
    for fight in scene["combat"]:
        if "enemy" in fight:
            actors.append(arena(fight, platforms))
        else:
            skipped.append(f"fight at x={fight['x0']}")
    wolf = wolf_route(scene, platforms)
    if wolf:
        actors.append(wolf)
    section = plank(scene, platforms)
    if section:
        actors.append(section)
    actors += [water(scene, platforms, p) for p in scene["platforms"] if p["kind"] == "hazard"]

    for point in scene["points"]:
        x, z = point["x"], surface(platforms[point["on"]], point["x"])
        standing = z + CAPSULE_HALF + SPAWN_LIFT
        if point["kind"] == "start":
            actors.append({"type": "start", "label": "Start", "at": (x, 0, standing), "tag": scene["id"]})
        elif point["kind"] == "cp":
            order = int(point["id"].rsplit("cp", 1)[1])
            actors.append({"type": "checkpoint", "label": f"CP{order}", "at": (x, 0, standing), "tag": point["id"], "order": order})
        elif point.get("fact", "").startswith("act1.item."):
            actors.append({"type": "pickup", "label": "Item_" + point["fact"].rsplit(".", 1)[1], "at": (x, 0, z + 60),
                           "size": (10, 10, 120), "tag": point["fact"]})
        elif point.get("fact") == "act1.task.rubble_barrier":
            actors.append({"type": "barrier", "label": "RubbleBarrier", "at": (x, 0, z + BARRIER_HEIGHT / 2),
                           "size": (100, DEPTH, BARRIER_HEIGHT), "tag": point["fact"]})
        elif "facts" in point:
            # A track lies on the ground; illustrations stand next to each other.
            size = (120, 200, 12) if len(point["facts"]) == 1 else (60, 40, 110)
            for index, fact in enumerate(point["facts"]):
                offset = 200 * (index - (len(point["facts"]) - 1) / 2)
                actors.append({"type": "inspect", "label": "Look_" + fact.rsplit(".", 1)[1],
                               "at": (x + offset, 0, z + size[2] / 2), "size": size, "tag": fact})
        elif point.get("fact") == "act1.task.practice_shield":
            actors.append({"type": "shield", "label": "PracticeShield", "at": (x, 0, z + 90), "size": (20, 100, 140), "tag": point["fact"]})
        elif point["kind"] == "people":
            for index in range(3):
                boxes.append({"label": f"Person_{index}", "center": (x + 110 * (index - 1), -120, z + 85), "size": (50, 40, 170),
                              "pitch": 0.0, "color": "Cloth", "solid": False})
        elif point.get("fact", "").startswith("act1.ability."):
            actors.append({"type": "trigger", "label": "Learn_" + point["fact"].rsplit(".", 1)[1],
                           "at": (x, 0, z + ARENA_HEIGHT / 2), "tag": point["fact"]})
        elif section and (point["kind"] == "item" or point.get("fact") == section["tag"]):
            pass  # part of the plank
        elif not (point["kind"] == "enemy" or (point["kind"] == "wolf" and wolf)):
            skipped.append(f"{point['kind']} at x={x}")

    if next_map:
        x = scene["length"] - EXIT_GAP
        ground = max(surface(p, x) for p in scene["platforms"] if p["kind"] == "ground" and p["x0"] <= x <= p["x1"])
        actors.append({"type": "exit", "label": "Exit", "at": (x, 0, ground + EDGE_HEIGHT / 2),
                       "extent": (50, DEPTH / 2, EDGE_HEIGHT / 2), "map": next_map,
                       "needs": scene.get("exit_facts", [])})

    # Safety net below the whole scene, wider than the ground so that nobody falls past it.
    actors.append({"type": "fall_zone", "label": "FallZone", "at": (scene["length"] / 2, 0, bottom - 400),
                   "extent": (scene["length"] / 2 + 2000, 1000, 100)})
    return {"boxes": boxes, "actors": actors, "skipped": skipped}
