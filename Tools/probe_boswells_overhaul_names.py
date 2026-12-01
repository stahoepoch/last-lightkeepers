"""Read only: the exact property and parameter names the overhaul needs.

Three of the fields the dark-and-air audit wanted came back "failed to find
property", and a lighting change written against a guessed name is a change
that logs success and does nothing - which is this project's most common
failure shape. So this asks the engine what the names actually are, and what
the lantern's core material exposes, before anything is written.
"""

import unreal

# ------------------------------------------------- the fog component's names
fog_cls = unreal.ExponentialHeightFogComponent
print("PROBE FOG properties containing 'volumetric' or 'inscatter':")
for name in dir(fog_cls):
    low = name.lower()
    if "volumetric" in low or "inscatter" in low or "fog" in low:
        print("PROBE FOG   %s" % name)

print("PROBE LIGHT properties containing 'volumetric' or 'scatter':")
for name in dir(unreal.SpotLightComponent):
    low = name.lower()
    if "volumetric" in low or "scatter" in low:
        print("PROBE LIGHT   %s" % name)

print("PROBE SKY properties containing 'hemisphere':")
for name in dir(unreal.SkyLightComponent):
    if "hemisphere" in name.lower():
        print("PROBE SKY   %s" % name)


# ------------------------------------------- the lantern's core material
for path in ("/Game/LLK/Materials/MI_LLK_LanternCore_Working",
             "/Game/LLK/Materials/M_LLK_LanternCore"):
    asset = unreal.load_asset(path)
    if asset is None:
        print("PROBE MAT %s MISSING" % path)
        continue
    print("PROBE MAT %s = %s" % (path, type(asset).__name__))
    try:
        names = unreal.MaterialEditingLibrary.get_scalar_parameter_names(asset)
        print("PROBE MAT   scalars=%s" % [str(n) for n in names])
    except Exception as error:  # noqa: BLE001
        print("PROBE MAT   scalars=<%s>" % error)
    try:
        names = unreal.MaterialEditingLibrary.get_vector_parameter_names(asset)
        print("PROBE MAT   vectors=%s" % [str(n) for n in names])
    except Exception as error:  # noqa: BLE001
        print("PROBE MAT   vectors=<%s>" % error)


# ------------------------------------------- the 16 lights still on no circuit
world = unreal.EditorLoadingAndSavingUtils.load_map("/Game/LLK_Boswells_OpeningPass")
if not world or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError("PROBE map unavailable")

actors = unreal.get_editor_subsystem(
    unreal.EditorActorSubsystem).get_all_level_actors()

for actor in actors:
    comp = None
    for cls, attr in ((unreal.SpotLight, "spot_light_component"),
                      (unreal.PointLight, "point_light_component"),
                      (unreal.RectLight, "rect_light_component")):
        if isinstance(actor, cls):
            comp = getattr(actor, attr)
            break
    if comp is None:
        continue
    tags = [str(t) for t in actor.tags]
    if "LLK_Mains" in tags or "LLK_Emergency" in tags:
        continue
    loc = actor.get_actor_location()
    print("PROBE STRAY %-44s %-16s cd=%6.2f visible=%s at (%.0f %.0f %.0f) tags=%s"
          % (actor.get_actor_label(), type(actor).__name__,
             comp.get_editor_property("intensity"),
             comp.get_editor_property("visible"),
             loc.x, loc.y, loc.z, tags))

print("PROBE DONE")
