# Quy chuẩn pipeline building — Kinh thành

> Phiên bản 1.0 · 04/12/2026
> Phạm vi: công trình kiến trúc và các chi tiết gắn liền với công trình trong map kinh thành.
> Prop rời (đồ đạc, đèn lồng, cây, xe…) đi theo pipeline prop riêng (Maya/ZBrush/Substance Painter). Tài liệu này chỉ quy định cách chúng gắn vào công trình.
> Các con số trong tài liệu là **giá trị đề xuất**. Chốt lại một lần cho dự án rồi ghi vào `standards.json`.

## Sửa đổi 2026-12-20: pipeline một hip (chủ dự án duyệt)

Từ 2026-12-20, mỗi loại công trình là **một hip duy nhất**: `TDGAssets/Houdini/medieval_building.hip`,
`medieval_shelter.hip` (chòi hở, từ 2026-12-27) và `fortification.hip`. Cách dùng, cấu trúc và kết quả nằm trong `<hip>_README.md` đặt cạnh từng hip. Hip không đọc
file nào bên ngoài.

**Giữ nguyên:**
- nguyên tắc mục 0, trừ những điểm đổi ở bảng dưới;
- các lớp L0–L3 theo nghĩa logic (standards → component → archetype → preset);
- hợp đồng attribute (3.1) và socket (3.2);
- quy tắc HDA mục 6, trừ 6.5;
- QA gate mục 10 (đếm trong `OUT_QA`, cổng = 0);
- version và thay đổi (mục 8);
- các anti-pattern (mục 11).

**Thay đổi:**

| Mục | Trước | Từ 2026-12-20 |
|---|---|---|
| 0.1 nguồn sự thật | file JSON riêng (`standards.json`, `kit_manifest.json`, `presets/*.json`, `layout`), logic trong `tools/hbuild/` | Tất cả nằm trong hip: preset ở section `presets.json` của HDA, standards và palette là giá trị mặc định của tham số, layout vòng thành bằng VEX, kit dựng procedural trong hip. Đến khi hip ổn định, hip được sinh bằng `AIWorkspace/houdini_build/build_*.py`; sau đó **hip là nguồn** và được sửa tay |
| 1.1, 3.3, 7 kit | Hình kit làm ở Maya/ZBrush, Houdini chỉ đặt | Kit cơ bản (cửa sổ, cửa, ngói, corbel…) là HDA hoặc SOP procedural trong hip. Kit cần sculpt riêng vẫn theo mục 7 khi chủ dự án yêu cầu |
| 2 L1 / L2 | mỗi component là một file `.hda` trong `otls/` | Mỗi component là một HDA **nhúng trong hip** (`tdg::med_*`, `tdg::fort_*`). Archetype là `tdg::medieval_building`, `tdg::fortification` |
| 2 L5 / L6 | staging `/Game/KinhThanh`, Packed Level Actor | `/Game/TestBuilding`: HDA (file `.hda` **một định nghĩa**, các module chuyển thành subnet), kit bake qua Houdini Engine (Export Mode 2), `BP_TB_<preset>` (thân + kit dạng ISM), map `TestBuilding`. Map thành phố đặt các `BP_TB_*` |
| 4 cấu trúc thư mục | `data/`, `tools/`, `houdini/otls`, `kit/` riêng | Chỉ còn `TDGAssets/Houdini/<loại>.hip` + README; script ở `AIWorkspace/houdini_build/` (bỏ khi chuyển sang sửa tay); Unreal `/Game/TestBuilding/{HDA,Kit,Materials,Textures,Baked,Buildings,Maps}` |
| 5 tên | `kt::`, `SM_KT_*`, `MI_KT_<mat_id>_<palette>`, `PLA_KT_*` | `tdg::`, `SM_Med_*` / `SM_Fort_*`, `MI_Med_<Mat>` / `MI_Fort_<Mat>` (màu riêng từng nhà là vertex color của tab Look, ngói dùng chung lấy màu mái từ custom data của instance), `BP_TB_<preset>` |
| 6.5 | nguồn sự thật là `tools/hbuild/`, sửa tay phải port ngược | Trước khi ổn định: nguồn là script build. Sau khi ổn định: nguồn là hip, sửa tay tại chỗ |

Các phần bên dưới vẫn giữ nguyên văn bản v1.0 để tham khảo. Khi một mục mâu thuẫn với bảng trên thì theo bảng trên.

