# Rule topology cho mesh hard surface

Nguồn: `AIAssistent/Topology.pdf` (ebook "Mastering Topology & Hard Surface Modeling", ThomasColin3D, 122 trang).
File này là bản rút gọn bằng lời của dự án, kèm số trang để tra hình gốc; không chép lại nội dung sách. Ebook viết
cho Blender và mô hình subdivision; mục 9 đổi thao tác sang node Houdini, mục 10 nói rule nào đã có trong mesh QA.

Áp dụng cho mọi mesh do pipeline tạo ra: generator nhà (Houdini), module native, blockout cho sculpt, pipeline
Blender. Khi rule ở đây mâu thuẫn với một câu cũ hơn trong `implementation-contract.md` hoặc
`hybrid-sop-workflow.md`, rule ở đây thắng.

## 0. Hai mức áp dụng

| Mức | Mesh nào | Yêu cầu |
|---|---|---|
| **A. Phẳng, cứng, không subdivide** | tường, sàn, khung, gỗ, mái phẳng của game mesh | mục 1.2, 3, 4, 5, 6, 8 |
| **B. Cong, sẽ subdivide, sẽ sculpt hoặc biến dạng** | vòm, tháp tròn, chóp, ngói cong, blockout gửi ZBrush, mọi thứ qua Subdivide | tất cả các mục, không ngoại lệ |

Trước khi dựng một bộ phận phải xác định nó thuộc mức nào. Không rõ thì coi là mức B.

## 1. Loại đa giác (tr. 6, 9-10)

1. Mức B: toàn quad. Tris và n-gon không được nằm trên mặt cong.
2. Mức A: tris và n-gon được phép trên mặt phẳng, với điều kiện n-gon lồi, đồng phẳng và khi tam giác hoá không
   sinh tam giác dài mảnh (ngưỡng của dự án, không phải của sách: cạnh dài / chiều cao > 20). Mesh xuất sang
   engine luôn bị tam giác hoá: phải nhìn kết quả sau tam giác hoá, không phải trước.
3. Hai tam giác kề một quad trên mesh mức B: đổi thành quad bằng cách thêm cạnh ở phía TRONG hai tam giác rồi
   bỏ cạnh cũ, không kéo thêm loop qua cả bộ phận (tr. 46-48). Một tam giác lẻ: chia thành ba quad (tr. 84-85).
4. N-gon cần thành quad: tam giác hoá rồi gộp lại, hoặc xoá mặt và bắc cầu / lấp lưới (tr. 107-111). Không nối
   tay từng đỉnh.

## 2. Mật độ và dòng cạnh (tr. 11-12, 31, 40-44, 114-119)

1. Mức B: mặt gần vuông, kích thước đều trên cả bề mặt. Mật độ lệch là nguồn chính của méo và vệt tối.
2. **Topology cục bộ.** Chi tiết nhỏ không được kéo loop của nó chạy hết bộ phận. Loop phải được đổi hướng, giảm
   số (ví dụ 3 về 1, 4 về 2 về 1) hoặc kết thúc ngay quanh chi tiết. Với generator: không phủ lưới ô lên cả mặt
   tường để lấy một lỗ cửa; dùng inset quanh lỗ (xem mục 5.3 về điểm thừa trên cạnh ngoài).
3. **Dựng kết cấu trước, bevel sau.** Chia khối cho đều rồi mới bevel. Không thêm loop tuỳ tiện để "giữ cạnh";
   chỉ bevel các cạnh cần sắc, không bevel mọi loop (tr. 40-44).
4. **Bắt đầu từ pattern.** Bộ phận lặp theo vòng hoặc theo hàng (cửa hoa hồng, vòm, tháp nhiều cạnh, lan can):
   chốt số đoạn của pattern dày nhất trước, các vòng bên trong dùng ước số của nó và giảm cạnh ở chỗ chuyển.
   Dựng một bản của pattern rồi nhân bản, hàn đỉnh sau khi nhân (tr. 115-116).
5. Hình không có pattern: tìm các hình đơn giản (tròn, nửa tròn) làm điểm xuất phát, giữ số cạnh hai phía bằng
   nhau để khi nối không sinh tris / n-gon (tr. 117-119).

## 3. Pole (tr. 13-14, 60-64)

1. Đỉnh lý tưởng có 4 cạnh. Pole 3 và 5 cạnh là công cụ đổi hướng loop, dùng được.
2. Pole từ 6 cạnh trở lên: tránh. Trên mặt phẳng thì vô hại (nhiều cạnh chụm vào một đỉnh vẫn được).
3. Mức B: không đặt pole trên vùng cong nhìn thấy; dời ra vùng phẳng hoặc khuất.
4. Không dùng cầu kiểu kinh-vĩ (quạt tam giác chụm ở hai cực) cho mặt cong nhẵn nhìn thấy; dùng cầu chia từ
   khối hộp (quad sphere). Chóp nhọn có cạnh cứng là ngoại lệ: đỉnh chóp là góc sắc có chủ ý.

