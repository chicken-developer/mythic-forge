# Milestone của luồng art

Cập nhật 2026-12-20 (bảng chia mốc được duyệt ngày 2026-12-04). Đây là một trong hai luồng độc lập; luồng kia là [DEV_MILESTONES.md](DEV_MILESTONES.md). Quy tắc chung, hợp đồng ghép giữa hai luồng và các cổng phát hành nằm ở [MILESTONES.md](MILESTONES.md).

**Chủ dự án duyệt sáu mốc của luồng này ngày 2026-12-04.** Trước ngày đó chưa có tài liệu nào chia mốc cho art: kế hoạch cũ chỉ ghi "art làm song song và ghép vào từ M2". Phạm vi từng mốc dưới đây được suy ra từ GAME_DESIGN.md (nhân vật, thế giới, phạm vi bản Early Access), DEV_SPEC mục 15 và 16, và hai tài liệu hình ảnh giấc mơ ở `Docs/Art/` (`art_define_HSR_bong_bong_ky_uc.md`, `TECH_DREAM_VISUALS.md`).

**Trạng thái ngày 2026-12-20.** Chủ dự án chọn pipeline một hip cho mỗi loại công trình. `TDGAssets/Houdini/medieval_building.hip` (14 nhà) và `fortification.hip` (12 mảnh, vòng thành) được dựng bằng script `AIWorkspace/houdini_build/`; cả 26 công trình cook 0 lỗi, 0 warning, QA = 0. Houdini Engine bake cả 26 vào `/Game/TestBuilding` (`BP_TB_<preset>`, map `TestBuilding`). Bản đồ `L_Kingdom_Main` dùng 195 `BP_TB_med_*`. Pipeline kt cũ và data của nó đã xoá (lịch sử git giữ lại). Chi tiết: `TDGAssets/Houdini/<hip>_README.md`.

**Cách làm việc (từ 2026-12-20).** Hai hip công trình được sinh bằng script `AIWorkspace/houdini_build/` cho tới khi chủ dự án chốt là ổn định; sau đó hip là nguồn và được sửa tay. Phần art còn lại làm tay trong Houdini, Maya, Blender, ZBrush, Substance và Unreal; AI hỗ trợ bằng cách điều khiển desktop (nhìn màn hình, bấm, gõ) khi chủ dự án cho phép từng phần mềm. Mỗi thay đổi ghi một dòng vào mục Lịch sử của README hip hoặc `ThreeDreamGolems/Docs/Art/changelog/<asset>.md`.

**Luồng art không chờ code của game.** Asset được làm trong `TDGAssets/` (Houdini, Refs, Substance), xuất và duyệt trong project Unreal `TDGAssets/UnrealEngine_Render` (`TDKProps.uproject`) bằng map duyệt của nó. Không mốc nào dưới đây cần build game `ThreeDreamGolems`. Kích thước, tên socket và thời lượng animation mà asset phải theo nằm trong hợp đồng ghép ở [MILESTONES.md](MILESTONES.md).

## Bảng tổng

| Mốc | Tên | Mục đích | Trạng thái |
|---|---|---|---|
| ART_M0 | Hướng art và pipeline | Chốt hình ảnh hai thế giới; mỗi loại asset có một đường đi đã chạy thử | Đang làm |
| ART_M1 | Khu chợ | Một khu trọn vẹn: bản đời thực và bản giấc mơ dùng chung hình khối | Đang làm |
| ART_M2 | Nhân vật lõi | Ba Golem, Little Princess, hai loại Xenon, một kẻ canh giữ, ba nhân vật ban ngày, có animation | Chưa bắt đầu |
| ART_M3 | Giao diện, hiệu ứng, âm thanh của lát cắt | Bộ hình cho 10 màn hình, ký hiệu nguyên tố, hiệu ứng trộn màu, ảnh trang Steam | Chưa bắt đầu |
| ART_M4 | Đủ nội dung | Bốn khu còn lại, các loại Xenon và kẻ canh giữ còn lại, Xeros, icon, đoạn cảnh | Chưa bắt đầu |
| ART_M5 | Hoàn thiện phát hành | LOD, collision, ngân sách hiệu năng, font ba ngôn ngữ, ảnh và trailer bản phát hành | Chưa bắt đầu |