---

## 0. Nguyên tắc cốt lõi

1. **Houdini quyết định *ở đâu, bao nhiêu, kích thước nào*.
   Maya/ZBrush quyết định *hình* của những thứ không mô tả được bằng tham số.
   Substance Designer/Painter quyết định *bề mặt*.**
2. **Mỗi loại dữ liệu có đúng một nguồn sự thật** (mục 0.1). Không chép số liệu sang nơi khác bằng tay.
3. **Không bao giờ sửa tay output đã cook hoặc bake.** Sửa ở nguồn (HDA, preset, kit), rồi build lại.
4. **Phụ thuộc chỉ đi một chiều:** lớp trên dùng lớp dưới, không bao giờ ngược lại (mục 2).
5. **Thay đổi phải additive.** Thay đổi làm phá vỡ hợp đồng thì tăng version, giữ bản cũ để so sánh.
6. **Đo, không nhìn bằng mắt.** Asset nào cũng phải qua QA gate (mục 10) trước khi vào main project.
7. **ID và seed ổn định.** Sửa một chỗ không được làm xáo trộn ngẫu nhiên ở chỗ khác (mục 3.6).

### 0.1 Nguồn sự thật

| Dữ liệu | Nguồn duy nhất | Ai đọc |
|---|---|---|
| Đơn vị, grid, texel density, pivot, ngưỡng QA | `data/standards/standards.json` | Houdini, script export Maya, script import Unreal |
| Bảng hàng trim sheet | `data/standards/trim_rows.json` | Houdini (`uv_trim`), graph SD |
| Danh sách module kit và biến thể | `data/kit/kit_manifest.json` | Houdini, script import Unreal, bảng theo dõi |
| Thông số từng công trình | `data/presets/<building_id>.json` | HDA công trình |
| Logic sinh hình | `tools/hbuild/` (Python + `.vfl`) → HDA | Houdini |
| Hình module làm tay | `kit/source/` (`.ma`, `.zpr`) | Artist Maya/ZBrush |
| Vật liệu tiling, trim sheet | `materials/sd/*.sbs` | SD → texture xuất ra |
| Layout kinh thành (vị trí công trình) | `data/layout/city_layout.json` (hoặc HDA layout) | Houdini, Unreal |

---

## 1. Phân vai: part nào làm ở đâu

### 1.1 Cây quyết định cho từng part

Đi từ trên xuống, gặp câu "có" đầu tiên thì dừng:

1. **Kích thước của nó phụ thuộc vào công trình** (dài theo gian, cao theo tầng, dốc theo mái), hoặc **mô tả được bằng số đo và luật**?
   → **Houdini** sinh trực tiếp.
2. **Là hình cố định, thiết kế tay, lặp lại nhiều lần** (ngói, con tiện, đầu kẻ, đoạn bờ nóc)?
   → **Module kit**: Maya làm topology/UV, ZBrush thêm chi tiết. Houdini chỉ **đặt** nó.
3. **Là điêu khắc hữu cơ** (rồng, phượng, mây, hoa văn nổi)?
   → **ZBrush** sculpt. Maya retopo/UV nếu cần bản low (không dùng Nanite).
4. **Là pattern phẳng hoặc chi tiết nhỏ hơn khoảng 4 texel** (vân gỗ, vân đá, lỗ rỗ vôi, họa tiết in)?
   → **SD**, dùng tiling, trim sheet hoặc detail normal.
5. **Là vật duy nhất, hero, cần texture riêng** (hoành phi, bia, linh vật lớn)?
   → **Maya + ZBrush + Substance Painter**. Houdini chỉ đặt vào socket.

### 1.2 Quy tắc "9-slice" cho part phải co giãn

Một part vừa có chi tiết thủ công vừa phải dài ngắn theo công trình (bờ nóc, lan can, diềm mái, bậc thềm chạm) **không được làm thành một mesh liền**. Chia nó thành:

- **Hai đầu** (kit, cố định): đầu bờ nóc, trụ đầu lan can.
- **Đoạn giữa lặp** (kit, có 2–4 biến thể): đoạn bờ nóc, nhịp con tiện.
- **Đoạn đệm** (kit, kích thước 0.5× và 0.25×): để lấp phần lẻ.
- **Houdini đếm và xếp:** đầu, các đoạn lặp, đệm, đầu. Được phép co giãn đoạn lặp tối đa **±5 %** theo trục dài. Quá mức đó thì thêm hoặc bớt một đoạn, hoặc dùng đoạn đệm.

