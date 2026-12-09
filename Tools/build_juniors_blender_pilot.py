"""Run with Blender in background mode. Coordinates are authored in centimeters."""

import math
from pathlib import Path
import random
import sys

import bpy
from mathutils import Quaternion, Vector


OUT = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
OUT.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
RNG = random.Random(812)


def material(name, color, roughness=.77, metal=0):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1)
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = mat.diffuse_color
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metal
    return mat


rust = material("RustKnit", (.30, .055, .033))
rib = material("RustRib", (.24, .040, .027))
stone = material("StoneTwill", (.48, .39, .28))
thread = material("TwillStitch", (.33, .26, .19))
vinyl = material("WarmIvoryShell", (.65, .56, .45), .36)
shoe = material("RubberAndLeather", (.043, .033, .028), .54)
steel = material("BrushedSteel", (.32, .31, .29), .38, .7)
laminate = material("DarkLaminate", (.083, .063, .045), .56)
cream = material("CreamLaminate", (.56, .51, .42), .43)
hanger = material("HangerPlastic", (.044, .045, .045), .56)
tag = material("PaperTag", (.69, .66, .56), .84)
navy = material("MidnightNylon", (.039, .055, .083), .57)
blue = material("IceBlueNylon", (.31, .38, .46), .56)
olive = material("OliveNylon", (.14, .15, .092), .6)
berry = material("PlumNylon", (.14, .069, .081), .62)
taupe = material("TaupeWrapKnit", (.32, .225, .188))
teal = material("PetrolJersey", (.079, .19, .21))


def finish(obj, name, mat, smooth=False):
    obj.name = name
    obj.data.materials.append(mat)
    if smooth and obj.type == "MESH":
        for polygon in obj.data.polygons:
            polygon.use_smooth = True
    return obj


def box(name, center, size, mat, bevel=.65):
    bpy.ops.mesh.primitive_cube_add(size=1, location=center)
    obj = bpy.context.object
    obj.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if bevel:
        modifier = obj.modifiers.new("Rounded edges", "BEVEL")
        modifier.width = bevel
        modifier.segments = 2
        obj.modifiers.new("Weighted normals", "WEIGHTED_NORMAL")
    return finish(obj, name, mat)


def oval(name, center, radii, mat):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12, location=center)
    obj = bpy.context.object
    obj.scale = radii
    return finish(obj, name, mat, True)


def line(name, points, radius, mat):
    curve = bpy.data.curves.new(name, "CURVE")
    curve.dimensions = "3D"
    curve.bevel_depth = radius
    curve.bevel_resolution = 2
    curve.use_fill_caps = True
    spline = curve.splines.new("POLY")
    spline.points.add(len(points) - 1)
    for point, xyz in zip(spline.points, points):
        point.co = (*xyz, 1)
    obj = bpy.data.objects.new(name, curve)
    bpy.context.collection.objects.link(obj)
    return finish(obj, name, mat)


def shell(name, rows, mat, folds=.035, segments=24):
    """Loft elliptical rings through center x/y, height, half-width and half-depth."""
    vertices = []
    for row_index, (x, y, z, width, depth) in enumerate(rows):
        for index in range(segments):
            a = index * math.tau / segments
            r = 1 + folds * (math.cos(5 * a + row_index * .31) + .45 * math.sin(9 * a))
            vertices.append((x + width * math.cos(a) * r, y + depth * math.sin(a) * r, z))
    faces = [tuple(reversed(range(segments)))]
    for row in range(len(rows) - 1):
        for index in range(segments):
            a = row * segments + index
            b = row * segments + (index + 1) % segments
            faces.append((a, b, b + segments, a + segments))
    faces.append(tuple(range(len(vertices) - segments, len(vertices))))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return finish(obj, name, mat, True)


def turn(objects, angle):
    rotation = Quaternion((0, 0, 1), angle)
    for obj in objects:
        obj.location = rotation @ obj.location
        obj.rotation_mode = "QUATERNION"
        obj.rotation_quaternion = rotation


