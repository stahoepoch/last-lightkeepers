"""Make the lantern's glass behave like glass, so a flame can be inside it.

Chris, 2026-12-01: *"keep on the lantern look. It's the future."*

`M_LLK_LanternCore` is an UNLIT, TWO-SIDED, **OPAQUE** material, and the
chimney is seven stacked cylinders wearing it. Opaque is why the flame in
that chimney can only ever be a tube of one colour at seven brightnesses:
anything nested inside is hidden by the front wall of the segment around it,
so a hot core cannot be built out of geometry while the glass is a wall.

Additive rather than translucent, and the reason is not cost. Ten nested
two-sided shells under BLEND_TRANSLUCENT have to be sorted against each
other, per draw, and sorting nested geometry by its centre is the one case
that has no right answer - the lamp would flicker between orderings as the
keeper turned. Additive does not sort: light adds in any order. It is also
what a flame IS, physically: emission along the view ray, summed. The hot
core then shows through its own chimney because its light is added to it.

Two consequences, both accepted deliberately:

  * the glass no longer occludes the cage bars behind it. A clear glass
    chimney does not occlude them in life either.
  * an unlit chamber is invisible rather than black. `MatchCoreGlowToLantern`
    now drives the emissive to zero when the flame is out, so the lamp in a
    dark hand reads as an empty cage - which is what a cold lantern is.

M_LLK_LanternCore has exactly one referencer, MI_LLK_LanternCore_Working
(checked, not assumed), so this changes the look of nothing else.

Content/ is a single-writer lane; this is the only writer. Idempotent.
"""

import unreal

MATERIAL = "/Game/LLK/Materials/M_LLK_LanternCore"
INSTANCE = "/Game/LLK/Materials/MI_LLK_LanternCore_Working"

material = unreal.load_asset(MATERIAL)
if material is None:
    raise RuntimeError("GLASS %s does not exist - refusing to guess at another material" % MATERIAL)
if not isinstance(material, unreal.Material):
    raise RuntimeError("GLASS %s is a %s, not a Material" % (MATERIAL, material.get_class().get_name()))

registry = unreal.AssetRegistryHelpers.get_asset_registry()
referencers = [str(r) for r in registry.get_referencers(
    MATERIAL, unreal.AssetRegistryDependencyOptions())]
# The claim this tool is allowed to act on. A second referencer means some
# other part of the game wears this material and would change look with it.
unexpected = [r for r in referencers if r not in (INSTANCE, MATERIAL)]
if unexpected:
    raise RuntimeError(
        "GLASS %s is also worn by %s - refusing to change a shared material's "
        "blend mode without a decision" % (MATERIAL, unexpected))
print("GLASS referencers %s" % (referencers,))

before = material.get_editor_property("blend_mode")
print("GLASS before blend_mode=%s shading=%s two_sided=%s"
      % (before,
         material.get_editor_property("shading_model"),
         material.get_editor_property("two_sided")))

material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
# Unlit stays unlit: the chamber is its own light and receives none, which is
# the same claim the mesh parts make by sitting on an unused lighting channel.
material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property("two_sided", True)

unreal.MaterialEditingLibrary.recompile_material(material)

after = material.get_editor_property("blend_mode")
if after != unreal.BlendMode.BLEND_ADDITIVE:
    raise RuntimeError("GLASS blend mode did not take: %s" % after)
print("GLASS after blend_mode=%s" % after)

if not unreal.EditorAssetLibrary.save_asset(MATERIAL):
    raise RuntimeError("GLASS save failed for %s" % MATERIAL)
print("GLASS SAVED %s" % MATERIAL)
print("GLASS DONE")
