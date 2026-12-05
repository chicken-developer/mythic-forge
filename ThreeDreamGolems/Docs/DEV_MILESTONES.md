# Milestone của luồng dev

Cập nhật 2026-12-06. Đây là một trong hai luồng độc lập; luồng kia là [ART_MILESTONES.md](ART_MILESTONES.md). Quy tắc chung, hợp đồng ghép giữa hai luồng và các cổng phát hành nằm ở [MILESTONES.md](MILESTONES.md). Đặc tả của từng hệ thống nằm ở [DEV_SPEC.md](DEV_SPEC.md).

**Luồng dev không chờ art.** Mọi mốc dưới đây làm và nghiệm thu trên bản khối xám: Mannequin, khối cơ bản, chữ. Thứ gì người chơi nhìn thấy đều có một bản khối xám mặc định, nên game luôn chạy được dù luồng art đang ở đâu.

**Tên mốc.** Trước ngày 2026-12-04 các mốc tên là M0–M4 và gộp cả code lẫn art. Phần code của chúng nay là các mốc DEV dưới đây:

| Mốc cũ | Phần code nay là |
|---|---|
| M0 | DEV_M0 |
| M1 | DEV_M1 |
| M2 | DEV_M2, DEV_M3, DEV_M4, DEV_M5, và phần phiên chơi của DEV_STEAM |
| M3 | DEV_M6 |
| M4 | DEV_M7, và phần Steam Cloud, thành tựu của DEV_STEAM |

Các ghi chép tiến độ của R0, R1, DEV_M0 và DEV_M1 bên dưới được giữ nguyên văn như lúc viết: trong đó "M0", "M1", "M2", "M3", "M4" là tên cũ, đọc theo bảng trên. Tên test, tên nhánh, tên lượt chạy (`M1-full-5`) và số mốc của Bootstrap (`-Milestone 10`, `11`) không đổi.

**Steam là một mốc riêng** (theo yêu cầu của chủ dự án ngày 2026-12-04). Mọi thứ gọi tới Steam nằm ở DEV_STEAM; các mốc DEV_M0–DEV_M7 là logic game và không phụ thuộc Steam, mỗi mốc một mảng việc. Ranh giới trong code ghi ở mục "Ranh giới giữa logic game và Steam".

## Bảng tổng

| Mốc | Tên | Mục đích | Trạng thái |
|---|---|---|---|
| R0 | Dọn repo và đổi tên | Xoá tài liệu cũ, đổi Knight thành Golem, build và test lại | Đạt |
| R1 | Tắt hệ thống cũ | Đưa những hệ thống thiết kế mới không dùng ra khỏi build | Đạt |
| DEV_M0 | Luật trộn màu | Biết luật trộn màu có vui hay không | Đang làm: code xong, chờ playtest |
| DEV_M1 | Core loop | Biết vòng ngày-đêm có khiến người chơi quay lại hay không | Đang làm: code xong, chờ playtest |
| DEV_M2 | Phiên chơi co-op | Ba máy chơi được trọn vòng với nhau, không cần Steam | Đang làm: code xong, chờ thử trên ba máy |
| DEV_M3 | Giao diện và điều khiển | Đủ màn hình, chơi được bằng tay cầm, chữ lấy từ bảng | Đang làm: code xong, chờ thử bằng tay cầm thật |
| DEV_M4 | Mở đầu, dẫn dắt và thoại | Người chơi mới được dẫn vào game | Đang làm: code xong, chờ người chơi mới thử |
| DEV_M5 | Chỗ cắm asset | Phần của dev trong hợp đồng ghép với luồng art | Chưa bắt đầu |
| DEV_M6 | Đủ hệ thống và nội dung | Đi được từ mở đầu tới kết bản Early Access trên bản khối xám | Chưa bắt đầu |
| DEV_M7 | Sẵn sàng phát hành | Cân bằng, ngôn ngữ, tối ưu, sửa lỗi | Chưa bắt đầu |
| DEV_STEAM | Tích hợp Steam | Phòng, mời bạn, relay, Steam Cloud, thành tựu | Chưa bắt đầu |

Trạng thái dùng một trong bốn giá trị: Chưa bắt đầu, Đang làm, Đạt, Bị chặn. Chỉ ghi Đạt khi mọi điều kiện đạt đã được kiểm tra thật, có log hoặc kết quả playtest kèm theo.

Quy tắc về thứ tự trong luồng dev, lấy từ DEV_SPEC mục 17 ("không làm M2 khi M0 và M1 chưa đạt"): **không làm mốc nào sau DEV_M1 khi DEV_M0 và DEV_M1 chưa đạt.** Nếu luật trộn màu không vui ở DEV_M0 thì sửa luật trước.

**Ngoại lệ do chủ dự án quyết định ngày 2026-12-06:** chủ dự án yêu cầu làm tiếp tới hết DEV_M4 trong khi DEV_M0 và DEV_M1 còn chờ playtest. Vì vậy DEV_M2, DEV_M3 và DEV_M4 được làm trước khi hai mốc đầu đạt. Rủi ro đi kèm vẫn như quy tắc đã nêu: nếu playtest DEV_M0 đòi sửa luật trộn màu thì giao diện và phần dẫn dắt viết trên luật hiện tại có thể phải sửa theo.

Sau DEV_M1, các mốc DEV_M2, DEV_M3, DEV_M4 và DEV_M5 không phụ thuộc nhau, trừ một chỗ: màn "Phòng chơi" của DEV_M3 dùng giao diện phiên chơi của DEV_M2. DEV_M6 cần DEV_M1; DEV_M7 làm sau DEV_M6. DEV_STEAM cần DEV_M2 và phải xong trước khi phát hành; ngoài hai điều đó nó xếp vào lúc nào cũng được.

## R0. Dọn repo và đổi tên

Đã xong ngày 2026-11-12. Kết quả, lệnh đã chạy và những gì chưa chạy ghi ở [REFACTOR_REPORT.md](REFACTOR_REPORT.md). Còn một việc cho chủ dự án: mở editor có giao diện và chơi thử bản đồ mặc định.

| Việc | Xong khi |
|---|---|
| Commit nguyên trạng trước khi sửa | Có một commit checkpoint trên nhánh riêng |
| Xoá tài liệu và nội dung cũ | Thư mục project chỉ còn `README.md`, `CODING_RULES.md` và `Docs/` là tài liệu |
| Mở `.gitignore` cho tài liệu | `git status` thấy `README.md`, `CODING_RULES.md`, `Docs/**` |
| Đổi tên project, module, class, file | Không còn chuỗi `Knight` trong `Source/`, `Config/`, `Scripts/`, trừ redirect |
| Đổi thư mục nội dung `/Game/Knight` | Editor mở được bản đồ mặc định, không có lỗi thiếu asset |
| Build và test | Editor build thành công; bộ test tự động chạy lại, kết quả ghi trong báo cáo |

## R1. Tắt hệ thống cũ

Đã xong ngày 2026-11-13, xem [R1_REPORT.md](R1_REPORT.md). Theo chỉ dẫn của chủ dự án, hệ thống cũ được xoá hẳn thay vì chỉ đưa ra khỏi build; bản cũ còn trong lịch sử git.

Mục đích là để mã nguồn khớp với thiết kế mới trước khi viết thêm.

| Việc | Module | Xong khi |
|---|---|---|
| Bỏ 9 spec và tài nguyên kiểu mana; mỗi nhân vật còn một class cố định | `GolemAbilitySystem`, `GolemItems` | Ba nhân vật vào trận chỉ với bộ động tác có sẵn |
| Gán ba nhân vật chuẩn thành Mars, Jupiter, Neptune với nguyên tố Earth, Sky, Sea | `GolemCore`, `GolemFramework` | Definition và stable ID dùng tên mới |
| Bỏ 12 ô trang bị, loot và các chỉ số Crit, Haste, Mastery, Versatility | `GolemItems`, `GolemAbilitySystem` | Còn 4 chỉ số: `MaxHealth`, `Power`, `Agility`, `ColorHold` |
| Bỏ campaign cũ: hai nhiệm vụ demo, di chuyển nhanh giữa vùng, minimap | `GolemQuest`, `GolemWorld`, `GolemUI` | Menu chính không còn đường vào campaign cũ |
| Gỡ các màn hình RPG cũ khỏi HUD | `GolemUI` | Không còn Specialization, Talents, Spellbook, Runes, Inventory |
| Tắt test của hệ thống đã tắt | `GolemDeveloper` | Bộ test còn lại chạy PASS; số test trước và sau được ghi lại |
| Cập nhật `CODING_RULES.md` nếu có quy tắc gắn với hệ thống đã bỏ | — | Không còn quy tắc nhắc tới spec, loot, campaign cũ |

