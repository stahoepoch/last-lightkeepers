"""Read only: what is still lifting the floor of the dark, and is there any air.

Chris, 2026-12-01: *"The light and everything with the lantern. Even how it
looks, it's overhaul time."*

Two questions, and they are the two that are left after the exposure lock and
the one-sided band:

**1. What sets the floor of the dark?** Once exposure is honest and every
mains circuit is off, an interior that still will not go dark is almost always
being lifted by something that is not a light fixture at all: a sky light
pouring ambient into a sealed room, an ambient cubemap in the post-process
volume, or a bloom/flare pass smearing the few bright pixels across the frame.
None of those appear in a light census, which is why twenty light fixes and
one exposure fix can all land and the room still reads lifted.

**2. Is there any air?** `VolumetricScatteringIntensity` does not appear
anywhere in this project's source, which means no light in this game has a
visible beam. A lantern in a dark department store whose light is invisible
between the glass and the floor is the single largest reason it reads as a
flashlight texture rather than a carried flame: you see the lit disc, never
the light. Volumetric fog is also what makes darkness read as depth instead
of as a black wall two metres away.

This tool changes nothing. It prints what is there so the fix can be argued
against numbers rather than against a screenshot.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"

world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError("DARKAIR map unavailable - nothing below this is about the map Chris plays")

actors = unreal.get_editor_subsystem(
    unreal.EditorActorSubsystem).get_all_level_actors()


def show(prefix, obj, props):
    for prop in props:
        try:
            print("DARKAIR %s %s=%s" % (prefix, prop, obj.get_editor_property(prop)))
        except Exception as error:  # noqa: BLE001 - reporting, not controlling
            print("DARKAIR %s %s=<unreadable %s>" % (prefix, prop, error))


# ---------------------------------------------------------------- sky and sun
sky = [a for a in actors if isinstance(a, unreal.SkyLight)]
suns = [a for a in actors if isinstance(a, unreal.DirectionalLight)]
print("DARKAIR COUNT skylight=%d directional=%d" % (len(sky), len(suns)))

for actor in sky:
    comp = actor.get_component_by_class(unreal.SkyLightComponent)
    print("DARKAIR SKY %s" % actor.get_actor_label())
    if comp is None:
        continue
    show("SKY", comp, (
        "intensity", "volumetric_scattering_intensity", "light_color",
        "source_type", "cubemap", "cubemap_resolution",
        "lower_hemisphere_is_solid_color", "lower_hemisphere_color",
        "affects_world", "visible", "cast_shadows", "real_time_capture",
    ))

for actor in suns:
    comp = actor.get_component_by_class(unreal.DirectionalLightComponent)
    print("DARKAIR SUN %s" % actor.get_actor_label())
    if comp is None:
        continue
    show("SUN", comp, ("intensity", "light_color", "affects_world", "visible",
                       "volumetric_scattering_intensity"))


# ------------------------------------------------------------------------ air
fogs = [a for a in actors if isinstance(a, unreal.ExponentialHeightFog)]
print("DARKAIR COUNT fog=%d" % len(fogs))
for actor in fogs:
    comp = actor.get_component_by_class(unreal.ExponentialHeightFogComponent)
    print("DARKAIR FOG %s at %s" % (actor.get_actor_label(), actor.get_actor_location()))
    if comp is None:
        continue
    show("FOG", comp, (
        "fog_density", "fog_height_falloff", "fog_inscattering_color",
        "fog_max_opacity", "start_distance", "volumetric_fog",
        "volumetric_fog_scattering_distribution", "volumetric_fog_albedo",
        "volumetric_fog_emissive", "volumetric_fog_extinction_scale",
        "volumetric_fog_distance", "volumetric_fog_static_lighting_scattering_intensity",
        "visible",
    ))

# Local fog volumes, if any exist at all.
try:
    local = [a for a in actors if isinstance(a, unreal.LocalFogVolume)]
    print("DARKAIR COUNT localfog=%d" % len(local))
except AttributeError:
    print("DARKAIR COUNT localfog=<class not in this build>")


# ----------------------------------------------------------- the frame itself
# Bloom, flares and an ambient cubemap all lift a dark frame without appearing
# in any light census. The exposure fields are printed again so one run of one
# tool explains the whole image.
volumes = [a for a in actors if isinstance(a, unreal.PostProcessVolume)]
print("DARKAIR COUNT ppv=%d" % len(volumes))
for volume in volumes:
    settings = volume.get_editor_property("settings")
    print("DARKAIR PPV %s unbound=%s priority=%s enabled=%s" % (
        volume.get_actor_label(),
        volume.get_editor_property("unbound"),
        volume.get_editor_property("priority"),
        volume.get_editor_property("enabled")))
    show("PPV", settings, (
        "auto_exposure_method",
        "override_auto_exposure_min_brightness", "auto_exposure_min_brightness",
        "override_auto_exposure_max_brightness", "auto_exposure_max_brightness",
        "override_auto_exposure_bias", "auto_exposure_bias",
        "override_auto_exposure_speed_down", "auto_exposure_speed_down",
        "override_auto_exposure_speed_up", "auto_exposure_speed_up",
        "override_bloom_intensity", "bloom_intensity",
        "override_bloom_threshold", "bloom_threshold",
        "override_lens_flare_intensity", "lens_flare_intensity",
        "override_ambient_cubemap_intensity", "ambient_cubemap_intensity",
        "ambient_cubemap",
        "override_indirect_lighting_intensity", "indirect_lighting_intensity",
        "override_dynamic_global_illumination_method",
        "dynamic_global_illumination_method",
        "override_lumen_final_gather_lighting_update_speed",
        "override_lumen_skylight_leaking", "lumen_skylight_leaking",
        "override_scene_color_tint", "scene_color_tint",
        "override_film_black_clip", "film_black_clip",
        "override_film_toe", "film_toe",
        "override_film_shoulder", "film_shoulder",
    ))


# --------------------------------------------------- what is actually emitting
# Grouped by circuit so "the store is still bright" has a number behind it.
MAINS = "LLK_Mains"
EMERGENCY = "LLK_Emergency"
buckets = {}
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
    circuit = MAINS if MAINS in tags else (EMERGENCY if EMERGENCY in tags else "UNTAGGED")
    key = (circuit, bool(comp.get_editor_property("visible")))
    entry = buckets.setdefault(key, [0, 0.0, 0.0, 0.0])
    entry[0] += 1
    cd = float(comp.get_editor_property("intensity"))
    entry[1] += cd
    entry[2] = cd if entry[2] == 0.0 else min(entry[2], cd)
    entry[3] = max(entry[3], cd)

for (circuit, visible), (n, total, lo, hi) in sorted(buckets.items()):
    print("DARKAIR LIGHTS %s visible=%s count=%d total_cd=%.1f min=%.2f max=%.2f"
          % (circuit, visible, n, total, lo, hi))

print("DARKAIR DONE")
