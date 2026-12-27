# Milestones

Cập nhật 2026-12-04. Từ ngày này kế hoạch chia thành hai luồng độc lập, mỗi luồng một file:

| Luồng | File | Làm ở đâu | Nghiệm thu bằng gì |
|---|---|---|---|
| Dev | [DEV_MILESTONES.md](DEV_MILESTONES.md) | `ThreeDreamGolems/` | Test tự động và playtest trên bản khối xám |
| Art | [ART_MILESTONES.md](ART_MILESTONES.md) | `TDGAssets/` (Houdini, Refs, Substance), duyệt trong các map art của `ThreeDreamGolems` | Cổng QA, map duyệt, chủ dự án duyệt |

File này giữ những gì chung cho cả hai: quy tắc, hợp đồng ghép, các điểm ghép và các cổng phát hành. Đặc tả của từng hệ thống nằm ở [DEV_SPEC.md](DEV_SPEC.md).

Chủ dự án duyệt cách chia này, gồm sáu mốc của luồng art, ngày 2026-12-04. Các điểm còn mở của luồng art ghi ở đầu [ART_MILESTONES.md](ART_MILESTONES.md).

## Bảng tổng

| Dev | Trạng thái | Art | Trạng thái |
|---|---|---|---|
| R0. Dọn repo và đổi tên | Đạt | ART_M0. Hướng art và pipeline | Đang làm |
| R1. Tắt hệ thống cũ | Đạt | ART_M1. Khu chợ | Đang làm |
| DEV_M0. Luật trộn màu | Đang làm: code xong, chờ playtest | ART_M2. Nhân vật lõi | Chưa bắt đầu |
| DEV_M1. Core loop | Đang làm: code xong, chờ playtest | ART_M3. Giao diện, hiệu ứng, âm thanh của lát cắt | Chưa bắt đầu |
| DEV_M2. Phiên chơi co-op | Chưa bắt đầu | ART_M4. Đủ nội dung | Chưa bắt đầu |
| DEV_M3. Giao diện và điều khiển | Chưa bắt đầu | ART_M5. Hoàn thiện phát hành | Chưa bắt đầu |
| DEV_M4. Mở đầu, dẫn dắt và thoại | Chưa bắt đầu | | |
| DEV_M5. Chỗ cắm asset | Chưa bắt đầu | | |
| DEV_M6. Đủ hệ thống và nội dung | Chưa bắt đầu | | |
| DEV_M7. Sẵn sàng phát hành | Chưa bắt đầu | | |
| DEV_STEAM. Tích hợp Steam | Chưa bắt đầu | | |

Hai cột không khớp theo hàng: mốc cùng hàng không phải là một cặp. Chỗ hai luồng gặp nhau là các điểm ghép và cổng phát hành bên dưới.

## Quy tắc

- **Hai luồng không chặn nhau.** Không mốc dev nào có điều kiện đạt cần asset thật, và không mốc art nào có điều kiện đạt cần build game. Mốc dev nghiệm thu trên bản khối xám; mốc art nghiệm thu trong `TDGAssets`.
- **Trong luồng dev: không làm mốc nào sau DEV_M1 khi DEV_M0 và DEV_M1 chưa đạt** (DEV_SPEC mục 17). Nếu luật trộn màu không vui thì sửa luật trước.
- **Steam là một mốc riêng, DEV_STEAM.** Các mốc DEV_M0–DEV_M7 là logic game và không gọi tới Steam; ranh giới trong code ghi ở cuối [DEV_MILESTONES.md](DEV_MILESTONES.md).
- **Ghép là sửa dữ liệu, không sửa luật.** Đưa asset thật vào game là trỏ chỗ cắm sang asset mới. Nếu một lần ghép buộc phải sửa code luật chơi thì hợp đồng ghép đang thiếu, và phải bổ sung hợp đồng trước.
- **Mọi con số thiết kế nằm trong dữ liệu**, kể cả các con số của hợp đồng ghép.
- Trạng thái dùng một trong bốn giá trị: Chưa bắt đầu, Đang làm, Đạt, Bị chặn. Chỉ ghi Đạt khi mọi điều kiện đạt đã được kiểm tra thật.

## Hợp đồng ghép

Hai luồng độc lập được là nhờ thoả thuận này. Dev hứa chỗ cắm, art hứa quy cách; không bên nào cần xem việc của bên kia.

**Dev hứa:**

- Mỗi thứ người chơi nhìn thấy (nhân vật, vũ khí, Xenon, kẻ canh giữ, nhân vật ban ngày, khu, icon, hiệu ứng, âm thanh, kiểu giao diện) được game lấy qua một definition, và luôn có bản khối xám mặc định.
- Một validator báo chỗ cắm trống hoặc asset sai quy cách.
- Việc này là mốc DEV_M5. Trước đó game chỉ dùng bản khối xám.

**Art hứa:** asset theo đúng các số dưới đây và qua cổng QA của loại đó trong `TDGAssets`.

