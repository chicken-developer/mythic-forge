# medieval_building.hip: README

> **Trạng thái (2026-12-20): kế hoạch một hip xong (GĐ 0–5).** Hip đang được sinh bằng script `AIWorkspace/houdini_build/build_medieval.py`.
> Khi chủ dự án mở hip, duyệt và chốt là ổn định, hip trở thành nguồn và được sửa tay; script build được xoá. Từ lúc
> đó, đọc mục "Bảo trì bằng tay".

## Mục tiêu (chủ dự án duyệt 2026-12-20)

- **Một hip duy nhất** cho 14 nhà medieval: `TDGAssets/Houdini/medieval_building.hip`. Hip không đọc file nào bên
  ngoài:
  - preset nằm trong HDA (section `presets.json`);
  - standards và palette là giá trị mặc định của tham số;
  - ngói là kit dựng ngay trong hip;
  - mọi HDA được nhúng trong hip.
- **Style như các project Houdini làm tay** (tham khảo khoá học `AllHipFIles`):
  - VEX ngắn chỉ dùng cho dữ liệu và quyết định (điểm, attribute);
  - hình được dựng bằng SOP (Box, PolyExtrude, Boolean, Copy to Points, For-Each, PolyBevel);
  - mỗi bộ phận là một HDA con có input;
  - mỗi bộ phận là một khối kín; các khối cắm vào nhau, không hàn thành một vỏ.
- **Một file HDA cho Unreal:** `TDGAssets/UnrealEngine_Render/SourceAssets/TestBuilding/tdg_medieval_building.hda`.
  GD mở Unreal, kéo HDA ra, chọn nhà trong tab Building và chỉnh tham số.

## Mở và dùng

1. Mở `TDGAssets/Houdini/medieval_building.hip`. Không cần cài thêm gì: các HDA nằm trong hip (Asset Manager:
   *Embedded*).
2. Chọn node `/obj/medieval/building` (`tdg::medieval_building::1.0`).
   - **Tab Building:** chọn một trong 14 nhà. Mọi tham số về mặc định rồi nhận giá trị của nhà đó. **Reload
     Building** đặt lại giá trị, bỏ các chỉnh tay. **Save Building** ghi các giá trị khác mặc định vào HDA, chỉ dùng
     trong Houdini; sau đó lưu hip.
   - **Các tab còn lại:** Footprint, Floors, Facade, Modules, Trims, Timber, Roof, Dormers, Wings, Canopies, Balcony,
     Towers, Tiles, Look, Output, Unreal. Mỗi tham số có help text.
3. **Output:**
   - output 0: ngôi nhà;
   - output 1: điểm instance ngói, có màu mái ở custom data 0..2 (khi **Export Mode = 1 Unreal**);
   - output 2: mẫu viên ngói (kit), chỉ có ở Export Mode 0.

   Export Mode:
   - **0 Preview**: gộp ngói vào mesh, dùng để xem trong viewport.
   - **2 Kits**: output 0 là mesh viên ngói `SM_Med_RoofTile`, để Houdini Engine bake.
4. `/out/export_kit_tile`: xuất mẫu ngói ra FBX cho Unreal (`SM_Med_RoofTile`, GĐ 3).

## Cấu trúc network

Bên trong `tdg::medieval_building`, mỗi hàng là một network box:

