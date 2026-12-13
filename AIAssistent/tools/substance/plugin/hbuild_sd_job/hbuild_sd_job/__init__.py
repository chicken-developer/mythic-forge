"""Substance 3D Designer plugin that runs ONE job described by a JSON file and writes a log (hbuild pipeline).

It only loads when tools/substance/sd_run.py starts Designer: that launcher adds this folder to
SBS_DESIGNER_PYTHON_PATH and sets HBUILD_SD_JOB to the job file. Without HBUILD_SD_JOB the plugin does nothing.
Designer 16 has no headless Python: the `sd` API only exists inside the running application, so the window opens
while the job runs; the launcher closes the Designer it started when the log ends with DONE or ERROR.

Job (JSON):
  {"mode": "probe", "log": ..., "definitions": [...], "library": {"file.sbs": ["graph", ...]}}
  {"mode": "build", "log": ..., "sbs": <out .sbs>, "sbsar": <out .sbsar>, "graph": <graph description>}
Graph description (tools/substance/materials/*.json):
  {"identifier": "stone_wall",
   "nodes": {"<name>": {"def": "sbs::compositing::blend" | "lib": ["hbao.sbs", "hbao"] | "bitmap": "<path>",
                        "params": {"<property id>": value}, "pos": [col, row],
                        "usage": "baseColor" (output nodes), "identifier": "<output name>"}},
   "links": [["<from node>", "<to node>.<input id>"], ["<from node>.<output id>", "<to node>.<input id>"]]}
Values are converted by the type of the property: number, [x, y(, z, w)], colour [r, g, b, a], true/false,
or an enum value by name or number (a wrong name is logged together with the valid names).
The sd API raises APIException, which derives from BaseException: every handler here catches BaseException.
"""
import json
import os
import time
import traceback

JOB_PATH = os.environ.get("HBUILD_SD_JOB", "")
T0 = time.time()
JOB = {}


def log(event, **kw):
    kw.update(event=event, t=round(time.time() - T0, 1))
    with open(JOB["log"], "a", encoding="utf-8") as f:
        f.write(json.dumps(kw, default=str) + "\n")


def _props(node, cat):
    out = {}
    for p in node.getProperties(cat):
        try:
            t = p.getType()
            out[p.getId()] = t.getId() if t else None
        except BaseException as e:                                    # noqa: BLE001
            out[p.getId()] = "?" + str(e)[:40]
    return out


def _value(type_id, v):
    """JSON value -> SDValue for a property of the given type id."""
    from sd.api.sdbasetypes import float2, float3, float4, int2, ColorRGBA, ColorRGB
    from sd.api.sdvaluefloat import SDValueFloat
    from sd.api.sdvaluefloat2 import SDValueFloat2
    from sd.api.sdvaluefloat3 import SDValueFloat3
    from sd.api.sdvaluefloat4 import SDValueFloat4
    from sd.api.sdvalueint import SDValueInt
    from sd.api.sdvalueint2 import SDValueInt2
    from sd.api.sdvaluebool import SDValueBool
    from sd.api.sdvaluestring import SDValueString
    from sd.api.sdvaluecolorrgba import SDValueColorRGBA
    from sd.api.sdvaluecolorrgb import SDValueColorRGB
    from sd.api.sdvalueenum import SDValueEnum
    t = type_id or ""
    if t == "float":
        return SDValueFloat.sNew(float(v))
    if t == "int":
        return SDValueInt.sNew(int(v))
    if t == "bool":
        return SDValueBool.sNew(bool(v))
    if t == "string":
        return SDValueString.sNew(str(v))
    if t == "float2":
        return SDValueFloat2.sNew(float2(*v))
    if t == "float3":
        return SDValueFloat3.sNew(float3(*v))
    if t == "float4":
        return SDValueFloat4.sNew(float4(*v))
    if t == "int2":
        return SDValueInt2.sNew(int2(*v))
    if t == "ColorRGBA":
        return SDValueColorRGBA.sNew(ColorRGBA(*v))
    if t == "ColorRGB":
        return SDValueColorRGB.sNew(ColorRGB(*v))
    if isinstance(v, str):                                        # enum by value name
        return SDValueEnum.sFromValueId(t, v)
    if isinstance(v, bool):
        return SDValueBool.sNew(v)
    if isinstance(v, int):                                        # enum by number
        return SDValueEnum.sFromValue(t, v)
    raise ValueError("no conversion for type %r (value %r)" % (t, v))


