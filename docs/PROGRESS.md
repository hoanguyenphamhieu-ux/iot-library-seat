# Tiến độ dự án

> Cập nhật ngày 19/12/2026 (tuần 6). Nhóm đã chạy thử phần cứng ngày 18/12 và xác nhận giao diện V3 trên CoreIOT bằng dữ liệu mô phỏng ngày 19/12.
>
> Quy ước tuần: tuần 1 = 10–16/11, tuần 2 = 17–23/11, tuần 3 = 24–30/11, tuần 4 = 1–7/12, tuần 5 = 8–14/12, tuần 6 = 15–21/12. Cần đối chiếu lại với lịch học kỳ để chắc tuần 6 trùng tuần 16 (hạn nộp).
>
> **Quyết định của nhóm (01/12):** làm xong tất cả rồi mới chụp minh chứng cho mọi tiêu chí một lượt (mục 6). Riêng email thầy xác nhận T15 lưu ngay vì không đổi theo code.

## 1. Tóm tắt

- **Đã chạy được trên phần cứng thật, cả hai chiều (23/11):**
  - Chiều lên: node `Seat-01` (radar) → ESP-NOW → bridge → USB → gateway → CoreIOT. `Seat-01`, `Room-A`, `Library-Gateway` đều Active, `loss_pct = 0%`.
  - Chiều xuống: lệnh `setWarning` từ CoreIOT (RPC debug terminal) và từ web local đều tới được LED ghế, có ACK `success: true`.