| Box | Node | Làm gì |
|---|---|---|
| PLAN | `plan_blocks`, `plan_canopies`, `plan_towers`, `plan_balcony` (VEX detail) | Một điểm cho mỗi khối (thân chính, wing a b), mái che (a b c), tháp (a b), ban công, kèm mọi kích thước dưới dạng attribute. **Chỉ ở đây có quyết định.** |
| MODULES | `mod_W`, `mod_WA`, `mod_D`, `mod_DA`, `mod_S` (`tdg::med_opening`) | Một module mặt tiền cho mỗi token. Outline bằng VEX (chữ nhật, vòm tròn, vòm nhọn), rồi SOP dựng cutter, khung, kính hoặc cánh cửa (tấm kín), song cửa, bậu, lanh tô, quầy hàng |
| BLOCKS | vòng `blk`: `facade` (`tdg::med_facade`), `timber` (`tdg::med_timber`), `walls` (`tdg::med_walls`), `roof` (`tdg::med_roof`), `chimney` (`tdg::med_chimney`), `dormers` (`tdg::med_dormer`) | Mỗi khối: các ô (bay) và module dán lên ô; khung gỗ và giàn gable; tường đục lỗ, chân tường, quoin hoặc pilaster, band, cornice; mái; ống khói; dormer. Sau đó xoay theo trục nóc (`rax`) và đặt vào điểm của khối |
| TILES | vòng `tbk`: `tiles` (`tdg::med_tiles`) | Một điểm cho mỗi viên ngói (`N`, `up`, `scale`), xoay và đặt như khối |
| CANOPIES / TOWERS / BALCONY | `tdg::med_canopy`, `tdg::med_tower`, `tdg::med_balcony` | Đặt mỗi bộ phận lên điểm của nó |
| FINISH | `finish` (`tdg::med_finish`) | Ngói vào mesh hoặc thành instance; bỏ mặt diện tích 0; bevel các part trong danh sách; normal; UV theo mét; `Cd` và `unreal_material`; QA (`finish/OUT_QA`) |

Quy ước:
- Module đọc input qua các null `IN0`, `IN1`…, và đọc tham số của chính nó bằng `ch("../x")`.
- Mỗi tham số của module được nối về tham số cùng tên của `tdg::medieval_building`.
- Mỗi module kết thúc bằng `keep_*` (chỉ giữ `P`, `mat_id`), để không Merge nào báo attribute lệch.
- Hệ toạ độ:
  - **Khung khối:** mặt trước +Z, mặt k = 0..3 lần lượt là +Z, +X, −Z, −X.
  - **Khung mái:** nóc chạy theo X, mái hiên trước ở +Z.
  - **Khung bộ phận gắn tường:** tường ở z = 0, hướng ra ngoài là +Z.

## Bảo trì

### Trong lúc còn dùng script (đến khi chủ dự án chốt ổn định)

> Script nằm trong `AIWorkspace/houdini_build/`. Đây là thư mục làm việc của AI trên máy này: không commit, nên không có
> trong bản clone mới của repo (quyết định 2026-12-20).


- Sửa trong `AIWorkspace/houdini_build/build_medieval.py`:
  - VEX nằm trong các hằng chuỗi `PLAN_*`, `BAYS`, `TIMBER`…;
  - mỗi module là một hàm `mod_*`;
  - interface lấy từ `data/medieval_parms_legacy.json`, có các bổ sung trong `specs()`;
  - 14 nhà lấy từ `data/medieval_presets.json`.
- Build lại:
  ```
  hython AIWorkspace/houdini_build/build_medieval.py --hda TDGAssets/UnrealEngine_Render/SourceAssets/TestBuilding/tdg_medieval_building.hda
  ```
  Lệnh này ghi đè hip, nên không sửa tay hip trong giai đoạn này.
- Kiểm tra sau mỗi lần build:
  - chạy bộ test (local, chỉ đọc hip, xem `AIWorkspace/tests/README.md`):
    ```
    hython AIWorkspace/tests/hip_tests.py --hip medieval
    ```
    Cả 14 nhà phải `pass`. Bộ test kiểm:
    - lỗi và warning khi cook, mọi `qa_*`;
    - n-gon lõm, UV bằng 0;
    - z-fight nhìn thấy được;
    - mảnh lơ lửng, mái cắt qua cửa, cửa bị che hoặc chôn;
    - Export Mode 1 và 2.
  - kích thước so với bảng "Kết quả";
  - ảnh hai góc nhìn, so với `RenderTests/TestBuilding/houdini/medieval_*.png`.

