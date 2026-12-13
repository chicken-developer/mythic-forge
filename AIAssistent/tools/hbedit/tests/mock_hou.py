"""Fake `hou` for dry-running hbuild without Houdini (structure and file logic only - nothing really cooks).

Usage: python tests/dry_run.py   (inserts this module as `hou`)

What it models, enough for the bootstrap generator and the 0.2 edit pipeline:
  nodes (parms with templates and defaults, expressions, wires with output index, flags, comments,
  network boxes, sticky notes), HDA definitions with an interface, sections and contents, libraries
  written to disk at once (a JSON file, or a folder when the library path is a folder - like an
  expanded `hotl -t` library), install / uninstall, locked and unlocked instances, updateFromNode,
  matchCurrentDefinition, copyToHDAFile, changeNodeType, hip save / load as a JSON copy of the scene.
A wrangle whose code contains "this_is_not_vex" fails to cook (to test the cook-error gate).
"""
import json
import os
import types


# ------------------------------------------------------------------------------------------ errors
class Error(Exception):
    def instanceMessage(self):
        return str(self)


class OperationFailed(Error):
    pass


class InvalidInput(Error):
    pass


# ------------------------------------------------------------------------------------------ values
class Vector2(tuple):
    def __new__(cls, *a):
        if len(a) == 1:
            a = tuple(a[0])
        return super().__new__(cls, (float(a[0]), float(a[1])))

    def __add__(self, o):
        return Vector2(self[0] + o[0], self[1] + o[1])


class BoundingRect:
    def __init__(self, x0, y0, x1, y1):
        self.v = (x0, y0, x1, y1)


class Color:
    def __init__(self, rgb):
        self._rgb = tuple(float(x) for x in rgb)

    def rgb(self):
        return self._rgb


class _TT:
    """parm template type (hou.parmTemplateType.X)."""
    def __init__(self, name):
        self._n = name

    def name(self):
        return self._n

    def __repr__(self):
        return "parmTemplateType." + self._n


parmTemplateType = types.SimpleNamespace(**{n: _TT(n) for n in (
    "Float", "Int", "Toggle", "Menu", "String", "Button", "Folder", "FolderSet", "Label", "Separator", "Data")})
scriptLanguage = types.SimpleNamespace(Python="python", Hscript="hscript")
menuType = types.SimpleNamespace(Normal="normal")
parmLook = types.SimpleNamespace(ColorSquare="color", Regular="regular")
parmNamingScheme = types.SimpleNamespace(RGBA="rgba", Base1="base1", XYZW="xyzw")
folderType = types.SimpleNamespace(Tabs="tabs", Simple="simple")
nodeFlag = types.SimpleNamespace(DisplayComment="displaycomment")


class _Lang:
    def __init__(self, n):
        self.n = n

    def __repr__(self):
        return "exprLanguage." + self.n

    def __str__(self):
        return "exprLanguage." + self.n


exprLanguage = types.SimpleNamespace(Hscript=_Lang("Hscript"), Python=_Lang("Python"))


# ------------------------------------------------------------------------------------------ templates
class _Tmpl:
    KIND = "String"

    def __init__(self, name, label, num_components=1, default_value=(), min=0.0, max=10.0, menu_items=(),
                 menu_labels=(), item_generator_script="", script_callback="", parm_templates=(), tags=None, **k):
        self._name, self._label, self._n = name, label, num_components
        self._default = tuple(default_value) if isinstance(default_value, (list, tuple)) else default_value
        self._min, self._max = min, max
        self._menu, self._labels = list(menu_items), list(menu_labels)
        self._gen, self._cb, self._help = item_generator_script, script_callback, ""
        self._tags = dict(tags or {})
        self._kids = list(parm_templates)
        self._hidden = False

    def name(self): return self._name
    def label(self): return self._label
    def setLabel(self, v): self._label = v
    def type(self): return getattr(parmTemplateType, self.KIND)
    def numComponents(self): return self._n
    def defaultValue(self): return self._default
    def setDefaultValue(self, v): self._default = tuple(v) if isinstance(v, (list, tuple)) else v
    def minValue(self): return self._min
    def maxValue(self): return self._max
    def setMinValue(self, v): self._min = v
    def setMaxValue(self, v): self._max = v
    def help(self): return self._help
    def setHelp(self, h): self._help = h
    def menuItems(self): return tuple(self._menu)
    def menuLabels(self): return tuple(self._labels)
    def setMenuItems(self, v): self._menu = list(v)
    def setMenuLabels(self, v): self._labels = list(v)
    def scriptCallback(self): return self._cb
    def setScriptCallback(self, v): self._cb = v
    def itemGeneratorScript(self): return self._gen
    def tags(self): return dict(self._tags)
    def isHidden(self): return self._hidden
    def conditionals(self): return {}
    def parmTemplates(self): return tuple(self._kids)
    def addParmTemplate(self, t): self._kids.append(t)

    def to_dict(self):
        return {"kind": self.KIND, "name": self._name, "label": self._label, "n": self._n,
                "default": list(self._default) if isinstance(self._default, tuple) else self._default,
                "min": self._min, "max": self._max, "menu": self._menu, "labels": self._labels,
                "help": self._help, "cb": self._cb, "gen": self._gen, "tags": self._tags,
                "kids": [k.to_dict() for k in self._kids]}


