"""Build a matched pair of scratch worlds from read-only OpeningPass fixtures."""

from pathlib import Path
import math

import unreal


SOURCE = "/Game/LLK_Boswells_OpeningPass"
ROOT = "/Game/LLK/Scratch/JuniorsBlenderPilot"
FILES = Path(unreal.Paths.project_dir()) / "Saved/JuniorsBlenderPilot"
PREFIX = "JuniorsPilot_"
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ASSETS = unreal.EditorAssetLibrary
V = unreal.Vector
R = unreal.Rotator


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def asset(path):
    obj = ASSETS.load_asset(path)
    require(obj, "Missing asset: " + path)
    return obj


def spawn(cls, name, pos, rot=None):
    actor = ACTORS.spawn_actor_from_class(cls, V(*pos), rot or R())
    require(actor, "Spawn failed: " + name)
    actor.set_actor_label(PREFIX + name)
    return actor


def fixture(name, pos, scale, mesh, materials=(), rot=None, block=False):
    actor = spawn(unreal.StaticMeshActor, name, pos, rot)
    component = actor.static_mesh_component
    require(component.set_static_mesh(mesh), "Mesh assignment failed: " + name)
    for index, mat in enumerate(materials):
        component.set_material(index, mat)
    actor.set_actor_scale3d(V(*scale))
    component.set_collision_profile_name("BlockAll" if block else "NoCollision")
    return actor


def read_baseline():
    world = unreal.EditorLoadingAndSavingUtils.load_map(SOURCE)
    require(world and world.get_name() == SOURCE.rsplit("/", 1)[1], "Wrong source level")
    original = {actor.get_actor_label(): actor for actor in ACTORS.get_all_level_actors()}
    figure_key = "BSW_JUNIORS_DRESS_FIGURE_4"
    rail_key = "BSW_JUNIORS_DRESS_RAIL_4"
    figure_y = original[figure_key].get_actor_location().y
    near_y = original[rail_key + "_UPRIGHT_0"].get_actor_location().y
    far_y = original[rail_key + "_UPRIGHT_1"].get_actor_location().y
    rail_ratio = 296 / (far_y - near_y)
    result = []
    for label, actor in sorted(original.items()):
        is_figure = label in (figure_key, figure_key + "_PLINTH", figure_key + "_TOP")
        is_rail = label.startswith(rail_key + "_") and "_ENDCAP_" not in label
        if not (is_figure or is_rail):
            continue
        comp = actor.static_mesh_component
        loc = actor.get_actor_location()
        x, y, z = loc.x + 1650, loc.y, loc.z
        scale = actor.get_actor_scale3d()
        sy = scale.y
        rot = actor.get_actor_rotation()
        if is_figure:
            y += -114 - figure_y
            if label == figure_key:
                # Face the comparison aisle, preserving the authored stance.
                rot = R(yaw=rot.yaw + 90)
        else:
            y = 18 + (y - near_y) * rail_ratio
            if label.endswith("_BAR"):
                sy *= rail_ratio
        result.append((label.removeprefix("BSW_JUNIORS_DRESS_"), (x, y, z),
                       (scale.x, sy, scale.z), comp.static_mesh,
                       [comp.get_material(i) for i in range(comp.get_num_materials())], rot))
    require(len(result) >= 20, "Saved Juniors figure or rack is incomplete")
    print(f"JUNIORS_PILOT copied {len(result)} current Juniors fixture actors")
    return result


def import_mesh(name):
    source = FILES / (name + ".obj")
    require(source.is_file(), "Run the Blender build first: " + str(source))
    ui = unreal.FbxImportUI()
    ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    ui.automated_import_should_detect_type = False
    ui.import_materials = True
    ui.import_textures = False
    ui.static_mesh_import_data.combine_meshes = True
    ui.static_mesh_import_data.generate_lightmap_u_vs = False
    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = ROOT
    task.destination_name = name
    task.options = ui
    task.automated = True
    task.replace_existing = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = asset(ROOT + "/" + name)
    require(isinstance(mesh, unreal.StaticMesh), f"Expected a single static mesh: {name}")
    bounds = mesh.get_bounds()
    require(83 < bounds.box_extent.z < 108 and mesh.get_num_sections(0) >= 6,
            f"Unexpected import scale or missing materials: {name}, {bounds}")
    print(f"JUNIORS_PILOT {name}: {mesh.get_num_sections(0)} sections, {bounds}")
    return mesh


