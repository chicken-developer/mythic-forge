# Phân loại building: làm tiếp bằng hip hay model tay trong Maya

Ngày 2026-12-27. Nguồn: toàn bộ concept sheet trong `TDGAssets/Refs/concepts/` (tải từ Miro 2026-12-27) đối chiếu với
`TDGAssets/Houdini/medieval_building.hip` (`tdg::medieval_building::1.0`). Đây là đề xuất. Chủ dự án đã chốt (2026-12-27):
lò rèn khu 07 dùng **Forgehouse**; nhóm B có hip riêng `medieval_shelter.hip` (đã dựng); bản thử `medieval_building_v2.hip` bị xoá.

## 1. Cách chia

| Nhóm | Điều kiện |
|---|---|
| **A. Hip, chỉ chỉnh tham số** | Khối chữ nhật kín tường, thêm tối đa 2 cánh, 3 mái che, 2 nhóm tháp; mái dốc phẳng |
| **B. Hip chòi hở** (`medieval_shelter.hip`) | Chỉ có cột, giằng, vì kèo, mái; không có tường kín |
| **C. Hip dựng thân, Maya làm chi tiết** | Thân nằm trong khả năng của hip, nhưng nhận diện nằm ở chi tiết chạm khắc hoặc khối cong |
| **D. Maya làm tay** | Mái vòm, mái cong, mặt bằng bát giác hở, hoặc vượt số cánh/tháp của hip; chỉ dùng một lần trong thành |

## 2. Building

| Khu | Building | Base | Nhóm | Bắt đầu từ preset | Ghi chú |
|---|---|---|---|---|---|
| 02 | Traveller Building V2 | B04, 2 tầng 4×4 | A | `med_merchant_house` | 2 mái vải có cột |
| 02 | Checkpoint V2 | B13, 4×4 | A | `med_food_shop` | mặt quầy dùng module S |
| 02 | Guard Station (Trạm gác) V2 | S01, 3×3 | B | `shl_guard_station` | mái vải |
| 04 | Food Shop V2 | B13 | A | `med_food_shop` | |
| 04 | Herbal Store V2 | B13 | A | `med_herbal_store` | |
| 04 | General Store V2 | B13 | A | `med_general_store` | 2 mái hiên |
| 04 | Merchant House V2 | B04 | A | `med_merchant_house` | |
| 04 | Mixed Shop V2 | B04 | A | `med_mixed_shop` | mái cửa gỗ hình vòm: kit nhỏ |
| 04 | Tavern V2 | gần B10, 6×4, 2 tầng | A | `med_tavern` | cánh cross gable ở giữa |
| 04 | Weapon Guild V2 | B10 chữ T, 6×4, 2 tầng | A | `med_weapon_guild` | |
| 04 | Small Trading V2 | S02, 6×4 | B | `shl_small_trading` | mái vải |
| 05 | Normal House V2 (Type B) | B03, 4×4 | A | `med_normal_house_b` | |
| 05 | Normal House 02 V2 (Type C) | B04 | A | `med_normal_house_c` | balcony, pergola có sẵn |
| 06 | Toolmaker Workshop V2 | B06, 6×3, 2 tầng | A | `med_toolmaker_workshop` | |
| 06 | Artisan House V2 | B06 | A | `med_artisan_house` | 2 ống khói, mái chái ngói |
| 06 | Material Storage V2 | 7×5 | A | `med_material_storage` | cần cẩu là prop |
| 06 | Open Workshop Shed V2 | S02, 6×4 | B | `shl_open_workshop_shed` | |
| 06 | Carpenter Workshop V2 | S03, 8×6 | B | `shl_carpenter_workshop` | thêm 1 mái vải |
| 06 | Craft Guild Hall V1 | 11,4×9,6 | C | `med_craft_guild_hall` | Maya: đầu cột chạm, chóp vàng, khiên nóc, huy hiệu |
| 07 | Forgehouse V1 (**đã chốt** làm lò rèn chính) | 13,6×11,2 | C | `med_forgehouse` | Maya: lò rèn vòm đá, ống khói tròn thuôn, tháp chuông nhỏ hở; mái võng nhẹ thì hip chỉ làm được mái phẳng |
| 07 | Main Forge V1 | 18,6×12,4, cao 11,8 | Không làm | - | thiết kế không được chọn (2026-12-27); sheet giữ lại để tham khảo |
| 07 | Craft Storage V1 | 14,8×7,2 | B | `shl_craft_storage` | chòi mái ngói và 2 mái vải hai đầu, tường đá lửng phía sau |
| 08 | Council Hall V1 | 38×28, cao 22,5 | **D** | - | mặt bằng chữ thập nhiều cánh, lầu bát giác mái hất, tháp vọng lâu hở, cầu thang và lan can đá |
| 09 | Training Yard Pavilion V1 | 10,8×7,6, cao 3,5 | B | `shl_training_yard` | mái vải; hàng rào nằm trong hip; cờ, bia, giá vũ khí là prop |
| 10 | Garden Pavilion V1 | bát giác 6,8, cao 7,2 | **D** | - | cột vòm đá 8 mặt, mái có gờ và chóp vàng |
| 12 | Warehouse V1 | 13,8×9,2, cao 8,6 | A | `med_tavern` | khối 2 tầng và cánh thấp bên trái |
| 12 | Cargo Shed V1 | S03, 8×6 | B | `shl_cargo_shed` | trùng khung với Carpenter Workshop |