class FloatParmTemplate(_Tmpl): KIND = "Float"
class IntParmTemplate(_Tmpl): KIND = "Int"
class StringParmTemplate(_Tmpl): KIND = "String"
class ButtonParmTemplate(_Tmpl): KIND = "Button"
class FolderParmTemplate(_Tmpl): KIND = "Folder"


class ToggleParmTemplate(_Tmpl):
    KIND = "Toggle"

    def __init__(self, name, label, default_value=False, **k):
        super().__init__(name, label, 1, default_value=bool(default_value), **k)


class MenuParmTemplate(_Tmpl):
    KIND = "Menu"

    def __init__(self, name, label, menu_items=(), menu_labels=(), default_value=0, **k):
        super().__init__(name, label, 1, default_value=default_value, menu_items=menu_items,
                         menu_labels=menu_labels, **k)


_KINDS = {c.KIND: c for c in (FloatParmTemplate, IntParmTemplate, StringParmTemplate, ButtonParmTemplate,
                              FolderParmTemplate, ToggleParmTemplate, MenuParmTemplate)}


def _tmpl_from(d):
    c = _KINDS[d["kind"]]
    t = _Tmpl.__new__(c)
    _Tmpl.__init__(t, d["name"], d["label"], d["n"], default_value=d["default"], min=d["min"], max=d["max"],
                   menu_items=d["menu"], menu_labels=d["labels"], item_generator_script=d["gen"],
                   script_callback=d["cb"], parm_templates=[_tmpl_from(k) for k in d["kids"]], tags=d["tags"])
    t._help = d["help"]
    return t


class ParmTemplateGroup:
    def __init__(self, items=()):
        self.items = list(items)

    def entries(self): return tuple(self.items)
    def append(self, t): self.items.append(t)

    def _all(self, items=None):
        for t in (self.items if items is None else items):
            yield t
            if t.KIND == "Folder":
                yield from self._all(t._kids)

    def find(self, name):
        return next((t for t in self._all() if t.name() == name), None)

    def findFolder(self, label):
        return next((t for t in self._all() if t.KIND == "Folder" and t.label() == label), None)

    def appendToFolder(self, folder, t):
        self.findFolder(folder.label())._kids.append(t)

    def _container(self, name, items=None):
        items = self.items if items is None else items
        for i, t in enumerate(items):
            if t.name() == name:
                return items, i
            if t.KIND == "Folder":
                r = self._container(name, t._kids)
                if r:
                    return r
        return None

    def insertAfter(self, ref, t):
        items, i = self._container(ref.name())
        items.insert(i + 1, t)

    def replace(self, name, t):
        items, i = self._container(name)
        items[i] = t

    def to_list(self): return [t.to_dict() for t in self.items]

    @staticmethod
    def from_list(lst): return ParmTemplateGroup([_tmpl_from(d) for d in lst])


def _copy_ptg(ptg):
    return ParmTemplateGroup.from_list(ptg.to_list())


