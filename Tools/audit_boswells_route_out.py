"""Where the keeper actually gets out, and how far each way is from the start.

Chris, 2026-11-30: *"I can walk up to that gate and then just turn my
flashlight on and leave the whole store."*

The grille finds its parts by tag, so its position is not in its label. This
reports the tagged grille geometry, the mall screen, the dock door, and the
walk from the player start to each - so a lock can be put where the keeper
actually leaves rather than where a label suggests.

Read-only. Run with Tools/run_editor_python.ps1 while the editor is closed.
"""

import unreal


MAP = "/Game/LLK_Boswells_OpeningPass"
TAG = "BOSWELLS_ROUTE_OUT"
STUD = 28.0


def say(message):
    unreal.log(TAG + " " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError(TAG + " wrong map")
level = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
by_label = {a.get_actor_label(): a for a in level}

start = by_label.get("ANCHOR_PLAYERSTART_ENTRANCE")
start_pos = start.get_actor_location() if start else None
say("PLAYERSTART (%.0f, %.0f, %.0f)"
    % (start_pos.x, start_pos.y, start_pos.z) if start_pos else "NO PLAYERSTART")


def flat(position):
    if start_pos is None:
        return 0.0
    return ((position.x - start_pos.x) ** 2 + (position.y - start_pos.y) ** 2) ** .5


# ------------------------------------------------- the grille, found by tag

GRILLE_TAGS = ("LLK.Opening.GrilleSegment", "LLK.Opening.GrilleRelease",
               "LLK.Opening.LanternRead", "LLK.Opening.GrilleRoller")
for tag in GRILLE_TAGS:
    found = [a for a in level if a.actor_has_tag(tag)]
    if not found:
        say("TAG %-34s none" % tag)
        continue
    xs, ys, zs = [], [], []
    for actor in found:
        centre, extent = actor.get_actor_bounds(False)
        xs += [centre.x - extent.x, centre.x + extent.x]
        ys += [centre.y - extent.y, centre.y + extent.y]
        zs += [centre.z - extent.z, centre.z + extent.z]
    middle = found[0].get_actor_location()
    say("TAG %-34s %3d actors  x %.0f..%.0f  y %.0f..%.0f  z %.0f..%.0f  "
        "%.0fcm (%.0f studs) from start"
        % (tag, len(found), min(xs), max(xs), min(ys), max(ys), min(zs),
           max(zs), flat(middle), flat(middle) / STUD))

# -------------------------------------------------- every named way through

for label in ("MALL_GLASS_ENTRANCE", "MALL_ENTRANCE_APPROACH_FLOOR",
              "ANCHOR_LOADING_DOCK_EXIT", "ANCHOR_SIGN_EXIT_DOCK",
              "ANCHOR_FULL_FLOOR_LOWER", "BSW_EXT_WALL_N",
              "BSW_OPENING_BREAKER_PANEL"):
    actor = by_label.get(label)
    if actor is None:
        say("MISSING " + label)
        continue
    centre, extent = actor.get_actor_bounds(False)
    say("PLACE %-32s %-20s x %.0f..%.0f  y %.0f..%.0f  z %.0f..%.0f  "
        "%.0fcm (%.0f studs) from start"
        % (label, actor.get_class().get_name(),
           centre.x - extent.x, centre.x + extent.x,
           centre.y - extent.y, centre.y + extent.y,
           centre.z - extent.z, centre.z + extent.z,
           flat(centre), flat(centre) / STUD))

# What geometry stands in the dock doorway today, if anything.
say("--- MESHES INSIDE THE DOCK DOORWAY (x -260..260, y 2300..2660) ---")
inside = 0
for actor in level:
    if not isinstance(actor, unreal.StaticMeshActor):
        continue
    centre, extent = actor.get_actor_bounds(False)
    if (centre.x - extent.x < 260 and centre.x + extent.x > -260
            and centre.y - extent.y < 2660 and centre.y + extent.y > 2300
            and centre.z + extent.z > 20):
        say("DOORWAY %-40s z %.0f..%.0f size %.0fx%.0fx%.0f"
            % (actor.get_actor_label(), centre.z - extent.z, centre.z + extent.z,
               extent.x * 2, extent.y * 2, extent.z * 2))
        inside += 1
        if inside > 24:
            say("DOORWAY ... more")
            break
say("DOORWAY MESHES: %d" % inside)

say("DONE")
