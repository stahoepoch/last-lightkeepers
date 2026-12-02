"""Import the authored Inspection Wand masters from assets/models/lantern.

Run with Tools/run_editor_python.ps1 while the editor is closed. Same shape as
Tools/import_boswells_fixture_kit.py, which is this project's path for
authored OBJ masters: generate with a tool, keep the source in assets/, import
it reproducibly rather than hand-placing a binary.
"""

from pathlib import Path

import unreal

ROOT = Path(unreal.Paths.project_dir())
SOURCE = ROOT / "assets" / "models" / "lantern"
DEST = "/Game/LLK/Lantern"
NAMES = (
    "SM_LLK_LanternWand_Body",
    "SM_LLK_LanternWand_Cell",
    "SM_LLK_LanternWand_Blade",
    "SM_LLK_LanternWand_Bowl",
)


def log(message):
    unreal.log("WAND_IMPORT " + message)


def main():
    for name in NAMES:
        source = SOURCE / (name + ".obj")
        if not source.exists():
            raise RuntimeError("missing source " + str(source))
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(source))
        task.set_editor_property("destination_path", DEST)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        task.set_editor_property("replace_existing", True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

        mesh = unreal.EditorAssetLibrary.load_asset(DEST + "/" + name)
        if not isinstance(mesh, unreal.StaticMesh):
            raise RuntimeError("import did not make a StaticMesh: " + name)
        bounds = mesh.get_bounds()
        log("IMPORTED %s extent=%s sections=%d" % (
            name, bounds.box_extent, mesh.get_num_sections(0)))
    log("COMPLETE")


main()