def probe(ctx):
    import sd
    from sd.api.sdproperty import SDPropertyCategory
    from sd.api.sdapplication import SDApplicationPath
    from sd.api.sbs.sdsbscompgraph import SDSBSCompGraph
    app = ctx.getSDApplication()
    pm = app.getPackageMgr()
    log("env", version=app.getVersion(), resources=app.getPath(SDApplicationPath.DefaultResourcesDir))
    pkg = pm.newUserPackage()
    g = SDSBSCompGraph.sNew(pkg)
    for d in JOB.get("definitions", []):
        try:
            n = g.newNode(d)
            log("definition", id=d, inputs=_props(n, SDPropertyCategory.Input), outputs=_props(n, SDPropertyCategory.Output),
                annotations=_props(n, SDPropertyCategory.Annotation))
        except BaseException as e:                                    # noqa: BLE001
            log("definition_error", id=d, error=str(e)[:200])
    res = app.getPath(SDApplicationPath.DefaultResourcesDir)
    for fname, graphs in JOB.get("library", {}).items():
        try:
            lib = pm.loadUserPackage(os.path.join(res, "packages", fname), True)
            names = [r.getIdentifier() for r in lib.getChildrenResources(True)]
            log("library", file=fname, resources=names[:40])
            for gid in graphs:
                r = lib.findResourceFromUrl(gid)
                n = g.newInstanceNode(r)
                log("instance", file=fname, graph=gid, inputs=_props(n, SDPropertyCategory.Input),
                    outputs=_props(n, SDPropertyCategory.Output))
        except BaseException as e:                                    # noqa: BLE001
            log("library_error", file=fname, error=str(e)[:300])


