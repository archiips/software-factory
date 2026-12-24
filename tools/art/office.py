import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

OUT = sys.argv[sys.argv.index("--") + 1]
SLOTS = ["paint", "dark", "glass", "glow", "face"]


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for name in SLOTS:
        bpy.data.materials.new(name).diffuse_color = (0.5, 0.5, 0.5, 1)


def finish(bm, slot):
    mesh = bpy.data.meshes.new(slot)
    bm.normal_update()
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(bpy.data.materials[slot])
    mesh.shade_smooth()
    obj = bpy.data.objects.new(slot, mesh)
    bpy.context.collection.objects.link(obj)
    return obj


def blob(slot, at, size, n=3.0, grid=14, shape=None):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=2)
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=grid - 1, use_grid_fill=True)
    half = Vector(size) / 2
    for v in bm.verts:
        p = Vector(math.tan(c * math.pi / 4) for c in v.co)
        p /= sum(abs(c) ** n for c in p) ** (1 / n)
        if shape:
            p = Vector(shape(*p))
        v.co = Vector((p.x * half.x, p.y * half.y, p.z * half.z)) + Vector(at)
    return finish(bm, slot)


def bar(slot, at, size, edge, turn=(0, 0, 0), segments=4):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1, matrix=__import__("mathutils").Matrix.Diagonal((*size, 1)))
    bmesh.ops.bevel(bm, geom=bm.edges[:], offset=edge, segments=segments, profile=0.5, affect="EDGES")
    obj = finish(bm, slot)
    obj.rotation_euler = turn
    obj.location = at
    obj.data.set_sharp_from_angle(angle=math.radians(40))
    return obj


def patch(slot, size, centre, surface, lift, n=4.0, rings=14, spokes=72, edge=6):
    bm = bmesh.new()
    rows = []
    for r in range(rings + 1):
        t = math.sin(r / rings * math.pi / 2)
        row = []
        for s in range(spokes):
            a = s / spokes * math.tau
            c, d = math.cos(a), math.sin(a)
            k = (abs(c) ** n + abs(d) ** n) ** (-1 / n)
            x = centre[0] + c * k * t * size[0] / 2
            z = centre[1] + d * k * t * size[1] / 2
            row.append(bm.verts.new((x, surface(x, z) - lift * (1 - t**edge) + 0.03 * t**24, z)))
            if r == 0:
                row *= spokes
                break
        rows.append(row)
    for r in range(rings):
        for s in range(spokes):
            e = (s + 1) % spokes
            quad = [rows[r][s], rows[r + 1][s], rows[r + 1][e], rows[r][e]]
            bm.faces.new(list(dict.fromkeys(quad)))
    return finish(bm, slot)


def ribbon(slot, path, width, thick, closed=False, taper=None):
    curve = bpy.data.curves.new("ribbon", "CURVE")
    curve.dimensions = "3D"
    spline = curve.splines.new("NURBS")
    spline.points.add(len(path) - 1)
    for point, co in zip(spline.points, path):
        point.co = (*co, 1)
    spline.use_endpoint_u = not closed
    spline.use_cyclic_u = closed
    spline.order_u = 4
    spline.resolution_u = 10
    curve.twist_mode = "Z_UP"
    line = bpy.data.objects.new("line", curve)
    bpy.context.collection.objects.link(line)
    points = [v.co.copy() for v in bpy.data.meshes.new_from_object(line).vertices]
    bpy.data.objects.remove(line)
    bm = bmesh.new()
    profile = []
    for s in range(24):
        a = s / 24 * math.tau
        c, d = math.cos(a), math.sin(a)
        k = (abs(c) ** 8 + abs(d) ** 2.6) ** -0.125
        profile.append((c * k, d))
    loops = []
    count = len(points)
    for i, p in enumerate(points):
        ahead = points[(i + 1) % count] if closed or i < count - 1 else p
        behind = points[i - 1] if closed or i else p
        along = (ahead - behind).normalized()
        across = Vector((0, 1, 0))
        normal = along.cross(across).normalized()
        w = width * (taper(i / (count - 1)) if taper else 1)
        loops.append([bm.verts.new(p + across * c * w / 2 + normal * d * thick / 2) for c, d in profile])
    for i in range(count if closed else count - 1):
        a, b = loops[i], loops[(i + 1) % count]
        for s in range(24):
            bm.faces.new((a[s], a[(s + 1) % 24], b[(s + 1) % 24], b[s]))
    if not closed:
        bm.faces.new(loops[0])
        bm.faces.new(loops[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    return finish(bm, slot)


def disc(slot, at, size, edge=0.03):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=64, radius1=0.5, radius2=0.5, depth=1)
    for v in bm.verts:
        v.co = Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2]))
    rim = [e for e in bm.edges if len(e.link_faces) == 2 and any(len(f.verts) > 4 for f in e.link_faces)]
    bmesh.ops.bevel(bm, geom=rim, offset=edge, segments=4, profile=0.5, affect="EDGES")
    obj = finish(bm, slot)
    obj.location = at
    obj.data.set_sharp_from_angle(angle=math.radians(40))
    return obj


