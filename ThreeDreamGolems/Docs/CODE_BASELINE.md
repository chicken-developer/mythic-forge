# Mã nguồn hiện có

Cập nhật 2026-12-06, sau phần code của các mốc DEV_M2, DEV_M3 và DEV_M4 (tên mốc theo bảng ở đầu [DEV_MILESTONES.md](DEV_MILESTONES.md); trong file này "sân M0" và "map M1" là tên cũ của sân trộn màu và khu chợ). Mọi con số dưới đây đo trực tiếp trên repo ở nhánh `feature/m1-core-loop`, không lấy từ báo cáo cũ. Lịch sử: [REFACTOR_REPORT.md](REFACTOR_REPORT.md) (R0), [R1_REPORT.md](R1_REPORT.md) (R1).

## Nền tảng

| Hạng mục | Giá trị |
|---|---|
| Engine | Unreal Engine 5.8.4 (CL 58902052), bản cài tại `C:\Program Files\Epic Games\UE_5.8` |
| Công nghệ | C++, Gameplay Ability System, StateTree, Enhanced Input, CommonUI |
| Online | Phiên chơi đi qua `IGolemSessionBackend` trong `GolemOnline`; bản đang dùng là mạng LAN trên `OnlineSubsystemNull` (`DefaultPlatformService=Null`). Plugin OnlineSubsystemSteam và SteamSockets đã bật nhưng chưa có dòng code nào gọi Steam: việc đó thuộc DEV_STEAM |
| Quy mô | Khoảng 65.100 dòng C++ trong 339 file, 14 module (sau DEV_M1: 53.700 dòng; sau R1: 36.200 dòng) |
| Test | 105 test tự động, lượt `M4-full-2` ngày 2026-12-06: 89 đạt, 16 đạt kèm cảnh báo, 0 hỏng. Log và báo cáo ở `Saved/Evidence/ContinuousRun/M4-full-2-test*`. Có 9 phiên chơi thật trong PIE: 2 trên sân M0, 7 trên khu chợ (đêm thắng; đóng game giữa đêm rồi thua; hai máy; khách rời rồi vào lại; độ trễ 150 ms; các màn hình; ba mốc mở đầu). Ngoài ra `Scripts\NetSmoke.ps1` chạy host và hai khách thành ba tiến trình thật |
| Nội dung | 82 asset: 7 map (thêm `L_Frontend`), 3 hero, 1 party, 4 Xenon (Lính, Khiên, khung kẻ canh giữ Sentinel, Xeros của màn mở đầu), luật pha, luật thế giới, khu chợ, kinh tế cùng hai DataTable sách và tarot, dữ liệu mở đầu (`DA_Golem_Onboarding_Default`), 2 đoạn thoại, định nghĩa AI và combat, StateTree, 1 EQS, animation, Mannequin, 5 asset âm thanh. Bảng chữ `Content/Golem/Text/GolemText.csv` (tiếng Anh, tiếng Việt) |

## Module

