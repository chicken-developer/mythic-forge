"""hython bevel_parms.py: list the PolyBevel 3.0 parameters (names, labels, defaults, menus)."""
import hou

n = hou.node("/obj").createNode("geo", "t").createNode("polybevel::3.0", "b")
for p in n.parms():
    t = p.parmTemplate()
    menu = ""
    if isinstance(t, hou.MenuParmTemplate):
        menu = " menu=" + "|".join("%s(%s)" % (a, b) for a, b in zip(t.menuItems(), t.menuLabels()))
    print("%-22s %-34s %r%s" % (p.name(), t.label(), p.eval(), menu))