Giữ nguyên: lõi combat, AI đồng đội, gục và hồi sinh, khung boss hai pha, khung cửa hàng, khung lưu game, settings.

## DEV_M0. Luật trộn màu

Đặc tả: DEV_SPEC mục 4, 5, 6 và 12.

| Việc | Module |
|---|---|
| Thêm `EElement` và GameplayTag `Element.Earth`, `Element.Sky`, `Element.Sea`; gán cho ba Golem | `GolemCore` |
| Bộ động tác có sẵn cho ba class: đòn nhẹ, đòn nặng có cờ `bAppliesColor`, né, động tác class | `GolemAbilitySystem`, `GolemCombat` |
| Đòn nặng tầm xa của Jupiter và Neptune: đạn bay thẳng 25 m, phải trúng đúng vùng khoảng trống. Code hiện chưa có đạn bay | `GolemCombat` |
| `UColorVoidComponent` với 5 trạng thái và luật chuyển trạng thái; replicate `State`, `AppliedElements`, `TimerEndServerTime` | `GolemCombat` |
| Thân xám nhận 10% sát thương; `VoidsToFill` và `MaxOpenVoids`: khoảng trống lộ lần lượt, mỗi lần lấp trừ `MaxHealth / VoidsToFill` và gây choáng; trạng thái `Restored` | `GolemCombat` |
| Hai loại Xenon dùng Mannequin phóng to: Lính (lấp 3, luôn `Open`) và Khiên (lấp 4, xen kẽ khiên và lưng) | `GolemAI` |
| Nút ra hiệu và dấu hiệu trên khoảng trống | `GolemCombat`, `GolemUI` |
| AI đồng đội: đáp lại dấu ra hiệu, tự bồi màu vào khoảng trống đang `Primed`, không bao giờ đánh sai màu, không tự mở đầu khoảng trống nào | `GolemAI` |
| Chỉ báo khoảng trống trong thế giới 3D: màu, ký hiệu nguyên tố, vòng đếm giờ | `GolemUI` |
| Một sân đấu hình khối xám; chơi 3 người qua listen server bằng OnlineSubsystemNull | `GolemWorld`, `ThreeDreamGolems` |
| Test tự động cho từng luật ở DEV_SPEC mục 5 | `GolemDeveloper` |

**Đạt khi:** 5 nhóm ba người chơi 15 phút. Ít nhất 4 nhóm tự hiểu luật trong 5 phút đầu mà không cần giải thích, và ít nhất 4 nhóm muốn chơi tiếp.

**Tiến độ ngày 2026-11-14** (nhánh `feature/r1-disable-legacy`, 56 test PASS, lượt `R1b-test-3`):

| Việc | Trạng thái |
|---|---|
| `EGolemElement`, tag `Element.*` và `Class.*`, gán cho ba Golem | Xong, có test |
| `UGolemColorVoidComponent`: 5 trạng thái, luật chuyển, replicate | Xong, 5 test luật |
| Thân xám 10%, lấp lần lượt theo `VoidsToFill`/`MaxOpenVoids`, trừ máu theo phần, choáng, `Restored`, lõi trắng | Xong, 3 test |
| `AGolemXenon` và `UGolemXenonDefinition`; màu khoảng trống sinh từ seed | Xong, có test |
| Chỉ số riêng của từng Golem (140/12/90/0, 90/10/110/0, 80/9/100/0,5) | Xong, nằm trong hero definition; `Agility` nhân vào tốc độ đi và thời gian hồi né |
| Đòn nhẹ 1,0 × `Power`, đòn nặng 2,5 × `Power` | Xong (`PowerScale` trong combat profile) |
| Lấy đà đòn nặng 0,8 giây, Mars 1,0 giây | Xong: phần lấy đà của animation được kéo cho đúng số giây, phần vung giữ tốc độ gốc. Đo trong phiên chơi thật: Mars bắt đầu vung sau khoảng 1,0 giây, búa chạm khoảng trống sau khoảng 1,65 giây |
| Né: miễn sát thương 0,35 giây, hồi 1,5 giây ở `Agility` 100 | Xong, số nằm trong combat profile |
| Đòn nặng cận chiến của Mars đặt màu | Xong, đã kiểm bằng cú vung thật trong PIE |
| Đòn nặng tầm xa của Jupiter và Neptune: đạn bay thẳng 25 m, phải chạm đúng khoảng trống | Xong (`AGolemColorProjectile`), có test: thân che khoảng trống phía sau, đạn xuyên qua đồng đội, hết tầm thì tắt |
| Nút ra hiệu (X hoặc D-pad Up) và dấu hiệu 6 giây trên khoảng trống | Xong, có test; nhắm rộng tay: lấy khoảng trống gần tâm màn hình nhất |
| AI đồng đội: đáp dấu ra hiệu sau 0,5–1,0 giây, bồi vào khoảng trống `Primed` sau 1,5 giây, không sai màu, không tự mở đầu | Xong, 3 test luật và một phiên chơi thật |
| AI đồng đội né đòn có vệt báo trước | Có, chưa có test riêng |
| Chỉ báo khoảng trống: ký hiệu nguyên tố còn thiếu, vòng đếm giờ, dấu ra hiệu, mũi tên ở mép màn hình | Xong ở dạng vẽ trên HUD đúng vị trí khoảng trống (`AGolemColorArenaHUD`), chưa phải widget gắn trong thế giới 3D. Ký hiệu tạm: `^` Earth, `O` Sky, `~` Sea |
| Hai Xenon Lính và Khiên: đuổi theo Golem gần nhất, báo trước vùng đánh rồi mới ra đòn | Xong (`UGolemXenonBrainComponent`), có test. Lính quét rộng 20 sát thương, báo trước 1,0 giây; Khiên đẩy lùi 25 sát thương, báo trước 0,8 giây, quay chậm để vòng ra lưng được. Xenon đi thẳng tới mục tiêu, chưa tìm đường vòng qua vật cản |
| Sân `L_M0_ColorArena` với ba Golem và hai Xenon | Xong, là map mặc định |
| Động tác class trên một nút (Q hoặc LB): Warrior đỡ 80% từ phía trước, tối đa 3 giây, hồi 6 giây; Hunter lộn lùi 5 m rồi bắn 1,5 × `Power` không đặt màu, hồi 8 giây; Mage tạo lá chắn chặn một đòn cho mọi Golem trong 4 m, tồn tại 2 giây, hồi 12 giây | Xong (`UGolemClassMoveAbility`), đã kiểm trong phiên chơi thật. AI đồng đội chưa tự dùng động tác class |
| Bỏ parry, finisher, traversal, khoá mục tiêu, poise khỏi bộ động tác | Xong ngày 2026-11-14: code, tag, phím, montage và plugin MotionWarping đã xoá; ability set `Combat` còn đòn nhẹ, đòn nặng, né, động tác class. Chi tiết ở phần bổ sung của [R1_REPORT.md](R1_REPORT.md) |
| Chơi 3 người qua listen server | Đã kiểm bằng test `Golem.Color.Arena.ListenServerThreePlayers`: một host và hai client trong cùng tiến trình editor, trễ gói 50–100 ms. Chưa kiểm trên ba máy thật và chưa qua Steam |
| Playtest 5 nhóm | Chưa làm, cần người chơi thật |

Phiên chơi thật trong test `Golem.Color.Arena.Playthrough` chạy trên map M0 và kiểm theo thứ tự: Mars vung đòn nặng thật vào khoảng trống cam; Jupiter (AI) tự bắn bồi màu trong cửa sổ 4 giây; khoảng trống xanh dương kế tiếp để yên 3 giây thì không AI nào đụng vào; người chơi ra hiệu thì Neptune (AI) vòng ra bắn; Khiên báo trước rồi đẩy lùi Mars; Mars giữ nút đỡ thì chỉ mất 5 thay vì 25 máu và thế đỡ tự hết sau 3 giây; lá chắn của Neptune chặn đúng một đòn; Jupiter lộn lùi khoảng 5 m rồi bắn. Test tự chọn màu của khoảng trống và chỗ đứng ban đầu; phần còn lại là game tự chạy.

Test ba người chơi kiểm: người chơi Jupiter bắn và người chơi Mars vung búa từ hai máy khác nhau trộn được một khoảng trống cam trên host; cả hai client thấy cùng trạng thái `Primed`, cùng hạn giờ, cùng số khoảng trống đã lấp và cùng lượng máu Xenon; dấu ra hiệu của một người hiện ở mọi máy.

