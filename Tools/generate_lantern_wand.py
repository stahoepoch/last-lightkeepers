"""Author the Inspection Wand as OBJ masters, in centimetres, Z up.

`DECISIONS.md` row 104 locks the housing: a short sealed-cell inspection wand
with a mechanical iris as the Hooded / Working / Open dial and a glass cube in
a lattice window that faces the child. `docs/LANTERN-LOOKDEV.md` records why it
is being authored rather than refined further in primitives: **the iris cannot
read as a mechanism built out of cubes.** Nine straight bars imply an aperture
changing size; they cannot imply a spiral of overlapping curved leaves at the
size the head occupies in frame.

So the one shape that had to be authored is the blade, and it is authored once:
a single crescent leaf in its own frame, hinged at the rim, which the runtime
instances nine times and rolls together. That is how a real iris is built, and
it means the three dial states are one number rather than three sets of
geometry.

Four masters, because they move or shade differently:

    Body    the grip, barrel, lattice, head and wheel - one rigid piece
    Cell    the sealed cube, which is the only emissive surface
    Blade   one iris leaf, instanced and rolled by the dial
    Bowl    the reflector behind the blades

Same convention as `Tools/generate_boswells_opening_hauler.py`: centimetres in
a local OBJ, Z up, imported by `Tools/import_lantern_wand.py`. The wand is
modelled along **+X**, which is the way it is carried - the barrel points where
the beam goes - so nothing has to be rotated at import.
"""

from math import atan2, cos, hypot, pi, sin
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets" / "models" / "lantern"


class Mesh:
    """Vertices and faces in OBJ's 1-based indexing, with a material group."""

    def __init__(self, name):
        self.name = name
        self.vertices = []
        self.groups = {}
        self.group = None

    def use(self, material):
        self.group = material
        self.groups.setdefault(material, [])

    def add(self, points, face_sets):
        first = len(self.vertices) + 1
        self.vertices.extend(points)
        for ids in face_sets:
            self.groups[self.group].append(tuple(first + i for i in ids))

    def box(self, x0, x1, y0, y1, z0, z1):
        self.add(
            [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
             (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)],
            [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4),
             (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)])

    def lathe(self, profile, sides=28, close_ends=True):
        """Revolve a profile of (x, radius) pairs about the X axis.

        This is what a turned barrel IS, and it is why the authored body can
        have a shoulder, a knurl band and a taper where the primitive one had
        a stack of cylinders with visible seams between them.
        """
        rings = []
        for x, radius in profile:
            first = len(self.vertices) + 1
            for n in range(sides):
                a = 2 * pi * n / sides
                self.vertices.append((x, radius * cos(a), radius * sin(a)))
            rings.append(first)
        for lower, upper in zip(rings, rings[1:]):
            for n in range(sides):
                m = (n + 1) % sides
                self.groups[self.group].append(
                    (lower + n, lower + m, upper + m, upper + n))
        if close_ends:
            for ring, reverse in ((rings[0], True), (rings[-1], False)):
                ids = [ring + n for n in range(sides)]
                self.groups[self.group].append(
                    tuple(reversed(ids)) if reverse else tuple(ids))

    def write(self, path, comment):
        lines = ["# " + comment, "mtllib LanternWand.mtl", "o " + self.name]
        for x, y, z in self.vertices:
            lines.append("v %.4f %.4f %.4f" % (x, y, z))
        for material, faces in self.groups.items():
            if not faces:
                continue
            lines.append("usemtl " + material)
            for face in faces:
                lines.append("f " + " ".join(str(i) for i in face))
        path.write_text("\n".join(lines) + "\n", encoding="utf-8")
        return len(self.vertices), sum(len(f) for f in self.groups.values())


