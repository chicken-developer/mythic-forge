"""Capture-session hook (only active when HB_CAPTURE_JOB is set; added to HOUDINI_PATH by
tools/hgui/capture_batch.py for its own child Houdini processes, never for the artist's session).

Runs once after the GUI is ready: viewport captures of the hip given on the command line, then quits.
"""
import os

_job = os.environ.pop("HB_CAPTURE_JOB", "")      # pop: a later hip load in this session must not re-trigger
if _job:
    import hou

    def _run():
        import json, sys, traceback
        job = json.loads(open(_job, encoding="utf-8").read())
        sys.path.insert(0, job["hgui"])                 # tools/hgui (capture.py)
        sys.path.insert(0, os.path.dirname(job["hgui"]))    # tools (hbuild.polite)
        try:
            from hbuild import polite
            polite.apply()                              # HB_CPU_SHARE: fewer threads, below-normal priority
        except Exception:
            pass
        status = {"asset": job["asset"]}
        try:
            import capture
            if job.get("mode") == "fort":                   # a piece of the fortification hip (fort_capture.py)
                import fort_capture
                fn = fort_capture.capture
                kw = {k: job[k] for k in ("views", "shots", "parms", "wire", "res", "network") if k in job}
            elif job.get("mode") == "shots":                # close-ups: cameras given by the job (capture_shots)
                fn = capture.capture_shots
                kw = {k: job[k] for k in ("shots", "parms", "output", "texture", "wire") if k in job}
            else:
                fn = capture.capture_gameready if job.get("mode") == "gameready" else capture.capture_asset
                kw = {"views": tuple(job["views"])} if job.get("views") and job.get("mode") != "gameready" else {}
            status["report"] = fn(job["hip"], job["asset"], job["out"], hda=job.get("hda"), **kw)
            status["ok"] = True
        except Exception:
            status["ok"] = False
            status["error"] = traceback.format_exc()
        with open(job["status"], "w", encoding="utf-8") as f:
            json.dump(status, f, indent=1)
        # hard exit: hou.exit() from a deferred callback segfaults on this machine (crash dialog blocks the batch);
        # nothing needs saving in a capture session.
        os._exit(0 if status["ok"] else 3)

    if hou.isUIAvailable():
        import hdefereval
        hdefereval.executeDeferredAfterWaiting(_run, 25)    # let the viewport finish its first draws
