# Tiến độ dự án

> Cập nhật: 01/12/2026 (đầu tuần 4). Trạng thái: **Xong** · **Đang làm** · **Chưa làm** · **Chờ linh kiện** · **Cần xác nhận** (chưa rõ đã làm chưa).
>
> Quy ước tuần: tuần 1 = 10–16/11, tuần 2 = 17–23/11, tuần 3 = 24–30/11, tuần 4 = 1–7/12, tuần 5 = 8–14/12, tuần 6 = 15–21/12. Cần đối chiếu lại với lịch học kỳ để chắc tuần 6 trùng tuần 16 (hạn nộp).
>
> **Quyết định của nhóm (01/12):** làm xong tất cả rồi mới chụp minh chứng cho mọi tiêu chí một lượt (mục 6). Riêng email thầy xác nhận T15 lưu ngay vì không đổi theo code.

## 1. Tóm tắt

- **Đã chạy được trên phần cứng thật, cả hai chiều (23/11):**
  - Chiều lên: node `Seat-01` (radar) → ESP-NOW → bridge → USB → gateway → CoreIOT. `Seat-01`, `Room-A`, `Library-Gateway` đều Active, `loss_pct = 0%`.
  - Chiều xuống: lệnh `setWarning` từ CoreIOT (RPC debug terminal) và từ web local đều tới được LED ghế, có ACK `success: true`.
