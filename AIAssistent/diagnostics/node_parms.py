import sys, hou
g = hou.node("/obj").createNode("geo", "t")
for t in sys.argv[1:]:
    try:
        n = g.createNode(t, "n")
    except Exception as e:
        print(t, "ERR", e); continue
    print("==", n.type().name())
    for p in n.parms():
        tt = p.parmTemplate()
        menu = ""
        if isinstance(tt, hou.MenuParmTemplate):
            menu = " menu=" + "|".join(tt.menuItems())
        print("  %-22s %-36s %r%s" % (p.name(), tt.label(), p.eval(), menu))
    n.destroy()