### Bảo trì bằng tay (sau khi chốt ổn định)

1. Mở hip. Allow Editing of Contents trên HDA cần sửa (module `tdg::med_*` hoặc `tdg::medieval_building`).
2. Sửa tại chỗ: một tham số, một wrangle, hoặc một node trong box của nó.
   - Node mới đặt vào box của module, chuỗi chạy từ trên xuống.
   - Module chỉ đọc `IN*` và `OUT*`.
   - Không có dấu chấm phẩy trong comment của network box.
3. Save Node Type. Nếu module cần tham số mới: Type Properties → Parameters, thêm tham số vào cả module lẫn
   `tdg::medieval_building`, rồi nối module về bằng `ch("../ten")`.
4. Lưu hip. Cook lại 14 nhà theo phần kiểm tra ở trên.
5. Xuất lại file cho Unreal: Asset Manager → chọn các type `tdg::med*` → Save to library file, hoặc dùng
   `hou.HDADefinition.copyToHDAFile` cho từng type, vào `SourceAssets/TestBuilding/tdg_medieval_building.hda`.
   Sau đó Reimport trong Unreal (GĐ 3).
6. Ghi một dòng vào mục "Lịch sử" bên dưới: ngày, cái gì, cũ → mới, vì sao.

### Thêm hoặc sửa một nhà

- Chọn nhà gần giống nhất, chỉnh tham số, đổi tên ở ô Building (gõ tên mới), rồi **Save Building**. Nhà mới được
  thêm vào section `presets.json` của HDA. Lưu hip và xuất lại HDA.
- Một preset chỉ chứa giá trị khác mặc định. Không có logic trong preset.

### Nâng cấp (version)

| Thay đổi | Cách làm |
|---|---|
| Thêm tham số có mặc định giữ nguyên kết quả cũ; sửa bên trong một module mà hình 14 nhà không đổi | Sửa tại chỗ, cùng version |
| Đổi hình của nhà có sẵn (có chủ ý) | Sửa tại chỗ, ghi vào "Lịch sử", chụp lại ảnh so sánh |
| Đổi tên hoặc xoá tham số, đổi output | Version mới: Type Properties → Save As `tdg::medieval_building::2.0` (hoặc module `::1.1`), giữ bản cũ đến khi Unreal đã chuyển. Unreal lưu giá trị tham số theo tên, nên đổi tên sẽ làm mất giá trị trong level |
| Loại nhà mới (vd. tháp tròn mái vòm) | Archetype mới dùng lại các module có sẵn; chỉ thêm module khi có loại bộ phận thật sự mới |

### Dùng trong Unreal (GĐ 3, 2026-12-20)

Project `TDGAssets/UnrealEngine_Render/TDKProps.uproject`, thư mục `/Game/TestBuilding/`:

| Thư mục | Nội dung |
|---|---|
| `Maps/TestBuilding` | 26 công trình (Blueprint) xếp theo hàng, có nhãn tên, và từ 2026-12-27 thêm 7 chòi hở (`medieval_shelter_README.md`). Vòng thành đặt cách 700 m. Folder Outliner `GD` có 3 actor HDA **sống**, để thử tham số: `GD_Medieval`, `GD_Fortification`, `GD_Shelter` |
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

