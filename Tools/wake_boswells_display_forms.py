"""Turn a few of Boswell's display forms into WindowWalkers.

Chris, 2026-11-28: *"Build the WindowWalker"*.

## What this does

`a25649d` stood twenty-seven `SM_BSW_Juniors_DisplayA/B` static meshes at the
aisle ends of the apparel floor. This replaces **four** of them with
`ALLKWindowWalker` pawns at the same position and the same yaw, wearing the
same mesh.

**The point is that the player cannot tell which.** Twenty-three remain
scenery. `docs/FEAR-AND-LIGHT.md` section 1 argues this game is missing the
*predictable* threat - the one you cause and can therefore learn - and a
figure that wakes only when your lantern reaches it is row 5 (*"light reveals
value and attracts danger"*) given a body you have to walk past.

## Four is a guess, and it is Chris's to change

Nothing in `data/enemies.json` authors how many of a family a floor gets, so
this number is not read from anywhere and is not pretending to be. One in
seven felt like the ratio that keeps every figure suspicious without making
the aisle a corridor of enemies, and it is a **tuning value** - the kind row
55 keeps Chris's. Re-run with a different `WAKE_COUNT` after a revert.

## Which four

The four nearest the keeper's arrival, measured rather than typed, so the
player meets this family during the opening crossing instead of reading about
it in a log. They are spread by `MIN_SEPARATION` so two do not wake together
and give the trick away on first contact.

## It does not strip the navmesh, and that is the family's whole argument

A WindowWalker walks directly at the light and queries no path, so the one
thing that has cost this project three rebuilds this week cannot make it
inert. **The save still strips navigation** - every map-saving tool does
(X11) - so `Tools/build_navigation.ps1` must still run afterwards for the
Sweeper's sake.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
FORM_PREFIX = "BSW_APPAREL_DISPLAY_FORM_"
WALKER_PREFIX = "BSW_APPAREL_WINDOW_WALKER_"
KEEPER_START = "ANCHOR_PLAYERSTART_ENTRANCE"

WAKE_COUNT = 4
MIN_SEPARATION = 900.0   # cm between two walkers, so they do not wake as a pair
CAPSULE_HALF = 88.0      # ACharacter's default; the pawn's origin is centred


def require(condition, message):
    if not condition:
        raise RuntimeError("WAKE " + message)


def apart(a, b):
    """Distance in cm. `unreal.Vector` has no `.size()` in this binding."""
    return ((a.x - b.x) ** 2 + (a.y - b.y) ** 2 + (a.z - b.z) ** 2) ** 0.5


def say(message):
    unreal.log("WAKE " + message)


walker_class = getattr(unreal, "LLKWindowWalker", None)
require(walker_class is not None,
        "unreal.LLKWindowWalker is not exposed to Python. Build the editor "
        "module first: Tools/build_editor.ps1")

world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world is not None and world.get_name() == "LLK_Boswells_OpeningPass",
        "wrong map")

subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = subsystem.get_all_level_actors()
by_label = {a.get_actor_label(): a for a in actors}

for label in by_label:
    require(not label.startswith(WALKER_PREFIX),
            "this map already has walkers: " + label + ". Revert before "
            "re-running, rather than doubling them")

start = by_label.get(KEEPER_START)
require(start is not None, KEEPER_START + " is missing")
arrival = start.get_actor_location()

forms = [(label, a) for label, a in by_label.items()
         if label.startswith(FORM_PREFIX)]
require(len(forms) == 27,
        "expected the 27 display forms of a25649d, found {}".format(len(forms)))

ranked = sorted(
    forms,
    key=lambda pair: apart(pair[1].get_actor_location(), arrival))

chosen = []
for label, actor in ranked:
    here = actor.get_actor_location()
    if any(apart(here, other.get_actor_location()) < MIN_SEPARATION
           for _, other in chosen):
        continue
    chosen.append((label, actor))
    if len(chosen) == WAKE_COUNT:
        break

require(len(chosen) == WAKE_COUNT,
        "only {} forms are at least {:.0f} cm apart; lower MIN_SEPARATION or "
        "WAKE_COUNT".format(len(chosen), MIN_SEPARATION))

made = []
for index, (label, actor) in enumerate(chosen):
    here = actor.get_actor_location()
    yaw = actor.get_actor_rotation().yaw
    distance = apart(here, arrival)

    # The static form's origin is its feet; the pawn's is its capsule centre.
    walker = unreal.EditorLevelLibrary.spawn_actor_from_class(
        walker_class,
        unreal.Vector(here.x, here.y, here.z + CAPSULE_HALF),
        unreal.Rotator(0.0, 0.0, yaw))
    require(walker is not None, "could not spawn a walker for " + label)

    name = "{}{:02d}".format(WALKER_PREFIX, index + 1)
    walker.set_actor_label(name)
    made.append(name)

    subsystem.destroy_actor(actor)
    say("{} replaces {} at ({:7.0f},{:7.0f},{:5.0f}) yaw={:6.1f}, "
        "{:.0f} cm from the keeper's arrival".format(
            name, label, here.x, here.y, here.z + CAPSULE_HALF, yaw, distance))

# Read the level back rather than trusting the setters.
after = {a.get_actor_label(): a for a in subsystem.get_all_level_actors()}
for name in made:
    require(name in after, name + " is not in the level after spawning")
    require(isinstance(after[name], walker_class),
            name + " is not an ALLKWindowWalker")
for label, _ in chosen:
    require(label not in after,
            label + " is still a static mesh as well as a walker; the floor "
            "now has two figures in one place")

walkers = [n for n, a in after.items() if isinstance(a, walker_class)]
forms_left = [n for n in after if n.startswith(FORM_PREFIX)]
require(len(walkers) == WAKE_COUNT,
        "expected {} walkers, found {}".format(WAKE_COUNT, len(walkers)))
require(len(forms_left) == 27 - WAKE_COUNT,
        "expected {} static forms left, found {}".format(
            27 - WAKE_COUNT, len(forms_left)))
say("{} walkers among {} static forms - 1 in {:.0f}".format(
    len(walkers), len(forms_left), 27.0 / WAKE_COUNT))

require(bool(unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)),
        "map did not save")
say("SAVED - now run Tools/build_navigation.ps1 (X11), for the Sweeper's sake")
say("DONE")