## 4. Bevel (tr. 15-24, 45)

1. Bevel của mesh xuất ra phải là hình học thật. Bevel bằng shader chỉ dùng để bake normal map (pipeline
   Blender), không thay cho bevel trên mesh HIGH.
2. Bề rộng bevel đều dọc cả chuỗi cạnh.
3. **Không scale lệch trục sau khi đã có bevel.** Bộ phận phải ở kích thước cuối, transform đã áp, rồi mới bevel.
   Với generator: module bị Copy to Points kéo giãn theo `scale` thì bevel phải nằm sau bước copy.
4. **Bevel gỡ được.** Mesh LOW chưa bevel là nguồn; bevel là bước phía sau, tắt đi thì hình gốc còn nguyên góc.
   Không ghi bevel vào hình nguồn của module.
5. **Góc lồi và góc lõm bevel khác nhau** (tr. 15-18). Góc lồi: mặt ở góc thành hình thoi, không cần xử lý thêm.
   Góc lõm: không nối đỉnh sao cho dải bevel bị bóp ở góc; nối ở PHÍA SAU dải bevel để méo dồn vào loop đỡ phía
   sau, dải bevel giữ bề rộng. Trên mặt phẳng hai cách nối đều được; trên mặt cong phải thử cả hai.
6. Mức B: mỗi cạnh sắc cần loop đỡ ở hai bên; loop đỡ nằm sát góc, không chạy qua vùng không cần.

## 5. Boolean (tr. 32-35, 56-59)

Boolean là công cụ đúng cho hard surface khi đầu vào sạch. Bốn điều kiện, kiểm tra TRƯỚC khi nối node:

1. **Hai khối đều kín**, normal quay ra ngoài, không đỉnh trùng, không mặt bên trong, không tự cắt.
2. **Không có mặt đồng phẳng trùng nhau giữa hai khối.** Dao cắt phải xuyên qua khối bị cắt với khoảng dư rõ ràng
   (ít nhất vài cm ở tỉ lệ nhà), không dừng đúng trên mặt. Hai khối cần hợp nhất phải chồng lên nhau thật sự,
   hoặc được dựng liền từ đầu. "Chạm khít rồi phình ra vài phần mười mm" không đạt rule này.
3. **Mật độ khớp nhau trên mặt cong**: dao cắt và khối bị cắt có số đoạn tương ứng quanh đường giao, nếu không
   quanh lỗ sẽ có đỉnh không nối và n-gon không sửa được (tr. 33-35).
4. **Sau Boolean luôn hàn đỉnh theo khoảng cách** và kiểm tra đỉnh rời, kể cả khi nhìn đã ổn.
5. Kết quả Boolean chưa phải topology cuối cho mức B: vùng giao phải được dựng lại (quad, loop đỡ) trước khi
   bevel hoặc subdivide. Mức A: gộp các mặt đồng phẳng, bỏ tam giác mảnh trước khi bevel.
6. Điểm thừa nằm giữa một cạnh thẳng ở biên ngoài của khối (do lưới, do bước trước để lại) phải được gỡ trước
   khi khối đó vào Boolean: chúng làm phép hợp không khâu được các mặt đồng phẳng ở góc nhà.

## 6. Mesh kín và manifold (tr. 53, 56-59)

Một khối đặc đúng nghĩa phải thoả cả ba: mỗi cạnh thuộc đúng hai mặt; có trong và ngoài rõ ràng; không hở.
Không chấp nhận:

- cạnh thuộc ba mặt trở lên; mặt nằm bên trong khối;
- hai phần chỉ dính nhau qua một đỉnh hoặc một cạnh;
- hình không có độ dày: hai mặt nằm chồng lên nhau, hoặc tấm một lớp;
- normal quay vào trong (bevel cho kết quả lạ thường là do normal ngược).

Ngoại lệ có chủ ý: game mesh LOW được bỏ các mặt không bao giờ nhìn thấy (lưng thanh gỗ áp tường, đáy vật đặt
trên nền) để tiết kiệm tam giác, như `remove_hidden` của `game_export.py` và pipeline Blender. Việc bỏ mặt làm ở
bước xuất, sau khi khối nguồn đã kín và đã qua kiểm tra; khối đi vào Boolean, bevel hoặc sculpt thì luôn phải kín.

Sửa theo thứ tự: hàn đỉnh theo khoảng cách, quay lại normal, xoá phần rời, rồi mới tìm cạnh non-manifold còn lại.
Extrude một mặt nằm sát một mặt vuông góc phải cho kết quả kín, không để lại mặt trong (tr. 102-103).