| Công trình | Tam giác thân, Houdini | Tam giác thân, Unreal | Ngói, Houdini | Ngói, Unreal | Kích thước mesh thân (m) | So sánh |
|---|---|---|---|---|---|---|
| `med_artisan_house` | 9188 | 9188 | 1088 | 1088 | 10.43 x 9.26 x 9.44 | khớp |
| `med_craft_guild_hall` | 5904 | 5904 | 1750 | 1750 | 12.88 x 11.18 x 8.88 | khớp |
| `med_food_shop` | 4416 | 4416 | 598 | 598 | 6.86 x 7.08 x 6.63 | khớp |
| `med_forgehouse` | 8406 | 8406 | 2254 | 2254 | 13.65 x 10.22 x 10.80 | khớp |
| `med_general_store` | 5024 | 5024 | 840 | 840 | 8.66 x 7.87 x 6.83 | khớp |
| `med_herbal_store` | 4288 | 4288 | 600 | 600 | 7.26 x 7.26 x 6.58 | khớp |
| `med_material_storage` | 3488 | 3488 | 960 | 960 | 8.79 x 9.26 x 6.85 | khớp |
| `med_merchant_house` | 11008 | 11008 | 810 | 810 | 7.96 x 7.19 x 9.10 | khớp |
| `med_mixed_shop` | 10380 | 10376 | 1190 | 1190 | 10.16 x 9.90 x 9.55 | thân -4 tam giác |
| `med_normal_house_b` | 10640 | 10640 | 728 | 728 | 8.16 x 7.45 x 9.08 | khớp |
| `med_normal_house_c` | 8020 | 8020 | 720 | 720 | 8.52 x 7.79 x 9.93 | khớp |
| `med_tavern` | 13496 | 13492 | 1796 | 1796 | 13.50 x 9.96 x 9.78 | thân -4 tam giác |
| `med_toolmaker_workshop` | 10780 | 10780 | 1490 | 1490 | 11.25 x 10.55 x 10.18 | khớp |
| `med_weapon_guild` | 11892 | 11892 | 1588 | 1588 | 10.66 x 10.15 x 9.23 | khớp |

Ở `med_tavern` và `med_mixed_shop`, mesh trong Unreal ít hơn 4 tam giác: Unreal bỏ 4 tam giác suy biến khi dựng mesh. Bbox của mesh thân trùng Houdini.

Đã xem bằng ảnh chụp: `RenderTests/TestBuilding/unreal/*.png`. **Chưa kiểm:** Play in Editor, collision, Nanite và LOD. Hai actor `GD_*` chỉ được kiểm qua report (đã cook), chưa ai bấm thử trong Details.

## Checklist requirement

Nguồn: 14 spec `AIAssistent/specs/med_*.md` và `AIAssistent/docs/building_generator.md` (git `31f4150d^`), skill
game-ready, `ThreeDreamGolems/Docs/Art/topology_rules.md`, review 2026-12-13 (`kt_pipeline.md`), các quyết định
2026-12-16 (`todo_master_hip.md`). ✅ đạt, ⚠️ một phần hoặc chưa kiểm, ❌ chưa làm.

### A. 14 nhà theo spec

