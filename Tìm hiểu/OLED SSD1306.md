
(OLED là gì?)
-> OLED (Organic Light Emitting Diode) công nghệ hiển thị trong đó mỗi pixel tự phát sáhg nhờ vật kiệu hữu cơ khi có dòng điện đi qua

(Cấu tạo của module OLED SSD1306?)

<img width="500" height="250" alt="ModuleOLEDSSD1306Pixel" src="https://github.com/user-attachments/assets/e30f3d94-c8c4-47e8-9c8a-f00d9e2ce4ab" />

-> Mỗi pixel OLED được cấu tạo từ các lớp sau từ tầng trên xuống:
1. Đế (Substrate): Nâng đỡ toàn bộ cấu trúc (thủy tinh / nhựa dẻo)
2. Anode: Điện cực dương trong suốt cho phép ánh sáng đi qua
3. Hole transport layer: Vận chuyển dẫn ion dương vào vùng phát quang
4. Emissive Layer: Lớp hữu cơ trung tâm phát sáng khi ion âm và dương gặp nhau, giải phóng năng lượng tạo ánh sáng
5. Electron Transport layer: Vận chuyển dẫn ion âm vào vùng phát quang
6. Cathode: Điện cực âm phản chiếu ánh sáng


(Giao thức I2C)
-> Là phương thức truyền đạt thông tin giữa các thiết bị màn hình với Vi điều khiển

Hoạt động như nào? -> Chỉ thông qua 2 loại dây nối SDA và SCL

SDA: Dây truyền dữ liệu thông tin bit 0, 1

SCL: Dây phát các xung nhịp đều đặn để thiết bị nhận biết chính xác khi nào nên đọc dữ liệu trên SDA

Địa chỉ: Trên đường truyền, các thiết bị mang địa chỉ riêng (Của riêng OLED mặc định là 0x3c trên SDA), khi ESP gửi địa chỉ qua SDA thì chỉ có thiết bị mang đúng địa chỉ ấy mới sẵn sàng nhận được dữ liệu

Thuật ngữ thường được sử dụng:

(Master): Chỉ các thiết bị gửi dữ liệu trên đường truyền (ESP32/Arduino)
(Slave): Chỉ các thiết bị chỉ đọc dữ liệu trên đường truyền (OLED)
