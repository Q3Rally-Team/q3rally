#!/usr/bin/env python3
"""Per's "Signature ONE.obj" (Blender) -> signature_0.obj, signature_1.obj,
signature_2.obj (LOD 0/1/2) in rim space.

Needs pymeshlab (pip).

usage: python signature_from_obj.py "Signature ONE.obj"

The groups of the Blender file and what they become:
  Circle.003  spokes, the face (rim colour)    Circle.006  barrel and both flanges (lip)
  Circle.004  centre cap                       Circle.002  lug nuts and bolts round the face
  Circle.005  rivet ring
The axle is x in the file, the outer side of the rim towards -x (the spokes
are concave: their ends stand out, the hub lies back; the rivets are on the
front of the face ring), the centre at y = 0.1325, z = 0. It is scaled so the
flange has radius RB + 2.6 (as the F421) and turned into rim space (+x out of
the car, y forward, z down) with the front of the lip at x = 28.9. The turn is
half a turn round y, so the winding stays.
"""
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
RB = 0.72 * 64.0
CY = 0.1325
R_FLANGE = 0.929
S = (RB + 2.6) / R_FLANGE
X_LIP_OBJ, X_LIP = -0.859, 28.9
PARTS = {"Circle.003_Circle.007": "face", "Circle.006_Circle.010": "lip", "Circle.004_Circle.008": "cap",
         "Circle.002_Circle.006": "nuts", "Circle.005_Circle.009": "rivets"}
# triangles per group for LOD 0, 1, 2 (0: left out)
BUDGET = {"face": (6400, 3000, 1300), "lip": (1800, 900, 450), "cap": (210, 120, 60),
          "nuts": (900, 400, 0), "rivets": (1600, 700, 0)}


def read_obj(path):
    P, groups, cur = [], {}, None
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            t = line.split()
            if not t:
                continue
            if t[0] == "v":
                P.append([float(c) for c in t[1:4]])
            elif t[0] in ("g", "o"):
                cur = groups.setdefault(" ".join(t[1:]), [])
            elif t[0] == "f":
                idx = [int(c.split("/")[0]) - 1 for c in t[1:]]
                cur += [(idx[0], idx[i], idx[i + 1]) for i in range(1, len(idx) - 1)]
    return np.array(P), groups


def to_rim_space(P, groups):
    out = {}
    for name, part in PARTS.items():
        T = np.array(groups[name])
        used, inv = np.unique(T, return_inverse=True)
        Q = P[used]
        V = np.c_[X_LIP - S * (Q[:, 0] - X_LIP_OBJ), S * (Q[:, 1] - CY), -S * Q[:, 2]]
        out[part] = (V, inv.reshape(-1, 3))
    return out


def write_lods(groups):
    import pymeshlab
    for lod in range(3):
        out = ["# Signature ONE rim by Per (Blender), LOD %d, made by signature_from_obj.py" % lod,
               "# rim space: +x out of the car, y forward, z down; groups: see make_wheels.py DESIGNS['signature']"]
        base = 1
        for grp, (V, F) in groups.items():
            tgt = BUDGET[grp][lod]
            if not tgt:
                continue
            if len(F) > tgt:
                ms = pymeshlab.MeshSet()
                ms.add_mesh(pymeshlab.Mesh(np.ascontiguousarray(V, dtype=np.float64),
                                           np.ascontiguousarray(F, dtype=np.int32)))
                ms.meshing_remove_duplicate_vertices()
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
        with open(os.path.join(HERE, "signature_%d.obj" % lod), "w", newline="\n") as f:
            f.write("\n".join(out) + "\n")


if __name__ == "__main__":
    write_lods(to_rim_space(*read_obj(sys.argv[1])))