## 7. Mặt cong (tr. 36-39, 49-51, 89-91)

1. Chi tiết lõm / inset trên mặt cong với mật độ thấp sinh cạnh chéo dài và vệt bóp. Tăng số đoạn cho tới khi
   cạnh chéo ngắn; 4 hình thang quanh một lỗ chỉ dùng trên mặt PHẲNG.
2. Cách chắc hơn: dựng chi tiết trên mặt phẳng, nhân bản, hàn đỉnh, rồi uốn cả dải thành trụ; hàn đỉnh lần nữa
   ở mối nối.
3. Giữ độ cong: sau khi thêm chi tiết, chiếu đỉnh trở lại một bản sao mật độ cao của mặt gốc. Nhóm đỉnh để phần
   nhô ra (trụ, gờ) không bị chiếu theo.
4. Tăng mật độ: mặt phẳng thì chia thẳng; mặt cong thì đánh dấu crease các cạnh sắc rồi subdivide, không chia
   thẳng (chia thẳng làm mất độ cong).
5. Dịch đỉnh trên mặt cong xong phải dàn đều lại khoảng cách dọc loop.

## 8. Danh sách kiểm trước khi xuất (tr. 112)

- đúng tỉ lệ thật (mét), gốc toạ độ đúng chỗ quy ước của asset, transform đã áp;
- normal quay ra ngoài; đỉnh đã hàn; không còn non-manifold;
- UV đã trải; seam đặt ở chỗ khuất; mật độ texel đều giữa các phần (kiểm bằng checker);
- UV không chồng nhau ở kênh dùng để bake / lightmap. Kênh tiling của game mesh (UV0, xem `docs/game_pipeline.md`)
  chồng nhau có chủ ý và không thuộc rule này;
- mỗi vật liệu có tên đúng quy ước.

## 9. Thao tác trong sách và node Houdini tương ứng

Đã kiểm các node này tồn tại trong Houdini 22.0.368. Tên tham số phải dò lại bằng hython trước khi dùng.

| Trong sách (Blender) | Houdini |
|---|---|
| Inset, extrude | PolyExtrude (inset dương: mặt trước thu vào, mặt bên là vành; inset âm đẩy mặt trước ra ngoài và đè lên vành, không dùng để tạo vành) |
| Bevel | PolyBevel |
| Merge by distance | Fuse |
| Bridge edge loops | PolyBridge |
| Grid fill | PolyFill |
| Dissolve cạnh, gộp mặt đồng phẳng | Dissolve, Divide (remove shared edges) |
| Tris to quads, triangulate | Divide, Remesh, Quad Remesh |
| Subdivision + crease | Subdivide, Crease |
| Shrinkwrap | Ray |
| Simple Deform (bend, twist), Lattice | Bend, Lattice |
| Spin, radial array | Copy and Transform, Copy to Points trên Circle |
| Tìm non-manifold, dọn mesh | Clean, PolyDoctor |
| Flip normals | Reverse; Normal để tính lại normal hiển thị |
| Vertex group | point / primitive group |

## 10. Rule nào đã được mesh QA kiểm

`hbuild/meshqa.py` và `vex/qa_*.vfl` của generator nhà:

| Rule | Bộ đếm QA | Ghi chú |
|---|---|---|
| 6: cạnh hở, non-manifold | `qa_open`, `qa_nonmanifold` | chặn gate |
| 6: mặt chồng nhau, mặt lưng áp lưng | `qa_zfight`, `qa_backtoback` | chặn gate |
| 1.2: n-gon lõm, mặt diện tích 0 | `qa_concave`, `qa_zero_area` | chặn gate |
| 1.2: n-gon lồi trên mặt phẳng | `qa_ngon` | chỉ cảnh báo, đúng với rule |
| 4: cạnh sắc chưa bevel, bevel thô | `qa_unbevelled`, `qa_coarse` | |
| 8: UV diện tích 0, mật độ texel | `qa_zero_uv`, `texel_<mat>` | |
| 5.5: mặt chôn trong khối khác | `qa_buried` | chỉ cảnh báo |

Bộ kiểm topology `hbuild/topoqa.py` (2026-11-26) đếm các rule còn lại. Nó chạy trên bất kỳ SOP nào, không nằm
trong HDA, không sửa network được kiểm; ngưỡng ở `tools/topo_qa.json`. Mọi bộ đếm của nó mới chỉ được LIỆT KÊ,
chưa có gate nào chặn theo chúng.

