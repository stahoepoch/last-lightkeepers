"""Is a round rack actually opaque from the inside? Ask the geometry.

Chris, 2026-11-28, after being shown a camera standing in one:

> *"Fill"*

**This exists because screenshots could not answer the question.** The
opening map runs at an emergency light level, the exposure is still an open
defect, and four stills from inside and beside a rack were each dark enough
to read either way. Meanwhile `round_rack()` builds sixteen garments at a
24 cm pitch that are 68 cm wide, which on paper is a closed ring with
nearly 3x overlap - so "add more clothes" risked being a fix for a problem
that is not there.

So this measures the mesh instead of looking at it. From the middle of the
rack, at a nine-year-old's eye height, it fires rays outward in every
direction and counts how many leave without crossing cloth. A ray that
escapes is a line a machine can see you along.

    py assets/models/boswells/check_rack_occlusion.py

It reads the committed OBJ, imports nothing, and writes nothing.
"""

from math import cos, pi, sin
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
DEFAULT = HERE / "SM_BSW_RoundRack.obj"

# Decision row 90: the player is nine, 134 cm, eye at 0.93 of stature.
EYE_CM = 124.0

# Rays per revolution. 720 is every half degree, which is finer than the
# narrowest gap the generator can produce.
RAYS = 720

# How far out a ray has to get to count as escaped. The rack is 143 across,
# so anything past 90 is clear of it.
ESCAPE_CM = 90.0

# Cloth only. The post, the base disc and the hanger bars are not cover you
# can hide behind, and counting them would flatter the answer.
CLOTH = ("navy", "burgundy", "pine", "oat", "denim", "cream",
         "rose", "charcoal", "mint", "sky", "butter")


def load(path):
    """Positions and triangles, grouped by the material in force."""
    points = []
    tris = []
    material = ""
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.startswith("v "):
            _, x, y, z = line.split()
            points.append((float(x), float(y), float(z)))
        elif line.startswith("usemtl "):
            material = line.split(None, 1)[1].strip()
        elif line.startswith("f "):
            ids = [int(tok.split("/")[0]) - 1 for tok in line.split()[1:]]
            for i in range(1, len(ids) - 1):
                tris.append((material,
                             points[ids[0]], points[ids[i]], points[ids[i + 1]]))
    return points, tris


def hits(origin, direction, tri):
    """Moller-Trumbore. Returns the distance along `direction`, or None."""
    _, a, b, c = tri
    e1 = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
    e2 = (c[0] - a[0], c[1] - a[1], c[2] - a[2])
    p = (direction[1] * e2[2] - direction[2] * e2[1],
         direction[2] * e2[0] - direction[0] * e2[2],
         direction[0] * e2[1] - direction[1] * e2[0])
    det = e1[0] * p[0] + e1[1] * p[1] + e1[2] * p[2]
    if abs(det) < 1e-9:
        return None
    inv = 1.0 / det
    t = (origin[0] - a[0], origin[1] - a[1], origin[2] - a[2])
    u = (t[0] * p[0] + t[1] * p[1] + t[2] * p[2]) * inv
    if u < 0.0 or u > 1.0:
        return None
    q = (t[1] * e1[2] - t[2] * e1[1],
         t[2] * e1[0] - t[0] * e1[2],
         t[0] * e1[1] - t[1] * e1[0])
    v = (direction[0] * q[0] + direction[1] * q[1] + direction[2] * q[2]) * inv
    if v < 0.0 or u + v > 1.0:
        return None
    distance = (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) * inv
    return distance if distance > 1e-6 else None


def main():
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT
    if not path.is_file():
        raise SystemExit("no such OBJ: %s" % path)

    points, tris = load(path)
    cloth = [t for t in tris if t[0] in CLOTH]
    if not cloth:
        raise SystemExit("%s has no cloth materials; it is all frame"
                         % path.name)

    lows = [p[2] for p in points]
    print("%s: %d triangles, %d of them cloth, %.0f cm tall"
          % (path.name, len(tris), len(cloth), max(lows) - min(lows)))

    # The cloth band, so a failure can say whether the eye is simply above
    # or below the garments rather than between them.
    cz = [p[2] for t in cloth for p in t[1:]]
    print("cloth spans z %.1f to %.1f; the eye is at %.0f"
          % (min(cz), max(cz), EYE_CM))

    origin = (0.0, 0.0, EYE_CM)
    escaped = []
    for i in range(RAYS):
        angle = 2 * pi * i / RAYS
        direction = (cos(angle), sin(angle), 0.0)
        nearest = None
        for tri in cloth:
            d = hits(origin, direction, tri)
            if d is not None and (nearest is None or d < nearest):
                nearest = d
        if nearest is None or nearest > ESCAPE_CM:
            escaped.append(angle * 180.0 / pi)

    blocked = RAYS - len(escaped)
    print("%d of %d directions are blocked by cloth (%.1f%%)"
          % (blocked, RAYS, 100.0 * blocked / RAYS))

    if escaped:
        # Group the open directions into arcs, because "40 scattered rays"
        # and "one 20-degree hole" are different problems.
        arcs = []
        run = [escaped[0]]
        for a in escaped[1:]:
            if a - run[-1] <= (360.0 / RAYS) + 1e-6:
                run.append(a)
            else:
                arcs.append((run[0], run[-1]))
                run = [a]
        arcs.append((run[0], run[-1]))
        print("%d open arc(s):" % len(arcs))
        for lo, hi in arcs:
            print("  %6.1f to %6.1f degrees  (%.1f wide)" % (lo, hi, hi - lo))
    else:
        print("No line of sight leaves the middle of this rack at that "
              "height. It is cover.")


if __name__ == "__main__":
    main()
