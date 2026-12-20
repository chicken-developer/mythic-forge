# fortification.hip: README

> **Trạng thái (2026-12-20): kế hoạch một hip xong (GĐ 0–5).** Hip đang được sinh bằng script `AIWorkspace/houdini_build/build_fortification.py`.
> Khi chủ dự án mở hip, duyệt và chốt là ổn định, hip trở thành nguồn và được sửa tay; script build được xoá. Từ lúc
> đó, đọc mục "Bảo trì bằng tay".

## Mục tiêu (chủ dự án duyệt 2026-12-20)

- **Một hip duy nhất** cho tường thành, tháp, cổng, tháp canh và vòng thành: `TDGAssets/Houdini/fortification.hip`.
  Hip không đọc file nào bên ngoài. Những thứ trước đây nằm ở file ngoài nay nằm ở đâu:

  | Dữ liệu | Nằm ở đâu |
  |---|---|
  | Preset | HDA (section `presets.json`) |
  | Layout vòng thành | VEX trong `tdg::fort_ring` |
  | Standards, palette | Giá trị mặc định của tham số |
  | Kit | Dựng procedural trong `tdg::fort_kits` |
  | Các HDA | Nhúng trong hip |

- **Style như các project Houdini làm tay:** VEX cho luật và attribute, SOP cho hình (Sweep, PolyExtrude, Boolean,
  Copy to Points, PolyBevel). **Không còn Python SOP nào.**
- **Một file HDA cho Unreal:** `TDGAssets/UnrealEngine_Render/SourceAssets/TestBuilding/tdg_fortification.hda`.

## Mở và dùng

1. Mở `TDGAssets/Houdini/fortification.hip`. Không cần cài gì thêm (Asset Manager: *Embedded*).
2. Chọn `/obj/fortification/generator` (`tdg::fortification::1.0`).
   - **Tab Fortification:**
     - **Piece**: chọn 1 trong 12 mảnh.
     - **Reload Piece**: đặt lại giá trị đã lưu của mảnh.
     - **Save Piece**: ghi vào HDA, chỉ dùng trong Houdini; sau đó lưu hip.
     - **Export Mode**: 0 = kit nằm trong mesh; 1 = kit là instance ở output 1, mỗi mặt có `unreal_material`; 2 = output 0 là mesh kit (tab Kits → Kit Select chọn một kit), để Houdini Engine bake.
   - **Các tab còn lại:**
     - Piece, Wall, Parapet, Tower, Gate, Watchtower, Ring, Look: như trước.
     - Kits (mới): viền và độ nhô của khung lỗ châu mai.
     - Unreal (mới): material instance của từng `mat_id`, và thư mục chứa mesh kit.
3. **Output:**
   - output 0: mảnh tường thành;
   - output 1: điểm instance kit (Export Mode 1);
   - output 2: thư viện kit (5 kit đặt ở gốc toạ độ, đúng kích thước manifest), chỉ có ở Export Mode 0. Trong Unreal, kit được bake qua Export Mode 2 chứ không qua FBX.

## Cấu trúc network

Network vẫn là của `kt::fort_piece` 1.2. Các component trở thành HDA nhúng `tdg::fort_*`; node, box và sticky giữ nguyên chỗ.

| Hàng | HDA | Làm gì |
|---|---|---|
| RING | `tdg::fort_ring` | Layout vòng thành bằng VEX (`read_wall`: tường 21 đỉnh, `read_towers`: 12 tháp, `read_gates`: 4 cổng); `ring_orient` đi dọc tường với mặt ngoài ở bên phải |
| 1 PLAN | `tdg::fort_plan` | Điểm của các khối, đường tâm tường, outline vòm cổng: **các quyết định** |
| 2 WALL | `tdg::fort_wall` | Profile tường quét dọc đường tâm, các cạnh để đặt răng cưa |
| 3 MASS + PARAPET | `tdg::fort_mass`, `tdg::fort_parapet` | Tháp và nhà cổng (vòng lặp trên các điểm khối, cắt bằng cutter), răng cưa |
| 4 DRESSING | `tdg::fort_top`, `tdg::fort_gate`, `tdg::fort_blocks` | Vòng đá vòm, cửa lưới sắt, cánh cửa, lầu chuông, cột gỗ, corbel |
| KITS | `tdg::fort_sockets`, `tdg::fort_kit_place` (trong nó: `tdg::fort_kits`) | Socket bằng VEX (block, cửa, khung lỗ châu mai bằng tia `intersect`), kit procedural chép lên socket (Copy to Points, piece attribute `kit_id`) hoặc thành điểm instance |
| 5 FINISH | `tdg::fort_finish` | Ghép, bevel, material, UV, normal, QA (`finish/OUT_QA`) |
| 6 DELIVER | `unreal_attrs` (VEX) | `unreal_material` theo tab Unreal (Export Mode 1), 3 output |

