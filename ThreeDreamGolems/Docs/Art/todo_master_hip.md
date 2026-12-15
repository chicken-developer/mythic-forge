# TODO: đưa nhà và tường thành về kiểu một hip lớn chứa các subnet (kế hoạch, chưa làm)

Viết ngày 2026-12-16 theo yêu cầu của chủ dự án. Chưa bước nào được làm. Mỗi bước làm xong: regress với baseline, chủ dự
án mở xem trong Houdini, ghi changelog `ThreeDreamGolems/Docs/Art/changelog/<asset>.md`, commit, dừng chờ duyệt.

## Kiểu cũ và kiểu hiện tại

| | Kiểu cũ (đích của kế hoạch này) | Hiện tại (2026-12-16) |
| --- | --- | --- |
| Module | Subnet trong subnet lớn, cùng một hip | Mỗi module một HDA riêng trong `otls/` (nhà 8, tường thành 11) |
| Toà nhà / mảnh tường | Subnet lớn, cuối cùng xuất thành **một** HDA | Archetype HDA chỉ ghép các component HDA |
| Giá trị | Tham số trên node | Nhà: preset JSON đọc bằng `plan()`. Tường thành: tham số trên node + preset JSON |
| Chi tiết (cửa sổ, ngói, high / low) | Subnet trong hip | Kit riêng: blockout Houdini -> Maya -> sculpt -> FBX, HDA chỉ đặt socket |
| Unreal | (tuỳ lần) | Houdini Engine -> `BP_KT_<id>`: thân + instance kit |

Kiểu cũ vẫn dùng được với Houdini Engine: Unreal chỉ cần một HDA, không quan tâm bên trong là subnet hay HDA con.

## Đã chốt (2026-12-16)

- Chủ dự án làm theo kiểu truyền thống: một hip lớn, module là subnet.
- Nhà có nội thất và vào được.
- Cửa chính và cửa sổ mở / đóng được trong game. Vì vậy chúng là actor riêng trong Unreal, không nằm trong mesh thân
  và không phải instance tĩnh (bước 3b).

## Quyết định cần chủ dự án chốt trước khi bắt đầu

| Câu hỏi | Các lựa chọn | Đề xuất |
| --- | --- | --- |
| Mấy hip | (a) hai hip: `medieval_building_master.hip`, `fortification_master.hip`; (b) một hip chung cho cả thành | (a): hai họ asset khác logic, một hip chung sẽ rất nặng (vòng thành 106k tam giác + 14 nhà) |
| Có còn xuất HDA không | (a) subnet lớn xuất thành một HDA (`kt::med_house::2.0`, `kt::fort_piece::2.0`); (b) chỉ hip, xuất FBX | (a): giữ được Houdini Engine và `BP_KT_<id>` |
| Giá trị toà nhà nằm đâu | (a) tham số trên node, preset của Houdini; (b) tham số trên node + preset JSON như tường thành hiện tại; (c) chỉ preset JSON như nhà hiện tại | (b): chỉnh tay trên node như kiểu cũ, file JSON vẫn diff được và Unreal vẫn đọc được |
| Kit (cửa sổ, cửa, ngói, corbel…) | (a) subnet dựng procedural trong hip, có low / high; (b) giữ kit FBX làm tay, hip chỉ đặt socket | (a) cho khối cơ bản và high / low để bake normal; (b) chỉ cho kit cần sculpt riêng |
| Kit trong Unreal | (a) instance như hiện tại; (b) gộp vào mesh thân | (a) cho cửa, ngói (nhẹ, sửa một lần cả thành); cửa cần mở thì là actor riêng (xem câu hỏi về cửa) |
| Standards dùng chung | Giữ `_shared/standards/` hay chuyển số vào tham số của hip | Giữ: hai hip vẫn đọc chung một chỗ |
| Các thư mục `otls/kt_*.hda` hiện tại | Xoá sau khi chuyển xong (git giữ lịch sử) hay giữ song song | Xoá sau khi regress đạt, cần chủ dự án đồng ý |

## Bước 0: baseline

- [ ] Houdini không mở hai hip master; `git status` sạch.
- [ ] Ghi baseline: 14 nhà (output 0 và output kit khi bật Allow Unapproved Kits) và 12 mảnh (Export Mode 0 và 1): số
      điểm, prim, tam giác, bbox, hash vị trí, `qa_*`. Số Unreal hiện tại ở `fortification_generator.md` (mục Houdini
      Engine) và `kt_pipeline.md`.

## Bước 1: tường thành về một subnet lớn

- [ ] Trong `fortification_master.hip`: mở khoá `/obj/fortification/generator` (Allow Editing of Contents), mỗi node
      component (`plan`, `wall`, `mass`, `parapet`, `top`, `gate`, `blocks`, `finish`, `ring`, `sockets`, `kit_place`)
      thành một subnet cùng tên: chép nội dung, giữ box và sticky, nối input / output như cũ, tham số của component trở
      thành tham số của subnet nối `ch("../x")` về node lớn (như hiện tại).
- [ ] PythonModule của HDA (`fort_apply`, `fort_save`, `std`, `look`, `layout`) chuyển về code Python của hip, hoặc giữ
      trong HDA cuối nếu chọn xuất HDA.
- [ ] Regress: 12 mảnh giống hệt baseline, cả hai Export Mode.
- [ ] Nếu chọn xuất HDA: Create Digital Asset từ subnet lớn -> `kt::fort_piece::2.0`, một thư mục `otls/kt_fort_piece.hda`
      không còn HDA con. Regress lại.

## Bước 2: nhà về một subnet lớn

