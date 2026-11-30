"""Where the uncircuited lights are, and what the third floor is open to.

Two questions from Chris's walk on 2026-11-30:

  "it is exposed to the whole ceiling area then"
  "its still bright as all hell, and doesn't feel emergency at all"

The first is geometry: the office suite sits on a 202 m2 slab in the middle of
a roof plain that now runs the whole 87 x 54 m footprint, with 431 cm between
the new ceiling cap at z1056 and the roof underside at z1487. If the suite's
envelope does not close, coming up the stair puts the keeper in an attic the
size of the store.

The second is partly circuitry: 26 lights carry neither `LLK_Mains` nor
`LLK_Emergency`, eight of them at 18-29 cd, which is mains brightness. They
cannot be switched off by `ULLKPowerSubsystem::ApplyToLights`, because it only
iterates actors tagged `LLK_Mains`.

Read-only. Loads the map, saves nothing.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
TAG = "STRAY"

MAINS_TAG = "LLK_Mains"
EMERGENCY_TAG = "LLK_Emergency"

ROOF_UNDER = 1487.0
CEIL_Z1 = 1056.0
SLAB_Z1 = 1142.0
EYE = 124.0            # the keeper's eye above whatever floor he stands on


def say(message):
    unreal.log(TAG + " " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError("wrong map")
level = unreal.get_editor_subsystem(
    unreal.EditorActorSubsystem).get_all_level_actors()


def trace(start, end):
    """What a ray hits, as (distance, label), or (None, None)."""
    hit = unreal.SystemLibrary.line_trace_single(
        world, start, end, unreal.TraceTypeQuery.ECC_VISIBILITY,
        False, [], unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return None, None
    data = hit.to_tuple()
    actor = data[9]
    label = actor.get_actor_label() if actor else "?"
    return (data[4] - start).length(), label


# ------------------------------------------------- 1. the uncircuited lights

lights = [a for a in level if isinstance(a, unreal.Light)]
emergency = [a for a in lights if a.actor_has_tag(EMERGENCY_TAG)]
stray = [a for a in lights
         if not a.actor_has_tag(MAINS_TAG) and not a.actor_has_tag(EMERGENCY_TAG)]

say("--- lights on no circuit, with the nearest emergency light to each ---")
for actor in sorted(stray, key=lambda a: a.get_actor_label()):
    comp = actor.light_component
    intensity = float(comp.get_editor_property("intensity"))
    if intensity <= 0.01:
        continue
    here = actor.get_actor_location()
    best, best_d = None, 1e9
    for other in emergency:
        if float(other.light_component.get_editor_property("intensity")) <= 0.01:
            continue
        d = (other.get_actor_location() - here).length()
        if d < best_d:
            best, best_d = other, d
    say("STRAY %-44s %6.1f cd  at (%.0f %.0f %.0f)  nearest emergency: %s at %.0f cm"
        % (actor.get_actor_label(), intensity, here.x, here.y, here.z,
           best.get_actor_label() if best else "NONE",
           best_d if best else -1.0))

say("--- emergency lights brighter than the 3.0 cd band ---")
for actor in sorted(emergency, key=lambda a: a.get_actor_label()):
    intensity = float(actor.light_component.get_editor_property("intensity"))
    if intensity > 3.05:
        here = actor.get_actor_location()
        say("HOT %-48s %6.2f cd  at (%.0f %.0f %.0f)"
            % (actor.get_actor_label(), intensity, here.x, here.y, here.z))

# -------------------------------------------- 2. what the third floor is open to

say("--- standing in the office suite and the stairwell, what is in view ---")
# The suite's own floor is z1142. From eye height there, fire rays outward on
# the compass and report the first thing hit. A ray that reaches the store's
# edge is a ray that crossed the whole attic.
STANDS = {
    "stair head (y1560, in the collar)": (-4086.0, 1560.0),
    "landing mid (y1700)": (-4086.0, 1700.0),
    "corridor west end": (-4100.0, 1950.0),
    "corridor mid": (-2850.0, 1950.0),
    "corridor east end": (-1600.0, 1950.0),
    "office 2 centre": (-2850.0, 2225.0),
}
DIRS = {"+x east": (1, 0), "-x west": (-1, 0),
        "+y north": (0, 1), "-y south": (0, -1)}

for name, (sx, sy) in STANDS.items():
    down, floor_label = trace(unreal.Vector(sx, sy, SLAB_Z1 + 60.0),
                              unreal.Vector(sx, sy, CEIL_Z1 - 100.0))
    floor_z = (SLAB_Z1 + 60.0 - down) if down is not None else None
    up, roof_label = trace(unreal.Vector(sx, sy, SLAB_Z1 + 10.0),
                           unreal.Vector(sx, sy, ROOF_UNDER + 200.0))
    say("STAND %-34s floor %s (%s)  ceiling %s above (%s)"
        % (name,
           "%.0f" % floor_z if floor_z is not None else "NONE",
           floor_label, "%.0f" % up if up is not None else "OPEN SKY",
           roof_label))
    base = floor_z if floor_z is not None else SLAB_Z1
    for label, (dx, dy) in DIRS.items():
        start = unreal.Vector(sx, sy, base + EYE)
        end = unreal.Vector(sx + dx * 9000.0, sy + dy * 9000.0, base + EYE)
        d, what = trace(start, end)
        flag = ""
        if d is None:
            flag = "  <-- SEES 90 m OF NOTHING"
        elif d > 1200.0:
            flag = "  <-- SEES %.0f m" % (d / 100.0)
        say("   %-10s %s %s%s"
            % (label, "%7.0f cm" % d if d is not None else "   NO HIT",
               what if what else "", flag))

say("--- is the attic outside the suite walkable, and is it lit? ---")
# A keeper who can stand on the ceiling cap outside the suite is a keeper in a
# 87 x 54 m room. Sample the cap well away from the suite.
for sx, sy in ((-4000.0, 0.0), (-2000.0, -1500.0), (0.0, 0.0),
               (2000.0, 1500.0), (3800.0, -2200.0), (-2850.0, 1200.0)):
    down, what = trace(unreal.Vector(sx, sy, ROOF_UNDER - 20.0),
                       unreal.Vector(sx, sy, CEIL_Z1 - 200.0))
    standing = (ROOF_UNDER - 20.0 - down) if down is not None else None
    d, blocked = trace(
        unreal.Vector(sx, sy, (standing or CEIL_Z1) + EYE),
        unreal.Vector(-4086.0, 1950.0, SLAB_Z1 + EYE))
    say("CAP (%6.0f %6.0f) stand on %s (%s); line to the suite %s"
        % (sx, sy, "%.0f" % standing if standing is not None else "NOTHING",
           what, "BLOCKED by %s at %.0f cm" % (blocked, d)
           if d is not None else "CLEAR - the attic is one open room"))

say("--- the suite's own envelope: what families stand above z1056 ---")
fams = {}
for actor in level:
    centre, extent = actor.get_actor_bounds(False)
    if centre.z + extent.z <= CEIL_Z1 + 10.0:
        continue
    if centre.z - extent.z >= ROOF_UNDER:
        continue
    key = actor.get_actor_label().rstrip("0123456789_")
    entry = fams.setdefault(key, [1e9, -1e9, 1e9, -1e9, 1e9, -1e9, 0])
    entry[0] = min(entry[0], centre.x - extent.x)
    entry[1] = max(entry[1], centre.x + extent.x)
    entry[2] = min(entry[2], centre.y - extent.y)
    entry[3] = max(entry[3], centre.y + extent.y)
    entry[4] = min(entry[4], centre.z - extent.z)
    entry[5] = max(entry[5], centre.z + extent.z)
    entry[6] += 1
for key in sorted(fams):
    x0, x1, y0, y1, z0, z1, n = fams[key]
    say("ATTIC %-46s %3d  x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f"
        % (key, n, x0, x1, y0, y1, z0, z1))

say("DONE")
