"""Read only: what is actually burning when the player arrives, and on whose circuit.

The research question is whether this building, in the state the player boots
into, is lit the way a closed store is lit. A closed store on emergency power
has its sales-floor luminaires OFF and its egress path lit at code minimum.
So: every light, its circuit tag, whether it is visible at boot, and its band.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if world is None:
    raise RuntimeError("NIGHT_CIRCUIT could not load map")

DECK_Z = 600.0

rows = []
for actor in unreal.get_editor_subsystem(
        unreal.EditorActorSubsystem).get_all_level_actors():
    if not isinstance(actor, (unreal.PointLight, unreal.SpotLight,
                              unreal.DirectionalLight, unreal.RectLight)):
        continue
    comp = actor.get_component_by_class(unreal.LightComponent)
    if comp is None:
        continue
    tags = [str(t) for t in actor.tags]
    circuit = "MAINS" if "LLK_Mains" in tags else (
        "EMERGENCY" if "LLK_Emergency" in tags else "NONE")
    rows.append({
        "label": actor.get_actor_label(),
        "cls": actor.get_class().get_name(),
        "z": actor.get_actor_location().z,
        "cd": comp.get_editor_property("intensity"),
        "hidden": actor.is_hidden_ed() or not comp.get_editor_property("visible"),
        "circuit": circuit,
    })

def lit(r):
    # at boot: mains are off, everything else that is visible burns
    return (not r["hidden"]) and r["circuit"] != "MAINS"

tot = len(rows)
unreal.log("NIGHT_CIRCUIT total_lights={}".format(tot))
for c in ("MAINS", "EMERGENCY", "NONE"):
    sub = [r for r in rows if r["circuit"] == c]
    unreal.log("NIGHT_CIRCUIT circuit={} count={} lit_at_boot={} cd_sum={:.0f}".format(
        c, len(sub), sum(1 for r in sub if lit(r)),
        sum(r["cd"] for r in sub if lit(r))))

burning = [r for r in rows if lit(r)]
unreal.log("NIGHT_CIRCUIT burning_at_boot={} cd_sum={:.0f}".format(
    len(burning), sum(r["cd"] for r in burning)))

deck = [r for r in burning if r["z"] >= DECK_Z]
ground = [r for r in burning if r["z"] < DECK_Z]
for name, sub in (("deck", deck), ("ground", ground)):
    if not sub:
        unreal.log("NIGHT_CIRCUIT band={} none".format(name))
        continue
    cds = sorted(r["cd"] for r in sub)
    unreal.log("NIGHT_CIRCUIT band={} count={} cd_min={:.1f} cd_med={:.1f} cd_max={:.1f} cd_sum={:.0f} untagged={}".format(
        name, len(sub), cds[0], cds[len(cds) // 2], cds[-1], sum(cds),
        sum(1 for r in sub if r["circuit"] == "NONE")))

# family rollup of everything burning
fams = {}
for r in burning:
    key = "".join("#" if ch.isdigit() else ch for ch in r["label"]).rstrip("#_")
    f = fams.setdefault(key, {"n": 0, "cd": 0.0, "circuit": r["circuit"], "z": 0.0})
    f["n"] += 1
    f["cd"] += r["cd"]
    f["z"] += r["z"]
for key in sorted(fams, key=lambda k: -fams[k]["cd"]):
    f = fams[key]
    unreal.log("NIGHT_CIRCUIT family={} n={} circuit={} cd_each={:.1f} cd_sum={:.0f} z_avg={:.0f}".format(
        key, f["n"], f["circuit"], f["cd"] / f["n"], f["cd"], f["z"] / f["n"]))

unreal.log("NIGHT_CIRCUIT DONE")
