#!/usr/bin/env python3
"""Per's AvantGardeF421.max -> f421_0.obj, f421_1.obj, f421_2.obj (LOD 0/1/2).

Needs the reader of the Blender add-on "Import Autodesk MAX" (io_scene_max,
GPL; github.com/blender/blender-addons-contrib, folder io_scene_max) and
pymeshlab and mathutils (pip). Blender itself is not needed: bpy is stubbed.

usage: python f421_from_max.py AvantGardeF421.max path/to/io_scene_max

The objects of the .max file and what they become:
  Object005 face (rim colour)   Object006 lip (material 1) and barrel
  Object002 cap and emblem      Object003 nuts       Object001 rivets
The rim axis is y in the .max file, the front of the lip at y = 8.92; it is
scaled so the lip flange has radius RB + 2.6 and turned into rim space
(+x out of the car, lip front at x = 28.9). The rivet object comes out of
the file off centre and is moved onto the bolt circle of the face ring.
"""
import os
import sys
import types

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
RB = 0.72 * 64.0
S = (RB + 2.6) / 292.3
Y_LIP, X_LIP = 8.92, 28.9
PARTS = [("Object005_0", "face"), ("Object006_1", "lip"), ("Object006_0", "barrel"), ("Object002_0", "cap"),
         ("Object002_1", "emblem"), ("Object003_0", "nuts"), ("Object001_0", "rivets")]
# triangles per group for LOD 0, 1, 2 (0: left out)
BUDGET = {"face": (5200, 2600, 1200), "lip": (640, 320, 160), "barrel": (1000, 500, 250), "cap": (200, 100, 40),
          "emblem": (100, 50, 24), "nuts": (400, 200, 0), "rivets": (600, 300, 0)}


def read_max(path, importer):
    sys.path.insert(0, importer)
    sys.modules["bpy"] = types.ModuleType("bpy")
    bx = types.ModuleType("bpy_extras.node_shader_utils")
    bx.PrincipledBSDFWrapper = object
    sys.modules["bpy_extras"] = types.ModuleType("bpy_extras")
    sys.modules["bpy_extras.node_shader_utils"] = bx
    import mathutils
    import import_max as M
    found = {}

    def create_shape(context, pts, indices, node, key, mtx, mat, umt):
        name = node.get_first(M.TYP_NAME).data + ("_%d" % key if key is not None else "")
        if pts:
            found[name] = (np.array(pts, float).reshape(-1, 3), [list(f) for f in indices])
        return True
    M.create_shape = create_shape
    M.read(None, path, mathutils.Matrix.Scale(1.0, 4), usemat=False, uvmesh=False, transform=True)
    return found


def to_rim_space(found):
    groups = {}
    for obj, grp in PARTS:
        P, faces = found[obj]
        P = P.copy()
        if grp == "rivets":
            P[:, 0] -= 50.945
            P[:, 2] -= 3.936
            P[:, 1] -= 4.7          # heads on the front of the face ring
        tris = np.array([(f[0], f[i], f[i + 1]) for f in faces for i in range(1, len(f) - 1)])
        used, inv = np.unique(tris, return_inverse=True)
        V = np.c_[X_LIP - S * (P[used, 1] - Y_LIP), S * P[used, 0], S * P[used, 2]]
        groups[grp] = (V, inv.reshape(-1, 3))
    return groups


def write_lods(groups):
    import pymeshlab
    for lod in range(3):
        out = ["# Avant Garde F421 rim by Per (3ds Max), LOD %d, made by f421_from_max.py" % lod,
               "# rim space: +x out of the car, y forward, z down; groups: see make_wheels.py DESIGNS['f421']"]
        base = 1
        for grp, (V, F) in groups.items():
            tgt = BUDGET[grp][lod]
            if not tgt:
                continue
            if len(F) > tgt:
                ms = pymeshlab.MeshSet()
                ms.add_mesh(pymeshlab.Mesh(V, F))
                ms.meshing_decimation_quadric_edge_collapse(targetfacenum=tgt, preservenormal=True,
                                                            preserveboundary=True, boundaryweight=2.0,
                                                            planarquadric=True, qualitythr=0.4)
                V2, F2 = ms.current_mesh().vertex_matrix(), ms.current_mesh().face_matrix()
            else:
                V2, F2 = V, F
            out.append("g " + grp)
            out += ["v %.4f %.4f %.4f" % tuple(v) for v in V2]
            out += ["f %d %d %d" % tuple(f + base) for f in F2]
            base += len(V2)
        with open(os.path.join(HERE, "f421_%d.obj" % lod), "w", newline="\n") as f:
            f.write("\n".join(out) + "\n")


if __name__ == "__main__":
    write_lods(to_rim_space(read_max(sys.argv[1], sys.argv[2])))