def finish_materials(meshes):
    # OBJ's shininess field does not carry PBR roughness through the importer.
    # Use the colors and the Blender exporter’s Ns conversion directly.
    values = {}
    for source in FILES.glob("SM_JuniorsPilot_*.mtl"):
        for line in source.read_text(encoding="utf-8").splitlines():
            fields = line.split()
            if not fields:
                continue
            if fields[0] == "newmtl":
                name = fields[1]
                values[name] = {}
            elif fields[0] in ("Kd", "Ns"):
                values[name][fields[0]] = [float(value) for value in fields[1:]]
    edit = unreal.MaterialEditingLibrary
    finished = {}
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for name, channels in values.items():
        material_name = "M_JuniorsPilot_" + name
        material_path = ROOT + "/" + material_name
        mat = (asset(material_path) if ASSETS.does_asset_exist(material_path)
               else tools.create_asset(material_name, ROOT, unreal.Material, unreal.MaterialFactoryNew()))
        require(mat, "Could not create " + material_name)
        edit.delete_all_material_expressions(mat)
        color = edit.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -350, 0)
        color.set_editor_property("constant", unreal.LinearColor(*channels["Kd"], 1))
        edit.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
        roughness = 1 - math.sqrt(channels["Ns"][0] / 1000)
        for row, (value, prop) in enumerate((
                (roughness, unreal.MaterialProperty.MP_ROUGHNESS),
                (.7 if name == "BrushedSteel" else 0, unreal.MaterialProperty.MP_METALLIC),
                (.35 if name == "WarmIvoryShell" else .23, unreal.MaterialProperty.MP_SPECULAR))):
            scalar = edit.create_material_expression(mat, unreal.MaterialExpressionConstant, -350, 150 + row * 95)
            scalar.set_editor_property("r", value)
            edit.connect_material_property(scalar, "", prop)
        edit.recompile_material(mat)
        require(ASSETS.save_loaded_asset(mat, False), "Could not save " + name)
        finished[name] = mat
    for mesh in meshes:
        for index, slot in enumerate(mesh.get_editor_property("static_materials")):
            name = slot.material_interface.get_name().removeprefix("M_JuniorsPilot_")
            require(name in finished, "Unexpected imported material: " + name)
            mesh.set_material(index, finished[name])
        require(ASSETS.save_loaded_asset(mesh, False), "Could not save " + mesh.get_name())


BASELINE = read_baseline()
FIGURE = import_mesh("SM_JuniorsPilot_Mannequin")
RAIL = import_mesh("SM_JuniorsPilot_Rack")
finish_materials((FIGURE, RAIL))
CUBE = asset("/Engine/BasicShapes/Cube.Cube")
ARCH = "/Game/LLK/Boswells/Architecture/"
KIT = "/Game/LLK/Boswells/Fixtures/"
CARPET = asset(ARCH + "MI_LLK_Carpet_Juniors")
TILE = asset(ARCH + "M_BSW_StoneTile")
WOOD = asset(KIT + "dark_wood")
OAT = asset(KIT + "oat")
CHARCOAL = asset(KIT + "charcoal")
CREAM = asset(KIT + "cream")


def box(name, pos, size, mat, block=False):
    return fixture(name, pos, tuple(dim / 100 for dim in size), CUBE, (mat,), block=block)


def pool(name, pos, direction, color, intensity, radius, angle):
    actor = spawn(unreal.SpotLight, name, pos, direction)
    comp = actor.get_component_by_class(unreal.SpotLightComponent)
    comp.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    comp.set_intensity(intensity)
    comp.set_light_color(unreal.LinearColor(*color, 1))
    comp.set_attenuation_radius(radius)
    comp.set_outer_cone_angle(angle)
    comp.set_inner_cone_angle(angle * .45)
    comp.set_editor_property("source_radius", 7)
    comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)


