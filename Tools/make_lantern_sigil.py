"""Build the order's mark as a LIGHT FUNCTION, so the lantern projects a sign.

`docs/THE-LANTERN.md`'s *Present* verb says that at a service port the keeper
"focuses the lantern's inspection beam to present a valid maintenance pattern"
and "the building responds because the Lightkeeper's issued equipment is doing
a job it recognises". That is recognition by SIGN, and the order it belongs to
is, by `PREMISE.md`, an inherited one that keeps records and keeps a light
burning. So the aperture is a sigil plate and the beam carries its mark.

A light function material is exactly a gobo: Unreal multiplies the light by
this material's emissive, per pixel, in the light's own projected space. One
texture, one TextureSample, one connection - no C++ and nothing per frame.

Written as a tool rather than done by hand in the editor because `LANES.md`
gives Content one writer and a script is reviewable; run it with
`Tools/run_editor_python.ps1`.
"""
import unreal

TAG = "SIGIL"
TEX = "/Game/LLK/Materials/T_LLK_LanternSigil"
MAT = "/Game/LLK/Materials/M_LLK_LanternSigil"


def say(*parts):
    unreal.log("%s %s" % (TAG, " ".join(str(p) for p in parts)))


tex = unreal.EditorAssetLibrary.load_asset(TEX)
if tex is None:
    raise RuntimeError("SIGIL no texture at %s - import it first" % TEX)

tools = unreal.AssetToolsHelpers.get_asset_tools()
# `does_asset_exist` rather than a load: loading a missing asset LOGS AN
# ERROR even when the miss is the normal path, and a tool that prints an
# error on its happy path teaches everyone to ignore its errors.
existing = (unreal.EditorAssetLibrary.load_asset(MAT)
            if unreal.EditorAssetLibrary.does_asset_exist(MAT) else None)
if existing is not None:
    say("material exists, rebuilding its graph")
    material = existing
else:
    material = tools.create_asset(
        MAT.rsplit("/", 1)[1], MAT.rsplit("/", 1)[0],
        unreal.Material, unreal.MaterialFactoryNew())

# A light function is unlit by definition: Unreal reads only its emissive and
# multiplies the light by it. Setting the domain FIRST means the editor stops
# asking for the inputs a surface needs.
material.set_editor_property("material_domain", unreal.MaterialDomain.MD_LIGHT_FUNCTION)

sample = unreal.MaterialEditingLibrary.create_material_expression(
    material, unreal.MaterialExpressionTextureSample, -400, 0)
sample.set_editor_property("texture", tex)

# **The output name matters and a wrong one fails quietly.** "RGB" was
# accepted - the call returned True - and the light still threw a plain pool,
# because a connection that reports success and carries no signal is
# indistinguishable from a light function evaluating to one everywhere. The
# empty name is the expression's FIRST output, which is what a TextureSample's
# colour is, and it is the form that actually carries.
connected = False
for output in ("", "RGB"):
    connected = unreal.MaterialEditingLibrary.connect_material_property(
        sample, output, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    say("emissive via %r:" % output, connected)
    if connected:
        break

unreal.MaterialEditingLibrary.recompile_material(material)
unreal.EditorAssetLibrary.save_asset(MAT)
say("SAVED", MAT, "domain",
    material.get_editor_property("material_domain"))