Ba điểm thiết kế còn mở được xử lý tạm như sau, đều là dữ liệu hoặc một nhánh code dễ đổi: đòn đặt màu không gây sát thương riêng (chỉ lần lấp mới trừ máu); Golem đang nghỉ chưa được tính vì luật gục của đêm thuộc M1; tinh anh chưa làm.

Xenon bắt đầu đuổi theo Golem ngay khi map mở, kể cả khi người chơi chưa kết nối xong; hai test phiên chơi vì vậy sinh lại Xenon ở vị trí gốc và tắt bộ não của chúng trước khi đo. Khi có luồng trạng thái của M1, Xenon nên chỉ bắt đầu khi sân đấu bắt đầu.

Số thiết kế nằm trong asset và được Bootstrap ghi lại mỗi lần chạy: đổi bản nháp thì sửa số trong `GolemBootstrapCommandlet.cpp` hoặc `GolemCombatAssetAuthoring.cpp` rồi chạy `-Action Bootstrap -Milestone 10`.

**Bổ sung ngày 2026-11-30, trong lúc làm M1:**

- **Xenon trước đó chưa từng bước đi ngoài test.** Xenon không có controller; engine chỉ đặt chế độ di chuyển cho nhân vật như vậy nếu cờ `bRunPhysicsWithNoController` đã bật từ lúc khởi tạo component, còn code M0 bật sau. Xenon vì thế vẫn xoay, chọn mục tiêu và đánh ai lọt vào tầm, nhưng đứng yên một chỗ. Test M0 đặt Golem sát Xenon nên không lộ ra; test chơi thật của M1 (kẻ canh giữ phải tự đi tới đội) làm lộ. Đã sửa ở commit `b5979b9e`. **Việc này đổi cảm giác của sân M0:** từ nay Lính và Khiên thật sự đuổi theo Golem, nên buổi playtest M0 sẽ chơi khác bản trước ngày 2026-11-30.
- **"Xenon chỉ bắt đầu khi sân đấu bắt đầu"** đã có trong vòng M1: Xenon của từng sân được sinh ra lúc sân đó bắt đầu, ban ngày không có con nào. Sân M0 `L_M0_ColorArena` giữ nguyên cách cũ (Xenon có sẵn khi map mở).
- **Còn để lại, M1 không cần:** AI đồng đội chưa tự dùng động tác class; chỉ báo khoảng trống vẫn vẽ trên HUD chứ chưa là widget trong thế giới 3D; Xenon đi thẳng tới mục tiêu, chưa tìm đường vòng (các sân của M1 là ô trống nên chưa vướng).
- M0 vẫn ở trạng thái Đang làm: điều kiện đạt là playtest 5 nhóm ba người, chưa ai chơi.


## DEV_M1. Core loop

Đặc tả: DEV_SPEC mục 2, 7, 8, 9, 10, 11 và 14.

| Việc | Module |
|---|---|
| `EGamePhase` với 8 trạng thái, host giữ và báo cho client | `GolemFramework` |
| Một khu dạng khối xám với 5 `ArenaVolume`, mỗi đêm chọn 3 theo seed | `GolemWorld` |
| Một loại khung kẻ canh giữ; bộ sinh ghép bộ màu, 2 trong 4 chiêu, 1 trong 3 vị trí điểm yếu; lõi trắng ở pha 2 | `GolemAI`, `GolemWorld` |
| 3 giờ tự do; ba hành động ban ngày; manh mối lộ dần ba phần của kẻ canh giữ | `GolemWorld`, `GolemQuest` |
| Trạng thái khu 4 mức và độ bão hoà màu theo khu | `GolemWorld` |
| DreamCoin: nguồn, chỗ tiêu, ví theo người chơi | `GolemItems` |
| Cửa hàng của Princess phù thủy với 11 sách bậc 1; túi 4 sách mỗi Golem; sách miễn phí mỗi đêm | `GolemItems`, `GolemUI` |
| 6 lá tarot: rơi, giữ 3, bật 30 giây | `GolemItems`, `GolemAbilitySystem` |
| Vũ khí nâng tới bậc 3 ở lò rèn | `GolemItems`, `GolemUI` |
| Little Princess: gợi ý khu, mở cổng mơ, mang bài, pha màu, kéo đội dậy | `GolemAI`, `GolemFramework` |
| Gục và hồi sinh theo DEV_SPEC mục 10 | `GolemCombat` |
| `PlayerSave` và `WorldSave`; cờ `bNightInProgress` | `GolemSave` |
| Màn kết quả đêm, sổ tay, ô giờ tự do | `GolemUI` |

**Đạt khi:** 5 người, mỗi người chơi 5 ngày-đêm. Ít nhất 3 người có dò manh mối từ ngày thứ 3 trở đi mà không bị nhắc, và ít nhất 3 người muốn chơi ngày thứ 6.

**Việc code còn lại của DEV_M1.** Danh sách lập ngày 2026-12-04; bốn việc đầu làm xong ngày 2026-12-06 (commit `b6e62af1`):

- Xong: ban ngày Little Princess bay tới điểm manh mối còn thứ để dò, hết manh mối thì tới Golem còn chuyện chưa kể, và nói một câu ở lần đầu chỉ mỗi chỗ. Hai con số (12 giây một lần, đứng lại 4 giây) do tôi chọn vì đặc tả không có; chúng nằm trong luật trợ giúp của asset luật pha. Test `Golem.Princess.PointsAtCluesThenStoriesByDay`.
- Xong: sổ tay hiện câu của đoạn cốt truyện lấy từ bảng chữ (dòng `Story.<cờ>`); cờ chưa có dòng thì vẫn hiện mã cờ.
- Xong: mỗi Golem có một đĩa màu riêng dưới chân (đỏ, vàng, xanh dương theo hero definition). Chưa có người nhìn và xác nhận như vậy là đủ phân biệt.
- Xong: test `Golem.GAS.HeldReviveRestartsWhenTheRescuerIsHit` chạy luật "người cứu bị đánh" qua chính ability Revive, cả khi bật luật của đêm lẫn khi tắt.
- Còn: test cũ `Golem.AI.Arena.Playthrough` chập chờn trong lượt đầy đủ, chưa rõ nguyên nhân.
- Hết hiệu lực: "HUD mới chưa được chụp trên sân DEV_M0". Vòng ngày-đêm nay dùng giao diện widget của DEV_M3; HUD chữ chỉ còn ở các sân thử cũ.

Các việc sau đã chuyển sang mốc khác: file lưu riêng của khách (DEV_M2), phím tay cầm cho các phím của vòng ngày-đêm (DEV_M3), thoại qua `GolemDialogue` (DEV_M4).

**Tiến độ ngày 2026-11-30** (nhánh `feature/m1-core-loop`, lượt test `M1-full-5`: 85 test, 73 đạt, 12 đạt kèm cảnh báo, 0 hỏng; log ở `Saved/Evidence/ContinuousRun/M1-full-5-test.log`). Phần code của cả 13 việc đã có và có test; M1 vẫn là Đang làm vì điều kiện đạt là playtest.

Mọi cảnh báo của lượt này là cùng một dòng của engine (`LogCrowdFollowing: Unable to find RecastNavMesh`), vì các map thử không có navmesh; lượt nền trước khi làm M1 cũng có dòng này.

**Một test cũ chập chờn: `Golem.AI.Arena.Playthrough`** (sân PartyArena, trận boss với hai đồng đội AI). Trong ngày 2026-11-30 nó chạy 13 lần trên code của M1: riêng một mình 5 lần và cùng test đứng trước nó 3 lần đều đạt; trong năm lượt đầy đủ thì `M1-full-2`, `M1-full-4` và `M1-full-5` đạt, còn `M1-full-1` và `M1-full-3` hỏng, mỗi lần một kiểu (hai đồng đội chết trước pha hai; một đồng đội gục đúng lúc test ra lệnh Hold). Diễn biến trận này khác nhau giữa các lần chạy vì phụ thuộc thời gian từng khung hình, và suốt buổi đó một phiên khác chạy Houdini và Unreal trên cùng máy nên tải máy thay đổi liên tục. Nguyên nhân chưa được chứng minh: chưa loại trừ được việc code M1 làm test này dễ hỏng hơn (lượt nền trước M1 đạt, nhưng chỉ chạy một lần). Luật "người cứu bị đánh thì thanh giữ chạy lại" đã được chuyển thành luật riêng của đêm để các sân cũ giữ đúng cách cứu cũ; riêng điều đó không làm test hết chập chờn.