Nhờ vậy artist sửa hình một đoạn là mọi công trình được cập nhật, mà không ai phải sửa lại kích thước.

### 1.3 Bảng phân vai theo part

| Part | Houdini làm gì | Maya / ZBrush làm gì | Bề mặt | Ghi chú |
|---|---|---|---|---|
| Nền, bậc thềm, sân | Sinh từ footprint: cao độ, số bậc, viền đá | Bậc góc hoặc bậc chạm (kit) | SD tiling đá | Bậc trơn là procedural |
| Tường gạch, tường vôi | Khối solid, Boolean cửa, phào bằng sweep | — | SD tiling + trim sheet | Viên gạch nổi ở góc thì instance kit |
| Cột | Lưới cột theo gian, chiều cao, đường kính | Chân tảng chạm, đầu cột trang trí (kit) | SD gỗ sơn son, trim | Thân cột trơn là procedural |
| Khung: xà, kèo, kẻ, bẩy | Thanh thẳng theo gian, độ dốc, tiết diện | Đầu kẻ, đầu bẩy chạm (kit, gắn vào socket) | SD gỗ, UV theo thớ | — |
| Thân mái (deck, độ cong, chồng diêm) | Toàn bộ: độ dốc, độ cong, tầng mái, mái hiên | — | — | Độ cong đầu đao là curve có tham số |
| Ngói ống, ngói âm dương, ngói lưu ly | Sinh point theo hàng, jitter, đặt ngói | Prototype 3–4 biến thể mỗi loại | SD men lưu ly, đất nung | Bắt buộc instance |
| Bờ nóc, bờ quyết, bờ dải | Đếm và xếp theo 9-slice | Đầu, đoạn lặp, đoạn đệm (kit) | SD + trim khảm sành sứ | — |
| Đầu đao, linh vật trên nóc | Socket ở đầu đao và giữa nóc | ZBrush hero (rồng, hồ lô, mặt nhật) | SP hoặc SD | Có nhiều kích thước chuẩn (S/M/L) |
| Cửa bức bàn, cửa sổ | Khung, chia ô theo bề rộng gian | Panel chạm theo **kích thước chuẩn** (kit) | SD gỗ | Houdini chọn panel chuẩn gần nhất, phần lẻ để khung lo |
| Lan can | Trụ và nhịp theo chiều dài (9-slice) | Con tiện, ô hoa văn (kit) | SD | — |
| Ô hộc, phù điêu tường | Khung ô, vị trí | Relief ZBrush (floater hoặc module) | SD / SP | — |
| Hoành phi, câu đối, bia | Socket và kích thước khung | Hero asset | SP, chữ dùng texture | Nội dung chữ là texture, không phải geometry |
| Bản lề, vòng cửa, đinh, ống máng | Đặt theo luật; HDA nhỏ nếu có tham số | Kit nhỏ nếu có hình đặc biệt | SD kim loại | — |
| Mòn cạnh, bẩn chân tường, rêu | Mask vertex color (R/G/B/A) | — | Master material + SD | Rêu và cỏ trên mái thì dùng PCG ở main project |
| Đèn lồng, đồ đạc, cây | Socket hoặc attachment point | Pipeline prop | SP | Không nằm trong HDA công trình |

### 1.4 Chi tiết nằm ở đâu: geometry, bake hay material

| Điều kiện | Nằm ở |
|---|---|
| Làm đổi silhouette, bắt sáng ở góc nhìn xiên, nhìn xuyên được | Geometry |
| Nằm trong silhouette, rộng ≥ khoảng 4 texel, công trình hoặc kit dùng **Nanite** | Geometry trong mesh kit (Nanite gánh được) |
| Như trên nhưng **không dùng Nanite** | Bake từ high xuống normal map của kit |
| Nhỏ hơn khoảng 4 texel, hoặc là pattern lặp | Material: tiling hoặc detail normal |
| Là trạng thái bề mặt (mòn, bẩn, ẩm) | Mask: vertex color + mask của material |

---

## 2. Kiến trúc module (các lớp)

