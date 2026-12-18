# Smart Library Seat · Bàn giao giao diện phòng đọc A

[Smart-Library-Seat-FINAL.json](Smart-Library-Seat-FINAL.json) là **widget V3** đã hiển thị được trên CoreIOT ở chế độ mô phỏng. Người giữ phần cứng sẽ ghép hai ghế thật và kiểm tra điều khiển đèn theo hướng dẫn này.

**Nhập file bằng Dashboard → Edit → Add widget → Import widget.** File chứa một thẻ Markdown/HTML có toàn bộ giao diện. Chọn nhầm **Import dashboard** hoặc **Import widget type** có thể gây lỗi `Invalid widget data structure`.

![Dashboard Smart Library Seat hiển thị trạng thái hai ghế và mức sử dụng trong ngày](smart-library-seat-demo.png)

*Trong ví dụ mô phỏng này, Seat-01 đang trống và Seat-02 đã có đồ trên ghế trong 134 giây nên hiển thị màu cam.*

## 1. Nhập giao diện lần đầu

1. Đăng nhập [CoreIOT](https://app.coreiot.io) bằng tài khoản của nhóm có quyền sửa dashboard. Để dùng dữ liệu thật, tài khoản này cần xem được `Seat-01`, `Seat-02` và được phép gửi RPC đến hai ghế.
2. Mở **Dashboards**. Chọn dashboard hiện có hoặc nhấn **+ → Create new dashboard**, đặt tên **Smart Library Seat**, rồi mở dashboard.
3. Nhấn bút chì **Edit** của dashboard → **Add widget → Import widget**. Trong hộp **Widget file**, nhấn **Browse file**, chọn `Smart-Library-Seat-FINAL.json` và nhấn **Import**.
4. Kéo widget rộng hết phần nội dung, tăng chiều cao để thấy trọn mục **Mức sử dụng hôm nay**. Nhấn **Save** ở góc trên bên phải.
5. Kiểm tra góc phải của dải tiêu đề có chữ **Dữ liệu mô phỏng**. Ghế 01 trống, ghế 02 có đồ với bộ đếm thay đổi. Số liệu lúc này là ví dụ, các nút điều khiển được ẩn.

Nếu dashboard của nhóm đã có V3, dùng luôn widget đó và chuyển đến mục 2. Muốn giữ một bản mô phỏng để thuyết trình, hãy nhập file vào một dashboard riêng.

## 2. Kết nối phần cứng với CoreIOT

Luồng dữ liệu đi từ hai ghế qua ESP-NOW đến bridge, qua USB đến gateway Python trên laptop rồi lên CoreIOT bằng MQTT. Nút điều khiển gửi lệnh ngược về từng ghế qua cùng gateway.

1. Cắm bridge vào laptop và cấp nguồn cho hai node ghế. Đóng Serial Monitor nếu nó đang giữ cổng COM của bridge.
2. Trên máy chạy gateway, dùng cấu hình thật của nhóm trong `gateway/.env`. Kiểm tra `SERIAL_URL` trỏ đến cổng COM của bridge (ví dụ `COM10`, tùy máy), `TB_HOST` và `TB_PORT` trỏ đến máy chủ của nhóm, `TB_TOKEN` là token của `Library-Gateway`. Nếu gateway đã chạy đúng, giữ nguyên cấu hình. Widget không cần token.
3. Nếu gateway chưa chạy, mở PowerShell tại thư mục gốc dự án và chạy lệnh dưới đây với môi trường Python của nhóm. Nếu chưa cài môi trường, xem [hướng dẫn gateway](../gateway/README.md).

   ```powershell
   .\gateway\.venv\Scripts\python.exe .\gateway\main.py
   ```

4. Giữ chương trình chạy. Vào **Entities → Devices** trên CoreIOT. Mở lần lượt **Seat-01 → Latest telemetry** và **Seat-02 → Latest telemetry**. Kiểm tra thời điểm cập nhật của `state` và `obj_secs`. Khi hoạt động bình thường, node gửi khi đổi trạng thái và định kỳ khoảng 10 giây.
5. Thử ngồi xuống một ghế. Xác nhận đúng thiết bị chuyển sang `OCCUPIED`. Nếu không có dữ liệu mới ở đây, kiểm tra nguồn, bridge, cổng COM và kết nối MQTT trước khi chỉnh widget.

## 3. Chuyển widget từ mô phỏng sang dữ liệu thật

Chỉ cần cấu hình một lần trên dashboard của nhóm. V3 tự nhận biết nguồn dữ liệu qua tên thiết bị. Không cần sửa JavaScript hoặc tìm biến `DEMO`.

1. Mở dashboard → **Edit** → nhấn **bút chì trên chính widget** → tab **Data**.
2. Trong **Datasources**, xóa nguồn **Function / Demo** chứa key `previewTick`.
3. Nhấn **Add datasource**, chọn **Device**, tìm và chọn chính xác `Seat-01`. Nếu giao diện dùng **Entity alias**, tạo alias kiểu **Single entity → Device** trỏ tới `Seat-01`.
4. Thêm đủ bốn key trong bảng dưới. Chọn **Time series** và giữ **Label** giống hệt **Key**, kể cả dấu gạch dưới. Chọn giá trị mới nhất (Latest/None) nếu có tùy chọn tổng hợp.
5. Thêm nguồn thứ hai cho `Seat-02` theo cùng cách, cũng đủ bốn key. Không ghép cả hai ghế vào một nguồn lấy giá trị của một thiết bị duy nhất.

| Key và Label trên mỗi ghế | Giá trị đưa lên giao diện |
|---|---|
| `state` | Trạng thái ghế, nhận một trong ba chuỗi `EMPTY`, `OCCUPIED`, `OBJECT_ONLY` |
| `obj_secs` | Số giây liên tục chỉ có đồ trên ghế |
| `usage_pct` | Phần trăm thời gian có người trong khoảng thời gian gateway đã quan sát hôm nay |
| `hog_count` | Số đợt giữ đồ liên tục đạt ngưỡng trong ngày |

6. Nhấn **Apply** hoặc **Save** trong widget, sau đó **Save** dashboard và thoát chế độ chỉnh sửa.
7. Khi cả hai ghế có trạng thái hợp lệ, tiêu đề chuyển thành **Dữ liệu gần nhất**. Mỗi ghế có trạng thái hợp lệ sẽ hiện nút **Bật cảnh báo** và **Tắt cảnh báo**. So sánh lại với **Latest telemetry** khi thay đổi một ghế.

Tên thiết bị phải đúng `Seat-01` và `Seat-02`. Widget đối chiếu trường `entityName`, không dùng tên hiển thị do người dùng tự đặt cho alias. V3 tự đếm số ghế từ hai nguồn này nên không cần thêm `Room-A`, `Library-Gateway` hoặc `Seat-03` vào widget.

## 4. Cách đọc giao diện

| Khu vực | Ý nghĩa |
|---|---|
| **Phòng đọc A** | Tên phòng cố định trên giao diện. **Dữ liệu mô phỏng** là bản mẫu. **Chờ dữ liệu** nghĩa là còn thiếu trạng thái hợp lệ của ít nhất một ghế. |
| **Dữ liệu gần nhất** | Hai ghế có giá trị trạng thái hợp lệ. Widget có thể vẫn hiển thị mẫu cũ khi mất kết nối. Xem thời điểm cập nhật trong **Latest telemetry** để xác nhận thiết bị đang gửi. |
| **Tổng số ghế** | Cố định là 2. Khi thiếu trạng thái của một ghế, ba bộ đếm còn lại hiện dấu `—` để tránh báo nhầm số chỗ trống. |
| **Ghế trống / Có người / Chỉ có đồ** | Số ghế ở từng trạng thái. Ghế chuyển cam vẫn tính vào **Chỉ có đồ**. |
| **Thời gian giữ đồ** | Đơn vị giây. Node trả về 0 khi ghế trống hoặc có người. |
| **Mức sử dụng hôm nay** | Thanh xanh biểu diễn `usage_pct`. Dòng dưới là `hog_count` của từng ghế. Gateway tính từ đầu ngày theo giờ laptop, cập nhật khoảng 5 phút một lần. Dấu `—` nghĩa là chưa có giá trị. |

| Màu trên thẻ ghế | Nội dung | Điều kiện |
|---|---|---|
| Xanh lá | Trống | `EMPTY` |
| Đỏ | Có người | `OCCUPIED` |
| Vàng | Chỉ có đồ | `OBJECT_ONLY` khi chưa vượt 120 giây |
| Cam | Giữ chỗ trên 2 phút | `OBJECT_ONLY` và `obj_secs > 120` |
| Xám | Chưa có dữ liệu | Thiếu `state` hoặc giá trị không hợp lệ |

**Mốc 120 giây** được xử lý khác nhau trên giao diện và gateway. Gateway mặc định tính một lượt giữ chỗ từ 120 giây. V3 vẫn hiện vàng tại đúng 120 giây và chuyển cam khi nhận bản tin tiếp theo có giá trị lớn hơn 120. Màu trên web biểu thị tình trạng ghế. Đèn LED vật lý nháy vàng khi nhận lệnh cảnh báo. Việc đổi màu trên web không tự gửi lệnh hoặc tạo alarm.

## 5. Kiểm tra tích hợp trên ghế thật

Người giữ phần cứng thực hiện sau khi lưu hai nguồn dữ liệu. Chờ bản tin mới sau mỗi thao tác.

- [ ] Để trống cả hai ghế. Thẻ **Ghế trống** hiện 02 và cả hai ghế màu xanh.
- [ ] Ngồi ở ghế 01. Chỉ ghế 01 chuyển đỏ. Số ghế trống giảm còn 01.
- [ ] Đặt balo lên ghế 02 rồi đi khỏi vùng radar. Thẻ ghế 02 chuyển vàng, thời gian giữ đồ tăng. Khi nhận giá trị trên 120 giây, thẻ chuyển cam.
- [ ] Lấy balo ra. Ghế 02 trở lại xanh và bộ đếm giữ đồ về 0.
- [ ] Nhấn **Bật cảnh báo** trên ghế 01. Kiểm tra thông báo **Ghế đã xác nhận** và chỉ đèn ghế 01 nháy vàng. Nhấn **Tắt cảnh báo** và kiểm tra đèn trở về màu trạng thái. Lặp lại cho ghế 02.
- [ ] Sau một chu kỳ thống kê, so sánh `usage_pct` và `hog_count` trên hai thẻ với dữ liệu từng thiết bị.

Hai nút gọi RPC hai chiều `setWarning` với tham số `{"on":true}` hoặc `{"on":false}`. Widget chờ tối đa 10 giây. Gateway chờ ghế xác nhận tối đa 5 giây và trả `{"success":true}` khi thành công.

## 6. Sử dụng hằng ngày và xử lý lỗi

Sau khi ghép thành công, lưu đường dẫn dashboard trên trình duyệt. Mỗi lần sử dụng, cấp nguồn cho hai ghế, cắm bridge, chạy gateway trên laptop rồi mở đường dẫn bằng tài khoản có quyền truy cập. Không cần nhập lại JSON. Nếu cần lưu cấu hình đã ghép, dùng **Export dashboard** sau khi kiểm tra xong.

| Hiện tượng | Cách xử lý |
|---|---|
| `Invalid widget data structure` | Kiểm tra đang dùng **Add widget → Import widget** trong dashboard và chọn đúng file FINAL ở thư mục này. |
| Vẫn hiện **Dữ liệu mô phỏng** | Kiểm tra đã xóa nguồn `previewTick`, thêm đủ hai thiết bị và lưu cả widget lẫn dashboard. |
| **Chờ dữ liệu** hoặc hiện dấu `—` | Kiểm tra tên thiết bị, loại key, label và giá trị `state` trong **Latest telemetry**. Với thống kê, đợi một chu kỳ 5 phút. |
| Số liệu đứng yên | Kiểm tra thời điểm nhận bản tin, nguồn ghế, cổng COM và log kết nối CoreIOT của gateway. |
| Nút không hiện hoặc bấm không có phản hồi | Thoát Edit, kiểm tra trạng thái ghế hợp lệ, quyền RPC, mục **Actions** của widget và log `setWarning` trên gateway. Nếu gateway nhận lệnh nhưng không có ACK, kiểm tra bridge và nguồn ghế tương ứng. |
