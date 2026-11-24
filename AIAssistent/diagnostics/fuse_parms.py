import hou
n = hou.node("/obj").createNode("geo", "t").createNode("fuse::2.0", "f")
for p in n.parms():
    t = p.parmTemplate()
    print("%-22s %-40s %r" % (p.name(), t.label(), p.eval()))
