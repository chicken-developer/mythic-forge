"""Maya without its window (mayapy): start / stop, the project of the repository, mesh data as numpy arrays.

Maya is `E:/Autodesks/Maya2026` on this machine; MAYA_LOCATION or the `maya` key of `tools/maya/maya_env.json`
names another one. The Maya project is `<repo>/Assets/Maya` (workspace.mel there; scenes in `scenes/`).
Scenes are in centimetres, Y up, like the FBX the hip writes and like Unreal's import expects.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)
REPO = os.path.dirname(os.path.dirname(TOOLS))
PROJECT = os.path.join(REPO, "Assets", "Maya").replace("\\", "/")
GAME_FBX = os.path.join(REPO, "TDGAssets", "SourceAssets", "HBuildGame").replace("\\", "/")
MATERIAL_TABLE = os.path.join(REPO, "TDGAssets", "Tools", "HBuild", "game_materials.json")


def start(plugins=("fbxmaya", "Unfold3D")):
    """Initialise Maya in this mayapy process, set the project and load the plug-ins. Returns maya.cmds."""
    import maya.standalone
    maya.standalone.initialize(name="python")
    import maya.cmds as cmds
    for plug in plugins:
        cmds.loadPlugin(plug, quiet=True)
    if os.path.isdir(PROJECT):
        cmds.workspace(PROJECT, openWorkspace=True)
    cmds.currentUnit(linear="cm")
    return cmds


def finish(code=0):
    """Leave without Maya's interpreter teardown (it aborts with a GIL error once plug-ins were loaded)."""
    sys.stdout.flush()
    sys.stderr.flush()
    try:
        import maya.standalone
        maya.standalone.uninitialize()
    finally:
        os._exit(code)


def material_table():
    """({mat_id: metres per UV unit}, [mat_ids whose texture follows the piece]) from game_materials.json."""
    with open(MATERIAL_TABLE, encoding="utf-8") as f:
        slots = json.load(f)["slots"]
    uv_m = {k: float(v["uv_m"]) for k, v in slots.items() if v.get("material")}
    grain = [k for k, v in slots.items() if v.get("material") == "wood"]
    return uv_m, grain


def mesh_shapes():
    import maya.cmds as cmds
    return [m for m in cmds.ls(type="mesh", long=True) if not cmds.getAttr(m + ".intermediateObject")]


def mat_id_of(shading_group):
    """M_wall -> wall: the generator's mat_id behind a shading group (its surface shader's name)."""
    import maya.cmds as cmds
    shader = (cmds.listConnections(shading_group + ".surfaceShader") or [shading_group])[0]
    name = shader.split(":")[-1]
    return name[2:] if name.startswith("M_") else name


def arrays(shape, uv_set=None):
    """A triangle mesh as numpy arrays: P (T,3,3) metres, UV (T,3,2), tri_vertex (T,3), material (T,) mat_ids.

    Every polygon must be a triangle (the game mesh is). A polygon without UVs in `uv_set` gets zero UVs.
    """
    import numpy as np
    import maya.api.OpenMaya as om
    sel = om.MSelectionList()
    sel.add(shape)
    path = sel.getDagPath(0)
    fn = om.MFnMesh(path)
    uv_set = uv_set or fn.currentUVSetName()
    counts, vertex_ids = fn.getVertices()
    counts = np.array(counts)
    if not (counts == 3).all():
        raise RuntimeError("%s: %d polygons are not triangles" % (shape, int((counts != 3).sum())))
    T = len(counts)
    tri_vertex = np.array(vertex_ids, dtype=np.int64).reshape(T, 3)
    points = np.array([[p.x, p.y, p.z] for p in fn.getPoints(om.MSpace.kWorld)]) / 100.0
    us, vs = fn.getUVs(uv_set)
    uv_values = np.column_stack([np.array(us), np.array(vs)]) if len(us) else np.zeros((1, 2))
    uv_counts, uv_ids = fn.getAssignedUVs(uv_set)
    uv_counts = np.array(uv_counts)
    UV = np.zeros((T, 3, 2))
    if (uv_counts == 3).all():
        UV = uv_values[np.array(uv_ids, dtype=np.int64).reshape(T, 3)]
    else:
        ids = np.array(uv_ids, dtype=np.int64)
        start_at = np.concatenate(([0], np.cumsum(uv_counts)[:-1]))
        mapped = np.flatnonzero(uv_counts == 3)
        UV[mapped] = uv_values[ids[start_at[mapped][:, None] + np.arange(3)[None, :]]]
    shaders, face_shader = fn.getConnectedShaders(path.instanceNumber())
    names = [mat_id_of(om.MFnDependencyNode(s).name()) for s in shaders]
    face_shader = np.array(face_shader)
    material = np.array([names[i] if i >= 0 else "" for i in face_shader], dtype=object)
    return points[tri_vertex], UV, tri_vertex, material