def mannequin():
    box("Veneer display riser", (0, 0, 16), (143, 137, 32), laminate, 1.3)
    box("Cream display deck", (0, 0, 33), (146, 140, 3), cream, .7)
    legs = []
    for sign in (-1, 1):
        x = sign * 10.7
        y = 3 if sign == 1 else -5
        oval("Loafer vamp", (x, y - 4, 40.4), (6.15, 13, 4.55), shoe)
        sole = box("Loafer sole", (x, y - 4, 36.2), (11.6, 24, 2.4), shoe, 1.15)
        sole.rotation_euler.z = sign * .085
        legs.append(shell("Straight leg twill", [(x, y, 42, 6.5, 5.5), (x, y, 47, 7.2, 6),
                                    (x + sign, y + 1, 62, 7.5, 6.7),
                                    (x + sign, y + 1, 81, 8, 7.1),
                                    (x, y + 1, 89, 8.9, 7.1),
                                    (x - sign, y * .5, 106, 10, 8.4),
                                    (sign * 8, 0, 123, 10.2, 9.8)], stone, .07))
        line("Trouser crease", [(x, y - 5.5, 45), (x, y - 6.2, 61),
                                (x + sign, y - 6.5, 82), (x, y * .5 - 8, 104)],
             .15, thread)
    trousers = shell("Trouser seat and waistband", [(0, 0, 107, 14.9, 6.7),
                                                     (0, 0, 114, 17.9, 9.5),
                                                     (0, 0, 121, 19, 10.4),
                                                     (0, 0, 130, 16, 9.8)], stone)
    bpy.context.view_layer.objects.active = trousers
    for leg in legs:
        join = trousers.modifiers.new("Join trousers at crotch", "BOOLEAN")
        join.operation = "UNION"
        join.object = leg
        bpy.ops.object.modifier_apply(modifier=join.name)
        bpy.data.objects.remove(leg, do_unlink=True)
    shell("Rib knit blouse", [(0, 0, 125, 17.7, 10.2), (0, 0, 130, 17.4, 10.1),
                              (-1, 0, 137, 16, 9.8), (-2, 0, 148, 17.6, 11.1),
                              (-2, 1, 156, 20.2, 11.5), (-2, 1, 166, 21, 9.1),
                              (-1, 1, 171, 14, 7.4), (-1, 1, 173, 6.5, 5.5)],
          rust, .05, 40)
    for index in range(-9, 10):
        x = index * 1.56
        points = [(x - dx, y - d * math.sqrt(1 - (x / w) ** 2), z)
                  for dx, y, z, w, d in ((0, 0, 126, 17.7, 10.4), (0, 0, 130, 17.4, 10.5),
                                         (1, 0, 138, 16, 10.2), (2, 0, 149, 18, 11.7),
                                         (2, 1, 157, 20, 12), (2, 1, 163, 20, 10.2))]
        line("Blouse rib", points, .14, rib)
    for sign in (-1, 1):
        x = sign * 23
        swing = -8 if sign < 0 else 7
        shell("Draped sleeve", [(x + sign * 1.5, swing, 113, 4.3, 4.2),
                                (x + sign * 2, swing * .8, 117, 4.8, 5),
                                (x + sign * 3, swing * .44, 127, 5.7, 5.9),
                                (x + sign * 3, 2, 139, 5.8, 6.3),
                                (x + sign, 1, 151, 6.5, 6.6),
                                (x - sign * 4, 1, 165, 6.7, 7.1),
                                (x - sign * 5, 1, 169, 3.8, 4.9)], rust, .074)
        shell("Ribbed cuff", [(x + sign * 1.5, swing, 111.5, 4.35, 4.25),
                              (x + sign * 1.5, swing, 116, 4.65, 4.7)], rib)
        hand = oval("Molded display hand", (x + sign * 1.5, swing - 1, 105),
                    (3.15, 2.5, 7), vinyl)
        hand.rotation_euler.y = sign * .16
        oval("Molded thumb", (x - sign * 1.1, swing - 2.6, 106.7), (1.05, 1.45, 3.5), vinyl)
    shell("Neck collar", [(-1, 0, 170, 7.1, 6.8), (-1, 0, 173, 6.6, 6.0)], rib)
    shell("Fiberglass neck", [(-1, 0, 172, 5.1, 5), (-1, .6, 181, 4.6, 4.7)], vinyl)
    shell("Featureless fiberglass head", [(-2, 0, 178, 3.2, 4),
                                           (-2, -.1, 180, 5.2, 6.3),
                                           (-2, .3, 184, 6.6, 7.5),
                                           (-2.6, 1.2, 190, 7.15, 8.4),
                                           (-3.1, 1.6, 196, 7.1, 8.15),
                                           (-3.5, 1.9, 200, 5.8, 6.7),
                                           (-3.6, 2, 203, 2.4, 3.2),
                                           (-3.6, 2, 203.5, .5, .5)], vinyl, 0, 40)
    # Turn the display to face the scratch aisle.
    turn(list(bpy.context.collection.objects), -math.pi / 2)