Trạng thái dùng một trong bốn giá trị: Chưa bắt đầu, Đang làm, Đạt, Bị chặn. Chỉ ghi Đạt khi mọi điều kiện đạt đã được kiểm tra thật và chủ dự án đã duyệt.

Thứ tự trong luồng art: ART_M1, ART_M2 và ART_M3 không phụ thuộc nhau và làm song song được sau khi phần pipeline tương ứng của ART_M0 xong. ART_M4 nhân rộng những gì ba mốc đó đã chốt.

## Điểm còn mở

Việc duyệt ngày 2026-12-04 là duyệt cách chia mốc. Ba điểm sau chưa được quyết định:

1. **Âm thanh** có thuộc luồng art hay không. Nó đang được ghi ở ART_M0 và ART_M3 kèm ghi chú chờ quyết định.
2. **Cung điện** chưa có thiết kế từ khi bỏ nhà gothic ngày 2026-11-28; việc này thuộc ART_M4.
3. **Thời điểm làm Xenon và kẻ canh giữ** (ART_M2): làm ngay, hay chờ playtest DEV_M0 chốt luật trộn màu.
4. **Kiểm tra asset**: từ 2026-12-14 không còn script QA. Điều kiện "Đạt" dựa vào node `OUT_QA` của HDA (xem trong Houdini), kiểm tra bằng mắt và trong Unreal.

## ART_M0. Hướng art và pipeline

| Việc | Hiện có | Còn thiếu |
|---|---|---|
| Hình ảnh hai thế giới (đời thực và giấc mơ "Bong bóng ký ức") | Art define H và tài liệu kỹ thuật; demo Day, Night, Dream trên `L_Kingdom_Main` (`/Game/DreamDemo`) | Kết quả sáu bài thử T1–T6 của art define: repo không ghi. Repo cũng không ghi việc chủ dự án đã duyệt hướng này hay chưa |
| Pipeline nhà | Một hip `TDGAssets/Houdini/medieval_building.hip`: HDA `tdg::medieval_building::1.0` và 13 module `tdg::med_*` nhúng trong hip, 14 preset trong HDA, ngói là instance (màu mái theo nhà), QA trong hip, 14/14 nhà QA = 0. Unreal: `/Game/TestBuilding`, mỗi nhà một `BP_TB_<id>`, khớp Houdini. Chi tiết và checklist: `medieval_building_README.md` | Nội thất vào được và cửa mở được (đợt sau); khung mái đầy đủ (kèo, lati); đà áp tường của mái che; chủ dự án mở hip duyệt và chốt ổn định |
| Pipeline kit (module dùng chung) | Từ 2026-12-20 kit dựng procedural trong hip (ngói của nhà; corbel, finial, đai sắt, cánh cửa, khung lỗ châu mai của tường thành), Houdini Engine bake thành `/Game/TestBuilding/Kit/SM_*`. Kit Maya/Blender cũ đã xoá | Kit cần sculpt riêng (khi chủ dự án yêu cầu); ZBrush chưa dùng được |
| Pipeline tường thành | Một hip `TDGAssets/Houdini/fortification.hip`: HDA `tdg::fortification::1.0` và 12 component `tdg::fort_*` nhúng trong hip (network của `kt::fort_piece` 1.2 giữ nguyên, Python thay bằng VEX), 12 preset trong HDA, layout vòng thành trong hip, kit procedural. Unreal: 12 `BP_TB_fort_*` trong `/Game/TestBuilding`, khớp Houdini. Chi tiết: `fortification_README.md` | Collision, cầu thang; vòng thành đặt lên địa hình và vào bản đồ Kingdom (trên bản đồ tường vẫn là khối cơ bản); chủ dự án duyệt |
| Vật liệu tiling | 3 bộ Substance của tường thành: `castle_stone`, `castle_paving`, `castle_trim` (`TDGAssets/SubstanceDesigner`), dùng trong master `M_TB_Building` của `/Game/TestBuilding` (texture nhân vertex color của tab Look) | Vật liệu cho nhà (gỗ, vữa, ngói); gỗ, vữa, mái đang là màu phẳng theo bảng màu từng nhà |
| Pipeline nhân vật: model, rig, quy cách xương, socket khoảng trống | Chỉ có Mannequin của engine | Toàn bộ |
| Pipeline animation | Animation của Mannequin đang dùng trong game | Toàn bộ |
| Ký hiệu nguyên tố và kiểu giao diện | Ký hiệu tạm bằng chữ (`^`, `O`, `~`) | Toàn bộ. DEV_SPEC mục 15: hình dạng cuối cùng do art quyết định |
| Hiệu ứng | Hiệu ứng giấc mơ trong demo (vân gợn, bong bóng, bụi) | Hiệu ứng của trận đấu: trạng thái khoảng trống, đặt màu, Xenon lấy lại màu |
| Âm thanh | Không có | Chưa nằm trong kế hoạch nào: cần chủ dự án quyết định có thuộc luồng này không |

