# Three Dream Golems

Cập nhật 2026-12-28 (Asia/Saigon).

Game co-op hành động cho 1–3 người, góc nhìn thứ ba, Unreal Engine 5.8, phát hành trên Steam (PC). Ban ngày ba Golem học trò dò la và chuẩn bị trong Thành Golem; ban đêm cả ba trở về trận chiến ngàn năm trước trong giấc mơ để giữ cho thế giới hiện tại khỏi phai màu.

Tên cũ của project là Three Dream Knights (`ThreeDreamingKnights`). Thiết kế cũ (action RPG có campaign, 9 spec, 12 ô trang bị) đã được thay bằng thiết kế trong thư mục `Docs/`. Mã nguồn cũ được dùng lại làm nền, không viết lại từ đầu.

## Đọc gì trước

| Tài liệu | Dùng để |
|---|---|
| [Docs/GAME_DESIGN.md](Docs/GAME_DESIGN.md) | Hiểu game: ý tưởng, cốt truyện, core loop, luật trộn màu |
| [Docs/DEV_SPEC.md](Docs/DEV_SPEC.md) | Đặc tả chi tiết để code: trạng thái game, dữ liệu, con số khởi điểm |
| [Docs/MILESTONES.md](Docs/MILESTONES.md) | Hai luồng mốc độc lập (dev và art), hợp đồng ghép giữa chúng, điểm ghép và cổng phát hành |
| [Docs/DEV_MILESTONES.md](Docs/DEV_MILESTONES.md) | Luồng dev: phạm vi, tiêu chí nghiệm thu và tiến độ của R0, R1, DEV_M0–DEV_M7 và DEV_STEAM |
| [Docs/ART_MILESTONES.md](Docs/ART_MILESTONES.md) | Luồng art: phạm vi, tiêu chí nghiệm thu và hiện trạng của ART_M0–ART_M5 |
| [Docs/CODE_BASELINE.md](Docs/CODE_BASELINE.md) | Mã nguồn hiện có gì, phần nào giữ, phần nào thay |
| [Docs/REFACTOR_REPORT.md](Docs/REFACTOR_REPORT.md), [Docs/R1_REPORT.md](Docs/R1_REPORT.md) | Báo cáo mốc R0 (đổi tên) và R1 (xoá hệ thống cũ) |
| [CODING_RULES.md](CODING_RULES.md) | Quy tắc code, bắt buộc đọc trước khi sửa mã nguồn |

Khi hai tài liệu mâu thuẫn: chỉ dẫn trực tiếp của chủ dự án đứng trên hết, rồi tới `GAME_DESIGN.md`, `DEV_SPEC.md`, `MILESTONES.md` cùng hai file luồng của nó. `CODING_RULES.md` quyết định phong cách code.

## Trạng thái hiện tại

- **Mốc dev đang làm:** DEV_M0 tới DEV_M4. Phần code của cả năm mốc đã xong và có test; chưa mốc nào đạt vì điều kiện đạt của từng mốc cần người thật: playtest (DEV_M0, DEV_M1), ba máy thật (DEV_M2), tay cầm cầm trên tay (DEV_M3), một người chơi mới đi qua màn mở đầu (DEV_M4). Ngày 2026-12-06 chủ dự án cho làm tiếp tới DEV_M4 dù DEV_M0 và DEV_M1 chưa đạt. R0 và R1 đã đạt. Tiến độ từng việc, cái gì đã kiểm bằng gì và cái gì chưa kiểm được ở [Docs/DEV_MILESTONES.md](Docs/DEV_MILESTONES.md).
- **Mốc art đang làm:** ART_M0 (hướng art và pipeline) và ART_M1 (khu chợ), theo [Docs/ART_MILESTONES.md](Docs/ART_MILESTONES.md). Từ 2026-12-28 đây là project Unreal duy nhất: asset của luồng art (Houdini Engine, 33 công trình đã bake, bản đồ thành `L_Kingdom_Main`) nằm chung ở đây. Vòng chơi vẫn chạy trên bản khối xám, chưa dùng asset nào của luồng art.
- **Chơi được gì:** game mở vào màn phòng chơi (`L_Frontend`): tạo phòng hoặc tìm phòng trên mạng LAN, chọn Golem. Thế giới mới bắt đầu bằng giấc mơ mở đầu với Xeros, rồi ngày đầu được dẫn từng bước và đêm đầu. Sau đó là vòng ngày-đêm trên khu chợ dạng khối xám (`L_M1_Market`): buổi sáng, 3 giờ tự do (dò manh mối, lò rèn, trò chuyện), cổng mơ, sảnh mơ với cửa hàng sách, 3 sân Xenon, điểm nghỉ, kẻ canh giữ sinh theo seed với lõi trắng, màn kết quả, rồi sang ngày kế. Có DreamCoin, 11 sách bậc 1, 6 lá tarot, vũ khí tới bậc 3, Little Princess, lưu game riêng cho host và từng khách, giao diện CommonUI bằng tiếng Anh và tiếng Việt, bàn phím với chuột và tay cầm. Sân M0 (`L_M0_ColorArena`) vẫn mở được. Để đi thử thành phố bằng nhân vật góc nhìn thứ ba, mở `/Game/Kingdom/Maps/L_Kingdom_Main` rồi bấm Play ([Docs/Art/kingdom_map.md](Docs/Art/kingdom_map.md)).
- **Mã nguồn:** 14 module C++ trên GAS, StateTree, Enhanced Input, CommonUI; 105 test tự động, lượt gần nhất `M4-full-2` ngày 2026-12-06: 89 đạt, 16 đạt kèm cảnh báo, 0 hỏng. Chi tiết ở [Docs/CODE_BASELINE.md](Docs/CODE_BASELINE.md).
- **Chưa có:** art, Steam (phòng qua Steam, mời bạn, relay, Steam Cloud, thành tựu), tinh anh và hai loại Xenon còn lại, dream stone, độ khó 2 và 3, bốn khu còn lại, trận Xeros thật.

## Nguyên tắc làm việc

1. **Chứng minh game vui trước khi làm nội dung.** Mốc DEV_M0 (luật trộn màu) và DEV_M1 (core loop một khu) phải đạt trước khi làm mốc dev nào sau đó; ngoại lệ duy nhất là DEV_M2 tới DEV_M4, chủ dự án cho làm trước ngày 2026-12-06.
2. **Mọi con số nằm trong dữ liệu.** Máu, sát thương, thời gian, giá và tỉ lệ rơi đặt trong DataTable hoặc DataAsset.
3. **Host quyết định kết quả trận đấu.** Client chỉ dự đoán hiệu ứng hình ảnh và chuyển động của chính mình.
4. **Hệ thống cũ không dùng nữa thì xoá hẳn.** Không giữ thư mục lưu hay bản sao; bản cũ nằm trong lịch sử git (chỉ dẫn của chủ dự án, 2026-11-13).
5. **Mỗi hệ thống mới có test tự động.** Không ghi PASS cho thứ chưa chạy.
6. **Không tạo file `.uasset` hoặc `.umap` giả bằng text.**

## Chạy project

- Engine: Unreal Engine 5.8 (bản đang cài và đã chạy test là 5.8.4). Không tự nâng engine.
- Mở file `.uproject` trong thư mục này. Sau khi đổi tên hoặc thêm module, tạo lại project file rồi build cấu hình Development Editor, Win64.
- Bản đồ mặc định và phím điều khiển hiện tại ghi ở [Docs/CODE_BASELINE.md](Docs/CODE_BASELINE.md).
