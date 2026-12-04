# Mã nguồn hiện có

Cập nhật 2026-11-30, sau phần code của mốc M1 (từ ngày 2026-12-04 các mốc code có tên mới, xem bảng đối chiếu ở đầu [DEV_MILESTONES.md](DEV_MILESTONES.md); trong file này M0, M1, M2 và M4 là tên cũ). Mọi con số dưới đây đo trực tiếp trên repo ở nhánh `feature/m1-core-loop`, không lấy từ báo cáo cũ. Lịch sử: [REFACTOR_REPORT.md](REFACTOR_REPORT.md) (R0), [R1_REPORT.md](R1_REPORT.md) (R1).

## Nền tảng

| Hạng mục | Giá trị |
|---|---|
| Engine | Unreal Engine 5.8.4 (CL 58902052), bản cài tại `C:\Program Files\Epic Games\UE_5.8` |
| Công nghệ | C++, Gameplay Ability System, StateTree, Enhanced Input, CommonUI |
| Online | Plugin OnlineSubsystemNull, OnlineSubsystemSteam và SteamSockets đã bật; chưa có code phiên chơi |
| Quy mô | Khoảng 53.700 dòng C++ trong 289 file, 14 module (giữa M0: 41.900 dòng; sau R1: 36.200 dòng) |
| Test | 85 test tự động, lượt `M1-full-5` ngày 2026-11-30: 73 đạt, 12 đạt kèm cảnh báo, 0 hỏng. Log và báo cáo ở `Saved/Evidence/ContinuousRun/M1-full-5-test*`. Test cũ `Golem.AI.Arena.Playthrough` chập chờn trong lượt đầy đủ, xem [DEV_MILESTONES.md](DEV_MILESTONES.md) mục DEV_M1. Có 5 phiên chơi thật trong PIE: 2 trên map M0, 3 trên map M1 |
| Nội dung | 77 asset: 6 map, 3 hero, 1 party, 3 Xenon (Lính, Khiên, khung kẻ canh giữ Sentinel), luật pha, luật thế giới, khu chợ, kinh tế cùng hai DataTable sách và tarot, định nghĩa AI và combat, StateTree, 1 EQS, animation, Mannequin, 5 asset âm thanh |

## Module

| Module | Trách nhiệm hiện tại | File / dòng |
|---|---|---|
| `GolemCore` | Stable ID, kết quả và lỗi, log, settings, tag, nguyên tố và màu hiển thị, sự kiện có kiểu, AssetManager, seed dùng chung host và client (`GolemSeed`) | 28 / 1.800 |
| `GolemAbilitySystem` | ASC, bộ 4 chỉ số, ability set, sát thương, gục và hồi sinh theo luật của đêm, trạng thái có thời hạn (`GolemStatusComponent`), cue | 31 / 3.700 |
| `GolemCombat` | Đòn nhẹ và nặng, né, động tác class; khoảng trống màu, đạn đặt màu, Xenon và bộ não, khung kẻ canh giữ, hiệu ứng 11 sách bậc 1 | 45 / 8.500 |
| `GolemFramework` | Đội ba Golem, hero và party definition, quyền điều khiển, input; `EGolemGamePhase` và luật chuyển pha, luật gục của đêm, asset luật pha | 29 / 5.100 |
| `GolemAI` | StateTree task, AI đồng đội và phần bồi màu, threat, Combat Director; Little Princess, luật AI dùng sách | 44 / 9.000 |
| `GolemWorld` | Trạng thái khu, tiến trình thế giới (nội dung `WorldSave`), bộ sinh kẻ canh giữ, chọn sân theo seed; `ArenaVolume`, cột tương tác, màu của khu | 12 / 2.100 |
| `GolemQuest` | Giờ tự do, manh mối, cờ cốt truyện, trang sổ tay | 4 / 330 |
| `GolemItems` | Ví DreamCoin, bảng sách và tarot, kệ cửa hàng, bậc vũ khí, asset kinh tế, hồ sơ người chơi, túi sách và bài của Golem | 10 / 2.100 |
| `GolemSave` | `PlayerSave`, `WorldSave`, số phiên bản, subsystem đọc ghi | 4 / 520 |
| `GolemUI` | `GolemGameUserSettings`; nội dung chữ của màn kết quả đêm, sổ tay, ô giờ | 6 / 750 |
| `GolemDialogue` | Khung hội thoại (chưa nối vào vòng M1) | 5 / 250 |
| `ThreeDreamGolems` | Game mode gốc, ba sân thử cũ, sân M0 `ColorArena`, và vòng ngày-đêm `Dream` (game mode, game state, player state, controller, HUD) | 44 / 6.600 |
| `GolemDeveloper` (Editor) | Commandlet Bootstrap, authoring cho AI, combat và dữ liệu M1; test tích hợp | 26 / 13.000 |
| `GolemOnline` | Trống, chờ phiên chơi Steam của M2 | 1 / 3 |

