"""What stands between the keeper and the street, and what is above the deck.

Chris, 2026-11-30, after walking the store:

    "I can walk up to that gate and then just turn my flashlight on and leave
    the whole store, so what's the point?"
    "The ceiling on the third floor needs to be dropped down where the
    chandelier is so that that's all one level and then that spot above it
    would actually be the third floor."

Two questions, and both are measurements rather than opinions:

  1. **What is a lock?** Every actor a keeper could pass through to leave the
     building, with its class, so a thing that only *looks* like a door is
     named as one. An `ALLKExtractionZone` is not a lock, it is the co-op
     raid's finish line.
  2. **What is above the upper deck?** Every piece of geometry between the
     upper floor and the roof underside, so a ceiling plane can be proposed at
     a height that clears the deck and leaves an office floor above it.

Read-only. Run with Tools/run_editor_python.ps1 while the editor is closed.
"""

import unreal


MAP = "/Game/LLK_Boswells_OpeningPass"
TAG = "BOSWELLS_EXIT_CEILING"
STUD = 28.0


def say(message):
    unreal.log(TAG + " " + message)


def require(ok, reason):
    if not ok:
        raise RuntimeError(TAG + " " + reason)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world and world.get_name() == "LLK_Boswells_OpeningPass", "wrong map")
subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level = subsystem.get_all_level_actors()
by_label = {}
for actor in level:
    by_label[actor.get_actor_label()] = actor
say("ACTORS: %d" % len(level))


def bounds(actor):
    centre, extent = actor.get_actor_bounds(False)
    return centre, extent


def box(actor):
    centre, extent = bounds(actor)
    return (centre.x - extent.x, centre.x + extent.x,
            centre.y - extent.y, centre.y + extent.y,
            centre.z - extent.z, centre.z + extent.z)


# ---------------------------------------------------------------- the way out

say("--- WAYS OUT ---")
start = by_label.get("ANCHOR_PLAYERSTART_ENTRANCE")
start_pos = start.get_actor_location() if start else None
if start_pos:
    say("PLAYERSTART: (%.0f, %.0f, %.0f)"
        % (start_pos.x, start_pos.y, start_pos.z))

EXIT_WORDS = ("EXIT", "DOOR", "GRILLE", "ENTRANCE", "DOCK", "SHUTTER", "GATE")
for label in sorted(by_label):
    if not any(word in label.upper() for word in EXIT_WORDS):
        continue
    actor = by_label[label]
    centre, extent = bounds(actor)
    reach = ""
    if start_pos:
        flat = ((centre.x - start_pos.x) ** 2
                + (centre.y - start_pos.y) ** 2) ** .5
        reach = "  %.0fcm (%.0f studs) from the start" % (flat, flat / STUD)
    say("WAYOUT %-34s %-26s (%.0f, %.0f, %.0f) size %.0fx%.0fx%.0f%s"
        % (label, actor.get_class().get_name(), centre.x, centre.y, centre.z,
           extent.x * 2, extent.y * 2, extent.z * 2, reach))

say("--- WHAT IS A LOCK ---")
locks = 0
for actor in level:
    name = actor.get_class().get_name()
    if name in ("LLKExtractionZone", "LLKOpeningGrille", "LLKBreakerPanel",
                "LLKStoreElevator", "LLKServiceButton", "LLKPushableFixture"):
        centre, _ = bounds(actor)
        say("GAMEPLAY %-30s %-22s (%.0f, %.0f, %.0f)"
            % (actor.get_actor_label(), name, centre.x, centre.y, centre.z))
        locks += 1
say("GAMEPLAY ACTOR COUNT: %d" % locks)

# ------------------------------------------------------------ above the deck

say("--- THE UPPER DECK AND ABOVE ---")
for label in ("ANCHOR_FULL_FLOOR_LOWER", "ANCHOR_UPPER_WEST",
              "ANCHOR_UPPER_EAST", "ANCHOR_FULL_ROOF",
              "MALL_GLASS_ENTRANCE"):
    actor = by_label.get(label)
    if actor is None:
        say("LANDMARK MISSING: " + label)
        continue
    x0, x1, y0, y1, z0, z1 = box(actor)
    say("LANDMARK %-28s x %.0f..%.0f  y %.0f..%.0f  z %.0f..%.0f"
        % (label, x0, x1, y0, y1, z0, z1))

chandelier = [a for label, a in by_label.items()
              if "CHANDELIER" in label.upper()]
if chandelier:
    lows = []
    highs = []
    for actor in chandelier:
        _, _, _, _, z0, z1 = box(actor)
        lows.append(z0)
        highs.append(z1)
    say("CHANDELIER: %d parts, z %.0f..%.0f"
        % (len(chandelier), min(lows), max(highs)))
else:
    say("CHANDELIER: none in this map")

# Everything whose bulk sits above the upper deck, so a ceiling plane can be
# placed without burying something that is meant to be seen.
DECK_TOP = 650.0
say("--- GEOMETRY ABOVE z%d, BY HEIGHT BAND ---" % DECK_TOP)
BANDS = ((650.0, 900.0), (900.0, 1100.0), (1100.0, 1300.0),
         (1300.0, 1500.0), (1500.0, 9000.0))
counts = {}
tallest = []
for actor in level:
    if not isinstance(actor, unreal.StaticMeshActor):
        continue
    x0, x1, y0, y1, z0, z1 = box(actor)
    if z1 <= DECK_TOP:
        continue
    middle = (max(z0, DECK_TOP) + z1) * .5
    for low, high in BANDS:
        if low <= middle < high:
            key = (low, high)
            counts[key] = counts.get(key, 0) + 1
            break
    tallest.append((z1, actor.get_actor_label(), z0))
for low, high in BANDS:
    say("BAND z%-5.0f..%-5.0f  %d meshes" % (low, high, counts.get((low, high), 0)))
tallest.sort(reverse=True)
for z1, label, z0 in tallest[:12]:
    say("HIGHEST %-40s z %.0f..%.0f" % (label, z0, z1))

# ------------------------------------------------------------------ the power

say("--- POWER ---")
mains = 0
emergency = 0
for actor in level:
    tags = [str(t) for t in actor.tags]
    if "LLK_Mains" in tags:
        mains += 1
    if "LLK_Emergency" in tags:
        emergency += 1
say("MAINS LIGHTS: %d   EMERGENCY LIGHTS: %d" % (mains, emergency))

# -------------------------------------------------------------- the footprint

say("--- HOW BIG IS THE STORE ---")
lower = by_label.get("ANCHOR_FULL_FLOOR_LOWER")
if lower:
    x0, x1, y0, y1, _, _ = box(lower)
    say("LOWER FLOOR: %.1f x %.1f m = %.0f m2"
        % ((x1 - x0) / 100.0, (y1 - y0) / 100.0,
           (x1 - x0) * (y1 - y0) / 10000.0))
for label in ("ANCHOR_UPPER_WEST", "ANCHOR_UPPER_EAST"):
    actor = by_label.get(label)
    if actor:
        x0, x1, y0, y1, _, _ = box(actor)
        say("%s: %.1f x %.1f m = %.0f m2"
            % (label, (x1 - x0) / 100.0, (y1 - y0) / 100.0,
               (x1 - x0) * (y1 - y0) / 10000.0))

say("DONE")
