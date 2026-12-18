# Tiến độ dự án

> Cập nhật: phần Vai A và Ghép nối ngày 18/12/2026; Vai B, Vai C và mục 3 giữ theo bản 23/11 (mỗi vai tự cập nhật phần mình), trừ các dòng có ghi ngày 18/12. Trạng thái: **Xong** · **Đang làm** · **Chưa làm** · **Chờ linh kiện** · **Cần xác nhận** (chưa rõ đã làm chưa).
>
> Quy ước tuần: tuần 1 = 10–16/11, tuần 2 = 17–23/11, tuần 3 = 24–30/11, tuần 4 = 1–7/12, tuần 5 = 8–14/12, tuần 6 = 15–21/12. Cần đối chiếu lại với lịch học kỳ để chắc tuần 6 trùng tuần 16 (hạn nộp).

## 1. Tóm tắt

- **Đã chạy được trên phần cứng thật, cả hai chiều:**
  - Chiều lên: node `Seat-01` (radar) → ESP-NOW → bridge → USB → gateway → CoreIOT. `Seat-01`, `Room-A`, `Library-Gateway` đều Active, `loss_pct = 0%`.
  - Chiều xuống: lệnh `setWarning` từ CoreIOT (RPC debug terminal) và từ web local đều tới được LED ghế, có ACK `success: true`.
