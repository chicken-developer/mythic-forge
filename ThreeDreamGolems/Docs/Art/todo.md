# TODO: chuyển tường thành sang HDA theo quy chuẩn (bắt đầu 2026-12-15)

Kế hoạch đầy đủ đã thống nhất ngày 2026-12-14. Mỗi bước làm xong thì: so sánh với bản trước (regress), chủ dự án mở xem trong
Houdini, ghi một dòng vào `ThreeDreamGolems/Docs/Art/changelog/<asset>.md`, commit lên `master`, rồi **dừng chờ duyệt** mới
sang bước sau.

## Quyết định của chủ dự án (2026-12-14)

| Câu hỏi | Chọn |
| --- | --- |
| Ai làm | Assistant làm bằng hython từng bước; chủ dự án duyệt và mở xem sau mỗi bước |
| Namespace | `kt::fort_*` (chung `kt` với nhà) |
| Standards | Dùng chung ngay với nhà: chuyển ra `TDGAssets/Houdini/_shared/standards/`, sửa cả HDA của nhà |
| Đường vào Unreal | Houdini Engine + bake + Blueprint như nhà |
| Kit | Toàn bộ: corbel, finial, cánh cửa, đai sắt, khung lỗ châu mai |

## Trước khi bắt đầu mỗi phiên

- [ ] Houdini đang không mở `fortification_master.hip`, `medieval_building_master.hip` hay các hip kit (`Get-Process houdini*`).
- [ ] `git status` sạch, đang ở `master`.
- [ ] Đọc lại `ThreeDreamGolems/Docs/Art/fortification_generator.md` và `QUY_CHUAN_PIPELINE_BUILDING.md` (mục 2, 3, 6).

## Đã tìm hiểu (2026-12-14, đọc trong hython, không sửa gì)

- `/obj/fortification/generator`: subnet có 133 node con, 18 network box (module), 121 tham số trên 9 tab
  (Fortification, Piece, Wall, Parapet, Tower, Gate, Watchtower, Ring, Look).
- Ngoài subnet, trong hip còn: `/obj/fortification` (`OUT`, chuỗi `game_*`, `OUT_GAME_FBX`), `/obj/fortification_game_fbx`,
  `/obj/fortification_ring` (Add SOP `wall` / `towers` / `gates` + `OUT_*`), `/out/export_fortification_game`,
  8 material `/mat/M_<mat_id>`.
- Code của tab Fortification nằm trong code Python của hip (`fort_dir`, `fort_apply`, `fort_save`, `fort_export`,
  `fort_export_all`). Preset dùng khoá `parms`.
- Tab Look trùng với số liệu đã có trong `standards.json` của nhà: `uv_tile` 2.0 = `uv.tiling_m_per_uv`,
  `uv_tile_wood` 1.0 = `uv.grain_m_per_uv`, `bevel_angle` 35 = `kit.soft_angle_deg`. Riêng của tường thành:
  `bevel_w` 0.06, `dirt_h` 1.5, các màu `col_*` (stone, trim, paving, timber, metal, roof, door, dark).
- Những chỗ trong HDA của nhà đọc `data_root/standards/...` (phải sửa khi chuyển standards ra `_shared`):
  - `kt_med_house` PythonModule: `standards()` (dòng 42), `palette_looks()` (dòng 51)
  - `kt_kit_place` Contents.mime dòng 357 (Python SOP `manifest_read`)
  - `kt_ridge` Contents.mime dòng 596, `kt_roof` Contents.mime dòng 399
  - các hip kit trong `medieval_building/kit/source/` (`ridge_clay_blockout.hip`, `roof_tile_plain_blockout.hip`,
    có thể cả `med_town_blockout.hip`): code Python của hip đọc `$HIP/../../../data/standards/...`
- `Contents.mime` của HDA dạng thư mục là MIME multipart (phân cách bằng boundary, không ghi độ dài), nhưng vẫn nên
  sửa qua Houdini (cài HDA, Allow Editing of Contents, sửa parm, `definition.updateFromNode()`, lưu) thay vì sửa text.
  Thử trước trên một bản copy để chắc Houdini lưu lại đúng dạng thư mục.
