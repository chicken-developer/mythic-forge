# Thay bản high sau khi sửa file ZBrush

Thư mục này chứa các tile điêu khắc dùng để làm vật liệu lặp (tiling) cho nhà:

| Thư mục | Tile | Kích thước | Vật liệu sinh ra |
| --- | --- | --- | --- |
| `roof_shingles/` | ngói mái | 2 × 2 m | `roof_shingles` |
| `stone_wall/` | tường đá | 2 × 2 m | `stone_wall` |

Trong mỗi thư mục:

| File | Là gì | Ai sửa |
| --- | --- | --- |
| `<tile>.ZTL` | file ZBrush, **nguồn chính để sửa tay** | artist |
| `<tile>_high.obj` | bản high xuất từ ZBrush, thứ mà bước bake đọc. Không nằm trong git (150–200 MB) | xuất lại từ ZBrush |
| `<tile>_blockout.obj` | khối thô do Houdini dựng, dùng để kiểm tra vị trí | công cụ |
| `<tile>_height.png`, `<tile>_id.png`, `<tile>_preview.png`, `bake.json` | kết quả bake | công cụ |
| `*.prev` | bản trước đó của `.ZTL` / `_high.obj`, giữ một đời | công cụ |

Luồng dữ liệu: `.ZTL` → `_high.obj` → bake (`_height.png`, `_id.png`) → Substance Designer → texture trong
`TDGAssets/SourceAssets/HBuildGame/Materials/<tile>/` → Unreal.

## Các bước

Ví dụ dưới đây dùng `roof_shingles`; với tường đá thay bằng `stone_wall`.

### 1. Sửa trong ZBrush

1. Mở ZBrush, `Tool > Load Tool`, chọn `Assets/ZBrush/roof_shingles/roof_shingles.ZTL`, kéo tool ra canvas và bật
   `Edit`.
2. Điêu khắc như bình thường.
3. Lưu lại file nguồn: `Tool > Save As`, ghi đè `roof_shingles.ZTL`.

Giữ ba điều sau, nếu không bước bake sẽ ra sai:

- **Không di chuyển, xoay hay đổi tỉ lệ cả tool** (không dùng `Unify`, không đổi `Tool > Export > Scale / Offset`).
  Tile phải nằm đúng vị trí ban đầu để texture lặp khít.
- **Giữ từng viên ngói / viên đá là một mảnh rời.** Không gộp bằng DynaMesh, không `Merge` rồi hàn các mảnh. Mỗi
  mảnh rời cho một giá trị màu riêng trong `_id.png`.
- **Riêng ngói mái: không dời hay đổi bề rộng viên ngói.** Lưới mái trong Houdini cắt khía giữa các viên đúng theo
  vị trí các khe của tile này. Chỉ sửa bề mặt, mép, độ dày của từng viên; nếu cần đổi bố cục viên ngói thì báo để đổi
  cả hai phía (xem mục cuối).

### 2. Xuất bản high đè lên file cũ

1. Trong `Tool > Geometry`, kéo `SDiv` lên **mức cao nhất** (ZBrush xuất đúng mức đang chọn).
2. `Tool > Export`, chọn đúng tên file cũ: `Assets/ZBrush/roof_shingles/roof_shingles_high.obj`, đồng ý ghi đè.

Tên file phải giữ nguyên là `<tile>_high.obj`; công cụ không tìm tên khác.

### 3. Bake lại

Mở terminal tại `Assets/Houdini` và chạy:

```bash
hython ../../AIAssistent/tools/tilesculpt/bake_tile.py . roof_shingles
```

Xong thì mở `roof_shingles/bake.json` và `roof_shingles_preview.png` để kiểm tra:

| Trường trong `bake.json` | Giá trị tốt | Nếu sai thì do đâu |
| --- | --- | --- |
| `bounds_drift_m` | khoảng 0,001 (dưới 0,01) | tool đã bị dời hoặc đổi tỉ lệ khi xuất |
| `pieces` | 80 với `roof_shingles` | các viên đã bị gộp, hoặc bị tách thêm |
| `hit_ratio` | khoảng 0,99 trở lên | có lỗ hổng giữa các viên, hoặc xuất thiếu mảnh |

### 4. Dựng lại vật liệu

```bash
hython ../../AIAssistent/tools/substance/render_material.py . roof_shingles
```

Lệnh này mở Substance 3D Designer trong vài giây rồi tự đóng, và ghi ba texture
`T_roof_shingles_BC.png`, `T_roof_shingles_N.png`, `T_roof_shingles_ORM.png` vào
`TDGAssets/SourceAssets/HBuildGame/Materials/roof_shingles/`.

### 5. Đưa vào Unreal

Đóng Unreal editor nếu đang mở, rồi từ thư mục `TDGAssets` chạy:

```bash
python Tools/HBuild/run_game_batch.py --skip-export --assets med_tavern
```

Mỗi lần import, texture được nạp lại cho vật liệu dùng chung, nên chỉ cần import một nhà là mọi nhà đều thấy texture
mới. Bỏ `--assets med_tavern` nếu muốn import lại cả 14 nhà.

## Lưu ý

- **Đừng chạy `zbrush_run.py ... sculpt` sau khi đã sửa tay.** Lệnh đó dựng lại bản điêu khắc tự động từ blockout và
  ghi đè `.ZTL` cùng `_high.obj`. Bản ngay trước đó được giữ thành `.prev` (chỉ một đời), đổi tên lại là lấy được.
- `_high.obj` không được git theo dõi. Thứ cần commit sau khi sửa là `.ZTL`, các file `.png`, `bake.json`, và file
  `.sbs` / `.sbsar` trong `Assets/SubstanceDesigner`.
- **Đổi bố cục viên ngói** (số viên mỗi hàng, số hàng, độ lệch khe) là đổi dữ liệu ở hai nơi phải khớp nhau:
  `AIAssistent/tools/tilesculpt/tiles.json` mục `roof_shingles` (`per_row`, `rows`, `width_jitter`, `seed`,
  `round`) và tab **Native** của node `/obj/building/generator` trong `Assets/Houdini/hip/building_master.hip`
  (`Shingles Per Row`, `Shingle Rows`, `Joint Jitter`, `Shingle Seed`, `Rounded End`). Sau đó phải dựng lại blockout
  và điêu khắc lại từ đầu.
