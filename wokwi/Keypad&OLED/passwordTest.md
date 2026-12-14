(Để test 2 module Bàn phím và OLED SSD1306, tôi đã thiết kế 1 minitest với chức năng sau)
Chuẩn bị:
(Keypad 4x4) x1
(OLED SSD1306) x1
LED siêu sáng Đỏ x1
LED siêu sáng Xanh x1

https://wokwi.com/projects/483371781720120321

- Nhập password thông qua Keypad 4x4
- Chỉnh sửa password đang nhập 
- Kiểm tra password có đúng password đã cho trước (12345678) hay không
- Nếu đúng, LED xanh bật. Nếu sai, LED đỏ bật

<img width="950" height="430" alt="wokwiProject1" src="https://github.com/user-attachments/assets/0fe9cbcb-bec4-4afc-8b4c-c93caa269110" />

(Giải thích các hàm, kiểu dữ liệu, thuật toán tổng quát)

Lưu ý: Cần nắm chắc OOP để lập trình

(Các kiểu dữ liệu)

- Byte: Số nguyên không dấu 8bit - 1 byte (Giúp tiết kiệm bộ nhớ thay vì dùng int 4 byte)
- Char: Ký tự 1 byte

(Các kiểu dữ liệu hướng đối tượng Class - Object)

- Adafruit_SSD1306 - display: Đối tượng quản lý màn hình OLED (1024 bytes do 128x64/2^3 = 1024 do mỗi đơn sắc RGB chỉ cần 1 bit bật tắt)
- TwoWire - &Wire: địa chỉ tham chiếu của đối tượng Wire (đại diện cho bộ điều khiển I2C0 của ESP32)
- Keypad - keypad: đối tượng đóng gói con trỏ mảng phím, danh sách pin, debounce timer và mảng theo dõi dồng thời max 10 phím
- String - là chuỗi động trong C++

(Các hàm khởi tạo constructor đối tượng)

- Adafruit_SSD1306 display(128, 64, &Wire, -1); Contructor khởi tạo màn hình 128x64, giao tiếp I2C ở &Wire, -1 cho biết OLED ko dùng Reset vật lý riêng.
- makeKeymap(keys); trả về con trỏ char *(keymap + r * COLS + c).
- Keypad = keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

(Hàm đồ họa OLED)

- display.clearDisplay(): Ghi giá trị 0x00 vào toàn bộ 1024 bytes RAM ESP32, xóa toàn bộ màn hình
- display.setTextSize(n): thiết lập hệ số phóng đại font chuẩn. Ở mức n, mỗi ký tự chiếm (6n x 8n) pixel
- display.setTextColor(SSD1306_WHITE): Đặt màu bit vẽ = 1
- display.setCursor(x, y): Đặt tọa độ của con trỏ vẽ chữ theo hệ tọa độ pixel màn hình
- display.println(): chuyển ký tự String thành điểm ảnh và tự động dịch xuống dòng next
- display.display(): Đẩy 1024 bytes từ RAM qua 2 dây SDA/SCL vào GDDRAM trong SSD1306

(Hàm cấu hình phần cứng)

- display.begin(SSD_SWITCHCAPVCC, 0x3C): Cấp phát 1024 bytes, kích hoạt điện áp nội bộ(SWITCHCAPVCC nâng nguồn 3.3V lên 7.5 để nuôi OLED), và khởi tạo phiên I2C với địa chỉ 0x3C
- keypad.getKey():