- **Firmware (nhánh `a-firmware`, đã merge PR #4 và #6):** đọc radar, máy trạng thái, LED 4 màu, ESP-NOW node ↔ bridge, và **code OTA qua CoreIOT (fw 1.1)** đẩy lên 01/12. Đã gửi lệnh `enterOta` tới `Seat-01` hai lần (ACK ok), **chưa có xác nhận node tải xong và lên `fw 1.1`**.
- **Gateway:** có B4–B8, đã merge vào `main` (PR #2, #3, #5). Đã chạy với CoreIOT thật và `fake_bridge`: telemetry, RPC + ACK, gửi bù, web local, AI IsolationForest, cảnh báo tự động khi mất mạng, thống kê theo ngày.
- **T15:** thầy đã xác nhận cách hiểu A (gateway chuyển dữ liệu và lệnh hai chiều) ngày 01/12. Không cần đồng bộ thuộc tính.
- **Còn thiếu:** ToF chưa hàn chân (chưa có `OBJECT_ONLY`), mới có 1 node; phía cloud (dashboard, rule chain, thông báo) chưa làm; TinyML chưa làm.
- **Đã chốt 3 cải tiến:** LED 4 màu + mã hóa ESP-NOW, gateway cảnh báo khi mất mạng, dashboard thống kê (chi tiết trong [`ARCHITECTURE.md`](ARCHITECTURE.md) mục 6).

## 2. Trạng thái từng bước

### Chuẩn bị chung

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| 0.1 | Đặt linh kiện | Xong | Đã về: 2 LD2410C, 2 VL53L0X, dây; VL53L0X chưa hàn chân |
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
| A3 | Đọc ToF, hiệu chỉnh ngưỡng | Chờ linh kiện | VL53L0X chưa hàn chân (cần xác nhận lại). Sau khi hàn: chạy env `sensors`, đặt `TOF_OBJECT_MM` = khoảng cách ghế trống − 100 |
| A4 | Máy trạng thái + LED 4 màu | Đang làm | EMPTY/OCCUPIED, LED xanh/đỏ, nháy vàng khi có lệnh warn đã chạy. Còn `OBJECT_ONLY` (cam), cần ToF |
| A5 | ESP-NOW node ↔ bridge (T06) | Đang làm | `Seat-01` ↔ bridge chạy 2 chiều, mất gói 0%. Còn: node `Seat-02`, bật mã hóa, đo mất gói theo khoảng cách. Đã sửa RSSI trên core 2.x (promiscuous), cần xác nhận số âm |
| A6 | OTA (T14) | Đang làm | Code xong (`firmware/node/src/ota.cpp`, README bước 9), `fw 1.1`; `enterOta` đã gửi 2 lần ngày 01/12, ACK ok. **Còn xác nhận:** `fw_state = UPDATED` và `current_fw_version = 1.1` trên CoreIOT |
| A7 | TinyML (T04, T05) | Chưa làm | Cần ToF để thu dữ liệu đủ 4 nhãn bằng env `collect` |
| A8 | Web server trên node (T07, tùy chọn) | Chưa làm | Chỉ làm nếu dư thời gian |

### Vai B — Gateway

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| B1 | venv, `requirements.txt` | Xong | `requirements.txt` đã lưu UTF-8 và chỉ giữ thư viện thật sự dùng (bỏ pandas) |
| B2 | `fake_bridge.py` | Xong | |
| B3 | Gửi telemetry lên CoreIOT (T08, T15) | Xong | Đã chạy với bridge thật |
| B4 | RPC hai chiều + ACK | Xong | Test thật 23/11: `setWarning` → `{"success":true}`, LED nháy vàng; latency ghi vào `docs/measurements/rpc_latency.csv` |
| B5 | SQLite, gửi bù khi mất mạng | Xong (code) | Đã test cảnh báo tự động khi mất mạng với `fake_bridge`; **chưa test rút mạng thật** |
| B6 | Web local (T10) | Xong | Dùng được trên ghế thật. Đã sửa hiển thị "Cập nhật X s trước" và tắt log `werkzeug` (PR #5) |
| B7 | AI trên gateway (T09) + số liệu thống kê | Xong (code) | IsolationForest huấn luyện trên dữ liệu giả lập (phải ghi rõ trong báo cáo); cần chạy lại khi có dữ liệu thật |
| B8 | Chuyển sang bridge thật, README | Xong | `SERIAL_URL=COM10` trên máy Hòa |
| B9 | Test rút mạng thật (T08, T10) | Chưa làm | Rút mạng 1–2 phút khi đang chạy, cắm lại, kiểm tra outbox gửi bù đủ |
| B10 | Đo độ trễ RPC | Đang làm | `rpc_latency.csv` có 3 dòng `setWarning` + 2 dòng `enterOta`; cần khoảng 20 lần `setWarning` |
| B11 | Dọn code | Chưa làm | Xóa dòng `item["hog"]` bị lặp trong `gateway/web/app.py` (dòng 113–114) |

### Vai C — Cloud và tích hợp

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| C1 | Device profile, server attributes | Xong | `library-seat`, `room`; `hogLimitSec = 120`, `inactivityTimeout = 30000` |
| C2 | Dashboard (T11) + thống kê | Cần xác nhận | Đã có dashboard `Test RPC` (RPC debug terminal) để test |
| C3 | Rule chain `Seat Logic` (T12) | Chưa làm | Chưa có lệnh RPC nào xuất phát từ rule chain xuống ghế |
| C4 | Notification (T13) | Chưa làm | |
| C5 | Gói OTA | Cần xác nhận | Cần xác nhận đã tạo gói `seat-node 1.1` trên CoreIOT và gán cho `Seat-01` (README firmware bước 9) |
| C6 | ThingsBoard local trên Docker (N07) | Chưa làm | |
| C7 | Khung báo cáo | Chưa làm | Bắt đầu từ tuần 3 |
| C8 | Xuất cấu hình vào `cloud/` | Chưa làm | Thư mục `cloud/` đang trống; xuất dashboard và rule chain dạng JSON để làm minh chứng và bản sao lưu |

### Ghép nối

| Bước | Việc | Trạng thái | Ghi chú |
|---|---|---|---|
| G1 | Node → bridge → gateway → CoreIOT (1 ghế) | Xong | 23/11, `Seat-01` |
| G2 | Lệnh từ CoreIOT và web local xuống ghế | Xong | 23/11 |
| G3 | Đủ 2 ghế, có `OBJECT_ONLY` | Chưa làm | Cần node 2 và ToF |
| G4 | OTA chạy trọn vòng trên ghế thật | Cần xác nhận | Xem A6 |

## 3. So với kế hoạch

| Tuần | Mục tiêu theo kế hoạch | Thực tế |
|---|---|---|
| 1 (10–16/11) | Đặt linh kiện, repo, CoreIOT, `fake_bridge`, gateway gửi telemetry | Phần mềm vượt kế hoạch (đã xong B3, C1); linh kiện đặt trễ |
| 2 (17–23/11) | Firmware đọc cảm biến, ESP-NOW; RPC; dashboard | Linh kiện về giữa tuần; radar, ESP-NOW, ghép nối 2 chiều đã chạy. Gateway xong B4–B8. Còn ToF và dashboard |
| 3 (24–30/11) | Ghép nối lần 1, rule chain, notification | Gateway sửa theo góp ý (PR #5). Rule chain, notification chưa làm |
| 4 (1–7/12) | OTA, lắp lên bàn thật — **mốc đủ 9 điểm lõi** | Code OTA đã có (01/12), chờ xác nhận chạy trọn vòng. Cloud (T11–T13) và ToF vẫn là điểm nghẽn |
| 5 (8–14/12) | TinyML, AI gateway, web local, N07 | |
| 6 (15–21/12) | Đo đạc, báo cáo, video, nộp | |

## 4. Việc tiếp theo (ưu tiên)

1. **C: T12 rule chain, T11 dashboard, T13 thông báo** (tổng 2,5 điểm, hiện chưa làm). Xuất cấu hình vào `cloud/`.
2. **A: xác nhận OTA chạy hết vòng** (`UPDATED`, `fw 1.1`); hàn chân VL53L0X, hoàn thiện `OBJECT_ONLY`; nạp node `Seat-02`.
3. **B: test rút mạng thật (B9), đo đủ 20 lần RPC (B10), dọn code (B11).**
4. **Cả nhóm: chốt mốc đóng băng code** (đề xuất 14/12). Sau mốc đó chỉ sửa lỗi, rồi chụp toàn bộ minh chứng một lượt.
5. **Điền `docs/CONTRACT.md` và `README.md` gốc.**
6. **A: bật mã hóa ESP-NOW**, đo mất gói theo khoảng cách (README firmware bước 7–8), rồi TinyML (A7).
7. Mỗi thành viên **commit bằng tài khoản của chính mình**; hiện lịch sử commit chỉ có 2 tên cho nhóm 3 người.
8. Cuối dự án: **đổi token CoreIOT** (`Library-Gateway`, và token của các ghế nếu đã nhúng vào firmware).

## 5. Rủi ro hiện tại

| Rủi ro | Ảnh hưởng | Cách giảm |
|---|---|---|
| ~~Hiểu sai T15 (2 điểm)~~ | — | Đã giải quyết 01/12: thầy xác nhận cách hiểu A |
| Cloud (T11, T12, T13) chưa làm | Mất tối đa 2,5 điểm, và không có minh chứng RPC từ rule chain | Nhắc C làm trước; dữ liệu thật đã có để test |
| OTA khó (2 điểm) | Có thể không kịp | Đã có code; nếu cuối tuần 4 chưa chạy trọn vòng thì cân nhắc bỏ, tổng đăng ký vẫn khoảng 11 điểm |
| Dồn chụp minh chứng về cuối | Hết thời gian, hoặc phát hiện lỗi quá muộn | Chốt mốc đóng băng code; ghi cách chụp từng ảnh; chụp trước lúc hạn nộp ít nhất 2–3 ngày |
| Lịch sử commit chỉ có 2 tên cho 3 người | Đề yêu cầu thấy commit của mọi thành viên | Mỗi người tự commit bằng tài khoản của mình, kiểm tra `git config user.name` |
| Token nằm trong repo public hoặc log | Lộ quyền điều khiển thiết bị | Không commit `.env`, `secrets.h`; file `.bin` OTA chứa token của `Seat-01`, **không commit**, chỉ gán cho `Seat-01`; xoay token cuối dự án |
| Radar bắt nhầm ghế bên | Sai trạng thái khi demo | Đã giới hạn ~1,5 m; khi có node 2, đặt 2 chỗ cách nhau ít nhất 1 m và test |
| Tranh chấp cổng COM của bridge | Nạp lỗi `Access is denied` | Mỗi lúc chỉ một việc dùng cổng: nạp, monitor, hoặc gateway |

## 6. Checklist minh chứng

Chụp một lượt sau mốc đóng băng code, lưu vào `docs/evidence/`, đặt tên cố định theo mã (ví dụ `T08_log_gateway.png`). Không để lộ token trong ảnh.

- [ ] T06 — Serial của bridge nhận gói từ 2 ghế; code callback ESP-NOW
- [ ] T08 — log gateway: nhận Serial, publish MQTT, chuyển RPC xuống ghế
- [ ] T15 — email thầy xác nhận (làm ngay); danh sách device con và tab Relations của `Library-Gateway`; log `Khai bao device`; ACK RPC `success: true`
- [ ] T11 — dashboard đủ 4 màu trạng thái; biểu đồ thống kê
- [ ] T12 — ảnh rule chain `Seat Logic`; tab Events; alarm Active rồi Cleared
- [ ] T13 — thông báo trên web và điện thoại
- [ ] T14 — trang OTA updates; log tải firmware; `current_fw_version` mới
- [ ] T05 — Edge Impulse: Data acquisition, Impulse design, confusion matrix
- [ ] T04 — log nhãn TinyML trên node; biểu đồ `ai` trên dashboard
- [ ] T09 — `ai_job.py`; `hog_anomaly = true` trên dashboard
- [ ] T10 — web local chạy khi không có internet
- [ ] N07 — `docker ps` và dashboard tại `localhost:8080`