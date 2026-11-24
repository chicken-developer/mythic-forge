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


def docs_dir():
    """AIAssistent/docs: reports the tools write for the assistant (mesh_qa.json, ...)."""
    return os.path.join(AI_ROOT, "docs")


def unreal_project():
    """The Unreal review project directory. HB_UNREAL_PROJECT overrides it."""
    return os.environ.get("HB_UNREAL_PROJECT") or os.path.join(REPO, "TDGAssets")
