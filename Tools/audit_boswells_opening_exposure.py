"""Why the opening map is bright: exposure, sky, and what the lights actually are.

Both existing exposure tools - `lock_boswells_exposure.py` and
`audit_boswells_exposure.py` - are hard-wired to `/Game/LLK_Boswells_ApparelPass`.
The map Chris plays is `LLK_Boswells_OpeningPass`. So every exposure
measurement this project has ever made was made in a map he does not walk.
This one reads the map he does.

Read-only. Loads the map, saves nothing.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
TAG = "OPENING_EXPOSURE"

MAINS_TAG = "LLK_Mains"
EMERGENCY_TAG = "LLK_Emergency"


def say(message):
    unreal.log(TAG + " " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError("wrong map")
level = unreal.get_editor_subsystem(
    unreal.EditorActorSubsystem).get_all_level_actors()
say("actors in the level: %d" % len(level))

# ---------------------------------------------------------------- exposure

EXPOSURE_FIELDS = (
    "auto_exposure_method",
    "auto_exposure_bias",
    "auto_exposure_min_brightness",
    "auto_exposure_max_brightness",
    "auto_exposure_speed_up",
    "auto_exposure_speed_down",
    "auto_exposure_apply_physical_camera_exposure",
    "override_auto_exposure_method",
    "override_auto_exposure_bias",
    "override_auto_exposure_min_brightness",
    "override_auto_exposure_max_brightness",
    "override_auto_exposure_apply_physical_camera_exposure",
    "bloom_intensity",
    "override_bloom_intensity",
    "lumen_scene_lighting_quality",
)

volumes = [a for a in level if isinstance(a, unreal.PostProcessVolume)]
say("post-process volumes: %d" % len(volumes))
for volume in volumes:
    settings = volume.get_editor_property("settings")
    say("VOLUME %s  unbound=%s priority=%.1f blend=%.2f enabled=%s"
        % (volume.get_actor_label(), volume.get_editor_property("unbound"),
           volume.get_editor_property("priority"),
           volume.get_editor_property("blend_weight"),
           volume.get_editor_property("enabled")))
    for name in EXPOSURE_FIELDS:
        try:
            say("   %-56s %s" % (name, settings.get_editor_property(name)))
        except Exception as exc:
            say("   %-56s UNREADABLE: %s" % (name, str(exc).splitlines()[0]))
    # What a legacy min=max lock means in stops, which is the only form the
    # number is comparable in.
    try:
        lo = float(settings.get_editor_property("auto_exposure_min_brightness"))
        hi = float(settings.get_editor_property("auto_exposure_max_brightness"))
        import math
        for label, value in (("min", lo), ("max", hi)):
            if value > 0.0:
                say("   %s %.4f legacy luminance == EV100 %.2f"
                    % (label, value, math.log(value / 0.125, 2.0)))
    except Exception:
        pass

# -------------------------------------------------------------------- sky

SKY_CLASSES = {
    "DirectionalLight": unreal.DirectionalLight,
    "SkyLight": unreal.SkyLight,
    "SkyAtmosphere": unreal.SkyAtmosphere,
    "ExponentialHeightFog": unreal.ExponentialHeightFog,
    "VolumetricCloud": getattr(unreal, "VolumetricCloud", None),
}
for name, cls in SKY_CLASSES.items():
    if cls is None:
        continue
    found = [a for a in level if isinstance(a, cls)]
    say("SKY %-22s %d  %s"
        % (name, len(found), ", ".join(a.get_actor_label() for a in found)))
    for actor in found:
        for comp in actor.get_components_by_class(unreal.SceneComponent):
            if isinstance(comp, unreal.LightComponentBase):
                try:
                    say("   %s intensity=%.3f visible=%s mobility=%s"
                        % (comp.get_name(),
                           comp.get_editor_property("intensity"),
                           comp.is_visible(),
                           actor.get_editor_property("root_component")
                           .get_editor_property("mobility")))
                except Exception as exc:
                    say("   %s unreadable: %s" % (comp.get_name(),
                                                  str(exc).splitlines()[0]))

# ----------------------------------------------------------------- lights

mains_on = mains_off = 0
emer_on = emer_off = 0
untagged = []
emer_intensities = {}
mains_intensities = {}

for actor in level:
    if not isinstance(actor, unreal.Light):
        continue
    comp = actor.light_component
    visible = comp.is_visible()
    intensity = round(float(comp.get_editor_property("intensity")), 2)
    if actor.actor_has_tag(MAINS_TAG):
        mains_intensities[intensity] = mains_intensities.get(intensity, 0) + 1
        if visible:
            mains_on += 1
        else:
            mains_off += 1
    elif actor.actor_has_tag(EMERGENCY_TAG):
        emer_intensities[intensity] = emer_intensities.get(intensity, 0) + 1
        if visible:
            emer_on += 1
        else:
            emer_off += 1
    else:
        untagged.append((actor.get_actor_label(), intensity, visible))

say("MAINS      visible=%d hidden=%d  intensities=%s"
    % (mains_on, mains_off, sorted(mains_intensities.items())))
say("EMERGENCY  visible=%d hidden=%d  intensities=%s"
    % (emer_on, emer_off, sorted(emer_intensities.items())))
say("UNTAGGED LIGHTS: %d  (these answer to no circuit at all)" % len(untagged))
for label, intensity, visible in sorted(untagged)[:40]:
    say("   UNTAGGED %-54s %8.2f visible=%s" % (label, intensity, visible))

# Emissive surfaces are light too, and they answer to nothing.
emissive = {}
for actor in level:
    if not isinstance(actor, unreal.StaticMeshActor):
        continue
    label = actor.get_actor_label()
    key = None
    for prefix in ("BSW_FIXTURE", "BSW_SIGN", "BSW_MAINS", "BSW_EMERGENCY"):
        if label.startswith(prefix):
            key = prefix
    if key:
        emissive[key] = emissive.get(key, 0) + 1
say("emissive fixture families: %s" % sorted(emissive.items()))

say("DONE")
