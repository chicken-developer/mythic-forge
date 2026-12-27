# medieval_shelter.hip: README

> **Trạng thái (2026-12-27): bản đầu, sinh bằng script `AIWorkspace/houdini_build/build_shelter.py`.** Theo rule của chủ dự
> án (2026-12-27), hip đầu tiên được tạo và sửa qua script, nhưng network được xếp như làm tay để sau này bảo trì bằng
> tay. Khi chủ dự án chốt hip ổn định, hip trở thành nguồn: đọc mục "Bảo trì bằng tay".

Hip dựng 7 **chòi hở** của thành: chỉ có cột, giằng, vì kèo và mái, không có tường kín. Nhà có tường nằm ở
`medieval_building.hip`. Hip không đọc file nào bên ngoài; mọi HDA và preset đều nhúng trong hip.

## Mở và dùng

1. Mở `TDGAssets/Houdini/medieval_shelter.hip`, chọn node `/obj/shelter/building` (`tdg::medieval_shelter::1.0`).
2. **Tab Building:** chọn một chòi. Mọi tham số về mặc định rồi nhận giá trị của chòi đó. **Reload Building** bỏ các chỉnh tay.
   **Save Building** ghi giá trị khác mặc định vào HDA; sau đó lưu hip.
3. Các tab còn lại:

| Tab | Chỉnh gì |
|---|---|
| Frame | dài, rộng nhịp, cao, số gian, cột, chân đá, dầm, giằng, khối đầu cột và đầu nóc |
| Truss | vì kèo ở cột giữa, thanh chống, cỡ gỗ |
| Roof | mái ngói hoặc mái vải (`Roof`), độ vươn, đui mái, ván nóc, độ võng, sọc vải |
| Awnings | hai mái vải phụ A, B: phía nào, rộng, sâu, cao, võng, sọc |
| Yard | nền đá, tường đá lửng, hàng rào quanh sân và cổng |
| Tiles, Look, Output, Unreal | giống `medieval_building.hip` |

**Hướng.** Nóc chạy theo X, `Eave +` là phía +Z. `Ridge = Front to back` xoay cả chòi ở bước cuối để đầu hồi quay ra trước;
khi đó `Eave +` là bên trái nhìn từ trước.

**Output:** 0 = chòi, 1 = điểm instance ngói (Export Mode 1 Unreal), 2 = mẫu viên ngói.

## 7 chòi

| Preset | Khu | Kích thước trên sheet | Kích thước mesh X × Z × cao (m) | Tam giác (có ngói) | Ngói |
|---|---|---|---|---|---|
| `shl_guard_station` | 02 | 3,0 × 3,0, cao 3,2 | 3.16 × 3.18 × 3.20 | 2772 | 0 |
| `shl_small_trading` | 04 | 6 × 4, cao 4,2 | 6.22 × 4.16 × 4.20 | 4556 | 0 |
| `shl_open_workshop_shed` | 06 | 6 × 4, cao 4,2 | 6.22 × 4.16 × 4.20 | 4556 | 0 |
| `shl_carpenter_workshop` | 06 | 8 × 6, cao 4,8 | 8.29 × 8.95 × 4.80 | 40252 | 806 |
| `shl_craft_storage` | 07 | 14,8 × 7,2 | 14.80 × 7.21 × 5.00 | 51668 | 988 |
| `shl_training_yard` | 09 | 10,8 × 7,6, cao 3,5 | 10.80 × 7.60 × 3.50 | 9100 | 0 |
| `shl_cargo_shed` | 12 | 8 × 6, cao 4,8 | 7.08 × 8.95 × 4.80 | 39472 | 806 |

Mesh rộng hơn số trên sheet vì sheet ghi khung cột, còn mesh tính cả mái vươn và chân đá. Craft Storage và Training Yard ghi kích
thước phủ bì.

**Không dựng trong hip (props):** cờ, băng rôn, rèm vải, đèn lồng, biển hiệu, bàn, thùng, bia tập, giá vũ khí, vách vải sau của
Guard Station, dây thừng.

**Ước lượng, vì sheet không ghi số:** chiều cao của Craft Storage (diềm 3,0 m, nóc 5,0 m) và kích thước phần mái của Training Yard
(8,4 × 4,2 m), đọc theo tỉ lệ trên hình.

**Khác concept:** nóc cong nhẹ của Craft Storage được dựng thẳng, ngói nóc tím/cam chưa có; bản sắt chưa có bu lông; chân đá là hai
bậc vuông thay vì vát thuôn.

## Cấu trúc network