| Nhà | Footprint (m) | Tầng (m) | Mái | Mặt tiền trước (trệt / lầu) | Phần riêng |
|---|---|---|---|---|---|
| `med_artisan_house` | 6.6 x 8.0 | 3.26 + 2.97 | gable 39.6°, trục ngang mặt tiền | `W0 DA W0` / `W W0 W` | 2 chái xưởng hai bên, cửa vòm đá |
| `med_craft_guild_hall` | 10.6 x 8.9 | 4.45 | gable 37.6°, trục ngang | `W0 DA W0` | 4 tháp góc mái chóp, cổng vòm 2.4 x 3.4, cửa sổ vòm hai bên |
| `med_food_shop` | 5.6 x 5.0 | 3.8 + gác mái | gable 38.7°, trục dọc | `D S S` | dormer, 2 ống khói, mái che sọc |
| `med_forgehouse` | 11.0 x 8.0 | 4.33 + gác lửng | gable 42.5° | `W W0 W0 W`, wing A `DA` | cross gable có vòm lò rèn, tháp khói tròn bằng đá, tháp nhỏ trên nóc, chái bên |
| `med_general_store` | 7.4 x 5.6 | 3.87 + gác mái | gable 35.7° | `W D S S` | dormer, 2 ống khói, 2 mái che |
| `med_herbal_store` | 6.0 x 5.1 | 3.84 | gable 33.7° | `WA S S` | phần tường đá, mái che xanh |
| `med_material_storage` | 5.8 x 8.0 | 3.95 | gable 41.3°, trục ngang | `D` (cửa kho 3.2 x 3.0) | khung gỗ chéo trên nền đá, chái bên trái |
| `med_merchant_house` | 6.7 x 5.8 | 2.94 + 2.79 | gable 39.1° | `W D W` / `W` | dormer, quoin đá, mái nhỏ trên cửa |
| `med_mixed_shop` | 8.4 x 7.3 | 3.36 + 2.62, jetty 0.25 | gable 31.1° | `W D S S` / `W` | dormer, 2 ống khói, mái che đỏ |
| `med_normal_house_b` | 6.9 x 5.7 | 3.87 + 2.75 | gable 28.5° | `W D W` / `W` | quoin đá, tầng trệt đá, mái vải trên cửa |
| `med_normal_house_c` | 6.0 x 5.6 | 4.06 + 2.86 | gable 35.5°, trục ngang, overhang 0.6 | `D WA` / `W W` | ban công, pergola trên cửa, mái vải trên cột |
| `med_tavern` | 10.4 x 7.0 | 3.86 + 2.4 | gable 32.1° | `W W D W W` / `W` | cross gable nông (wing A), chái mái đơn (wing B), ống khói đá lớn, hiên |
| `med_toolmaker_workshop` | 8.8 x 7.6 | 3.2 đá + 2.9 gỗ | gable 31.1° | `W W S S`, wing A `D` | cross gable có biểu tượng bánh răng, mái vải trên cột, chái trái |
| `med_weapon_guild` | 9.4 x 7.8 | 2.96 đá + 2.4 gỗ | gable 28.7° | `DA W S S` / `W` | cửa vòm nhọn, cross gable có cờ, mái che kem |

### B. Bộ phận

| # | Requirement | GĐ 1 |
|---|---|---|
| B1 | Thân theo tầng, jetty, wing (cross gable, chái mái đơn) | ✅ |
| B2 | Module W W0 WA D DA S; cửa và quầy chỉ ở tầng trệt; vòm tròn hoặc vòm nhọn | ✅ (lầu: D, DA, S thành W) |
| B3 | Khung gỗ: cột, xà, đà, thanh chéo, rail dưới bậu (`timber_rail`) | ✅ |
| B4 | Chân tường, quoin (`quoin_h`) hoặc pilaster, band (`band_h`), cornice | ✅ |
| B5 | Mái gable, hip, mái đơn, mái bằng; overhang, verge board, bờ nóc, ngói | ✅ |
| B6 | Dormer | ✅ |
| B7 | Ống khói có lỗ khói thật (`chimney_flue`, `chimney_flue_d`), cap loe ra, cả ống là một khối kín | ✅ |
| B8 | Mái che: tấm mái, mái vải có diềm, pergola; cột dưới mép ngoài, cách nhau tối đa `post_gap`; cắt quanh wing cùng mặt; pergola có dầm đầu cột và đà áp tường | ✅ ⚠️ đà áp tường cho tấm mái, mái vải và thanh chống khi không có cột: chưa làm |
| B9 | Ban công (`med_normal_house_c`): sàn, cột, tay vịn, con tiện, công-xon | ✅ |
| B10 | Tháp: vuông hoặc đa giác, mái chóp hoặc bằng có lỗ khói, cửa sổ theo tầng | ✅ |
| B11 | Giàn gable (king post, collar) | ✅ ⚠️ khung mái đầy đủ (kèo, lati) như kt 1.3: chưa làm |
| B12 | Nội thất vào được | ❌ đợt sau (đã thống nhất 2026-12-20) |
| B13 | Cửa đóng mở được trong game (actor riêng) | ❌ đợt sau |

### C. Luật hình học (review 2026-12-13)

