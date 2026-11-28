"""Where things live in the repository (layout of 2026-11-24), resolved from this file.

    <repo>/Assets        the 3D workspace: hip, hda, presets, renders, sculpt, substance (what an artist opens).
                         It is the <project_root> every tool takes as its first argument.
    <repo>/AIAssistent   tools (this package), docs, specs, skills, memory: what the assistant writes and reads.
    <repo>/TDGAssets     the Unreal review project (TDKProps.uproject); before 2026-11-24 it was the folder
                         _render inside Assets.

Tools take the project root explicitly and never guess it from the working directory. What is NOT under the
project root comes from here.
"""
import os

AI_ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
REPO = os.path.dirname(AI_ROOT)


# Layout of the 3D workspace since 2026-11-26: one folder per software under <repo>/Assets.
#   Assets/Houdini            hip, hda, presets, renders, temp, SampleHips, houdini_env.json. THIS is the
#                             <project_root> of the hbuild tools (hb.py, qa_report.py, master_hip.py ...)
#   Assets/ZBrush             tile sculpts (was Assets/sculpt)
#   Assets/SubstanceDesigner  .sbs / .sbsar (was Assets/substance)
#   Assets/Blender            results of the Blender pipeline (was Assets/blenders)
#   Assets/img_refs           concept sheets and mood boards (no software: stays where it was)
ASSETS = os.path.join(REPO, "Assets")
HOUDINI, ZBRUSH, SUBSTANCE, BLENDER, REFS = "Houdini", "ZBrush", "SubstanceDesigner", "Blender", "img_refs"


def houdini_root():
    """<repo>/Assets/Houdini: the project root the hbuild tools take as their first argument."""
    return os.path.join(ASSETS, HOUDINI)


def workspace(project_root):
    """The 3D workspace a Houdini project root belongs to (its parent: <repo>/Assets)."""
    return os.path.dirname(os.path.abspath(project_root))


def sculpt_dir(project_root):
    """Tile sculpts: <workspace>/ZBrush."""
    return os.path.join(workspace(project_root), ZBRUSH)


def substance_dir(project_root):
    """Substance Designer graphs and archives: <workspace>/SubstanceDesigner."""
    return os.path.join(workspace(project_root), SUBSTANCE)


def blender_dir():
    """Results and scratch of the Blender pipeline: <repo>/Assets/Blender."""
    return os.path.join(ASSETS, BLENDER)


def refs_dir(project_root):
    """Concept sheets and mood boards: <workspace>/img_refs."""
    return os.path.join(workspace(project_root), REFS)


def docs_dir():
    """AIAssistent/docs: reports the tools write for the assistant (mesh_qa.json, ...)."""
    return os.path.join(AI_ROOT, "docs")


def unreal_project():
    """The Unreal review project directory. HB_UNREAL_PROJECT overrides it."""
    return os.environ.get("HB_UNREAL_PROJECT") or os.path.join(REPO, "TDGAssets")