Convention (giữ từ `kt::fort_piece`):
- Mét, Y lên. Mảnh đứng ở gốc toạ độ, mặt ngoài thành hướng +Z. Đường tâm tường đi với mặt ngoài ở bên phải.
- Mỗi bộ phận là một khối kín, cắm vào bộ phận kế bên với độ chồng thật; không hàn thành một vỏ.
- Wrangle chỉ chứa luật. Mỗi module kết thúc bằng `<module>_keep`.

Kit (`tdg::fort_kits`), mỗi kit nằm ở tâm, x = rộng, y = cao, z = dài, +Z hướng ra ngoài:

| Kit | Kích thước (m) | Thay cho part | Hình |
|---|---|---|---|
| `fort_corbel` | 0.45 x 0.41 x 1.15 | `corbel` | khối trên và khối bậc nhỏ bên dưới |
| `fort_finial` | 0.32 x 0.90 x 0.32 | `finial` | cột và núm (không làm mũi nhọn vì bevel sẽ cắt mất) |
| `fort_strap` | 0.90 x 0.22 x 0.70 | `gate_strap` | khối |
| `fort_door_leaf` | 1.80 x 3.00 x 0.24 | `door` | cánh cửa đỉnh tròn (outline VEX + PolyExtrude) và 2 nẹp sắt |
| `fort_slit_frame` | 0.74 x 1.64 x 0.06 | `slit_frame` | 4 thanh bề rộng `slit_frame_border`: hai thanh đứng suốt chiều cao, thanh trên và thanh dưới nằm giữa chúng. Nếu làm một vòng liền, bevel 6 cm của FINISH sẽ cắt khung dày 6 cm thành mặt suy biến |

## Bảo trì

### Trong lúc còn dùng script (đến khi chủ dự án chốt ổn định)

> Script nằm trong `AIWorkspace/houdini_build/`. Đây là thư mục làm việc của AI trên máy này: không commit, nên không có
> trong bản clone mới của repo (quyết định 2026-12-20).


- `build_fortification.py` dựng lại network từ `AIWorkspace/houdini_build/data/fortification_network.json`. File JSON này
  là snapshot của network ngày 2026-12-17, ghi bằng `snapshot_network.py`.
- Những gì script thay hoặc thêm đều nằm trong code của script: VEX ring, sockets, kit, `unreal_attrs`, interface.
- Sửa một node của network cũ: sửa bản ghi của node đó trong JSON (tham số, biểu thức, code VEX). Một cách khác là
  sửa hip bằng tay rồi chụp lại snapshot từ hip đó. Không nên trộn hai cách.
- Build lại:
  ```
  hython AIWorkspace/houdini_build/build_fortification.py --hda TDGAssets/UnrealEngine_Render/SourceAssets/TestBuilding/tdg_fortification.hda
  ```
- Kiểm tra sau mỗi lần build:
  - chạy bộ test (local, chỉ đọc hip, xem `AIWorkspace/tests/README.md`):
    ```
    hython AIWorkspace/tests/hip_tests.py --hip fortification
    ```
    Cả 12 mảnh phải `pass`. Bộ test kiểm:
    - lỗi và warning khi cook, mọi `qa_*`;
    - UV bằng 0, z-fight;
    - mảnh lơ lửng, cửa bị che;
    - Export Mode 1 và 2.
  - cook 12 mảnh ở cả 2 Export Mode: 0 lỗi, 0 warning, `qa_*` = 0;
  - Mode 1 phải giữ nguyên hash vị trí, trừ khi có thay đổi chủ ý;
  - so với bảng "Kết quả".

