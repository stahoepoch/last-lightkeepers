"""Bring the egress route lighting into the emergency band it was written for.

Chris, 2026-11-28, having played the map and read
`docs/FINDINGS-WHY-IT-FEELS-FAKE.md`:

> *"Dim the 41"*

`docs/FINDINGS-EMERGENCY-POWER-IS-THE-VIBE.md` specifies the emergency layer
at **1.0-3.0 cd** - "shapes, not contents". `Tools/repair_boswells_emergency_state.py`
put the egress route on the `LLK_Emergency` circuit, correctly, and left its
intensities alone, so 31 emitting fixtures sit at **19 to 34 cd**, six to
eleven times the band, carrying 69% of all the light in the building.

`docs/FEAR-AND-LIGHT.md` section 4 is the brief this answers, and it is not
about level: *"The fix is not more light. It is structure - pools with dark
between them."* The geometry is already pooled - 45 degree spots from z 485
make a ~400 cm pool every 800 cm - so the thing in the way is the intensity
filling those pools so hard that the bounce lifts the whole room.

## What this changes, and the authority for each number

| family | n | from | to | why that number |
| --- | --- | --- | --- | --- |
| `BSW_EGRESS_LOWER_MAIN` | 7 | 34.0 | **3.0** | top of the 1.0-3.0 band; this is the main travel path |
| `BSW_EGRESS_UPPER_LINK` | 4 | 34.0 | **3.0** | the between-floors link, same job |
| `BSW_EGRESS_LOWER_WING` | 5 | 34.0 | **2.2** | secondary wings, kept below the main path |
| `BSW_EGRESS_UPPER_WING` | 5 | 34.0 | **2.2** | same |
| `GALLERIA_NEAR_ROUTE_LIGHT_*` | 10 | 19.0 | **8.0** | `Tools/verify_galleria_near_concourse.py` asserts 8 |

**The Galleria number is a deliberate exception and the conflict is cited
rather than resolved.** 8 cd is above the 1.0-3.0 band, and it is also what
the near-concourse pass authored and what its own verifier has been asserting
while the map ran at 19. Restoring a verified value is a smaller invention
than picking a new one, and the mall is the space Chris says is already right.
If the near concourse still reads bright after this, 8 -> 2.8 is the follow-up
and it needs that verifier changed with it.

**Ten fixtures in the WING runs are already at 0.0 cd** - the runs alternate
live and dead. This tool does not touch them. A light that is counted and
emits nothing is its own defect and step 4 of the findings document, not this
pass.

## What this refuses to do

It asserts the exact "from" value on every light before changing it, so a map
that has drifted stops the tool instead of being quietly overwritten, and it
asserts `LLK_Emergency` on each one, so it can never touch a mains light or an
untagged one.

**It saves the map, which strips built navigation** - see
`docs/FINDINGS-THE-OPENING-HAS-NO-NAVMESH.md` X11. Navigation must be rebuilt
after this runs.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
EMERGENCY_TAG = "LLK_Emergency"

# prefix -> (expected current intensity, new intensity)
PLAN = (
    ("BSW_EGRESS_LOWER_MAIN", 34.0, 3.0),
    ("BSW_EGRESS_UPPER_LINK", 34.0, 3.0),
    ("BSW_EGRESS_LOWER_WING", 34.0, 2.2),
    ("BSW_EGRESS_UPPER_WING", 34.0, 2.2),
    ("GALLERIA_NEAR_ROUTE_LIGHT_", 19.0, 8.0),
)

BAND_MAX = 3.0


def require(condition, message):
    if not condition:
        raise RuntimeError("ROUTE_DIM " + message)


def say(message):
    unreal.log("ROUTE_DIM " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world is not None and world.get_name() == "LLK_Boswells_OpeningPass",
        "wrong map")

actors = unreal.get_editor_subsystem(
    unreal.EditorActorSubsystem).get_all_level_actors()

changed = 0
left_dead = 0
before_sum = 0.0
after_sum = 0.0

for prefix, expect, target in PLAN:
    hit = []
    for actor in actors:
        label = actor.get_actor_label()
        if not label.startswith(prefix):
            continue
        comp = actor.get_component_by_class(unreal.LightComponent)
        require(comp is not None, "no light component on " + label)
        hit.append((label, actor, comp))

    require(hit, "no lights matched " + prefix)

    live = 0
    for label, actor, comp in hit:
        tags = [str(t) for t in actor.tags]
        require(EMERGENCY_TAG in tags,
                "refusing to touch a light that is not on the emergency "
                "circuit: {} tags={}".format(label, ",".join(tags) or "none"))

        current = comp.get_editor_property("intensity")
        if current == 0.0:
            # an already-dead fixture in an alternating run; not this pass
            left_dead += 1
            continue
        require(abs(current - expect) < 0.01,
                "map has drifted: {} is {} cd, expected {} cd".format(
                    label, current, expect))

        comp.set_editor_property("intensity", target)
        after = comp.get_editor_property("intensity")
        require(abs(after - target) < 0.01,
                "intensity did not take on " + label)

        before_sum += current
        after_sum += after
        changed += 1
        live += 1

    say("family={} n={} live={} {} -> {} cd".format(
        prefix, len(hit), live, expect, target))

require(changed == 31, "expected 31 live route lights, changed {}".format(changed))

# Prove the end state by reading the map back, not by trusting the setters.
over_band = []
for actor in actors:
    label = actor.get_actor_label()
    if not any(label.startswith(p) for p, _, _ in PLAN):
        continue
    comp = actor.get_component_by_class(unreal.LightComponent)
    value = comp.get_editor_property("intensity")
    if value > BAND_MAX + 0.01:
        over_band.append((label, value))

require(all(label.startswith("GALLERIA_NEAR_ROUTE_LIGHT_")
            for label, _ in over_band),
        "a Boswell's egress light is still above the band: " + str(over_band))
require(len(over_band) == 10,
        "expected exactly the 10 Galleria lights above band, got {}".format(
            len(over_band)))

say("changed={} left_dead_at_zero={} candela {:.0f} -> {:.0f} ({:.0f}% cut)".format(
    changed, left_dead, before_sum, after_sum,
    100.0 * (before_sum - after_sum) / before_sum))
say("above_band_by_design={} (Galleria near concourse at 8 cd)".format(
    len(over_band)))

saved = unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)
require(bool(saved), "map did not save")
say("SAVED - navigation must be rebuilt, see FINDINGS-THE-OPENING-HAS-NO-NAVMESH X11")
say("DONE")