- Lỗi nhỏ đã thấy: `presets/fort_ring_kingdom.json` vẫn ghi `"img_refs/Map.jpg"` → `TDGAssets/Refs/Map.jpg` (đã sửa 2026-12-15).
- Script hython dùng hôm qua (ngoài repo, có thể dùng lại):
  `C:\Users\quynh\.gemini\antigravity\brain\a3960dc5-0547-49f7-b9ee-367239d57588\scratch\`
  (`dump_fort.py`, `fort_dump.json`, `check_med_house.py`, `make_med_hip.py`, `fix_fort_hip.py`).
- hython: `E:\SideFX\Houdini 22.0.368\bin\hython.exe`, license Commercial. "Save Operator Definitions to Hip File"
  đã tắt từ 2026-12-15 (trước đó hip nào có HDA cũng lưu kèm bản sao HDA).

## Bước 1: standards dùng chung và data của tường thành

- [x] **Baseline regress** (chỉ đọc): cook 12 mảnh của `fortification_master.hip` và 14 nhà của
      `medieval_building_master.hip`. Ghi số tam giác, bounding box, các bộ đếm `qa_*` và một hash hình học
      (vị trí điểm làm tròn rồi sắp xếp) vào `scratch/baseline_*.json`.
- [x] Tạo `TDGAssets/Houdini/_shared/standards/`. `git mv` `standards.json` và `palettes.json` từ
      `medieval_building/data/standards/` sang đó.
- [x] `standards.json`: tăng `standards_version` 4 → 5, thêm phần `fortification` (`bevel_m` 0.06, `dirt_h_m` 1.5,
      `unreal.content_root` `/Game/Fortification`…). Không chép số đã có (uv, bevel angle).
- [x] `palettes.json`: thêm palette `fortification` với 8 mã vật liệu, lấy màu `col_*` làm `base` / `preview`.
- [x] Sửa các chỗ đọc standards của nhà (danh sách ở trên) sang `<data_root>/../../_shared/standards/`. Nên viết một hàm
      `standards_root()` trong PythonModule. Sửa HDA qua Houdini, rồi kiểm tra `git diff` chỉ đổi đúng các dòng đó.
- [x] Sửa code Python của các hip kit đọc standards (hython: `hou.setSessionModuleSource`, lưu).
- [x] `fortification/presets/` → `fortification/data/presets/` (`git mv`), đổi sang mẫu 3.5 của quy chuẩn:
      `piece_id`, `archetype` (`kt::fort_piece::1.0`), `seed`, `params` (chỉ giá trị khác mặc định), `label`,
      `concept`, `ref_kind`, `notes`. Sửa đường dẫn concept của `fort_ring_kingdom`.
- [x] Code Python của `fortification_master.hip`: `fort_dir()` → `$HIP/data/presets`, đọc `params` (vẫn chấp nhận
      `parms`), `fort_save()` ghi theo mẫu mới, help của tham số `piece`.
- [x] **Regress**: 12 mảnh và 14 nhà giống hệt baseline.
- [x] Cập nhật `.gitattributes` nếu cần. Cập nhật `kt_pipeline.md`, `fortification_generator.md`, `AGENTS.md`
      (thư mục `_shared`). Changelog: `kt_med_house.md`, `kt_kit_place.md`, `kt_pipeline.md`, `fortification_master.md`.
- [x] Commit, dừng chờ duyệt.

Kết quả bước 1 (2026-12-15, làm trong Houdini GUI qua Python Shell, không dùng hython):

- Baseline và regress lưu ngoài repo, trong scratchpad của phiên (`baseline_*_{before,after}.json`): 14 nhà và 12 mảnh
  giống hệt (số điểm, prim, tam giác, bbox, hash vị trí, `qa_*`; với nhà cả đầu ra kit khi bật Allow Unapproved Kits).
- Đầu ra 1 (kit cho Unreal) của cả 14 nhà báo lỗi từ trước: kit `roof_tile_plain` có trạng thái `wip`, HDA chỉ
  nhận kit `approved` khi Allow Unapproved Kits tắt. Không đổi ở bước này.
- Preset: các khoá bằng mặc định bị bỏ (`kind` 0 của 4 mảnh tường, `tower_h` 15, `crenel_w` 1.0); `seed` = 0 = mặc định
  của tham số Seed. `fort_save` ghi lại 12 preset y hệt.
- `.gitattributes`: không cần đổi. `med_town_blockout.hip` không đọc standards, không đổi.
- Palette `fortification` thừa kế `town`; `paving` và `dark` không có trong `town` nên chỉ có `preview` / `base`.
- Chủ dự án mở xem trong Houdini: chưa.

## Bước 2: archetype HDA `kt::fort_piece::1.0`

- [x] Create Digital Asset từ `/obj/fortification/generator`, giữ nguyên 18 module, 121 tham số và các help text.
      Lưu thành thư mục `fortification/otls/kt_fort_piece.hda/`.
- [x] Thêm tham số `data_root` / `preset_file` / Reload Data giống `kt_med_house`. Chuyển `fort_*` vào PythonModule của HDA,
      đọc preset từ `data_root/presets`. Số liệu chung đọc từ `_shared/standards`.
- [x] README sticky trong HDA: input, output, tham số chính, phiên bản. Không dùng dấu `;` trong comment của network box.
- [x] Thêm `Houdini/fortification/otls/*.hda/** -text` vào `TDGAssets/.gitattributes`.
- [x] **Regress**: 12 mảnh giống hệt bước 1 (số tam giác bằng bảng trong tài liệu, bbox, `qa_*` = 0).
- [x] Commit, dừng chờ duyệt.

Kết quả bước 2 (2026-12-15, Houdini GUI, Python Shell):

- `/obj/fortification/generator` giờ là node `kt::fort_piece::1.0`; HDA ở `fortification/otls/kt_fort_piece.hda/`
  (dạng `hotl -t`, giống các HDA của nhà). Mạng bên trong giữ nguyên (177 node, 18 box). 122 tham số = 121 cũ + Data Root.
- Không thêm `preset_file`: tham số `piece` (menu các file trong `<Data Root>/presets`) đã làm việc đó; nút
  `Reload From Preset File` là Reload Data. Code `fort_*` ở PythonModule, hip chỉ còn một docstring trỏ tới HDA.
- Tab Look: mặc định là biểu thức đọc `_shared/standards` (`uv`, `kit.soft_angle_deg`, `fortification`, palette
  `fortification`). Regress tìm ra một lỗi (giá trị preset không ghi đè được biểu thức: `fort_watchtower` mất
  `bevel_w` 0.04), đã sửa trong `fort_apply` trước khi commit.
- Regress: 12 mảnh giống hệt bước 1 và baseline đầu; `fort_save` ghi lại 12 preset không đổi.
- Còn tham chiếu ra ngoài HDA: Kind Ring đọc `/obj/fortification_ring/OUT_*` của hip (bước 4 thay bằng layout).
  Nút Export gọi ROP `/out/export_fortification_game` của hip.
- Chủ dự án mở xem trong Houdini: chưa.

## Bước 3: tách thành component L1

Mỗi lần tách một component rồi chạy regress ngay. Thứ tự đề xuất:

- [x] `kt::fort_finish` (ASSEMBLE, BEVEL, FINISH, PUBLISH, QA)
- [x] `kt::fort_plan` (PLAN, PATHS, GATE_PLAN)
- [x] `kt::fort_wall` (WALL, WALL_EDGES)
- [x] `kt::fort_mass` (CUTTERS, MASS)
- [x] `kt::fort_parapet` (PARAPET)
- [x] `kt::fort_top` (TOP_PLAN, BELFRY)
- [x] `kt::fort_gate` (GATE)
- [x] `kt::fort_blocks` (BLOCKS; sẽ thay bằng `kt::kit_place` ở bước 5)
- [x] Archetype chỉ còn ghép các component. Regress giống hệt bước 2. Commit, dừng chờ duyệt.

Kết quả bước 3 (2026-12-15, Houdini GUI, Python Shell):

- 8 component `kt::fort_*::1.0` trong `fortification/otls/kt_fort_<name>.hda/` (dạng `hotl -t`), node chép nguyên,
  mỗi module một box như cũ. Dây qua ranh giới thành input / output; tham số đọc qua `ch("../x")` thành tham số cùng
  tên trên component, nối `ch("../x")` về archetype.
- Khác kế hoạch: Merge `asm_merge` (6 đầu vào, subnet SOP chỉ có 4) ở lại archetype, `kt::fort_finish` nhận kết quả
  merge. Module RING ở lại archetype tới bước 4. Archetype giữ null `OUT_QA` (đầu ra 1 của finish).
- Regress sau từng component và cuối cùng (GUI sau khi nạp lại, và hython mới từ đĩa): 12 mảnh giống hệt baseline đầu.
  Regress bắt được 2 dây Merge bị mất khi tách (`blk_points` 1, `cut_points` 1), đã nối lại trước khi commit;
  một kiểm tra so toàn bộ dây với bản bước 2 chạy sau mỗi lần tách.
- `dirt_h` và `seed` của tab Look không node nào đọc.
- Chủ dự án mở xem trong Houdini: chưa. Duyệt bước 1, 2, 3: 2026-12-15.

## Tạm dừng 2026-12-15, làm tiếp bước 4-6 vào phiên sau

- Đã push tới `3e6e15b2` (2026-12-15).
- Houdini và Unreal (TDKProps, đang thu nhỏ) để mở sau phiên; đóng chúng trước khi bắt đầu bước 4 (xem "Trước khi
  bắt đầu mỗi phiên").
- Baseline của bước 1-3 nằm trong scratchpad của phiên này (mất khi phiên đóng): bước 4 lấy baseline mới từ
  `fortification_master.hip` trước khi đổi. Số tam giác vẫn là bảng trong `fortification_generator.md`.
- Công cụ tách component và kiểm tra dây (scratch) chỉ dùng cho bước 3; bước 4 cần `kt::fort_ring` mới, đọc
  `data/layout/fort_ring.json`, thay box RING và ba Object Merge trong archetype.

## Bước 4: vòng thành là layout (L4)

- [x] `/obj/fortification_ring` → `fortification/data/layout/fort_ring.json` (tường 21 đỉnh, 12 tháp, 4 cổng, kiểu cổng).
- [x] Component `kt::fort_ring` đọc file đó. Preset `fort_ring_kingdom` trỏ tới layout.
- [x] Regress: vòng thành 94.588 tam giác, giống hệt. Commit, dừng chờ duyệt.

## Bước 5: kit

- [x] `fortification/data/kit/kit_manifest.json` (hoặc gộp vào manifest chung, quyết định khi làm):
      `fort_corbel`, `fort_finial`, `fort_door_leaf`, `fort_strap`, `fort_slit_frame`, trạng thái `blockout`.
- [x] Houdini xuất khối thô vào `fortification/kit/source/<kit_id>/`. Maya/Blender làm tay (chủ dự án).
      Export vào `fortification/kit/export/<kit_id>/`.
- [x] Đặt kit bằng socket (`kt::kit_place` hoặc component riêng). Tăng phiên bản minor. Ảnh so sánh trước/sau.
- [x] Commit, dừng chờ duyệt.

Kết quả bước 4 và 5 (2026-12-15, Houdini GUI): xem `fortification_generator.md` (The ring, Kits) và changelog
`kt_fort_piece.md`, `kt_fort_ring.md`, `kt_fort_sockets.md`, `kt_fort_kit_place.md`, `fort_kit_blockout.md`. Kit dùng
component riêng `kt::fort_kit_place` (kit của tường thành khớp hộp socket, `kt::kit_place` của nhà chỉ kéo theo X); manifest
riêng `fortification/data/kit/kit_manifest.json`. Maya / Blender cho 5 kit: chưa làm (việc của chủ dự án); FBX export hiện
là blockout.

## Bước 6: Unreal (Houdini Engine)

- [x] HDA vào `/Game/Fortification/HDA/`, cook từng mảnh, bake, Blueprint `BP_KT_<piece>` (giống `BP_KT_<id>` của nhà).
- [x] Chỉ xoá các mesh FBX cũ trong `/Game/Fortification/<piece>` khi chủ dự án đồng ý (xoá 2026-12-16, cùng 12 actor của
      `L_Fortification_Review`; `MI_<piece>_*` giữ lại).
- [x] `fortification_master.hip` làm lại theo mẫu `medieval_building_master.hip` (mỗi mảnh một object).
- [x] Kiểm tra trong Unreal: số tam giác khớp, nhìn ở ba khoảng cách. Cập nhật tài liệu. Commit.

Kết quả bước 6 (2026-12-15): 12 Blueprint `/Game/Fortification/Pieces/BP_KT_<piece>` khớp Houdini (tam giác thân,
instance từng kit, vật liệu), map `L_Fortification_Pieces`, ảnh `RenderTests/Fortification/unreal_hda/`. Chi tiết và cách
cook lại: `fortification_generator.md`, mục Houdini Engine. Unreal crash một lần (bake gọi lồng trong tick), đã sửa cách
chạy, không mất asset. Hip `fortification_master.hip`: mỗi mảnh một object (giữ `/obj/fortification` để sửa preset và xuất
FBX).

Chủ dự án quyết 2026-12-16: xoá `/obj/fortification_ring` và các mesh FBX cũ (đã làm). Còn chờ: xem / duyệt bước 4-6; Maya
cho 5 kit (FBX hiện là blockout); giữ hay xoá `MI_<piece>_*` và phần còn lại của `L_Fortification_Review`; các mảnh trong
`L_Fortification_Pieces` đang lơ lửng (map mẫu chỉ có một mảng sàn nhỏ).

## Việc còn tồn từ 2026-12-14

- [x] `git push` các commit hôm nay: `17d2102c`, `79035dce`, `f26a4804`, `614f0ad9` (đã có trên `origin/master`,
      kiểm tra 2026-12-15).
- [x] Mở `medieval_building_master.hip` và `fortification_master.hip` trong Houdini GUI để xem bằng mắt (2026-12-15):
      14 nhà cook không lỗi / cảnh báo, HDA lấy từ `otls/` (bản nhúng trong hip không dùng); 12 mảnh tường thành
      cook không lỗi, `qa_*` = 0, số tam giác đúng bảng của `fortification_generator.md`. Nhìn: 14 nhà, cổng chính,
      vòng thành. Chưa xem từng mảnh còn lại và chưa xem trong Unreal.
- [x] Unreal: đường dẫn file gốc để Reimport của các mesh `/Game/KinhThanh/Kit/...` vẫn là `Assets/kit/export/...`
      → `TDGAssets/Houdini/medieval_building/kit/export/...` (Asset Details → Source File). Xong 2026-12-15: 31 mesh,
      không reimport; không asset nào khác trong `Content/` trỏ tới đường dẫn cũ của repo.
- [x] `houdini.env` và `packages/` (`OneDrive/Documents/houdini22.0`) không trỏ tới đường dẫn nào của repo; HDA chỉ
      được tìm qua `$HIP/otls` (kiểm tra 2026-12-15).
- [x] Sticky / ghi chú còn nhắc `AIAssistent/`, `Assets/data` trong HDA, và "presets/fortification" trong sticky của
      `fortification_master.hip` (sửa trong Houdini 2026-12-15): README sticky của `kt_med_house`, `kt_tower_cap`,
      `kt_wall_storeys`, `kt_kit_place` (`tools/houdini/kit_preview.py`), docstring PythonModule của `kt_med_house`,
      sticky của `/obj/fortification/generator`. Changelog từng asset.
- [x] Hip phình to vì "Save Operator Definitions to Hip File" đang bật: chủ dự án chọn tắt (2026-12-15). Tuỳ chọn đã
      tắt (`hopmanager.pref` `SaveToHipFile := 0`), bỏ các định nghĩa nhúng và lưu lại: `fortification_master.hip`
      19,5 MB → 0,9 MB, `medieval_building_master.hip` 18,4 MB → 0,5 MB; cook lại giống hệt. Các hip kit trong
      `kit/source/` chưa lưu lại.
- [x] `TDGAssets/.gitignore`: luật Maya / ZBrush theo thư mục mới (`Zbrush_Maya/`, nguồn kit trong
      `medieval_building/kit/source/`); chú thích cũ (`Assets/Maya`, `hb.py`, `AIAssistent/snapshots`) đã sửa
      (2026-12-15).
