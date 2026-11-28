"""nodekit: a small helper to write Cycles node trees as expressions."""
import bpy


def srgb(r, g, b):
    f = lambda c: c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return (f(r), f(g), f(b), 1.0)


def hexc(h):
    h = h.lstrip("#")
    return srgb(*(int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)))


def scale_c(c, k):
    return (c[0] * k, c[1] * k, c[2] * k, 1.0)


class NK:
    def __init__(self, mat):
        self.mat = mat
        mat.use_nodes = True
        self.nt = mat.node_tree
        self.nt.nodes.clear()
        self._n = 0
        self._attr = {}
        self._geo = None

    def new(self, kind, **props):
        n = self.nt.nodes.new(kind)
        n.location = (self._n % 14 * 190, -(self._n // 14) * 240)
        self._n += 1
        for k, v in props.items():
            setattr(n, k, v)
        return n

    def set(self, sock, v):
        if v is None:
            return
        if isinstance(v, bpy.types.NodeSocket):
            self.nt.links.new(v, sock)
            return
        if isinstance(v, (int, float)):
            try:
                sock.default_value = v
            except (TypeError, ValueError):
                n = len(sock.default_value)
                sock.default_value = (v, v, v, 1.0)[:n] if n == 4 else (v,) * n
            return
        v = tuple(v)
        n = len(sock.default_value)
        if len(v) == 3 and n == 4:
            v = v + (1.0,)
        sock.default_value = v[:n]

    # ---- inputs
    def attr(self, name):
        if name not in self._attr:
            self._attr[name] = self.new("ShaderNodeAttribute", attribute_name=name)
        return self._attr[name].outputs["Vector"]

    def geo(self, out):
        if self._geo is None:
            self._geo = self.new("ShaderNodeNewGeometry")
        return self._geo.outputs[out]

    def value(self, v):
        n = self.new("ShaderNodeValue")
        n.outputs[0].default_value = v
        return n.outputs[0]

    def rgb(self, c):
        n = self.new("ShaderNodeRGB")
        n.outputs[0].default_value = c
        return n.outputs[0]

    # ---- math
    def m(self, op, a, b=None, c=None, clamp=False):
        n = self.new("ShaderNodeMath", operation=op, use_clamp=clamp)
        self.set(n.inputs[0], a)
        self.set(n.inputs[1], b)
        self.set(n.inputs[2], c)
        return n.outputs[0]

    def add(self, a, b):
        return self.m("ADD", a, b)

    def sub(self, a, b):
        return self.m("SUBTRACT", a, b)

    def mul(self, a, b):
        return self.m("MULTIPLY", a, b)

    def madd(self, a, b, c):
        return self.m("MULTIPLY_ADD", a, b, c)

    def sat(self, a):
        return self.m("ADD", a, 0.0, clamp=True)

    def vm(self, op, a, b=None, s=None):
        n = self.new("ShaderNodeVectorMath", operation=op)
        self.set(n.inputs[0], a)
        self.set(n.inputs[1], b)
        if s is not None:
            self.set(n.inputs["Scale"], s)
        return n.outputs["Value"] if op in ("DOT_PRODUCT", "LENGTH", "DISTANCE") else n.outputs["Vector"]

    def sep(self, v):
        n = self.new("ShaderNodeSeparateXYZ")
        self.set(n.inputs[0], v)
        return n.outputs[0], n.outputs[1], n.outputs[2]

    def comb(self, x=0.0, y=0.0, z=0.0):
        n = self.new("ShaderNodeCombineXYZ")
        self.set(n.inputs[0], x)
        self.set(n.inputs[1], y)
        self.set(n.inputs[2], z)
        return n.outputs[0]

    def mapr(self, v, a, b, c=0.0, d=1.0, smooth=False):
        n = self.new("ShaderNodeMapRange", clamp=True, interpolation_type="SMOOTHSTEP" if smooth else "LINEAR")
        self.set(n.inputs[0], v)
        for i, x in enumerate((a, b, c, d)):
            self.set(n.inputs[i + 1], x)
        return n.outputs[0]

    # ---- colour
    def mix(self, f, a, b, blend="MIX"):
        n = self.new("ShaderNodeMix", data_type="RGBA", blend_type=blend, clamp_factor=True)
        self.set(n.inputs[0], f)
        self.set(n.inputs[6], a)
        self.set(n.inputs[7], b)
        return n.outputs[2]

    def mixf(self, f, a, b):
        n = self.new("ShaderNodeMix", data_type="FLOAT", clamp_factor=True)
        self.set(n.inputs[0], f)
        self.set(n.inputs[2], a)
        self.set(n.inputs[3], b)
        return n.outputs[0]

    def ramp(self, f, stops, interp="LINEAR"):
        n = self.new("ShaderNodeValToRGB")
        cr = n.color_ramp
        cr.interpolation = interp
        stops = sorted(stops, key=lambda s: s[0])
        cr.elements[0].position = stops[0][0]
        cr.elements[1].position = stops[-1][0]
        for p, _ in stops[1:-1]:
            cr.elements.new(p)
        for e, (_, c) in zip(cr.elements, stops):
            e.color = c
        self.set(n.inputs[0], f)
        return n.outputs["Color"]

    # ---- textures
    def noise(self, v, scale, detail=2.0, rough=0.5, dist=0.0, color=False):
        n = self.new("ShaderNodeTexNoise", noise_dimensions="3D")
        self.set(n.inputs["Vector"], v)
        self.set(n.inputs["Scale"], scale)
        self.set(n.inputs["Detail"], detail)
        self.set(n.inputs["Roughness"], rough)
        self.set(n.inputs["Distortion"], dist)
        return n.outputs["Color"] if color else n.outputs["Factor"]

    def white(self, w):
        n = self.new("ShaderNodeTexWhiteNoise", noise_dimensions="1D")
        self.set(n.inputs["W"], w)
        return n.outputs["Value"]

    def voronoi(self, v, scale, feature="F1", rand=1.0):
        n = self.new("ShaderNodeTexVoronoi", voronoi_dimensions="3D", feature=feature)
        self.set(n.inputs["Vector"], v)
        self.set(n.inputs["Scale"], scale)
        self.set(n.inputs["Randomness"], rand)
        return n

    def brick(self, v, c1, c2, mortar, width, height, msize=0.012, msmooth=0.2, offset=0.5):
        n = self.new("ShaderNodeTexBrick", offset=offset, offset_frequency=2, squash=1.0)
        self.set(n.inputs["Vector"], v)
        self.set(n.inputs["Color1"], c1)
        self.set(n.inputs["Color2"], c2)
        self.set(n.inputs["Mortar"], mortar)
        self.set(n.inputs["Scale"], 1.0)
        self.set(n.inputs["Mortar Size"], msize)
        self.set(n.inputs["Mortar Smooth"], msmooth)
        self.set(n.inputs["Bias"], 0.0)
        self.set(n.inputs["Brick Width"], width)
        self.set(n.inputs["Row Height"], height)
        return n