# ------------------------------------------------------------------------------------------ parms
class _Parm:
    def __init__(self, node, name, tmpl=None, default=None):
        self.node, self._name, self.tmpl = node, name, tmpl or StringParmTemplate(name, name)
        self.default, self.value, self.expr, self.lang = default, default, None, None

    def name(self): return self._name
    def parmTemplate(self): return self.tmpl

    def set(self, v):
        if self.tmpl.KIND == "Menu" and isinstance(v, str) and v in self.tmpl._menu:
            v = self.tmpl._menu.index(v)
        self.value = v

    def setExpression(self, e, language=None):
        self.expr, self.lang = e, language or exprLanguage.Hscript

    def deleteAllKeyframes(self): self.expr = self.lang = None
    def keyframes(self): return [1] if self.expr is not None else []

    def expression(self):
        if self.expr is None:
            raise OperationFailed("no expression")
        return self.expr

    def expressionLanguage(self): return self.lang

    def eval(self):
        if self.expr is not None:
            return self._eval_expr()
        return self.value

    def _eval_expr(self):
        import re
        m = re.match(r'^ch\("\.\./(\w+)"\)$', self.expr)
        if m and self.node._par is not None:
            p = self.node._par.parm(m.group(1))
            if p is not None:
                return p.eval()
        return self.value

    def unexpandedString(self):
        if self.expr is not None:
            raise OperationFailed("has expression")
        return "" if self.value is None else str(self.value)

    def isAtDefault(self, compare_temporary_defaults=True, compare_expressions=False):
        return self.expr is None and self.value == self.default

    def pressButton(self): pass


class _PTuple(list):
    def __init__(self, parms, name):
        super().__init__(parms)
        self._name = name

    def name(self): return self._name
    def parmTemplate(self): return self[0].tmpl

    def set(self, vals):
        for p, v in zip(self, vals):
            p.set(v)

    def eval(self): return tuple(p.eval() for p in self)


WRANGLE_TYPES = ("attribwrangle", "pointwrangle", "primitivewrangle", "volumewrangle", "detailwrangle")
CODE_TAGS = {"editor": "1", "editorlang": "VEX"}


def _builtin_parms(typ):
    """A few real parms of built-in types (others are made on first use)."""
    if typ in WRANGLE_TYPES:
        return [(StringParmTemplate("snippet", "VEXpression", 1, default_value=("",), tags=CODE_TAGS), ""),
                (MenuParmTemplate("class", "Run Over", ("detail", "primitive", "point", "vertex", "number"),
                                  ("Detail", "Primitives", "Points", "Vertices", "Numbers"), default_value=2), 2)]
    if typ == "python":
        return [(StringParmTemplate("python", "Python Code", 1, default_value=("",),
                                    tags={"editor": "1", "editorlang": "python"}), "")]
    return []


def _flat_templates(ptg):
    out = []
    for t in ptg._all():
        if t.KIND in ("Folder", "FolderSet"):
            continue
        out.append(t)
    return out


def _parms_from_ptg(node, ptg):
    parms, tuples = {}, {}
    for t in _flat_templates(ptg):
        d = t.defaultValue()
        if t._n > 1:
            names = [t.name() + s for s in ("r", "g", "b", "a")[:t._n]]
            ds = list(d) if isinstance(d, (list, tuple)) else [d] * t._n
            ps = [_Parm(node, nm, t, ds[i] if i < len(ds) else 0.0) for i, nm in enumerate(names)]
            for p in ps:
                parms[p.name()] = p
            tuples[t.name()] = ps
        else:
            dv = d[0] if isinstance(d, (list, tuple)) and d else (None if isinstance(d, tuple) else d)
            if t.KIND == "Toggle":
                dv = int(bool(dv))
            p = _Parm(node, t.name(), t, dv)
            parms[t.name()] = p
            tuples[t.name()] = [p]
    return parms, tuples


# ------------------------------------------------------------------------------------------ network items
class _Item:
    def __init__(self, parent, name):
        self._par, self._name = parent, name
        self._pos, self._size, self._color = Vector2(0, 0), Vector2(1.0, 0.3), Color((0.8, 0.8, 0.8))

    def name(self): return self._name
    def parent(self): return self._par
    def position(self): return Vector2(self._pos)
    def setPosition(self, p): self._pos = Vector2(p)
    def size(self): return Vector2(self._size)
    def setSize(self, s): self._size = Vector2(s)
    def color(self): return self._color
    def setColor(self, c): self._color = c