| Box | Node | Làm gì |
|---|---|---|
| PLAN | `plan`, `plan_awnings` (VEX) | Một điểm mang các số dùng chung (khoảng cột, góc dốc, chiều dài dốc); một điểm cho mỗi mái phụ |
| SHELTER | `frame` (`tdg::shl_frame`) | Cột, chân đá, dầm, giằng, khối đầu cột |
| | `truss` (`tdg::shl_truss`) | Vì kèo ở đầu hồi rồi lặp theo X, dầm nóc, khối đầu nóc |
| | `roof` (`tdg::shl_roof`) | Ván, rui, diềm, cây nóc; hoặc tấm vải |
| | `yard` (`tdg::shl_yard`) | Nền, tường lửng, hàng rào |
| | `tiles` (`tdg::shl_tiles`) | Một điểm cho mỗi viên ngói |
| AWNINGS | vòng `each_awning`: `awning` (`tdg::shl_awning`) | Dựng mái phụ trong hệ trục riêng rồi đặt vào đúng phía |
| TURN | `turn_shelter`, `turn_tiles` | Xoay khi đầu hồi quay ra trước |
| FINISH | `finish` (`tdg::shl_finish`) | Ngói, bevel, normal, UV, màu, material, QA |

Trong mỗi module: dựng **một** bộ phận bằng Box, Tube hoặc Grid ở chỗ đầu tiên, `copyxform` lặp theo gian, `mirror` sang phía kia,
`mat` gán material. Công thức nằm ngay trên tham số của node: `ch("../post_w")` là tham số của HDA, `point("../IN0", 0, "xp", 0)` là số
của PLAN. VEX chỉ dùng cho PLAN, hình tấm vải, sọc và điểm hàng rào. Mỗi bộ phận là một khối kín cắm vào khối kế bên, không hàn.

`tiles` và `finish` được sinh từ cùng mã với `medieval_building.hip` nhưng mang tên riêng (`shl_`), nên mở được cả hai hip trong một
phiên Houdini. Sửa một bên thì không đổi bên kia.

## Bảo trì

### Khi còn dùng script

Script là local, không commit. Sửa `build_shelter.py` (mỗi module là một hàm `mod_*`, tham số ở `specs()`) hoặc
`data/shelter_presets.json`, rồi build; lệnh này **ghi đè hip**, nên không sửa tay hip trong giai đoạn này:

```
hython AIWorkspace/houdini_build/build_shelter.py --hda TDGAssets/UnrealEngine_Render/SourceAssets/TestBuilding/tdg_medieval_shelter.hda
hython AIWorkspace/tests/hip_tests.py --hip shelter
```

Cả 7 chòi phải `pass`.

### Bảo trì bằng tay (sau khi chốt ổn định)

1. Allow Editing of Contents trên module cần sửa, sửa tại chỗ, giữ tên node và box. Không dùng dấu chấm phẩy trong comment của box.
2. Save Node Type. Tham số mới: thêm vào cả module lẫn `tdg::medieval_shelter`, rồi nối bằng `ch("../ten")`.
3. Lưu hip, chạy lại bộ test, xuất lại file `.hda` cho Unreal, ghi một dòng vào "Lịch sử".

Thêm chòi mới: chọn chòi gần giống, chỉnh tham số, gõ tên mới ở ô Building, **Save Building**, lưu hip. Kích thước khác chỉ là preset
khác, không cần hip mới.

## Trong Unreal

Map `/Game/TestBuilding/Maps/TestBuilding`: 7 Blueprint `BP_TB_shl_*` đặt bên phải các hàng nhà, và actor `GD_Shelter` để GD thử tham số
(máy cần license Houdini Engine). Ngói dùng chung mesh `Kit/SM_Med_RoofTile` với nhà. Chỉ dựng lại phần chòi, giữ nguyên các asset khác
(đóng Unreal trước):

```
python AIWorkspace/houdini_build/run_unreal.py --add tdg_medieval_shelter
```

**Kết quả bake 2026-12-27**, Export Mode 1 so với mesh trong Unreal:

| Chòi | Tam giác thân, Houdini | Tam giác thân, Unreal | Ngói, Houdini | Ngói, Unreal |
|---|---|---|---|---|
| `shl_guard_station` | 2772 | 2772 | 0 | 0 |
| `shl_small_trading` | 4556 | 4556 | 0 | 0 |
| `shl_open_workshop_shed` | 4556 | 4556 | 0 | 0 |
| `shl_carpenter_workshop` | 4788 | 4788 | 806 | 806 |
| `shl_craft_storage` | 8196 | 8196 | 988 | 988 |
| `shl_training_yard` | 9100 | 9100 | 0 | 0 |
| `shl_cargo_shed` | 4008 | 4008 | 806 | 806 |

Màu gỗ và đá: đá dùng `MI_Fort_Stone` (đá xám), không dùng `MI_Med_Stone` vì đó là gạch của nhà. Gỗ, vải, kim loại chưa có texture,
chỉ có màu. **Chưa kiểm:** Play in Editor, collision, Nanite, LOD, và chưa ai bấm thử `GD_Shelter` trong Details.

## Lịch sử

- 2026-12-27: bản đầu, 7 chòi. Chủ dự án chốt chòi hở là hip riêng; hàng rào của Training Yard và tường đá lửng của Craft Storage nằm
  trong hip.
