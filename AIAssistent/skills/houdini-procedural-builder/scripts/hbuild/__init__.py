"""hbuild - tooling to inspect, edit in place, render, validate and QA Houdini HDA / hip files.

The HDA and hip files of the project are the source of truth. hbuild reads them (inspect, snapshot),
changes them one surgical operation at a time (edit: ops files, backup, snapshot before / after,
changelog) and checks them (validate, render, regress on copies). It never regenerates a network that
already exists; the generator packages only bootstrap a new generator HDA once.

Layout of the package
    config.py        project root and the folders for backups, snapshots, ops files, changelogs (hbuild.json)
    netinspect.py    read a network: nodes, wires, non-default parms + expressions, code, HDA interface + sections
    snapshot.py      stable sorted text of a network, and diffs of two snapshots
    ops.py           the edit operations (set_parm, set_snippet, create_node, add_hda_parm, set_section ...)
    session.py       the edit pipeline: open hip / temp copy of an HDA library, apply, cook, back up, save, record
    library.py       HDA libraries on disk (single file or expanded folder), numbered backups, changelog files
    guard.py         find Houdini GUI sessions that have a hip open (one writer at a time)
    vexsync.py       shared VEX helpers kept between marker lines in every wrangle
    conventions.py   naming, colours, grid spacing (the house style every network follows)
    parms.py         ParmSpec -> hou.ParmTemplate (bootstrap interface, add_hda_parm)
    presets.py       load / apply / save / validate presets (also embedded in the HDA PythonModule)
    scene.py         asset scene: HDA instance, verification cameras, one OpenGL ROP for all views
    netdump.py       dump a network to JSON (for the network diagram)
    validate.py      structural lint + cook check of a network
    net.py, hda.py   NetBuilder / make_hda: used only by the bootstrap generators
    generators/      bootstrap-only packages (building, ...): build(), PARMS, MODULES

All modules import `hou` lazily so the package can be dry-run with tests/mock_hou.py.
"""
VERSION = "0.2.0"