### Bảo trì bằng tay (sau khi chốt ổn định)

1. Mở hip. Allow Editing of Contents trên HDA cần sửa.
2. Sửa tại chỗ: node mới đặt vào box của module; không có dấu chấm phẩy trong comment của box.
3. Save Node Type. Khi interface đổi, thêm tham số vào cả component lẫn `tdg::fortification` và nối bằng `ch("../ten")`.
4. Lưu hip, cook lại 12 mảnh, xuất lại `tdg_fortification.hda` (Asset Manager: chọn các type `tdg::fort*` → Save to library file). Reimport trong Unreal.
5. Ghi một dòng vào mục "Lịch sử".

**Sửa vòng thành:** sửa mảng điểm trong `ring/read_wall`, `read_towers`, `read_gates` (x, độ cao nền, z). Kiểu
từng cổng nằm ở tab Ring → Gate Kinds.

**Thêm kit:**
1. Dựng hình trong `tdg::fort_kits`, có prim attribute `kit_id` và `part`.
2. Thêm một dòng vào bảng `KITS` (trong script), hoặc vào các mảng `KIT_*` ở đầu các wrangle `sockets_*`,
   `kit_targets`, `kit_point_attrs`.
3. Part nào kit thay thế thì đưa vào nhóm của `sockets/no_kit_parts`.

### Thêm hoặc sửa một mảnh

Chọn mảnh gần nhất, chỉnh tham số, gõ tên mới vào ô Piece, rồi **Save Piece**. Lưu hip, xuất lại HDA.

### Nâng cấp (version)

Như `medieval_building_README.md`:
- Thêm tham số mà giữ nguyên kết quả cũ: sửa tại chỗ.
- Đổi tên hoặc xoá tham số, hay đổi output: phải lên version mới (`tdg::fortification::2.0`). Unreal lưu giá trị theo tên tham số.

### Dùng trong Unreal (GĐ 3, 2026-12-20)

Project `TDGAssets/UnrealEngine_Render/TDKProps.uproject`, thư mục `/Game/TestBuilding/`:

| Thư mục | Nội dung |
|---|---|
| `Maps/TestBuilding` | 26 công trình (Blueprint) xếp theo hàng, có nhãn tên. Vòng thành đặt cách 700 m. Folder Outliner `GD` có 2 actor HDA **sống**, để thử tham số: `GD_Medieval`, `GD_Fortification` |
| `HDA/` | `tdg_medieval_building`, `tdg_fortification`, import từ `SourceAssets/TestBuilding/*.hda` |
| `Buildings/BP_TB_<preset>` | Một Blueprint cho mỗi preset: mesh thân và các kit (Instanced Static Mesh, giữ custom data) |
| `Baked/<preset>/` | Mesh thân do Houdini Engine bake |
| `Kit/` | `SM_Med_RoofTile`, `SM_Fort_Corbel`, `SM_Fort_Finial`, `SM_Fort_Strap`, `SM_Fort_DoorLeaf`, `SM_Fort_SlitFrame`: Export Mode 2 của HDA, do Houdini Engine bake, nên cùng hệ trục với instancer |
| `Materials/` | `M_TB_Building`: texture × vertex color (Cd của tab Look, đổi từ sRGB về linear), hoặc × custom data 0..2 của instance (ngói dùng chung: mỗi nhà một màu mái). `MI_Med_<Mat>` (11), `MI_Med_RoofTile`, `MI_Fort_<Mat>` (8) |
| `Textures/` | `T_stylized_{brick,stone,plaster,paving}_{BC,N,ORM}` (2026-12-20), import từ `SourceAssets/TestBuilding/Textures`. Sinh procedural bằng `AIWorkspace/textures/make_stylized.py` (hython). Mặc định: tường gạch của nhà = brick, tường vữa và trim của nhà = plaster (nhuộm theo màu nhà), đá và trim của tường thành = stone, mặt lát = paving |

**GD thử tham số:**
1. Mở map `TestBuilding`.
2. Chọn actor `GD_Medieval` hoặc `GD_Fortification`.
3. Trong Details, chọn nhà ở tab Building (hoặc mảnh ở tab Fortification), rồi chỉnh các tab khác.

