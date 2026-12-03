import json
import math
import struct
import warehouse_surface as ws
from typing import NamedTuple

CELL_SIZE = 2.0
WALL_HEADROOM = 1000.0
WALL_DROP = 28.0
STEP_TOLERANCE = 12.0
STEP_HEIGHT = 1.925  # 50 Unreal units at the KF1 port's scale: how high the player walks up without jumping
DROP_HEIGHT = 5.0  # how far off a ledge the player steps down and keeps walking
CROUCH_HEIGHT = 2.0  # the clearance a crouching player needs, so anything above it is not a wall
LEVEL_TOLERANCE = 0.5  # surfaces closer than this in one cell column are the same floor
STAND_SLOPE_DEGREES = 30.0  # steepest face the player stays on: a 24 degree anchor holds, a 36 degree one slides off
MAX_LEVELS = 6  # runaway guard for how many floors one cell column may hold
BOSS_PORTAL_HIDDEN_CHILDREN = ["BottomPiece"]


def reverse_winding(indices):
    return [index for a, b, c in zip(*[iter(indices)] * 3, strict=True) for index in (a, c, b)]


def _plane(a, b, c):
    """A face's edge vectors and plan cross product, or None where it has no plan area to cover."""
    ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
    span = ux * vz - uz * vx
    return None if abs(span) <= ws.EPSILON else (ux, uy, uz, vx, vy, vz, span)


def _covered(a, b, c, plane, cell):
    """The grid cells whose centre falls inside a face's plan projection, with the surface height at each."""
    ux, uy, uz, vx, vy, vz, span = plane
    for i in range(math.floor(min(a[0], b[0], c[0]) / cell), math.floor(max(a[0], b[0], c[0]) / cell) + 1):
        for j in range(math.floor(min(a[2], b[2], c[2]) / cell), math.floor(max(a[2], b[2], c[2]) / cell) + 1):
            p, q = (i + 0.5) * cell - a[0], (j + 0.5) * cell - a[2]
            w, t = (p * vz - q * vx) / span, (ux * q - uz * p) / span
            if w < -1e-6 or t < -1e-6 or w + t > 1 + 1e-6:
                continue
            yield i, j, a[1] + w * uy + t * vy


def _slope(plane):
    """The cosine of a face's normal from straight up, ignoring which way it is wound."""
    ux, uy, uz, vx, vy, vz, span = plane
    reach = math.hypot(uy * vz - uz * vy, span, ux * vy - uy * vx)
    return 0.0 if reach <= ws.EPSILON else abs(span) / reach


def _plan(a, b, c):
    """A face's edge vectors and plan cross product, keeping the vertical faces _plane discards."""
    ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
    span = ux * vz - uz * vx
    reach = math.hypot(uy * vz - uz * vy, span, ux * vy - uy * vx)
    return None if reach <= ws.EPSILON else (ux, uy, uz, vx, vy, vz, span)


def walkable_cells(triangles, cell=CELL_SIZE, max_slope_degrees=45.0, kill_floor=float("-inf")):
    """Grid cells the player can stand on, keyed by plan index and holding the highest walkable surface in each."""
    gentle = math.cos(math.radians(max_slope_degrees))
    cells = {}
    for a, b, c in triangles:
        if max(a[1], b[1], c[1]) < kill_floor:
            continue
        plane = _plane(a, b, c)
        if plane is None or _slope(plane) < gentle:
            continue
        for i, j, height in _covered(a, b, c, plane, cell):
            if cells.get((i, j), float("-inf")) < height:
                cells[(i, j)] = height
    return cells


def _reachable(cells, seeds):
    """The walkable cells 8-connected to a seed: everything else is a scan artifact or a ledge the player cannot reach."""
    reached, frontier = set(seeds), list(seeds)
    while frontier:
        i, j = frontier.pop()
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1):
                neighbour = (i + di, j + dj)
                if neighbour in reached or neighbour not in cells:
                    continue
                reached.add(neighbour)
                frontier.append(neighbour)
    return reached