def garment(center, index, mat, quilted=False):
    y = center
    cx = RNG.uniform(-4, 4)
    top = 170 + RNG.uniform(-2.2, 2.2)
    length = RNG.uniform(72, 88)
    if index == 0:
        length = 100
    width = RNG.uniform(21, 25)
    depth = 9.5 if quilted else 6.6
    hem = top - length
    rows = [(cx, y, hem, width * .86, depth * .74)]
    for tier in range(1, 10):
        z = hem + (length - 9) * tier / 10
        waist = width * (.88 - .075 * math.sin(math.pi * tier / 10))
        if quilted:
            rows.append((cx, y, z - 2.6, waist, depth * .97))
            rows.append((cx, y, z, waist - .44, depth * .87))
            rows.append((cx, y, z + 2.8, waist, depth))
        else:
            rows.append((cx, y, z, waist, depth))
    rows.extend(((cx, y, top - 10, width * .97, depth), (cx, y, top - 5, width, depth * .85),
                 (cx, y, top, 6.8, depth * .68)))
    shell("Hanging quilted coat" if quilted else "Hanging top", rows, mat,
          .047 if quilted else .087)
    for sign in (-1, 1):
        x = cx + sign * width
        cuff = top - RNG.uniform(44, 58)
        sleeve = []
        for tier in range(13):
            t = tier / 12
            puff = .5 * (tier % 2) if quilted else 0
            sleeve.append((x + sign * (7 - 8 * t), y - 1.7 * (1 - t),
                           cuff + (top - 7 - cuff) * t, 4.8 + 1.9 * t + puff, 4.2 + 2 * t + puff))
        shell("Hanging sleeve", sleeve, mat, .073)
    if quilted:
        line("Coat zipper tape", [(cx, y - depth, hem + 2), (cx, y - depth - .1, top - 11),
                                  (cx, y - depth * .77, top - 2)], .34, hanger)
        box("Zipper pull", (cx + .7, y - depth - .18, top - 13), (.74, .55, 2.05), steel, .2)
    elif index == 0:
        line("Wrap collar and belt", [(cx - 9, y - 4, top - 1),
                                      (cx + 10, y - 7, top - 37),
                                      (cx - 18, y - 6, top - 42)], .71, mat)
    # A molded hanger behind the shoulder and a separate metal hook over the bar.
    line("Hanger shoulders", [(cx - width + 2, y, top - 7), (cx, y, top + 5),
                               (cx + width - 2, y, top - 7)], .68, hanger)
    line("Hanger hook", [(cx, y, top + 3), (0, y, 183),
                           (-3, y, 187), (-2, y, 191),
                           (2, y, 192), (4, y, 189), (4, y, 186)], .37, steel)
    if index % 3 != 1:
        box("Paper hangtag", (cx + 8, y - depth - .7, top - 23), (2.7, .3, 5.6), tag, .12)


def rack():
    box("Rectangular brushed rail", (0, 166, 188), (3.8, 322, 3.7), steel)
    for y in (18, 314):
        box("Slotted rail post", (0, y, 96), (4.2, 4.2, 184), steel, .46)
        box("Steel rolling foot", (0, y, 8.2), (113, 5.3, 4.9), steel)
        for x in (-49, 49):
            wheel = oval("Black caster", (x, y, 4.1), (3.5, 2.0, 3.7), hanger)
            wheel.rotation_euler.y = .12
    colors = (taupe, rust, teal, teal, navy, navy, blue, blue, olive, olive, berry, berry,
              navy, navy, blue, rust, teal, berry, berry, olive)
    for index, mat in enumerate(colors):
        garment(16 + index * 15.6, index, mat, mat in (navy, blue, olive, berry))


def export(name, objects):
    bpy.ops.object.select_all(action="DESELECT")
    graph = bpy.context.evaluated_depsgraph_get()
    export_objects = []
    # Bake export copies so Blender's editable seams and curves remain in the
    # source file. Every face gets UVs, including converted curve geometry.
    for obj in sorted(objects, key=lambda item: item.name):
        evaluated = obj.evaluated_get(graph)
        mesh = bpy.data.meshes.new_from_object(evaluated, depsgraph=graph)
        uv = mesh.uv_layers.new(name="Pilot UV")
        for polygon in mesh.polygons:
            axis = max(range(3), key=lambda i: abs(polygon.normal[i]))
            u, v = (i for i in range(3) if i != axis)
            for index in polygon.loop_indices:
                coordinate = mesh.vertices[mesh.loops[index].vertex_index].co
                uv.data[index].uv = (coordinate[u] / 100, coordinate[v] / 100)
        copy = bpy.data.objects.new(obj.name + " export", mesh)
        bpy.context.collection.objects.link(copy)
        copy.matrix_world = obj.matrix_world.copy()
        copy.select_set(True)
        export_objects.append(copy)
    bpy.ops.wm.obj_export(filepath=str(OUT / (name + ".obj")), export_selected_objects=True,
                          forward_axis="Y", up_axis="Z", export_materials=True,
                          export_normals=True, apply_modifiers=True, export_triangulated_mesh=True,
                          export_object_groups=False, export_material_groups=False)
    for obj in export_objects:
        mesh = obj.data
        bpy.data.objects.remove(obj, do_unlink=True)
        bpy.data.meshes.remove(mesh)


mannequin()
figure = set(bpy.context.collection.objects)
rack()
rail = set(bpy.context.collection.objects) - figure
for name, objects in (("Mannequin", figure), ("Rack", rail)):
    collection = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(collection)
    for obj in objects:
        for current in list(obj.users_collection):
            current.objects.unlink(obj)
        collection.objects.link(obj)
    export("SM_JuniorsPilot_" + name, objects)

# Move only the editable display in the source file so the two assemblies can
# be inspected together. The exports keep independent, floor-level pivots.
for obj in figure:
    obj.location.y -= 114
bpy.context.scene.unit_settings.system = "METRIC"
bpy.context.scene.unit_settings.scale_length = .01
bpy.ops.object.select_all(action="DESELECT")
bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "Juniors_Pilot.blend"))