# ---------------------------------------------------------------- the body
def build_body():
    m = Mesh("SM_LLK_LanternWand_Body")
    m.use("LanternMetal")

    # Grip, barrel and head as one turned profile. The knurl band and the
    # shoulders are steps in the radius rather than separate rings stacked on
    # top, which is the seam the primitive wand could never hide.
    # **Two turnings, not one, and the gap between them is the point.** The
    # first draft lathed a single profile from pommel to rim, which wrapped a
    # solid barrel straight through the cell bay and sealed the cube inside
    # it: the lattice was a cage around a closed tube, and the first still of
    # it showed a dark window. The window has to be an actual hole, so the
    # body is the grip turning and the head turning with nothing but the
    # lattice spanning between them.
    m.lathe([
        (-14.2, 0.0), (-14.2, 2.3), (-13.8, 2.5),      # pommel
        (-13.4, 2.5), (-13.2, 2.1),
        (-12.6, 2.1), (-12.4, 2.35), (-11.2, 2.35), (-11.0, 2.1),   # knurl
        (-10.4, 2.1), (-10.2, 2.35), (-9.0, 2.35), (-8.8, 2.1),
        (-8.2, 2.1), (-8.0, 2.35), (-6.8, 2.35), (-6.6, 2.1),
        (-5.6, 2.1), (-5.4, 2.6), (-4.8, 2.6), (-4.6, 2.2),         # collar
        (-3.4, 2.2), (-3.2, 3.3), (-2.6, 3.4), (-2.6, 2.3),         # bay mouth
        (-2.4, 2.3), (-2.4, 0.0),
    ])
    # **The head is a tube, not a plug, for the reason the bay is a hole.**
    # Closed, it swallowed the reflector and the blades whole and the front of
    # the wand photographed black. The profile runs out along the outside and
    # back along a bore, so the aperture is something light can come through.
    m.lathe([
        (6.0, 2.4), (6.2, 2.4), (6.2, 3.6),                         # bay mouth
        (6.4, 3.5), (6.8, 3.7), (7.6, 3.9), (8.4, 3.9),             # head
        (8.6, 4.55), (9.4, 4.65), (9.6, 4.5), (9.8, 4.5),           # rim
        (9.8, 3.3),                                                 # front lip
        (9.6, 3.3), (7.0, 3.25), (6.2, 3.2), (6.0, 3.2),            # the bore
        (6.0, 2.4),                                                 # back annulus
    ], close_ends=False)

    # The lattice window. Four rails and three hoops around the cell bay, so
    # the cube shows from every side: the whole reason this housing beat the
    # others is that the carrier can see his own lantern is lit.
    for y, z in ((3.15, 3.15), (3.15, -3.15), (-3.15, 3.15), (-3.15, -3.15)):
        m.box(-2.4, 6.0, y - 0.32, y + 0.32, z - 0.32, z + 0.32)
    for x in (-2.4, 1.8, 6.0):
        for y0, y1, z0, z1 in ((3.15, 3.15, -3.15, 3.15), (-3.15, -3.15, -3.15, 3.15),
                               (-3.15, 3.15, 3.15, 3.15), (-3.15, 3.15, -3.15, -3.15)):
            m.box(x - 0.3, x + 0.3,
                  min(y0, y1) - 0.3, max(y0, y1) + 0.3,
                  min(z0, z1) - 0.3, max(z0, z1) + 0.3)
    # Rivets, which are what say "issued and serviced" rather than "printed".
    for x in (-2.4, 1.8, 6.0):
        for ang in range(0, 360, 45):
            a = ang * pi / 180.0
            cy, cz = 3.6 * cos(a), 3.6 * sin(a)
            m.box(x - 0.22, x + 0.22, cy - 0.22, cy + 0.22, cz - 0.22, cz + 0.22)

    # The glyph wheel, on the flank where a thumb reaches it. Not the pommel:
    # the concept pass rejected that placement because it reads as a face.
    first = len(m.vertices) + 1
    for n in range(20):
        a = 2 * pi * n / 20
        m.vertices.append((-3.0 + 1.9 * cos(a), 3.1, -1.0 + 1.9 * sin(a)))
    for n in range(20):
        a = 2 * pi * n / 20
        m.vertices.append((-3.0 + 1.9 * cos(a), 3.9, -1.0 + 1.9 * sin(a)))
    for n in range(20):
        p = (n + 1) % 20
        m.groups[m.group].append((first + n, first + p,
                                  first + 20 + p, first + 20 + n))
    m.groups[m.group].append(tuple(first + 20 + n for n in range(20)))
    m.groups[m.group].append(tuple(reversed([first + n for n in range(20)])))
    return m


