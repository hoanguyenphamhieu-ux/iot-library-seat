# Tiến độ dự án

> Cập nhật ngày 20/12/2026 (tuần 6, bản nộp). Hệ thống đã chạy trên phần cứng thật với 2 ghế; dashboard CoreIOT dùng dữ liệu thật; rule chain và thông báo (T12, T13) đã cấu hình; số liệu đo cho báo cáo nằm trong `docs/measurements/`.
>
> Quy ước tuần: tuần 1 = 10–16/11, tuần 2 = 17–23/11, tuần 3 = 24–30/11, tuần 4 = 1–7/12, tuần 5 = 8–14/12, tuần 6 = 15–21/12.

## 1. Tóm tắt

- **Chuỗi hai chiều chạy trên phần cứng thật:** node ghế (radar + ToF) → ESP-NOW có mã hóa → bridge → USB → gateway Python → CoreIOT; lệnh `setWarning` từ CoreIOT và từ web cục bộ tới được LED ghế, có ACK `success: true`.
- **Firmware:** 2 ghế (`Seat-01`, `Seat-02`) đủ 3 trạng thái; TinyML chạy trên `Seat-01`; OTA qua CoreIOT chạy trọn vòng (`Seat-01` 1.2 → 1.3, 18/12).
- **Gateway:** telemetry, RPC + ACK, outbox SQLite và gửi bù, web cục bộ, AI IsolationForest, tự cảnh báo khi mất mạng; đã thử rút mạng thật (18/12).
- **CoreIOT:** dashboard `Smart Library Seat` hiển thị dữ liệu thật của 2 ghế (T11); rule chain `Seat Logic` tạo / xóa alarm và gửi RPC `setWarning` (T12); thông báo `Seat hogging alert` cho nhóm `librarian` (T13). T12, T13 được kiểm thử bằng thiết bị thử `Seat-Test`.
- **T15:** thầy đã xác nhận cách hiểu A (gateway chuyển dữ liệu và lệnh hai chiều) ngày 01/12.
- **Không làm:** web server trên node (T07), ThingsBoard local (N07), các tính năng nâng cao N01–N07.

## 2. Trạng thái từng bước