| Rule | Bộ đếm | Đếm cái gì |
|---|---|---|
| 1.1 | `topo_curved_ngon`, `topo_curved_tri` | n-gon / tam giác trên mặt cong |
| 1.2 | `topo_sliver`, `topo_long_tri`, `topo_tri_zero` | sau khi tam giác hoá như script xuất: tam giác kim (dài / cao > 20 và cao < 1 cm), tam giác dài, tam giác diện tích 0 |
| 2.1 | `topo_density`, `topo_stretch` | mặt cong lệch diện tích hơn 4 lần so với mặt cong kề; quad cong dài hơn 8 lần bề rộng |
| 3 | `topo_pole_curved`, `topo_pole6` | đỉnh từ 6 cạnh trên mặt cong / ở bất kỳ đâu |
| 4.2 | `topo_bevel_taper` | dải bevel có hai đầu lệch bề rộng hơn 25 % |
| 4.5 | `topo_bevel_pinch` | dải bevel ở góc lõm có hai đầu lệch hơn 50 % |
| 5.6 | `topo_inline`, `topo_redundant` | điểm nằm giữa một cạnh cứng thẳng; trong đó điểm không còn cạnh nào khác |

Giới hạn phải nhớ khi đọc số:

- "Mặt cong" là mặt có ít nhất hai cạnh gặp mặt kề ở góc 2 đến 35 độ (hoặc một cạnh như vậy với một mặt đã là
  cong). Dải bevel không tính là mặt cong. Mặt phẳng bị vênh vài độ có thể bị tính nhầm.
- Dải bevel lấy từ group `bevel_faces` nếu mesh có; ngoài ra quad hẹp hơn 5 cm cũng coi là dải bevel. Quad kim
  do Boolean để lại vì thế không vào `topo_sliver`.
- `topo_bevel_pinch` đo bề rộng dải bevel, không đọc được cách nối đỉnh như hình trong sách: là chỉ báo, phải
  nhìn lại bằng mắt.
- Tam giác hoá dùng Divide mặc định, giống `game_export.py` và `bake_asset.py`, để số đếm đúng với mesh xuất.
- Rule 2.2 (topology cục bộ), 2.3, 2.4 và 7 vẫn không đo được bằng số.

Lệnh (hython, từ `Assets/Houdini/`):

    hython ../../AIAssistent/tools/topo_report.py . [preset ...]      # ghi AIAssistent/docs/topology_qa.json
    hython ../../AIAssistent/tools/topo_report.py --hip <file.hip> --sop <đường dẫn SOP>
    hython ../../AIAssistent/tools/topo_report.py --selftest          # 8 hình mẫu có đáp án

## 11. Chỗ generator hiện tại chưa theo rule (2026-11-26)

Ghi lại để việc sửa có thứ tự, không phải để coi là chấp nhận được:

- 5.2: các khối được dựng chạm khít rồi `weld_inflate` phình 0,3 mm trước khi hợp nhất. Đây là nguyên nhân của
  chuỗi sửa lỗi sau Boolean và của việc phải dò dung sai theo từng preset.
- 5.5 / 2.3: mesh HIGH bevel "mọi cạnh cứng" của khối đã qua Boolean, chưa gộp mặt đồng phẳng trước.
- 4.3: module mặt đứng được dựng ở bề rộng danh nghĩa rồi bị `scale` của điểm layout kéo giãn theo từng nhịp;
  bevel nằm sau bước copy nên không bị giãn, nhưng bề rộng khung cửa thì có.
- 2.2: module tường VEX ghép 4 hộp quanh lỗ cửa. Bản thử `native/` (wall_bay, window) đã theo 2.2 và 5.6.

Bộ kiểm topology tìm thêm trên med_tavern (HIGH, số đo 2026-11-26, `docs/topology_qa.json`):

- 1.2: `game_export.py` và `bake_asset.py` tam giác hoá bằng Divide mặc định. Mặt có điểm nằm giữa một cạnh thì
  thành tam giác diện tích 0: 76 tam giác trên mesh HIGH hiện tại. Divide với `avoidsmallangles` bật không sinh
  ra chúng (đã thử trên một mặt mẫu); chưa đổi trong script xuất.
- 1.2: 852 tam giác kim nhìn thấy được, 346 trên tường (mảnh vụn của Boolean).
- 4.2: 1634 dải bevel lệch bề rộng, 1116 trên đố cửa (`mullion`).
- 5.6: 344 điểm giữa cạnh trên các khối trước khi hàn; phần lớn trên `timber_plate`, do `timber_seg` cố ý chia
  thanh thành đoạn 0,4 m cho bước roof clip.
- Khung cửa của bản thử `native/` có 12 mặt mỗi nhịp tam giác hoá ra diện tích 0 (điểm chữ T nơi đố gặp vành
  khung): cùng nguyên nhân và cùng cách sửa với dòng đầu.