| # | Requirement | GĐ 1 |
|---|---|---|
| C1 | Không có gỗ nằm trong tấm mái | ✅ Dưới mái hiên, cột và đà đầu tường dừng thấp hơn `td·tan(pitch)` + 1 cm. Quoin, pilaster và cornice cũng vậy. Giàn gable nằm trong tam giác, cách mép một bản gỗ |
| C2 | Bậu và lanh tô không chồng lên cột | ✅ `hip_tests`: z-fight nhìn thấy được = 0. Lanh tô dày hơn gỗ 1.5 cm |
| C3 | Cột mái che nằm trong mép mái | ✅ |
| C4 | Ngói không răng cưa ở verge | ✅ Lưới ngói chia đều theo chiều dài mái. ⚠️ Ở valley, ngói của wing chạy vào mái chính (bị che một phần) |
| C5 | Không phần mái nào thò ra trước tường | ✅ |
| C6 | Không mảnh nào lơ lửng | ✅ `hip_tests` `floating` = 0. ⚠️ Không bắt được bộ phận chỉ chạm nhà ở một đầu (như dầm pergola cũ): cần xem ảnh |
| C7 | Mái không cắt qua cửa sổ, cửa, khung, trim | ✅ `roof_cuts_opening` = 0. Mái lean-to giảm độ dốc để mép cao nằm dưới bậu tầng trên (tối thiểu 3°). Cửa sổ dormer cao hơn mặt ngói 4 cm. Biển hiệu quầy hàng nằm dưới mái hiên |
| C8 | Không cửa nào bị chôn trong wing hay bị che | ✅ `blocked_openings` = 0 |
| C9 | Không z-fight nhìn thấy được giữa hai bộ phận | ✅ `zfight` = 0. Cột mái che lùi 2 cm vào trong diềm vải và dầm. Ống khói rộng thêm 6 mm, tháp thêm 3 mm (để đầu viên ngói không trùng mặt) |

### D. Game-ready và topology

| # | Requirement | GĐ 1 |
|---|---|---|
| D1 | Mỗi bộ phận là khối kín, manifold (kính và cánh cửa là tấm kín 2 và 5 cm) | ✅ `qa_open` = `qa_nonmanifold` = 0 cho cả 14 nhà |
| D2 | Không có mặt diện tích 0, không có điểm NaN | ✅ `qa_zero_area` = `qa_nonfinite` = 0 |
| D3 | Bevel thật trên các part `bevel_parts` (mặc định timber, frame, trim), tắt được | ✅ |
| D4 | Không scale sau bevel | ✅ (bevel ở FINISH, sau mọi Copy to Points) |
| D5 | UV theo mét: `uv_tile` 2 m, gỗ `uv_tile_wood` 1 m; normal cusp 30° | ✅ |
| D6 | `mat_id`, `unreal_material` trên prim | ✅ |
| D7 | Ngói là instance trong Unreal | ✅ Export Mode Unreal: output 1, `unreal_instance` = Tile Mesh |
| D8 | QA trong `finish/OUT_QA`, cổng = 0 | ✅ |
| D10 | Không có n-gon lõm | ✅ `qa_concave` = 0. FINISH chia n-gon lõm (Divide, convex) rồi bỏ mặt diện tích 0 |
| D11 | UV không bằng 0, không bị kéo giãn | ✅ `hip_tests`: `zero_uv` = 0, `uv_stretch` = 0 |
| D9 | `eid` và seed ổn định | ⚠️ Không có ngẫu nhiên nào trong generator. `eid` chưa có (chỉ cần khi có override theo phần tử) |

### E. Network và HDA