| Module | Trách nhiệm hiện tại | File / dòng |
|---|---|---|
| `GolemCore` | Stable ID, kết quả và lỗi, log, settings, tag, nguyên tố và màu hiển thị, sự kiện có kiểu, AssetManager, seed dùng chung host và client (`GolemSeed`); bảng chữ (`GolemText`, `FGolemLine`); hồ sơ người chơi trên máy (`GolemProfile`) | 33 / 2.400 |
| `GolemAbilitySystem` | ASC, bộ 4 chỉ số, ability set, sát thương, gục và hồi sinh theo luật của đêm, trạng thái có thời hạn (`GolemStatusComponent`), cue; hoạt ảnh đòn đánh dự đoán trước trên máy của người bấm | 31 / 3.900 |
| `GolemCombat` | Đòn nhẹ và nặng, né, động tác class; khoảng trống màu, đạn đặt màu, Xenon và bộ não, khung kẻ canh giữ, hiệu ứng 11 sách bậc 1 | 45 / 8.500 |
| `GolemFramework` | Đội ba Golem, hero và party definition, quyền điều khiển, input; `EGolemGamePhase` và luật chuyển pha, luật gục của đêm, asset luật pha | 29 / 5.100 |
| `GolemAI` | StateTree task, AI đồng đội và phần bồi màu, threat, Combat Director; Little Princess, luật AI dùng sách | 44 / 9.000 |
| `GolemWorld` | Trạng thái khu, tiến trình thế giới (nội dung `WorldSave`), bộ sinh kẻ canh giữ, chọn sân theo seed; `ArenaVolume`, cột tương tác, màu của khu | 12 / 2.100 |
| `GolemQuest` | Giờ tự do, manh mối, cờ cốt truyện, trang sổ tay; luật và dữ liệu của ba mốc mở đầu (`GolemOnboarding`) | 7 / 810 |
| `GolemItems` | Ví DreamCoin, bảng sách và tarot, kệ cửa hàng, bậc vũ khí, asset kinh tế, hồ sơ người chơi, túi sách và bài của Golem | 10 / 2.100 |
| `GolemSave` | `PlayerSave` (bản 2: có phần DreamCoin của đêm bỏ dở và phần thưởng đã nhận), `WorldSave`, số phiên bản, subsystem đọc ghi, luật kiểm file của khách | 5 / 720 |
| `GolemUI` | `GolemGameUserSettings` (có ngôn ngữ); màn hình dạng dữ liệu (`FGolemScreenModel`, `GolemScreens`) và widget CommonUI vẽ chúng; HUD và chỉ báo khoảng trống; nội dung màn kết quả đêm, sổ tay, phòng chơi | 21 / 3.100 |
| `GolemDialogue` | Đoạn thoại và component chạy thoại; vòng ngày-đêm dùng nó cho lời Little Princess buổi sáng đầu và các cuộc trò chuyện ban ngày | 5 / 250 |
| `ThreeDreamGolems` | Game mode gốc, ba sân thử cũ, sân M0 `ColorArena`, vòng ngày-đêm `Dream` (game mode, game state, player state, controller, giao diện `AGolemDreamUI`), màn phòng chơi `Frontend`, kiểm tra ba tiến trình `Dev/GolemNetSmokeSubsystem` | 54 / 9.200 |
| `GolemDeveloper` (Editor) | Commandlet Bootstrap, authoring cho AI, combat, dữ liệu khu chợ và mở đầu; test tích hợp | 31 / 15.400 |
| `GolemOnline` | Giao diện phiên chơi `IGolemSessionBackend`, bản LAN, bản giả cho test, `UGolemSessionSubsystem` (tạo, tìm, vào, rời phòng). Module duy nhất được phép biết tới dịch vụ phiên chơi; Steam sẽ là một module riêng cắm vào đây | 11 / 2.100 |

Module runtime không phụ thuộc vòng; `Scripts/AuditModules.ps1` kiểm tra điều đó, và báo lỗi khi có include hoặc module Steam nằm ngoài `GolemOnlineSteam`.

## Đang chạy được

