"""Check act1_layout.json: jumps, dead ends, headroom, arenas, checkpoints, scene joints.

Run: python tools/levels/check_layout.py [file]
Prints every fault and exits with code 1 if there is one. It works from calculated jump
sizes, so it says nothing about feel or pacing.
"""
import json, math, os, sys
if hasattr(sys.stdout, "reconfigure"): sys.stdout.reconfigure(encoding="utf-8")  # Windows consoles default to cp1252
HERE = os.path.dirname(os.path.abspath(__file__))
D = json.load(open(sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE,"act1_layout.json"), encoding="utf-8"))
M = D["metrics"]; bad = []; count = {}
def ck(group, ok, msg):
    count[group] = count.get(group, 0) + 1
    if not ok: bad.append(f"[{group}] {msg}")

def air(h, dz):
    """Время полёта от отрыва до высоты dz на спуске."""
    if dz > h: return 0
    g = 2*M["jump_hold"]/M["apex_time"]**2
    return math.sqrt(2*h/g) + math.sqrt(2*(h-dz)/(g*M["fall_factor"]))
def reach(v, h, dz): return v*air(h, dz)
def top(p, x):
    return p["z"] if p["x1"] == p["x0"] else p["z"] + (p["z1"]-p["z"])*(x-p["x0"])/(p["x1"]-p["x0"])