def build(ctx):
    from sd.api.sdbasetypes import float2
    from sd.api.sdproperty import SDPropertyCategory
    from sd.api.sdapplication import SDApplicationPath
    from sd.api.sbs.sdsbscompgraph import SDSBSCompGraph
    from sd.api.sdresourcebitmap import SDResourceBitmap
    from sd.api.sdresource import EmbedMethod
    from sd.api.sdvaluearray import SDValueArray
    from sd.api.sdvalueusage import SDValueUsage
    from sd.api.sdvaluestring import SDValueString
    from sd.api.sdtypeusage import SDTypeUsage
    from sd.api.sdusage import SDUsage
    from sd.api.sbs.sdsbsarexporter import SDSBSARExporter
    app = ctx.getSDApplication()
    pm = app.getPackageMgr()
    res = app.getPath(SDApplicationPath.DefaultResourcesDir)
    desc = JOB["graph"]
    pkg = pm.newUserPackage()
    g = SDSBSCompGraph.sNew(pkg)
    g.setIdentifier(desc["identifier"])
    libs, nodes = {}, {}
    GRID = 160.0
    for name, nd in desc["nodes"].items():
        if "def" in nd:
            n = g.newNode(nd["def"])
        elif "lib" in nd:
            fname, gid = nd["lib"]
            if fname not in libs:
                libs[fname] = pm.loadUserPackage(os.path.join(res, "packages", fname), True)
            n = g.newInstanceNode(libs[fname].findResourceFromUrl(gid))
        elif "bitmap" in nd:
            r = SDResourceBitmap.sNewFromFile(pkg, nd["bitmap"], EmbedMethod.Linked)
            r.setIdentifier(name)
            n = g.newInstanceNode(r)
        else:
            raise ValueError("node %s: needs def, lib or bitmap" % name)
        if n is None:
            raise ValueError("node %s could not be created (%s)" % (name, nd))
        nodes[name] = n
        if "pos" in nd:
            n.setPosition(float2(nd["pos"][0] * GRID, nd["pos"][1] * GRID))
        for pid, v in nd.get("params", {}).items():
            p = n.getPropertyFromId(pid, SDPropertyCategory.Input)
            if p is None:
                log("missing_param", node=name, param=pid, have=sorted(_props(n, SDPropertyCategory.Input)))
                continue
            try:
                n.setPropertyValue(p, _value(p.getType().getId(), v))
            except BaseException as e:                                # noqa: BLE001
                enum = []
                try:
                    enum = [x.getId() for x in p.getType().getEnumerators()]
                except BaseException:                             # noqa: BLE001  (not an enum)
                    pass
                # the enum of a library graph (e.g. the mode of Slope Blur) is not a registered type: SDValueEnum
                # cannot be made for it, but the property takes the index of the value as an int
                if enum and (isinstance(v, int) or v in enum):
                    try:
                        from sd.api.sdvalueint import SDValueInt
                        n.setPropertyValue(p, SDValueInt.sNew(v if isinstance(v, int) else enum.index(v)))
                        continue
                    except BaseException as e2:                   # noqa: BLE001
                        e = e2
                log("param_error", node=name, param=pid, type=p.getType().getId(), value=v, error=repr(e)[:200], enum=enum)
        if nd.get("def") == "sbs::compositing::output":
            arr = SDValueArray.sNew(SDTypeUsage.sNew(), 0)
            use = nd.get("usage", "baseColor")
            arr.pushBack(SDValueUsage.sNew(SDUsage.sNew(use, nd.get("components", "RGBA"), nd.get("colorspace", "Linear"))))
            n.setAnnotationPropertyValueFromId("usages", arr)
            n.setAnnotationPropertyValueFromId("identifier", SDValueString.sNew(nd.get("identifier", name)))
            n.setAnnotationPropertyValueFromId("label", SDValueString.sNew(nd.get("identifier", name)))
    for src, dst in desc["links"]:
        sn, _, so = src.partition(".")
        dn, _, di = dst.partition(".")
        a, b = nodes[sn], nodes[dn]
        if not so:
            so = a.getProperties(SDPropertyCategory.Output)[0].getId()
        try:
            a.newPropertyConnectionFromId(so, b, di)
        except BaseException as e:                                    # noqa: BLE001
            log("link_error", src=src, dst=dst, error=str(e)[:200],
                outputs=sorted(_props(a, SDPropertyCategory.Output)), inputs=sorted(_props(b, SDPropertyCategory.Input)))
    os.makedirs(os.path.dirname(JOB["sbs"]), exist_ok=True)
    pm.savePackageAs(pkg, JOB["sbs"])
    log("saved", sbs=JOB["sbs"], nodes=len(nodes), exists=os.path.exists(JOB["sbs"]))
    if JOB.get("sbsar"):
        try:
            ex = SDSBSARExporter.sNew()
            ex.exportPackageToSBSAR(pkg, JOB["sbsar"])
            log("sbsar", path=JOB["sbsar"], exists=os.path.exists(JOB["sbsar"]))
        except BaseException as e:                                    # noqa: BLE001
            log("sbsar_error", error=str(e)[:300])


def run():
    global JOB
    with open(JOB_PATH, encoding="utf-8") as f:
        JOB = json.load(f)
    open(JOB["log"], "w").close()
    try:
        import sd
        ctx = sd.getContext()
        {"probe": probe, "build": build}[JOB["mode"]](ctx)
        log("DONE")
    except BaseException:                                             # noqa: BLE001
        log("ERROR", trace=traceback.format_exc()[-2500:])


def initializeSDPlugin():
    if not JOB_PATH:
        return
    try:
        # after the application has finished starting (the package manager is ready then)
        from PySide6 import QtCore
        QtCore.QTimer.singleShot(1500, run)
    except BaseException:                                             # noqa: BLE001
        run()


def uninitializeSDPlugin():
    pass