Các thử nghiệm bên lề (Godot qua HEGo, Maya làm trạm giữa Houdini và engine, Blender bake, pilot ngói, hai project TestNewPipeline) đã kết thúc và bị xoá; lịch sử git giữ lại.

**Đạt khi:** mỗi loại asset (nhà, tường thành, nhân vật, animation, hiệu ứng, giao diện) có một mẫu đi trọn từ file nguồn tới `TDGAssets` và qua bước kiểm tra của loại đó; sáu bài thử T1–T6 có kết quả ghi lại; chủ dự án duyệt hướng hình ảnh.

## ART_M1. Khu chợ

Khu để học luật: gần Cổng Bắc, nhiều sạp hàng và vật cản (GAME_DESIGN.md, mục Thế giới).

| Việc | Hiện có | Còn thiếu |
|---|---|---|
| Nhà của khu chợ | 14 nhà medieval dạng Blueprint; bản đồ Kingdom đã đặt nhà lên các ô quận thương mại (gồm khu gần Cổng Bắc) | Chọn nhà và bố trí riêng cho khu chợ |
| Cổng Bắc và tường thành quanh khu | 12 mảnh tường, tháp, cổng | Đặt vào khu; collision; cầu thang |
| Bố cục khu theo kích thước sân của hợp đồng ghép: 5 sân đấu, chỗ kẻ canh giữ, điểm thức dậy, cổng mơ, sảnh mơ, điểm nghỉ | `L_Kingdom_Main`: địa hình có texture, 195 nhà mới, tường, tháp, cổng và cung điện còn là khối cơ bản | Bố cục riêng của khu chợ với các khoảng trống đúng kích thước |
| Mặt đất và địa hình | Vật liệu `castle_paving` | Địa hình và mặt đường của khu |
| Sạp hàng, vật cản, đồ trang trí | Không có | Toàn bộ |
| Bản đời thực (ban ngày) và bản giấc mơ dùng chung hình khối | Demo ba trạng thái trên quảng trường của `L_Kingdom_Main` | Áp cho khu chợ. Năm đèn `KD_*` của bản đồ mất tag `DreamState` / `State_Day` khi bản đồ được dựng lại ngày 2026-12-14: gắn lại bằng tay (xem `TDGAssets/UnrealEngine_Render/Tools/DreamDemo/README.md`) |
| Bốn mức màu của khu (trạng thái khu) | Nhà mang màu theo bảng màu từng nhà (tab Look của `tdg::medieval_building`, thành vertex color trong Unreal) | Thử khu ở 4 mức bão hoà |

**Đạt khi:** có một map duyệt của khu chợ trong `TDGAssets`, đi lại được bằng Mannequin, xem được ở cả bản đời thực và bản giấc mơ; nhà và tường qua bước kiểm tra của chúng; chi phí thêm của giấc mơ nằm trong ngân sách của `TECH_DREAM_VISUALS.md` mục 9; chủ dự án duyệt.

## ART_M2. Nhân vật lõi

