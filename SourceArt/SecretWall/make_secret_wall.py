"""Builds the secret wall's meshes from the profile of SM_WallIn_B_1x and imports them.

Run inside the Unreal Editor. Local axes, in cm: X runs along the wall from the hinge, Y points into the room.
The origin is the wall's corner beside the opening, which is also the hinge. There, an opening of 90 degrees
brings the panel's baseboard and cornice against the wall's own, like an inside corner of the room.
"""
import os
import unreal

WIDTH = 120.0      # Opening, equal to the distance between the niche walls.
THICKNESS = 5.0
RETURN = 10.0      # From the room wall back to the start of the niche walls.
SWING_GAP = 1.2    # The free edge narrows toward the back, so it clears the opposite corner.
SOURCE = '/Game/AtmosphericHouse/Meshes/Meshes_building/SM_WallIn_B_1x'
OUTPUT = '/Game/Interactables/Meshes/SecretWall'
FOLDER = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')


def read_profile():
    """Segments from floor to ceiling: material and two points of (protrusion, z, normal, uv, uv per cm)."""
    mesh = unreal.load_asset(SOURCE)
    segments = []
    for section, material in ((0, 'Trim'), (1, 'Wall')):
        verts, tris, normals, uvs, _ = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(mesh, 0, section)
        far = {}
        for i, v in enumerate(verts):
            if v.y < -99.0:
                far[(round(v.x, 1), round(v.z, 1), round(normals[i].x, 1))] = uvs[i]
        for t in range(0, len(tris), 3):
            ends = [i for i in tris[t:t + 3] if verts[i].y > -1.0]
            if len(ends) == 2 and abs(verts[ends[0]].z - verts[ends[1]].z) + abs(verts[ends[0]].x - verts[ends[1]].x) > 0.01:
                points = []
                for i in sorted(ends, key=lambda i: verts[i].z):
                    v, n, uv = verts[i], normals[i], uvs[i]
                    other = far.get((round(v.x, 1), round(v.z, 1), round(n.x, 1)), uv)
                    points.append((max(v.x - 10.0, 0.0), v.z, (n.x, n.z), (uv.x, uv.y),
                                   ((other.x - uv.x) / 100.0, (other.y - uv.y) / 100.0)))
                segments.append((material, points))
    # The wallpaper continues behind the trim. Keep only the part between the baseboard and the cornice.
    trim = [p[1] for material, points in segments if material == 'Trim' for p in points]
    low, high = max(z for z in trim if z < 140.0), min(z for z in trim if z > 140.0)
    for i, (material, points) in enumerate(segments):
        if material == 'Wall':
            a, b = points
            segments[i] = (material, [a[:1] + (low,) + a[2:], b[:1] + (high,) + b[2:]])
    return segments


class Obj:
    def __init__(self):
        self.lines, self.faces, self.count = [], {'Trim': [], 'Wall': []}, 0

    def quad(self, material, corners, facing):
        """Corners in order around the quad: (position, normal, uv)."""
        a, b, c, d = [k[0] for k in corners]
        u, v = [c[i] - a[i] for i in range(3)], [d[i] - b[i] for i in range(3)]
        cross = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        if sum(cross[i] * facing[i] for i in range(3)) < 0:
            corners = corners[::-1]
        for p, n, t in corners:
            # The importer flips Y.
            self.lines.append('v %.5f %.5f %.5f\nvn %.5f %.5f %.5f\nvt %.5f %.5f' % (p[0], -p[1], p[2], n[0], -n[1], n[2], t[0], 1.0 - t[1]))
        i = self.count + 1
        # Flipping an axis mirrors the mesh, so the winding is reversed.
        self.faces[material].append('f ' + ' '.join('%d/%d/%d' % (k, k, k) for k in (i + 3, i + 2, i + 1, i)))
        self.count += 4

    def strip(self, segment, start, end, normal):
        """Sweep a profile segment between two paths. start and end map a protrusion to (x, y)."""
        material, (low, high) = segment
        corners = []
        for point, path in ((low, start), (low, end), (high, end), (high, start)):
            p, z, (out, up), uv, step = point
            x, y = path(p)
            run = x + y
            corners.append(((x, y, z), (normal[0] * out, normal[1] * out, up),
                            (uv[0] + step[0] * run, uv[1] + step[1] * run)))
        self.quad(material, corners, corners[0][1])

    def cap(self, segment, front, back, normal):
        material, (low, high) = segment
        corners = []
        for point, path in ((low, front), (low, back), (high, back), (high, front)):
            x, y = path(point[0])
            corners.append(((x, y, point[1]), normal, (point[3][0] + point[4][0] * y, point[3][1] + point[4][1] * y)))
        self.quad(material, corners, normal)

    def save(self, name):
        path = '%s/%s.obj' % (FOLDER, name)
        with open(path, 'w') as f:
            f.write('mtllib SecretWall.mtl\n' + '\n'.join(self.lines))
            for material, faces in self.faces.items():
                f.write('\nusemtl %s\n' % material + '\n'.join(faces))
        return path


def build():
    with open(FOLDER + '/SecretWall.mtl', 'w') as f:
        f.write('newmtl Trim\nKd 1 1 1\nnewmtl Wall\nKd 1 1 0\n')
    panel, frame = Obj(), Obj()
    for s in read_profile():
        fl, fr = (lambda p: (p, p)), (lambda p: (WIDTH - p, p))
        bl, br = (lambda p: (p, -THICKNESS - p)), (lambda p: (WIDTH - p - SWING_GAP, -THICKNESS - p))
        panel.strip(s, fl, fr, (0, 1))
        panel.strip(s, bl, br, (0, -1))
        panel.cap(s, fl, bl, (-1, 0, 0))
        panel.cap(s, fr, br, (1, 0, 0))
        # The wall turns the corner into the niche on both sides.
        frame.strip(s, lambda p: (p, -RETURN), fl, (1, 0))
        frame.strip(s, lambda p: (WIDTH - p, -RETURN), fr, (-1, 0))
        if s[0] == 'Trim':
            frame.strip(s, lambda p: (0.0, p), fl, (0, 1))
            frame.strip(s, lambda p: (WIDTH, p), fr, (0, 1))
    return {'SM_SecretWall_Panel': panel.save('SM_SecretWall_Panel'), 'SM_SecretWall_Frame': frame.save('SM_SecretWall_Frame')}


def import_mesh(name, path):
    options = unreal.FbxImportUI()
    options.import_materials = options.import_textures = options.import_as_skeletal = False
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    data = options.static_mesh_import_data
    data.combine_meshes, data.auto_generate_collision, data.generate_lightmap_u_vs = True, False, True
    data.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    task = unreal.AssetImportTask()
    task.filename, task.destination_path, task.destination_name = path, OUTPUT, name
    task.automated, task.replace_existing, task.options = True, True, options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return unreal.load_asset(OUTPUT + '/' + name)
