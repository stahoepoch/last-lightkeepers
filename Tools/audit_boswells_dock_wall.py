"""Is the breaker behind the dock door, and is the dock door the only way in.

A lock can only go in a doorway whose far side still has a power switch on
the keeper's side of it. The only mains switch in this map is
`BSW_OPENING_BREAKER_PANEL` at (-3650, 2124) - 576 cm INSIDE the sales floor
boundary at y 2700. If the dock doorway is the only gap in that boundary, then
shutting it is a deadlock rather than a puzzle.

So: every mesh standing on the lower floor along y 2700, reported as gaps.

Read-only. Run with Tools/run_editor_python.ps1 while the editor is closed.
"""

import unreal


MAP = "/Game/LLK_Boswells_OpeningPass"
TAG = "BOSWELLS_DOCK_WALL"
WALL_Y = 2700.0
BAND = 220.0          # how near y2700 a mesh must be to count as the boundary
STANDING_Z = 120.0    # tall enough to stop a 134 cm child


def say(message):
    unreal.log(TAG + " " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError(TAG + " wrong map")
level = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()

# Collect every obstruction that sits on the boundary line and is tall enough
# to stop a child, as x spans.
spans = []
for actor in level:
    if not isinstance(actor, unreal.StaticMeshActor):
        continue
    centre, extent = actor.get_actor_bounds(False)
    y0, y1 = centre.y - extent.y, centre.y + extent.y
    z0, z1 = centre.z - extent.z, centre.z + extent.z
    if y1 < WALL_Y - BAND or y0 > WALL_Y + BAND:
        continue
    if z0 > 60.0 or z1 < STANDING_Z:     # not standing on this floor
        continue
    spans.append((centre.x - extent.x, centre.x + extent.x,
                  actor.get_actor_label()))

spans.sort()
say("OBSTRUCTIONS ON y%.0f (+/-%.0f), standing: %d" % (WALL_Y, BAND, len(spans)))
for x0, x1, label in spans[:40]:
    say("WALL %-46s x %.0f..%.0f" % (label, x0, x1))

# Merge them and report the gaps across the store's full width.
merged = []
for x0, x1, _ in spans:
    if merged and x0 <= merged[-1][1] + 1.0:
        merged[-1][1] = max(merged[-1][1], x1)
    else:
        merged.append([x0, x1])

say("--- GAPS IN THE BOUNDARY ---")
edge = -4350.0
gaps = 0
for x0, x1 in merged:
    if x0 - edge > 70.0:              # a 70 cm agent fits
        say("GAP x %.0f..%.0f  (%.0f cm wide)" % (edge, x0, x0 - edge))
        gaps += 1
    edge = max(edge, x1)
if 4350.0 - edge > 70.0:
    say("GAP x %.0f..%.0f  (%.0f cm wide)" % (edge, 4350.0, 4350.0 - edge))
    gaps += 1
say("PASSABLE GAPS: %d" % gaps)
say("DONE")