| Việc | Số lượng | Hiện có |
|---|---|---|
| Ba Golem điều khiển: Mars (Warrior, Earth), Jupiter (Hunter, Sky), Neptune (Mage, Sea), kèm vũ khí | 3 | Mannequin |
| Little Princess dạng tinh linh | 1 | Quả cầu trắng |
| Xenon bóng đêm: Lính và Khiên, to gấp 2–3 lần Golem, có chỗ đặt khoảng trống | 2 | Trụ xám |
| Kẻ canh giữ: khung `Sentinel` với bốn khoảng trống và lõi trắng | 1 | Trụ xám lớn |
| Nhân vật ban ngày: Princess phù thủy, thầy Boro, Golem lai màu | 3 kiểu | Cột màu |
| Animation theo thời lượng của hợp đồng ghép: đòn nhẹ, đòn nặng có lấy đà, né, động tác class, gục, cứu; Xenon báo trước, ra đòn, choáng, được trả màu | Một bộ cho mỗi nhân vật | Animation của Mannequin |

**Đạt khi:** mọi nhân vật trên đứng được trong một map duyệt của `TDGAssets` với đủ bộ animation, đúng tỉ lệ và tên socket của hợp đồng ghép; bài thử T3 (đọc được bảy màu khoảng trống trên Xenon ở 25 m) và T4 đạt; chủ dự án duyệt.

Hình dáng Xenon và kẻ canh giữ phụ thuộc cách khoảng trống hoạt động. Luật đó được playtest ở DEV_M0; nếu playtest buộc đổi luật thì phần này có thể phải làm lại.

## ART_M3. Giao diện, hiệu ứng, âm thanh của lát cắt

| Việc | Hiện có |
|---|---|
| Bộ hình cho 10 màn hình của DEV_SPEC mục 15 | Không có |
| Ký hiệu ba nguyên tố (tam giác, tròn, sóng) đọc được với người mù màu, và bảy màu khoảng trống | Ký hiệu tạm bằng chữ |
| Icon cho 11 sách bậc 1 và 6 lá tarot đầu | Không có |
| Hiệu ứng trận đấu: khoảng trống mở, đang trộn, bị khoá, đã lấp; đặt màu; Xenon lấy lại màu; cổng mơ | Không có |
| Âm thanh của lát cắt | Không có; chờ quyết định ở ART_M0 |
| Ảnh cho trang Steam | Không có |

**Đạt khi:** bộ hình, icon và hiệu ứng xem được trong `TDGAssets` theo quy cách của hợp đồng ghép; ký hiệu nguyên tố đọc được ở thang xám; chủ dự án duyệt.

## ART_M4. Đủ nội dung

| Việc | Số lượng | Hiện có |
|---|---|---|
| Khu còn lại: quảng trường, khu lò rèn, bến cảng, cung điện | 4 | Bản đồ cả thành với 195 nhà mới; bộ nhà và tường dùng chung. Ô cung điện đang là khối thay thế: nhà gothic đã bị bỏ ngày 2026-11-28, cung điện chưa có thiết kế |
| Xenon bóng đêm còn lại: Ném và Húc; bản tinh anh của cả bốn loại | 2 loại, 4 bản tinh anh | Không có |
| Khung kẻ canh giữ còn lại | 2 | Không có |
| Xeros, và Xeros phiên bản Fey cho cảnh kết | 2 | Không có |
| Icon: 11 sách, 15 dream stone, 16 lá tarot còn lại | 42 | Không có |
| Đoạn cảnh: mở đầu, 4 đoạn nguồn gốc Lithea, kết | 6 | Không có |

**Đạt khi:** mọi mục trên xem được trong `TDGAssets` và qua bước kiểm tra của loại đó, và chủ dự án duyệt.

## ART_M5. Hoàn thiện phát hành

| Việc | Ghi chú |
|---|---|
| LOD, collision, ngân sách tam giác và texture cho mọi asset | Đo trong `TDGAssets` |
| Font cho ba ngôn ngữ: Anh, Việt, Trung giản thể | Kiểm đủ ký tự |
| Ảnh và trailer của bản phát hành | Trailer quay từ bản build đã ghép, xem cổng G2 |
| Rà lại toàn bộ theo góp ý playtest | |

**Đạt khi:** mọi asset qua bước kiểm tra và nằm trong ngân sách hiệu năng; ba bộ font hiện đủ ký tự; chủ dự án duyệt.