class _Box(_Item):
    def __init__(self, parent, name):
        super().__init__(parent, name)
        self._nodes, self._comment, self._color, self._min = [], "", Color((.5, .5, .5)), False

    def addNode(self, n):
        for b in self._par.boxes:
            if n in b._nodes:
                b._nodes.remove(n)
        self._nodes.append(n)
        if len(self._nodes) > 1:               # Houdini grows the box to the new node
            self._grow(n)

    def _grow(self, n):
        x0, y0 = self._pos
        x1, y1 = x0 + self._size[0], y0 + self._size[1]
        px, py = n.position()
        x0, y0, x1, y1 = min(x0, px - .2), min(y0, py - .2), max(x1, px + 1.3), max(y1, py + .5)
        self._pos, self._size = Vector2(x0, y0), Vector2(x1 - x0, y1 - y0)

    def nodes(self): return list(self._nodes)

    def fitAroundContents(self):
        if not self._nodes:
            return
        xs = [n.position()[0] for n in self._nodes]
        ys = [n.position()[1] for n in self._nodes]
        self._pos = Vector2(min(xs) - .2, min(ys) - .2)
        self._size = Vector2(max(xs) - min(xs) + 1.5, max(ys) - min(ys) + .7)

    def setPosition(self, p):                  # moving a box moves what is inside (as in Houdini)
        d = (p[0] - self._pos[0], p[1] - self._pos[1])
        for n in self._nodes:
            n._pos = Vector2(n._pos[0] + d[0], n._pos[1] + d[1])
        self._pos = Vector2(p)

    def setBounds(self, r):
        x0, y0, x1, y1 = r.v
        self._pos, self._size = Vector2(x0, y0), Vector2(x1 - x0, y1 - y0)

    def setComment(self, c): self._comment = c
    def comment(self): return self._comment
    def isMinimized(self): return self._min


class _Sticky(_Item):
    def __init__(self, parent, name):
        super().__init__(parent, name)
        self._text, self._color = "", Color((1.0, 0.969, 0.522))

    def setText(self, t): self._text = t
    def text(self): return self._text


class SubnetIndirectInput:
    def __init__(self, parent, i): self._p, self._i = parent, i
    def number(self): return self._i
    def name(self): return "(subnet input %d)" % self._i
    def parent(self): return self._p


class _Conn:
    def __init__(self, src, dst, i, o): self.src, self.dst, self.i, self.o = src, dst, i, o
    def inputItem(self): return self.src
    def inputNode(self): return None if isinstance(self.src, SubnetIndirectInput) else self.src
    def outputNode(self): return self.dst
    def inputIndex(self): return self.i
    def outputIndex(self): return self.o


class _Category:
    def __init__(self, n): self._n = n
    def name(self): return self._n


SOP, OBJ, DRIVER = _Category("Sop"), _Category("Object"), _Category("Driver")


class _Type:
    def __init__(self, name, cat=SOP): self._name, self._cat = name, cat
    def name(self): return self._name
    def category(self): return self._cat

    def definition(self):
        return _PREFERRED.get(self._name)