- **Đội ba Golem:** Mars (Earth, Warrior, đỏ), Jupiter (Sky, Hunter, vàng), Neptune (Sea, Mage, xanh dương) trong party `GolemParty:ThreeGolems`. Mỗi Golem có ASC riêng; người chơi nhận quyền điều khiển, AI nhận lại khi người chơi rời.
- **Chỉ số:** `MaxHealth`/`Health`, `Power`, `Agility`, `ColorHold`, lấy từ hero definition của từng Golem. `Power` nhân vào hệ số của đòn đánh, `Agility` nhân vào tốc độ đi và thời gian hồi né, `ColorHold` cộng vào cửa sổ trộn màu.
- **Combat:** đòn có pha lấy đà, hiệu lực, hồi; động tác class trên nút đỡ cũ (Warrior đỡ, Hunter lộn lùi bắn, Mage lá chắn); né có thời gian hồi. Golem không còn bị choáng; chỉ Xenon choáng khi một khoảng trống được lấp. Sát thương bằng `Power` nhân hệ số của đòn (nhẹ 1,0, nặng 2,5). Đòn nặng của Mars là cú vung búa, của Jupiter và Neptune là đạn bay thẳng 25 m.
- **AI:** StateTree quyết định, GAS thực thi; đồng đội theo đội hình và cứu người gục; ngân sách tấn công cho hai phe; boss hai pha.
- **Gục và hồi sinh:** `GolemLifeComponent`, ability Revive giữ nút.
- **Settings:** hiển thị, 4 bus âm thanh, đổi phím, cỡ chữ, giảm rung.
- **Vòng ngày-đêm (DEV_M1):** `AGolemDreamGameMode` (`ThreeDreamGolems/Dream`) đi qua 8 pha trên map `L_M1_Market`. Mọi luật nằm ở module miền và có test riêng; game mode chỉ nối chúng vào map. Tiến độ và những chỗ làm khác đặc tả ở [DEV_MILESTONES.md](DEV_MILESTONES.md).
- **Phòng chơi (DEV_M2):** game mở vào `L_Frontend`; tạo phòng, tìm phòng trên mạng LAN, chọn Golem, vào và rời phòng. Khách mang `PlayerSave` của mình; rời giữa đêm thì AI nhận Golem, vào lại ở điểm nghỉ.
- **Giao diện (DEV_M3):** HUD, chỉ báo khoảng trống, cửa hàng, lò rèn, sổ tay, bản đồ thành, kết quả đêm, menu, thoại; bàn phím với chuột và tay cầm; chữ tiếng Anh và tiếng Việt lấy từ bảng.
- **Mở đầu (DEV_M4):** thế giới mới bắt đầu trong giấc mơ với Xeros, rồi ngày đầu được dẫn từng bước và đêm đầu dạy màu trộn.
- **Luật trộn màu (DEV_M0):** khoảng trống 5 trạng thái và dấu ra hiệu trong `GolemCombat/Voids`; đạn đặt màu trong `GolemCombat/Projectiles`; Xenon, hai loại Lính và Khiên cùng bộ não đuổi, báo trước, ra đòn trong `GolemCombat/Xenon`; AI đồng đội bồi màu trong `GolemAI/ColorAssist`; HUD chỉ báo của sân M0 trong `ThreeDreamGolems/ColorArena`. Tiến độ chi tiết ở [DEV_MILESTONES.md](DEV_MILESTONES.md).

## Điểm vào

