"""Makes the .knife files of this folder from the models of their authors. See README.md for where these come from.

    pip install numpy scipy pillow trimesh pymeshlab xatlas embreex rtree
    python convert.py karambit karambit.glb

The game does not light what the player holds: the shadows and the reflections are painted into the texture here. The colors are not:
the launcher adds them, for each finish and each sword.

The knife looks towards +x with its edge towards -y, in the axes of the game (see Model.hpp), and the hand is at (0, 8, 0).
"""

import struct
import sys
import zlib
from pathlib import Path

import numpy as np
import pymeshlab
import trimesh
import xatlas
from scipy import ndimage, spatial

SIZE = 512
BLADE, HANDLE, GRIP, METAL, PIN = range(1, 6)  # The order of Part in Knives.cpp, 0 is empty


# ---- The three models. Each one gives its parts: (name, parent, pivot, mesh, triangles to keep), and says what each place is made of.


class Source:
    """The original surface: it gives the details that the simplified one has lost."""

    def __init__(self, mesh, region, material=None):
        self.mesh, self.region, self.material = mesh, region, material


def load(file):
    scene = trimesh.load(file)
    for node in scene.graph.nodes_geometry:
        transform, name = scene.graph[node]
        mesh = scene.geometry[name].copy()
        mesh.apply_transform(transform)
        yield name, mesh


def place(mesh, tip, back, scale, grip):
    """Turns the model: the axes of the game are the other way round, so the triangles are too."""
    tip, back = (np.asarray(v, float) / np.linalg.norm(v) for v in (tip, back))
    back = back - tip * (tip @ back)
    back /= np.linalg.norm(back)
    axes = np.stack([tip, back, -np.cross(tip, back)])
    normals = mesh.vertex_normals @ axes.T
    mesh.vertices = (mesh.vertices - grip) @ axes.T * scale + [0, 8, 0]
    mesh.faces = mesh.faces[:, ::-1]
    mesh.vertex_normals = normals
    return mesh


def butterfly(file):
    scale, middle = 22 / 0.1, np.array([-0.0215, 0, 0.0025])
    parts = {}
    regions = {"22": BLADE, "1": HANDLE, "2": HANDLE, "13": HANDLE, "18": PIN, "19": PIN, "20": METAL, "21": PIN}
    keep = {"22": 800, "1": 1500, "2": 760, "13": 760, "18": 60, "19": 90, "20": 160, "21": 90}
    bone = {"22": "blade", "1": "knife", "7": "knife", "9": "knife", "21": "knife"}
    for name, mesh in load(file):
        body = name.split("_")[0].removeprefix("Body")
        place(mesh, (1, 0, 0), (0, 0, 1), scale, middle)
        parts.setdefault(bone.get(body, "handle"), []).append((mesh, regions.get(body, BLADE), keep.get(body, 60)))
    # The hand holds the upper handle: the blade turns around its screw, and the other handle around the one of the blade
    screw = lambda x, z: (np.array([x, 0, z]) / 1000 - middle) @ np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]]) * scale + [0, 8, 0]
    for name, parent, pivot in (("knife", None, (0, 8, 0)), ("blade", "knife", screw(2.75, 4.3)), ("handle", "blade", screw(6.25, -2.2))):
        yield name, parent, pivot, [(m, n) for m, _, n in parts[name]], [Source(m, r) for m, r, _ in parts[name]]


def karambit(file):
    sources, meshes = [], []
    regions = {"defaultMaterial": BLADE, "defaultMaterial_1": PIN, "defaultMaterial_2": BLADE, "defaultMaterial_3": HANDLE}
    for name, mesh in load(file):
        uv, picture = mesh.visual.uv.copy(), np.asarray(mesh.visual.material.normalTexture.convert("RGB"))
        place(mesh, (-0.62, -0.78, 0), (-0.78, 0.62, 0), 17.5 / 2.3, (0.05, 0.42, 0))
        sources.append(Source(mesh, regions[name], {"uv": uv, "normals": picture, "plain": regions[name] == BLADE}))
        meshes.append((mesh, 2100 if regions[name] == HANDLE else None))
        if name == "defaultMaterial_2":
            finger = (*mesh.vertices[:, :2].mean(0), 0)
    yield "knife", None, finger, meshes, sources  # It turns around the finger that is in the ring


