"""Import the order's mark as a texture for the lantern's light function.

Source art is `assets/art/lantern-sigil.png`, which `LANES.md` puts in
Claude's lane; the imported `.uasset` lands in Content, which has one writer.
Masks are not colour: the texture is brought in as a MASK so Unreal does not
apply sRGB to it, because a gobo is a multiplier and a gamma curve on a
multiplier is a sigil with the wrong edges.
"""
import unreal

SRC = r"C:\Users\chris\Documents\Last-Lightkeepers\assets\art\lantern-sigil.png"
DEST = "/Game/LLK/Materials"
NAME = "T_LLK_LanternSigil"

task = unreal.AssetImportTask()
task.filename = SRC
task.destination_path = DEST
task.destination_name = NAME
task.automated = True
task.replace_existing = True
task.save = True

unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

asset = unreal.EditorAssetLibrary.load_asset("%s/%s" % (DEST, NAME))
if asset is None:
    raise RuntimeError("SIGIL import produced no asset")

asset.set_editor_property("srgb", False)
asset.set_editor_property("compression_settings",
                          unreal.TextureCompressionSettings.TC_MASKS)
# A sigil is a hard-edged figure; clamping stops the projector tiling the
# mark across the whole cone when the beam is wider than the plate.
asset.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
asset.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
unreal.EditorAssetLibrary.save_asset("%s/%s" % (DEST, NAME))
unreal.log("SIGIL imported %s/%s" % (DEST, NAME))