```
L6  Unreal main         Packed Level Actor theo công trình · PCG dressing · HLOD
        ▲ (migrate, không sửa ngược)
L5  Unreal staging      Houdini Engine cook → bake → Packed Level Actor
        ▲
L4  City layout         vị trí, hướng, preset id của từng công trình
        ▲
L3  Building presets    data/presets/<building_id>.json
        ▲
L2  Archetype HDAs      kt::hall, kt::gate, kt::pavilion, kt::corridor, kt::wall_enclosure …
        ▲
L1  Component HDAs      kt::footprint, kt::wall, kt::column_grid, kt::frame, kt::roof,
                        kt::roof_tiles, kt::ridge, kt::railing, kt::openings, kt::masks, kt::qa
        ▲
L0  Standards + Kit     standards.json · trim_rows.json · kit_manifest.json · mesh kit (Maya/ZBrush)
```

**Quy tắc phụ thuộc:**

- Một lớp **chỉ đọc lớp ngay dưới nó hoặc L0**. L1 không biết preset nào đang chạy. L2 không biết công trình nằm ở đâu trong thành.
- **L1 component** làm đúng một việc (mái, ngói, lan can…), nhận input và parm, trả ra geometry đúng hợp đồng ở mục 3. Component **thay thế được** mà không phải sửa archetype.
- **L2 archetype** chỉ **ghép** component và quy định luật của loại công trình đó (chính điện có mấy gian, hành lang nối thế nào). Không có VEX sinh hình chi tiết ở lớp này.
- **L3 preset** chỉ chứa **giá trị**, không chứa logic. Preset chỉ ghi những gì khác với mặc định.
- **L0 kit** không biết Houdini tồn tại. Asset kit chỉ cần tuân theo hợp đồng asset (mục 3.3).
- Thêm loại công trình mới thì **thêm archetype** dùng lại component có sẵn. Chỉ thêm component khi thật sự có một loại part mới.

---

## 3. Hợp đồng giữa các module

### 3.1 Hợp đồng attribute (output của mọi component L1)

| Lớp | Attribute | Ý nghĩa |
|---|---|---|
| prim | `s@part` | loại part: `wall`, `column`, `beam`, `roof_deck`, `tile`, `ridge`… |
| prim | `s@mat_id`, `s@unreal_material` | vật liệu logic và đường dẫn MI trong Unreal |
| prim | `s@eid` | **element id ổn định** (mục 3.6), ví dụ `bay03/door`, `roof1/ridge/seg05` |
| prim | `i@piece` | id mảnh liền (Connectivity), dùng cho biến thể ngẫu nhiên |
| prim group | `bevel_faces`, `recess_faces`, `roof_plane` | dải bevel, mặt lõm, mặt mái đặt được ngói |
| vertex | `N` | normal do Houdini author |
| vertex | `uv` | UV0: tiling, thớ gỗ hoặc trim tùy part |
| vertex | `Cd`, `Alpha` (chế độ Unreal) | R = mòn cạnh, G = lõm, B = bẩn chân, A = ngẫu nhiên theo mảnh |
| point (instance) | `s@kit_id`, `i@variant` | module kit và biến thể được chọn |
| point (instance) | `s@unreal_instance` | đường dẫn StaticMesh trong Unreal (sinh từ manifest, không gõ tay) |
| point (instance) | `p@orient`, `v@scale` | hướng và scale (scale theo trục dài ≤ ±5 %) |
| point (instance) | `unreal_num_custom_floats`, `unreal_per_instance_custom_dataN` | dữ liệu per-instance: tông màu, độ mòn |
| detail | `s@building_id`, `s@archetype`, `s@hda_version` | truy vết nguồn gốc |

### 3.2 Hợp đồng socket

Socket là **point** có các attribute:

| Attribute | Ví dụ | Ý nghĩa |
|---|---|---|
| `s@socket` | `ridge_center`, `eave_tip_L`, `door_panel`, `column_base` | loại socket |
| `p@orient` | — | +X là hướng dài, +Y hướng lên, +Z hướng ra ngoài mặt trước |
| `v@socket_size` | `{1.2, 0.8, 0.1}` | hộp kích thước cho phép (m) |
| `s@size_class` | `S`, `M`, `L` | để chọn biến thể kit có kích thước phù hợp |
| `s@eid` | `roof1/eave_tip_L` | id ổn định |

Component nào **tạo** socket thì phải ghi socket đó vào README của HDA. Component nào **tiêu thụ** socket thì chỉ dựa vào `s@socket` và `s@size_class`, không dựa vào số thứ tự point.