def _cell_of(point, cell):
    return (int(math.floor(point[0] / cell)), int(math.floor(point[2] / cell)))


def _merge_levels(heights):
    """The distinct standing heights in one cell column, tallest last."""
    levels = []
    for height in sorted(heights):
        if levels and height - levels[-1] <= LEVEL_TOLERANCE:
            levels[-1] = height
        else:
            levels.append(height)
    return tuple(levels[-MAX_LEVELS:])


def _standing_levels(triangles, cell, kill_floor, gentle):
    """Every height the player can stand at in each cell column, not just the highest."""
    stacks = {}
    for a, b, c in triangles:
        if max(a[1], b[1], c[1]) < kill_floor:
            continue
        plane = _plan(a, b, c)
        if plane is None or _slope(plane) < gentle:
            continue
        for i, j, height in _covered(a, b, c, plane, cell):
            stacks.setdefault((i, j), []).append(height)
    return {key: _merge_levels(heights) for key, heights in stacks.items()}


def _footprint(a, b, c):
    """A steep face in plan: its triangle, or the long axis of it where the face is vertical."""
    points = [(a[0], a[2]), (b[0], b[2]), (c[0], c[2])]
    if abs(_turn(points[0], points[1], points[2])) <= ws.EPSILON:
        longest = max(
            ((points[0], points[1]), (points[1], points[2]), (points[2], points[0])),
            key=lambda pair: (pair[1][0] - pair[0][0]) ** 2 + (pair[1][1] - pair[0][1]) ** 2,
        )
        return list(longest)
    return points


def _touched(polygon, cell):
    """The cells a face's plan footprint runs through."""
    keys = set()
    for index, start in enumerate(polygon):
        end = polygon[(index + 1) % len(polygon)]
        steps = max(1, int(math.dist(start, end) / (cell / 4)) + 1)
        for step in range(steps + 1):
            t = step / steps
            keys.add(_cell_of((start[0] + t * (end[0] - start[0]), 0, start[1] + t * (end[1] - start[1])), cell))
    return keys


def _blockers(triangles, cell, kill_floor, gentle):
    """Steep faces that can stop the player, indexed by the cells their footprint runs through."""
    index = {}
    for a, b, c in triangles:
        if max(a[1], b[1], c[1]) < kill_floor:
            continue
        plane = _plan(a, b, c)
        if plane is None or _slope(plane) >= gentle:
            continue
        polygon = _footprint(a, b, c)
        keys = _touched(polygon, cell)
        if not keys:
            continue
        blocker = ((min(a[1], b[1], c[1]), max(a[1], b[1], c[1])), polygon)
        for key in keys:
            index.setdefault(key, []).append(blocker)
    return index


def _turn(a, b, c):
    """Twice the signed area of a plan triangle, positive where a-b-c turns left."""
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])


def _on_segment(a, b, p):
    """Whether p lies within the extent of a-b, for points already known to be on its line."""
    return min(a[0], b[0]) <= p[0] <= max(a[0], b[0]) and min(a[1], b[1]) <= p[1] <= max(a[1], b[1])


def _segments_cross(a, b, c, d):
    """Whether two plan segments cross, counting running along each other as crossing."""
    first, second, third, fourth = _turn(c, d, a), _turn(c, d, b), _turn(a, b, c), _turn(a, b, d)
    if (first > 0) != (second > 0) and (third > 0) != (fourth > 0):
        return True
    if abs(first) <= ws.EPSILON and abs(second) <= ws.EPSILON and abs(third) <= ws.EPSILON and abs(fourth) <= ws.EPSILON:
        axis = 0 if abs(b[0] - a[0]) >= abs(b[1] - a[1]) else 1
        low, high = sorted(((a[axis], b[axis]), (c[axis], d[axis])), key=lambda span: span[0])
        return high[0] - low[0] > ws.EPSILON
    return False


