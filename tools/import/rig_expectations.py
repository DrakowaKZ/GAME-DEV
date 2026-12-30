"""What each rig must look like once imported, derived from skeleton_manifest.json.

No Unreal dependency, so this part is tested outside the editor.
"""
from __future__ import annotations

TOLERANCE_CM = 0.5


def blender_to_unreal(point):
    """Blender (faces -Y, left +X, right-handed) to Unreal (faces +X, left -Y)."""
    x, y, z = point
    return (-y, -x, z)


def expected_bones(asset):
    """{bone name: head position in cm, Unreal component space}."""
    return {b["name"]: blender_to_unreal(b["head_blender_cm"]) for b in asset["bones"]}


def compare_bones(expected, actual, tolerance=TOLERANCE_CM):
    """Return a list of problems; empty means every bone exists where it should."""
    problems = []
    missing = sorted(set(expected) - set(actual))
    extra = sorted(set(actual) - set(expected))
    if missing:
        problems.append("missing bones: " + ", ".join(missing))
    if extra:
        problems.append("unexpected bones: " + ", ".join(extra))
    worst_name, worst = None, 0.0
    for name in set(expected) & set(actual):
        distance = sum((a - b) ** 2 for a, b in zip(expected[name], actual[name])) ** 0.5
        if distance > worst:
            worst_name, worst = name, distance
    if worst > tolerance:
        problems.append(
            f"bone {worst_name} is {worst:.2f} cm away from the manifest "
            f"(expected {expected[worst_name]}, got {actual[worst_name]}); check scale and axes"
        )
    return problems