### 3.3 Hợp đồng asset kit (giao từ Maya/ZBrush)

| Mục | Quy định |
|---|---|
| Trục | Dựng theo Y-up (Maya, Houdini). **+X = hướng lặp/chiều dài, +Y = lên, +Z = mặt trước** |
| Pivot | Tâm cạnh đáy. Module lặp: pivot ở **đầu trái** (x = 0) để xếp nối đuôi |
| Kích thước | Chiều dài snap theo grid kit (đề xuất 0.05 m). Ghi `length` vào manifest |
| Biên ghép | Vertex ở biên nối với module kế bên **phải trùng profile** của module chuẩn cùng loại. Kiểm tra bằng scene ghép 3×3 |
| Bounds | Không vượt ra ngoài `socket_size` của loại socket mà kit đó gắn vào |
| Topology | Đóng kín (trừ mặt bị che đã xóa), không mặt trùng, không n-gon lõm |
| UV0 | Theo texel density chuẩn. Dùng tiling hoặc trim thì UV phải đúng hàng trim trong `trim_rows.json` |
| Vật liệu | Slot vật liệu đặt tên theo `mat_id` chuẩn, không tự đặt tên mới |
| Polycount | Nanite: theo ngân sách trong manifest (ví dụ ngói 1–3k tris, linh vật 50–300k). Non-Nanite: có LOD |
| Proxy | Mỗi asset kèm một **proxy** (≤ 1 % tris, cùng pivot và bounds) để Houdini preview |
| File nguồn | `.ma` và `.zpr` nằm trong `kit/source/<kit_id>/`. Bản xuất nằm trong `kit/export/<kit_id>/` |

### 3.4 Kit manifest

```json
{
  "manifest_version": 3,
  "kits": [
    {
      "kit_id": "roof_tile_ong",
      "category": "roof",
      "socket": "roof_tile",
      "length": 0.42,
      "variants": 4,
      "size_classes": ["M"],
      "unreal_path": "/Game/KinhThanh/Kit/Roof/SM_KT_Roof_TileOng_{v:02d}",
      "proxy": "kit/export/roof_tile_ong/proxy_{v:02d}.bgeo.sc",
      "nanite": true,
      "tri_budget": 2000,
      "mat_ids": ["tile_glazed"],
      "status": "approved",
      "owner": "env_art",
      "since_manifest": 1
    }
  ]
}
```

- `status`: `blockout` → `wip` → `approved` → `deprecated`. Houdini **chỉ dùng** `approved`. Trong preview có thể bật thêm `wip`.
- **Không xóa** kit đang được dùng. Chuyển sang `deprecated` và ghi `replaced_by`.

### 3.5 Preset công trình

```json
{
  "building_id": "dien_thai_hoa",
  "archetype": "kt::hall::2.0",
  "seed": 1802,
  "params": {
    "bays": 7, "bay_width": 4.2, "side_bays": 2,
    "roof_type": "trung_thiem_diep_oc", "roof_tiers": 2,
    "eave_curve": 0.35, "base_height": 1.1,
    "palette": "imperial_red_gold"
  },
  "kit_overrides": { "ridge_ornament": "ridge_dragon_pair_L" },
  "overrides": [
    { "eid": "bay04/door", "set": { "door_panel": "door_carved_dragon" } },
    { "eid": "roof1/ridge/seg05", "suppress": true }
  ]
}
```

- `params` chỉ ghi giá trị **khác** mặc định của archetype.
- `overrides` nhắm vào **`eid`**, không nhắm vào số thứ tự point hay prim. Vì vậy override vẫn đúng chỗ sau khi build lại.

### 3.6 ID và seed ổn định

- `eid` sinh theo **cấu trúc**, không theo thứ tự: `roof{tầng}/ridge/seg{chỉ số đoạn}`, `bay{gian}/{part}`.
- Seed của mỗi phần tử = `hash(building_id, eid, seed)`. Thêm một gian sẽ không làm đổi biến thể ngói ở các gian khác.
- Không dùng `@ptnum` hoặc `@primnum` làm seed cho bất cứ thứ gì người dùng nhìn thấy.

---

## 4. Cấu trúc thư mục

