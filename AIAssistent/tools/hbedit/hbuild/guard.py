"""One writer at a time: find Houdini GUI sessions that may have a file open (best effort).

A GUI session that has a hip open overwrites any hython edit at its next save, so `edit`, `asset`
and `preset-pull`-free writers refuse a hip whose name shows in a running Houdini window title
(override: --ignore-gui, only after the user saved and closed it, or confirmed it is another file).
For HDA libraries the check can only warn: any running GUI may have the library installed.
"""
import csv
import io
import os
import subprocess

GUI_EXES = ("houdini", "houdinifx", "houdinicore", "happrentice", "hindie", "hescape", "houdini-bin")


_CACHE = []


def sessions():
    """[(pid, exe, title_or_cmdline)] of running Houdini GUI processes. [] if it cannot be determined.
    Read once per process. HB_NO_GUI_CHECK=1 skips it (tests)."""
    if os.environ.get("HB_NO_GUI_CHECK") == "1":
        return []
    if _CACHE:
        return _CACHE[0]
    out = []
    _CACHE.append(out)
    try:
        if os.name == "nt":
            # plain tasklist is fast; window titles (slow to list for every process) only for Houdini pids
            txt = subprocess.run(["tasklist", "/fo", "csv", "/nh"], capture_output=True, text=True, timeout=20,
                                 errors="replace").stdout
            pids = {}
            for row in csv.reader(io.StringIO(txt)):
                if len(row) >= 2 and row[0].lower().endswith(".exe") and row[0].lower()[:-4] in GUI_EXES:
                    pids[row[1]] = row[0]
            if pids:
                ps = ("Get-Process -Id %s | ForEach-Object { \"$($_.Id)`t$($_.MainWindowTitle)\" }"
                      % ",".join(pids))
                t = subprocess.run(["powershell", "-NoProfile", "-Command", ps], capture_output=True, text=True,
                                   timeout=30, errors="replace").stdout
                titles = dict(ln.split("\t", 1) for ln in t.splitlines() if "\t" in ln)
                for pid, exe in pids.items():
                    out.append((pid, exe, titles.get(pid, "")))
        else:
            txt = subprocess.run(["ps", "-eo", "pid=,args="], capture_output=True, text=True, timeout=15).stdout
            for ln in txt.splitlines():
                parts = ln.strip().split(None, 1)
                if len(parts) == 2:
                    exe = os.path.basename(parts[1].split()[0]).lower()
                    if exe in GUI_EXES:
                        out.append((parts[0], exe, parts[1]))
    except Exception:
        return []
    return out


def hip_open_in_gui(hip):
    """Sessions whose window title / command line names this hip."""
    full = os.path.abspath(hip).replace("\\", "/").lower()
    base = os.path.basename(full)
    hits = []
    for pid, exe, title in sessions():
        t = title.replace("\\", "/").lower()
        if full in t or base in t:
            hits.append({"pid": pid, "exe": exe, "title": title})
    return hits