- **Firmware (nhánh `a-firmware`) xong A1–A7, đã chạy thật 18/12:** 2 ghế (`Seat-01`, `Seat-02`) đều có radar + ToF và đủ 3 trạng thái; ESP-NOW có mã hóa trên cả 3 mạch; OTA qua CoreIOT chạy trọn vòng (`Seat-01` 1.2 → 1.3); TinyML chạy trên `Seat-01`.
- **Gateway:** có B4–B8, đã merge vào `main` (PR #2, #3, #5). Đã chạy với CoreIOT thật và `fake_bridge`: telemetry, RPC + ACK, gửi bù, web local, AI IsolationForest, cảnh báo tự động khi mất mạng, thống kê theo ngày.
- **T15:** thầy đã xác nhận cách hiểu A (gateway chuyển dữ liệu và lệnh hai chiều) ngày 01/12. Không cần đồng bộ thuộc tính.
- **Gateway chạy thật 18/12:** rút mạng thật, gateway tự bật/tắt cảnh báo, khi có mạng lại gửi bù đủ outbox.
- **Dashboard V3 đã hoàn thành giao diện.** Nhóm đã nhập widget vào CoreIOT và kiểm tra bố cục, trạng thái hai ghế và thống kê trong ngày. Người giữ phần cứng sẽ kiểm tra dữ liệu thật và điều khiển LED từ V3.
- **Còn lại** gồm kiểm thử tích hợp V3, rule chain, thông báo, ThingsBoard local, sao lưu cấu hình sau tích hợp, đo mất gói và hoàn thiện tài liệu.

## 2. Trạng thái từng bước

### Chuẩn bị chung

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| 0.1 | Đặt linh kiện | Xong | Đã về và lắp đủ: 2 LD2410C, 2 VL53L0X (đã hàn), dây |
| 0.2 | Cài phần mềm | Xong | Mới cài trên máy của Hòa; 2 bạn còn lại cài khi bắt đầu |
| 0.3 | Repo GitHub | Xong | Public, `hoanguyenphamhieu-ux/iot-library-seat`; mỗi vai một nhánh; `main` khóa, chỉ merge qua Pull Request (đã merge PR #1–#6) |
| 0.4 | Device `Library-Gateway` trên CoreIOT | Xong | Token nằm trong `gateway/.env` (không commit). Cuối dự án nên đổi (xoay) token |
| 0.5 | Project Edge Impulse | Xong | |
| 0.6 | Họp chốt hợp đồng | Chưa làm | |
| — | Đăng ký nhóm và đề tài với thầy | Cần xác nhận | |
| — | Email hỏi thầy cách hiểu T15 | Xong | 01/12: thầy xác nhận cách hiểu A. Lưu ảnh email vào `docs/evidence/T15_thay_xac_nhan.png` |
| 3 | `CONTRACT.md`, `seat_packet.h` | Cần xác nhận | `seat_packet.h` đã có; `docs/CONTRACT.md` đang **trống (0 byte)**, cần điền |
| — | `README.md` ở thư mục gốc | Chưa làm | Đang trống; đề yêu cầu README hướng dẫn sử dụng |

### Vai A — Firmware

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| A1 | Project PlatformIO cho node và bridge | Xong | Board `yolo_uno`; đã nạp thật, flash 8 MB, Arduino core 2.0.17 |
| A2 | Đọc radar LD2410C | Xong | Nối TX radar → D9 (GPIO18), RX radar → D8 (GPIO17); firmware radar 2.44; `setMaxGate(2)` (~1,5 m), thử lại tối đa 3 lần khi cấu hình thất bại (01/12). Đã test ngồi gần và đi xa |
| A3 | Đọc ToF, hiệu chỉnh ngưỡng | Xong | Cả 2 node có ToF (`[TOF] OK`). `TOF_OBJECT_MM = 400`; `tof = 2000` là ngoài tầm đo; ToF tự khởi động lại khi treo (commit 09/12) |
| A4 | Máy trạng thái + LED 4 màu | Xong | EMPTY / OCCUPIED / OBJECT_ONLY chạy trên cả 2 ghế, debounce 3 s, heartbeat 10 s; LED xanh / đỏ / cam, nháy vàng khi có lệnh warn. Nhãn `ai`: 0 `empty`, 1 `person_still`, 2 `person_move`, 3 `bag` |
| A5 | ESP-NOW node ↔ bridge (T06) | Xong (còn đo khoảng cách) | 18/12: `Seat-01` và `Seat-02` ↔ bridge, mã hóa BẬT trên cả 3 mạch, `loss_pct = 0%`. Khi bật mã hóa, `NODE_MACS` phải có đủ MAC của từng node. `rssi = 0` khi bật mã hóa (nghi bộ lọc promiscuous không khớp frame mã hóa, chưa kiểm chứng). **Chưa đo mất gói theo khoảng cách** (README firmware bước 8): `docs/measurements/` mới có `rpc_latency.csv` |
| A6 | OTA (T14) | Xong | 18/12: `enterOta` → node vào WiFi, tải `.bin` 998.176 byte, kiểm SHA256, ghi, khởi động lại, `fw_state = UPDATED`, `current_fw_version` 1.2 → 1.3. Gói chỉ gán cho `Seat-01` (file chứa WiFi và token) |
| A7 | TinyML (T04, T05) | Xong | Model 3 lớp chạy trên `Seat-01` (`USE_TINYML`, env `node1`); `Seat-02` vẫn dùng luật (`conf = 0`). Số liệu và giới hạn ở mục *TinyML* bên dưới |
| A8 | Web server trên node (T07, tùy chọn) | Chưa làm | Chỉ làm nếu dư thời gian |

#### TinyML (A7): số liệu đưa vào báo cáo

- **Dữ liệu:** 9 file × 56 s (đã cắt 4 s đầu mỗi file), 10 Hz, 3 nhãn EMPTY / OBJECT_ONLY / OCCUPIED, 3 file mỗi nhãn, thu một buổi sáng (10/12) trên một bố trí. Chia 6 train / 3 test (67% / 33%). Dữ liệu ở `tinyml/data/`.
- **Impulse (Edge Impulse):** cửa sổ 2066 ms, bước 525 ms, 6 trục (`m0`, `m1`, `m2`, `s2`, `s3`, `tof`), khối Flatten (42 đặc trưng), mạng Dense 20 → 10, 100 epoch, learning rate 0,0005, lượng tử hóa int8.
- **Kết quả:** validation 100%; test trên 3 file không dùng để train đạt 100% với cả float32 và int8 (UNCERTAIN 0%). Con số này lạc quan vì test chỉ có 3 file cùng buổi thu; xác suất int8 bão hòa (0 hoặc 1) nên `conf = 100` không phải độ tin cậy hiệu chỉnh.
- **Trên ESP32-S3:** tiền xử lý ≈ 0,38 ms, suy luận ≈ 0,46 ms; Flash thêm ≈ 26 KB, RAM thêm ≈ 3 KB. Quyết định mỗi 500 ms; 10 s đầu sau khởi động dùng luật; `conf` < 60% quay về luật.
- **Thử thật trên `Seat-01` (10/12):** đứng dậy đi xa → EMPTY sau khoảng 6 s (gồm debounce 3 s); ngồi yên hơn 1 phút → OCCUPIED ổn định; đặt balo lên ghế rồi đi → OBJECT_ONLY, về chậm khoảng 25–30 s (một lần thử).
- **Mô hình dựa chủ yếu vào radar**, vì `tof` của balo (≈ 215 mm) và của người ngồi (≈ 225 mm) gần như nhau.
- `DATAFLOW.md` vẫn mô tả 4 nhãn, ngưỡng 70% và TinyML trên cả hai node. Cần đồng bộ với [kiến trúc hiện tại](ARCHITECTURE.md).

### Vai B — Gateway

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| B1 | venv, `requirements.txt` | Xong | `requirements.txt` đã lưu UTF-8 và chỉ giữ thư viện thật sự dùng (bỏ pandas) |
| B2 | `fake_bridge.py` | Xong | |
| B3 | Gửi telemetry lên CoreIOT (T08, T15) | Xong | Đã chạy với bridge thật |
| B4 | RPC hai chiều + ACK | Xong | Test thật 23/11: `setWarning` → `{"success":true}`, LED nháy vàng; latency ghi vào `docs/measurements/rpc_latency.csv`. 18/12: gateway tự gửi `warn` khi mất mạng, ACK 14 ms và 10 ms |
| B5 | SQLite, gửi bù khi mất mạng | Xong | 18/12 rút mạng thật: 09:44:39 mất CoreIOT, 09:45:00 `Seat-02: mat mang, tu bat canh bao (obj_secs=120)`, 09:45:13 tự tắt khi có người ngồi, 09:45:42 `Gui bu 18 ban tin (con 0 trong outbox)` |
| B6 | Web local (T10) | Xong | Dùng được trên ghế thật. Đã sửa hiển thị "Cập nhật X s trước" và tắt log `werkzeug` (PR #5) |
| B7 | AI trên gateway (T09) + số liệu thống kê | Xong (code) | IsolationForest huấn luyện trên dữ liệu giả lập (phải ghi rõ trong báo cáo); cần chạy lại khi có dữ liệu thật |
| B8 | Chuyển sang bridge thật, README | Xong | `SERIAL_URL=COM10` trên máy Hòa |
| B9 | Test rút mạng thật (T08, T10) | Xong | 18/12, xem B5; ảnh `B4_gateway_*.png` |
| B10 | Đo độ trễ RPC | Đang làm | `rpc_latency.csv` có 4 dòng `setWarning` (4–9 ms) + 2 dòng `enterOta`; cần khoảng 20 lần `setWarning` |
| B11 | Dọn code | Xong | Dòng `item["hog"]` lặp đã xóa trên `main` (commit 0791449); nhánh `a-firmware` nhận khi merge `main` |

### Vai C — Cloud và tích hợp

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| C1 | Device profile, server attributes | Xong | `library-seat`, `room`; `hogLimitSec = 120`, `inactivityTimeout = 30000` |
| C2 | Dashboard (T11) + thống kê | Đang làm | Đã nhập và kiểm tra giao diện V3 ở chế độ mô phỏng. Chờ kiểm tra telemetry và RPC trên cả hai ghế. V3 chưa có biểu đồ lịch sử `free_seats` theo giờ |
| C3 | Rule chain `Seat Logic` (T12) | Chưa làm | Chưa có lệnh RPC nào xuất phát từ rule chain xuống ghế |
| C4 | Notification (T13) | Chưa làm | |
| C5 | Gói OTA | Xong | Gói `seat-node` 1.3 (SHA256), gán riêng cho `Seat-01`; dùng ở A6 ngày 18/12 (Hòa tạo) |
| C6 | ThingsBoard local trên Docker (N07) | Chưa làm | |
| C7 | Khung báo cáo | Chưa làm | Bắt đầu từ tuần 3 |
| C8 | Bàn giao và sao lưu cấu hình | Đang làm | Đã có [JSON widget V3](../dashboard/Smart-Library-Seat-FINAL.json) và [hướng dẫn tích hợp](../dashboard/README.md). Còn xuất toàn bộ dashboard và rule chain sau tích hợp |

#### Giao diện Smart Library Seat V3 trên CoreIOT

![Dashboard Phòng đọc A với Seat-01 trống và Seat-02 giữ chỗ trên 2 phút](../dashboard/smart-library-seat-demo.png)

*Ảnh mô phỏng ngày 19/12. Seat-02 có đồ trong 134 giây nên thẻ chuyển cam. Ghế này vẫn được tính trong mục “Chỉ có đồ”.*

### Ghép nối

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| G1 | Node → bridge → gateway → CoreIOT (1 ghế) | Xong | 23/11, `Seat-01` |
| G2 | Lệnh từ CoreIOT và web local xuống ghế | Xong | 23/11 |
| G3 | Đủ 2 ghế, có `OBJECT_ONLY` | Xong | 18/12: bridge và gateway thấy cả `Seat-01` lẫn `Seat-02`, có `OBJECT_ONLY` |
| G4 | OTA chạy trọn vòng trên ghế thật | Xong | 18/12, xem A6 |

## 3. So với kế hoạch

| Tuần | Mục tiêu theo kế hoạch | Thực tế |
|---|---|---|
| 1 (10–16/11) | Đặt linh kiện, repo, CoreIOT, `fake_bridge`, gateway gửi telemetry | Phần mềm vượt kế hoạch (đã xong B3, C1); linh kiện đặt trễ |
| 2 (17–23/11) | Firmware đọc cảm biến, ESP-NOW; RPC; dashboard | Linh kiện về giữa tuần; radar, ESP-NOW, ghép nối 2 chiều đã chạy. Gateway xong B4–B8. Còn ToF và dashboard |
| 3 (24–30/11) | Ghép nối lần 1, rule chain, notification | Gateway sửa theo góp ý (PR #5). Rule chain, notification chưa làm |
| 4 (1–7/12) | OTA, lắp lên bàn thật — **mốc đủ 9 điểm lõi** | Code OTA đã có (01/12), chờ xác nhận chạy trọn vòng. Cloud (T11–T13) và ToF vẫn là điểm nghẽn |
| 5 (8–14/12) | TinyML, AI gateway, web local, N07 | ToF chạy, thu dữ liệu và train TinyML (10/12). Cloud và N07 chưa làm |
| 6 (15–21/12) | Đo đạc, báo cáo, video, nộp | 18/12 chạy thử OTA, 2 ghế, mã hóa và mất mạng, đã chụp minh chứng A và B. Ngày 19/12 đã nhập V3 trên CoreIOT với dữ liệu mô phỏng |

## 4. Việc tiếp theo (ưu tiên)

1. **Người giữ phần cứng** làm theo [hướng dẫn V3](../dashboard/README.md), đối chiếu dữ liệu hai ghế, thử bật/tắt LED và lưu minh chứng T11. **Phần cloud** còn cấu hình `Seat Logic` (T12), thông báo (T13) và xuất cấu hình (C8).
2. Điền `README.md` gốc và `docs/CONTRACT.md`. Cập nhật `DATAFLOW.md` theo TinyML thực tế.
3. **A: đo mất gói theo khoảng cách** (README firmware bước 8), lưu vào `docs/measurements/`.
4. **B** đo đủ khoảng 20 lần RPC (B10). PR #9 đã sửa lỗi đọc dòng JSON bị cắt bằng bộ đệm Serial.
5. **Chụp minh chứng còn thiếu** (mục 6).
6. Mỗi thành viên **commit bằng tài khoản của chính mình**; lịch sử commit vẫn chỉ có 2 người (Hòa, Tú).
7. Cuối dự án: **đổi token CoreIOT** (`Library-Gateway`, `Seat-01`, `Seat-02`) và mật khẩu WiFi đã nhúng vào firmware OTA.

## 5. Rủi ro hiện tại

| Rủi ro | Ảnh hưởng | Cách giảm |
|---|---|---|
| ~~Hiểu sai T15 (2 điểm)~~ | — | Đã giải quyết 01/12: thầy xác nhận cách hiểu A |
| Chưa kiểm thử V3 với ghế thật, chưa có T12 và T13 | Thiếu minh chứng T11–T13 | Kiểm tra RPC thủ công từ V3 và kiểm tra riêng lệnh tự động từ rule chain cùng thông báo |
| ~~OTA khó (2 điểm)~~ | — | Đã giải quyết 18/12: OTA chạy trọn vòng 1.2 → 1.3 |
| Dồn chụp minh chứng về cuối | Hết thời gian, hoặc phát hiện lỗi quá muộn | Chốt mốc đóng băng code; ghi cách chụp từng ảnh; chụp trước lúc hạn nộp ít nhất 2–3 ngày |
| Lịch sử commit chỉ có 2 tên cho 3 người | Đề yêu cầu thấy commit của mọi thành viên | Mỗi người tự commit bằng tài khoản của mình, kiểm tra `git config user.name` |
| Token nằm trong repo public hoặc log | Lộ quyền điều khiển thiết bị | Không commit `.env`, `secrets.h`; file `.bin` OTA chứa token của `Seat-01`, **không commit**, chỉ gán cho `Seat-01`; xoay token cuối dự án |
| Radar bắt nhầm ghế bên, người đứng cạnh ghế | Sai trạng thái khi demo; người đứng cạnh vài giây bị báo OCCUPIED dù `tof` bằng ghế trống | Đã giới hạn ~1,5 m; đặt 2 chỗ cách nhau ít nhất 1 m; debounce 3 s lọc người đi ngang |
| TinyML ít dữ liệu | Test 100% trên 3 file là lạc quan; chạm vào node làm `s2` nhảy lên 100 có thể báo OCCUPIED giả; OBJECT_ONLY về chậm sau khi đặt đồ | Ghi rõ giới hạn trong báo cáo; thu thêm dữ liệu nếu còn thời gian |
| `rssi = 0` khi bật mã hóa | Dashboard và báo cáo không có RSSI thật | Ghi trong báo cáo; sửa cách bridge lấy RSSI nếu còn thời gian |
| Tranh chấp cổng COM của bridge | Nạp lỗi `Access is denied` | Mỗi lúc chỉ một việc dùng cổng: nạp, monitor, hoặc gateway |

## 6. Checklist minh chứng

Chụp một lượt sau mốc đóng băng code, lưu vào `docs/evidence/`, đặt tên cố định theo mã (ví dụ `T08_log_gateway.png`). Không để lộ token trong ảnh.

- [x] T06 — Serial của bridge nhận gói từ 2 ghế; code callback ESP-NOW *(`T06_ESPNOW_bridge_2_ghe_ma_hoa_BAT.png`, `T06_devices_Seat01_Seat02_active.png`; còn ảnh code callback)*
- [x] T08 — log gateway: nhận Serial, publish MQTT, chuyển RPC xuống ghế *(`T08_RPC_setWarning_dashboard_gateway.png`)*
- [ ] T15 — email thầy xác nhận (làm ngay); danh sách device con và tab Relations của `Library-Gateway`; log `Khai bao device`; ACK RPC `success: true` *(đã có: log `Khai bao device` trong `B4_gateway_mat_CoreIOT_outbox.png`, ACK trong T08. Còn thiếu: ảnh email thầy, tab Relations)*
- [x] C2 — giao diện V3 trên CoreIOT với dữ liệu mô phỏng (ảnh ở mục Vai C)
- [ ] T11 — xác nhận bốn màu, thống kê và RPC trên hai ghế thật
- [ ] T12 — ảnh rule chain `Seat Logic`; tab Events; alarm Active rồi Cleared
- [ ] T13 — thông báo trên web và điện thoại
- [x] T14 — trang OTA updates; log tải firmware; `current_fw_version` mới *(`T14_*.png`; còn thiếu ảnh trang OTA updates, không bắt buộc)*
- [x] T05 — Edge Impulse: Data acquisition, Impulse design, confusion matrix *(`T05_EI_*.png`)*
- [ ] T04 — đã có log `T04_node_Seat01_TinyML_serial_log.png`, còn thiếu biểu đồ `ai` trên dashboard
- [ ] T09 — đã có log `AI_hog_count_anomaly.png`, còn thiếu minh chứng `hog_anomaly = true` trên dashboard
- [x] T10 — web local chạy khi không có internet *(`T10_*.png`, `B4_gateway_*.png`)*
- [ ] N07 — `docker ps` và dashboard tại `localhost:8080`
- [x] Cải tiến: mã hóa ESP-NOW *(`T06_ESPNOW_bridge_2_ghe_ma_hoa_BAT.png`; ảnh cũ `ESPNOW_ma_hoa_BAT_node_boot.png` có dòng radar lỗi, nên thay hoặc bỏ)*
- [x] Cải tiến: gateway tự cảnh báo khi mất mạng *(`B4_gateway_*.png`)*