# ------------------------------------------------------------------------------------------ node
class Node(_Item):
    def __init__(self, parent, typ, name, cat=SOP):
        super().__init__(parent, name)
        self._type = _Type(typ, cat)
        self._inputs = {}
        self.kids, self.boxes, self.notes = [], [], []
        self._parms, self._tuples, self._spare = {}, {}, []
        self._comment, self._flags = "", {}
        self._locked = False
        self._errors = []
        self._size = Vector2(1.13, 0.28)
        for t, d in _builtin_parms(typ):
            p = _Parm(self, t.name(), t, d)
            self._parms[t.name()], self._tuples[t.name()] = p, [p]
        defn = self._type.definition()
        if defn is not None:
            self._parms, self._tuples = _parms_from_ptg(self, defn._ptg)
            _deser_contents(self, defn._contents)
            self._locked = True

    # hierarchy
    def type(self): return self._type
    def path(self):
        if self._par is None:
            return ""
        return self._par.path() + "/" + self._name

    def setName(self, name):
        if self._par and any(k is not self and k._name == name for k in self._par.kids):
            raise OperationFailed("name in use")
        self._name = name

    def createNode(self, typ, name=None, **k):
        if self.isInsideLockedHDA() or self._locked:
            raise OperationFailed("Permission denied: inside a locked asset")
        name = name or typ.split("::")[0]
        if any(k_._name == name for k_ in self.kids):
            i = 1
            while any(k_._name == "%s%d" % (name, i) for k_ in self.kids):
                i += 1
            name = "%s%d" % (name, i)
        cat = OBJ if self.path() in ("/obj",) and typ in ("geo", "cam", "subnet", "null") else \
            (DRIVER if self.path() == "/out" else SOP)
        n = Node(self, typ, name, cat)
        self.kids.append(n)
        return n

    def node(self, rel):
        if rel.startswith("/"):
            return ROOT.node(rel[1:])
        cur = self
        for part in rel.split("/"):
            if not part or part == ".":
                continue
            if part == "..":
                cur = cur._par
                continue
            cur = next((k for k in cur.kids if k._name == part), None)
            if cur is None:
                return None
        return cur

    def children(self): return tuple(self.kids)

    def allSubChildren(self):
        out = []
        for k in self.kids:
            out.append(k)
            out += k.allSubChildren()
        return out

    def destroy(self):
        for k in list(self._par.kids):
            for i, src in list(k._inputs.items()):
                if src[0] is self:
                    del k._inputs[i]
        for b in self._par.boxes:
            if self in b._nodes:
                b._nodes.remove(self)
        self._par.kids.remove(self)

    def isNetwork(self): return True
    def indirectInputs(self): return [SubnetIndirectInput(self, i) for i in range(4)]
    def displayNode(self):
        return next((k for k in self.kids if k._flags.get("display")), None)

    # wiring
    def setInput(self, i, n, output=0):
        if n is None:
            self._inputs.pop(i, None)
        else:
            self._inputs[i] = (n, output)

    def inputs(self):
        if not self._inputs:
            return ()
        return tuple((self._inputs[i][0] if i in self._inputs and not isinstance(self._inputs[i][0], SubnetIndirectInput)
                      else None) for i in range(max(self._inputs) + 1))

    def inputConnections(self):
        return [_Conn(s, self, i, o) for i, (s, o) in sorted(self._inputs.items())]

    def outputConnections(self):
        out = []
        if self._par is None:
            return out
        for k in self._par.kids:
            for i, (s, o) in sorted(k._inputs.items()):
                if s is self:
                    out.append(_Conn(self, k, i, o))
        return out

    def outputs(self): return [c.outputNode() for c in self.outputConnections()]

    # look
    def comment(self): return self._comment
    def setComment(self, c): self._comment = c
    def setGenericFlag(self, f, v): self._flags[str(f)] = v

    def parentNetworkBox(self):
        if self._par is None:
            return None
        return next((b for b in self._par.boxes if self in b._nodes), None)

    # parms
    def parm(self, name):
        p = self._parms.get(name)
        if p is None and self._type.definition() is None and not name.startswith("no_such"):
            p = self._parms[name] = _Parm(self, name)
            self._tuples[name] = [p]
        return p

    def parmTuple(self, name):
        ps = self._tuples.get(name)
        if ps is None:
            p = self.parm(name)
            return _PTuple([p], name) if p is not None else None
        return _PTuple(ps, name)

    def parms(self): return list(self._parms.values())
    def parmTuples(self): return [_PTuple(v, k) for k, v in self._tuples.items()]
    def spareParms(self): return [self._parms[n] for n in self._spare if n in self._parms]
    def evalParm(self, n): return self.parm(n).eval()

    def parmTemplateGroup(self):
        d = self._type.definition()
        g = _copy_ptg(d._ptg) if d else ParmTemplateGroup()
        for n in self._spare:
            g.append(self._parms[n].tmpl)
        return g

    def setParmTemplateGroup(self, g):
        have = set(self._parms)
        for t in _flat_templates(g):
            if t.name() not in have:
                parms, tuples = _parms_from_ptg(self, ParmTemplateGroup([t]))
                self._parms.update(parms)
                self._tuples.update(tuples)
                self._spare.append(t.name())

    def _refresh_parms(self):
        """The definition's interface changed: add new parms, keep values, update templates."""
        d = self._type.definition()
        parms, tuples = _parms_from_ptg(self, d._ptg)
        for k, p in parms.items():
            if k in self._parms:
                old = self._parms[k]
                p.value, p.expr, p.lang = (old.value if not old.isAtDefault() else p.default), old.expr, old.lang
        self._parms, self._tuples = parms, tuples

    # flags / cook
    def setDisplayFlag(self, v): self._flags["display"] = bool(v)
    def setRenderFlag(self, v): self._flags["render"] = bool(v)
    def setTemplateFlag(self, v): self._flags["template"] = bool(v)
    def bypass(self, v): self._flags["bypass"] = bool(v)
    def isDisplayFlagSet(self): return self._flags.get("display", False)
    def isRenderFlagSet(self): return self._flags.get("render", False)
    def isBypassed(self): return self._flags.get("bypass", False)
    def isTemplateFlagSet(self): return self._flags.get("template", False)
    def isHardLocked(self): return False

    def cook(self, force=False):
        bad = []
        for n in [self] + self.allSubChildren():
            p = n._parms.get("snippet")
            n._errors = ["Reference to undefined variable: this_is_not_vex"] if (
                p is not None and "this_is_not_vex" in str(p.value)) else []
            bad += n._errors
        if bad:
            raise OperationFailed("Error while cooking.")

    def errors(self): return tuple(self._errors)
    def warnings(self): return ()
    def geometry(self): return _Geo()
    def render(self, *a, **k): pass

    # network items
    def createNetworkBox(self, name=None):
        b = _Box(self, name or "netbox%d" % (len(self.boxes) + 1))
        self.boxes.append(b)
        return b

    def networkBoxes(self): return tuple(self.boxes)

    def createStickyNote(self, name=None):
        s = _Sticky(self, name or "sticky%d" % (len(self.notes) + 1))
        self.notes.append(s)
        return s

    def stickyNotes(self): return tuple(self.notes)

    # HDA
    def isLockedHDA(self): return self._locked and self._type.definition() is not None

    def isInsideLockedHDA(self):
        p = self._par
        while p is not None:
            if p._locked:
                return True
            p = p._par
        return False

    def isEditable(self): return not self.isInsideLockedHDA()
    def allowEditingOfContents(self): self._locked = False
    def syncDelayedDefinition(self): pass

    def matchCurrentDefinition(self):
        d = self._type.definition()
        for k in list(self.kids):
            self.kids.remove(k)
        self.boxes, self.notes = [], []
        _deser_contents(self, d._contents)
        self._locked = True

    def createDigitalAsset(self, name, hda_file_name, description, min_num_inputs=0, max_num_inputs=1, **k):
        d = HDADefinition(name, _norm(hda_file_name), description, min_num_inputs, max_num_inputs)
        d._contents = _ser_contents(self)
        _register(d)
        self._type = _Type(name, self._type.category())
        self._locked = False
        d._write()
        return self

    def changeNodeType(self, new_type, keep_name=True, keep_parms=True, keep_network_contents=True,
                       force_change_on_node_type_match=False):
        values = {k: (p.value, p.expr, p.lang) for k, p in self._parms.items() if not p.isAtDefault()}
        n = Node(self._par, new_type, self._name, self._type.category())
        n._pos, n._color, n._inputs, n._flags = self._pos, self._color, dict(self._inputs), dict(self._flags)
        if keep_parms:
            for k, (v, e, l) in values.items():
                if k in n._parms:
                    n._parms[k].value, n._parms[k].expr, n._parms[k].lang = v, e, l
        if keep_network_contents:
            n.kids, n.boxes, n.notes, n._locked = self.kids, self.boxes, self.notes, False
        i = self._par.kids.index(self)
        self._par.kids[i] = n
        for k in self._par.kids:
            for j, (s, o) in list(k._inputs.items()):
                if s is self:
                    k._inputs[j] = (n, o)
        for b in self._par.boxes:
            if self in b._nodes:
                b._nodes[b._nodes.index(self)] = n
        return n