| Việc | Trạng thái | Đã kiểm bằng gì |
|---|---|---|
| `EGolemGamePhase` 8 trạng thái, host giữ và báo cho client | Xong | 4 test `Golem.Phase.*` (thứ tự, thua ở bước 5–7 nhảy tới `Wake`, luật vào phòng, thoát giữa đêm). Trong phiên hai người, khách nhận đúng pha và số revision của host |
| Khu khối xám, 5 `ArenaVolume`, mỗi đêm 3 theo seed | Xong | Map `L_M1_Market` do Bootstrap ghi; test chọn 3 trong 5 và test nội dung map. Đội được dịch chuyển từ sân này sang sân kế; chưa có đường đi nối các sân |
| Một khung kẻ canh giữ, bộ sinh, lõi trắng ở pha 2 | Xong | Khung `Sentinel`: 4 bộ màu × 6 cặp chiêu × 3 cách đặt điểm yếu. Test bộ sinh (cùng seed cùng kết quả, hai ngày liền không trùng), 3 test `Golem.Guardian.*`, và trận thật trong test chơi cả đêm |
| 3 giờ tự do, ba hành động ban ngày, manh mối | Xong | 2 test `Golem.Day.*`; trong test chơi thật: dò manh mối qua đúng lệnh của phím F, trò chuyện, lò rèn |
| Trạng thái khu 4 mức, độ bão hoà màu | Xong | Test luật lên xuống bậc và test chuyển màu 3 giây. Trong ảnh chụp, khu chợ khối xám không có gì mang màu nên không thấy được khác biệt giữa 60% và 100%: mới kiểm con số |
| DreamCoin | Xong | Test nguồn tiền (106 / 36 / 15), ví trả tiền kiểu được ăn cả ngã về không; trong test chơi thật host nhận 318 sau một đêm thắng |
| Cửa hàng Princess phù thủy, 11 sách bậc 1, túi 4 sách, sách miễn phí | Xong | Test kệ 6 cuốn (3 class, 2 chung, 1 bất kỳ), túi, mua, dùng; 3 test `Golem.Books.*` chạy cả 11 hiệu ứng trên Xenon thật |
| 6 lá tarot: rơi, giữ 3, bật 30 giây | Xong | The Empress, The Chariot, Strength, The Hermit, The Star, The Sun. Test rơi 35% / 100%, người nhận, giữ 3, một lá bật một lúc, hết 30 giây |
| Vũ khí tới bậc 3 ở lò rèn | Xong | Test giá và chỉ số 5 bậc, lò rèn tạm dừng ở bậc 3; trong test chơi thật búa của Mars lên bậc 2 (13,2 Sức đánh, 151,2 Máu) |
| Little Princess | Gần xong | Gợi ý khu buổi sáng, bay theo host, gọi đội ra cổng mơ, mang bài, pha màu 1 lần mỗi sân, kéo đội dậy 1 lần mỗi đêm, nhắc khi sai màu 2 lần: 3 test `Golem.Princess.*` và hai test chơi thật. Chưa có: ban ngày chỉ về điểm manh mối và NPC |
| Gục và hồi sinh theo DEV_SPEC mục 10 | Xong | 3 test `Golem.Night.*`, test đếm lần gục của cả đội, và test chơi thật (gục lần một được kéo dậy với 50% máu, lần hai thua) |
| `PlayerSave`, `WorldSave`, cờ `bNightInProgress` | Xong cho host | 2 test `Golem.Save.*`; test chơi thật đóng phiên giữa đêm rồi mở lại: vào thẳng `Wake`, tính thua, trả 22 DreamCoin mỗi Golem. File riêng của khách chưa có |
| Màn kết quả đêm, sổ tay, ô giờ tự do | Xong ở dạng chữ | Nội dung ba màn do `GolemDreamViews` dựng và có test; HUD vẽ chữ lên canvas. Chưa phải màn CommonUI |
| Playtest 5 người × 5 ngày-đêm | Chưa làm | Cần người chơi thật |

Ba test chơi thật chạy trên map `L_M1_Market` trong PIE, có file lưu riêng:

- `Golem.Dream.DayNightPlaythrough`: từ sáng ngày 1 tới sáng ngày 2. Test đưa Golem của người chơi tới từng cột và đặt đúng màu khoảng trống đòi; còn pha, đồng hồ, Xenon, đòn đầu tiên của kẻ canh giữ, tiền, trạng thái khu và việc lưu là của game. Sau đó lên bậc vũ khí ở lò rèn và mua một cuốn sách ở đêm thứ hai. Test cũng hỏi host ở từng pha xem người thứ hai có vào phòng được không.
- `Golem.Dream.InterruptedNightAndSecondFall`: hai phiên trên cùng file lưu. Phiên một bị đóng sau sân 1; phiên hai mở ra ở `Wake` với đêm thua, chơi tiếp sang ngày 2, cả đội gục hai lần.
- `Golem.Dream.ListenServerGuestReceivesTheLoop`: host và một khách trong cùng tiến trình editor. Khách nhận pha, số giờ, manh mối, seed của đêm, ba sân, túi sách và kệ sách của Golem mình, ví, rào sân và Xenon; lệnh mua của khách do host kiểm và trả lời.

**Chưa kiểm được nếu không có người ngồi chơi:**

- Vòng ngày-đêm có vui, có dễ hiểu không, và mọi con số (giờ, giá, máu kẻ canh giữ, thời lượng từng pha): đây chính là câu hỏi của M1.
- Chưa ai cầm chuột và bàn phím chơi. Map và HUD mới được xem qua 12 ảnh chụp tự động (xem "Ảnh chụp" bên dưới); mọi lượt test khác chạy không có màn hình (`-NullRHI`).
- Màu của khu (60% khi Suy yếu, 100% khi Bình thường) chưa nhìn thấy được, vì bản khối xám chưa có vật gì mang màu.
- Phím bấm (F1–F4 dùng sách, F5–F7 bật bài, 5–0 mua sách, G mở sổ tay) mới được gọi qua hàm, chưa ai bấm thật; tay cầm chưa có phím cho các việc này.
- AI đồng đội trong một trận dài với Xenon giờ đã biết đi; trong test chơi thật Xenon bị tắt não sau khi kiểm xong.
- Hai máy thật, Steam, độ trễ mạng.

**Ảnh chụp ngày 2026-11-30.** Test `Golem.Dream.DayNightPlaythrough` chạy có hình (`-Rendered`, thêm `-GolemDreamShots=<thư mục>`) ghi 12 ảnh đúng cái người chơi thấy, có cả HUD, từ buổi sáng ngày 1 tới kệ sách đêm thứ hai. Ảnh nằm ở `Saved/Evidence/ContinuousRun/M1-shots/`; thư mục `Saved` không nằm trong git, nên ảnh chỉ có trên máy đã chạy. Lệnh:

    Scripts\ContinuousRun.ps1 -Action Test -Rendered -TestFilter 'Golem.Dream.DayNightPlaythrough' -EvidenceName M1-shots-test -AdditionalEngineArguments @('-GameUserSettingsINI=<repo>/ThreeDreamGolems/Saved/R0/RegressionSettings.ini', '-GolemDreamShots=<repo>/ThreeDreamGolems/Saved/Evidence/ContinuousRun/M1-shots')

Ảnh cho thấy vòng chơi hiện đúng thứ tự: buổi sáng ở điểm thức dậy, ô giờ tự do, dòng báo manh mối, lò rèn, sảnh mơ, sân 1 và sân 3 có rào và Xenon với khoảng trống, điểm nghỉ, kẻ canh giữ mở hai khoảng trống, bảng kết quả đêm, sổ tay, kệ sách có cuốn đã bán.

Hai lỗi lộ ra trong lượt chụp đầu và đã sửa ngay (commit `86f9e489`): chữ trên cột và trên sân đọc ngược khi nhìn từ phía sau và che gần hết màn hình khi đứng sát cột; bảng kết quả đêm và sổ tay vẽ đè thẳng lên Golem. Giờ chữ luôn quay về camera và chỉ ghi tên, hai bảng có nền tối.

