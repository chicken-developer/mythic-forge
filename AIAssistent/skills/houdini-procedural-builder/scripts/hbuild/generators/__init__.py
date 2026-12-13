"""Generators - BOOTSTRAP ONLY. Each sub-package exposes TYPE_NAME, LABEL, PARMS (ParmSpec list) and
build(hda_path, presets), used once to create a generator HDA (`hb.py generator`, `hb.py selftest`).
After that the .hda file is the source of truth and is changed in place with `hb.py edit`; PARMS stays
useful to validate presets, but where it disagrees with the HDA interface, the HDA wins."""
