# ROOF / deck_look (1.3): kt::roof's slab is now the boarded deck on the rafters, so it is timber, not clay. Timber
# carries standards uv.grain_m_per_uv metres per UV unit, the deck came with uv.tiling_m_per_uv: its UVs are scaled to match.
node = hou.pwd()
geo = node.geometry()
hda = node.parent()
uv_std = hda.hm().standards(hda)["uv"]
k = float(uv_std["tiling_m_per_uv"]) / max(float(uv_std["grain_m_per_uv"]), 1e-3)
for prim in geo.prims():
    prim.setAttribValue("mat_id", "timber")
uv = geo.findVertexAttrib("uv")
if uv is not None:
    for prim in geo.prims():
        for v in prim.vertices():
            a = v.attribValue(uv)
            v.setAttribValue(uv, (a[0] * k, a[1] * k, a[2]))