| Quy cách | Giá trị | Nguồn |
|---|---|---|
| Tỉ lệ Golem | Cỡ Mannequin của engine | Bản khối xám hiện tại |
| Tỉ lệ Xenon bóng đêm | To gấp 2–3 lần Golem | GAME_DESIGN.md |
| Số khoảng trống cần chỗ đặt | Lính 3, Khiên 4 (xen kẽ khiên và lưng), kẻ canh giữ 4 và một lõi trắng | DEV_SPEC mục 6 và 7 |
| Lấy đà đòn nặng | 0,8 giây; Mars 1,0 giây | DEV_SPEC mục 4 |
| Né | Miễn sát thương 0,35 giây | DEV_SPEC mục 4 |
| Màu và ký hiệu | 7 màu khoảng trống; 3 ký hiệu nguyên tố luôn hiện | DEV_SPEC mục 5 và 15 |
| Sân đấu | Khoảng trống 18 × 18 m | Bản khối xám hiện tại (`L_M1_Market`) |
| Chỗ kẻ canh giữ | Khoảng trống 26 × 26 m | Bản khối xám hiện tại |
| Mỗi khu | 5 sân đấu, 1 chỗ kẻ canh giữ, điểm thức dậy, cổng mơ, sảnh mơ, điểm nghỉ | Vòng ngày-đêm của DEV_M1 |
| Thành Golem | Khoảng 290 × 220 m, chênh cao 8–12 m | GAME_DESIGN.md |
| Chi phí thêm của giấc mơ | Tối đa 1,5 ms GPU ở 1080p | `TECH_DREAM_VISUALS.md` mục 9 |

Hai số của sân đấu và chỗ kẻ canh giữ là số của bản khối xám, đặt khi làm DEV_M1 và chưa qua playtest. Tên socket, bộ xương và danh sách animation đầy đủ chưa có: chúng được viết khi làm chỗ cắm ở DEV_M5 và pipeline nhân vật ở ART_M0, và ghi thêm vào bảng này.

## Điểm ghép

Một điểm ghép làm được khi cả mốc dev lẫn mốc art của nó đã Đạt. Nó không thuộc luồng nào và không đổi điều kiện đạt của mốc nào.

| Điểm ghép | Nội dung | Cần dev | Cần art | Trạng thái |
|---|---|---|---|---|
| J1 | Khu chợ thật vào game, có cả bản giấc mơ | DEV_M5 | ART_M1 | Chưa làm được |
| J2 | Nhân vật lõi và animation vào game | DEV_M5 | ART_M2 | Chưa làm được |
| J3 | Giao diện, icon, hiệu ứng, âm thanh của lát cắt vào game | DEV_M3, DEV_M5 | ART_M3 | Chưa làm được |
| J4 | Bốn khu còn lại, Xenon, kẻ canh giữ, Xeros, icon và đoạn cảnh vào game | DEV_M5, DEV_M6 | ART_M4 | Chưa làm được |

## Cổng phát hành

Những điều kiện của kế hoạch cũ cần cả hai luồng thì nằm ở đây, không nằm trong mốc nào.

| Cổng | Cần | Đạt khi |
|---|---|---|
| G1. Lát cắt hoàn chỉnh | DEV_M2, DEV_M3, DEV_M4, DEV_M5, DEV_STEAM, ART_M1, ART_M2, ART_M3, J1–J3 | Ba người ở ba nơi chơi trọn 3 ngày-đêm qua Steam trên bản đã ghép, không lỗi chặn; bản build dùng được để quay trailer và làm trang Steam |
| G2. Early Access | DEV_M6, DEV_M7, DEV_STEAM, ART_M5, J4 | Không còn lỗi chặn; một người chơi mới đi hết bản Early Access mà không cần hỗ trợ |

## Mốc cũ thành gì

DEV_SPEC mục 17 vẫn dùng tên M0–M4. DEV_SPEC là bản sao tab Dev trong tài liệu thiết kế của chủ dự án nên tên mốc không được đổi ở đó.

| Mốc cũ | Phần code | Phần art | Điều kiện cần cả hai |
|---|---|---|---|
| M0. Luật trộn màu | DEV_M0 | Không cần art | — |
| M1. Core loop | DEV_M1 | Không cần art | — |
| M2. Một khu hoàn chỉnh | DEV_M2, DEV_M3, DEV_M4, DEV_M5, và phần phiên chơi của DEV_STEAM | ART_M1, ART_M2, ART_M3 | G1 |
| M3. Đủ nội dung | DEV_M6 | ART_M4 | — |
| M4. Phát hành Early Access | DEV_M7, và phần Steam Cloud, thành tựu của DEV_STEAM | ART_M5 | G2 |

ART_M0 không có mốc cũ tương ứng: việc dựng pipeline và chốt hướng hình ảnh trước đây không được ghi thành mốc.

## Kế hoạch `imp_plan` cũ đi đâu

Bộ mốc M0–M4 ra đời ngày 2026-11-12 để thay các file `imp_plan_m00` tới `imp_plan_m12`. Bảng dưới ghi số phận của kế hoạch đó; trong cột "Số phận", M2, M3 và M4 là tên mốc trước ngày 2026-12-04.

| Mốc cũ | Nội dung | Số phận |
|---|---|---|
| M0–M4 | Nền tảng, đội ba nhân vật, GAS, combat, AI | Đã làm, giữ làm nền |
| M5, M5.5, M5.6 | RPG loop, 9 spec, trang bị 12 ô | Đã làm, bị thay ở R1 |
| M6 | Khung quest, dialogue, world, save | Đã làm, thu gọn ở R1 và M1 |
| M6.5 | XP, mở khoá, kinh tế campaign | Chưa làm, bỏ |
| M7, M7.5 | Giao diện campaign, bản đồ, chất lượng encounter | Làm một phần; giữ settings và HUD, bỏ phần campaign |
| M8 | Steam co-op, gia cố lưu game | Chưa làm, chuyển sang M2 và M4 |
| M9–M12 | Cổng sản xuất, nội dung cốt truyện, beta, phát hành | Chưa làm, thay bằng M3 và M4 |
