# fortification.hip: README

> **Trạng thái: GĐ 0 (2026-12-20).** File này mới có checklist requirement và baseline. Các mục "Cấu trúc network",
> "Bảo trì" và "Nâng cấp" sẽ được viết ở GĐ 2 và GĐ 5, sau khi hip được dựng lại bằng script Python.

## Mục tiêu (chủ dự án duyệt 2026-12-20)

- **Một hip duy nhất** cho tường thành, tháp, cổng, tháp canh và vòng thành: `TDGAssets/Houdini/fortification.hip`.
  Hip không đọc file nào bên ngoài.
  - Đã lưu trong hip: preset, standards, palette, kit manifest, layout vòng thành.
  - Kit: dựng procedural trong hip (thay cho bản preview đang nằm trong Stash).
  - Các component: thành HDA con nhúng trong hip.
- **Style như các project Houdini làm tay:** VEX cho luật và attribute, SOP cho hình (Sweep, PolyExtrude, Boolean,
  Copy to Points, PolyBevel).
- **Một HDA** `tdg::fortification` xuất từ hip cho Unreal. Có menu preset để GD chỉnh tham số.
- Ban đầu hip được dựng bằng script hython trong `Tools/houdini_build/`. Khi đã ổn định thì sửa tay và bỏ script.

## Checklist requirement

Nguồn:
- `ThreeDreamGolems/Docs/Art/fortification_generator.md`: quyết định của chủ dự án ngày 2026-11-29, các convention và luật;
- `ThreeDreamGolems/Docs/Art/todo.md` (bước 1–6);
- concept `TDGAssets/Refs/fortification_refs/` (sheet 01 và 11);
- `topology_rules.md`.

### A. Các mảnh

| Preset | Loại | Kích thước X x Y(cao) x Z (m) | Tam giác (có kit) |
|---|---|---|---|
| `fort_wall_straight` | Tường thẳng | 24.0 x 10.9 x 4.55 | 796 |
| `fort_wall_corner` | Tường góc 90° | 16.3 x 10.9 x 16.3 | 1 116 |
| `fort_wall_crenel` | Tường răng cưa 12 m | 12.0 x 11.2 x 4.55 | 412 |
| `fort_wall_ramp` | Tường dốc, lối đi hạ 4.5 m trên 20 m | 20.0 x 10.9 x 4.55 | 732 |
| `fort_wall_tower_high` | Tháp tường cao | 8.5 x 20.9 x 8.5 | 2 992 |
| `fort_tower_high` | Tháp cao | 8.0 x 18.9 x 8.0 | 2 384 |
| `fort_tower_low` | Tháp thấp | 8.0 x 13.4 x 8.0 | 1 728 |
| `fort_tower_round` | Tháp tròn 24 cạnh | 17.0 x 16.9 x 17.0 | 4 956 |
| `fort_gate_main` | Cổng chính: nhà cổng, 2 tháp hai bên, cửa lưới sắt, cột gỗ | 27.2 x 17.0 x 8.61 | 6 890 |
| `fort_gate_side` | Cổng phụ | 11.6 x 13.5 x 6.83 | 2 526 |
| `fort_watchtower` | Tháp canh (sheet 11) | 8.8 x 18.12 x 8.8 | 6 178 |
| `fort_ring_kingdom` | Vòng thành: 12 tháp tròn, 3 cổng chính, 1 cổng phụ, tường 21 đỉnh | 491.0 x 25.5 x 433.5 | 106 108 |

Bảng trên là đích regress: sau khi dựng lại, các con số phải giữ nguyên, trừ khi có thay đổi chủ ý và được ghi lại.

### B. Luật

| # | Requirement | Hip hiện tại |
|---|---|---|
| B1 | Mét, Y lên. Mảnh đứng ở gốc toạ độ, mặt ngoài thành hướng +Z. Đường tâm tường đi với mặt ngoài ở bên phải | ✅ |
| B2 | Tỉ lệ: tường cao 9 m, dày 4 m; tháp tròn 16 m; lối qua cổng 10 m | ✅ |
| B3 | Lối đi trên tường đi được: lan can trong, đoạn nối dốc, hành lang xuyên tháp nơi tường gặp tháp | ✅ |
| B4 | Cửa lưới sắt và cột gỗ ở cổng, cửa tháp canh. Không dựng cờ, chuông, chậu lửa, cây, đá | ✅ |
| B5 | Tường phẳng và texture tiling: hình học chỉ tạo silhouette | ✅ |
| B6 | Mỗi bộ phận là một khối kín, cắm vào nhau với độ chồng thật, **không** hàn thành một vỏ (không có chuỗi weld) | ✅ |
| B7 | Răng cưa: số nguyên ô trống và răng giữa hai góc; có một khối ở mỗi góc và đầu tự do; tháp tròn chia đều | ✅ |
| B8 | Độ cao lấy từ attribute (`h`, `ground`), nên cùng network dựng được tường bằng, tường dốc, tường trên nền lồi lõm | ✅ |
| B9 | Kit: corbel, finial, đai sắt, cánh cửa, khung lỗ châu mai. Mỗi kit vừa một hộp socket | ⚠️ hiện là preview lưu trong Stash (blockout); phải dựng procedural trong hip |
| B10 | Export Mode 0: kit nằm trong mesh. Mode 1: điểm instance có `unreal_instance` | ✅ |

### C. Game-ready và network

| # | Requirement | Hip hiện tại (baseline) |
|---|---|---|
| C1 | `qa_*` = 0 (open, non-manifold, inverted) | ✅ open 0, non-manifold 0 trên cả 12 mảnh |
| C2 | Không có mặt diện tích 0 | ⚠️ ring 2, watchtower 3 |
| C3 | Không còn warning ở node | ⚠️ 4 mảnh tường: `plan/plan_slit_attribs/attribute1` có pattern rỗng |
| C4 | Mỗi module một box, có null `OUT_<MODULE>`, không có `;` trong comment của box | ✅ |
| C5 | Python SOP (8 cái) và code trong `hou.session` phải đổi sang dạng HDA chạy được trong Houdini Engine, không phụ thuộc session của hip | ❌ |
| C6 | Một HDA cho Unreal, preset chọn trong HDA | ❌ hiện xuất FBX; HDA cũ `kt::fort_piece` sẽ bị xoá ở GĐ 4 |

## Baseline (hython, bản copy của hip, 2026-12-20)

12 / 12 mảnh cook không lỗi. Số tam giác và kích thước trùng với bảng A, tức trùng `kt::fort_piece` 1.2 có kit.
Các mảnh khác tường không có warning.

Network của hip hiện tại: subnet `/obj/fortification/generator` có 189 node, 55 wrangle (1 191 dòng VEX),
8 Python SOP, 137 tham số. Data lưu trong user data: `preset/<piece>` (12), `data/standards/*.json`,
`data/kit/kit_manifest.json`, `data/layout/fort_ring.json`.
