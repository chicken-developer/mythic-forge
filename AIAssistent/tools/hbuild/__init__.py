"""hbuild - helpers of the building tools. The buildings themselves are ONE Houdini scene, the master hip
(master.py opens it and chooses a building); nothing here builds its network: it is plain nodes, edited in Houdini
and saved with the hip (no HDA since 2026-11-28, no Python / VEX generator source since 2026-11-26).

    master.py        the master hip: file, node paths, load(root, building), names(root)
    scene.py         verification cameras fitted to the cooked building (captures)
    meshqa.py        mesh QA counters of the generator's QA output
    topoqa.py        topology counters for any SOP (vex_topo/)
    netdump.py       dump any network to JSON (for the network diagram)
    inspect_hip.py   read-only deep dump of a hip
    validate.py      structural lint + cook check of a network
    apicheck.py      checks of the hou API assumptions on this Houdini
    polite.py        thread share / memory cap of a Houdini process
    paths.py         where the workspace, the docs and the Unreal project are
"""
VERSION = "0.3.0"  # 0.3: master hip (plain nodes), no HDA
GAMEREADY_VERSION = "1.0"  # houdini-gameready-building layer: meshqa.py and the QA nodes inside the master hip
