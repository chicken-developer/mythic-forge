# Changelog: kt_fort_kit_place

- 2026-12-15 | kt_fort_kit_place | new component L1 kt::fort_kit_place::1.0 (Python SOPs kit_meshes, kit_points): Export Mode 0 the kit previews stretched to their sockets, Export Mode 1 instance points for Houdini Engine | step 5 | two bugs found by the regress and fixed before the commit: a backslash in the code (Houdini expands it in a string parameter), and freeze() shared the cached kit so every socket moved it again (the ring had 1393 points far away) |
