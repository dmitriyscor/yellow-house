"""Builds the 6x6 jigsaw whose 2x2 centre piece shows the right picture but does not fit.

blender --background --factory-startup --python-exit-code 1 --python make_puzzle.py

Outputs next to this file: Puzzle.blend, Puzzle_preview.png, Puzzle_icon.png, FBX/*.fbx, Puzzle_slots.csv.
Source/yellowhouse/Private/SlavicPuzzle.cpp repeats the sizes below.
Put your own square picture in Puzzle_picture.png and run again; a placeholder is drawn if it is missing.
"""
import csv
import math
import os
import random

import bmesh
import bpy
import numpy as np
from mathutils import Vector
from mathutils.geometry import tessellate_polygon

HERE = os.path.dirname(os.path.abspath(__file__))
FBX_DIR = os.path.join(HERE, "FBX")
PICTURE = os.path.join(HERE, "Puzzle_picture.png")

N = 6                # cells per side
CELL = 0.05          # metres
THICKNESS = 0.0025
CHAMFER = 0.0003
GAP = 0.00006        # each outline shrinks by this much
SIZE = N * CELL
TRAY_INNER, TRAY_OUTER, TRAY_FLOOR, TRAY_RIM = 0.151, 0.158, 0.002, 0.0045
rng = random.Random(32)

# --- Outlines, in cell units -------------------------------------------------

LEFT_HALF = [
    ((0, 0), (0.20, -0.02), (0.44, -0.04), (0.42, 0.05), 6),
    ((0.42, 0.05), (0.41, 0.10), (0.33, 0.11), (0.33, 0.17), 5),
    ((0.33, 0.17), (0.33, 0.30), (0.67, 0.30), (0.67, 0.17), 12),
]


def mirrored(seg):
    a, b, c, d, n = seg
    return tuple((1 - x, y) for x, y in (d, c, b, a)) + (n,)


SEGMENTS = LEFT_HALF + [mirrored(LEFT_HALF[1]), mirrored(LEFT_HALF[0])]


def knob():
    pts = [(0.0, 0.0)]
    for a, b, c, d, n in SEGMENTS:
        for k in range(1, n + 1):
            t = k / n
            w = ((1 - t) ** 3, 3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3)
            pts.append(tuple(sum(wi * p[i] for wi, p in zip(w, (a, b, c, d))) for i in (0, 1)))
    return pts


KNOB = knob()


def edge(start, horizontal, sign, shift, scale):
    """Unit edge going +x or +y. sign +1 bulges to the left of travel, 0 is straight."""
    x0, y0 = start
    pts = []
    for t, h in (KNOB if sign else [(0, 0), (1, 0)]):
        t += shift * math.sin(math.pi * t) ** 2
        h *= sign * scale
        pts.append((x0 + t, y0 + h) if horizontal else (x0 - h, y0 + t))
    return pts


# Centre sides: top and bottom of the hole take tabs, left and right neighbours push tabs into it.
HOLE = {("h", 2, 4): 1, ("h", 3, 4): 1, ("h", 2, 2): -1, ("h", 3, 2): -1,
        ("v", 4, 2): 1, ("v", 4, 3): 1, ("v", 2, 2): -1, ("v", 2, 3): -1}
# The wrong piece has a tab on every side, so left and right clash in any rotation.
WRONG = {**HOLE, ("v", 4, 2): -1, ("v", 4, 3): -1, ("v", 2, 2): 1, ("v", 2, 3): 1}

EDGES, SHAPE = {}, {}
for kind in "hv":
    for i in range(N + 1):
        for j in range(N + 1):
            if (i if kind == "h" else j) == N:
                continue
            key = (kind, i, j)
            border = (j if kind == "h" else i) in (0, N)
            sign = 0 if border else HOLE.get(key, rng.choice((-1, 1)))
            SHAPE[key] = (rng.uniform(-0.05, 0.05), rng.uniform(0.92, 1.06))
            EDGES[key] = edge((i, j), kind == "h", sign, *SHAPE[key])
WRONG_EDGES = {k: edge(k[1:], k[0] == "h", s, *SHAPE[k]) for k, s in WRONG.items()}


def outline(c, r, span=1, override=None):
    """Counter-clockwise outline of a span x span block of cells."""
    get = lambda k: (override or {}).get(k, EDGES[k])
    path = [get(("h", c + i, r)) for i in range(span)]
    path += [get(("v", c + span, r + i)) for i in range(span)]
    path += [get(("h", c + i, r + span))[::-1] for i in reversed(range(span))]
    path += [get(("v", c, r + i))[::-1] for i in reversed(range(span))]
    return np.array([p for side in path for p in side[:-1]])


