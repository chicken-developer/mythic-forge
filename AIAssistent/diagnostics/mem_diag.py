"""hython mem_diag.py <asset>: cook the generator's HIGH output and the QA branch node by node under a memory
cap (HB_MEM_GB), printing the process memory after each node, to find the node that runs away."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import ctypes
import os
import sys
import time

sys.path.insert(0, _T)
from hbuild import polite

print("limits:", polite.apply(), flush=True)
import hou


class PMC(ctypes.Structure):
    _fields_ = [("cb", ctypes.c_ulong), ("PageFaultCount", ctypes.c_ulong), ("PeakWorkingSetSize", ctypes.c_size_t),
                ("WorkingSetSize", ctypes.c_size_t), ("a", ctypes.c_size_t), ("b", ctypes.c_size_t), ("c", ctypes.c_size_t),
                ("d", ctypes.c_size_t), ("PagefileUsage", ctypes.c_size_t), ("PeakPagefileUsage", ctypes.c_size_t)]


def mem():
    k = ctypes.WinDLL("kernel32")
    ps = ctypes.WinDLL("psapi")
    k.GetCurrentProcess.restype = ctypes.c_void_p
    ps.GetProcessMemoryInfo.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_ulong]
    c = PMC()
    c.cb = ctypes.sizeof(c)
    ps.GetProcessMemoryInfo(k.GetCurrentProcess(), ctypes.byref(c), c.cb)
    return c.PagefileUsage / 2 ** 30


asset = sys.argv[1]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
print("loaded, commit %.2f GB" % mem(), flush=True)
order = ["OUT_OUTPUT", "roof_tiles_tile_pts", "roof_tiles_tile_copy", "OUT_ROOF_TILES", "high_bevel_all", "high_finite",
         "high_tiles_merge", "OUT_HIGH", "qa_unpack", "qa_init", "qa_topo", "qa_sdf", "qa_buried", "qa_uv", "OUT_QA"]
for name in order:
    n = gen.node(name)
    if n is None:
        print("missing", name)
        continue
    t0 = time.time()
    print(">> cooking %s ..." % name, flush=True)
    try:
        n.cook(force=False)
        g = n.geometry()
        bb = g.boundingBox()
        extra = ""
        if name in ("high_bevel_all", "high_finite", "OUT_HIGH", "qa_unpack"):
            import numpy as np
            P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
            fin = np.isfinite(P).all(1)
            extra = "  nonfinite pts %d  |P|max %.3g" % (int((~fin).sum()), float(np.abs(P[fin]).max()) if fin.any() else -1)
        print("   ok %.1fs  prims %d  pts %d  bbox %s  commit %.2f GB%s" % (
            time.time() - t0, len(g.prims()), len(g.points()), [round(v, 2) for v in bb.sizevec()], mem(), extra), flush=True)
    except Exception as e:
        print("   FAILED %.1fs commit %.2f GB: %s" % (time.time() - t0, mem(), str(e)[:300]), flush=True)
        errs = n.errors()
        if errs:
            print("   node errors:", [x[:200] for x in errs][:2], flush=True)
print("done, commit %.2f GB" % mem())