def panel(width, height, bend, thick=0.045):
    steps = 32

    def place(u, v, back):
        x = (u - 0.5) * width
        if bend:
            a = x / bend
            r = bend + back
            return Vector((r * math.sin(a), -(r * math.cos(a) - bend), (v - 0.5) * height))
        return Vector((x, -back, (v - 0.5) * height))

    corner = 0.055
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new()
    outline = []
    for cx, cy, start in ((width - corner, height - corner, 0), (corner, height - corner, 90), (corner, corner, 180), (width - corner, corner, 270)):
        for i in range(7):
            a = math.radians(start + i * 15)
            outline.append(((cx + corner * math.cos(a)) / width, (cy + corner * math.sin(a)) / height))

    def bounds(u):
        reach = min(u, 1 - u) * width
        cut = corner - math.sqrt(max(0, corner**2 - max(0, corner - reach) ** 2)) if reach < corner else 0
        return cut / height, 1 - cut / height

    columns = sorted({0.0, 1.0, *(i / steps for i in range(steps + 1)), *(round(u, 6) for u, _ in outline)})
    sheets = []
    for back in (0, thick):
        sheet = []
        for u in columns:
            low, high = bounds(u)
            sheet.append([bm.verts.new(place(u, low + (high - low) * j / 2, back)) for j in range(3)])
        sheets.append(sheet)
    for index, sheet in enumerate(sheets):
        for i in range(len(columns) - 1):
            for j in range(2):
                quad = [sheet[i][j], sheet[i + 1][j], sheet[i + 1][j + 1], sheet[i][j + 1]]
                bm.faces.new(quad if index else quad[::-1])
    for i in range(len(columns) - 1):
        for j in (0, 2):
            bm.faces.new([sheets[0][i][j], sheets[0][i + 1][j], sheets[1][i + 1][j], sheets[1][i][j]])
    for i in (0, len(columns) - 1):
        for j in range(2):
            bm.faces.new([sheets[0][i][j], sheets[0][i][j + 1], sheets[1][i][j + 1], sheets[1][i][j]])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    shell = finish(bm, "dark")
    shell.data.set_sharp_from_angle(angle=math.radians(35))

    bm = bmesh.new()
    uv = bm.loops.layers.uv.new()
    grid = []
    margin = 0.028
    for i in range(steps + 1):
        u = margin / width + (1 - 2 * margin / width) * i / steps
        grid.append([bm.verts.new(place(u, margin / height + (1 - 2 * margin / height) * j, -0.004)) for j in range(2)])
    for i in range(steps):
        quad = bm.faces.new([grid[i + 1][0], grid[i][0], grid[i][1], grid[i + 1][1]])
        for loop, (u, v) in zip(quad.loops, ((i + 1, 0), (i, 0), (i, 1), (i + 1, 1))):
            loop[uv].uv = (1 - u / steps, v)
    face = finish(bm, "face")
    return [shell, face]


def save(name):
    objects = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    objects.sort(key=lambda o: SLOTS.index(o.data.materials[0].name))
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    if len(objects) > 1:
        bpy.ops.object.join()
    joined = bpy.context.view_layer.objects.active
    joined.name = joined.data.name = name
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, name + ".glb"), use_selection=True, export_apply=True, export_format="GLB")
    print("PART", name, [m.name for m in joined.data.materials], [round(d, 2) for d in joined.dimensions], len(joined.data.polygons))
    reset()


