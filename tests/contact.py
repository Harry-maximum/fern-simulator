"""Inspect adjacent surfaces using Blender's triangle BVH in the FRN1 frame."""
import sys
from pathlib import Path
import numpy as np
from mathutils.bvhtree import BVHTree

def inspect(folder):
    data = {}
    overlaps = 0
    for file in sorted(Path(folder).glob("*.frn")):
        if file.stem in ["walnut", "sphagnum"]:
            continue
        with file.open("rb") as f:
            _, n, t = np.fromfile(f, "<u4", 3)
            p = np.fromfile(f, "<9f", n)[:, :3].copy()
            faces = np.fromfile(f, "<3i", t)
        tree = BVHTree.FromPolygons(p.tolist(), faces.tolist(), all_triangles=True)
        data[file.stem] = tree
        cross = [(i,j) for i,j in tree.overlap(tree) if i<j and
                 not set(faces[i]).intersection(faces[j])]
        overlaps += len(cross)
        if cross:
            print(file.stem, "self", len(cross))
            pts = p[faces[[i for i,j in cross],0]]
            print("  mm", (pts.min(0)*1000).round(1), (pts.max(0)*1000).round(1))
        for other in data:
            if other == file.stem:
                continue
            hits = tree.overlap(data[other])
            if hits:
                overlaps += len(hits)
                pts = p[faces[[i for i,j in hits],0]]
                print("  touches", other, len(hits), "mm", (pts.min(0)*1000).round(1), (pts.max(0)*1000).round(1))

    assert len(data)==5, "expected two shields and three antlers"
    if overlaps:
        raise RuntimeError(f"{folder}: {overlaps} interpenetrating pairs")
    return len(data)

def suite():
    import subprocess
    import tempfile
    args = sys.argv[sys.argv.index("--")+1:]
    if args != ["--suite"]:
        for directory in args:
            print(directory, inspect(directory), "leaves OK")
        return
    count=0
    binary = str(Path("build/fern").resolve())
    cases = [(0,d,1) for d in range(116)]
    cases += [(p,115,q) for p in range(4) for q in (2,3,5)]
    with tempfile.TemporaryDirectory() as tmp:
        for plant,day,level in cases:
            subprocess.run([binary, "--days",str(day),"--plant",str(plant),"--detail",str(level),
                            "--out",tmp],check=True)
            print("BVH",plant,day,level,flush=True)
            count+=inspect(tmp)
    print(f"PASS: {len(cases)} cases / {count} leaves / no non-neighbor or interleaf intersections")

suite()