def m9(file):
    (_, mesh), = load(file)
    material = mesh.visual.material
    uv = mesh.visual.uv.copy()
    place(mesh, (-0.067, -0.264, -0.962), (0.492, 0.83, -0.262), 22 / 0.33, (-0.0104, 0.1887, 0.0675))
    center = mesh.triangles_center
    x = center[:, 0]
    guard = x[(np.abs(center[:, 1] - 8) > 1.9)].min(), x[(np.abs(center[:, 1] - 8) > 1.9)].max()
    regions = np.where(x > guard[1], BLADE, np.where(x > guard[0], METAL, np.where(x < center[:, 0].min() + 0.9, PIN, HANDLE)))
    details = {"uv": uv, "normals": np.asarray(material.normalTexture.convert("RGB")), "plain": x > guard[1]}
    yield "knife", None, (0, 8, 0), [(mesh, None)], [Source(mesh, regions, details)]


# ---- The surface


def simplify(mesh, count):
    mesh = trimesh.Trimesh(mesh.vertices, mesh.faces, process=False)
    mesh.merge_vertices(merge_norm=True, merge_tex=True)
    if count and len(mesh.faces) > count:
        work = pymeshlab.MeshSet()
        work.add_mesh(pymeshlab.Mesh(mesh.vertices, mesh.faces))
        work.meshing_decimation_quadric_edge_collapse(targetfacenum=count, preservenormal=True, preservetopology=True, planarquadric=True,
                                                      planarweight=0.0005, qualitythr=0.2)
        mesh = trimesh.Trimesh(work.current_mesh().vertex_matrix(), work.current_mesh().face_matrix(), process=False)
    mesh.update_faces(mesh.nondegenerate_faces())
    mesh.remove_unreferenced_vertices()
    smooth = trimesh.graph.smooth_shade(mesh, angle=np.radians(32))
    return smooth.vertices, smooth.faces, smooth.vertex_normals


def rasterize(uv, faces, size):
    """For each pixel of the texture, its triangle and where it is on it."""
    owner = np.full((size, size), -1)
    weights = np.zeros((size, size, 3))
    corners = uv[faces] * size
    for i, (a, b, c) in enumerate(corners):
        low = np.maximum(np.floor(np.min([a, b, c], 0) - 0.5), 0).astype(int)
        high = np.minimum(np.ceil(np.max([a, b, c], 0) + 0.5), size).astype(int)
        area = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        if abs(area) < 1e-9 or (high <= low).any():
            continue
        y, x = np.mgrid[low[1]:high[1], low[0]:high[0]] + 0.5
        w1 = ((x - a[0]) * (c[1] - a[1]) - (y - a[1]) * (c[0] - a[0])) / area
        w2 = ((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0])) / area
        w = np.stack([1 - w1 - w2, w1, w2], -1)
        # Half a pixel around, for the pixels that the triangle only touches
        slack = 0.75 * np.linalg.norm(np.roll([a, b, c], 1, 0) - np.roll([a, b, c], 2, 0), axis=1) / abs(area)
        inside = (w > -slack).all(-1)
        better = inside & ((owner[low[1]:high[1], low[0]:high[0]] < 0) | (w.min(-1) > weights[low[1]:high[1], low[0]:high[0]].min(-1)))
        owner[low[1]:high[1], low[0]:high[0]][better] = i
        weights[low[1]:high[1], low[0]:high[0]][better] = w[better]
    return owner, np.clip(weights, 0, 1) / np.maximum(np.clip(weights, 0, 1).sum(-1, keepdims=True), 1e-9)


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)


def closest(mesh, points):
    parts = [trimesh.proximity.closest_point(mesh, points[i:i + 4000]) for i in range(0, len(points), 4000)]
    return (np.concatenate(values) for values in zip(*parts))