HEAD = (1.78, 1.42, 1.36)
HEAD_N = 2.85


def head_front(x, z):
    a = abs(x / (HEAD[0] / 2)) ** HEAD_N + abs(z / (HEAD[2] / 2)) ** HEAD_N
    return -HEAD[1] / 2 * max(0.0, 1 - a) ** (1 / HEAD_N)


def visor_front(x, z):
    reach = max(abs(x) / 0.67, abs(z + 0.05) / 0.42)
    return head_front(x, z) - 0.05 * (1 - min(1, reach) ** 6)


def pear(x, y, z):
    swell = 0.9 - 0.17 * z - 0.06 * z * z
    return x * swell, y * swell, z


def torso_front(x, z):
    w, d, h, n = 0.52, 0.45, 0.5, 2.3
    s = 0.9 - 0.17 * z / h - 0.06 * (z / h) ** 2
    a = abs(x / (w * s)) ** n + abs(z / h) ** n
    return -d * s * max(0.0, 1 - a) ** (1 / n)


def robot():
    blob("paint", (0, 0, 0), HEAD, HEAD_N, 44)
    blob("paint", (0.4, 0.08, 0.72), (0.13, 0.13, 0.3), 2.6, 8)
    blob("paint", (0.4, 0.08, 0.92), (0.23, 0.23, 0.23), 2, 10)
    for side in (-1, 1):
        blob("paint", (side * 0.87, 0.08, -0.06), (0.17, 0.4, 0.4), 2.2, 12)
    patch("dark", (1.42, 0.92), (0, -0.05), head_front, 0.03, 3.0, 14, 144)
    patch("glass", (1.35, 0.85), (0, -0.05), head_front, 0.052, 3.0, 14, 144)
    save("head")

    eye = lambda x, z: visor_front(x + 0.3, z - 0.05) - visor_front(0.3, -0.05)
    patch("glow", (0.23, 0.36), (0, 0), eye, 0.012, 2.3, 6, 40)
    save("eye")

    bm = bmesh.new()
    rows = []
    for k in range(17):
        a = math.radians(18 + k * 9)
        row = []
        for r in (0.135, 0.075):
            x, z = r * math.cos(a) * 1.05, r * math.sin(a) * 1.1 - 0.06
            row.append(bm.verts.new((x, eye(x, z) - 0.014, z)))
        rows.append(row)
    for a, b in zip(rows, rows[1:]):
        bm.faces.new((a[0], b[0], b[1], a[1]))
    finish(bm, "glow")
    save("smile")

    blob("paint", (0, 0, 0), (1.04, 0.9, 1.0), 2.3, 20, pear)
    blob("dark", (0, 0, 0.5), (0.36, 0.36, 0.26), 2.6, 8)
    patch("glow", (0.17, 0.17), (0, 0.16), torso_front, 0.014, 2, 4, 32)
    save("torso")

    blob("paint", (0, 0, -0.19), (0.31, 0.32, 0.66), 2.1, 14)
    save("upper")

    blob("paint", (0, 0, -0.2), (0.28, 0.29, 0.62), 2.1, 14, lambda x, y, z: (x * (0.98 - 0.1 * z), y * (0.98 - 0.1 * z), z))
    save("lower")

    for name, side in (("hand", 1), ("palm", -1)):
        blob("paint", (0, -0.01, -0.12), (0.31, 0.23, 0.36), 2.3, 12)
        thumb = blob("paint", (0, 0, 0), (0.12, 0.13, 0.23), 2.1, 8)
        thumb.location = (side * -0.15, -0.05, -0.07)
        thumb.rotation_euler = (0.2, side * 0.65, 0)
        save(name)

    for side in (-1, 1):
        blob("paint", (side * 0.23, 0, 0.5), (0.37, 0.4, 0.64), 2.3, 12)
        blob("paint", (side * 0.25, -0.08, 0.18), (0.43, 0.63, 0.35), 2.4, 14, lambda x, y, z: (x, y, z * (1 - 0.12 * y) if z > 0 else z * 0.96))
        blob("dark", (side * 0.25, -0.08, 0.035), (0.37, 0.56, 0.075), 3, 10)
    save("legs")