Sau đó chữ HUD cũng được sửa (commit `cae8819d`), vì trong ảnh nó chỉ cao khoảng 11 điểm ảnh trên cửa sổ 3274 × 1354 và dòng màu xanh lá chìm vào nền trời. Giờ chữ, các dấu trên khoảng trống và mũi tên chỉ hướng to theo chiều cao màn hình (một đơn vị HUD = chiều cao / 800, không nhỏ hơn 1), và mỗi dòng nằm trên một dải nền tối. HUD của sân M0 và sân PartyArena dùng chung lớp gốc nên cũng đổi theo. Dòng gỡ lỗi của AI chỉ còn hiện khi bật biến console `golem.HUD.AIDebug 1`. Đã chụp lại 12 ảnh với HUD mới.

Còn thấy trong ảnh, chưa sửa:

- **Sổ tay hiện mã cờ cốt truyện** (`Story_Market_Elder`) thay vì một câu cho người đọc.
- **Ba Golem trông giống hệt nhau** (cùng một hình nộm trắng, vũ khí là khối xám), Xenon là trụ xám, Little Princess là quả cầu trắng: đúng mức khối xám, nhưng người chơi thử sẽ khó biết ai là Mars, Jupiter, Neptune nếu không nhìn vũ khí.
- **Sảnh mơ và điểm nghỉ nằm chung một mặt sàn với khu chợ**, không có gì ngăn cách; chữ của các cột ở xa chồng lên nhau khi thẳng hàng.
- **Hai khoảng trống của kẻ canh giữ nằm sát nhau** tới mức chồng mép lên nhau.

**Chỗ làm khác hoặc tự chọn so với DEV_SPEC, cần chủ dự án xem:**

- **Tinh anh chưa có (thuộc M3).** Sân 3 ở độ khó 1 lẽ ra là 1 tinh anh; hiện là một Khiên có mọi khoảng trống là màu trộn và luôn rơi bài như tinh anh. Mới có dữ liệu cho độ khó 1.
- **Hết 3 giờ thì game tự chuyển sang cổng mơ** của khu Little Princess gợi ý. Ở cổng mơ, hết 20 giây mà còn người chưa vào vòng phép thì cả đội vẫn được đưa đi.
- **Buổi sáng** kết thúc khi một người chơi đi xa điểm thức dậy 4 m, hoặc sau 30 giây.
- **"Một cuốn bất kỳ" trên kệ** là bất kỳ cuốn nào Golem đó dùng được (class của nó hoặc sách chung), không lấy sách của class khác.
- **Trường `Ability` của sách để trống:** 11 sách bậc 1 là hiệu ứng tức thì chạy trên host theo trường `Effect`. Sách cần animation riêng sau này mới gắn `Ability`.
- **Số tự chọn vì đặc tả chưa có:** máu (1.500), sát thương (30) và bốn chiêu của kẻ canh giữ; tầm của Bóng Nước, Giọt Hồi, Dậy Đi (25 m), Mắt Đại Bàng (30 m); bẫy rộng 2 m và nằm 60 giây. Tất cả nằm trong asset.
- **Vào phòng:** đúng luật Day / DreamHall / RestPoint, cộng thêm khoảng "phòng đang hình thành" từ lúc host mở game tới lần đổi pha đầu tiên, để người thứ hai vào được trước khi có màn phòng chơi của M2.
- **"Người cứu bị đánh thì thanh giữ chạy lại từ đầu"** chỉ bật trong vòng ngày-đêm (trường `bHitOnRescuerRestartsHold` của luật đêm). Sân M0 và các sân thử cũ vẫn giữ một mạch như trước.
- **Trò chuyện** mới đặt cờ cốt truyện và hiện một dòng chữ; chưa dùng module `GolemDialogue`.
- **Chức năng ban ngày của từng khu** (điểm mở số 1) chỉ có khung dữ liệu, chưa có tác dụng nào.

Số thiết kế của M1 nằm trong asset do Bootstrap mốc 11 ghi lại mỗi lần chạy (`GolemDreamAssetAuthoring.cpp`): sửa số ở đó rồi chạy `Scripts\ContinuousRun.ps1 -Action Bootstrap -Milestone 11`.

## DEV_M2. Phiên chơi co-op

Đặc tả: DEV_SPEC mục 13 và phần của khách trong mục 14. Không việc nào ở đây gọi tới Steam.

| Việc | Module |
|---|---|
| Giao diện phiên chơi: tạo phòng, tìm phòng, vào phòng. Hai bản cài: bản mạng LAN và bản giả chạy trong tiến trình cho test | `GolemOnline` |
| Chọn một Golem chưa có người điều khiển khi vào phòng | `GolemFramework` |
| Rời phòng và mất kết nối: AI nhận Golem của khách ngay, giữ nguyên máu, sách và bài; khách vào lại được ở `RestPoint`; host rời thì đêm kết thúc với mọi người | `GolemFramework`, `GolemOnline` |
| `PlayerSave` riêng của khách; phần thưởng tính theo người chơi, nhận đúng một lần cho mỗi cặp khu và độ khó | `GolemSave` |
| Chơi được bình thường ở độ trễ 150 ms | `GolemFramework` |

Một service sổ phòng chạy cục bộ (Rust trong Docker) đã được bàn như một bản cài thứ ba của giao diện phiên chơi; chưa quyết định có làm hay không.

**Đạt khi:** ba máy trong cùng mạng LAN chơi trọn 3 ngày-đêm không gặp lỗi chặn; một khách rời giữa đêm rồi vào lại ở điểm nghỉ; phần thưởng của khách nằm trong file lưu của chính họ; game build và chạy được khi tắt các plugin Steam.

**Tiến độ ngày 2026-12-06** (commit `8d50587d`). Phần code của cả năm việc đã có và có test. Mốc vẫn là Đang làm vì điều kiện đạt cần ba máy thật và người chơi.

Ba câu trả lời của chủ dự án ngày 2026-12-06 mà phần này làm theo:

- **Mời bạn chưa làm.** Giao diện phiên chơi có sẵn hàm đọc danh sách bạn và mời bạn; bản mạng LAN trả về danh sách rỗng và từ chối lời mời với mã `InviteUnsupported`. Mời bạn để tới DEV_STEAM.
- **Test mạng được chạy host và hai khách** thành ba tiến trình trên máy này.
- **Chữ và lời thoại do tôi viết tạm bằng tiếng Việt và tiếng Anh**, nằm trong bảng chữ; sửa câu chữ là sửa bảng, không sửa code.

| Việc | Trạng thái | Đã kiểm bằng gì |
|---|---|---|
| Giao diện phiên chơi, bản LAN và bản giả | Xong | `IGolemSessionBackend` trong `GolemOnline`: tạo, tìm, vào, rời phòng, bạn bè, lời mời; mọi yêu cầu được trả lời sau qua delegate. 3 test `Golem.Session.*` chạy trên bản giả (trả lời trễ, lỗi dịch vụ, phòng đầy, phòng đã mất, quyền riêng tư, lời mời). Bản LAN dùng lớp phiên chơi trung lập của engine (`OnlineSubsystemNull`) và được kiểm bằng ba tiến trình thật, xem dưới |
| Chọn Golem khi vào phòng | Xong | Phòng công bố ngày, pha, các Golem còn trống và có vào được hay không. Khách gửi Golem muốn chọn trong địa chỉ vào phòng. Test `Golem.UI.RoomScreenModel`; trong lượt ba tiến trình hai khách nhận đúng Jupiter và Neptune như đã chọn |
| Rời phòng, mất kết nối, vào lại | Xong | Test `Golem.Dream.GuestOwnFileLeaveAndReturn`: khách rời ở sân 1, AI nhận Golem ngay với đúng máu và sách đang có; giữa sân không ai vào được; khách vào lại ở điểm nghỉ và nhận lại đúng Golem cũ. Khi host rời, khách được đưa về màn phòng chơi kèm dòng báo lý do (kiểm trong lượt ba tiến trình) |
| `PlayerSave` riêng của khách, phần thưởng một lần | Xong | Khách gửi file của mình cho host khi vào phòng; host gửi lại để máy khách ghi ở đúng các thời điểm host lưu. Khách rời giữa đêm giữ phần DreamCoin tính tới sân cuối đã qua (ghi trong file, trả ở lần dùng file kế tiếp); vào lại đúng đêm đó thì chỉ được trả một lần. Phần thưởng thắng lần đầu ghi theo từng người, một lần cho mỗi cặp khu và độ khó. Test `Golem.Save.GuestPendingNightAndRewardOnce` và test rời rồi vào lại ở trên |
| Chơi được ở độ trễ 150 ms | Xong một phần | Test `Golem.Dream.GuestAt150MsRoundTrip`: đo được 166 ms; cửa sổ trộn màu kết thúc ở cùng một thời điểm theo đồng hồ host trên cả hai máy; hoạt ảnh đòn đánh của khách bắt đầu ngay lúc bấm và không bị kéo lùi. Xem hai giới hạn bên dưới |