| Mục | Giá trị |
|---|---|
| Bản đồ mặc định | `/Game/Golem/Maps/Playables/L_Frontend` (màn phòng chơi); tạo phòng thì sang `L_M1_Market` (khu chợ khối xám, vòng ngày-đêm) |
| Các map khác | `L_M0_ColorArena` (sân M0), `L_M00_Boot`, `L_M01_TrainingYard`, `L_M02_AbilityYard`, `L_M04_PartyArena` |
| Map art (từ 2026-12-28) | `/Game/Kingdom/Maps/L_Kingdom_Main` (thành phố), `/Game/TestBuilding/Maps/TestBuilding` (mọi công trình, HDA thử tham số; cần Houdini Engine). Không nằm trong `MapsToCook` |
| Đi thử environment | `AGolemEnvironmentGameMode`, `AGolemEnvironmentPlayerController`, `AGolemEnvironmentCharacter` (`ThreeDreamGolems/Environment`), tách khỏi đội, pha và file lưu. Test `Golem.Environment.CityWalk` |
| Dựng lại nội dung | `Scripts\ContinuousRun.ps1 -Action Bootstrap -Milestone 0`, rồi `1`, `2`, `4`, `10` (sân M0 và Xenon), `11` (dữ liệu khu chợ, mở đầu, thoại và map), `12` (`L_Frontend`) |
| Build, test | `Scripts\ContinuousRun.ps1 -Action BuildEditor`, `-Action Test -TestFilter 'Golem.'`; nhiều nhóm một lượt: `-TestFilter 'Golem.Dream+Golem.Phase'` |
| File lưu | `Saved/SaveGames/<hồ sơ>_PlayerSave.sav`, `<hồ sơ>_WorldSave.sav`; hồ sơ mặc định là `Golem`, đổi bằng `-GolemProfile=` hoặc biến console `golem.SaveSlot`. `golem.WorldSeed` đặt seed khi tạo thế giới mới; `golem.SkipOnboarding 1` cho thế giới mới bỏ qua ba mốc mở đầu |
| Kiểm tra ba tiến trình | `Scripts\NetSmoke.ps1`: một host và hai khách trên máy này qua mạng LAN, báo cáo ở `Saved/Evidence/NetSmoke` |
| Lệnh phòng chơi cho người làm game | `golem.Session.Host`, `golem.Session.Find`, `golem.Session.Join`, `golem.Session.Leave`; tham số dòng lệnh `-GolemName=`, `-GolemSession=` |

Tên map `L_M0x_...` theo số mốc của kế hoạch cũ; sân đấu của M0 là `L_M0_ColorArena`. Bootstrap ghi lại số thiết kế (chỉ số Golem, hệ số đòn đánh, Xenon) vào asset mỗi lần chạy, nên đổi bản nháp là sửa số trong commandlet rồi chạy lại mốc 10.

### Phím của vòng ngày-đêm

Một bảng duy nhất trong code: `GolemDreamInput::Controls()` (`GolemDreamPlayerController.cpp`); tên từng hành động nằm trong bảng chữ (`Control.<id>`).

| Việc | Bàn phím và chuột | Tay cầm |
|---|---|---|
| Di chuyển, nhìn | WASD, chuột | Cần trái, cần phải |
| Đòn nhẹ, đòn nặng | Chuột trái, chuột phải | RT, LT |
| Né, động tác class | Shift trái, Q | B, LB |
| Ra hiệu, cứu đồng đội (giữ) | X, E | D-pad lên, X |
| Đổi Golem (chơi đơn) | Tab | RB |
| Dùng cột đang đứng cạnh; mở cửa hàng hoặc lò rèn | F | A |
| Dùng sách ở ô 1–4, bật tarot ở ô 1–3 | F1–F4, F5–F7 | chọn ô rồi dùng, xem dưới |
| Chọn ô trước, ô sau; dùng ô đang chọn | Lăn chuột lên, xuống; chuột giữa | D-pad trái, phải; D-pad xuống |
| Sổ tay, bản đồ thành, menu | G, M, Esc | View, bấm cần phải, Start |

Trong một màn hình: chuột, phím mũi tên hoặc D-pad để chọn nút, Enter hoặc A để nhận, Esc hoặc B để đóng.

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