```
kinhthanh/
├─ data/
│  ├─ standards/        standards.json, trim_rows.json
│  ├─ kit/              kit_manifest.json
│  ├─ presets/          <building_id>.json
│  └─ layout/           city_layout.json
├─ tools/
│  ├─ hbuild/           Python + .vfl (nguồn sự thật của HDA), meshqa.py, build scripts
│  ├─ maya/             script export kit, kiểm tra pivot/bounds/UV
│  └─ unreal/           script import kit, tạo MI, kiểm tra
├─ houdini/
│  ├─ otls/             kt_<component>.hda (sinh từ tools/hbuild)
│  ├─ hip/              file làm việc; không phải nguồn sự thật
│  └─ tests/            scene regress, kit gallery, contact sheet
├─ kit/
│  ├─ source/<kit_id>/  .ma, .zpr, tham chiếu concept
│  └─ export/<kit_id>/  .fbx, proxy .bgeo.sc, ảnh preview
├─ materials/
│  ├─ sd/               .sbs, .sbsar
│  └─ export/           texture đã xuất (BC, N, ORM, H)
└─ docs/                tài liệu này, README từng component, hou_api_notes.md
```

**Unreal** (đường dẫn **giống hệt** ở staging và main, đặt trong content plugin dùng chung):

```
/Game/KinhThanh/
├─ Kit/<Category>/            SM_KT_*  (từ Maya/ZBrush)
├─ Materials/Master/          M_Building_Master
├─ Materials/Instances/       MI_KT_<mat_id>_<palette>
├─ Textures/                  T_KT_*
├─ Baked/<District>/<building_id>/   output Houdini Engine (chỉ sinh ra, không sửa)
└─ Buildings/                 PLA_KT_<building_id> (Packed Level Actor)
```

---

## 5. Quy ước đặt tên

| Loại | Mẫu | Ví dụ |
|---|---|---|
| HDA component | `kt::<component>::<major>.<minor>` | `kt::roof_tiles::2.0` |
| HDA archetype | `kt::<archetype>::<major>.<minor>` | `kt::hall::2.0` |
| Node trong HDA | `<module>_<việc>`, output `OUT_<MODULE>` | `roof_deck_build`, `OUT_ROOF` |
| kit_id | `snake_case`, theo `category_tên` | `ridge_seg_ceramic`, `door_panel_carved` |
| Static mesh | `SM_KT_<Category>_<Name>_<Variant>` | `SM_KT_Roof_TileOng_02` |
| Material instance | `MI_KT_<mat_id>_<palette>` | `MI_KT_wood_lacquer_imperial_red_gold` |
| Texture | `T_KT_<Name>_<BC/N/ORM/H/M>` | `T_KT_StoneFloor_ORM` |
| Packed Level Actor | `PLA_KT_<building_id>` | `PLA_KT_dien_thai_hoa` |
| building_id | `snake_case`, không dấu, duy nhất | `ngo_mon`, `dien_thai_hoa` |

- **Không đưa số version vào tên asset Unreal.** Sửa asset thì thay tại chỗ, giữ đường dẫn, để mọi tham chiếu vẫn đúng.
- Version nằm trong VCS (Git/Perforce) và trong `hda_version`.

---

## 6. Quy tắc thiết kế HDA (Houdini)

1. **Một component, một việc.** Component nào phình quá khoảng 15 module con thì tách ra.
2. **Mỗi module là một network box** với một null `OUT_<NAME>`. Module sau chỉ đọc `OUT_*` của module trước.
3. **Không có số "ma thuật".** Mọi giá trị là parm của HDA, đọc bằng `ch("../parm")`. Giá trị toàn dự án đọc từ `standards.json`.
4. **Một wrangle dựng một thứ hoàn chỉnh**, có comment ở đầu nói nó làm gì.
5. **Nguồn sự thật là `tools/hbuild/`** (Python + `.vfl`). Sửa tay trong Houdini thì phải port ngược về rồi build lại HDA.
6. **Kit được tham chiếu qua `kit_id`**, không qua đường dẫn file. Đường dẫn Unreal và proxy luôn lấy từ manifest.
7. **Hai chế độ output:** `export_mode = 0` để preview (Cd là bảng màu, proxy kit hiển thị), `1` cho Unreal (Cd/Alpha là mask, `unreal_instance` thay cho proxy).
8. **Mọi module chi tiết đều bypass được** (ngói, bờ nóc, ornament) để debug và để có bản LOD xa rẻ.
9. **README sticky trong mỗi HDA**: input, output, socket tạo ra hoặc tiêu thụ, parm chính, version.
10. **Nhánh QA tách riêng** khỏi OUT (mục 10). Nhánh này không bao giờ thay đổi output.