**Lượt kiểm ba tiến trình** (`Scripts\NetSmoke.ps1`, lượt `M2-netsmoke-1`, báo cáo ở `Saved/Evidence/NetSmoke/M2-netsmoke-1`): một host và hai khách là ba tiến trình game trên cùng máy, mỗi tiến trình một hồ sơ và file lưu riêng, nối với nhau qua dịch vụ LAN và kết nối thật. Đã qua: tạo phòng, tìm thấy phòng từ tiến trình khác, vào với Golem đã chọn, khách 1 rời rồi vào lại, file lưu của từng khách được ghi đúng số DreamCoin host trao, cả hai khách nhận ra host rời.

Lượt kiểm ba tiến trình được chạy lại sau DEV_M3 và DEV_M4 (lượt `M4-netsmoke-1`, 2026-12-06): host và hai khách đều qua mọi bước.

**Tắt plugin Steam rồi build và chạy** (lượt `M2-steamoff-1`, 2026-12-06): tắt `OnlineSubsystemSteam` và `SteamSockets` trong file dự án, build editor qua, rồi chạy 6 test (`Golem.Session.*`, `Golem.UI.RoomScreenModel`, `Golem.Dream.ListenServerGuestReceivesTheLoop`, `Golem.Dream.GuestOwnFileLeaveAndReturn`): không test nào hỏng, log không có dòng nào nhắc tới Steam, dịch vụ phiên chơi là bản LAN. File dự án đã được trả về như trong git. Lượt này chạy trong editor; chưa đóng gói game với plugin tắt.

**Chưa kiểm được:**

- **Nhiều máy thật.** Ba tiến trình trên một máy không đi qua router, tường lửa hay card mạng thứ hai. Trên máy có nhiều card mạng, dịch vụ LAN của engine có thể công bố nhầm địa chỉ.
- **Chơi trọn 3 ngày-đêm với ba người.** Các test đi hết một đêm với một khách trong cùng tiến trình; chưa có người nào chơi.
- **Cảm giác chơi ở 150 ms.** Test chỉ đo thời điểm, không đánh giá được trận đấu có dễ chịu hay không.

**Hai giới hạn ở độ trễ 150 ms:**

- **Né của khách vẫn chờ host.** Đòn đánh của khách hiện hoạt ảnh ngay, nhưng cú né chỉ bắt đầu khi host trả lời, tức trễ đúng bằng độ trễ mạng. Sửa việc này cần dự đoán di chuyển phía khách, chưa làm.
- **Đồng hồ đếm của khách chậm hơn host khoảng 120 ms** ở độ trễ đo được 166 ms. Cửa sổ 4 giây vẫn tính theo host; chỉ vòng đếm trên máy khách hiện dư ra chừng đó.

**Chỗ làm khác hoặc tự chọn, cần chủ dự án xem:**

- **Game nay mở vào màn phòng chơi** (map `L_Frontend`, Bootstrap mốc 12), không vào thẳng khu chợ. Chơi một mình cũng là tạo một phòng.
- **Hồ sơ và danh tính trên LAN.** Mỗi máy có một mã sinh ngẫu nhiên giữ trong `Saved/SaveGames/<hồ sơ>_Identity.txt`; tên hiện cho người khác là `Player-` và bốn ký tự của mã, hoặc tên đặt bằng `-GolemName=`. Hai tiến trình trên một máy dùng hai hồ sơ nhờ `-GolemProfile=`.
- **Phòng không công khai thì không ai tìm thấy trên LAN**, vì dịch vụ LAN không có bạn bè để hiện phòng cho họ.
- **Dream stone chưa có**, nên "phần thưởng thắng lần đầu" mới chỉ là một dòng ghi nhận trong file lưu.
- **File lưu của khách không được chống sửa**, đúng như DEV_SPEC mục 14: host nhận ví và bậc vũ khí như khách gửi.

## DEV_M3. Giao diện và điều khiển

Đặc tả: DEV_SPEC mục 15.

| Việc | Module |
|---|---|
| Đủ 10 màn hình của DEV_SPEC mục 15 bằng CommonUI, dùng kiểu dáng tạm | `GolemUI` |
| Chỉ báo khoảng trống gắn trong thế giới 3D (việc tồn từ DEV_M0) | `GolemUI` |
| Tay cầm và chuột-phím cho mọi hành động, gồm cả các phím của vòng ngày-đêm | `GolemFramework`, `GolemUI` |
| Mọi chữ lấy từ bảng localization | `GolemUI` |

Màn "Phòng chơi" chỉ gọi giao diện phiên chơi của DEV_M2, nên chạy như nhau trên mạng LAN và trên Steam.

**Đạt khi:** mọi màn hình dùng được bằng cả tay cầm lẫn chuột-phím; không còn chữ nào người chơi thấy mà nằm ngoài bảng localization; HUD chữ của bản khối xám không còn được dùng trong vòng ngày-đêm.

### Tiến độ DEV_M3 (2026-12-06)

| Việc | Trạng thái | Đã kiểm bằng gì |
|---|---|---|
| Màn hình dựng từ dữ liệu, một widget CommonUI vẽ mọi màn | Xong | Mỗi màn là một `FGolemScreenModel` (dòng chữ, đề mục, nút) do `GolemScreens::*` dựng; `UGolemScreenWidget` vẽ và trả lại nút người chơi chọn. Test `Golem.UI.Screens.ShopForgeMapResultPause` và `Golem.UI.Screens.WidgetBuildsItsModelAndAnswers` |
| HUD trong mơ, giờ tự do, dấu ra hiệu | Xong | `FGolemHudView` và `UGolemDreamHudWidget`: máu ba Golem, 4 ô sách, 3 ô tarot, thời gian hồi của né và động tác class, 3 ô giờ ban ngày, dấu ra hiệu có mũi tên khi mục tiêu ngoài khung nhìn. Không có thanh máu của Xenon. Test `Golem.Dream.ScreensOfTheLoop` |
| Chỉ báo khoảng trống gắn trong thế giới 3D | Xong | `UGolemVoidIndicatorWidget` trên từng khoảng trống: màu, ký hiệu còn thiếu, vòng đếm, khoá khi sai màu. Kiểm nội dung trong `Golem.Dream.ScreensOfTheLoop`; hình thật cần lượt chụp có render |
| Cửa hàng, lò rèn, sổ tay, bản đồ thành, kết quả đêm, menu tạm dừng, phòng chơi | Xong, trừ dream stone và mời bạn | `AGolemDreamUI` và `AGolemFrontendUI` thay hai HUD chữ cũ (đã xoá). Nút tương tác mở màn cửa hàng hoặc lò rèn thay vì mua ngay; chơi đơn chuyển qua ba Golem để mua. Test `Golem.Dream.ScreensOfTheLoop`, `Golem.UI.RoomScreenModel` |
| Tay cầm và chuột-phím cho mọi hành động | Xong phần bảng phím | `GolemDreamInput::Controls()` là một bảng duy nhất. Test `Golem.Dream.EveryActionHasKeyboardAndGamepad`: mọi hành động có phím, có nút tay cầm (sách và tarot đi qua "bước tới ô" rồi "dùng"), không nút tay cầm nào bị dùng hai lần, mỗi hành động có tên trong bảng chữ |
| Mọi chữ lấy từ bảng | Xong | `Content/Golem/Text/GolemText.csv` (tiếng Anh và tiếng Việt). Test `Golem.Text.GameTableIsComplete` và `Golem.Text.WhatAPlayerReadsComesFromTheTable`. Đổi ngôn ngữ ngay trong menu tạm dừng |
| Kiểm ranh giới Steam | Xong | `Scripts\AuditModules.ps1` báo lỗi khi có include hoặc module Steam nằm ngoài `GolemOnlineSteam` |

Lượt test: `M3-a4` (22 test của `Golem.Text`, `Golem.UI`, `Golem.Dream`, `Golem.Session`, `Golem.Save`) có 2 test hỏng, cả hai đã sửa; lượt `M3-a5` chạy lại 8 test của vùng vừa sửa, không test nào hỏng.