Module runtime không phụ thuộc vòng; `Scripts/AuditModules.ps1` kiểm tra điều đó.

## Đang chạy được

- **Đội ba Golem:** Mars (Earth, Warrior, đỏ), Jupiter (Sky, Hunter, vàng), Neptune (Sea, Mage, xanh dương) trong party `GolemParty:ThreeGolems`. Mỗi Golem có ASC riêng; người chơi nhận quyền điều khiển, AI nhận lại khi người chơi rời.
- **Chỉ số:** `MaxHealth`/`Health`, `Power`, `Agility`, `ColorHold`, lấy từ hero definition của từng Golem. `Power` nhân vào hệ số của đòn đánh, `Agility` nhân vào tốc độ đi và thời gian hồi né, `ColorHold` cộng vào cửa sổ trộn màu.
- **Combat:** đòn có pha lấy đà, hiệu lực, hồi; động tác class trên nút đỡ cũ (Warrior đỡ, Hunter lộn lùi bắn, Mage lá chắn); né có thời gian hồi. Golem không còn bị choáng; chỉ Xenon choáng khi một khoảng trống được lấp. Sát thương bằng `Power` nhân hệ số của đòn (nhẹ 1,0, nặng 2,5). Đòn nặng của Mars là cú vung búa, của Jupiter và Neptune là đạn bay thẳng 25 m.
- **AI:** StateTree quyết định, GAS thực thi; đồng đội theo đội hình và cứu người gục; ngân sách tấn công cho hai phe; boss hai pha.
- **Gục và hồi sinh:** `GolemLifeComponent`, ability Revive giữ nút.
- **Settings:** hiển thị, 4 bus âm thanh, đổi phím, cỡ chữ, giảm rung.
- **Vòng ngày-đêm (M1, đang làm):** `AGolemDreamGameMode` (`ThreeDreamGolems/Dream`) đi qua 8 pha trên map `L_M1_Market`. Mọi luật nằm ở module miền và có test riêng; game mode chỉ nối chúng vào map. Tiến độ và những chỗ làm khác đặc tả ở [DEV_MILESTONES.md](DEV_MILESTONES.md).
- **Luật trộn màu (M0, đang làm):** khoảng trống 5 trạng thái và dấu ra hiệu trong `GolemCombat/Voids`; đạn đặt màu trong `GolemCombat/Projectiles`; Xenon, hai loại Lính và Khiên cùng bộ não đuổi, báo trước, ra đòn trong `GolemCombat/Xenon`; AI đồng đội bồi màu trong `GolemAI/ColorAssist`; HUD chỉ báo trong `ThreeDreamGolems/ColorArena`. Tiến độ chi tiết ở [DEV_MILESTONES.md](DEV_MILESTONES.md).

## Điểm vào

| Mục | Giá trị |
|---|---|
| Bản đồ mặc định | `/Game/Golem/Maps/Playables/L_M1_Market` (khu chợ khối xám, vòng ngày-đêm của M1) |
| Các map khác | `L_M0_ColorArena` (sân M0), `L_M00_Boot`, `L_M01_TrainingYard`, `L_M02_AbilityYard`, `L_M04_PartyArena` |
| Dựng lại nội dung | `Scripts\ContinuousRun.ps1 -Action Bootstrap -Milestone 0`, rồi `1`, `2`, `4`, `10` (sân M0 và Xenon), `11` (dữ liệu và map M1) |
| Build, test | `Scripts\ContinuousRun.ps1 -Action BuildEditor`, `-Action Test -TestFilter 'Golem.'`; nhiều nhóm một lượt: `-TestFilter 'Golem.Dream+Golem.Phase'` |
| File lưu | `Saved/SaveGames/Golem_PlayerSave.sav`, `Golem_WorldSave.sav`. Biến console `golem.SaveSlot` đổi tiền tố (hồ sơ riêng, test), `golem.WorldSeed` đặt seed khi tạo thế giới mới |

Tên map `L_M0x_...` theo số mốc của kế hoạch cũ; sân đấu của M0 là `L_M0_ColorArena`. Bootstrap ghi lại số thiết kế (chỉ số Golem, hệ số đòn đánh, Xenon) vào asset mỗi lần chạy, nên đổi bản nháp là sửa số trong commandlet rồi chạy lại mốc 10.

### Phím thêm của vòng M1