Tổng 26 building sẽ làm: A 15, B 7, C 2, D 2.

**Không thuộc hip nhà:** cổng, tường, tháp khu 01 và Watchtower khu 11 làm tiếp bằng `fortification.hip` (12 mảnh có sẵn).

**Nhà base (sheet 00):** B01 đến B10, B12, B13 đều thuộc nhóm A. S01, S02, S03 thuộc nhóm B.

## 3. Không phải building nhưng phải làm trong Maya

- Khu 03: Central Fountain (Ø14 m), bộ Plaza Props (giếng, bảng quest, kiosk, trụ cờ, ghế, đèn).
- Khu 05: Mini Fountain (Ø7,2 m).
- Khu 10: Garden Modular Set (lan can, trụ, cổng hoa, bồn, chậu). Cây và hoa là foliage riêng.
- Khu 12: Waterfront Modular Set (cầu tàu, cầu đá, cẩu, thuyền, quầy). Cầu tàu, tường kè và bậc đá lặp theo mô đun,
  sau này có thể đưa vào Houdini.
- Khu 01: sheet Modules 02 (bục gác, thang, sạp, cờ, chậu lửa, thùng).
- Phần "Separate Props" trên mọi sheet V2: biển hiệu, đèn lồng, thùng, phuy, bao, giá vũ khí, bàn, bồn hoa.

## 4. Hip cần thêm gì

1. ~~Loại "chòi hở"~~: xong 2026-12-27, là hip riêng `medieval_shelter.hip`, đủ 7 building nhóm B.
2. **Bộ chi tiết chung của concept V2**, có mặt ở gần như mọi nhà nhóm A: khối gỗ lớn ở hai đầu nóc, chân đá ở góc, bản
   nối bắt bu lông. Tham số cũ `ridge_boss` (khối bát giác ở đầu nóc) đã bị bỏ khi dựng hip v1, có thể đưa lại.
3. **Preset cỡ V2.** 14 preset hiện tại dựng theo concept V1 và to hơn nhiều (Tavern 10,4×7,0 so với 6×4 m).
4. Mái vải võng: `medieval_building.hip` chỉ có mái vải phẳng. `medieval_shelter.hip` đã có vải võng.

### Mấy hip? (chủ dự án chốt 2026-12-27)

Mỗi loại cấu trúc một hip, không tách mỗi base một hip. Base chỉ khác nhau ở kích thước, số tầng và cánh, tức là khác **preset**, không khác cấu trúc.

| Hip | Chứa |
|---|---|
| `medieval_building.hip` | `tdg::medieval_building`: 17 building nhóm A và C |
| `medieval_shelter.hip` | `tdg::medieval_shelter`: 7 building nhóm B, kèm hàng rào của Training Yard và tường đá lửng của Craft Storage |
| `fortification.hip` | tường, cổng, tháp, Watchtower: giữ nguyên |
| Không có hip | Council Hall, Garden Pavilion (Maya) |