Lưu ý:
- Máy cần cài Houdini và có **license Houdini Engine** (Indie hoặc Commercial). Không có license thì chỉ xem được các Blueprint đã bake.
- Muốn kit và ngói là instance như các Blueprint, đặt Export Mode = 1.
- Các Blueprint `BP_TB_*` là kết quả bake: **không sửa tay**. Muốn đổi thì chạy lại script.

**Dựng lại phía Unreal.** Đóng Unreal trước, rồi chạy:
```
python AIWorkspace/houdini_build/run_unreal.py [--only med_tavern,fort_gate_main] [--no-shots]
```
(dùng `python313` của Houdini). Script sẽ:
1. dùng hython đọc giá trị preset từ hai file `.hda` (`dump_presets.py`);
2. mở Unreal với `unreal_testbuilding.py`, dựng lại texture, material, HDA, kit, 26 Blueprint, map và ảnh chụp.

Báo cáo nằm ở `TDGAssets/UnrealEngine_Render/Saved/TestBuilding/report.json`. Ảnh nằm ở `RenderTests/TestBuilding/unreal/`.

File `.hda` cho Unreal được `build_*.py --hda` ghi với **một định nghĩa duy nhất**: các module HDA bên trong được chuyển
thành subnet giữ nguyên interface (`hbuild.export_flat_hda`). Nếu file có nhiều định nghĩa, Houdini Engine sẽ hỏi
nên dựng HDA nào.

**Kết quả bake (2026-12-20).** Houdini ở Export Mode 1 so với mesh thân và instance trong Unreal. Kích thước là bbox của mesh thân trong Unreal, X x Y x Z(cao), đổi về mét.

| Công trình | Tam giác thân, Houdini | Tam giác thân, Unreal | Kit, Houdini | Kit, Unreal | Kích thước mesh thân (m) | So sánh |
|---|---|---|---|---|---|---|
| `fort_gate_main` | 6242 | 6242 | 10 | 10 | 27.20 x 8.61 x 17.00 | khớp |
| `fort_gate_side` | 2262 | 2262 | 6 | 6 | 11.60 x 6.78 x 13.50 | khớp |
| `fort_ring_kingdom` | 93532 | 93532 | 144 | 144 | 490.96 x 433.50 x 25.50 | khớp |
| `fort_tower_high` | 1616 | 1616 | 8 | 8 | 8.00 x 8.00 x 18.90 | khớp |
| `fort_tower_low` | 1344 | 1344 | 4 | 4 | 8.00 x 8.00 x 13.40 | khớp |
| `fort_tower_round` | 3420 | 3420 | 16 | 16 | 17.00 x 17.00 x 16.90 | khớp |
| `fort_wall_corner` | 1116 | 1116 | 0 | 0 | 16.30 x 16.30 x 10.90 | khớp |
| `fort_wall_crenel` | 412 | 412 | 0 | 0 | 12.00 x 4.55 x 11.20 | khớp |
| `fort_wall_ramp` | 732 | 732 | 0 | 0 | 20.00 x 4.55 x 10.89 | khớp |
| `fort_wall_straight` | 796 | 796 | 0 | 0 | 24.00 x 4.55 x 10.90 | khớp |
| `fort_wall_tower_high` | 1840 | 1840 | 12 | 12 | 8.50 x 8.50 x 20.90 | khớp |
| `fort_watchtower` | 2600 | 2600 | 38 | 38 | 8.80 x 8.80 x 17.37 | khớp |

Bbox của mesh thân trùng Houdini (ví dụ `fort_wall_straight` 24.00 x 4.55 x 10.90 m). Nếu đo bằng bounds của cả actor thì sẽ cao hơn khoảng 1.2 m, vì có cả bounds riêng của editor.

Đã xem bằng ảnh chụp: `RenderTests/TestBuilding/unreal/*.png`. **Chưa kiểm:** Play in Editor, collision, Nanite và LOD. Hai actor `GD_*` chỉ được kiểm qua report (đã cook), chưa ai bấm thử trong Details.

## Checklist requirement

### A. Các mảnh: xem bảng "Kết quả"

### B. Luật

