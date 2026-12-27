# Bản đồ Thành Golem: `/Game/Kingdom/Maps/L_Kingdom_Main`

Thành phố dựng theo hai concept trong `TDGAssets/Refs`: `Map.jpg` (28 khu, tường, cổng, bến cảng) và `Map_Overview.png`
(ba bậc cao 0 / +2 / +4 m, công trình nào ở đâu). Tỉ lệ 0,5 m cho mỗi pixel của `Map.jpg`, tường rộng khoảng 480 m.
Trục Unreal: X = bắc, Y = đông, gốc toạ độ = đài phun nước ở quảng trường.

Từ 2026-12-28 map nằm trong project game `ThreeDreamGolems` và là project Unreal duy nhất.

## Đi thử trong map

Mở map, bấm **Play**. World Settings của map dùng `GolemEnvironmentGameMode`: nhân vật góc nhìn thứ ba cao 1,8 m, xuất hiện
bên trong cổng bắc. Không có đội, pha hay file lưu của game.

| Việc | Bàn phím và chuột | Tay cầm |
|---|---|---|
| Đi, nhìn | WASD, chuột | Cần trái, cần phải |
| Nhảy (đang bay: lên) | Space | A |
| Chạy, bay nhanh | Shift trái | B |
| Bật, tắt bay | F | Y |
| Xuống (khi bay) | Ctrl trái | X |
| Xa, gần camera | Lăn chuột | |
| Về điểm xuất phát | R | View |

Dùng cho map khác: đặt **GameMode Override** trong World Settings thành `GolemEnvironmentGameMode`. Tốc độ, khoảng cách camera
và mesh là thuộc tính của `GolemEnvironmentCharacter`. Code ở `Source/ThreeDreamGolems/{Public,Private}/Environment`.

## Khu nào có gì

Số khu theo `Map.jpg`. Công trình là Blueprint `/Game/TestBuilding/Buildings/BP_TB_<preset>`, mặt tiền quay ra đường, nằm trong
folder Outliner `Kingdom/Buildings/Plot_<số>_<khu>`.

| Khu | Vai trò | Công trình |
|---|---|---|
| 1–2 | Trong cổng bắc | 2 trạm gác |
| 3, 4 | Khu cổng | Traveller Building (`med_merchant_house`), Checkpoint (`med_food_shop`) |
| 5, 6 | Khu cổng | nhà ở, vườn |
| 7, 8, 13, 14, 15, 18, 19 | Chợ | tavern, weapon guild, mixed, merchant, food, herbal, general; sạp dọc trục chính và quanh quảng trường |
| 9, 11, 12, 17, 21 | Dân cư | nhà loại B và C, vườn cây |
| 10, 16 | Khu thợ | Craft Guild Hall, artisan, toolmaker, xưởng mộc, kho, lán hở |
| 20 | Sân rèn | 2 Forgehouse, Craft Storage, kho, lán |
| 23 | Khu thợ gần cảng | kho, artisan, toolmaker, lán |
| 22 | Council Hall | **khối tạm**: thiết kế này phải model trong Maya |
| 24 | Sân tập | 2 Training Yard Pavilion, 1 nhà |
| 25, 26 | Cổng nam | 2 nhà, 2 trạm gác, vườn |
| 27 | Bến cảng | nhà kho, Cargo Shed, sạp |
| 28, ngoài thành | Mỏ đá, nông trại | kho, lán, xưởng mộc; 8 nhà dọc các đường phía bắc |

| Phần khác | Là gì |
|---|---|
| Tường, 12 tháp, 4 cổng | một Blueprint `BP_TB_fort_ring_kingdom` (`City_Walls`), yaw 90 |
| Địa hình | một mesh `SM_KD_Terrain` (nguồn `RawContent/Kingdom/SM_KD_Terrain.glb`, lưới 1 m) |
| Đài phun nước, hải đăng, cầu tàu, biển, Council Hall | khối cơ bản của engine |
| Cây | mesh của `/Game/Stylized_Forest`: `Kingdom/Trees` (công viên), `Kingdom/Gardens` (vườn trong khu) |
| Day, Night, Dream | actor trong folder `DreamDemo`, xem [dream_demo.md](dream_demo.md) |

## Sửa map

- **Sửa tay trong Unreal.** Lần xếp 2026-12-28 dùng script local (`AIWorkspace/unreal_migrate`, không commit). Chạy lại script
  sẽ xoá và đặt lại mọi nhà, nên không chạy nữa sau khi đã sửa tay.
- **Đổi một nhà:** chọn actor, đổi class Blueprint hoặc dời đi. Nhà sửa trong Houdini tới map qua Blueprint: bake lại Blueprint
  thì mọi actor đổi theo.
- **Va chạm:** thân nhà, tường và địa hình va chạm theo từng tam giác, để nhân vật chạm đúng cửa, bậc, mái hiên. Ngói không có va chạm riêng.

## Giới hạn

- Council Hall, Garden Pavilion, đài phun nước và bộ cầu tàu chưa có asset thật. Nhà chưa có nội thất.
- Địa hình lưới 1 m nên mép đường và mép khu bị răng cưa; cầu thang giữa các bậc là dốc.
- Hai concept không khớp nhau hoàn toàn về độ cao phía đông: `Map.jpg` được ưu tiên.