Xenon loại Ném và Húc, tinh anh, hai khung kẻ canh giữ còn lại, sách bậc 2 và 3, 16 lá tarot còn lại, dream stone, độ khó 2 và 3, bốn khu còn lại, trận Xeros thật và các đoạn cảnh sau lần thắng đầu mỗi khu, mời bạn, Steam (phòng, relay, Steam Cloud, thành tựu), art. Chơi nhiều người đã được kiểm trong một tiến trình editor và bằng ba tiến trình trên một máy, chưa kiểm trên nhiều máy thật.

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
- **Ví và bậc vũ khí của người chơi** nằm ở `UGolemProfileComponent` trên player state; phần của Golem do AI điều khiển về ví host. Khách gửi `PlayerSave` của mình khi vào phòng (`ServerSubmitPlayerSave`), host gửi lại để máy khách ghi ở đúng các thời điểm host lưu (`ClientStorePlayerSave`).
- **Test chơi thật của vòng ngày-đêm** dùng chung lớp `FSession` (`GolemDreamTestSession.h`): file lưu riêng qua `golem.SaveSlot`, tự xoá sau khi chạy, ngôn ngữ ép về tiếng Anh, bỏ qua ba mốc mở đầu trừ khi kịch bản xin chạy chúng. Chạy có hình (`-Rendered`) với `-GolemDreamShots=<thư mục>` thì các kịch bản ghi thêm ảnh chụp màn hình.
- **Giao diện của vòng ngày-đêm là dữ liệu trước, hình sau.** `GolemDreamUI::Build*` (`GolemDreamUIViews.cpp`) dựng `FGolemHudView` và các `FGolemScreenModel` từ trạng thái đã sao chép, giống nhau trên host và khách; widget của `GolemUI` chỉ vẽ. Thêm một màn là thêm một hàm dựng model và một giá trị `EGolemDreamScreen`. Sân M0 và sân PartyArena cũ vẫn dùng HUD vẽ tay (`AGolemPartyArenaHUD`).
- **Mọi chữ người chơi đọc là một dòng của bảng chữ.** Host gửi `FGolemLine` (khoá và tham số), mỗi máy tự đọc theo ngôn ngữ của mình; câu từ chối của host đi qua `GolemText::ForResult` (dòng `Result.<Context>`). Thêm chữ là thêm dòng vào `GolemText.csv`, đủ cả hai cột ngôn ngữ, nếu không test `Golem.Text.GameTableIsComplete` hỏng.
- **Ai muốn biết Golem vừa ra đòn gì thì so số đếm**, không nhìn cờ `bAttacking`: `UGolemCombatComponent::GetLightAttackCount`, `GetHeavyAttackCount`, `GetDodgeCount`. Một đòn kết thúc và đòn kế bắt đầu trong cùng khung hình thì cờ không đổi.
- **File thế giới ghi `bDayOver`** khi đêm của ngày đó đã xong; lần mở game sau bắt đầu ở sáng ngày kế. Mở game giữa ngày vẫn bắt đầu lại buổi sáng của ngày đó với đủ giờ tự do (hành vi có từ DEV_M1, chưa đổi).
- **Chữ trong thế giới của bản khối xám** (cột, sân) quay về camera của người chơi tại máy đó mỗi khung hình (`GolemWorldLabel::FaceViewer`); chữ của `UTextRenderComponent` chỉ đọc được từ một phía.
- **Choáng chỉ đến từ khoảng trống.** `UGolemVoidHostComponent` gắn tag `State.Combat.Staggered` cho Xenon trong `StaggerSeconds` sau mỗi lần lấp. Tag này vẫn chặn ability combat và AI của bất kỳ actor nào mang nó, nên sách kỹ năng gây choáng ở M1 dùng lại được.
- **Khung campaign cũ trong `GolemWorld` và `GolemQuest` đã xoá ngày 2026-11-29** (thế giới cốt truyện, bản đồ vùng, ping, anchor, gate, quest campaign) cùng 6 test của nó; bản cũ nằm trong lịch sử git. Test hội thoại và test cài đặt được giữ, đổi tên thành `Golem.Dialogue.*` và `Golem.UI.LocalPreferencesAndSemanticRemap`. `GolemDialogue` còn nguyên và chưa có ai gọi.
- **Asset âm thanh** (`SC_Golem_*`, `SMix_Golem_User`) do commandlet campaign cũ tạo. Commandlet đó đã bị xoá, nên không dựng lại được nếu mất.
- **Lần khởi động đầu chậm vì PSO** (việc tồn P-04) và **ca timeout ngẫu nhiên trong ma trận encounter** (P-05) thuộc về nội dung đã xoá hoặc để M4 xử lý.