| # | Requirement | GĐ 2 |
|---|---|---|
| B1 | Mét, Y lên, mặt ngoài +Z, đường tâm đi với mặt ngoài bên phải | ✅ |
| B2 | Tỉ lệ: tường cao 9 m, dày 4 m; tháp tròn 16 m; lối qua cổng 10 m | ✅ |
| B3 | Lối đi trên tường đi được: lan can trong, đoạn nối dốc, hành lang xuyên tháp | ✅ |
| B4 | Cửa lưới sắt, cột gỗ, cửa tháp canh. Không dựng cờ, chuông, chậu lửa, cây, đá | ✅ |
| B5 | Tường phẳng và texture tiling | ✅ |
| B6 | Bộ phận là khối kín, cắm vào nhau, không có chuỗi weld | ✅ |
| B7 | Răng cưa chia đều giữa các góc | ✅ |
| B8 | Độ cao lấy từ attribute (tường bằng, dốc, nền lồi lõm) | ✅ |
| B9 | Kit procedural trong hip (trước đây là bản preview trong Stash) | ✅ `tdg::fort_kits` |
| B10 | Mode 0: kit trong mesh. Mode 1: điểm instance có `unreal_instance` | ✅ |

### C. Game-ready và network

| # | Requirement | GĐ 2 |
|---|---|---|
| C1 | `qa_*` = 0 | ✅ cả 12 mảnh, cả 2 mode |
| C2 | Không có mặt diện tích 0 | ⚠️ Còn 2 mặt ở `fort_ring_kingdom` và 3 mặt ở chân (plinth) `fort_watchtower`, giống hệt hip cũ. Các mặt này nằm trong khối kín: bỏ chúng đi sẽ làm hở cạnh (đã thử: 5 open edge), nên giữ lại. Kit mới không tạo thêm mặt nào. Open edge và non-manifold = 0 |
| C6 | UV của khối tròn không bị kéo giãn | ✅ `hip_tests`: `zero_uv` = 0. Còn 5 mặt giãn trên 3x ở `fort_ring_kingdom` (chỉ liệt kê, trước đó 1018 mặt). U = góc x khoảng cách của chính mặt tới trục. Mặt nằm gần trục hơn nửa bán kính (vách hành lang, khe bắn) được map như tường phẳng |
| C3 | Không còn warning | ✅ `plan/plan_slit_attribs` đổi sang kiểu "giữ các attribute được liệt kê", hết warning |
| C4 | Mỗi module một box, có null `OUT_*` | ✅ |
| C5 | Không phụ thuộc Python của hip | ✅ 8 Python SOP → VEX/SOP. Code trong `hou.session` → PythonModule của HDA, chỉ dùng cho menu, Reload và Save |
| C6 | Một HDA cho Unreal, preset trong HDA, chạy không cần hip | ✅ Đã thử nạp riêng file `.hda`: OnCreated áp `fort_gate_main`, menu có 12 mảnh, không lỗi |

## Kết quả (2026-12-20, cook bằng hython)

| Mảnh | Tam giác Mode 0, hip cũ | Tam giác Mode 0, mới | Tam giác Mode 1 | Kit (instance) | Kích thước X x Y(cao) x Z (m) | Mode 1 so với hip cũ |
|---|---|---|---|---|---|---|
| `fort_gate_main` | 6890 | 6890 | 6242 | 10 | 27.2 x 17.0 x 8.61 | giống hệt |
| `fort_gate_side` | 2526 | 2526 | 2262 | 6 | 11.6 x 13.5 x 6.83 | giống hệt |
| `fort_ring_kingdom` | 106108 | 106108 | 93532 | 144 | 490.963 x 25.499 x 433.5 | giống hệt |
| `fort_tower_high` | 2384 | 2384 | 1616 | 8 | 8.0 x 18.9 x 8.0 | giống hệt |
| `fort_tower_low` | 1728 | 1728 | 1344 | 4 | 8.0 x 13.4 x 8.0 | giống hệt |
| `fort_tower_round` | 4956 | 4956 | 3420 | 16 | 17.003 x 16.9 x 17.003 | giống hệt |
| `fort_wall_corner` | 1116 | 1116 | 1116 | 0 | 16.3 x 10.9 x 16.3 | giống hệt |
| `fort_wall_crenel` | 412 | 412 | 412 | 0 | 12.0 x 11.2 x 4.55 | giống hệt |
| `fort_wall_ramp` | 732 | 732 | 732 | 0 | 20.0 x 10.887 x 4.55 | giống hệt |
| `fort_wall_straight` | 796 | 796 | 796 | 0 | 24.0 x 10.9 x 4.55 | giống hệt |
| `fort_wall_tower_high` | 2992 | 2992 | 1840 | 12 | 8.5 x 20.9 x 8.5 | giống hệt |
| `fort_watchtower` | 6178 | 6196 | 2600 | 38 | 8.8 x 18.12 x 8.8 | giống hệt |

