"""T3D brush text builders shared by the BSP and converter tests."""


def _cross(u, v):
    return (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])


def polygon(vertices, texture, outward=None, wind_backwards=False):
    """One T3D polygon: an outward Normal, the Vertex ring that winds it, and optional bad winding."""
    normal = _cross(
        [vertices[1][k] - vertices[0][k] for k in range(3)],
        [vertices[2][k] - vertices[0][k] for k in range(3)],
    )
    ring = list(vertices)
    if outward and sum(n * o for n, o in zip(normal, outward, strict=True)) < 0:
        normal = tuple(-n for n in normal)
        ring = ring[::-1]
    if wind_backwards:
        ring = ring[::-1]
    lines = [f"          Begin Polygon Texture={texture} Link=0"]
    lines.append("             Origin   " + ",".join(f"{n:+f}" for n in ring[0]))
    lines.append("             Normal   " + ",".join(f"{n:+f}" for n in normal))
    lines.append("             TextureU +1,+0,+0")
    lines.append("             TextureV +0,+1,+0")
    lines += ["             Vertex   " + ",".join(f"{n:+f}" for n in v) for v in ring]
    lines.append("          End Polygon")
    return "\n".join(lines)


def box_polygons(lo, hi, texture, backwards=()):
    """The six outward polygons of an axis-aligned box, some wound backwards on purpose."""
    lo, hi = [float(n) for n in lo], [float(n) for n in hi]
    def corner(i, j, k):
        return tuple(lo[n] if flag == 0 else hi[n] for n, flag in enumerate((i, j, k)))

    centre = [(lo[n] + hi[n]) / 2 for n in range(3)]
    faces = [
        [corner(0, 0, 0), corner(1, 0, 0), corner(1, 1, 0), corner(0, 1, 0)],
        [corner(0, 0, 1), corner(0, 1, 1), corner(1, 1, 1), corner(1, 0, 1)],
        [corner(0, 0, 0), corner(0, 0, 1), corner(1, 0, 1), corner(1, 0, 0)],
        [corner(0, 1, 0), corner(1, 1, 0), corner(1, 1, 1), corner(0, 1, 1)],
        [corner(0, 0, 0), corner(0, 0, 1), corner(0, 1, 1), corner(0, 1, 0)],
        [corner(1, 0, 0), corner(1, 1, 0), corner(1, 1, 1), corner(1, 0, 1)],
    ]
    polygons = []
    for index, face in enumerate(faces):
        middle = [sum(v[k] for v in face) / len(face) for k in range(3)]
        outward = [m - c for m, c in zip(middle, centre, strict=True)]
        polygons.append(polygon(face, texture, outward, index in backwards))
    return polygons


def actor(name, op, polys):
    return (
        f"Begin Actor Class=Brush Name={name}\n"
        f"    CsgOper={op}\n"
        "    Location=(X=0,Y=0,Z=0)\n"
        "    PrePivot=(X=0,Y=0,Z=0)\n"
        "    Begin Brush Name=Model\n"
        "       Begin PolyList\n" + "\n".join(polys) + "\n       End PolyList\n"
        "    End Brush\n"
        "End Actor\n"
    )


def box_brush(name, op, lo, hi, texture, backwards=()):
    return actor(name, op, box_polygons(lo, hi, texture, backwards))