cps, total, prev_end = [], 0, None
for s in D["scenes"]:
    n = s["id"]; pl = {p["id"]: p for p in s["platforms"]}
    solid = [p for p in s["platforms"] if p["kind"] != "scenery"]
    hazard = {p["id"] for p in solid if p["kind"] == "hazard"}
    def under(x, below):
        c = [(top(p, x), p["id"]) for p in solid if p["x0"] <= x <= p["x1"] and top(p, x) < below-1 and p["kind"] != "plank"]
        return max(c)[1] if c else None
    graph = {p["id"]: set() for p in solid}
    for l in s["links"]:
        a, b, how = pl[l["a"]], pl[l["b"]], l["how"]; tag = f"{n} {a['id']}→{b['id']}"
        right = (b["x0"]+b["x1"]) >= (a["x0"]+a["x1"])
        # ближайшие края; перекрытие по X даёт нулевой разрыв
        gap = max(0, b["x0"]-a["x1"], a["x0"]-b["x1"])
        xa = min(max(b["x0"], a["x0"]), a["x1"]) if right else max(min(b["x1"], a["x1"]), a["x0"])
        xb = min(max(xa, b["x0"]), b["x1"]); rise = top(b, xb) - top(a, xa)
        if how == "impossible":
            ck("непроходимые разрывы", gap >= M["impossible"], f"{tag}: разрыв {gap} < {M['impossible']}")
            r = reach(M["run"], M["jump_hold"], rise) + M["coyote_assist"]*M["run"]
            ck("непроходимые разрывы", gap > r, f"{tag}: с помощью долетает {r:.0f} из {gap}")
            continue
        graph[a["id"]].add(b["id"])
        if how == "respawn": continue
        if how == "walk":
            slope = abs(b["z1"]-b["z"])/max(1, b["x1"]-b["x0"])
            ck("прыжки и подъёмы", gap == 0 and abs(rise) <= M["step_max"], f"{tag}: пешком не пройти, разрыв {gap}, перепад {rise:.0f}")
            ck("прыжки и подъёмы", math.degrees(math.atan(slope)) <= 35, f"{tag}: склон круче 35°")
        elif how == "drop":
            ck("прыжки и подъёмы", rise < 0 and gap <= 1, f"{tag}: это не спуск, разрыв {gap}, перепад {rise:.0f}")
        elif how == "climb":
            ck("прыжки и подъёмы", gap == 0 and M["climb"][0] <= rise <= M["climb"][1], f"{tag}: захват {rise:.0f}")
        else:
            v = M["run"] if how == "run_jump" else M["walk"]
            hmax = M["tap_max"] if how == "tap" else M["hold_max"]
            r = reach(v, M["jump_tap"] if how == "tap" else M["jump_hold"], rise)*M["margin"]
            ck("прыжки и подъёмы", rise <= hmax, f"{tag}: уступ {rise:.0f} > {hmax}")
            ck("прыжки и подъёмы", gap <= r, f"{tag}: разрыв {gap} > {r:.0f}")
            ck("прыжки и подъёмы", gap <= (330 if how == "run_jump" else 140) or rise < -50, f"{tag}: разрыв {gap} больше нормы движения")
            ck("обзор следующей опоры", gap+50 <= M["camera_ahead"], f"{tag}: опора вне кадра")
            if how == "run_jump":
                ck("прыжки и подъёмы", l.get("runway", a["x1"]-a["x0"]) >= M["runway"], f"{tag}: мало места для разбега")
            if l.get("needs_hold"):
                ck("прыжки и подъёмы", reach(v, M["jump_tap"], rise) < gap, f"{tag}: хватает короткого нажатия")
            if gap > 0:
                mid = (a["x1"]+b["x0"])/2 if right else (b["x1"]+a["x0"])/2
                f = under(mid, min(top(a, xa), top(b, xb))); ck("падения", f is not None, f"{tag}: под разрывом пусто")
                if f: graph[a["id"]].add(f)
    # тупики
    exit_ = [p["id"] for p in solid if p["x1"] == s["length"]][0]
    start = [p["id"] for p in solid if p["x0"] == 0][0]
    def walk(src):
        seen, st = {src}, [src]
        while st:
            for y in graph[st.pop()]:
                if y not in seen: seen.add(y); st.append(y)
        return seen
    for q in walk(start): ck("нет тупиков", exit_ in walk(q), f"{n}: из «{q}» нельзя дойти до выхода")
    for p in solid: ck("нет тупиков", p["id"] in walk(start), f"{n}: до «{p['id']}» нельзя добраться")
    for h in hazard: ck("падения", any(l["a"] == h and l["how"] == "respawn" for l in s["links"]), f"{n}: нет возврата из «{h}»")
    # высота прохода под плитами
    for q in s["platforms"]:
        if q["thickness"] is None: continue
        for p in solid:
            lo, hi = max(p["x0"], q["x0"]), min(p["x1"], q["x1"])
            if p is q or hi-lo < 1 or p["kind"] == "hazard" or q["kind"] == "plank": continue
            c = min(q["z"]-q["thickness"]-top(p, x) for x in (lo, hi))
            if q["z"] > max(top(p, lo), top(p, hi)): ck("высота прохода", c >= 200, f"{n}: под «{q['id']}» над «{p['id']}» {c:.0f}")
    # бой
    for z in s["combat"]:
        p = pl[z["on"]]
        ck("боевые зоны", p["x0"] <= z["x0"] and z["x1"] <= p["x1"], f"{z['id']}: зона выходит за опору")
        ck("боевые зоны", z["x0"] < z["enemy_x"] < z["x1"] and z["enemy_x"]-z["x0"] >= 500, f"{z['id']}: мало места до врага")
        ck("боевые зоны", z["x1"]-z["x0"] <= 1800, f"{z['id']}: не помещается в кадр")
        for q in s["platforms"]:
            if q["thickness"] and q["x0"] < z["x1"] and q["x1"] > z["x0"] and q["z"] > p["z"]:
                ck("боевые зоны", q["z"]-q["thickness"]-p["z"] >= M["jump_hold"]+M["hero_height"], f"{z['id']}: низкий потолок «{q['id']}»")
        if "niche" in z:
            run = max(0, z["enemy_x"]-z["niche"][1]-600); t = .3+.35+run/M["run"]+.25
            ck("боевые зоны", t <= 2.2, f"{z['id']}: из ниши до броска {t:.2f} с")
    # точки
    for q in s["points"]:
        p = pl[q["on"]]; ck("точки на опорах", p["x0"] <= q["x"] <= p["x1"], f"{n}: «{q['kind']} {q['x']}» мимо опоры")
        if q["kind"] == "cp":
            cps.append(q["id"])
            ck("контрольные точки", p["kind"] == "ground" and p["thickness"] is None, f"{q['id']}: ненадёжная опора")
            ck("контрольные точки", all(not z["x0"]-300 <= q["x"] <= z["x1"]+300 for z in s["combat"]), f"{q['id']}: рядом бой")
        if "view_x" in q: ck("точки на опорах", 0 < q["x"]-q["view_x"] <= M["camera_ahead"]+150, f"{n}: знак не виден с точки проверки")
    j = s.get("jump_mark")
    if j: ck("метка у дерева", M["jump_tap"]+10 < j["z"] <= M["jump_hold"]*.9, "высота метки"); ck("метка у дерева", j["takeoff_x0"]-1000 >= M["runway"], "мало разбега")
    for a, b in zip(s["group_route"], s["group_route"][1:]):
        l = [l for l in s["links"] if (l["a"], l["b"]) == (a, b)]; ck("путь семей", l and l[0]["how"] == "walk", f"{n}: {a}→{b} не пешком")
    for x in s.get("group_stops", []): ck("путь семей", all(not z["x0"] <= x <= z["x1"] for z in s["combat"]), f"{n}: остановка {x} в боевой зоне")
    if prev_end: ck("стык сцен", (s["origin_x"], s["origin_z"]+pl[start]["z"]) == prev_end, f"{n}: не стыкуется")
    prev_end = (s["origin_x"]+s["length"], s["origin_z"]+pl[exit_]["z1"]); total += s["length"]
ck("контрольные точки", cps == [f"act1.cp{i}" for i in range(1, 8)], f"порядок {cps}")
ck("боевые зоны", sum(len(s["combat"]) for s in D["scenes"]) == 4, "встреч не четыре")
ck("длительность", sum(s["spec_minutes"] for s in D["scenes"]) == 67, "сумма минут не 67")
for k, v in count.items(): print(f"{k}: {v}")
print(f"всего проверок {sum(count.values())}, нарушений {len(bad)}; длина {total/100:.0f} м, шагом {total/M['walk']/60:.1f} мин, бегом {total/M['run']/60:.1f} мин")
print("\n".join(bad)); sys.exit(bool(bad))
