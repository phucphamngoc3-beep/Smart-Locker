(Module Flexible Keypad 4x4)

<img width="260" height="300" alt="ModuleKeypad4x4" src="https://github.com/user-attachments/assets/7cd84d7a-0abb-4895-934c-833e78dab841" />


(Cấu tạo): -> Bao gồm 4 lớp từ trên xuống

1. Lớp mặt phím: Nhựa dẻo PET
2. Lớp mạch trên: Màng PET được in 4 mạch điệm ngang, tương ứng R1-R4
3. Lớp đệm cách điện: Tấm phim nằm giữa cách điện 2 lớp mạch, được đục 16 lỗ tròn
4. Lớp mạch dưới: Màng PET được in 4 mạch điệm dọc, tương ứng C1-C4

(Nguyên lý hoạt động?)

<img width="300" height="300" alt="KeypadStruct" src="https://github.com/user-attachments/assets/cd3d6f3f-df89-46ce-8ad3-7c293688acbc" />

Mỗi phím bấm là công tắc cơ học giao giữa một day hang và một dây cột. 
Khi bấm phím, 2 dây thông điện với nhau.

1. VĐK giữ 4 cột (C1-4) ở mức điện áp cao thông qua điện trở lệnh INPUT_PULLUP
2. VĐK giữ 4 hàng (R1-4) ở mức điện áp thấp 
3. Giả sử bấm phím 5 (R2-C2) công tắc đóng lại làm thông đường dẫn điện từ C2 qua R2, làm điện áp chân C2 tụt từ HIGH xuông LOW
4. VĐK đối chiếu tọa độ rồi xác nhận phím



