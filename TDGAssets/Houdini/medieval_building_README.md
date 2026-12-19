# medieval_building.hip: README

> **Trạng thái: GĐ 0 (2026-12-20).** File này mới có checklist requirement và baseline. Các mục "Cấu trúc network",
> "Bảo trì" và "Nâng cấp" sẽ được viết ở GĐ 1 và GĐ 5, sau khi hip được dựng lại bằng script Python.

## Mục tiêu (chủ dự án duyệt 2026-12-20)

- **Một hip duy nhất** cho 14 nhà medieval: `TDGAssets/Houdini/medieval_building.hip`. Hip không đọc file nào bên
  ngoài. Preset, standards, palette và kit đều nằm trong hip. Các HDA con được nhúng (embedded) trong hip.
- **Style như các project Houdini làm tay** (tham khảo khoá học `AllHipFIles`):
  - VEX chỉ dùng cho dữ liệu và quyết định (điểm, attribute, group).
  - Hình được dựng bằng SOP: PolyExtrude, Copy to Points, For-Each, PolyBevel, Sweep, Boolean.
  - Mỗi bộ phận là một HDA con có input.
  - Topology liền ngay từ đầu, không dùng chuỗi weld bằng Boolean union.
- **Một HDA** `tdg::medieval_building` xuất từ hip cho Unreal (Houdini Engine). Có menu preset để GD chỉnh tham số.
- Ban đầu hip được dựng bằng script hython trong `Tools/houdini_build/`. Khi đã ổn định thì sửa tay và bỏ script.

## Checklist requirement

Nguồn:
- 14 spec `AIAssistent/specs/med_*.md` và `AIAssistent/docs/building_generator.md`, lấy ở commit `31f4150d^`;
- các skill `houdini-gameready-building` và `houdini-procedural-builder` cùng commit;
- `ThreeDreamGolems/Docs/Art/topology_rules.md`;
- `ThreeDreamGolems/Docs/Art/kt_pipeline.md` (các lỗi chủ dự án review 2026-12-13);
- `ThreeDreamGolems/Docs/Art/todo_master_hip.md` (các quyết định chốt 2026-12-16);
- sticky README của hip hiện tại.

Cột "Hip hiện tại" là `medieval_building.hip` ngày 2026-12-17. ✅ có, ❌ thiếu, ⚠️ có nhưng lỗi hoặc chưa kiểm.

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
| `med_normal_house_c` | 6.0 x 5.6 | 4.06 + 2.86 | gable 35.5°, trục ngang, overhang 0.6 | `D WA` / `W W` | **ban công**, pergola trên cửa, mái vải trên cột |
| `med_tavern` | 10.4 x 7.0 | 3.86 + 2.4 | gable 32.1° | `W W D W W` / `W` | cross gable nông (wing A), chái mái đơn (wing B), ống khói đá lớn, hiên |
| `med_toolmaker_workshop` | 8.8 x 7.6 | 3.2 đá + 2.9 gỗ | gable 31.1° | `W W S S`, wing A `D` | cross gable có biểu tượng bánh răng, mái vải trên cột, chái trái |
| `med_weapon_guild` | 9.4 x 7.8 | 2.96 đá + 2.4 gỗ | gable 28.7° | `DA W S S` / `W` | cửa vòm nhọn, cross gable có cờ, mái che kem |

Token mặt tiền: `W` cửa sổ, `W0` tường trống, `WA` cửa sổ vòm, `D` cửa, `DA` cửa vòm, `S` quầy hàng.
Kiểm kích thước: sai lệch không quá 5% so với spec.

### B. Bộ phận

| # | Requirement | Hip hiện tại |
|---|---|---|
| B1 | Thân theo tầng, jetty tầng trên, wing (cross gable, chái mái đơn), chái nằm dưới tầng trên (`wing_shed_under`) | ✅ khối thân, wing; ⚠️ chái chưa kiểm |
| B2 | Module mặt tiền W W0 WA D DA S. Ô cửa nằm giữa hai cột. Kích thước theo lớp S/M/L (cửa sổ S 0.95 x 1.20, M 1.10 x 1.45, L 1.25 x 1.80, khung 0.10) | ✅ có module; ⚠️ kích thước chưa kiểm |
| B3 | Khung gỗ: cột, xà, thanh chéo, đà đầu tường. Cột góc không chồng lên nhau | ✅ |
| B4 | Chân tường, quoin, band / cornice | ⚠️ chân tường có; ❌ quoin, band |
| B5 | Mái gable trục dọc hoặc ngang, overhang, verge board, ngói, bờ nóc | ✅ |
| B6 | Dormer | ✅ |
| B7 | Ống khói có lỗ khói thật (sâu 0.24–0.5 m) | ⚠️ chưa kiểm |
| B8 | Mái che, mái vải, pergola treo trên đà áp tường. Cột nằm dưới dầm, trong mép mái. Không có cột thì dùng thanh chống hoặc thanh treo | ⚠️ chưa kiểm; ❌ mái che trên wing |
| B9 | Ban công (`med_normal_house_c`) | ❌ |
| B10 | Tháp: tháp khói tròn, tháp nhỏ trên nóc, tháp góc mái chóp | ✅ (cần kiểm so với spec) |
| B11 | Giàn gable (king post, collar), khung mái (kèo, lati) như kt 1.3 | ❌ |
| B12 | Nội thất: sàn, trần, cầu thang, lỗ cầu thang; vào được (chốt 2026-12-16) | ❌ |
| B13 | Cửa chính và cửa sổ đóng mở được trong game: cánh cửa là điểm có bản lề, xuất thành actor riêng (chốt 2026-12-16) | ❌ |

### C. Luật hình học (các lỗi review 2026-12-13 không được lặp lại)

