// QuyUoc.h - File header quy ước chung: pinout, hằng số, enum 
#pragma once
#include <Arduino.h>

//------------------------------ Các chân Pinout của ESP32 ------------------------------
#define PIN_SDA          21
#define PIN_SCL          22
#define PIN_BUZZER       23
#define PIN_LED_RED      2
#define PIN_LED_GREEN    15
#define PIN_FINGER_RX    16     // nối với TX của AS608
#define PIN_FINGER_TX    17     // nối với RX của AS608
#define PIN_SERVO        18
#define PIN_DOOR         19     


#define ANGLE_LOCK       0
#define ANGLE_UNLOCK     90  // tùy vào góc đặt servo có thể đảo

//------------------------------ Hằng số cố định ------------------------------
const uint8_t MSSV_MIN_LEN = 8;
const uint8_t MSSV_MAX_LEN = 10;
const uint8_t PIN_LEN      = 6;
const uint8_t SAI_MAX_PIN  = 5;
const uint8_t SAI_MAX_FP   = 3;
const uint8_t FP_ID        = 1;

//------------------------------ Hằng số thời gian (ms) ------------------------------
const uint32_t TIMEOUT_PHIEN = 60000;
const uint32_t UNLOCK_GUIDO  = 30000;
const uint32_t UNLOCK_LAYDO  = 10000;
const uint32_t DEBOUNCE      = 50;
const uint32_t TIME_ALARM    = 5000;
const uint32_t RELOCK        = 1000;
const uint32_t OPEN_ALARM = 10000;  

//------------------------------ Enum ------------------------------
bool doorAlarm = false; 
enum lockstate : uint8_t {
  S_EMPTY = 0, // Trống
  S_WAITING_TO_OPEN = 1,     
  S_WAITING_TO_RELOCK = 2,  
  S_OCCUPIED = 3 // Có đồ 
};

enum lockchoice : uint8_t { PT_PIN = 0, PT_VANTAY = 1 };
// Phương thức mở khóa

enum UiState : uint8_t { UI_IDLE, UI_MSG, UI_PICK_SECURITY, UI_NEW_PIN1, UI_NEW_PIN2, UI_RETRY_PIN, UI_RETRY_FP };
/*
UI_ILED: Màn hình mặc định
UI_MSG: Màn hình thông báo chung (Hiển thị tạm thời, ví dụ: "Sai PIN", "TỦ ĐÃ MỞ")
UI_PICK_SECURITY: Màn hình chọn phương thức bảo mật
UI_NEW_PIN1: Màn hình quét vân tay lần 1
UI_NEW_PIN2: Màn hình quét vân tay lần 2
UI_RETRY_PIN: Màn hình thử lại PIN
UI_RETRY_FP: Màn hình thử lại Vân Tay
*/