- **Firmware (nhánh `a-firmware`) đã xong A1–A7:** đọc radar và ToF, máy trạng thái 3 trạng thái, LED, ESP-NOW node ↔ bridge có mã hóa, OTA qua CoreIOT (1.2 → 1.3, 18/12) và TinyML trên `Seat-01`.
- **Gateway (Tú) đã có B4–B7:** RPC + ACK, SQLite gửi bù, web local, AI IsolationForest. Đã merge vào `main` (PR #2).
- **Đã có 2 ghế thật (18/12):** `Seat-01` (radar + ToF, chạy TinyML) và `Seat-02` (radar + ToF, quyết định bằng luật). Cả hai đều lên được trạng thái `OBJECT_ONLY`.
- **Đã chốt 3 cải tiến:** LED 4 màu + mã hóa ESP-NOW, gateway cảnh báo khi mất mạng, dashboard thống kê (chi tiết trong [`ARCHITECTURE.md`](ARCHITECTURE.md) mục 6). Đã chạy thật: mã hóa ESP-NOW (bật trên node 1, node 2 và bridge) và gateway tự cảnh báo khi mất mạng (18/12). Dashboard thống kê thuộc C2, chưa xác nhận.

## 2. Trạng thái từng bước

### Chuẩn bị chung

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| 0.1 | Đặt linh kiện | Xong | Đã về: 2 LD2410C, 2 VL53L0X, dây; VL53L0X chưa hàn chân |
| 0.2 | Cài phần mềm | Xong | Mới cài trên máy của Hòa; 2 bạn còn lại cài khi bắt đầu |
| 0.3 | Repo GitHub | Xong | Public, `hoanguyenphamhieu-ux/iot-library-seat`; nhánh `a-firmware`, `b-gateway`, `c-cloud`; `main` khóa, chỉ merge qua Pull Request |
| 0.4 | Device `Library-Gateway` trên CoreIOT | Xong | Token nằm trong `gateway/.env` (không commit) |
| 0.5 | Project Edge Impulse | Xong | |
| 0.6 | Họp chốt hợp đồng | Chưa làm | |
| — | Đăng ký nhóm và đề tài với thầy | Cần xác nhận | |
| — | Email hỏi thầy cách hiểu T15 | Cần xác nhận | |
| 3 | `CONTRACT.md`, `seat_packet.h` | Xong | |

### Vai A — Firmware

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| A1 | Project PlatformIO cho node và bridge | Xong | Board `yolo_uno`; đã nạp thật, flash 8 MB, Arduino core 2.0.17 |
| A2 | Đọc radar LD2410C | Xong | Nối TX radar → D9 (GPIO18), RX radar → D8 (GPIO17); firmware radar 2.44; `setMaxGate(2)` (~1,5 m). Đã test ngồi gần và đi xa |
| A3 | Đọc ToF, hiệu chỉnh ngưỡng | Xong | Cả 2 node có ToF (`[TOF] OK`). `TOF_OBJECT_MM = 400`; `tof = 2000` nghĩa là ngoài tầm đo; ToF tự khởi động lại khi treo (commit 09/12) |
| A4 | Máy trạng thái + LED 4 màu | Xong | 3 trạng thái EMPTY/OCCUPIED/OBJECT_ONLY chạy trên cả 2 ghế, debounce 3 s; nhãn `ai` gửi lên: 0 trống, 1 người ngồi, 3 vật. Có log làm minh chứng; chưa có ảnh LED cam |
| A5 | ESP-NOW node ↔ bridge (T06) | Xong | 18/12: `Seat-01` và `Seat-02` ↔ bridge, mã hóa BẬT trên cả 3 mạch (`ma hoa BAT`), `loss_pct = 0%`. Khi bật mã hóa, `NODE_MACS` phải có đủ MAC từng node (Seat-02 từng không lên vì thiếu). `rssi` = 0 khi bật mã hóa (nghi bộ lọc promiscuous không khớp frame mã hóa, chưa kiểm chứng). Đo mất gói theo khoảng cách (README bước 8): **Cần xác nhận**, chưa thấy số liệu trong `docs/measurements/` |
| A6 | OTA (T14) | Xong | 18/12: lệnh `enterOta` → node vào WiFi, tải `.bin` 998.176 byte từ CoreIOT, kiểm SHA256, ghi, khởi động lại, báo `fw_state = UPDATED`; `current_fw_version` 1.2 → 1.3. Gói chỉ gán cho `Seat-01` (file chứa WiFi và token) |
| A7 | TinyML (T04, T05) | Xong | Model 3 lớp chạy trên `Seat-01` (`USE_TINYML`); `Seat-02` vẫn dùng luật (`conf = 0`). Số liệu và giới hạn ở mục *TinyML* bên dưới |
| A8 | Web server trên node (T07, tùy chọn) | Chưa làm | Chỉ làm nếu dư thời gian |

#### TinyML (A7): số liệu đưa vào báo cáo

- **Dữ liệu:** 9 file × 56 s (đã cắt 4 s đầu mỗi file), 10 Hz, 3 nhãn EMPTY / OBJECT_ONLY / OCCUPIED, 3 file mỗi nhãn, thu một buổi sáng (10/12) trên một bố trí. Chia 6 train / 3 test (67% / 33%).
- **Impulse (Edge Impulse):** cửa sổ 2066 ms, bước 525 ms, 6 trục (`m0`, `m1`, `m2`, `s2`, `s3`, `tof`), khối Flatten (42 đặc trưng), mạng Dense 20 → 10, 100 epoch, learning rate 0,0005, lượng tử hóa int8.
- **Kết quả:** validation 100%; test trên 3 file chưa dùng để train đạt 100% với cả float32 và int8 (UNCERTAIN 0%). Con số này lạc quan vì test chỉ có 3 file cùng buổi thu, và xác suất int8 bão hòa (0 hoặc 1) nên không phải độ tin cậy hiệu chỉnh.
- **Trên ESP32-S3:** tiền xử lý ≈ 0,38 ms, suy luận ≈ 0,46 ms; Flash thêm ≈ 26 KB, RAM thêm ≈ 3 KB. Chạy mỗi 500 ms; 10 s đầu sau khởi động dùng luật; `conf` < 60% quay về luật.
- **Thử thật trên `Seat-01` (10/12):** đứng dậy đi xa → EMPTY sau khoảng 6 s (gồm debounce 3 s); ngồi yên hơn 1 phút → OCCUPIED ổn định; đặt balo lên ghế rồi đi → OBJECT_ONLY, về chậm khoảng 25–30 s (một lần thử).
- **Mô hình dựa chủ yếu vào radar**, vì `tof` của balo (≈ 215 mm) và của người ngồi (≈ 225 mm) gần như nhau.

### Vai B — Gateway

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| B1 | venv, `requirements.txt` | Xong | `requirements.txt` đang lưu dạng UTF-16, nên lưu lại UTF-8 |
| B2 | `fake_bridge.py` | Xong | |
| B3 | Gửi telemetry lên CoreIOT (T08, T15) | Xong | Đã chạy với bridge thật |
| B4 | RPC hai chiều + ACK | Xong | Test thật 23/11: `setWarning` từ RPC debug terminal → `{"success":true}`, LED nháy vàng; latency ghi vào `docs/measurements/rpc_latency.csv`. 18/12: gateway tự bật/tắt cảnh báo khi mất mạng (`auto-warn`, ACK 14 ms và 10 ms) |
| B5 | SQLite, gửi bù khi mất mạng | Xong | Test rút mạng thật 18/12: sau khi nối lại, `Gui bu 18 ban tin (con 0 trong outbox)` |
| B6 | Web local (T10) | Xong | Đã dùng bật/tắt cảnh báo trên ghế thật. Nên tắt log `werkzeug` cho đỡ rối |
| B7 | AI trên gateway (T09) + số liệu thống kê | Xong (code) | Mô hình huấn luyện trên dữ liệu giả lập; cần chạy lại khi có dữ liệu thật |
| B8 | Chuyển sang bridge thật, README | Xong | `SERIAL_URL=COM10` trên máy Hòa |

### Vai C — Cloud và tích hợp

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| C1 | Device profile, server attributes | Xong | `library-seat`, `room`; `hogLimitSec = 120`, `inactivityTimeout = 30000` |
| C2 | Dashboard (T11) + thống kê | Cần xác nhận | Đã có dashboard `Test RPC` (RPC debug terminal) để test |
| C3 | Rule chain `Seat Logic` (T12) | Chưa làm | |
| C4 | Notification (T13) | Chưa làm | |
| C5 | Gói OTA | Xong | Gói `seat-node` 1.3 (SHA256), gán riêng cho `Seat-01`; đã dùng ở A6 ngày 18/12 |
| C6 | ThingsBoard local trên Docker (N07) | Chưa làm | |
| C7 | Khung báo cáo | Chưa làm | Bắt đầu từ tuần 3 |

### Ghép nối

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| G1 | Node → bridge → gateway → CoreIOT (1 ghế) | Xong | 23/11, `Seat-01` |
| G2 | Lệnh từ CoreIOT và web local xuống ghế | Xong | 23/11 |
| G3 | Đủ 2 ghế, có `OBJECT_ONLY` | Xong | 18/12: bridge và gateway thấy cả `Seat-01` lẫn `Seat-02`, có `OBJECT_ONLY` |

## 3. So với kế hoạch

| Tuần | Mục tiêu theo kế hoạch | Thực tế |
|---|---|---|
| 1 (10–16/11) | Đặt linh kiện, repo, CoreIOT, `fake_bridge`, gateway gửi telemetry | Phần mềm vượt kế hoạch (đã xong B3, C1); linh kiện đặt trễ |
| 2 (17–23/11) | Firmware đọc cảm biến, ESP-NOW; RPC; dashboard | Linh kiện về giữa tuần; radar, ESP-NOW, ghép nối 2 chiều đã chạy (sớm hơn mốc ghép nối tuần 3). Gateway xong B4–B8. Còn ToF và dashboard |
| 3 (24–30/11) | Ghép nối lần 1, rule chain, notification | |
| 4 (1–7/12) | OTA, lắp lên bàn thật — **mốc đủ 9 điểm lõi** | |
| 5 (8–14/12) | TinyML, AI gateway, web local, N07 | |
| 6 (15–21/12) | Đo đạc, báo cáo, video, nộp | |

## 4. Việc tiếp theo (ưu tiên)

1. **C2, C3, C4:** dashboard (có biểu đồ `ai`, `state`, thống kê), rule chain `Seat Logic`, notification. Đã có dữ liệu thật từ 2 ghế để test.
2. **Đo mất gói theo khoảng cách** (README firmware bước 8) nếu chưa có số liệu trong `docs/measurements/`.
3. **Báo cáo:** đưa số liệu TinyML, OTA, mã hóa và các giới hạn ở mục 5 vào báo cáo. Báo Tú (gateway) về lỗi `readline()` đọc dòng dở, và báo phần C về `rssi` = 0 khi bật mã hóa.
4. **Mở Pull Request** `a-firmware` → `main`.
5. **Tùy chọn, nếu còn thời gian:** thu thêm dữ liệu TinyML (đặt đồ rồi đi, đứng cạnh ghế, ngồi đọc điện thoại) rồi train lại; bật TinyML cho `Seat-02`.
6. Xác nhận với thầy về T15 nếu chưa hỏi.

## 5. Rủi ro hiện tại

| Rủi ro | Ảnh hưởng | Cách giảm |
|---|---|---|
| Hiểu sai T15 (2 điểm) | Mất điểm nếu thầy hiểu khác | Hỏi thầy sớm |
| OTA khó (2 điểm) | Đã xử lý | OTA chạy thật ngày 18/12 (1.2 → 1.3, SHA256 khớp) |
| Radar bắt nhầm ghế bên | Sai trạng thái khi demo | Đã giới hạn ~1,5 m; khi có node 2, đặt 2 chỗ cách nhau ít nhất 1 m và test |
| Tranh chấp cổng COM của bridge | Nạp lỗi `Access is denied` | Mỗi lúc chỉ một việc dùng cổng: nạp, monitor, hoặc gateway |
| TinyML ít dữ liệu | 9 file một buổi sáng, một bố trí; test 100% trên 3 file là lạc quan. Chạm vào node làm năng lượng tĩnh `s2` nhảy lên 100 và có thể báo OCCUPIED giả | Ghi rõ giới hạn trong báo cáo; thu thêm dữ liệu nếu còn thời gian |
| Người đứng cạnh ghế bị báo OCCUPIED | Radar (gate ≤ 2) thấy người, dù `tof` vẫn bằng ghế trống; sau khi đặt đồ rồi đi, `OBJECT_ONLY` về chậm (khoảng 25–30 s trong một lần thử) | Debounce 3 s lọc người đi ngang; ghi giới hạn; thu thêm dữ liệu "đặt đồ rồi đi" |
| `rssi` = 0 khi bật mã hóa | Gateway và dashboard hiện RSSI 0 | Báo phần C; sửa cách bridge lấy RSSI nếu còn thời gian |

## 6. Checklist minh chứng

- [x] T06 — Serial của bridge nhận gói từ 2 ghế; code callback ESP-NOW *(`T06_ESPNOW_bridge_2_ghe_ma_hoa_BAT.png`, `T06_devices_Seat01_Seat02_active.png`)*
- [x] T08 — log gateway: nhận Serial, publish MQTT, chuyển RPC xuống ghế *(nhớ lưu ảnh vào `docs/evidence/`)*
- [ ] T15 — danh sách device con và tab Relations của `Library-Gateway`
- [ ] T11 — dashboard đủ 4 màu trạng thái; biểu đồ thống kê
- [ ] T12 — ảnh rule chain `Seat Logic`; tab Events; alarm Active rồi Cleared
- [ ] T13 — thông báo trên web và điện thoại
- [x] T14 — trang OTA updates; log tải firmware; `current_fw_version` mới *(`T14_OTA_node_serial_log_1.2_to_1.3.png`, `T14_CoreIOT_Seat01_telemetry_fw_UPDATED.png`, `T14_CoreIOT_Seat01_assigned_firmware_1.3.png`; chưa có ảnh trang OTA updates)*
- [x] T05 — Edge Impulse: Data acquisition, Impulse design, confusion matrix *(các ảnh `T05_EI_*.png`)*
- [ ] T04 — log nhãn TinyML trên node; biểu đồ `ai` trên dashboard *(đã có log `T04_node_Seat01_TinyML_serial_log.png` và telemetry `ai`/`conf` trên CoreIOT; còn thiếu biểu đồ `ai` trên dashboard)*
- [ ] T09 — `ai_job.py`; `hog_anomaly = true` trên dashboard
- [x] T10 — web local chạy khi không có internet *(`T10_gateway_local_CoreIOT_mat_ket_noi_outbox2.png`, `T10_B5_reconnect_gui_bu_7_ban_tin.png`, `B4_gateway_*.png`)*
- [ ] N07 — `docker ps` và dashboard tại `localhost:8080`
- [x] Cải tiến: mã hóa ESP-NOW *(`ESPNOW_ma_hoa_BAT_node_boot.png`, `T06_ESPNOW_bridge_2_ghe_ma_hoa_BAT.png`)*
- [x] Cải tiến: gateway tự cảnh báo khi mất mạng *(`B4_gateway_mat_CoreIOT_outbox.png`, `B4_gateway_tu_bat_canh_bao_va_gui_bu.png`)*