| # | Requirement | GĐ 1 |
|---|---|---|
| E1 | Mỗi module một network box, đọc qua `IN*`, xuất qua `OUT*` | ✅ |
| E2 | Không có `;` trong comment của box (script kiểm), có sticky README | ✅ |
| E3 | Không có số ma thuật | ⚠️ Mọi kích thước bộ phận là tham số. Vài hằng nhỏ còn trong node: dày kính 2 cm, cánh cửa 5 cm, header 0.2 x 0.1, dày mái dormer 0.08 |
| E4 | Không còn warning ở node | ✅ 0 warning khi cook 14 nhà |
| E5 | Một HDA cho Unreal, tên tham số ổn định, chọn preset trong HDA, chạy được không cần hip | ✅ Đã thử nạp riêng file `.hda` (như Houdini Engine): OnCreated áp `med_tavern`, menu có 14 nhà, không lỗi |

## Kết quả (2026-12-20, cook bằng hython)

| Nhà | Tam giác thân | Ngói (instance) | Tam giác Preview | Kích thước X x Y(cao) x Z (m) | QA |
|---|---|---|---|---|---|
| artisan_house | 9 156 | 1 024 | 54 212 | 10.43 x 9.46 x 9.26 | 0 |
| craft_guild_hall | 5 872 | 1 680 | 79 792 | 12.88 x 9.02 x 11.18 | 0 |
| food_shop | 4 384 | 598 | 30 696 | 6.86 x 6.63 x 7.11 | 0 |
| forgehouse | 8 254 | 2 136 | 102 238 | 13.65 x 10.80 x 10.25 | 0 |
| general_store | 4 992 | 780 | 39 312 | 8.66 x 6.83 x 7.90 | 0 |
| herbal_store | 4 256 | 600 | 30 656 | 7.26 x 6.58 x 7.29 | 0 |
| material_storage | 3 456 | 960 | 45 696 | 8.83 x 7.00 x 9.26 | 0 |
| merchant_house | 10 976 | 756 | 44 240 | 7.96 x 9.10 x 7.22 | 0 |
| mixed_shop | 10 344 | 1 190 | 62 704 | 10.16 x 9.55 x 9.93 | 0 |
| normal_house_b | 10 608 | 672 | 40 176 | 8.16 x 9.08 x 7.47 | 0 |
| normal_house_c | 8 120 | 720 | 39 800 | 8.55 x 9.93 x 7.79 | 0 |
| tavern | 13 220 | 1 716 | 88 724 | 13.49 x 9.78 x 9.99 | 0 |
| toolmaker_workshop | 10 628 | 1 420 | 73 108 | 11.25 x 10.18 x 10.58 | 0 |
| weapon_guild | 11 740 | 1 484 | 77 036 | 10.66 x 9.23 x 10.17 | 0 |

Bảng đo sau lần sửa theo bộ test (2026-12-20). `hip_tests`: 14/14 `pass`. Z dài thêm 3 cm ở 9 nhà vì pergola và mái che
có thêm dầm, hoặc vì cột lùi vào.

So với baseline GĐ 0 (hip 2026-12-17):
- X và Z giữ nguyên (lệch tối đa 1 cm).
- Y lệch không quá 3 cm, trừ `craft_guild_hall`: 9.07 → 8.88 m. Bản cũ để hàng ngói cuối nhô quá nóc; bây giờ ngói dừng ở nóc. Spec ghi đỉnh gable 8.5 m, tháp góc 7.8 m.
- Open edge 4–132 → 0. Mặt diện tích 0 (tối đa 294) → 0. Warning 3 → 0 mỗi nhà.
- Tam giác thân giảm vì ngói tách ra thành instance: mỗi viên 44 tam giác (đã bevel). Ở Export Mode Preview, ngói gộp vào mesh.

Ảnh kiểm tra (viewport OpenGL, `Cd` của tab Look): `TDGAssets/UnrealEngine_Render/RenderTests/TestBuilding/houdini/medieval_front.png`
và `medieval_back.png`.

**Chưa kiểm:**
- chưa mở bằng Houdini GUI;
- chưa so với concept từng nhà ở góc chính diện;
- chưa vào Unreal (GĐ 3).

## Lịch sử

