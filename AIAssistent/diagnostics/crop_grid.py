"""Crop a region of a concept sheet, upscale it and draw a source-pixel grid (for manual measuring).

  hython crop_grid.py <refs dir> <out dir> [name ...]
"""
import os
import sys

from PIL import Image, ImageDraw, ImageFont

# name: (file, {view: (x0, y0, x1, y1, scale)})
SHEETS = {
    "tavern": ("ConceptArt_04_Tarven_V1.png", {"front": (740, 85, 1060, 265, 4), "top": (1120, 90, 1510, 360, 3)}),
    "food": ("ConceptArt_04_FoodShop_V1.png", {"front": (690, 90, 990, 290, 4), "top": (1040, 95, 1430, 375, 3)}),
    "general": ("ConceptArt_04_GeneralStore_V1.png", {"front": (760, 90, 1070, 250, 4), "top": (1120, 95, 1510, 360, 3)}),
    "merchant": ("ConceptArt_04_MerchantHouse_V1.png", {"front": (790, 90, 1040, 255, 4), "top": (1150, 100, 1500, 360, 3)}),
    "guildhall": ("ConceptArt_06_CraftGuildHall_v1.png", {"front": (760, 100, 1050, 250, 4), "top": (1080, 150, 1447, 480, 3)}),
    "herbal": ("ConceptArt_04_HerbalStore_V1.png", {"front": (770, 90, 1070, 260, 4), "top": (1130, 100, 1510, 355, 3)}),
    "mixed": ("ConceptArt_04_MixedShop_V1.png", {"front": (770, 90, 1060, 260, 4), "top": (1140, 100, 1500, 365, 3)}),
    "weapon": ("ConceptArt_04_WeaponGuild_V1.png", {"front": (760, 85, 1080, 262, 4), "top": (1130, 100, 1510, 355, 3)}),
    "house_b": ("ConceptArt_05_NormalHouse_02_V1.png", {"front": (700, 395, 1085, 745, 3), "top": (725, 50, 1085, 350, 3)}),
    "house_c": ("ConceptArt_05_NormalHouse_V1.png", {"front": (705, 395, 1105, 740, 3), "top": (695, 45, 1070, 345, 3)}),
    "artisan": ("ConceptArt_06_ArtisanHouse_v1.png", {"front": (740, 115, 1060, 295, 4), "top": (1070, 140, 1440, 485, 3)}),
    "storage": ("ConceptArt_06_MarterialStorageBuilding_v1.png", {"front": (735, 110, 1050, 275, 4), "top": (1070, 140, 1440, 500, 3)}),
    "toolmaker": ("ConceptArt_06_ToolmakerWorkshop_v1.png", {"front": (760, 110, 1060, 270, 4), "top": (1080, 140, 1440, 460, 3)}),
    "forge": ("ConceptArt_07_Forgehouse_V1.png", {"front": (715, 40, 925, 240, 4), "top": (695, 505, 960, 720, 4)}),
}


def crop(img, box, scale, step=10):
    x0, y0, x1, y1 = box
    c = img.crop((x0, y0, x1, y1)).resize(((x1 - x0) * scale, (y1 - y0) * scale), Image.LANCZOS).convert("RGB")
    m = 26
    out = Image.new("RGB", (c.width + m, c.height + m), (255, 255, 255))
    out.paste(c, (m, m))
    d = ImageDraw.Draw(out, "RGBA")
    try:
        font = ImageFont.truetype("arial.ttf", 11)
    except Exception:
        font = ImageFont.load_default()
    for x in range((x0 // step + 1) * step, x1, step):
        px = m + (x - x0) * scale
        major = x % 50 == 0
        d.line([(px, m), (px, out.height)], fill=(255, 0, 255, 150 if major else 55), width=1)
        if x % 20 == 0:
            d.text((px - 9, 2 if major else 12), str(x), fill=(0, 0, 0, 255), font=font)
    for y in range((y0 // step + 1) * step, y1, step):
        py = m + (y - y0) * scale
        major = y % 50 == 0
        d.line([(m, py), (out.width, py)], fill=(0, 160, 255, 150 if major else 55), width=1)
        if y % 20 == 0:
            d.text((1, py - 6), str(y), fill=(0, 0, 0, 255), font=font)
    return out


def main():
    refs, outd = sys.argv[1], sys.argv[2]
    names = sys.argv[3:] or list(SHEETS)
    os.makedirs(outd, exist_ok=True)
    for n in names:
        f, views = SHEETS[n]
        img = Image.open(os.path.join(refs, f))
        print(n, img.size)
        for v, (x0, y0, x1, y1, s) in views.items():
            crop(img, (x0, y0, x1, y1), s).save(os.path.join(outd, "%s_%s.png" % (n, v)))


main()
