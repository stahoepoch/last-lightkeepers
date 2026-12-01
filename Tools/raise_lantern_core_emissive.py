"""The flame was authored two stops ago.

`MI_LLK_LanternCore_Working` holds `CoreEmissive = 0.5`, and that value was
chosen while `BSW_EXPOSURE_LOCK` pinned the store at legacy luminance 1.0 -
EV100 3. The pin moved to 4.0 on 2026-12-01 (DECISIONS row 100, EV100 5,
which is what the light lab measured), and an emissive is a luminance: two
stops of pin is two stops off everything the camera is not adapted for.

This is the same correction the lantern's own intensity needed in the same
commit - 25 cd to 150 - and for exactly the same reason, written down in
`_intensityRaisedNote` in data/lantern.json. The flame's job did not change;
the camera's adaptation did.

Three stops rather than two. The glass became additive in this pass
(`Tools/make_lantern_glass_additive.py`), which means the chamber no longer
hides the dark behind it and instead adds to it, so a value that read as a
solid orange tube against black now reads as a faint wash over it. The first
still after the blend change showed a lantern you could see THROUGH and no
chamber at all. Four is the value that puts the chimney back to being the
brightest thing in the frame, where the only light source in a dark store
belongs.

Chris's slider, raised with a reason rather than quietly: this is the one
number in the lamp that is authored in an asset rather than in code, and the
part table's `EmissiveScale` column is relative to it, so turning it moves
the whole flame together and the gradient keeps its shape.

Idempotent. Content/ is a single-writer lane; this is the only writer.
"""

import os

import unreal

INSTANCE = "/Game/LLK/Materials/MI_LLK_LanternCore_Working"
VALUE = float(os.environ.get("LLK_CORE_EMISSIVE", "4.0"))
if not 0.05 <= VALUE <= 64.0:
    raise RuntimeError("core emissive %r is outside any sane range" % VALUE)

mi = unreal.load_asset(INSTANCE)
if mi is None:
    raise RuntimeError("EMIT %s does not exist" % INSTANCE)

before = unreal.MaterialEditingLibrary.get_material_instance_scalar_parameter_value(
    mi, "CoreEmissive")
print("EMIT before CoreEmissive=%s" % before)

unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(
    mi, "CoreEmissive", VALUE)

after = unreal.MaterialEditingLibrary.get_material_instance_scalar_parameter_value(
    mi, "CoreEmissive")
if abs(after - VALUE) > 1e-4:
    raise RuntimeError("EMIT did not take: %s" % after)
print("EMIT after CoreEmissive=%s" % after)

if not unreal.EditorAssetLibrary.save_asset(INSTANCE):
    raise RuntimeError("EMIT save failed for %s" % INSTANCE)
print("EMIT SAVED %s" % INSTANCE)
print("EMIT DONE")
