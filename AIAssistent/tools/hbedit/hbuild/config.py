"""Project configuration: where backups, snapshots, ops files and changelogs go.

Defaults follow the skill (paths relative to the project root):

    backup_dir      hda/_backup              HDA library backups  (<lib>_v###.hda, a folder for expanded libraries)
    hip_backup_dir  null                     null = next to the hip (<name>_v###.hip); or a folder
    snapshots_dir   snapshots                snapshots/<asset>/<stamp>_before.txt / _after.txt / .diff
    edits_dir       edits                    ops files (edits/<stamp>_<asset>.json) and relative snippet files
    changelog_dir   docs/changelog           docs/changelog/<asset>.md, one line per change
    presets_dir     presets                  preset-pull writes presets/<name>.json here
    regress_dir     renders/_regress         regress works on copies of the hips in <regress_dir>/<stamp>/
    hip_dirs        ["hip"]                  scanned to report which hips use an HDA that is edited
    otl_paths       []                       extra HDA libraries (files or folders) installed before an edit
    vex_helpers     null                     helper file for vex-sync (default: the building generator's _helpers.vfl)

Override them in `<project>/hbuild.json` (any subset of the keys), with `--config <file>`, or per command
with the flags `--backup-dir --hip-backup-dir --snapshots-dir --edits-dir --changelog-dir`.
A project that keeps notes out of its asset folders points these at another tree, e.g.
`{"snapshots_dir": "../notes/snapshots", "changelog_dir": "../notes/changelog"}`.

The project root is `--project` if given, else the nearest folder above the target file (or the current
folder) that holds `hbuild.json`, `houdini_env.json` or `tools/hb.py`, else the current folder.
"""
import json
import os

CONFIG_NAME = "hbuild.json"
MARKERS = (CONFIG_NAME, "houdini_env.json", os.path.join("tools", "hb.py"))

DEFAULTS = {
    "backup_dir": "hda/_backup",
    "hip_backup_dir": None,
    "snapshots_dir": "snapshots",
    "edits_dir": "edits",
    "changelog_dir": "docs/changelog",
    "presets_dir": "presets",
    "regress_dir": "renders/_regress",
    "hip_dirs": ["hip"],
    "otl_paths": [],
    "vex_helpers": None,
}

FLAG_KEYS = ("backup_dir", "hip_backup_dir", "snapshots_dir", "edits_dir", "changelog_dir", "presets_dir")


def norm(p):
    return os.path.abspath(p).replace("\\", "/")


def find_root(start=None):
    d = norm(start or os.getcwd())
    if os.path.isfile(d) or not os.path.isdir(d):
        d = os.path.dirname(d)
    probe = d
    while True:
        if any(os.path.exists(os.path.join(probe, m)) for m in MARKERS):
            return probe
        up = os.path.dirname(probe)
        if up == probe:
            return norm(os.getcwd())
        probe = up


class Config(dict):
    """dict of settings plus `root`; path() resolves a key against the root."""

    def __init__(self, root, values):
        super().__init__(values)
        self.root = norm(root)

    def path(self, key, *more):
        v = self.get(key)
        if v is None:
            return None
        p = v if os.path.isabs(v) else os.path.join(self.root, v)
        return norm(os.path.join(p, *more)) if more else norm(p)

    def resolve(self, p):
        """A path from an ops file or the CLI: absolute, else relative to the project root."""
        if p is None:
            return None
        return norm(p if os.path.isabs(p) else os.path.join(self.root, p))


def load(project=None, target=None, config_file=None, overrides=None):
    root = norm(project) if project else find_root(target)
    values = dict(DEFAULTS)
    cfg_path = config_file or os.path.join(root, CONFIG_NAME)
    if os.path.exists(cfg_path):
        with open(cfg_path, "r", encoding="utf-8") as f:
            data = json.load(f)
        unknown = sorted(set(data) - set(DEFAULTS) - {"_doc"})
        if unknown:
            raise ValueError("unknown keys in %s: %s (known: %s)" % (cfg_path, unknown, sorted(DEFAULTS)))
        values.update({k: v for k, v in data.items() if k != "_doc"})
    for k, v in (overrides or {}).items():
        if v is not None:
            values[k] = v
    c = Config(root, values)
    c.config_file = norm(cfg_path) if os.path.exists(cfg_path) else None
    return c


def add_flags(parser):
    """CLI flags shared by every command that writes backups, snapshots or changelogs."""
    parser.add_argument("--project", help="project root (default: found from the target file)")
    parser.add_argument("--config", help="config file (default: <project>/hbuild.json)")
    for k in FLAG_KEYS:
        parser.add_argument("--" + k.replace("_", "-"), dest=k, default=None)


def from_args(a, target=None):
    return load(getattr(a, "project", None), target, getattr(a, "config", None),
                {k: getattr(a, k, None) for k in FLAG_KEYS})