**Ảnh chụp có render** (lượt `M4-shots-3` và `M4-shots-4`, 13 ảnh ở `Saved/Evidence/DreamShots/`): tôi đã xem từng ảnh. HUD, lò rèn, bản đồ thành, menu, cửa hàng, kết quả đêm, màn thoại và chỉ báo trên khoảng trống đều hiện và đọc được ở cửa sổ 3352 x 1392; chữ tiếng Việt trong HUD và các màn hình hiện đủ dấu. Ba chỗ sai nhìn thấy trong ảnh đã được sửa: sau giấc mơ mở đầu ba Golem vẫn hiện là đã gục; banner của giấc mơ ghi "Ngày 1 - sân 1"; trong ngày đầu được dẫn, cột chưa tới lượt vẫn mời bấm.

**Chưa kiểm được:**

- **Tay cầm cầm trên tay.** Test chỉ kiểm bảng phím và gọi thẳng vào các lối vào của màn hình; chưa ai bấm tay cầm hay chuột thật để xem tiêu điểm đi đúng giữa các nút.
- **Màn hình trông thế nào với người chơi.** Kiểu dáng là kiểu tạm; bố cục thật chờ art (ART_M3). Ảnh chỉ chụp ở một cỡ cửa sổ rất rộng; chưa xem ở 1920 x 1080 hay màn hình nhỏ hơn.

**Lỗi đã biết, chưa sửa:**

- **Chữ nổi trên các cột của bản khối xám thiếu vài chữ tiếng Việt** (ví dụ "MANH MỐI" hiện thiếu chữ "Ố"): font của chữ đặt trong thế giới không có đủ dấu. Chữ này là chữ tạm của bản khối xám; HUD ghi đúng tên cột khi đứng cạnh.
- **Mở lại game giữa ngày thì được trả đủ giờ tự do** (có từ DEV_M1): `BeginMorning` luôn gọi `GolemWorldRules::BeginDay`, nên thoát rồi vào lại trong cùng một ngày sẽ có lại đủ giờ, có thể dùng để rèn nhiều lần. Đọc ra từ code, chưa có test tái hiện. Chủ dự án quyết định ngày 2026-12-06: để sau.

**Chỗ làm khác hoặc tự chọn, cần chủ dự án xem:**

- **Cách gán nút tay cầm:** A tương tác, D-pad trái phải chọn ô sách hoặc tarot, D-pad xuống dùng ô đang chọn, View mở sổ tay, bấm cần phải mở bản đồ, Start mở menu.
- **Cửa hàng và lò rèn chưa có dream stone** (2 dream stone ở cửa hàng, ô gắn đá ở lò rèn): dream stone thuộc DEV_M6.
- **Màn phòng chơi chưa có mời bạn**, theo quyết định ở DEV_M2.
- **Chơi đơn mua sách cho cả ba Golem** khi bất kỳ Golem nào của đội đứng ở kệ, để không phải dắt từng Golem tới.

## DEV_M4. Mở đầu, dẫn dắt và thoại

Đặc tả: ba dòng đầu của DEV_SPEC mục 16.

| Việc | Module |
|---|---|
| Màn mở đầu trong mơ: một đêm dựng sẵn dạy đòn nhẹ, đòn nặng, né, một khoảng trống một màu; Xeros xuất hiện và đội chắc chắn thua | `ThreeDreamGolems`, `GolemQuest` |
| Ngày đầu tiên được dẫn từng bước: một lần dò manh mối, một lần trò chuyện, rồi cổng mơ | `GolemQuest`, `GolemAI` |
| Đêm đầu ở khu chợ: dạy màu trộn ở sân 1, cửa hàng và cuốn sách miễn phí, lá tarot đầu tiên luôn rơi ở sân 1 | `ThreeDreamGolems` |
| Thoại ngắn ban ngày qua `GolemDialogue` thay cho dòng chữ hiện nay | `GolemDialogue`, `GolemQuest` |

**Đạt khi:** ba mốc cốt truyện trên chạy trọn từ đầu tới cuối và có test; một người chưa từng chơi đi hết mở đầu, ngày đầu và đêm đầu mà không cần ai giải thích. Ngưỡng thứ hai là đề xuất, DEV_SPEC chưa có.

### Tiến độ DEV_M4 (2026-12-06)

| Việc | Trạng thái | Đã kiểm bằng gì |
|---|---|---|
| Mở đầu trong mơ | Xong | Thế giới mới bắt đầu ở pha `Arena` có đánh dấu mở đầu (`FGolemPhaseSnapshot::bIntro`), không qua bộ sinh. Bốn bước tập lấy từ dữ liệu: đòn nhẹ 3 lần, đòn nặng 2 lần, né 2 lần, rồi một Xenon có khoảng trống một màu. Sau đó Xeros xuất hiện; khoảng trống của hắn bị niêm (`bSealed`) nên không màu nào đặt được và đòn vũ khí không lấy máu. Trước 60 giây không Golem nào nằm hẳn; từ 60 tới 90 giây hắn hạ từng Golem, Golem của người chơi sau cùng. Không có Little Princess kéo dậy, không trả DreamCoin, khu chợ giữ nguyên trạng thái, sáng hôm sau vẫn là ngày 1 |
| Tỉnh dậy lần đầu, ngày đầu được dẫn | Xong | Buổi sáng đầu Little Princess nói một đoạn thoại. Ngày đầu chỉ cho làm đúng bước kế tiếp: dò một manh mối, trò chuyện với Golem già, rồi cổng mơ; cột khác bị từ chối kèm câu nói rõ phải làm gì trước. Little Princess bay tới cột của bước đó và đứng chờ; HUD ghi bước đó |
| Đêm đầu ở khu chợ | Xong | Sân 1 của đêm đầu: mọi khoảng trống là màu trộn, kể cả khoảng trống đầu tiên của Xenon; lá tarot đầu tiên chắc chắn rơi ở sân 1. Cửa hàng và cuốn sách miễn phí ở `DreamHall` đã có từ DEV_M1; lần đầu Little Princess giải thích thêm |
| Thoại ngắn ban ngày qua `GolemDialogue` | Xong | Trò chuyện với Golem của khu là một đoạn thoại mọi máy cùng đọc (`UGolemDialogueComponent` trên game state); host chuyển câu và chọn câu trả lời, khách đọc theo. Giờ tự do chỉ bị trừ khi nghe hết đoạn. Golem nào chưa có đoạn thoại thì vẫn kể bằng một dòng như trước |
| Ba mốc là cờ trong `StoryFlags` | Xong | `Story_IntroDream`, `Story_FirstDay`, `Story_FirstNight`; lần mở game sau không chạy lại mở đầu |

Dữ liệu do Bootstrap mốc 11 ghi: `DA_Golem_Onboarding_Default` (các bước tập, 60 và 90 giây, tỉ lệ màu trộn và lá tarot của đêm đầu), `DA_Golem_Xenon_Xeros`, hai đoạn thoại `PrincessWake` và `Story_Market_Elder`. Câu chữ nằm trong bảng chữ, tiếng Anh và tiếng Việt, do tôi viết tạm.

Test: `Golem.Onboarding.*` (luật, không cần thế giới), `Golem.Dream.OnboardingAuthoredContent` (dữ liệu đã ghi, mọi câu thoại có dòng trong bảng chữ) và `Golem.Dream.OpeningDreamFirstDayFirstNight`: một phiên chơi thật trên thế giới mới đi qua cả ba mốc bằng 22 bước rồi mở game lần hai. Trong test này thời gian Xeros hạ đội được rút còn 2 tới 5 giây; con số 60 và 90 giây được kiểm ở test dữ liệu. Lượt đầy đủ `M4-full-2` (toàn bộ `Golem.`): 105 test, 89 đạt, 16 đạt kèm cảnh báo, 0 hỏng.

**Ba lỗi test kịch bản tìm ra, đã sửa:**

- **Host đếm thiếu đòn ở màn mở đầu.** Host nhìn trạng thái "đang đánh" mỗi khung hình nên bỏ sót đòn bắt đầu ngay trong khung hình đòn trước kết thúc. Nay `GolemCombatComponent` tự đếm số đòn nhẹ, đòn nặng và cú né đã bắt đầu; màn mở đầu so số đếm.
- **Khoảng trống đầu tiên của Xenon luôn một màu**, nên "dạy màu trộn ở sân 1" không xảy ra với Xenon chỉ có một khoảng trống. Nay sân 1 của đêm đầu được phép trộn cả khoảng trống đầu.
- **Lỗi có từ DEV_M1: thoát game ở màn kết quả đêm thì lần sau mở lại đúng ngày cũ**, với đúng kẻ canh giữ cũ. Nay file thế giới ghi "đêm của ngày này đã xong" (`bDayOver`) và lần mở sau bắt đầu ở sáng ngày kế.

**Chưa kiểm được:**