---

## 7. Quy tắc cho asset Maya / ZBrush

1. **Bắt đầu từ blockout do Houdini xuất ra** (đúng kích thước, pivot, profile biên), không dựng từ số 0.
2. **Maya:** topology sạch, UV theo texel density, slot vật liệu theo `mat_id`, kiểm tra pivot và bounds bằng `tools/maya/validate_kit.py` trước khi xuất.
3. **ZBrush:** sculpt trên subdivision của mesh Maya để giữ UV level 1. **Mask biên ghép** trước khi sculpt. Xuất bằng Decimation Master có giữ UV cho Nanite, hoặc bake high xuống low nếu không dùng Nanite.
4. **Biến thể là file riêng hoặc subtool riêng**, có index `_01`, `_02`… khớp với `variants` trong manifest.
5. **Sinh proxy tự động** bằng script (decimate mạnh), không làm proxy bằng tay.
6. **Cập nhật manifest** trong cùng commit với asset: số biến thể, tri budget, status.
7. **Hero asset** (linh vật, hoành phi) vẫn tuân theo hợp đồng socket. Nó có `size_class` và nằm gọn trong `socket_size`.

---

## 8. Phiên bản và thay đổi

| Loại thay đổi | Ví dụ | Cách làm |
|---|---|---|
| Additive | Thêm parm có mặc định giữ nguyên kết quả cũ, thêm biến thể kit, thêm socket mới | Tăng minor: `2.0` → `2.1` |
| Đổi hình bề mặt, silhouette giữ nguyên | Bevel mới, UV mới, ngói mới | Tăng minor. Chạy regress: bbox lệch ≤ 1 %, outline giữ nguyên |
| Phá vỡ | Đổi tên attribute, đổi `eid`, đổi silhouette, đổi pivot của kit | Tăng major: `2.x` → `3.0`. Giữ bản cũ, preset chuyển dần |
| Kit thay hình | Sculpt lại ngói | Thay tại chỗ (cùng đường dẫn). Kiểm tra ghép 3×3 và bounds |
| Kit thay kích thước | Ngói dài hơn | Tạo `kit_id` mới, kit cũ sang `deprecated` |

- Mỗi preset ghi archetype **kèm version**. Nâng version là quyết định có chủ ý, không tự động.
- Có `CHANGELOG.md` trong `docs/` cho mỗi lần đổi minor hoặc major.

---

## 9. Playbook bảo trì

**Thêm biến thể ngói**
1. Sculpt biến thể mới, xuất với index tiếp theo.
2. Tăng `variants` trong manifest.
3. Build lại công trình. Ngói đã có giữ nguyên biến thể nhờ seed ổn định; biến thể mới chỉ xuất hiện theo tỉ lệ.

**Sửa lỗi UV ở một module kit**
1. Sửa trong Maya, xuất đè cùng đường dẫn.
2. Chạy `validate_kit.py`, import lại vào Unreal.
3. Không phải cook lại Houdini, vì công trình chỉ tham chiếu mesh.

**Sửa lỗi UV ở phần procedural (tường, mái)**
1. Xem QA group `qa_zero_uv` và bảng texel trên `OUT_QA` để biết module gây lỗi.
2. Sửa trong `tools/hbuild/`, tăng minor, chạy regress trên toàn bộ preset.

**Thêm kiểu mái mới**
1. Thêm `roof_type` vào component `kt::roof` (additive, mặc định giữ kiểu cũ).
2. Component phải xuất cùng hợp đồng: `roof_plane`, socket `ridge_*` và `eave_tip_*`.
3. `kt::roof_tiles` và `kt::ridge` sẽ tự chạy được mà không phải sửa.

**Thêm loại công trình mới** (ví dụ lầu hai tầng)
1. Tạo archetype `kt::pavilion::1.0` ghép từ component có sẵn.
2. Chỉ tạo component mới nếu có part mới thật sự (ví dụ sàn tầng).
3. Viết 2–3 preset mẫu và đưa vào bộ regress.

