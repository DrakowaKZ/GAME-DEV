"""Which file of the Act I sound pack becomes which asset and event. No Unreal imports, so it is testable."""
import re

TAKE = re.compile(r"^(?P<event>.+)_(?P<take>\d{2})\.wav$")


def plan_import(file_names, tag_by_event):
    """Return [(file, asset name, tag, is ambient loop)]. Raises ValueError if files and events do not match."""
    plan, seen = [], set()
    for name in sorted(file_names):
        match = TAKE.match(name)
        if not match or match["event"] not in tag_by_event:
            raise ValueError(f"no event for {name}")
        event = match["event"]
        seen.add(event)
        asset = "SW_" + event.removeprefix("SFX_") + "_" + match["take"]
        plan.append((name, asset, tag_by_event[event], event.startswith("AMB_")))
    missing = sorted(set(tag_by_event) - seen)
    if missing:
        raise ValueError("no files for " + ", ".join(missing))
    return plan
