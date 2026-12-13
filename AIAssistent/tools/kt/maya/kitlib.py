"""Maya without its window (mayapy) for the kit modules of TestNewPipelineP2: start / stop, the manifest, measuring.

The UV measure is the repository's `AIAssistent/tools/maya/uvqa.py` (numpy only), found two folders above the project.
Scenes are in centimetres, Y up, like the FBX files and like Unreal's import expects.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.normpath(os.path.join(HERE, "..")))
import ktpaths  # noqa: E402
ROOT = ktpaths.ASSETS                                       # the manifest's paths are relative to Assets/
REPO_MAYA = ktpaths.REPO_TOOLS + "/maya"
LEVELS = ("A0", "B0", "A", "B")


def load(*parts):
    with open(os.path.join(ROOT, "data", *parts), encoding="utf-8") as f:
        return json.load(f)


def kits(wanted=()):
    return [k for k in load("kit", "kit_manifest.json")["kits"] if not wanted or k["kit_id"] in wanted]


def kit_file(kit, key, variant):
    return os.path.join(ROOT, kit[key].format(v=variant)).replace(os.sep, "/")


def start():
    """Initialise Maya in this mayapy process and load the plug-ins. Returns (maya.cmds, maya.mel)."""
    import maya.standalone
    maya.standalone.initialize(name="python")
    import maya.cmds as cmds
    import maya.mel as mel
    for plug in ("fbxmaya", "Unfold3D"):
        cmds.loadPlugin(plug, quiet=True)
    cmds.currentUnit(linear="cm")
    return cmds, mel


def finish(code=0):
    """Leave without Maya's interpreter teardown (it aborts with a GIL error once plug-ins were loaded)."""
    sys.stdout.flush()
    sys.stderr.flush()
    try:
        import maya.standalone
        maya.standalone.uninitialize()
    finally:
        os._exit(code)


def export_fbx(cmds, mel, mesh, path):
    """One mesh as FBX: polygons as they are (not triangulated), smoothing groups, Y up, nothing else."""
    cmds.select(mesh, replace=True)
    for line in ("FBXResetExport", "FBXExportSmoothingGroups -v true", "FBXExportTriangulate -v false", "FBXExportInputConnections -v false",
                 "FBXExportEmbeddedTextures -v false", "FBXExportCameras -v false", "FBXExportLights -v false", "FBXExportSkins -v false",
                 "FBXExportShapes -v false", "FBXExportConstraints -v false", "FBXExportUpAxis y", 'FBXExport -f "%s" -s' % path):
        mel.eval(line)


def fn_mesh(shape):
    import maya.api.OpenMaya as om
    sel = om.MSelectionList()
    sel.add(shape)
    return om.MFnMesh(sel.getDagPath(0)), sel.getDagPath(0)


def edge_census(shape, hard_angle):
    """{'hard': [edge ids sharper than hard_angle], 'open': n, 'nonmanifold': n} of a mesh."""
    import math
    import maya.api.OpenMaya as om
    fn, path = fn_mesh(shape)
    normals = [fn.getPolygonNormal(i, om.MSpace.kWorld) for i in range(fn.numPolygons)]
    it = om.MItMeshEdge(path)
    limit = math.cos(math.radians(hard_angle))
    hard, opened, bad = [], 0, 0
    while not it.isDone():
        faces = it.getConnectedFaces()
        if len(faces) == 1:
            opened += 1
        elif len(faces) > 2:
            bad += 1
        elif normals[faces[0]] * normals[faces[1]] < limit:
            hard.append(it.index())
        it.next()
    return {"hard": hard, "open": opened, "nonmanifold": bad}


