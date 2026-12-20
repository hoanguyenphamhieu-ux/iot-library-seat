# Hệ thống giám sát chỗ ngồi thư viện và phát hiện giữ chỗ bằng đồ vật

Bài tập lớn môn Internet of Things (CO3037), lớp L02, nhóm CO3037_2413858_2411142_2310354, HCMUT. GVHD: TS. Lê Trọng Nhân.

Mỗi ghế có một node ESP32-S3 (radar HLK-LD2410C + ToF VL53L0X) phân biệt 3 trạng thái: trống (`EMPTY`), có người (`OCCUPIED`), chỉ có đồ vật (`OBJECT_ONLY`). Node gửi dữ liệu qua ESP-NOW có mã hóa tới bridge; bridge chuyển qua USB Serial cho IoT Gateway Python trên laptop; gateway lưu SQLite, chạy AI phát hiện giữ chỗ và đẩy dữ liệu lên CoreIOT. Khi đồ vật nằm trên ghế quá `hogLimitSec`, CoreIOT tạo alarm, gửi thông báo cho thủ thư và gửi lệnh làm LED ghế nháy vàng.

```
node ghế ──ESP-NOW──> bridge ──USB──> gateway (Python) ──MQTT──> CoreIOT
   ^                                       │                      │
   └──────── lệnh setWarning / enterOta ───┴──────────────────────┘
```

## Cấu trúc thư mục

```
iot-library-seat/
├── firmware/
│   ├── common/      # chân GPIO, gói tin, secrets.example.h
│   ├── node/        # firmware node ghế (env hello, sensors, collect, node1, node2, node1_measure)
│   └── bridge/      # firmware bridge ESP-NOW <-> USB Serial
├── gateway/         # IoT Gateway Python (main, tb_client, store, ai_job, web)
├── tinyml/          # collect.py, dữ liệu CSV huấn luyện
├── dashboard/       # widget và rule chain CoreIOT (JSON), hướng dẫn tích hợp
└── docs/            # kiến trúc, tiến độ, evidence/ (ảnh minh chứng), measurements/ (số liệu đo)
```

## Yêu cầu

- **Phần cứng:** 3 mạch YoloUNO (ESP32-S3), 2 radar HLK-LD2410C, 2 cảm biến VL53L0X, dây nối, cáp USB-C; một laptop có Internet.
- **Phần mềm:** VS Code hoặc Cursor + PlatformIO (Arduino core 2.0.17), Python 3.11, tài khoản CoreIOT (`app.coreiot.io`).

## Cài đặt

1. Clone repo:
   ```
   git clone https://github.com/hoanguyenphamhieu-ux/iot-library-seat
   ```
2. **Firmware:** sao chép `firmware/common/secrets.example.h` thành `secrets.h` rồi điền MAC của bridge và các node (nạp env `hello` để đọc MAC), khóa mã hóa ESP-NOW, Wi-Fi và access token của `Seat-01`, `Seat-02` (dùng cho OTA). Chi tiết ở [`firmware/README.md`](firmware/README.md).
3. **CoreIOT:**
   - Tạo device `Library-Gateway` (bật *Is gateway*) và các device con theo profile `library-seat`, `room`; đặt thuộc tính server `hogLimitSec = 120` cho từng ghế.
   - Import widget [`dashboard/Smart-Library-Seat-FINAL.json`](dashboard/Smart-Library-Seat-FINAL.json) và rule chain [`dashboard/rule-chain-seat-logic.json`](dashboard/rule-chain-seat-logic.json), đặt rule chain làm mặc định của profile `library-seat`. Xem [`dashboard/README.md`](dashboard/README.md).
   - Tải gói OTA `seat-node` khi cần cập nhật firmware.
4. **Gateway:**
   ```
   cd gateway
   python -m venv .venv
   .venv\Scripts\activate          # Linux/macOS: source .venv/bin/activate
   pip install -r requirements.txt
   ```
   Sao chép `gateway/.env.example` thành `gateway/.env` (UTF-8) và điền `TB_HOST`, `TB_PORT`, `TB_TOKEN` (token của `Library-Gateway`), `SERIAL_URL` (ví dụ `COM10`, hoặc `socket://localhost:7000` khi thử với `fake_bridge.py`). Chi tiết ở [`gateway/README.md`](gateway/README.md).

## Biên dịch, nạp và chạy

```
# Nạp firmware (mỗi lệnh cho đúng mạch)
pio run -d firmware/bridge -e bridge -t upload
pio run -d firmware/node -e node1 -t upload    # Seat-01 (TinyML)
pio run -d firmware/node -e node2 -t upload    # Seat-02

# Chạy gateway (đóng Serial Monitor trước: mỗi cổng COM chỉ một chương trình mở)
python gateway/main.py
```

Thứ tự: bật bridge, các node ghế, rồi chạy gateway. Mở http://localhost:5000 để xem hai ghế.

**Kiểm tra nhanh:** ngồi vào ghế thì LED đỏ, đặt balo rồi rời đi thì LED cam, bấm "Bật cảnh báo" thì LED nháy vàng; trên CoreIOT, `Seat-01` và `Seat-02` ở trạng thái Active. Thử AI không cần CoreIOT: `python gateway/ai_job.py --demo`.

## Số liệu đo và minh chứng

- Số liệu đo trong báo cáo (Chương 4): [`docs/measurements/`](docs/measurements/).
- Ảnh minh chứng theo mã yếu tố công nghệ: [`docs/evidence/`](docs/evidence/).
- Tiến độ và trạng thái từng phần: [`docs/PROGRESS.md`](docs/PROGRESS.md).

## Bảo mật

Không commit `gateway/.env`, `firmware/common/secrets.h` hay file `.bin` của gói OTA (chứa Wi-Fi và token). Chỉ dùng các file mẫu `.env.example`, `secrets.example.h`.

## Thành viên

| Thành viên | MSSV | Phần việc |
|---|---|---|
| Nguyễn Trí Tú | 2413858 | Gateway Python (T08, T09, T10, T15), rule chain và thông báo CoreIOT (T12, T13) |
| Nguyễn Phạm Hiếu Hoà | 2411142 | Firmware node và bridge, ESP-NOW (T06), TinyML (T04, T05), OTA (T14), đo đạc |
| Tiêu Chí | 2310354 | Dashboard CoreIOT (T11), tài liệu |