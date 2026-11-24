"""Keep heavy Houdini jobs from taking the workstation down.

On 2026-11-19 a hython process of this project grew to 171 GB of virtual memory on a 64 GB machine (Windows
event 2004, Resource-Exhaustion-Detector); the other programs crashed and the machine rebooted (Kernel-Power 41),
three times. Tools call polite.apply() first thing:

  HB_MEM_GB     (default 24)  hard cap on the committed memory of this process (Windows job object). A node that
                              runs away then fails inside Houdini ("out of memory") instead of starving the machine.
                              0 = no cap.
  HB_CPU_SHARE  (e.g. 0.7)    priority Below Normal and Houdini's thread count = share x logical cores
                              (hou.setMaxThreads; HOUDINI_MAXTHREADS is set too, for processes started from here).
                              Unset = all threads, normal priority.
"""
import os


def threads(share):
    return max(1, int((os.cpu_count() or 1) * share))


def limit_memory(gb):
    """Cap this process's committed memory at `gb` GiB. Returns True when the cap is in place."""
    try:
        import ctypes
        from ctypes import wintypes
        k = ctypes.WinDLL("kernel32", use_last_error=True)

        class IoCounters(ctypes.Structure):
            _fields_ = [(n, ctypes.c_ulonglong) for n in ("rop", "wop", "oop", "rtc", "wtc", "otc")]

        class Basic(ctypes.Structure):
            _fields_ = [("PerProcessUserTimeLimit", ctypes.c_longlong), ("PerJobUserTimeLimit", ctypes.c_longlong),
                        ("LimitFlags", wintypes.DWORD), ("MinimumWorkingSetSize", ctypes.c_size_t),
                        ("MaximumWorkingSetSize", ctypes.c_size_t), ("ActiveProcessLimit", wintypes.DWORD),
                        ("Affinity", ctypes.c_size_t), ("PriorityClass", wintypes.DWORD),
                        ("SchedulingClass", wintypes.DWORD)]

        class Extended(ctypes.Structure):
            _fields_ = [("BasicLimitInformation", Basic), ("IoInfo", IoCounters),
                        ("ProcessMemoryLimit", ctypes.c_size_t), ("JobMemoryLimit", ctypes.c_size_t),
                        ("PeakProcessMemoryUsed", ctypes.c_size_t), ("PeakJobMemoryUsed", ctypes.c_size_t)]

        k.CreateJobObjectW.restype = wintypes.HANDLE
        k.CreateJobObjectW.argtypes = [ctypes.c_void_p, wintypes.LPCWSTR]
        k.SetInformationJobObject.argtypes = [wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p, wintypes.DWORD]
        k.GetCurrentProcess.restype = wintypes.HANDLE
        k.AssignProcessToJobObject.argtypes = [wintypes.HANDLE, wintypes.HANDLE]
        job = k.CreateJobObjectW(None, None)
        info = Extended()
        info.BasicLimitInformation.LimitFlags = 0x00000100          # JOB_OBJECT_LIMIT_PROCESS_MEMORY
        info.ProcessMemoryLimit = int(gb * 2 ** 30)
        if not k.SetInformationJobObject(job, 9, ctypes.byref(info), ctypes.sizeof(info)):   # 9 = extended limits
            return False
        return bool(k.AssignProcessToJobObject(job, k.GetCurrentProcess()))
    except Exception:
        return False


def apply():
    """Returns {"mem_gb": cap or None, "threads": n or None}."""
    res = {"mem_gb": None, "threads": None}
    try:
        gb = float(os.environ.get("HB_MEM_GB", "24"))
    except ValueError:
        gb = 24.0
    if gb > 0 and limit_memory(gb):
        res["mem_gb"] = gb
    try:
        share = float(os.environ.get("HB_CPU_SHARE", ""))
    except ValueError:
        return res
    if not 0.05 <= share < 1.0:
        return res
    n = threads(share)
    os.environ["HOUDINI_MAXTHREADS"] = str(n)
    try:
        import ctypes
        k = ctypes.windll.kernel32
        k.GetCurrentProcess.restype = ctypes.c_void_p              # 64-bit handle (the default int truncates it)
        k.SetPriorityClass.argtypes = [ctypes.c_void_p, ctypes.c_uint]
        k.SetPriorityClass(k.GetCurrentProcess(), 0x00004000)      # BELOW_NORMAL_PRIORITY_CLASS
    except Exception:
        pass
    try:
        import hou
        hou.setMaxThreads(n)
    except Exception:
        pass
    res["threads"] = n
    return res