**Sửa một công trình cụ thể**
1. Ghi `overrides` theo `eid` trong preset, hoặc `kit_overrides`.
2. **Không** sửa mesh đã bake, **không** sửa trong Packed Level Actor ở main.
3. Nếu cần chi tiết riêng mà hệ thống chưa hỗ trợ, đặt nó thành actor dressing riêng (data layer `Dressing_<building_id>`) ở main, rồi ghi lại vào backlog để đưa vào hệ thống sau.

**Đổi kích thước gian hoặc tỉ lệ toàn dự án**
1. Sửa `standards.json` hoặc default của archetype.
2. Build lại toàn bộ và chạy regress. Đây là thay đổi lớn, cần review trước khi merge.

**Thay một ornament ZBrush**
- Cùng `size_class` và bounds: thay tại chỗ.
- Khác kích thước: `kit_id` mới, cập nhật `kit_overrides` ở các preset cần dùng.

---

## 10. QA gate

### 10.1 Houdini (tự động, mỗi lần build)
- Mesh QA = **0 lỗi**: open edge, non-manifold, zero area, n-gon lõm, z-fighting, mặt áp mặt, cạnh cứng không bevel, thiếu vật liệu, zero UV.
- Texel density mỗi `mat_id` chênh không quá 2 lần (khoảng phân vị 5–95 %).
- Mọi `s@unreal_instance` có trong manifest với status `approved`.
- Mọi `eid` là duy nhất. Mọi `override` trong preset trỏ tới `eid` có tồn tại.
- Regress: bbox lệch ≤ 1 % và outline khớp bản trước (khi version chỉ tăng minor).
- Contact sheet: concept | preview | lit gray | wire | QA | cận cảnh góc, gian, mái.

### 10.2 Kit (Maya/ZBrush, trước khi `approved`)
- Pivot, trục, bounds đúng hợp đồng (script).
- Ghép 3×3 không hở, không lệch profile.
- UV: texel density, đúng hàng trim, không chồng ngoài chủ đích.
- Tris nằm trong ngân sách. Có proxy.

### 10.3 Unreal (staging, trước khi migrate)
- Recompute Normals tắt, tangent MikkTSpace, vertex color đã import.
- Ngói và module là ISM (instanced), không bị merge.
- Draw call và triangle mỗi công trình nằm trong ngân sách.
- Kiểm tra dưới Lumen ở ba khoảng cách gần, trung, xa.

---

## 11. Anti-pattern (không được làm)

- Sculpt hoặc dựng tay **cả công trình** trong ZBrush hoặc Maya.
- Dựng tường từ nhiều hộp xếp chồng thay vì một khối solid cắt Boolean.
- Gõ đường dẫn asset Unreal thẳng vào VEX hoặc parm, thay vì lấy từ manifest.
- Dùng `@ptnum`/`@primnum` làm seed hoặc làm đích cho override.
- Sửa mesh đã bake, hoặc sửa bên trong Packed Level Actor ở main project.
- Chép bảng trim hoặc texel density sang graph SD, Maya và Houdini bằng tay.
- Một wrangle "làm tất cả", hoặc HDA không có README.
- Xóa kit đang được dùng thay vì đánh dấu `deprecated`.
- Kit có pivot hoặc trục riêng "cho tiện" khi dựng.
- Kéo giãn module lặp quá ±5 % để vừa chiều dài.

---

## 12. Checklist nhanh

**Trước khi commit một component HDA**
- [ ] Logic nằm trong `tools/hbuild/`, HDA được build từ đó
- [ ] Output đúng hợp đồng attribute (mục 3.1), socket được ghi trong README
- [ ] Không có số ma thuật, mỗi module có `OUT_*`
- [ ] Mesh QA 0 lỗi, regress pass, contact sheet đã xem
- [ ] Version và CHANGELOG đã cập nhật

**Trước khi chuyển một kit sang `approved`**
- [ ] Pivot, trục, bounds, ghép 3×3 đạt
- [ ] UV và `mat_id` đúng chuẩn, tris trong ngân sách
- [ ] Proxy đã sinh, manifest đã cập nhật
- [ ] Import Unreal thử thành công

**Trước khi migrate một công trình sang main**
- [ ] Preset ghi rõ version archetype
- [ ] QA Unreal staging đạt
- [ ] Đã đóng thành `PLA_KT_<building_id>`, đường dẫn đúng cấu trúc
- [ ] Không có chỉnh tay nào chưa được ghi lại vào preset hoặc backlog