| # | Requirement | Hip hiện tại |
|---|---|---|
| C1 | Không có gỗ nào nằm trong tấm mái (đà, collar, verge, thanh chéo, cột) | ⚠️ chưa kiểm |
| C2 | Cửa chớp / bậu cửa không chồng lên cột, thanh chéo, thanh chống, xà | ⚠️ chưa kiểm |
| C3 | Cột của mái che nằm trong mép mái | ⚠️ chưa kiểm |
| C4 | Ngói không bị răng cưa ở verge và valley | ⚠️ kt 1.3 vẫn còn lỗi này |
| C5 | Không có phần nào của mái thò ra trước tường | ⚠️ chưa kiểm |

### D. Game-ready và topology (`topology_rules.md`, skill game-ready)

| # | Requirement | Hip hiện tại (baseline) |
|---|---|---|
| D1 | Mỗi bộ phận là một khối kín, manifold, normal hướng ra ngoài. Không có mặt đồng phẳng trùng nhau | ❌ open edge 4–132 mỗi nhà; non-manifold 3 (mixed_shop, tavern) |
| D2 | Không có mặt diện tích 0, không có điểm NaN | ⚠️ mặt diện tích 0: forgehouse 294, craft_guild_hall 24, mixed_shop và tavern 4 |
| D3 | Bevel là hình học thật trên các part được liệt kê (khung, gỗ, trim, cột, ống khói). Không bevel tường, mặt mái, kính, vải. Tắt được (bản LOW) | ❌ không có chuỗi bevel |
| D4 | Không scale lệch trục sau khi bevel | ⚠️ |
| D5 | UV theo mét: 2 m mỗi UV (gỗ 1 m theo thớ), normal do Houdini tính | ⚠️ chưa kiểm |
| D6 | `mat_id`, `unreal_material` trên prim. Vật liệu: wall, stone, timber, roof, frame, glass, door, trim, fabric, fabric2 | ✅ 10 vật liệu |
| D7 | Ngói và kit là **instance** trong Unreal (output điểm có `unreal_instance`), không gộp vào mesh thân | ❌ ngói đang là hình học trong FBX |
| D8 | QA đếm trong `OUT_QA`, cổng QA = 0 (open, non-manifold, zero area, NaN, z-fight) | ❌ chưa có `OUT_QA` |
| D9 | `eid` và seed ổn định (không dùng `@ptnum` làm seed) | ⚠️ chưa kiểm |

### E. Network và HDA

| # | Requirement | Hip hiện tại |
|---|---|---|
| E1 | Mỗi module một network box, kết thúc bằng null `OUT_<MODULE>`. Module chỉ đọc `OUT_*` của module khác | ⚠️ |
| E2 | Không có `;` trong comment của network box. Switch ghi tham số điều khiển nó. Có sticky README | ✅ có sticky |
| E3 | Không có số "ma thuật": mọi số là tham số; standards là giá trị mặc định của tham số | ⚠️ |
| E4 | Không còn warning ở node (hiện có 3 warning mỗi nhà: attribute `name` không khớp ở `block_parts` và `building`; `keep_attribs/attribute1` có pattern rỗng) | ❌ |
| E5 | Một HDA cho Unreal. Tên tham số ổn định. Preset chọn trong HDA (chạy được cả trong Houdini Engine) | ❌ hiện xuất FBX |

## Baseline (hython, bản copy của hip, 2026-12-20)

Cook từng preset, đo output `OUT_GAME_FBX`. Không có lỗi node nào. Mỗi nhà có 3 warning (E4).

| Nhà | Tam giác | Kích thước X x Y(cao) x Z (m) | Open edge | Non-manifold | Mặt diện tích 0 | Cook (s) |
|---|---|---|---|---|---|---|
| artisan_house | 16 071 | 10.43 x 9.51 x 9.26 | 87 | 0 | 0 | 6.2 |
| craft_guild_hall | 23 734 | 12.88 x 9.07 x 11.18 | 110 | 0 | 24 | 8.7 |
| food_shop | 8 588 | 6.86 x 6.60 x 7.09 | 24 | 0 | 0 | 2.7 |
| forgehouse | 30 693 | 13.65 x 10.80 x 10.22 | 69 | 0 | 294 | 11.5 |
| general_store | 11 686 | 8.66 x 6.80 x 7.88 | 28 | 0 | 0 | 4.4 |
| herbal_store | 9 083 | 7.26 x 6.55 x 7.28 | 31 | 0 | 0 | 2.8 |
| material_storage | 12 474 | 8.80 x 6.94 x 9.26 | 4 | 0 | 0 | 3.9 |
| merchant_house | 13 400 | 7.96 x 9.07 x 7.19 | 96 | 0 | 0 | 4.5 |
| mixed_shop | 17 888 | 10.16 x 9.52 x 9.92 | 104 | 3 | 4 | 6.4 |
| normal_house_b | 12 432 | 8.16 x 9.05 x 7.46 | 112 | 0 | 0 | 5.4 |
| normal_house_c | 10 729 | 8.53 x 9.90 x 7.79 | 59 | 0 | 0 | 4.3 |
| tavern | 26 230 | 13.50 x 9.75 x 9.97 | 132 | 3 | 4 | 10.3 |
| toolmaker_workshop | 21 552 | 11.25 x 10.15 x 10.57 | 104 | 0 | 0 | 8.7 |
| weapon_guild | 22 961 | 10.66 x 9.20 x 10.16 | 127 | 0 | 0 | 9.0 |

Network của hip hiện tại: subnet `/obj/medieval/generator` có 277 node, 7 wrangle (223 dòng VEX), 310 tham số trên
19 tab. 14 preset lưu trong user data `preset/<building>`.