def _crosses(polygon, a, b):
    """Whether a face's plan footprint cuts the boundary line between two cells."""
    pairs = list(zip(polygon, polygon[1:] + polygon[:1], strict=True))
    if any(_segments_cross(a, b, c, d) for c, d in pairs):
        return True
    return len(polygon) == 3 and all(_inside_plan(point, polygon) for point in (a, b))


def _inside_plan(point, triangle):
    turns = [_turn(triangle[k], triangle[(k + 1) % 3], point) for k in range(3)]
    return all(turn >= -ws.EPSILON for turn in turns) or all(turn <= ws.EPSILON for turn in turns)


def _boundary(i, j, di, dj, cell):
    """The plan segment a step crosses: the shared edge, or both edges at the corner for a diagonal step."""
    if di and dj:
        return [*_boundary(i, j, di, 0, cell), *_boundary(i, j, 0, dj, cell)]
    if di:
        line = (i + max(di, 0)) * cell
        return [((line, j * cell), (line, (j + 1) * cell))]
    line = (j + max(dj, 0)) * cell
    return [((i * cell, line), ((i + 1) * cell, line))]


def _blocks(index, keys, boundary, from_height, to_height, step, crouch):
    """Whether a steep face stands in the way of a step between two standing heights."""
    for key in keys:
        for (low, top), polygon in index.get(key, ()):
            if top <= max(from_height, to_height) + step or low >= min(from_height, to_height) + crouch:
                continue
            if any(_crosses(polygon, a, b) for a, b in boundary):
                return True
    return False


class Reach(NamedTuple):
    """Where the player can stand, as cell columns and the standing heights reached in each."""

    nodes: frozenset
    levels: dict
    cell: float

    def status(self, point, floor=None):
        """Whether the player can walk to a point: reachable, unreachable, or standing on nothing."""
        key = _cell_of(point, self.cell)
        column = [(key, level, height) for level, height in enumerate(self.levels.get(key, ()))]
        if not column:
            column = [
                (neighbour, level, height)
                for step in ((1, 0), (-1, 0), (0, 1), (0, -1))
                for neighbour in ((key[0] + step[0], key[1] + step[1]),)
                for level, height in enumerate(self.levels.get(neighbour, ()))
            ]
        if not column:
            return "no floor"
        if floor is not None:
            column = [entry for entry in column if abs(entry[2] - floor) <= LEVEL_TOLERANCE] or column
        return "reachable" if any(entry[:2] in self.nodes for entry in column) else "unreachable"


def walkable_reach(
    triangles,
    start,
    cell=CELL_SIZE,
    max_slope_degrees=45.0,
    kill_floor=float("-inf"),
    step=STEP_HEIGHT,
    drop=DROP_HEIGHT,
    crouch=CROUCH_HEIGHT,
):
    """The standing spots reachable on foot from a world point, crossing a cell edge only where no wall stands on it."""
    gentle = math.cos(math.radians(max_slope_degrees))
    levels = _standing_levels(triangles, cell, kill_floor, gentle)
    index = _blockers(triangles, cell, kill_floor, gentle)
    seed = _nearest_column(levels, start, cell)
    if seed is None:
        return Reach(frozenset(), levels, cell)
    level = min(range(len(levels[seed])), key=lambda position: abs(levels[seed][position] - start[1]))
    nodes = {(seed, level)}
    frontier = list(nodes)
    while frontier:
        key, level = frontier.pop()
        height = levels[key][level]
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1):
                if not (di or dj):
                    continue
                neighbour = (key[0] + di, key[1] + dj)
                heights = levels.get(neighbour)
                if not heights:
                    continue
                if di and dj and not _corner_is_open(levels, key, di, dj, height, step, drop):
                    continue
                boundary = _boundary(key[0], key[1], di, dj, cell)
                keys = [key, neighbour] + ([(key[0] + di, key[1]), (key[0], key[1] + dj)] if di and dj else [])
                for other, to_height in enumerate(heights):
                    if (neighbour, other) in nodes or not height - drop <= to_height <= height + step:
                        continue
                    if _blocks(index, keys, boundary, height, to_height, step, crouch):
                        continue
                    nodes.add((neighbour, other))
                    frontier.append((neighbour, other))
    return Reach(frozenset(nodes), levels, cell)