# --- Checks ------------------------------------------------------------------

def area(p):
    x, y = p.T
    return 0.5 * float(np.sum(x * np.roll(y, -1) - np.roll(x, -1) * y))


def inside(poly, pts):
    hit = np.zeros(len(pts), bool)
    for (x1, y1), (x2, y2) in zip(poly, np.roll(poly, -1, 0)):
        if y1 != y2:
            cross = (y1 > pts[:, 1]) != (y2 > pts[:, 1])
            hit ^= cross & (pts[:, 0] < (x2 - x1) * (pts[:, 1] - y1) / (y2 - y1) + x1)
    return hit


def self_crossings(p):
    a, b = p, np.roll(p, -1, 0)
    side = lambda o, d, q: (d[0] - o[0]) * (q[1] - o[1]) - (d[1] - o[1]) * (q[0] - o[0])
    n, bad = len(p), 0
    for i in range(n):
        for j in range(i + 2, n - (i == 0)):
            bad += (side(a[i], b[i], a[j]) * side(a[i], b[i], b[j]) < 0
                    and side(a[j], b[j], a[i]) * side(a[j], b[j], b[i]) < 0)
    return bad


# --- Meshes ------------------------------------------------------------------

def inset(p, d):
    e = np.roll(p, -1, 0) - p
    e /= np.linalg.norm(e, axis=1)[:, None]
    n = np.stack((-e[:, 1], e[:, 0]), 1)       # inward for a CCW outline
    m = n + np.roll(n, 1, 0)
    m /= np.linalg.norm(m, axis=1)[:, None]
    return p + m * (d / np.maximum(np.sum(m * n, 1), 0.5))[:, None]


def build(name, poly, centre, materials):
    base = inset(poly * CELL, GAP)
    pivot = np.array(centre) * CELL
    rings = ((base, 0.0), (base, THICKNESS - CHAMFER), (inset(base, CHAMFER), THICKNESS))
    n = len(base)
    along = np.concatenate(([0], np.cumsum(np.linalg.norm(np.roll(base, -1, 0) - base, axis=1))))
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new("UVMap")
    v = [[bm.verts.new((*(p - pivot), z)) for p in ring] for ring, z in rings]

    def picture_uv(vert):
        return ((vert.co.x + pivot[0]) / SIZE, (vert.co.y + pivot[1]) / SIZE)

    def add(verts, slot, uvs):
        f = bm.faces.new(verts)
        f.material_index, f.smooth = slot, True
        for loop, value in zip(f.loops, uvs):
            loop[uv].uv = value

    for i in range(n):
        j = (i + 1) % n
        u0, u1, h = along[i] / SIZE, along[i + 1] / SIZE, THICKNESS / SIZE
        add((v[0][i], v[0][j], v[1][j], v[1][i]), 1, ((u0, 0), (u1, 0), (u1, h), (u0, h)))
        quad = (v[1][i], v[1][j], v[2][j], v[2][i])
        add(quad, 0, [picture_uv(q) for q in quad])
    for ring, slot in ((v[2], 0), (v[0], 1)):
        for tri in tessellate_polygon([[q.co for q in ring]]):
            verts = [ring[i] for i in tri]
            a, b, c = (q.co for q in verts)
            up = (b - a).cross(c - a).z > 0
            if up != (slot == 0):
                verts.reverse()
            add(verts, slot, [picture_uv(q) for q in verts])
    open_edges = sum(not e.is_manifold for e in bm.edges)
    assert open_edges == 0, f"{name}: {open_edges} non-manifold edges"
    assert bm.calc_volume(signed=True) > 0, f"{name}: inverted normals"
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for m in materials:
        mesh.materials.append(m)
    mesh.set_sharp_from_angle(angle=math.radians(35))
    return bpy.data.objects.new(name, mesh)