### Chuẩn bị chung

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| 0.1 | Đặt linh kiện | Xong | 3 YoloUNO, 2 LD2410C, 2 VL53L0X |
| 0.2 | Cài phần mềm | Xong | PlatformIO, Python 3.11 |
| 0.3 | Repo GitHub | Xong | Public; mỗi vai một nhánh, merge vào `main` qua Pull Request (PR #1–#16) |
| 0.4 | Device `Library-Gateway` trên CoreIOT | Xong | Token nằm trong `gateway/.env` (không commit) |
| 0.5 | Project Edge Impulse | Xong | |
| — | Email hỏi thầy cách hiểu T15 | Xong | 01/12: thầy xác nhận cách hiểu A |
| — | `README.md` ở thư mục gốc | Xong | Hướng dẫn cài đặt và chạy, đồng bộ với Chương 6 của báo cáo |

### Vai A — Firmware

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| A1 | Project PlatformIO cho node và bridge | Xong | Board `yolo_uno`, flash 8 MB, Arduino core 2.0.17 |
| A2 | Đọc radar LD2410C | Xong | TX radar → GPIO18, RX radar → GPIO17; `setMaxGate(2)` (~1,5 m), `RADAR_NO_ONE_WINDOW_S = 2` |
| A3 | Đọc ToF, hiệu chỉnh ngưỡng | Xong | `TOF_OBJECT_MM = 400`; `tof = 2000` là ngoài tầm đo; ToF tự khởi động lại khi treo |
| A4 | Máy trạng thái + LED | Xong | EMPTY / OCCUPIED / OBJECT_ONLY, debounce 3 s, heartbeat 10 s; LED xanh / đỏ / cam, nháy vàng khi có lệnh cảnh báo |
| A5 | ESP-NOW node ↔ bridge (T06) | Xong | Mã hóa BẬT trên cả 3 mạch, kênh 1. 0/613 gói ESP-NOW bị mất (`loss_pct_log.csv`). `rssi = 0` khi bật mã hóa. Chưa đo mất gói theo khoảng cách |
| A6 | OTA (T14) | Xong | 18/12: `enterOta` → tải `.bin` 998 176 byte, kiểm SHA-256, khởi động lại, `fw_state = UPDATED`, 1.2 → 1.3; 87 s từ lúc vào chế độ OTA (`ota_time.csv`). Gói chỉ gán cho `Seat-01` (file chứa Wi-Fi và token) |
| A7 | TinyML (T04, T05) | Xong | Model 3 lớp trên `Seat-01` (env `node1`); `Seat-02` dùng luật (`conf = 0`) |
| A8 | Web server trên node (T07) | Không làm | |
| A9 | Đo đạc cho báo cáo | Xong | `tinyml_time.csv`, `state_change.csv` (env `node1_measure`, script `measure_state.py`), `ota_time.csv`, `loss_pct_log.csv`, `e2e_latency.csv` |

#### TinyML (A7)

- **Dữ liệu:** 9 file × 56 s, 10 Hz, 3 nhãn EMPTY / OBJECT_ONLY / OCCUPIED, thu một buổi (10/12) trên một bố trí. Chia 6 file huấn luyện / 3 file kiểm tra. Dữ liệu ở `tinyml/data/`.
- **Impulse:** cửa sổ 2066 ms, bước 525 ms, 6 trục (`m0`, `m1`, `m2`, `s2`, `s3`, `tof`), Flatten (42 đặc trưng), Dense 20 → 10, 100 epoch, lượng tử hóa int8.
- **Kết quả:** Model testing trên 3 file kiểm tra đạt 100% với cả float32 và int8. Con số này lạc quan vì dữ liệu ít và cùng buổi thu.
- **Trên ESP32-S3:** tiền xử lý + suy luận trung bình 0,83 ms (253 lần, `tinyml_time.csv`); Flash thêm ≈ 26 KB, RAM thêm ≈ 3 KB. 10 s đầu sau khởi động và khi `conf` < 60% thì dùng luật.
- **Mô hình dựa chủ yếu vào radar**, vì `tof` của balo và của người ngồi gần như nhau.
- `DATAFLOW.md` còn mô tả thiết kế ban đầu (4 nhãn, ngưỡng 70%, TinyML trên cả hai node); kiến trúc thực tế xem [ARCHITECTURE.md](ARCHITECTURE.md).

### Vai B — Gateway

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| B1 | venv, `requirements.txt` | Xong | |
| B2 | `fake_bridge.py` | Xong | Chỉ dùng để thử khi chưa có phần cứng, không dùng làm số liệu báo cáo |
| B3 | Gửi telemetry lên CoreIOT (T08, T15) | Xong | MQTT Gateway API |
| B4 | RPC hai chiều + ACK | Xong | 14 lần `setWarning`: TB 6,8 ms, 0–16 ms (`rpc_latency.csv`) |
| B5 | SQLite, gửi bù khi mất mạng | Xong | 18/12 rút mạng thật: tự bật cảnh báo ở 120 s, gửi bù 18 bản tin khi có mạng lại |
| B6 | Web cục bộ (T10) | Xong | Flask `127.0.0.1:5000`; đã sửa `age_s` và tắt log `werkzeug` |
| B7 | AI trên gateway (T09) | Xong | IsolationForest huấn luyện trên dữ liệu tổng hợp (đã ghi trong báo cáo) |
| B8 | Chuyển sang bridge thật | Xong | |
| B9 | Test rút mạng thật | Xong | 18/12, xem B5 |
| B10 | Đo độ trễ | Xong | RPC gateway → node (B4); gateway → CoreIOT: ước lượng TB ≈ 933 ms, 20 mẫu (`e2e_latency.csv`) |
| B11 | Sửa đọc Serial | Xong | PR #9: gom byte vào bộ đệm thay cho `readline()` (lỗi cắt đôi dòng JSON) |

### Vai C — Cloud và tích hợp

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| C1 | Device profile, server attributes | Xong | `library-seat`, `room`; `hogLimitSec = 120` |
| C2 | Dashboard (T11) | Xong | Widget `Smart Library Seat` dùng dữ liệu thật của `Seat-01`, `Seat-02` (`docs/evidence/T11_dashboard_du_lieu_that_18-12.png`) |
| C3 | Rule chain `Seat Logic` (T12) | Xong | Tạo alarm `Seat hogging` và gửi RPC `setWarning` khi `OBJECT_ONLY` và `obj_secs ≥ hogLimitSec`; xóa alarm và tắt cảnh báo khi hết giữ chỗ. Xuất cấu hình: [`rule-chain-seat-logic.json`](../dashboard/rule-chain-seat-logic.json). Kiểm thử bằng `Seat-Test` |
| C4 | Notification (T13) | Xong | Rule `Seat hogging alert` gửi thông báo cho nhóm `librarian` khi có alarm mới |
| C5 | Gói OTA | Xong | Gói `seat-node` 1.3 (SHA-256), gán riêng cho `Seat-01` |
| C6 | ThingsBoard local (N07) | Không làm | |
| C7 | Báo cáo | Xong | |
| C8 | Sao lưu cấu hình | Xong | [JSON widget](../dashboard/Smart-Library-Seat-FINAL.json), [rule chain](../dashboard/rule-chain-seat-logic.json), [hướng dẫn tích hợp](../dashboard/README.md) |

#### Dashboard Smart Library Seat trên CoreIOT (dữ liệu thật)

![Dashboard với dữ liệu thật của Seat-01 và Seat-02](evidence/T11_dashboard_du_lieu_that_18-12.png)

*Dữ liệu thật ngày 18/12/2026, khung 09:00–09:30: Seat-01 giữ chỗ trên 2 phút, Seat-02 có người.*

### Ghép nối

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| G1 | Node → bridge → gateway → CoreIOT | Xong | 23/11 (1 ghế), 18/12 (2 ghế) |
| G2 | Lệnh từ CoreIOT và web cục bộ xuống ghế | Xong | 23/11 |
| G3 | Đủ 2 ghế, có `OBJECT_ONLY` | Xong | 18/12 |
| G4 | OTA chạy trọn vòng trên ghế thật | Xong | 18/12 |

## 3. Kết quả đo (Bảng 4.1 của báo cáo)

| Chỉ số | Số lần | Trung bình | Min / Max | Mục tiêu | File |
|---|---|---|---|---|---|
| Độ trễ gateway → CoreIOT (ms) | 20 | ≈ 933 | 278 / 1865 | < 2000 | `e2e_latency.csv` |
| Độ trễ lệnh gateway → node, tới ACK (ms) | 14 | 6,8 | 0 / 16 | < 100 | `rpc_latency.csv` |
| Mất gói ESP-NOW (%) | 613 gói | 0 | 0 / 0 | < 5 | `loss_pct_log.csv` |
| Độ chính xác TinyML, tập kiểm tra (%) | 3 file | 100 | — | ≥ 95 | Edge Impulse |
| Tiền xử lý + suy luận TinyML (ms) | 253 | 0,83 | 0,81 / 0,95 | < 10 | `tinyml_time.csv` |
| Người rời ghế → EMPTY (s) | 5 | 12,3 | 8,9 / 16,6 | ≤ 10 (chưa đạt) | `state_change.csv` |
| Lấy đồ vật đi → EMPTY (s) | 5 | 5,6 | 4,2 / 7,5 | ≤ 30 | `state_change.csv` |
| Cập nhật OTA (s) | 1 | 87 | — | ≤ 120 | `ota_time.csv` |

## 4. Hạn chế còn lại

- Chỉ có 2 ghế thật; `Seat-03` chỉ khai báo trên CoreIOT.
- Thời gian nhận biết người rời ghế (12,3 s) chưa đạt mục tiêu 10 s.
- Độ trễ mới đo theo từng đoạn; chưa đo mất gói theo khoảng cách; OTA mới đo một lần.
- Rule chain và thông báo mới kiểm thử bằng `Seat-Test`, chưa kiểm chứng trên ghế thật.
- TinyML ít dữ liệu; IsolationForest huấn luyện trên dữ liệu tổng hợp.
- `rssi = 0` khi bật mã hóa ESP-NOW; OTA dùng `setInsecure()`.

## 5. Việc sau khi chấm

1. Xóa thiết bị thử `Seat-Test` trên CoreIOT.
2. Đổi token CoreIOT (`Library-Gateway`, `Seat-01`, `Seat-02`) và mật khẩu Wi-Fi đã nhúng vào gói OTA.

## 6. Danh sách minh chứng (`docs/evidence/`)

- [x] T04 — `T04_node_Seat01_TinyML_serial_log.png`
- [x] T05 — `T05_EI_*.png` (dữ liệu, impulse, bộ phân loại, Model testing float32 và int8)
- [x] T06 — `T06_ESPNOW_bridge_2_ghe_ma_hoa_BAT.png`, `T06_devices_Seat01_Seat02_active.png`
- [x] T08 — `T08_RPC_setWarning_dashboard_gateway.png`, `B4_gateway_*.png`
- [x] T09 — `AI_hog_count_anomaly.png`
- [x] T10 — `T10_*.png`
- [x] T11 — `T11_dashboard_du_lieu_that_18-12.png`
- [x] T12 — `T12_01` … `T12_09` (rule chain, alarm Active / Cleared, Events)
- [x] T13 — `T13_01` … `T13_05` (rule thông báo, chuông, Inbox)
- [x] T14 — `T14_*.png` (gán firmware, log OTA, `fw_state`, lịch sử `fw_state`)
- [x] T15 — log khai báo thiết bị con và ACK RPC trong `B4_gateway_mat_CoreIOT_outbox.png`, `T08_*.png`
- [x] Cải tiến: mã hóa ESP-NOW, gateway tự cảnh báo khi mất mạng