def desks():
    top = 1.16
    ribbon("paint", [(1.25, 0, top), (0.4, 0, top), (-0.6, 0, top), (-1.16, 0, top), (-1.34, 0, 1.08), (-1.2, 0, 0.75), (-0.98, 0, 0.3), (-0.92, 0, 0.05), (-0.6, 0, 0.045), (0.4, 0, 0.045), (0.92, 0, 0.05), (0.98, 0, 0.3), (1.2, 0, 0.75), (1.34, 0, 1.08), (1.16, 0, top)], 1.14, 0.085, True)
    save("loop")

    blob("paint", (0, 0, top), (2.62, 1.16, 0.09), 7, 20)
    for side in (-1, 1):
        ribbon("paint", [(side * 0.5, 0, top), (side * 0.74, 0, top - 0.05), (side * 0.84, 0, 0.85), (side * 0.72, 0, 0.45), (side * 0.78, 0, 0.12), (side * 1.02, 0, 0.04), (side * 1.18, 0, 0.035)], 0.72, 0.08, False, lambda t: 0.95 - 0.55 * math.sin(math.pi * min(1, t * 1.05)))
    save("fin")

    blob("face", (0, 0, top), (2.55, 1.2, 0.08), 3.4, 20)
    blob("paint", (0, 0, top - 0.3), (0.95, 0.52, 0.56), 2.4, 12, lambda x, y, z: (x * (0.62 + 0.38 * z), y * (0.62 + 0.38 * z), z))
    blob("paint", (0, 0, 0.55), (0.3, 0.26, 1.0), 4, 10)
    disc("paint", (0, 0, 0.045), (1.25, 0.86, 0.07), 0.034)
    save("stem")

    bar("paint", (0, 0, 0.02), (0.92, 0.34, 0.035), 0.016)
    for row in range(4):
        count = 13 - row % 2
        for k in range(count):
            wide = 0.84 / count
            if row == 3 and 3 <= k <= 7:
                if k == 5:
                    bar("dark", (0, 0.105, 0.047), (wide * 5 - 0.014, 0.056, 0.02), 0.007, segments=2)
                continue
            bar("dark", ((k - (count - 1) / 2) * wide, -0.108 + row * 0.071, 0.047), (wide - 0.014, 0.056, 0.02), 0.007, segments=2)
    save("keys")

    blob("paint", (0, 0, 0.035), (0.13, 0.21, 0.08), 2.4, 8)
    save("mouse")

    bm = bmesh.new()
    rings = [(0.0, 0.005), (0.085, 0.005), (0.1, 0.02), (0.105, 0.2), (0.1, 0.212), (0.09, 0.2), (0.088, 0.16), (0.0, 0.16)]
    loops = [[bm.verts.new((r * math.cos(a / 36 * math.tau), r * math.sin(a / 36 * math.tau), z)) for a in range(36)] for r, z in rings[1:-1]]
    for a, b in zip(loops, loops[1:]):
        for s in range(36):
            bm.faces.new((a[s], a[(s + 1) % 36], b[(s + 1) % 36], b[s]))
    bm.faces.new(loops[0][::-1])
    bm.faces.new(loops[-1])
    finish(bm, "paint")
    bpy.ops.mesh.primitive_torus_add(major_radius=0.06, minor_radius=0.016, location=(0.125, 0, 0.11), rotation=(math.pi / 2, 0, 0), major_segments=28, minor_segments=10)
    handle = bpy.context.object
    handle.data.materials.append(bpy.data.materials["paint"])
    handle.data.shade_smooth()
    save("mug")


def screens():
    for name, width, height, bend in (("wide", 2.3, 0.98, 2.3), ("flat", 1.42, 0.92, 0), ("tall", 0.8, 1.3, 0)):
        panel(width, height, bend)
        bar("paint", (0, -0.1, -height / 2 + 0.02), (0.13, 0.07, 0.62), 0.03, (-0.12, 0, 0))
        blob("paint", (0, -0.12, -height / 2 - 0.3), (0.56, 0.34, 0.035), 3, 10)
        save(name)


reset()
robot()
desks()
screens()