def face_census(shape, flat_tol=2.0, smooth_max=35.0, strip_cm=5.0):
    """Polygon counts of a mesh, and how many triangles / n-gons lie on a CURVED surface (rule 1.1).
    As in the repository's topology check (AIAssistent/tools/topo_qa.json): a face is on a curved surface when at
    least two of its edges meet a neighbour at an angle between flat_tol and smooth_max degrees; bevel strips (faces
    narrower than strip_cm and at least twice as long, and the small patches on their corners) count on neither side."""
    import math
    import maya.api.OpenMaya as om
    fn, path = fn_mesh(shape)
    normals = [fn.getPolygonNormal(i, om.MSpace.kWorld) for i in range(fn.numPolygons)]
    points = fn.getPoints(om.MSpace.kWorld)
    strip = [False] * fn.numPolygons
    it = om.MItMeshPolygon(path)
    while not it.isDone():
        ids = it.getVertices()
        longest = max((points[ids[i]] - points[ids[(i + 1) % len(ids)]]).length() for i in range(len(ids)))
        area = it.getArea(om.MSpace.kWorld)
        width = area / max(longest, 1e-9)
        strip[it.index()] = (width < strip_cm and longest >= 2.0 * width) or area < 0.5 * strip_cm * strip_cm
        it.next()
    soft = [0] * fn.numPolygons
    ite = om.MItMeshEdge(path)
    lo, hi = math.cos(math.radians(smooth_max)), math.cos(math.radians(flat_tol))
    while not ite.isDone():
        faces = ite.getConnectedFaces()
        if len(faces) == 2 and not strip[faces[0]] and not strip[faces[1]] and lo <= normals[faces[0]] * normals[faces[1]] <= hi:
            soft[faces[0]] += 1
            soft[faces[1]] += 1
        ite.next()
    counts = [fn.polygonVertexCount(i) for i in range(fn.numPolygons)]
    curved = [i for i in range(fn.numPolygons) if soft[i] >= 2 and not strip[i]]
    return {"polygons": fn.numPolygons, "triangles": sum(c - 2 for c in counts), "tris": sum(1 for c in counts if c == 3),
            "quads": sum(1 for c in counts if c == 4), "ngons": sum(1 for c in counts if c > 4), "bevel_faces": sum(1 for s in strip if s),
            "curved_faces": len(curved), "curved_tris": sum(1 for i in curved if counts[i] == 3),
            "curved_ngons": sum(1 for i in curved if counts[i] > 4)}


def metric_uvs(cmds, node, cm_per_uv):
    """Scale every UV shell about its middle so that its UV area matches its surface (one UV unit = cm_per_uv), turn
    over a shell that is mirrored, and move every shell by whole tiles so that its middle lies in the first tile (the
    unfold leaves shells tens of units away, where a small face has no measurable UV area in single precision).
    Done with polyEditUV, so that it holds on a mesh with construction history."""
    import math
    import maya.api.OpenMaya as om
    shape = cmds.listRelatives(node, shapes=True, fullPath=True, noIntermediate=True)[0]
    fn, path = fn_mesh(shape)
    name = fn.currentUVSetName()
    us, vs = fn.getUVs(name)
    if not len(us):
        return 0
    count, shell_of = fn.getUvShellsIds(name)
    area3, area2 = [0.0] * count, [0.0] * count
    it = om.MItMeshPolygon(path)
    while not it.isDone():
        if it.hasUVs(name):
            ids = [it.getUVIndex(i, name) for i in range(it.polygonVertexCount())]
            signed = 0.0
            for i in range(len(ids)):
                a, b = ids[i], ids[(i + 1) % len(ids)]
                signed += us[a] * vs[b] - us[b] * vs[a]
            area3[shell_of[ids[0]]] += it.getArea(om.MSpace.kWorld)
            area2[shell_of[ids[0]]] += 0.5 * signed
        it.next()
    members = [[] for _ in range(count)]
    for i, s in enumerate(shell_of):
        members[s].append(i)
    for s in range(count):
        if abs(area2[s]) <= 1e-12 or area3[s] <= 1e-9 or not members[s]:
            continue
        k = (area3[s] / (cm_per_uv * cm_per_uv) / abs(area2[s])) ** 0.5
        cu = sum(us[i] for i in members[s]) / len(members[s])
        cv = sum(vs[i] for i in members[s]) / len(members[s])
        maps = ["%s.map[%d]" % (node, i) for i in members[s]]
        cmds.polyEditUV(maps, pivotU=cu, pivotV=cv, scaleU=-k if area2[s] < 0 else k, scaleV=k)
        if math.floor(cu) or math.floor(cv):            # a whole number of tiles back towards 0: the same texture, and
            cmds.polyEditUV(maps, relative=True, uValue=-math.floor(cu), vValue=-math.floor(cv))   # float precision for small faces
    return count


def uv_numbers(cmds, mesh, uv_m):
    """UV measures of a mesh (on a triangulated copy): per material metres per UV unit, spread, stretch, defects."""
    if REPO_MAYA not in sys.path:
        sys.path.insert(0, REPO_MAYA)
    import mayalib
    import uvqa
    copy = cmds.duplicate(mesh, name="uvqa_copy")[0]
    cmds.polyTriangulate(copy, ch=False)
    shape = cmds.listRelatives(copy, shapes=True, fullPath=True, noIntermediate=True)[0]
    P, UV, tri_vertex, material = mayalib.arrays(shape)
    cmds.delete(copy)
    expected = {m: uv_m for m in set(material)}
    return uvqa.measure(P, UV, tri_vertex, material, expected_uv_m=expected)