## 5. Đã kiểm tra gì

Nạp hip bằng hython, đặt kích thước V2 trong bộ nhớ, chạy phần kiểm tra mesh của `AIWorkspace/tests/hip_tests.py`; không lưu hip.

| Cấu hình thử | Kết quả | Tam giác (Preview, tính cả ngói) |
|---|---|---|
| B01 3×3, 1 tầng | đạt | 13.600 |
| Traveller B04 4×4, 2 tầng | đạt | 25.960 |
| Food Shop B13 4×4 | đạt | 20.036 |
| Toolmaker B06 6×3, 2 tầng | đạt | 24.280 |
| Tavern B10 6×4, 2 tầng, chữ T | đạt | 45.536 |
| Warehouse 13,8×9,2 | đạt khi bỏ cửa sổ hông tầng trên | 94.224 |

Lần thử thứ hai trong ngày cook 16 building ở cỡ V2 (14 nhà nhóm A còn lại ngoài Warehouse, cộng Forgehouse và Craft Guild
Hall ở cỡ preset có sẵn) và render một ảnh mỗi nhà: cả 16 đạt, 17.132 đến 102.238 tam giác. Như vậy cả 17 building nhóm A và C
đã cook thử.

"Đạt" nghĩa là cook không lỗi và qua ngưỡng mesh. Hình khối đúng base, nhưng chi tiết chưa giống concept V2 (mục 4.2). Kích
thước mái che là ước lượng, màu còn lấy từ preset V1. Chưa thử phần xuất Unreal ở cỡ V2, chưa lưu preset nào vào hip.

## 6. Cần chủ dự án quyết

1. **Ngoại lệ quy chuẩn.** `QUY_CHUAN_PIPELINE_BUILDING.md` cấm dựng tay cả công trình trong ZBrush hoặc Maya. Hai building
   nhóm D (Council Hall, Garden Pavilion) cần được ghi là ngoại lệ trước khi làm.

## 7. Tên file đã đổi trong Refs

Quy ước mới: `concepts/<khu>/ConceptArt_<khu>_<Tên>_V<n>`. Các tên khác hẳn tên trên Miro:

| Tên trên Miro | Tên mới |
|---|---|
| `ConceptArt_V2` | `ConceptArt_01_MainGate_OuterWall_V2` |
| `CA_GolemCity_Module_MainGateOuterWall_01`, `_02` | `ConceptArt_01_MainGate_OuterWall_Modules_01`, `_02` |
| `ConceptArt_1st_Floor_v1`, `2st_Floor`, `Variant_Floor`, `Shelter` | `ConceptArt_00_BaseHouse_1Storey_V1`, `_2Storey_V1`, `_Variants_V1`, `ConceptArt_00_BaseShelter_V1` |
| `ConceptArt_TramGac_v2` | `ConceptArt_02_GuardStation_V2` |
| `ConceptArt_03_Foutain_v1` | `ConceptArt_03_CentralFountain_V1` |
| `ConceptArt_04_Tarven_V2.png` | `ConceptArt_04_Tavern_V2` |
| `ConceptArt_06_MarterialStorageBuilding_v2` | `ConceptArt_06_MaterialStorageBuilding_V2` |
| `Training Yard` | `ConceptArt_09_TrainingYardPavilion_V1` |
| `ConceptArt_10_Properties_V1`, `ConceptArt_12_Properties_V1` | `ConceptArt_10_GardenModularSet_V1`, `ConceptArt_12_WaterfrontModularSet_V1` |
| `ConceptArt_12_Storage_V1` | `ConceptArt_12_CargoShed_V1` |

Trên Miro, `ConceptArt_06_ArtisanHouse_v2.jpg` thực ra là sheet Toolmaker (trùng từng byte), nên không giữ bản đó.
`ConceptArt_05_NormalHouse_03_V1` trùng từng byte với `ConceptArt_05_NormalHouse_V1`; vẫn giữ, chờ chủ dự án quyết.