def detailed_normals(source, triangle, bary):
    """The normals of the original surface, with the small reliefs of its texture."""
    mesh, faces = source.mesh, source.mesh.faces[triangle]
    normal = unit((mesh.vertex_normals[faces] * bary[..., None]).sum(1))
    if not source.material:
        return normal
    uv = source.material["uv"][faces]
    picture = source.material["normals"].astype(float) / 127.5 - 1
    at = (uv * bary[..., None]).sum(1)
    x, y = np.mod(at[:, 0], 1) * (picture.shape[1] - 1), np.mod(1 - at[:, 1], 1) * (picture.shape[0] - 1)
    relief = np.stack([ndimage.map_coordinates(ndimage.uniform_filter(picture[..., i], 2), [y, x], order=1) for i in range(3)], -1)
    p = mesh.vertices[faces]
    e1, e2, d1, d2 = p[:, 1] - p[:, 0], p[:, 2] - p[:, 0], uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0]
    det = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]
    det = np.where(np.abs(det) < 1e-12, 1e-12, det)[:, None]
    tangent = (e1 * d2[:, 1:] - e2 * d1[:, 1:]) / det
    bitangent = (e2 * d1[:, :1] - e1 * d2[:, :1]) / det
    tangent = unit(tangent - normal * (tangent * normal).sum(-1, keepdims=True))
    bitangent = unit(bitangent - normal * (bitangent * normal).sum(-1, keepdims=True))
    strength = np.where(np.broadcast_to(source.material["plain"], len(mesh.faces))[triangle], 0, 1.2)[:, None]  # Without the brand and the scratches of the blade
    return unit(normal * np.maximum(relief[:, 2:], 0.2) + strength * (tangent * relief[:, :1] + bitangent * relief[:, 1:2]))


def shadows(mesh, points, normals, distance=3.5, rays=96):
    random = np.random.default_rng(1)
    open_sky = np.zeros(len(points))
    tangent = unit(np.cross(normals, np.where(np.abs(normals[:, :1]) > 0.7, [[0, 1, 0]], [[1, 0, 0]])))
    bitangent = np.cross(normals, tangent)
    for i in range(rays):
        r, angle = np.sqrt((i + random.random(len(points))) / rays), 2 * np.pi * (i * 0.618034 + random.random(len(points)))
        ray = tangent * (r * np.cos(angle))[:, None] + bitangent * (r * np.sin(angle))[:, None] + normals * np.sqrt(1 - r * r)[:, None]
        start = points + normals * 0.02
        where, index, _ = mesh.ray.intersects_location(start, ray, multiple_hits=False)
        reach = np.full(len(points), distance)
        reach[index] = np.linalg.norm(where - start[index], axis=1)
        open_sky += np.clip(reach / distance, 0, 1)
    return open_sky / rays


def boxes(points, faces, spot, normal, places, side=0.3, margin=0.03):
    """Small boxes that stay inside of the surface. Nobody sees them, unless a future version of the game ignores the triangles."""
    mesh = trimesh.Trimesh(points, faces, process=False)
    x, y = (np.arange(np.floor(low / side), np.ceil(high / side)) * side for low, high in mesh.bounds.T[:2])
    cells = np.stack(np.meshgrid(x, y, indexing="ij"), -1).reshape(-1, 2)
    inside = np.array([(i, j) for i in (0.04, 0.5, 0.96) for j in (0.04, 0.5, 0.96)]) * side
    start = np.concatenate([cells[:, None] + inside[None], np.full((len(cells), len(inside), 1), -20.0)], -1).reshape(-1, 3)
    where, ray, triangle = mesh.ray.intersects_location(start, np.tile([0, 0, 1.0], (len(start), 1)), multiple_hits=True)
    entering = np.where(mesh.face_normals[triangle][:, 2] < 0, 1, -1)
    order = np.lexsort((where[:, 2], ray))
    solids = {}
    for r, z, way in zip(ray[order], where[order, 2], entering[order]):
        parts, depth, begin = solids.setdefault(r, [[], 0, 0.0])
        if depth == 0 and way > 0:
            begin = z
        if depth == 1 and way < 0:
            parts.append((begin, z))
        solids[r][1:] = max(depth + way, 0), begin
    trees = {way: (np.nonzero(normal[:, 2] * way > 0.4)[0],) for way in (-1, 1)}
    trees = {way: (index, spatial.cKDTree(spot[index, :2])) for way, (index,) in trees.items()}
    result = []
    for i, cell in enumerate(cells):
        common = [(-20.0, 20.0)]
        for r in range(i * len(inside), (i + 1) * len(inside)):
            common = [(max(a, c), min(b, d)) for a, b in common for c, d in solids.get(r, [[]])[0] if min(b, d) - max(a, c) > 2 * margin + 0.02]
        colors = [places[index[tree.query(cell + side / 2)[1]]] for index, tree in (trees[-1], trees[1])]
        result += [(*cell, low + margin, high - low - 2 * margin, *colors[0], *colors[1]) for low, high in common]
    # The ones that the surface goes through are left out
    surface = spatial.cKDTree(mesh.sample(int(mesh.area * 900), seed=1))
    middle = np.array([(b[0] + side / 2, b[1] + side / 2, b[2] + b[3] / 2) for b in result])
    half = np.array([(side / 2, side / 2, b[3] / 2) for b in result])
    near = surface.query_ball_point(middle, np.linalg.norm(half, axis=1) + 0.01)
    crossed = [bool((np.abs(surface.data[found] - m) < h + 0.004).all(1).any()) for found, m, h in zip(near, middle, half)]
    return side, [box for box, is_crossed in zip(result, crossed) if not is_crossed]