def _corner_is_open(levels, key, di, dj, height, step, drop):
    """A diagonal step needs both cells beside it to stand in, so the player cannot squeeze through a corner."""
    for step_key in ((key[0] + di, key[1]), (key[0], key[1] + dj)):
        if not any(height - drop <= other <= height + step for other in levels.get(step_key, ())):
            return False
    return True


def _nearest_column(levels, point, cell, radius=3):
    """The cell column nearest a world point, so an anchor a little off the floor still seeds the walk."""
    key = _cell_of(point, cell)
    for ring in range(radius + 1):
        found = [
            (key[0] + di, key[1] + dj)
            for di in range(-ring, ring + 1)
            for dj in range(-ring, ring + 1)
            if (key[0] + di, key[1] + dj) in levels
        ]
        if found:
            return min(found, key=lambda other: (other[0] - key[0]) ** 2 + (other[1] - key[1]) ** 2)
    return None


def playable_cells(
    triangles,
    cell=CELL_SIZE,
    max_slope_degrees=45.0,
    seeds=None,
    anchors=(),
    kill_floor=float("-inf"),
    pit_floor=float("-inf"),
):
    """The top surface as the player can use it: walkable cells above the pit floor, connected to a seed or anchor cell."""
    cells = {
        key: height
        for key, height in walkable_cells(triangles, cell, max_slope_degrees, kill_floor).items()
        if height > pit_floor
    }
    if seeds is None:
        seeds = {key for key in anchors if key in cells} or set(cells)
    return {key: cells[key] for key in _reachable(cells, seeds)}


def _beyond(cells):
    """Cells outside the walkable mask that are reachable from off the map: the arena's border, as opposed to its pits."""
    low_i, high_i = min(i for i, _ in cells), max(i for i, _ in cells)
    low_j, high_j = min(j for _, j in cells), max(j for _, j in cells)
    reachable = {(low_i - 1, low_j - 1)}
    frontier = list(reachable)
    while frontier:
        i, j = frontier.pop()
        for step in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            neighbour = (i + step[0], j + step[1])
            if neighbour in reachable or neighbour in cells:
                continue
            if not (low_i - 1 <= neighbour[0] <= high_i + 1 and low_j - 1 <= neighbour[1] <= high_j + 1):
                continue
            reachable.add(neighbour)
            frontier.append(neighbour)
    return reachable


def _stretches(positions):
    """The contiguous index ranges of a run's exposed cells."""
    ordered = sorted(positions)
    start = previous = ordered[0]
    for position in ordered[1:]:
        if position != previous + 1:
            yield start, previous
            start = position
        previous = position
    yield start, previous


def perimeter(
    triangles,
    cell=CELL_SIZE,
    max_slope_degrees=90.0,
    seeds=None,
    anchors=(),
    kill_floor=float("-inf"),
    pit_floor=float("-inf"),
    headroom=WALL_HEADROOM,
    drop=WALL_DROP,
    step_tolerance=STEP_TOLERANCE,
    bottom=None,
):
    """Walls around the fenced cells, straddling their outer edge; `bottom` drops every foot to a fixed floor."""
    cells = playable_cells(triangles, cell, max_slope_degrees, seeds, anchors, kill_floor, pit_floor)
    if not cells:
        return []
    open_air = _beyond(cells)
    ceiling = max(point[1] for face in triangles for point in face) + headroom
    runs = {}
    for (i, j), height in cells.items():
        for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            neighbour = (i + di, j + dj)
            if neighbour in cells or neighbour not in open_air:
                continue
            axis, line, position = ("x", j + max(dj, 0), i) if dj else ("z", i + max(di, 0), j)
            runs.setdefault((axis, line), {})[position] = height

    walls = []
    for (axis, line), heights in sorted(runs.items()):
        for first, last in _stretches(heights):
            walls.extend(_fence(axis, line, first, last, heights, ceiling, cell, drop, step_tolerance, bottom))
    return walls


