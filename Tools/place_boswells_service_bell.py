"""Put one customer service bell where it can actually reach a machine.

Chris, 2026-11-29:

> *"u have to press a customer service button to lure a robot to you away from
> its post."*

`ALLKServiceButton` makes a 40-stud noise for 3 s and `LLKSweeperBrain` already
walks to a heard noise rather than to the player. So the actor is enough - but
a bell nobody can hear is another finished system over an absent thing, which
is the failure this project keeps paying for, and the opening map makes it very
easy to commit: **the Sweeper's entire patrol is three points on the mezzanine**
(`BSW_KIDS_PATROL_1..3`, all at z 750), so a bell screwed to a counter on the
ground floor would be decoration.

**So this pass refuses to place a bell it cannot prove is audible.** It finds
counter-height authored geometry near the patrol route, picks the nearest, puts
the bell on it, and then measures the distance from the bell to the closest
point on the route - legs included, not just the three vertices. If that is
further than the bell carries, it raises rather than saving.

    Tools/run_editor_python.ps1 -Script <abs path> -AllowUnsafeMapSave
    Tools/build_navigation.ps1          # X11: every map save strips nav
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
LABEL = "BSW_OPENING_SERVICE_BELL"
PATROL_TAG = "LLK.Patrol"

STUDS_TO_CM = 28.0
CALL_NOISE_STUDS = 40.0          # LLKServiceCall::CallNoiseStuds
CALL_REACH_CM = CALL_NOISE_STUDS * STUDS_TO_CM

# A bell sits on a counter. Candidates are drawn solids whose top is in the
# band a counter top occupies, measured against the arrival checkouts, which
# span z 0 to 102.
COUNTER_TOP_MIN = 70.0
COUNTER_TOP_MAX = 115.0

# Counter-height relative to whatever floor the thing stands on, so the
# mezzanine's own counters (floor at 650) qualify too.
FLOORS = (0.0, 650.0)
FLOOR_TOLERANCE = 40.0

# **The rule is "as far away as it can still be heard", not "nearest".**
# The first run of this picked nearest and put the bell 151 cm from the patrol
# route - audible, and completely pointless, because luring a machine a metre
# and a half is not a puzzle. A lure wants the longest walk it can buy, with
# margin so that a route edited later does not silently take it out of range.
SAFE_FRACTION_OF_REACH = 0.8

# **Same floor as the route, deliberately.** `LLKHearing::NoiseReaching` is a
# plain radius test with no occlusion, so a bell on the sales floor is heard by
# a machine on the mezzanine 6.4 m straight above it through the deck slab.
# That would be the longest lure in the building and it would be an exploit of
# a modelling gap rather than a design. Noted in the findings instead.
SAME_FLOOR_CM = 200.0


def require(ok, why):
    if not ok:
        raise RuntimeError("BELL " + why)


def say(message):
    unreal.log("BELL " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world is not None and world.get_name() == "LLK_Boswells_OpeningPass",
        "wrong map")

sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level = sub.get_all_level_actors()
existing = [a for a in level if a.get_actor_label() == LABEL]
require(len(existing) <= 1, "there are %d bells already" % len(existing))

bell_class = unreal.load_class(None, "/Script/LLK.LLKServiceButton")
require(bell_class is not None,
        "compiled LLKServiceButton class unavailable; run Tools/build_editor.ps1")

patrol = [a for a in level if a.actor_has_tag(PATROL_TAG)]
require(len(patrol) >= 2,
        "the map has %d patrol point(s); a lure needs a route to lure off"
        % len(patrol))
route = [a.get_actor_location() for a in patrol]
say("%d patrol points: %s"
    % (len(route), ", ".join("(%.0f,%.0f,%.0f)" % (p.x, p.y, p.z) for p in route)))


def distance_to_route(point):
    """Closest approach to the patrol loop, along the legs."""
    best = None
    for i in range(len(route)):
        a = route[i]
        b = route[(i + 1) % len(route)]
        ab = b - a
        length_squared = ab.x * ab.x + ab.y * ab.y + ab.z * ab.z
        if length_squared <= 0.0:
            closest = a
        else:
            ap = point - a
            t = (ap.x * ab.x + ap.y * ab.y + ap.z * ab.z) / length_squared
            t = max(0.0, min(1.0, t))
            closest = unreal.Vector(a.x + ab.x * t, a.y + ab.y * t, a.z + ab.z * t)
        d = (point - closest).length()
        if best is None or d < best:
            best = d
    return best


# ------------------------------------------------- find a counter to sit on

candidates = []
for actor in level:
    if not isinstance(actor, unreal.StaticMeshActor):
        continue
    if actor.get_editor_property("hidden"):
        continue
    component = actor.static_mesh_component
    if component is None or component.get_editor_property("static_mesh") is None:
        continue
    origin, extent = actor.get_actor_bounds(False)
    top = origin.z + extent.z
    base = origin.z - extent.z

    # Counter-height above one of the two floors, and standing on it.
    for floor in FLOORS:
        if abs(base - floor) > FLOOR_TOLERANCE:
            continue
        if not (COUNTER_TOP_MIN <= top - floor <= COUNTER_TOP_MAX):
            continue
        # Big enough in plan to be furniture rather than a prop on a shelf.
        if extent.x < 20.0 or extent.y < 20.0:
            continue
        candidates.append((actor, origin, extent, top))
        break

require(candidates, "found no counter-height geometry to mount a bell on")
say("%d counter-height candidate(s)" % len(candidates))

route_z = sum(p.z for p in route) / float(len(route))
budget = CALL_REACH_CM * SAFE_FRACTION_OF_REACH

scored = []
for actor, origin, extent, top in candidates:
    if abs(top - route_z) > SAME_FLOOR_CM:
        continue
    at = unreal.Vector(origin.x, origin.y, top)
    scored.append((distance_to_route(at), actor, at, top))

require(scored,
        "no counter-height geometry is on the patrol route's own floor "
        "(route averages z %.0f)" % route_z)

# Furthest first: the best lure is the longest audible walk.
scored.sort(key=lambda row: -row[0])
say("the bell carries %.0f cm (%.0f studs); usable budget %.0f cm (%.0f%%)"
    % (CALL_REACH_CM, CALL_NOISE_STUDS, budget, SAFE_FRACTION_OF_REACH * 100))
say("counters on the route's floor, furthest from it first:")
for d, actor, _at, top in scored[:6]:
    mark = "in reach" if d <= budget else "TOO FAR"
    say("    %7.0f cm (%5.1f studs)  %-44s top z %.0f  %s"
        % (d, d / STUDS_TO_CM, actor.get_actor_label(), top, mark))

usable = [row for row in scored if row[0] <= budget]
require(usable,
        "every counter on that floor is further than %.0f cm from the route, "
        "so the bell could not be heard from it. Either the route wants a leg "
        "near a service counter or the counter wants to be somewhere a machine "
        "goes - both are Chris's calls." % budget)

distance, host, where, top = usable[0]
say("chosen: %s at %.0f cm (%.1f studs) - the longest audible lure available"
    % (host.get_actor_label(), distance, distance / STUDS_TO_CM))

# ------------------------------------------------------------- place it

# The actor's own ButtonHeightStuds raises the focus point 98 cm above its
# origin, so the origin goes ON the counter top and the button reads as a
# thing standing on it rather than embedded in it.
if existing:
    bell = existing[0]
    was = bell.get_actor_location()
    bell.set_actor_location(where, False, True)
    say("moved the existing bell from (%.0f,%.0f,%.0f)" % (was.x, was.y, was.z))
else:
    bell = sub.spawn_actor_from_class(bell_class, where, unreal.Rotator())
    require(bell is not None, "spawn failed")
    bell.set_actor_label(LABEL)
    bell.set_folder_path("Boswells/Service")

say("placed %s on %s at (%.0f,%.0f,%.0f)"
    % (LABEL, host.get_actor_label(), where.x, where.y, where.z))

# Read it back and re-measure from what the level actually holds.
after = [a for a in sub.get_all_level_actors() if a.get_actor_label() == LABEL]
require(len(after) == 1, "expected one bell after the write, found %d" % len(after))
placed = after[0].get_actor_location()
final = distance_to_route(placed)
require(final <= CALL_REACH_CM,
        "after the write the bell is %.0f cm from the route" % final)
say("audible from the route: %.0f cm of %.0f (%.0f%% of its reach)"
    % (final, CALL_REACH_CM, 100.0 * final / CALL_REACH_CM))
say("a Sweeper at 168 cm/s walks that in %.1f s" % (final / 168.0))

require(bool(unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)),
        "map did not save")
say("SAVED - now run Tools/build_navigation.ps1 (X11)")
say("DONE")