def build_tray(mat):
    """Shallow tray that shows where the picture goes. The pieces end up flush with its rim."""
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new("UVMap")
    ring = lambda h, z: [bm.verts.new((x * h, y * h, z)) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    low, high = ring(TRAY_OUTER, 0), ring(TRAY_OUTER, TRAY_RIM)
    lip, floor = ring(TRAY_INNER, TRAY_RIM), ring(TRAY_INNER, TRAY_FLOOR)
    faces = [low[::-1], floor]
    for a, b in ((low, high), (high, lip), (lip, floor)):
        faces += [(a[i], a[(i + 1) % 4], b[(i + 1) % 4], b[i]) for i in range(4)]
    for verts in faces:
        for loop in bm.faces.new(verts).loops:
            loop[uv].uv = (loop.vert.co.x / SIZE + 0.5, loop.vert.co.y / SIZE + 0.5)
    assert all(e.is_manifold for e in bm.edges) and bm.calc_volume(signed=True) > 0
    mesh = bpy.data.meshes.new("SM_Puzzle_Tray")
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(mat)
    return bpy.data.objects.new("SM_Puzzle_Tray", mesh)


def draw_placeholder():
    s = 1024
    y, x = np.mgrid[0:s, 0:s] / s
    img = np.ones((s, s, 4), np.float32)

    def paint(mask, colour):
        img[mask, :3] = colour

    img[..., 0], img[..., 1], img[..., 2] = 0.75 - 0.35 * y, 0.80 - 0.22 * y, 0.80 - 0.05 * y
    paint((x - 0.82) ** 2 + (y - 0.84) ** 2 < 0.006, (0.97, 0.88, 0.60))
    paint(y < 0.30 + 0.03 * np.sin(x * 7), (0.30, 0.42, 0.22))
    paint((abs(x - 0.68) < 0.03) & (y > 0.68) & (y < 0.86), (0.45, 0.22, 0.17))
    paint((abs(x - 0.5) < 0.27) & (y > 0.24) & (y < 0.62), (0.88, 0.68, 0.20))
    paint((abs(x - 0.5) < 0.27) & (y > 0.24) & (y < 0.62) & ((y * 40) % 1 < 0.1), (0.72, 0.53, 0.14))
    paint((y >= 0.62) & (abs(x - 0.5) < (0.84 - y) * 1.5), (0.42, 0.18, 0.15))
    for cx, cy in ((0.33, 0.48), (0.50, 0.52), (0.67, 0.48)):
        paint((abs(x - cx) < 0.055) & (abs(y - cy) < 0.065), (0.94, 0.90, 0.80))
        paint((abs(x - cx) < 0.044) & (abs(y - cy) < 0.054), (0.13, 0.17, 0.23))
        paint((abs(x - cx) < 0.005) & (abs(y - cy) < 0.054), (0.94, 0.90, 0.80))
    paint((abs(x - 0.5) < 0.05) & (y > 0.24) & (y < 0.41), (0.28, 0.14, 0.10))
    paint((y < 0.24) & (abs(x - 0.5) < 0.05 + (0.24 - y) * 0.5), (0.62, 0.55, 0.42))
    out = bpy.data.images.new("Placeholder", s, s)
    out.pixels.foreach_set(img.ravel())
    out.filepath_raw, out.file_format = PICTURE, "PNG"
    out.save()
    bpy.data.images.remove(out)


def material(name, colour, image=None):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    shader = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    shader.inputs["Base Color"].default_value = (*colour, 1)
    shader.inputs["Roughness"].default_value = 0.6
    if image:
        tex = m.node_tree.nodes.new("ShaderNodeTexImage")
        tex.image = image
        m.node_tree.links.new(tex.outputs["Color"], shader.inputs["Base Color"])
    return m


# --- Run ---------------------------------------------------------------------

outlines = {}
for r in range(N):
    for c in range(N):
        if not (c in (2, 3) and r in (2, 3)):
            outlines[f"SM_Puzzle_R{N - r}_C{c + 1}"] = (outline(c, r), (c + 0.5, r + 0.5))
hole = outline(2, 2, 2)
wrong = outline(2, 2, 2, WRONG_EDGES)
assert len(outlines) == 32
total = sum(area(p) for p, _ in outlines.values()) + area(hole)
assert abs(total - N * N) < 1e-6, total
assert not any(self_crossings(p) for p in [hole, wrong] + [p for p, _ in outlines.values()])

axis = np.arange(1.5, 4.5, 0.01) + 0.005
grid = np.stack(np.meshgrid(axis, axis), -1).reshape(-1, 2)
free = inside(hole, grid)
for turn in range(4):
    a = math.radians(90 * turn)
    rot = np.array(((math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))))
    clash = inside((wrong - 3) @ rot + 3, grid) & ~free
    cm2 = clash.sum() * (0.01 * CELL * 100) ** 2
    print(f"CHECK wrong piece rotated {90 * turn}: overlaps neighbours by {cm2:.2f} cm2")
    assert cm2 > 1

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
os.makedirs(FBX_DIR, exist_ok=True)
if not os.path.exists(PICTURE):
    draw_placeholder()
picture = bpy.data.images.load(PICTURE)
mats = [material("M_PuzzlePicture", (1, 1, 1), picture), material("M_PuzzleCardboard", (0.30, 0.22, 0.14))]


