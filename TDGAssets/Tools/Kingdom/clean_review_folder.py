"""Remove what a test run left in the review project (Saved, Intermediate, DerivedDataCache) and zip it again."""
import json
import shutil
from pathlib import Path

HERE = Path(__file__).resolve().parent
P = HERE.parents[1]
DEST = P.parent / "Assets" / "_review" / "KingdomReview"
removed = []
for n in ("Saved", "Intermediate", "DerivedDataCache", "Binaries", ".vs"):
    if (DEST / n).exists():
        shutil.rmtree(DEST / n)
        removed.append(n)
z = DEST.parent / "KingdomReview.zip"
if z.exists():
    z.unlink()
shutil.make_archive(str(DEST.parent / "KingdomReview"), "zip", root_dir=str(DEST.parent), base_dir="KingdomReview")
top = sorted(p.name for p in DEST.iterdir())
files = sum(1 for p in DEST.rglob("*") if p.is_file())
(P / "RenderTests/Kingdom/review_clean.json").write_text(json.dumps(
    {"removed": removed, "top_level": top, "files": files, "zip_mb": round(z.stat().st_size / 1e6, 1)}, indent=1), encoding="utf-8")