def bake(name, file):
    parts = list({"butterfly": butterfly, "karambit": karambit, "m9": m9}[name](file))
    atlas = xatlas.Atlas()
    surfaces = []
    for _, _, _, meshes, _ in parts:
        points, faces, normals, start = [], [], [], 0
        for mesh, count in meshes:
            p, f, n = simplify(mesh, count)
            points.append(p), faces.append(f + start), normals.append(n)
            start += len(p)
        surfaces.append((np.concatenate(points), np.concatenate(faces), np.concatenate(normals)))
        atlas.add_mesh(*(a.astype(t) for a, t in zip(surfaces[-1], (np.float32, np.uint32, np.float32))))
    charts, packing = xatlas.ChartOptions(), xatlas.PackOptions()
    charts.max_cost, charts.normal_deviation_weight, charts.max_iterations = 6, 1.2, 4
    packing.resolution, packing.padding, packing.bruteForce, packing.create_image = SIZE, 3, True, False
    atlas.generate(charts, packing)
    # The size of the atlas is only a wish: it is brought back to a square
    width, height = atlas.width, atlas.height

    planes = {key: np.zeros((SIZE, SIZE), np.uint8) for key in ("part", "shade", "shine", "along", "across")}
    body = b""
    for index, ((bone, parent, pivot, _, sources), (points, faces, normals)) in enumerate(zip(parts, surfaces)):
        mapping, faces, uv = atlas.get_mesh(index)
        uv = uv * [width / max(width, height), height / max(width, height)]
        points, normals = points[mapping], normals[mapping]

        owner, weights = rasterize(uv, faces, SIZE)
        y, x = np.nonzero(owner >= 0)
        corners, w = faces[owner[y, x]], weights[y, x][..., None]
        spot, normal = (points[corners] * w).sum(1), unit((normals[corners] * w).sum(1))
        flat = unit(np.cross(points[corners[:, 1]] - points[corners[:, 0]], points[corners[:, 2]] - points[corners[:, 0]]))

        # What is on the original surface at the same place
        best = np.full(len(spot), np.inf)
        region, detail = np.zeros(len(spot), int), normal.copy()
        for source in sources:
            near = np.nonzero(((spot > source.mesh.bounds[0] - 0.4) & (spot < source.mesh.bounds[1] + 0.4)).all(1))[0]
            if not len(near):
                continue
            found_at, distance, triangle = closest(source.mesh, spot[near])
            facing = (source.mesh.face_normals[triangle] * flat[near]).sum(-1)
            distance = distance + np.where(facing < 0, 0.15, 0)
            bary = trimesh.triangles.points_to_barycentric(source.mesh.triangles[triangle], found_at)
            bary = np.clip(np.nan_to_num(bary, nan=1 / 3), 0, 1)
            found = detailed_normals(source, triangle, bary / bary.sum(-1, keepdims=True))
            found = np.where(((found * flat[near]).sum(-1) > 0)[:, None], found, normal[near])
            nearer = distance < best[near]
            best[near[nearer]] = distance[nearer]
            region[near[nearer]] = np.broadcast_to(source.region, len(source.mesh.faces))[triangle][nearer]
            detail[near[nearer]] = found[nearer]

        whole = trimesh.util.concatenate([trimesh.Trimesh(s.mesh.vertices, s.mesh.faces, process=False) for s in sources])
        light = shadows(whole, spot, flat)
        shade, shine = studio(spot, detail, light, region)
        along, across = profile(whole if len(sources) > 1 or np.isscalar(sources[0].region) else sources[0].mesh.submesh([np.where(sources[0].region == BLADE)[0]], append=True), spot)
        for key, value in (("part", region), ("shade", shade), ("shine", shine), ("along", along * 255), ("across", across * 255)):
            planes[key][y, x] = np.clip(np.round(value), 0, 255)

        parents = [p[0] for p in parts]
        body += struct.pack("<B3fII", 255 if parent is None else parents.index(parent), *pivot, len(points), len(faces))
        body += np.round(points * 1000).astype("<i2").tobytes() + np.round(normals * 127).astype(np.int8).tobytes()
        body += np.round(np.clip(uv, 0, 1) * 65535).astype("<u2").tobytes() + faces.astype("<u2").tobytes()
        side, inner = boxes(points, faces, spot, normal, np.stack([x, y], -1))
        body += struct.pack("<fI", side, len(inner)) + b"".join(struct.pack("<4f4H", *box) for box in inner)
        print(bone, len(points), "points", len(faces), "triangles", len(inner), "boxes", np.round(points.min(0), 1), np.round(points.max(0), 1), "pivot", np.round(pivot, 2))

    # The colors go on a little outside of each piece: no hole appears at the seams
    empty = planes["part"] == 0
    print("texture used", round(1 - empty.mean(), 2))
    distance, nearest = ndimage.distance_transform_edt(empty, return_indices=True)
    for key in planes:
        planes[key] = np.where(distance <= 3, planes[key][tuple(nearest)], 0).astype(np.uint8)
    content = struct.pack("<4sHH", b"RKN1", len(parts), SIZE) + body
    for plane in planes.values():  # The difference with the pixel on the left takes less room
        content += np.diff(plane.astype(np.int16), axis=1, prepend=0).astype(np.uint8).tobytes()
    output = Path(__file__).with_name(f"{name}.knife")
    output.write_bytes(struct.pack("<I", len(content)) + zlib.compress(content, 9))
    print(output.name, output.stat().st_size, "bytes")