- **"Giống hệt"** nghĩa là trùng số điểm, số prim, số tam giác, bbox, và hash vị trí mọi điểm (làm tròn 1 mm).
- Ở **Mode 0**, bbox trùng hip cũ ở cả 12 mảnh, và số tam giác trùng ở 11 mảnh. Riêng `fort_watchtower` nhiều hơn
  18 tam giác, vì cánh cửa đỉnh tròn và finial là kit mới.
- 0 lỗi, 0 warning. Open edge và non-manifold = 0 (đã kiểm `fort_tower_high`, `fort_watchtower`, `fort_gate_main`,
  `fort_wall_straight`, cả hai mode).

Ảnh kiểm tra: `TDGAssets/UnrealEngine_Render/RenderTests/TestBuilding/houdini/fortification.png`. Ảnh gồm 8 mảnh:
cổng chính, cổng phụ, tháp canh, tháp tròn, tháp cao, tháp tường cao, tường góc, tường dốc.

**Chưa kiểm:**
- chưa mở bằng Houdini GUI;
- chưa vào Unreal (GĐ 3).

## Lịch sử

| Ngày | Cái gì | Cũ → mới | Vì sao |
|---|---|---|---|
| 2026-12-20 | GĐ 0 | baseline và checklist | kế hoạch một hip |
| 2026-12-20 | GĐ 2: hip dựng bằng `build_fortification.py` | subnet có 11 component đã mở khoá, 8 Python SOP, data trong user data, code trong `hou.session`, kit trong Stash → `tdg::fortification::1.0` và 12 HDA `tdg::fort_*` nhúng trong hip, ring/sockets/kits/unreal_attrs bằng VEX, kit procedural, preset trong HDA; Mode 1 giống hệt hip cũ | một hip cho mỗi loại công trình, một HDA cho Unreal |
| 2026-12-20 | GĐ 3: Unreal | → Export Mode 2 (Kits) cho Houdini Engine bake mesh kit; Cd đổi sang vertex; output 2 chỉ có ở Export Mode 0; tham số `kit_select` (bake từng kit một); file `.hda` cho Unreal chỉ còn một định nghĩa; map `/Game/TestBuilding/Maps/TestBuilding`, `BP_TB_<preset>`, kit, material | GĐ 3 của kế hoạch |
| 2026-12-20 | GĐ 4–5 | data của pipeline cũ đã xoá (Kingdom dùng `BP_TB_*`); AGENTS.md, quy chuẩn (bản sửa đổi 2026-12-20), ART_MILESTONES cập nhật | kế hoạch một hip xong |
| 2026-12-20 | Script build chuyển chỗ | `Tools/houdini_build/` (trong git) → `AIWorkspace/houdini_build/` (local, git-ignore), rule AI vào `AIWorkspace/AGENTS.md` | chủ dự án: không commit phần của AI |
| 2026-12-20 | Sửa theo review ảnh Unreal | vòng đá vòm: UV theo quy tắc chung (bị kéo giãn theo cung) → box UV; texture: đá khối và đá lát stylized (thay `castle_*`) | review của chủ dự án |
| 2026-12-20 | Bộ test khôi phục từ lịch sử git (`AIWorkspace/tests`, local) | UV khối tròn: U = góc x bán kính khối (vách hành lang và khe bắn gần trục bị giãn 16–2800 lần, 1018 mặt ở `fort_ring_kingdom`) → U = góc x khoảng cách của chính mặt, mặt gần trục map như tường phẳng (còn 5 mặt). Vị trí điểm không đổi. 12/12 `pass` | chủ dự án: khôi phục test, sửa lỗi còn sót |
