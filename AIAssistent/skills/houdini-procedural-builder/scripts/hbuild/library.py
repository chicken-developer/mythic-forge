"""Files on disk: HDA libraries (single file or expanded folder), numbered backups, changelog, hip scan.

Expanded (directory) libraries are what `hotl -t <folder> <file>` writes: a folder `x.hda/` holding
`houdini.hdalibrary`, `INDEX__SECTION`, `Sections.list` and one folder per type with `Contents.dir/`.
Houdini 22.0.368 installs such a folder like a file, and `HDADefinition.updateFromNode`, `addSection`,
`setParmTemplateGroup` and `copyToHDAFile` write straight into it and keep it expanded. Those calls write
to disk at once, so an edit works on a temporary copy and only replaces the real library on success.
"""
import os
import re
import shutil
import tempfile
import time


def norm(p):
    return os.path.abspath(p).replace("\\", "/")


def is_expanded(path):
    return os.path.isdir(path)


def copy_library(src, dst):
    if is_expanded(src):
        shutil.copytree(src, dst)
    else:
        shutil.copy2(src, dst)


def remove(path):
    if os.path.isdir(path):
        shutil.rmtree(path)
    elif os.path.exists(path):
        os.remove(path)


def _next_version(folder, stem, ext):
    rx = re.compile(r"^%s_v(\d+)%s$" % (re.escape(stem), re.escape(ext)), re.I)
    n = 0
    if os.path.isdir(folder):
        for f in os.listdir(folder):
            m = rx.match(f)
            if m:
                n = max(n, int(m.group(1)))
    return n + 1


def backup(path, folder):
    """Copy `path` (file or expanded folder) to <folder>/<stem>_v###<ext>. Returns the backup path."""
    os.makedirs(folder, exist_ok=True)
    base = os.path.basename(path.rstrip("/\\"))
    stem, ext = os.path.splitext(base)
    dst = os.path.join(folder, "%s_v%03d%s" % (stem, _next_version(folder, stem, ext), ext))
    copy_library(path, dst)
    return norm(dst)


def replace(src, dst):
    """Put the edited library `src` in place of `dst`, keeping dst's form (file or folder)."""
    if is_expanded(src):
        parent = os.path.dirname(norm(dst))
        stage = tempfile.mkdtemp(prefix=".hb_new_", dir=parent)
        new = os.path.join(stage, os.path.basename(dst))
        shutil.copytree(src, new)
        old = None
        if os.path.exists(dst):
            old = os.path.join(stage, "old")
            os.rename(dst, old)
        os.rename(new, dst)
        shutil.rmtree(stage, ignore_errors=True)
    else:
        tmp = dst + ".hb_new"
        shutil.copy2(src, tmp)
        os.replace(tmp, dst)


def temp_copy(lib):
    """Copy a library to a hidden sibling of it (`.hb_edit_<pid>_<name>` in the same folder). Returns the copy.
    Beside the original, not in the system temp folder: an HDA that finds its project data from where it is
    installed (e.g. `<lib folder>/../../data`) must cook the same in the copy, or every edit reports new cook
    errors. remove_temp() deletes it."""
    lib = norm(lib)
    t = os.path.join(os.path.dirname(lib), ".hb_edit_%d_%s" % (os.getpid(), os.path.basename(lib)))
    remove_temp(t)
    copy_library(lib, t)
    return norm(t)


def prune_expanded(lib):
    """An expanded library keeps a folder per definition. When a definition leaves the library (a new version that
    replaces the old one), Houdini 22 drops it from Sections.list but leaves its folder with a few metadata files.
    Remove the top-level folders that Sections.list no longer names. Returns the removed names."""
    lib = norm(lib)
    listing = os.path.join(lib, "Sections.list")
    if not is_expanded(lib) or not os.path.exists(listing):
        return []
    listed = set()
    for line in open(listing, encoding="utf-8", errors="replace"):
        name = line.split("	")[0].strip().strip('"')
        if name:
            listed.add(name)
    removed = []
    for name in sorted(os.listdir(lib)):
        p = os.path.join(lib, name)
        if os.path.isdir(p) and name not in listed:
            shutil.rmtree(p, ignore_errors=True)
            removed.append(name)
    return removed


def remove_temp(t):
    """Delete a copy made by temp_copy (a file or an expanded folder), and the automatic backups Houdini wrote of
    it while it was saved (`<folder>/backup/<copy name>_bak<N>.hda`): they are backups of a throwaway copy."""
    if t and os.path.isdir(t):
        shutil.rmtree(t, ignore_errors=True)
    elif t and os.path.exists(t):
        os.remove(t)
    if not t:
        return
    folder, name = os.path.split(norm(t))
    stem = name[:-4] if name.endswith(".hda") else name
    auto = os.path.join(folder, "backup")
    if os.path.isdir(auto):
        for f in os.listdir(auto):
            if f.startswith(stem + "_bak"):
                p = os.path.join(auto, f)
                shutil.rmtree(p, ignore_errors=True) if os.path.isdir(p) else os.remove(p)
        if not os.listdir(auto):
            os.rmdir(auto)


def hips_using(type_name, hip_dirs, exclude=()):
    """Hip files under hip_dirs whose bytes mention the type name (best effort: .hip files are text-like;
    .hiplc / .hipnc may be compressed and are reported as 'unknown')."""
    found, unknown = [], []
    needle = type_name.encode("utf-8")
    ex = {norm(e) for e in exclude}
    for d in hip_dirs:
        if not d or not os.path.isdir(d):
            continue
        for r, _dirs, files in os.walk(d):
            if "_backup" in r.replace("\\", "/").split("/") or "backup" in os.path.basename(r):
                continue
            for f in files:
                if not re.search(r"\.hip(lc|nc)?$", f, re.I) or re.search(r"_v\d+\.hip", f):
                    continue
                p = norm(os.path.join(r, f))
                if p in ex:
                    continue
                try:
                    with open(p, "rb") as fh:
                        data = fh.read()
                except OSError:
                    continue
                if needle in data:
                    found.append(p)
                elif not f.lower().endswith(".hip"):
                    unknown.append(p)
    return found, unknown


CHANGELOG_HEAD = ("# Changelog: {asset}\n\n"
                  "One line per change: date | target | old -> new | why | ops file. Written by hb.py; "
                  "the snapshots before / after are in the snapshots folder.\n\n")


def append_changelog(path, asset, lines):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    new = not os.path.exists(path)
    with open(path, "a", encoding="utf-8", newline="\n") as f:
        if new:
            f.write(CHANGELOG_HEAD.format(asset=asset))
        for ln in lines:
            f.write(ln.rstrip("\n") + "\n")


def stamp():
    return time.strftime("%Y%m%d_%H%M%S")