def _fence(axis, line, first, last, heights, ceiling, cell, drop, step_tolerance, bottom=None):
    """A wall to the shared ceiling, split where the ground steps."""
    ground = [heights[position] for position in range(first, last + 1)]
    if bottom is None and last > first and max(ground) - min(ground) > step_tolerance:
        middle = (first + last) // 2
        return _fence(axis, line, first, middle, heights, ceiling, cell, drop, step_tolerance, bottom) + _fence(
            axis, line, middle + 1, last, heights, ceiling, cell, drop, step_tolerance, bottom
        )
    centre = (first + last + 1) / 2 * cell
    offset = line * cell
    x, z, yaw = (centre, offset, 0.0) if axis == "x" else (offset, centre, -90.0)
    floor = min(ground) - drop if bottom is None else min(min(ground) - drop, bottom)
    return [{"center": [x, (ceiling + floor) / 2, z], "size": [(last - first + 1) * cell + 2, ceiling - floor, 2], "yaw": yaw}]


def _highest_face(triangles, point):
    """The highest floor face below a point's ceiling, as its height and its tilt in degrees."""
    x, ceiling, z = point
    result = None
    for ((ax, ay, az), (bx, by, bz), (cx, cy, cz)), _surface in triangles:
        dx, dz = x - ax, z - az
        ux, uz = bx - ax, bz - az
        vx, vz = cx - ax, cz - az
        normal_y = uz * vx - ux * vz
        if normal_y <= 0:
            continue
        u = (dz * vx - dx * vz) / normal_y
        v = (dx * uz - dz * ux) / normal_y
        if min(u, v) < -1e-6 or u + v > 1 + 1e-6:
            continue
        height = ay + u * (by - ay) + v * (cy - ay)
        if height <= ceiling and (result is None or height > result[0]):
            result = (height, _tilt((ax, ay, az), (bx, by, bz), (cx, cy, cz), normal_y))
    return result


def _tilt(a, b, c, normal_y):
    """The angle between a face's normal and straight up, in degrees."""
    ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
    normal = (uy * vz - uz * vy, normal_y, ux * vy - uy * vx)
    length = math.sqrt(sum(component * component for component in normal))
    return math.degrees(math.acos(min(1.0, max(-1.0, normal_y / length)))) if length else 0.0


def floor_height(triangles, point):
    face = _highest_face(triangles, point)
    return None if face is None else face[0]


def floor_slope(triangles, point):
    """The tilt of the highest floor face below a point, or None where there is no floor."""
    face = _highest_face(triangles, point)
    return None if face is None else face[1]


def read_accessor(gltf, data, index):
    accessor = gltf["accessors"][index]
    view = gltf["bufferViews"][accessor["bufferView"]]
    width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[accessor["type"]]
    component = {5121: "B", 5123: "H", 5125: "I", 5126: "f"}[accessor["componentType"]]
    item = struct.Struct("<" + component * width)
    offset = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
    stride = view.get("byteStride", item.size)
    return [item.unpack_from(data, offset + i * stride) for i in range(accessor["count"])]


def object_edit(catalog_id, position, pitch=0):
    payload = {
        "catalogId": catalog_id,
        "position": dict(zip("xyz", position, strict=True)),
        "rotation": {"x": pitch, "y": 0, "z": 0},
        "scale": dict.fromkeys("xyz", 1),
    }
    return {"opType": "object.place", "target": "", "payload": json.dumps(payload, separators=(",", ":"))}