- [ ] Như bước 1 cho `kt::med_house` trong `medieval_building_master.hip`: `wall_storeys`, `slabs`, `members`,
      `tower_cap`, `roof` (với `roof_tiles`, `ridge` bên trong), `kit_place` thành subnet.
- [ ] `plan()` (PythonModule) giữ nguyên logic; chỉ đổi chỗ đọc giá trị nếu chọn "tham số trên node + preset JSON": mỗi
      giá trị của preset (151 khoá) thành một tham số trên node lớn, chia tab như kiểu cũ (Thân, Tầng, Mặt tiền, Mái,
      Tháp, Ban công, Kit, Look). Chọn preset = nạp JSON vào tham số; Save = ghi tham số khác mặc định vào JSON (như
      `fort_apply` / `fort_save`). Đây là việc lớn nhất của kế hoạch.
- [ ] Regress: 14 nhà giống hệt baseline.
- [ ] Xuất HDA `kt::med_house::2.0` nếu chọn. Regress lại.

## Bước 3: kit về dạng subnet trong hip (nếu chọn)

- [ ] Mỗi kit một subnet trong hip của họ nó (hoặc một hip kit riêng như `fort_kit_blockout.hip`), có hai đầu ra
      `low` (bevel nhỏ, UV) và `high` (bevel lớn + subdivide / smooth), cùng tên mesh `_low` / `_high` để bake.
- [ ] Bake normal (và AO, curvature nếu cần) từ high sang low: trong Houdini (Labs Maps Baker) hoặc Substance Painter.
- [ ] Kit cần chi tiết riêng (vết nứt, sứt): xuất high sang ZBrush / Blender, sculpt, rồi bake như trên.
- [ ] Manifest kit giữ lại để Unreal biết mesh nào thay socket nào.

## Bước 3b: nội thất và phần tương tác

Thử trên một nhà trước (đề xuất `med_tavern`), chủ dự án duyệt, rồi mới làm cả 14.

- [ ] Số đo mới vào `_shared/standards/standards.json` (không viết cứng trong subnet): độ dày tường, cao và rộng cửa
      trong, bậc thang (cao, sâu), rộng cầu thang và lối đi, khoảng mở của cánh cửa.
- [ ] Subnet `interior`: sàn từng tầng, trần, mặt trong của tường (tường có độ dày, ô cửa có má cửa), tường ngăn, cửa
      trong, cầu thang, lỗ cầu thang trên sàn.
- [ ] Subnet `openings`: mỗi cửa chính / cửa sổ mở được là một điểm đặt ở bản lề: `P`, `orient`, `width`, `height`,
      `kind` (door, window, shutter), `unreal_instance` trỏ tới class Blueprint (`/Game/.../BP_KT_Door.BP_KT_Door_C`).
      Khung cửa nằm trong thân, cánh cửa thì không.
- [ ] Kit cánh cửa, cánh cửa sổ: mesh riêng, gốc toạ độ ở bản lề, low / high như bước 3, collision hộp đơn giản.
- [ ] Đầu ra của HDA:
  - `OUT_shell`: thân, tách thành nhiều mesh theo `unreal_split_attr` = `part` (`exterior`, `interior`, `roof`).
  - `OUT_kits`: điểm instance cho kit tĩnh (ngói, cửa sổ cố định, corbel…).
  - `OUT_actors`: điểm cửa của `openings`.
  - `OUT_collision`: nhóm `collision_geo` gồm hộp đơn giản cho tường, sàn, cầu thang (dạng dốc).
- [ ] Unreal (cần chủ dự án đồng ý phần code game):
  - Lớp C++ trong ThreeDreamGolems cho cửa: trạng thái mở / đóng / khoá, tương tác, góc mở và thời gian đọc từ data.
    `BP_KT_Door`, `BP_KT_Window` kế thừa lớp đó.
  - Thử xem Houdini Engine 5.8 có sinh được actor từ `unreal_instance` trỏ tới Blueprint không. Nếu được: bake ra actor
    cửa. Nếu không: bake ghi danh sách điểm cửa vào `BP_KT_<id>` (mảng transform + class), `BP_KT_<id>` spawn cửa lúc
    BeginPlay.
  - Nav mesh đi qua cửa (cánh cửa không chặn nav, hoặc NavLink), ánh sáng trong nhà, collision.
- [ ] Đồ nhặt được không thuộc nhà: level design đặt, hoặc HDA xuất điểm `pickup_spot` cho game spawn.

## Bước 4: Unreal

- [ ] Gộp HDA 2.0 (`hotl -l`) vào `SourceAssets/.../hda/`, reimport. Không còn cần `HOUDINI_OTLSCAN_PATH` vì không có
      HDA con.
- [ ] Bake lại `BP_KT_<id>` và `BP_KT_<piece>`; so số với baseline Unreal.

## Bước 5: dọn và tài liệu

- [ ] Xoá các thư mục component `otls/kt_*.hda` không còn dùng (chủ dự án đồng ý).
- [ ] Cập nhật `AGENTS.md`, `README.md`, `kt_pipeline.md`, `fortification_generator.md`, `ART_MILESTONES.md`.
- [ ] Changelog: `kt_med_house.md`, `kt_fort_piece.md`, các master hip.

## Được và mất

- Được: sửa mọi thứ trong một chỗ, nhìn thấy cả mạng; chỉnh tham số ngay trên node; Unreal chỉ cần một HDA.
- Mất: không còn phiên bản riêng cho từng module (sửa mái là nâng phiên bản cả toà nhà); `git diff` của một HDA rất
  lớn khó đọc hơn; hip lớn mở và cook chậm hơn; module không dùng lại được giữa nhà và tường thành (hiện cũng chưa dùng
  chung, ngoài standards).