| Ngày | Cái gì | Cũ → mới | Vì sao |
|---|---|---|---|
| 2026-12-20 | GĐ 0 | baseline và checklist | kế hoạch một hip, chủ dự án duyệt |
| 2026-12-20 | GĐ 1: hip dựng bằng `build_medieval.py` | subnet `/obj/medieval/generator` (277 node, preset trong user data, xuất FBX) → `tdg::medieval_building::1.0` và 13 module `tdg::med_*` nhúng trong hip, preset trong HDA, ngói là instance, QA trong hip | một hip cho mỗi loại công trình, một HDA cho Unreal |
| 2026-12-20 | Sửa theo checklist | kính và cửa: mặt đơn → tấm kín; mặt diện tích 0 → bỏ, verge và bờ nóc chỉ dựng khi bề rộng > 0; ống khói: hộp + nắp chồng nhau → một khối kín có cap loe và lỗ khói; đỉnh mái chóp được hàn; mái tháp cắm 5 cm vào thân (hết mặt trùng nhau); gỗ, quoin, cornice dưới mái hiên được hạ xuống; thêm quoin, band, ban công, giàn gable, vòm nhọn, `roof_axis` Auto, cột mái che theo `post_gap`, bevel | checklist B, C, D |
| 2026-12-20 | GĐ 3: Unreal | → Export Mode 2 (Kits) cho Houdini Engine bake mesh kit; Cd đổi sang vertex; output 2 chỉ có ở Export Mode 0; màu mái theo instance (custom data 0..2); file `.hda` cho Unreal chỉ còn một định nghĩa; map `/Game/TestBuilding/Maps/TestBuilding`, `BP_TB_<preset>`, kit, material | GĐ 3 của kế hoạch |
| 2026-12-20 | GĐ 4–5 | data của pipeline cũ đã xoá (Kingdom dùng `BP_TB_*`); AGENTS.md, quy chuẩn (bản sửa đổi 2026-12-20), ART_MILESTONES cập nhật | kế hoạch một hip xong |
| 2026-12-20 | Script build chuyển chỗ | `Tools/houdini_build/` (trong git) → `AIWorkspace/houdini_build/` (local, git-ignore), rule AI vào `AIWorkspace/AGENTS.md` | chủ dự án: không commit phần của AI |
| 2026-12-20 | Sửa theo review ảnh Unreal | đỉnh hồi hở → verge board kéo tới đỉnh và cắt tại mặt phẳng giữa, hàng ngói cuối dừng ở nóc, bờ nóc = viên úp 45° vật liệu ngói; verge ở đầu sau cross gable (nằm trong mái chính) → bỏ; khoảng hở với wing tính theo bề rộng thật của module (biển hiệu quầy hàng lộ cạnh wing); mái che rộng hơn wing → cắt quanh wing (phần trước treo trên wing, mép ngoài thẳng hàng); pergola → dầm đầu cột + đà áp tường; dormer → nóc thấp hơn nóc chính ≥ 0.3 m, không vượt nóc. Texture: gạch/vữa stylized | review của chủ dự án |
| 2026-12-20 | Bộ test khôi phục từ lịch sử git (`AIWorkspace/tests`, local) | QA cũ (qa_gate, meshqa, topoqa, check_roof_poke, check_timber) viết lại cho pipeline một hip. Lỗi tìm thấy và đã sửa: mái lean-to cắt bậu cửa tầng trên → giảm độ dốc; cửa sổ dormer lún vào ngói → nâng lên trên mặt ngói 4 cm; biển hiệu quầy hàng chìm vào mái hiên → thấp xuống; diềm vải và dầm trùng mặt với cột mái che → cột lùi 2 cm; lanh tô trùng mặt với gỗ → dày hơn gỗ; đầu ngói trùng mặt ống khói, tháp → rộng thêm 6 mm, 3 mm; n-gon lõm (tường quanh lỗ cửa) → chia convex, có thêm `qa_concave` trong OUT_QA | chủ dự án: khôi phục test và rule, sửa lỗi còn sót |