class _BBox:
    def minvec(self): return (-5.0, 0.0, -4.0)
    def maxvec(self): return (5.0, 12.0, 8.0)
    def sizevec(self): return (10.0, 12.0, 8.0)


class _Geo:
    def boundingBox(self): return _BBox()
    def points(self): return []
    def prims(self): return []
    def primAttribs(self): return []


# ------------------------------------------------------------------------------------------ contents <-> JSON
def _ser_node(n):
    return {"name": n._name, "type": n._type.name(), "pos": list(n._pos), "color": list(n._color.rgb()),
            "comment": n._comment, "flags": n._flags,
            "parms": {k: [p.value, p.expr, str(p.lang) if p.lang else None] for k, p in n._parms.items()
                      if not p.isAtDefault()},
            "inputs": {str(i): (["<in>", s._i] if isinstance(s, SubnetIndirectInput) else [s._name, o])
                       for i, (s, o) in n._inputs.items()},
            "contents": _ser_contents(n) if n._type.definition() is None or not n._locked else None}


def _ser_contents(n):
    return {"nodes": [_ser_node(k) for k in n.kids],
            "boxes": [{"name": b._name, "comment": b._comment, "color": list(b._color.rgb()), "pos": list(b._pos),
                       "size": list(b._size), "nodes": [x._name for x in b._nodes]} for b in n.boxes],
            "notes": [{"name": s._name, "text": s._text, "pos": list(s._pos), "size": list(s._size),
                       "color": list(s._color.rgb())} for s in n.notes]}