def collection(name):
    col = bpy.data.collections.new(name)
    scene.collection.children.link(col)
    return col


pieces, wrong_col, ref_col = map(collection, ("Pieces_32", "Center_Wrong", "Center_Correct_REFERENCE"))
export = []
for name, (poly, centre) in outlines.items():
    ob = build(name, poly, centre, mats)
    pieces.objects.link(ob)
    export.append((ob, centre))
ob = build("SM_Puzzle_Center_Wrong", wrong, (3, 3), mats)
wrong_col.objects.link(ob)
export.append((ob, (3, 3)))
reference = build("Center_Correct_REFERENCE", hole, (3, 3), mats)
ref_col.objects.link(reference)
tray = build_tray(material("M_PuzzleTray", (0.12, 0.06, 0.03)))
collection("Tray").objects.link(tray)

bpy.context.view_layer.update()
with open(os.path.join(HERE, "Puzzle_slots.csv"), "w", newline="") as f:
    table = csv.writer(f)
    table.writerow(("Name", "X", "Y", "Z"))    # Unreal cm from puzzle centre; Unreal Y is Blender -Y
    for ob, (cx, cy) in export + [(tray, (3, 3))]:
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.export_scene.fbx(filepath=os.path.join(FBX_DIR, ob.name + ".fbx"), use_selection=True,
                                 object_types={"MESH"}, mesh_smooth_type="FACE", bake_anim=False)
        x, y = (cx - N / 2) * CELL, (cy - N / 2) * CELL
        table.writerow((ob.name, round(x * 100, 3), round(-y * 100, 3), 0))
        ob.location = (x, y, 0)
tray.location.z = -TRAY_FLOOR

export[-1][0].location = (0.245, 0, 0)          # the wrong piece waits beside the puzzle
ref_col.hide_viewport = ref_col.hide_render = True

# Preview
stage = collection("Preview")
table_mesh = bpy.data.meshes.new("Table")
table_mesh.from_pydata([(-2, -2, -0.0021), (2, -2, -0.0021), (2, 2, -0.0021), (-2, 2, -0.0021)], [], [(0, 1, 2, 3)])
table_mesh.materials.append(material("M_PreviewTable", (0.10, 0.06, 0.04)))
stage.objects.link(bpy.data.objects.new("Table", table_mesh))
sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))
sun.data.energy, sun.rotation_euler = 3, (math.radians(50), 0, math.radians(35))
stage.objects.link(sun)
cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
cam.location = (0.075, -0.30, 0.62)
cam.rotation_euler = (Vector((0.075, 0, 0)) - cam.location).to_track_quat("-Z", "Y").to_euler()
cam.data.lens, cam.data.clip_start = 42, 0.01
stage.objects.link(cam)
scene.camera = cam
scene.world = bpy.data.worlds.new("World")
scene.render.engine = "CYCLES"
scene.cycles.samples = 48
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x, scene.render.resolution_y = 1500, 1000
scene.render.filepath = os.path.join(HERE, "Puzzle_preview.png")
bpy.ops.render.render(write_still=True)

# Inventory icon: the wrong piece alone on a transparent background
icon_cam = bpy.data.objects.new("IconCamera", bpy.data.cameras.new("IconCamera"))
icon_cam.data.type, icon_cam.data.ortho_scale, icon_cam.data.clip_start = "ORTHO", 0.19, 0.01
icon_cam.location = export[-1][0].location + Vector((0, 0, 0.3))
stage.objects.link(icon_cam)
hidden = [o for o in scene.objects if o.type == "MESH" and o is not export[-1][0] and not o.hide_render]
for o in hidden:
    o.hide_render = True
scene.camera, scene.render.film_transparent = icon_cam, True
scene.render.resolution_x = scene.render.resolution_y = 512
scene.render.filepath = os.path.join(HERE, "Puzzle_icon.png")
bpy.ops.render.render(write_still=True)
for o in hidden:
    o.hide_render = False
scene.camera, scene.render.film_transparent = cam, False
scene.render.resolution_x, scene.render.resolution_y = 1500, 1000
picture.filepath = PICTURE
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, "Puzzle.blend"), relative_remap=True)

# Round trip one file to confirm scale and pivot survive the export
before = set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=os.path.join(FBX_DIR, "SM_Puzzle_Center_Wrong.fbx"))
back = (set(bpy.data.objects) - before).pop()
print("CHECK reimported size, cm:", [round(d * 100, 2) for d in back.dimensions], "location", tuple(back.location))
print("CHECK pieces:", len(export), "triangles:", sum(len(p.vertices) - 2 for o, _ in export for p in o.data.polygons))
print("DONE")
