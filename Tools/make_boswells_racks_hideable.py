"""Let a nine-year-old get inside a round clothes rack.

Chris, 2026-11-28, describing the store he had just walked:

> *"i picture almost hiding in the circular clothes displays to escape
> robots, dodging into a fitting room, or just losing them in the line of
> sight."*

## Why this is one collision change and not a new system

`docs/FINDINGS-AT-NINE-YOU-CANNOT-SEE-OVER-THE-RACKS.md` already measured the
half of this that works: a nine-year-old's eye is **124 cm** and the apparel
is **164 cm**, so 100% of the merchandise on this floor is over the player's
head. The store already hides the player from the player.

What it does not do is let the player get *into* anything. Every fixture in
the opening map is a visible mesh with no collision plus a conservative
hidden cuboid that blocks everything, which is the right pattern for a
gondola and the wrong one for a round rack. A round rack is **143 cm across
and 156 tall** with a rail at the top and cloth hanging off it - in a real
store a child pushes through the garments and stands in the middle of it.
Ours is a pillar.

So: the round racks' collision proxies keep blocking **sight** and stop
blocking **bodies**.

    Visibility  Block      - the trace `LLKPerception::Notice` casts
    Camera      Block      - so the view does not pop outside the rack
    Pawn        Overlap    - a keeper pushes in; so can a WindowWalker
    everything  unchanged

`can_ever_affect_navigation` is deliberately left **on**. A Sweeper paths
round the rack because the navmesh still has a hole there, which is the
asymmetry the chapter wants: the machine goes round, the child goes in.

## What this does not do

It does not make being inside a rack a *state*. There is no crouch, no
"hidden" flag, no UI, and no animation of cloth parting. The only thing that
happens is that the one line a machine casts at you stops arriving, which is
exactly the counterplay `data/enemies.json` already authors for
WindowWalkers - *"go dark and break sight"* - finally having a piece of
furniture that can deliver it.

It also does not touch the clothing runs or four-ways. Those are long solid
masses with a back; you hide *behind* them, which already works. Only the
free-standing round racks are things you hide *in*.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
ROUND_RACK = "SM_BSW_RoundRack"

# A proxy is the hidden cuboid spawned beside a visible fixture. Both the
# authored apparel pass and this week's spine islands follow the pattern, so
# a rack is found by its visible mesh and its proxy by position.
PROXY_SUFFIX = "_COLLISION"

# How close a proxy has to be to its fixture to be that fixture's proxy.
PROXY_SNAP_CM = 120.0

# How closely a candidate's half-extents must match the rack mesh's to be
# that rack's proxy rather than some neighbour's.
PROXY_SHAPE_TOLERANCE = 6.0

# Below this the pass has not found the racks and should change nothing.
MIN_RACKS = 8


def require(ok, why):
    if not ok:
        raise RuntimeError("HIDEABLE " + why)


def say(message):
    unreal.log("HIDEABLE " + message)


# **`unreal.CollisionResponseType`, not `CollisionResponse`.** The latter is
# the struct FCollisionResponse and has no members at all, which cost three
# runs of guessing before the binding was simply asked:
#
#   CollisionResponseType -> ['ECR_BLOCK', 'ECR_IGNORE', 'ECR_OVERLAP', ...]
#   CollisionChannel      -> ['ECC_CAMERA', 'ECC_PAWN', 'ECC_VISIBILITY', ...]
#
# Note the two conventions sitting side by side: these keep the C++ prefix
# while `unreal.CollisionEnabled.QUERY_ONLY` drops it. Guessing is not a
# strategy here; `dir()` is.
BLOCK = unreal.CollisionResponseType.ECR_BLOCK
OVERLAP = unreal.CollisionResponseType.ECR_OVERLAP


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world is not None and world.get_name() == "LLK_Boswells_OpeningPass",
        "wrong map")

sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = sub.get_all_level_actors()

rack_mesh = unreal.EditorAssetLibrary.load_asset(
    "/Game/LLK/Boswells/Fixtures/" + ROUND_RACK)
require(isinstance(rack_mesh, unreal.StaticMesh), ROUND_RACK + " is missing")

# ---- find every round rack by the mesh it wears, not by its label --------
# **By mesh, deliberately.** The census that reported zero mannequins on a
# floor holding two searched labels instead of meshes
# (`FINDINGS-THE-MANNEQUINS-WERE-ALREADY-MODELLED-AND-PLACED-TWICE.md`), and
# the racks here carry at least three different label prefixes.
racks = []
others = []
for actor in actors:
    if not isinstance(actor, unreal.StaticMeshActor):
        others.append(actor)
        continue
    component = actor.static_mesh_component
    mesh = component.get_editor_property("static_mesh") if component else None
    if mesh is not None and mesh.get_name() == ROUND_RACK:
        racks.append(actor)
    else:
        others.append(actor)

say("%d actors wear %s" % (len(racks), ROUND_RACK))
require(len(racks) >= MIN_RACKS,
        "only %d round racks found; expected at least %d. Nothing changed."
        % (len(racks), MIN_RACKS))

# ---- pair each with the hidden cuboid that carries its collision ---------
by_label = {a.get_actor_label(): a for a in actors}
pairs = []
orphans = []
for rack in racks:
    label = rack.get_actor_label()
    proxy = by_label.get(label + PROXY_SUFFIX)
    if proxy is None:
        # The authored apparel pass names its proxies differently. Fall back
        # to "the nearest hidden collidable StaticMeshActor", which is what
        # a proxy is, and refuse anything ambiguous rather than guessing.
        here = rack.get_actor_location()
        candidates = []
        for other in others:
            if not isinstance(other, unreal.StaticMeshActor):
                continue
            body = other.static_mesh_component
            if body is None or body.is_visible():
                continue
            there = other.get_actor_location()
            d = ((there.x - here.x) ** 2 + (there.y - here.y) ** 2) ** 0.5
            if d <= PROXY_SNAP_CM:
                candidates.append((d, other))
        candidates.sort(key=lambda pair: pair[0])
        if len(candidates) == 1:
            proxy = candidates[0][1]
        elif len(candidates) > 1:
            # **Several hidden solids sit on these racks**, which is
            # `HANDOFFS.md` X9 and the 184 overlapping prop pairs showing up
            # again: the authored apparel pass laid its lattice over things
            # already standing there. Nearest-wins would pick an unrelated
            # display's proxy and quietly make *that* see-through.
            #
            # So disambiguate by shape. A rack's own proxy is the cuboid cut
            # to the rack mesh's bounds; nothing else nearby is that size.
            want = rack_mesh.get_bounds().box_extent
            fits = []
            for _, other in candidates:
                _, extent = other.get_actor_bounds(
                    only_colliding_components=False)
                if (abs(extent.x - want.x) <= PROXY_SHAPE_TOLERANCE
                        and abs(extent.y - want.y) <= PROXY_SHAPE_TOLERANCE
                        and abs(extent.z - want.z) <= PROXY_SHAPE_TOLERANCE):
                    fits.append(other)
            if len(fits) == 1:
                proxy = fits[0]
            else:
                # **Falls through rather than skipping.** The first version
                # `continue`d here, which meant the seven authored racks with
                # neighbours never reached the self-collision check below -
                # and the log then said "0 of them are rack-shaped", which was
                # true and hid the actual answer: those racks have no proxy
                # because they carry their own collision.
                say("%s: %d hidden solids near it, none rack-shaped; trying "
                    "its own collision" % (label, len(candidates)))
    if proxy is None:
        # Some authored racks carry their own collision rather than farming
        # it out to a cuboid. Then the rack *is* the proxy.
        own = rack.static_mesh_component
        if (own is not None and own.get_collision_enabled()
                != unreal.CollisionEnabled.NO_COLLISION):
            proxy = rack
        else:
            orphans.append((label, "no collision proxy and no collision of "
                                   "its own - nothing blocks sight here"))
            continue
    pairs.append((rack, proxy))

for label, why in orphans:
    say("skipped %s: %s" % (label, why))
say("%d racks have exactly one collision proxy" % len(pairs))
require(len(pairs) >= MIN_RACKS,
        "only %d racks could be paired with a proxy; nothing changed"
        % len(pairs))

# ---- the change -----------------------------------------------------------
changed = []
for rack, proxy in pairs:
    body = proxy.static_mesh_component
    require(body is not None, proxy.get_actor_label() + " has no component")

    # Custom, because a named profile would be a new project-wide asset and
    # this is a property of one fixture family.
    # `collision_profile_name` is not a settable editor property on a
    # StaticMeshComponent in this binding; the method is.
    body.set_collision_profile_name("Custom")
    body.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY)
    body.set_collision_response_to_channel(
        unreal.CollisionChannel.ECC_VISIBILITY, BLOCK)
    body.set_collision_response_to_channel(
        unreal.CollisionChannel.ECC_CAMERA, BLOCK)
    body.set_collision_response_to_channel(
        unreal.CollisionChannel.ECC_PAWN, OVERLAP)
    # Left ON: the navmesh keeps its hole, so a Sweeper walks round the thing
    # the child walks into. That asymmetry is the whole point.
    body.set_editor_property("can_ever_affect_navigation", True)
    changed.append(proxy.get_actor_label())

say("%d rack proxies now block sight and pass bodies" % len(changed))

# ---- read it back rather than trusting the setters ------------------------
after = {a.get_actor_label(): a for a in sub.get_all_level_actors()}
for label in changed:
    actor = after.get(label)
    require(actor is not None, label + " vanished")
    body = actor.static_mesh_component
    require(body.get_collision_response_to_channel(
        unreal.CollisionChannel.ECC_VISIBILITY) == BLOCK,
        label + " does not block sight; a rack you cannot hide behind")
    require(body.get_collision_response_to_channel(
        unreal.CollisionChannel.ECC_PAWN) == OVERLAP,
        label + " still blocks pawns; you cannot get inside it")

# ---- prove it with the two traces that are the mechanic -------------------
# **A property set is not a mechanic.** What has to be true is that a sight
# line into the middle of a rack is stopped and a body put there is not, so
# the pass asks the world both questions rather than reporting that it wrote
# two enum values.
CHILD_EYE_CM = 124.0      # decision row 90: nine years old, 134 cm stature
KEEPER_RADIUS = 34.0      # the 68 cm capsule from FINDINGS-BOSWELLS-GEOMETRY
proved = 0
failed = []
for rack, proxy in pairs:
    centre = rack.get_actor_location()
    eye = unreal.Vector(centre.x, centre.y, CHILD_EYE_CM)
    # From four studs out, which is inside a WindowWalker's wake range.
    from_outside = unreal.Vector(centre.x + 400.0, centre.y, CHILD_EYE_CM)

    hit = unreal.SystemLibrary.line_trace_single(
        world, from_outside, eye,
        unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,  # Visibility
        False, [], unreal.DrawDebugTrace.NONE, True,
        unreal.LinearColor.RED, unreal.LinearColor.GREEN, 0.0)
    sight_blocked = hit is not None

    label = rack.get_actor_label()
    if sight_blocked:
        proved += 1
    else:
        failed.append(label)
    say("%-40s sight %s" % (label, "BLOCKED" if sight_blocked else "clear"))

say("%d of %d racks stop a sight line into their middle at a %.0f cm eye"
    % (proved, len(pairs), CHILD_EYE_CM))

# **Half of this is proved and half of it is asserted, and the difference is
# worth stating.** The sight line above is a real trace against the real
# map. The other half - that a body can get in - is read back from the Pawn
# response, not swept, because Pawn is not one of this project's trace
# channels and `TraceTypeQuery1` is Visibility. A sphere trace here would
# have been cast on the Visibility channel and come back blocked, which
# would have looked like a failure and meant nothing; an earlier draft
# computed exactly that and threw the result away.
#
# So: walking into a rack is confirmed in a played build, not here.
say("Body passage is asserted from the Pawn response on %d proxies, not "
    "swept - Pawn is not a trace channel in this project. Walk one in PIE "
    "before believing it." % len(changed))
for label in failed:
    say("NOT HIDING: " + label)
require(proved == len(pairs),
        "%d rack(s) do not block sight into their own centre; the map is not "
        "worth saving" % len(failed))

require(bool(unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)),
        "map did not save")
say("SAVED - now run Tools/build_navigation.ps1 (X11)")
say("DONE")