def _deser_contents(parent, data):
    if not data:
        return
    made = {}
    for d in data["nodes"]:
        k = Node(parent, d["type"], d["name"])
        k._pos, k._color, k._comment, k._flags = Vector2(d["pos"]), Color(d["color"]), d["comment"], dict(d["flags"])
        for name, (v, e, l) in d["parms"].items():
            p = k.parm(name)
            if p is None:
                continue
            p.value, p.expr = v, e
            p.lang = exprLanguage.Python if l and "Python" in l else (exprLanguage.Hscript if e else None)
        if d.get("contents") and k._type.definition() is None:
            _deser_contents(k, d["contents"])
        parent.kids.append(k)
        made[d["name"]] = (k, d)
    for k, d in made.values():
        for i, (src, o) in d["inputs"].items():
            k._inputs[int(i)] = (SubnetIndirectInput(parent, o), 0) if src == "<in>" else (made[src][0], o)
    for b in data["boxes"]:
        x = _Box(parent, b["name"])
        x._comment, x._color, x._pos, x._size = b["comment"], Color(b["color"]), Vector2(b["pos"]), Vector2(b["size"])
        x._nodes = [made[n][0] for n in b["nodes"] if n in made]
        parent.boxes.append(x)
    for s in data["notes"]:
        x = _Sticky(parent, s["name"])
        x._text, x._pos, x._size, x._color = s["text"], Vector2(s["pos"]), Vector2(s["size"]), Color(s["color"])
        parent.notes.append(x)


# ------------------------------------------------------------------------------------------ HDA definitions
def _norm(p):
    return os.path.abspath(p).replace("\\", "/")


_PREFERRED = {}     # type name -> HDADefinition used for new instances
_LIBS = {}          # library path -> {type name: HDADefinition}


class _Section:
    def __init__(self, text): self._t = text
    def contents(self): return self._t


class HDADefinition:
    def __init__(self, type_name, lib, description, min_in=0, max_in=1):
        self._type, self._lib, self._desc, self._min, self._max = type_name, lib, description, min_in, max_in
        self._ptg, self._sections, self._contents, self._version, self._opts = ParmTemplateGroup(), {}, None, "", {}

    def nodeTypeName(self): return self._type
    def nodeTypeCategory(self): return SOP
    def description(self): return self._desc
    def version(self): return self._version
    def setVersion(self, v): self._version = v; self._write()
    def minNumInputs(self): return self._min
    def maxNumInputs(self): return self._max
    def libraryFilePath(self): return self._lib
    def parmTemplateGroup(self): return _copy_ptg(self._ptg)

    def setParmTemplateGroup(self, g):
        self._ptg = _copy_ptg(g)
        for n in _instances(self._type):
            n._refresh_parms()
        self._write()

    def sections(self):
        s = {"Contents.gz": _Section("<binary>\x00"), "DialogScript": _Section("# dialog")}
        s.update({k: _Section(v) for k, v in self._sections.items()})
        return s

    def addSection(self, name, contents): self._sections[name] = contents; self._write()

    def removeSection(self, name):
        del self._sections[name]
        self._write()

    def setExtraFileOption(self, k, v): self._opts[k] = v; self._write()
    def save(self, path=None, node=None, **k): self._write()

    def updateFromNode(self, node):
        self._contents = _ser_contents(node)
        self._write()

    def copyToHDAFile(self, file_name, new_name=None, new_menu_name=None):
        d = HDADefinition(new_name or self._type, _norm(file_name), new_menu_name or self._desc, self._min, self._max)
        d._ptg, d._sections = _copy_ptg(self._ptg), dict(self._sections)
        d._contents = json.loads(json.dumps(self._contents))
        _LIBS.setdefault(d._lib, {})[d._type] = d
        _PREFERRED.setdefault(d._type, d)
        d._write()

    def destroy(self):
        _LIBS.get(self._lib, {}).pop(self._type, None)
        if _PREFERRED.get(self._type) is self:
            del _PREFERRED[self._type]
        self._write()

    def _to_dict(self):
        return {"type": self._type, "desc": self._desc, "min": self._min, "max": self._max, "version": self._version,
                "ptg": self._ptg.to_list(), "sections": self._sections, "contents": self._contents}

    def _write(self):
        _write_lib(self._lib)