def profile(blade, spot):
    """From the handle to the tip, and from the back of the blade to its edge."""
    low, high = blade.bounds[0][0], blade.bounds[1][0]
    columns = np.linspace(low, high, 220)
    top, bottom = np.full(220, np.nan), np.full(220, np.nan)
    edges = blade.vertices[blade.edges_unique]
    for i, x in enumerate(columns):
        a, b = edges[:, 0], edges[:, 1]
        cut = (a[:, 0] - x) * (b[:, 0] - x) <= 0
        t = (x - a[cut, 0]) / np.where(np.abs(b[cut, 0] - a[cut, 0]) < 1e-9, 1e-9, b[cut, 0] - a[cut, 0])
        y = a[cut, 1] + np.clip(t, 0, 1) * (b[cut, 1] - a[cut, 1])
        if len(y):
            top[i], bottom[i] = y.max(), y.min()
    known = ~np.isnan(top)
    at = lambda values: np.interp(spot[:, 0], columns[known], values[known])
    return np.clip((spot[:, 0] - low) / (high - low), 0, 1), np.clip((at(top) - spot[:, 1]) / np.maximum(at(top) - at(bottom), 0.05), 0, 1)


def studio(spot, normal, light, region):
    """A photo studio: a large lamp above, a long one that shines on the metal, and dark walls. 128 leaves the color as it is."""
    side = np.where(normal[:, 2:] >= 0, 1.0, -1.0)
    view = unit(np.concatenate([spot[:, :1] * -0.55 + 2, 8 - spot[:, 1:2] + 9, side * 26], 1))
    up, front = normal[:, 1], np.abs((normal * view).sum(-1))
    reflected = 2 * (normal * view).sum(-1, keepdims=True) * normal - view
    height = reflected[:, 1]
    metal = np.isin(region, [BLADE, METAL, PIN])
    soft = 0.62 + 0.30 * up + 0.22 * front
    mirror = 0.52 + 0.55 * 1 / (1 + np.exp(-(height + 0.12) * 5)) + 0.16 * reflected[:, 0] * np.sign(up + 1e-6) * 0.5
    shade = np.where(metal, 0.45 * soft + 0.62 * mirror, soft) * (0.22 + 0.78 * light ** 1.25)
    lamp = np.exp(-((height - 0.42) / 0.16) ** 2) + 0.55 * np.exp(-((height + 0.55) / 0.12) ** 2)
    shine = np.where(metal, 78, 20) * lamp * light ** 1.5
    # The steel is brushed across the blade
    brushed = np.random.default_rng(7).normal(0, 1, 4096)[(np.floor((spot[:, 0] + spot[:, 1] * 0.08) * 26).astype(int)) % 4096]
    shade = shade * np.where(metal, 1 + 0.018 * brushed, 1)
    return shade * 128, shine


if __name__ == "__main__":
    bake(sys.argv[1], sys.argv[2])