def dress_room():
    box("Carpet", (220, 110, -6), (700, 1050, 12), CARPET, True)
    box("Tile circulation aisle", (-305, 110, -6), (350, 1050, 12), TILE, True)
    box("Ceiling", (80, 110, 325), (1140, 1050, 14), OAT, True)
    box("Wall beyond rack", (493, 100, 162), (26, 1040, 324), WOOD, True)
    box("Far partition", (65, 520, 162), (890, 22, 324), WOOD, True)
    box("Near partition", (65, -416, 162), (890, 22, 324), WOOD, True)
    box("Column behind clothes", (200, 179, 161), (36, 40, 322), OAT, True)
    for y in (-171, 16, 203, 390):
        box(f"Wall display back {y}", (470, y, 138), (9, 146, 200), CHARCOAL)
        for z in (33, 87, 153):
            box(f"Wall shelf {y} {z}", (447, y, z), (54, 143, 4), WOOD)
        box(f"Wall trim {y}", (450, y, 236), (57, 146, 8), CREAM)
    box("Aisle emergency housing", (-245, -104, 312), (15, 48, 6), CHARCOAL)
    box("Rear emergency housing", (235, 211, 312), (15, 48, 6), CHARCOAL)
    pool("Aisle emergency spill", (-184, -11, 305), R(pitch=-78, yaw=-15),
         (.72, .83, 1.0), 18, 440, 66)
    pool("Dim rear emergency spill", (235, 211, 305), R(pitch=-71, yaw=180),
         (.87, .76, .55), 8, 485, 67)
    post = spawn(unreal.PostProcessVolume, "Fixed exposure", (0, 0, 0))
    post.set_editor_property("unbound", True)
    settings = post.get_editor_property("settings")
    for limit in ("min", "max"):
        property_name = f"auto_exposure_{limit}_brightness"
        settings.set_editor_property("override_" + property_name, True)
        settings.set_editor_property(property_name, 1.0)
    post.set_editor_property("settings", settings)
    spawn(unreal.PlayerStart, "Matched first person start", (-264, -198, 90), R(yaw=28))
    spawn(unreal.LLKLanternPickup, "Optional wand for manual play", (-177, -212, 43))
    for name, pos, size in (("Display footprint", (0, -114, 18), (144, 140, 36)),
                            ("Rack footprint", (0, 166, 48), (115, 322, 96))):
        collision = box(name, pos, size, WOOD, True)
        collision.set_actor_hidden_in_game(True)


def build(version):
    path = ROOT + "/LLK_JuniorsPilot_" + version
    if ASSETS.does_asset_exist(path):
        world = unreal.EditorLoadingAndSavingUtils.load_map(path)
        require(world, "Could not reload " + path)
        for actor in ACTORS.get_all_level_actors():
            require(actor.get_actor_label().startswith(PREFIX), "Unexpected actor in scratch level")
            require(ACTORS.destroy_actor(actor), "Could not remove prior pilot actor")
    else:
        level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        require(level_editor.new_level(path), "Could not create " + path)
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    require(world.get_name() == path.rsplit("/", 1)[1], "Wrong scratch level")
    dress_room()
    if version == "Before":
        for name, pos, scale, mesh, mats, rot in BASELINE:
            fixture(name, pos, scale, mesh, mats, rot)
    else:
        fixture("Blender display", (0, -114, 0), (1, 1, 1), FIGURE)
        # The OBJ importer may mirror Y when converting to UE handedness.
        rail_y = 1 if RAIL.get_bounds().origin.y > 0 else -1
        fixture("Blender rack", (0, 0, 0), (1, rail_y, 1), RAIL)
    require(unreal.EditorLoadingAndSavingUtils.save_map(world, path), "Could not save " + path)
    print("JUNIORS_PILOT saved " + path)


build("Before")
build("After")