def _write_lib(path):
    defs = _LIBS.get(path, {})
    if os.path.isdir(path):                           # expanded library: one folder per type
        with open(os.path.join(path, "houdini.hdalibrary"), "w") as f:
            f.write("mock expanded library\n")
        for name in os.listdir(path):
            if name.endswith(".type.json") and name[:-10] not in {t.replace(":", "_") for t in defs}:
                os.remove(os.path.join(path, name))
        for t, d in defs.items():
            with open(os.path.join(path, t.replace(":", "_") + ".type.json"), "w") as f:
                json.dump(d._to_dict(), f, indent=1, sort_keys=True)
    else:
        os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
        with open(path, "w") as f:
            json.dump({t: d._to_dict() for t, d in defs.items()}, f, indent=1, sort_keys=True)


def _read_lib(path):
    if os.path.isdir(path):
        datas = []
        for name in sorted(os.listdir(path)):
            if name.endswith(".type.json"):
                with open(os.path.join(path, name)) as f:
                    datas.append(json.load(f))
    else:
        with open(path) as f:
            datas = list(json.load(f).values())
    out = {}
    for x in datas:
        d = HDADefinition(x["type"], path, x["desc"], x["min"], x["max"])
        d._ptg, d._sections, d._contents, d._version = ParmTemplateGroup.from_list(x["ptg"]), x["sections"], \
            x["contents"], x["version"]
        out[d._type] = d
    return out


def _register(d):
    _LIBS.setdefault(d._lib, {})[d._type] = d
    _PREFERRED[d._type] = d


def _instances(type_name):
    return [n for n in ROOT.allSubChildren() if n._type.name() == type_name]


def _install(path, change_oplibraries_file=True, force_use_assets=False, **k):
    path = _norm(path)
    defs = _read_lib(path)
    _LIBS[path] = defs
    for t, d in defs.items():
        if force_use_assets or t not in _PREFERRED:
            _PREFERRED[t] = d


def _uninstall(path):
    path = _norm(path)
    for t, d in _LIBS.pop(path, {}).items():
        if _PREFERRED.get(t) is d:
            del _PREFERRED[t]
            for other in _LIBS.values():
                if t in other:
                    _PREFERRED[t] = other[t]


def _definitions_in(path):
    path = _norm(path)
    if path not in _LIBS:
        _LIBS[path] = _read_lib(path)
    return list(_LIBS[path].values())


hda = types.SimpleNamespace(installFile=_install, uninstallFile=_uninstall, definitionsInFile=_definitions_in,
                            loadedFiles=lambda: list(_LIBS), reloadFile=lambda p: _install(p))


# ------------------------------------------------------------------------------------------ scene / hip
ROOT = Node(None, "root", "")
for _n, _c in (("obj", OBJ), ("out", DRIVER), ("stage", SOP), ("img", SOP), ("mat", SOP)):
    ROOT.kids.append(Node(ROOT, _n, _n, _c))


def node(path):
    return ROOT.node(path.lstrip("/"))


def nodeType(category, name):
    return _Type(name, category)


_HIP = {"path": "/mock/untitled.hip"}


def _hip_save(file_name=None, save_to_recent_files=True, **k):
    p = file_name or _HIP["path"]
    os.makedirs(os.path.dirname(p) or ".", exist_ok=True)
    with open(p, "w") as f:
        json.dump({"obj": _ser_contents(node("/obj")), "out": [k._name for k in node("/out").kids]}, f,
                  indent=1, sort_keys=True)
    _HIP["path"] = p


def _hip_load(p, suppress_save_prompt=True, ignore_load_warnings=True):
    _HIP["path"] = _norm(p)                 # the scene stays the one in memory (structure test only)


def _hip_clear(suppress_save_prompt=True):
    for root in ("/obj", "/out"):
        node(root).kids.clear()
        node(root).boxes.clear()


hipFile = types.SimpleNamespace(save=_hip_save, load=_hip_load, clear=_hip_clear, path=lambda: _HIP["path"])


def applicationVersionString():
    return "mock"


def getenv(name, default=None):
    return os.environ.get(name, default)