| Việc | Bàn phím |
|---|---|
| Dùng cột đang đứng cạnh (manh mối, lò rèn, trò chuyện, cổng mơ, sẵn sàng) | F |
| Dùng sách ở ô 1–4 | F1, F2, F3, F4 |
| Bật lá tarot ở ô 1–3 | F5, F6, F7 |
| Mua cuốn thứ 1–6 trên kệ (đứng cạnh kệ) | 5, 6, 7, 8, 9, 0 |
| Mở, đóng sổ tay | G |

Các phím này là phím tạm của bản khối xám, chưa có trên tay cầm; màn nhập liệu đầy đủ thuộc M2. Phím combat giống sân M0.

### Phím trên sân M0

| Việc | Bàn phím và chuột | Tay cầm |
|---|---|---|
| Di chuyển, nhìn | WASD, chuột | Cần trái, cần phải |
| Đòn nhẹ (không đặt màu) | Chuột trái | RT |
| Đòn nặng (đặt màu của Golem lên khoảng trống) | Chuột phải | LT |
| Né | Shift trái | B |
| Động tác class (đỡ, lộn lùi bắn, lá chắn) | Q | LB |
| Ra hiệu khoảng trống đang nhìn | X | D-pad lên |
| Đổi Golem (chơi đơn) | Tab hoặc 1, 2, 3 | RB |
| Cứu đồng đội gục (giữ) | E | X |
| Host đặt lại sân với Xenon mới | R | Y |

Phím của hệ thống cũ còn lại: N/Z/B/K (lệnh cho đồng đội trên sân PartyArena cũ). B (Focus) nay chỉ vào kẻ địch gần nhất trong tầm nhìn, vì không còn khoá mục tiêu. C (parry), chuột giữa (khoá mục tiêu), H (finisher) và V (traversal) đã bỏ ngày 2026-11-14.

## Chưa có

Xenon loại Ném và Húc, tinh anh, hai khung kẻ canh giữ còn lại, sách bậc 2 và 3, 16 lá tarot còn lại, dream stone, độ khó 2 và 3, bốn khu còn lại, màn mở đầu, giao diện CommonUI, phiên chơi Steam, file lưu riêng của khách, Steam Cloud. Chơi nhiều người mới được kiểm trong một tiến trình editor (listen server), chưa kiểm trên nhiều máy thật.

## Cần biết khi làm tiếp

