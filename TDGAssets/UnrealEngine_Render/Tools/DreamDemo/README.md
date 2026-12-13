# DreamDemo: demo hình ảnh Day, Night, Dream trên L_Kingdom_Main

Demo cho art define H "Bong bóng ký ức" (`art_define_HSR_bong_bong_ky_uc.md` và `TECH_DREAM_VISUALS.md` ở gốc repo). Ba trạng thái hình ảnh trên cùng một quảng trường của `/Game/Kingdom/Maps/L_Kingdom_Main`:

- **Day:** ánh sáng có sẵn của map (`KD_Sun`, `KD_SkyLight`, `KD_SkyAtmosphere`, `KD_Fog`, `KD_Clouds`).
- **Night:** đêm lễ hội ngoài đời: trăng, đèn lửa ấm, dây bóng đèn.
- **Dream:** giấc mơ: ánh sáng xanh mòng két từ trên, vân gợn, bong bóng ký ức, cá sao, bụi vũ trụ, đồ vật trôi, mực bóng đêm, không có lửa.

Toàn bộ logic nằm trong Blueprint. Project không cần build thêm C++ nào cho demo.

## Xem demo (team art)

1. Mở `TDGAssets/UnrealEngine_Render/TDKProps.uproject`, mở map `Content/Kingdom/Maps/L_Kingdom_Main`.
2. Bấm **Play**. Camera tự chuyển về góc demo (`CAM_Wide`).
3. Phím:

| Phím | Việc |
|---|---|
| 1, 2, 3 | Day, Night, Dream (đổi tức thì) |
| G | Cổng mơ: vào Dream có chuyển cảnh |
| H | Thức dậy: về Day có chuyển cảnh |
| F1, F2, F3 (hoặc 7, 8, 9) | `CAM_Wide`, `CAM_Wall`, `CAM_Sky` |
| F4 (hoặc 0) | Về camera tự do của người chơi |
| M | Bật tắt giảm chuyển động (vân gợn đứng yên, đồ vật hạ xuống, ẩn cá, bụi chậm) |

**Không cần Play:** chọn actor `BP_DreamWorldState` trong Outliner (folder `DreamDemo`), trong Details bấm **Apply Day**, **Apply Night** hoặc **Apply Dream**. Map được lưu ở trạng thái Day; nếu lưu map khi đang ở trạng thái khác thì lần mở sau bấm lại nút tương ứng (giá trị `WorldBlend` không lưu theo map).

## Chỉnh ở đâu

| Muốn chỉnh | Chỗ chỉnh |
|---|---|
| Cường độ, tốc độ, tỉ lệ vân gợn; độ nâng đồ vật; cực quang; tâm và bán kính sân; nguồn bóng đêm | `Content/DreamDemo/MPC_Dream` (giá trị mặc định) |
| Bầu trời giấc mơ, trời đêm | `MI_DreamSky`, `MI_NightSky` |
| Bong bóng, cá, bụi | `M_MemoryBubble`, `MI_StarFish_0..2`, `M_CosmicDust` |
| Đèn, sương, exposure của Night và Dream | Actor trong folder `DreamDemo/Lighting_Night`, `DreamDemo/Lighting_Dream` |
| Màu và độ sáng đèn lồng, điểm yếu của Xenon | `MI_LanternFlame`, `MI_LanternStar`, `MI_WeakSpot_Orange` |
| Thời gian cổng mơ, trạng thái khởi đầu, có tự về `CAM_Wide` khi Play hay không | Thuộc tính của actor `BP_DreamWorldState` (nhóm DreamDemo) |
| Logic chuyển trạng thái, phím bấm | Graph của `Content/DreamDemo/Blueprints/BP_DreamWorldState` |
| Hình ký ức trong bong bóng | `T_MemoryPlaceholder_0..3` (ảnh tạm), gộp trong `T_MemoryArray` |

Thêm một actor vào một trạng thái: gắn tag `DreamState` cùng một hoặc nhiều tag `State_Day`, `State_Night`, `State_Dream`. Actor không có tag `DreamState` hiện ở mọi trạng thái.

Stencil theo bảng của tài liệu: nhân vật 1, Xenon 2, điểm yếu và hiệu ứng kỹ năng 3. Mesh có custom stencil khác 0 không nhận vân gợn.

## Bố cục

| Thư mục | Nội dung |
|---|---|
| `Content/DreamDemo/` | Asset: `MPC_Dream`, `Materials/`, `Textures/`, `Meshes/`, `Blueprints/` |
| (đã xoá 2026-12-14) | Script bake texture và mesh bằng hython: chủ dự án bỏ các tool Python cho file Houdini; kết quả bake vẫn ở `SourceAssets/DreamDemo/`, script ở lịch sử git |
| `Tools/DreamDemo/ue/` | Chỉ còn `pie_tour.py` và `autorun/` cho việc chụp ảnh. Các script dựng asset và đặt actor (bước 3 tới 8), `layout.json` và công cụ sinh Blueprint `bp_generator/` đã xoá ngày 2026-12-14 (lịch sử git giữ lại) |
| `SourceAssets/DreamDemo/` | Kết quả bake (PNG, EXR, HDR, FBX) |
| `RenderTests/DreamDemo/` | Ảnh chụp, ảnh so sánh, kết quả kiểm tra; `forest_prototype/` là báo cáo của bản thử đầu tiên trên map rừng |

Mọi actor của demo nằm trong folder Outliner `DreamDemo` và có tag `DreamDemo`. Ngoài ra demo chỉ gắn tag lên năm actor ánh sáng `KD_*`.

## Chỉnh sửa và chụp ảnh

Từ 2026-12-14 demo được chỉnh bằng tay trong Unreal (chủ dự án làm, AI hỗ trợ qua điều khiển desktop). Các script dựng lại
demo đã bị xoá vì chúng xoá và tạo lại actor, làm mất phần chỉnh tay.

```
"E:\SideFX\Houdini 22.0.368in\hython.exe" TDGAssets/UnrealEngine_Render/Tools/DreamDemo/capture_all.py
```

- `capture_all.py` chỉ đọc: mở editor, chạy PIE, gọi các event của `BP_DreamWorldState` và chụp ảnh vào
  `RenderTests/DreamDemo/captures/`, ghép ảnh so sánh. Đóng editor của `TDGAssets` trước khi chạy.
- **Việc cần làm tay sau ngày 2026-12-14:** bản đồ Kingdom được dựng lại bằng script trong ngày đó (195 nhà mới), việc này
  tạo lại năm actor ánh sáng `KD_*` (mặt trời, sky light, sky atmosphere, sương, mây) mà không có tag của demo. Gắn lại
  tag `DreamState` và `State_Day` cho năm actor đó trong Details, rồi lưu map; nếu không, trạng thái Night và Dream sẽ
  không tắt chúng.

## Giới hạn hiện tại

- Nhân vật là Mannequin, Xenon là một tảng đá tối, đèn lồng là khối cơ bản của engine: đều là đồ tạm.
- Cửa sổ nhà chưa sáng đèn ban đêm và nhà chưa có viền vàng trong giấc mơ: cần mặt nạ `trim_mask`, `age_mask` từ HDA (TECH_DREAM_VISUALS mục 5.3).
- Không dùng Niagara: cá, bong bóng, bụi là instanced static mesh di chuyển bằng world position offset.
- Chưa có âm thanh.
- Chưa đo GPU trên map này.