- **Người chưa từng chơi đi hết ba mốc mà không cần ai giải thích.** Đây là điều kiện đạt thứ hai và chỉ người thật trả lời được.
- **Ba mốc khi có khách trong phòng.** Test chạy một người chơi. Khách thấy cùng trạng thái vì mọi thứ đi qua dữ liệu được sao chép, nhưng chưa có lượt nào chạy màn mở đầu với hai máy.
- **Cảm giác của 60 tới 90 giây với Xeros**: hai đòn của hắn và cách hắn di chuyển là số tôi chọn.

**Chỗ làm khác hoặc tự chọn, cần chủ dự án xem:**

- **Xeros là bản tạm**: một Xenon rất to, 100.000 máu, hai đòn, khoảng trống bị niêm. Trận Xeros thật ở cung điện thuộc DEV_M6.
- **Số lần tập** (3 đòn nhẹ, 2 đòn nặng, 2 lần né) và **nội dung hai đoạn thoại** là của tôi, viết theo GAME_DESIGN.md.
- **Ngày đầu chỉ có ba việc**: sau khi trò chuyện xong còn 1 giờ tự do nhưng lò rèn bị từ chối, đội được dẫn thẳng tới cổng mơ.
- **Mở đầu không bỏ qua được trong game.** Chỉ có biến console `golem.SkipOnboarding 1` cho test và cho người làm game; nó đánh dấu sẵn ba mốc khi tạo thế giới mới.
- **Trong lúc thoại, người chơi không dùng được các cột**; màn thoại có nút Menu để luôn rời phòng được.

## DEV_M5. Chỗ cắm asset

Đây là phần của dev trong hợp đồng ghép ở [MILESTONES.md](MILESTONES.md). Các điểm ghép J1–J3 cần mốc này.

| Việc | Module |
|---|---|
| Mỗi thứ nhìn thấy được (nhân vật, vũ khí, Xenon, kẻ canh giữ, nhân vật ban ngày, khu, icon, hiệu ứng, âm thanh, kiểu giao diện) trỏ tới asset qua definition và có bản khối xám mặc định | `GolemCore` và các module miền |
| Validator báo chỗ cắm trống hoặc asset sai quy cách | `GolemDeveloper` |
| Khung hai thế giới: một tham số chuyển cả khu giữa đời thực và giấc mơ, để hình ảnh của luồng art cắm vào mà không sửa code | `GolemWorld` |
| Tên socket, bộ xương và danh sách animation được viết ra và ghi vào bảng quy cách của hợp đồng ghép | Tài liệu |

**Đạt khi:** validator chạy sạch với bộ asset mặc định; thay thử một nhân vật, một khu và một icon bằng asset giả chỉ bằng cách sửa dữ liệu, không sửa code.

## DEV_M6. Đủ hệ thống và nội dung

Đặc tả: DEV_SPEC mục 6, 7, 8, 9, 10, 11 và 16.

| Việc | Số lượng | Đã có sau DEV_M1 |
|---|---|---|
| Khu, dạng map khối xám theo kích thước sân của hợp đồng ghép; thứ tự mở khu; màn bản đồ thành | 5 | 1 (khu chợ) |
| Loại Xenon bóng đêm, kèm bản tinh anh | 4 | 2 (Lính, Khiên), chưa có tinh anh |
| Loại khung kẻ canh giữ | 3 | 1 (`Sentinel`) |
| Trận Xeros ở cung điện và đoạn kết bản Early Access | 1 | 0 |
| Sách kỹ năng | 22 | 11 |
| Dream stone | 15 | 0 |
| Lá tarot | 22 | 6 |
| Độ khó mỗi khu | 3 | 1 |
| Bậc vũ khí | 5 | Dữ liệu đủ 5 bậc, lò rèn dừng ở bậc 3 |
| Mốc cốt truyện: cờ `StoryFlags`, phát đoạn cảnh trên host, host bỏ qua được. Bản khối xám dùng thẻ chữ thay cho hình | 4 đoạn nguồn gốc, kết | 0 |
| Chức năng ban ngày của từng khu (điểm mở số 1 của DEV_SPEC) | 5 | Chỉ có khung dữ liệu |
| Xenon tìm đường vòng qua vật cản (việc tồn từ DEV_M0) | — | Chưa có |
| AI đồng đội tự dùng động tác class (việc tồn từ DEV_M0) | — | Chưa có |

**Đạt khi:** một người chơi đi được từ màn mở đầu tới đoạn kết bản Early Access trên bản khối xám, và mọi con số thiết kế nằm trong dữ liệu.

## DEV_M7. Sẵn sàng phát hành

| Việc | Ghi chú |
|---|---|
| Cân bằng kinh tế và độ khó | Dựa trên số liệu playtest, chỉ sửa dữ liệu |
| Ba ngôn ngữ: Anh, Việt, Trung giản thể | Bảng chữ và kiểm tràn chữ; font là việc của ART_M5 |
| Tối ưu khởi động và PSO | Việc tồn từ P-04 trong [CODE_BASELINE.md](CODE_BASELINE.md) |
| Build Shipping, chạy thử dài, sửa lỗi | |

**Đạt khi:** build Shipping qua lượt chạy thử dài không còn lỗi chặn; ba ngôn ngữ hiện đủ, không tràn chữ.

Điều kiện "một người chơi mới đi hết bản Early Access mà không cần hỗ trợ" của mốc M4 cũ cần cả art, nên nằm ở cổng G2 trong [MILESTONES.md](MILESTONES.md).

## DEV_STEAM. Tích hợp Steam

Mọi thứ gọi tới Steam nằm ở mốc này và chỉ ở mốc này.

| Việc | Ghi chú |
|---|---|
| Bản cài Steam của giao diện phiên chơi: tạo phòng, vào phòng qua danh sách bạn bè, mời bạn qua overlay | Dùng `OnlineSubsystemSteam` của engine. Chưa đối chiếu với tài liệu của engine 5.8 |
| Nối người chơi ở các nơi khác nhau qua relay của Steam | Plugin `SteamSockets` đã bật trong `.uproject`, chưa có cấu hình |
| App ID | App ID thử nghiệm 480 trong lúc phát triển. App ID riêng cần tài khoản Steamworks: việc của chủ dự án |
| Steam Cloud cho `PlayerSave` và `WorldSave`; chuyển đổi theo số phiên bản | Game vẫn ghi file cục bộ như hiện nay |
| Thành tựu | Danh sách là dữ liệu; mở theo cờ cốt truyện và sự kiện của game |
| Build có Steam chỉ kiểm được ngoài editor: bản build riêng, mỗi máy một tài khoản Steam | Không có test tự động trong editor cho phần này |

**Đạt khi:** ba người ở ba nơi khác nhau mời nhau qua danh sách bạn bè và chơi trọn 3 ngày-đêm qua Steam, không gặp lỗi chặn; file lưu đồng bộ đúng qua Steam Cloud giữa hai máy; thành tựu mở được trên Steam; cùng mã nguồn đó, tắt Steam đi, vẫn chơi được trên mạng LAN.

## Ranh giới giữa logic game và Steam

Mục đích là để logic game dễ quản lý và bảo trì: đổi hay gỡ Steam không chạm vào luật chơi, và sửa luật chơi không cần Steam.

| Lớp | Ở đâu | Được phép gọi gì |
|---|---|---|
| Logic game | Mọi module trừ `GolemOnline` và module Steam | Không include header nào của Steam hay `OnlineSubsystemSteam`. Việc mạng đi qua giao diện phiên chơi của `GolemOnline` |
| Phiên chơi | `GolemOnline` | Giao diện phiên chơi, bản mạng LAN và bản giả cho test. Không gọi Steam |
| Steam | Một module riêng (tên đề xuất: `GolemOnlineSteam`), bật tắt bằng cấu hình | Nơi duy nhất gọi Steam: bản cài Steam của giao diện phiên chơi, thành tựu, Steam Cloud |

Hai cách giữ ranh giới: điều kiện "tắt Steam vẫn chơi được" của DEV_M2 và DEV_STEAM, và một bước kiểm tĩnh báo lỗi khi module nào ngoài module Steam nhắc tới Steam. Bước kiểm đó là việc của DEV_M2.

Hiện trạng ngày 2026-12-04: `GolemOnline` trống; không module nào gọi Steam; ba plugin `OnlineSubsystemNull`, `OnlineSubsystemSteam`, `SteamSockets` đã bật trong `.uproject` nhưng chưa có cấu hình nào trong `DefaultEngine.ini`.