- **Động tác class dùng chung một ability** (`UGolemClassMoveAbility`) gắn vào input `Input.Combat.Block` và tag `Ability.Combat.Block`; hero definition quyết định nó là đỡ, lộn lùi bắn hay lá chắn. Actor không có hero definition (quái của sân cũ) nhận thế đỡ không giới hạn. AI đồng đội chưa tự dùng động tác class.
- **Bộ động tác khớp thiết kế:** ability set `Combat` chỉ còn đòn nhẹ, đòn nặng, né và động tác class. Parry, finisher, traversal, khoá mục tiêu và poise đã xoá ngày 2026-11-14, xem phần bổ sung trong [R1_REPORT.md](R1_REPORT.md).
- **`AttackTarget` thay cho mục tiêu bị khoá.** Chỉ AI đặt nó (qua `SetValidatedTarget`) để quay về phía mục tiêu khi ra đòn; Golem của người chơi đánh theo hướng đang quay mặt, đạn bay theo tâm màn hình.
- **`UGolemCameraModeComponent`** (chồng chế độ camera) còn trên Golem nhưng không còn ai đẩy chế độ nào vào: ba hệ thống dùng nó đều đã xoá.
- **Sân PartyArena cũ** (đợt quái và boss hai pha) vẫn còn và là lớp cha của sân M0. Boss của nó trước đây bị choáng gần như liên tục vì poise; bỏ poise thì nó đánh không nghỉ, nên `Power` của boss cũ giảm từ 10 xuống 4 để trận đấu trong test còn thắng được. Test `Golem.AI.Arena.Playthrough` của nó được viết cho thế đỡ giữ suốt trận, nên trong test đó thế đỡ của người chơi được đặt lại thành không giới hạn; giới hạn 3 giây của thiết kế được kiểm ở `Golem.Color.Arena.Playthrough`. Khi M0 ổn, nên tách sân M0 ra khỏi nó rồi xoá sân cũ cùng `GolemArenaEnemy`.
- **AI đồng đội chỉ đặt màu vào đúng khoảng trống được giao.** `UGolemCombatComponent::SetColorIntent` giữ khoảng trống đó; đòn nặng của AI trúng khoảng trống khác thì tính như trúng thân xám. Người chơi không bị giới hạn này.
- **Xenon không có AIController.** `UGolemXenonBrainComponent` tự xoay, tự đi thẳng và tự ra đòn; nó chưa dùng navmesh nên có thể kẹt sau vật cản. Cờ `bRunPhysicsWithNoController` phải bật ngay trong constructor của `AGolemXenon`: bật muộn hơn thì engine không đặt chế độ di chuyển và Xenon đứng yên (lỗi có từ M0, sửa ngày 2026-11-30).
- **Kẻ canh giữ là một `UGolemXenonDefinition` có thêm `FGolemGuardianFrame`** (bộ màu, cách đặt điểm yếu, chiêu diện rộng). Bộ sinh ở `GolemWorld` chỉ trả ba chỉ số; `AGolemXenon::InitializeGuardian` ghép chúng với dữ liệu khung. Khoảng trống của nó chỉ lộ `ExposeSecondsAfterMove` giây sau mỗi chiêu (`UGolemVoidHostComponent::NotifyMoveFinished`).
- **Sách và tarot tác động qua `UGolemStatusComponent`** (khiêu khích, không bị nhắm, hệ số sát thương nhận, tốc độ đi, làm chậm đòn, không bị `Dulled`, hồi máu). Golem và Xenon đều có component này. Lá tarot đổi chỉ số (Strength, The Star) dùng một GameplayEffect chung `UGolemTarotEffect` với số lấy từ dòng dữ liệu.
- **Luật của vòng M1 là hàm thuần, không cần world:** `GolemPhaseFlow`, `GolemWorldRules`, `GolemGuardianGenerator`, `GolemNightPlan`, `GolemDayActions`, `GolemEconomyRules`, `GolemBookShop`, `GolemTarotRules`, `GolemWeaponRules`, `GolemPrincessRules`. Sửa luật thì sửa ở đó và ở test của nó; `AGolemDreamGameMode` không chứa con số thiết kế nào.
- **Ví và bậc vũ khí của người chơi** nằm ở `UGolemProfileComponent` trên player state; phần của Golem do AI điều khiển về ví host. Hiện chỉ hồ sơ của host được đọc và ghi vào `PlayerSave`.
- **Test chơi thật của M1** (`GolemDreamPlaythroughTests.cpp`) dùng file lưu riêng qua `golem.SaveSlot` và tự xoá sau khi chạy. Chạy có hình (`-Rendered`) với `-GolemDreamShots=<thư mục>` thì test đêm thắng ghi thêm 12 ảnh chụp màn hình; lệnh đầy đủ ở [DEV_MILESTONES.md](DEV_MILESTONES.md) mục DEV_M1.
- **HUD vẽ theo đơn vị HUD.** `AGolemPartyArenaHUD::GetHudUnit()` là chiều cao màn hình chia 800 (không nhỏ hơn 1, không quá 3); mọi cỡ chữ, khoảng cách và dấu trên khoảng trống của ba lớp HUD nhân với nó. Chữ đi qua `DrawHudLine`, là chữ trên một dải nền tối. Dòng gỡ lỗi của AI: `golem.HUD.AIDebug 1`.
- **Chữ trong thế giới của bản khối xám** (cột, sân) quay về camera của người chơi tại máy đó mỗi khung hình (`GolemWorldLabel::FaceViewer`); chữ của `UTextRenderComponent` chỉ đọc được từ một phía.
- **Choáng chỉ đến từ khoảng trống.** `UGolemVoidHostComponent` gắn tag `State.Combat.Staggered` cho Xenon trong `StaggerSeconds` sau mỗi lần lấp. Tag này vẫn chặn ability combat và AI của bất kỳ actor nào mang nó, nên sách kỹ năng gây choáng ở M1 dùng lại được.
- **Khung campaign cũ trong `GolemWorld` và `GolemQuest` đã xoá ngày 2026-11-29** (thế giới cốt truyện, bản đồ vùng, ping, anchor, gate, quest campaign) cùng 6 test của nó; bản cũ nằm trong lịch sử git. Test hội thoại và test cài đặt được giữ, đổi tên thành `Golem.Dialogue.*` và `Golem.UI.LocalPreferencesAndSemanticRemap`. `GolemDialogue` còn nguyên và chưa có ai gọi.
- **Asset âm thanh** (`SC_Golem_*`, `SMix_Golem_User`) do commandlet campaign cũ tạo. Commandlet đó đã bị xoá, nên không dựng lại được nếu mất.
- **Lần khởi động đầu chậm vì PSO** (việc tồn P-04) và **ca timeout ngẫu nhiên trong ma trận encounter** (P-05) thuộc về nội dung đã xoá hoặc để M4 xử lý.