# ---------------------------------------------------------------- the cell
def build_cell():
    m = Mesh("SM_LLK_LanternWand_Cell")
    m.use("LanternCore")
    # A sealed cube. The first draft chamfered it by insetting each face,
    # which left six discs with open gaps where the bevels should have been -
    # a shape that is not closed, and additive glass would have shown straight
    # through the seams. Square, and watertight.
    s = 2.0
    m.box(-s, s, -s, s, -s, s)
    return m


# --------------------------------------------------------------- the blade
def build_blade():
    """One iris leaf, hinged at the rim, in its own frame.

    The leaf lies in the YZ plane with its hinge at the origin, so the runtime
    places nine of these around the aperture and rolls them all by one angle.
    A crescent, not a wedge: the outer and inner edges are arcs struck from the
    same offset centre, which is what makes the leaves overlap into a spiral as
    they close instead of meeting like the spokes of a wheel.
    """
    m = Mesh("SM_LLK_LanternWand_Blade")
    m.use("LanternMetal")
    centre = (3.9, 2.6)
    r_out, r_in = 4.55, 3.35
    a0, a1 = atan2(-centre[1], -centre[0]), atan2(-centre[1], -centre[0]) + 1.02
    steps = 10
    thick = 0.18
    for x in (-thick, thick):
        for i in range(steps + 1):
            a = a0 + (a1 - a0) * i / steps
            m.vertices.append((x, centre[0] + r_out * cos(a), centre[1] + r_out * sin(a)))
        for i in range(steps, -1, -1):
            a = a0 + (a1 - a0) * i / steps
            m.vertices.append((x, centre[0] + r_in * cos(a), centre[1] + r_in * sin(a)))
    ring = 2 * (steps + 1)
    base = len(m.vertices) - 2 * ring + 1
    for i in range(ring):
        j = (i + 1) % ring
        m.groups[m.group].append((base + i, base + j, base + ring + j, base + ring + i))
    m.groups[m.group].append(tuple(base + i for i in range(ring)))
    m.groups[m.group].append(tuple(reversed([base + ring + i for i in range(ring)])))
    return m


# ---------------------------------------------------------------- the bowl
def build_bowl():
    m = Mesh("SM_LLK_LanternWand_Bowl")
    m.use("LanternCore")
    # A parabolic-ish reflector, open forward. It is emissive rather than
    # reflective on purpose: the housing receives no light at all (a cage five
    # centimetres from its own source blows out), so the bowl has to carry its
    # own glow or the blades have nothing to be seen against.
    profile = []
    for i in range(9):
        t = i / 8.0
        # Kept inside the head's 3.2 cm bore: a reflector wider than the hole
        # it sits in is a reflector buried in metal.
        profile.append((-2.2 + 2.2 * t, 0.35 + 2.75 * (t ** 0.62)))
    m.lathe(profile, sides=24, close_ends=False)
    return m


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "LanternWand.mtl").write_text(
        "# Two slots: the housing, which receives no light, and the core.\n"
        "newmtl LanternMetal\nKd 0.12 0.12 0.13\n\n"
        "newmtl LanternCore\nKd 1.00 0.82 0.56\n", encoding="utf-8")
    for build, comment in (
            (build_body, "Inspection Wand body: grip, barrel, lattice, head, wheel"),
            (build_cell, "Inspection Wand sealed cell"),
            (build_blade, "Inspection Wand iris leaf, hinged at the rim"),
            (build_bowl, "Inspection Wand reflector bowl")):
        mesh = build()
        count = len(mesh.vertices)
        for material, faces in mesh.groups.items():
            for face in faces:
                for index in face:
                    if not 1 <= index <= count:
                        raise RuntimeError(
                            "%s: face index %d outside 1..%d in %s"
                            % (mesh.name, index, count, material))
                if len(set(face)) != len(face):
                    raise RuntimeError("%s: degenerate face %s" % (mesh.name, face))
        counts = mesh.write(OUT / (mesh.name + ".obj"), comment)
        print("%-34s %5d verts %5d face indices" % (mesh.name, counts[0], counts[1]))


if __name__ == "__main__":
    main()
